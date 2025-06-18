#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <pthread/pthread.h>
#include "chat_utilities.h"
#include "vectors.h"
#include "vectors.c"

// 1 - create a socket using socket()
// 2 - populate the fields in sockaddr_in to represent the server address
// 3 - connect to the server by connect()
// 4 - send and receive data by read()/write()
// 5 - to do: implement multithreading by pthreads to allow the client to
//            simultaneously listen to server broadcasts and send messages

volatile sig_atomic_t input_hold = 1;

Secret s;
Matrix *A;
keyPair *pair;

uint16_t* private_key;
uint16_t* public_key;


uint16_t* serializePrivateKey(Secret s) {
  uint16_t dim = s->dim;
  int size = 1 + dim;
  uint16_t* binary = malloc(size * sizeof(uint16_t));

  binary[0] = dim;
  for (int i = 0; i < dim; i++) {
    binary[i + 1] = s->data[i];
  }

  return binary;
}

Secret deserializePrivateKey(uint16_t* binary) {
  uint16_t dim = binary[0];
  Secret s = makeEmptyVector(dim);

  for (int i = 0; i < dim; i++) {
    s->data[i] = binary[i + 1];
  }

  free(binary);
  return s;
}

uint16_t* serializePublicKey(keyPair* pair) {
  int matrixElements = pair->A->nrows * pair->A->ncols;
  int size = 3 + matrixElements + pair->b->dim; // nrows + ncols + dim + matrix data + vector data

  uint16_t* binary = malloc(size * sizeof(uint16_t));
  int idx = 0;

  binary[idx++] = pair->A->nrows;
  binary[idx++] = pair->A->ncols;

  for (int col = 0; col < pair->A->ncols; col++) {
    for (int row = 0; row < pair->A->nrows; row++) {
      binary[idx++] = pair->A->columns[col]->data[row];
    }
  }

  binary[idx++] = pair->b->dim;

  for (int i = 0; i < pair->b->dim; i++) {
    binary[idx++] = pair->b->data[i];
  }

  return binary;
}

keyPair* deserializePublicKey(uint16_t* binary) {
  int idx = 0;

  uint16_t nrows = binary[idx++];
  uint16_t ncols = binary[idx++];

  Matrix* A = createMatrix(nrows, ncols);
  for (int col = 0; col < ncols; col++) {
    for (int row = 0; row < nrows; row++) {
      A->columns[col]->data[row] = binary[idx++];
    }
  }

  uint16_t dim = binary[idx++];

  Vector* b = makeEmptyVector(dim);
  for (int i = 0; i < dim; i++) {
    b->data[i] = binary[idx++];
  }

  keyPair* pair = malloc(sizeof(keyPair));
  pair->A = A;
  pair->b = b;

  free(binary);
  return pair;
}



void generateKeys() {
  Secret s = genSecret(256);
  Matrix *A = genPublicMatrix(256, 256);
  keyPair *pair = genKeyPair(A, s);

  uint16_t* private_key = serializePrivateKey(s);
  uint16_t* public_key = serializePublicKey(pair);
}

void *read_messages(void *arg) {
  int socket_fd = *(int *)arg;

  // now read broadcasted messages
  char message[MAX_MSG_LEN] = "\0";

  while (1) {
    bzero(message, MAX_MSG_LEN);
    read(socket_fd, message, MAX_MSG_LEN);

    if (strncmp("HOLD", message, 4) == 0) {
      input_hold = 1;
      printf("[🔒 Key handshake in progress... input disabled]\n");
    } else if (strncmp("UNHOLD", message, 6) == 0) {
      input_hold = 0;
      printf("[🔓 Key handshake complete. You may now chat.]\n");
    // } else if (strncmp("CREATE_KEY", message, 10) == 0) {
    //   generateKeys();
    } else if (strncmp("PUBKEY:", message, 7) == 0) {
      uint16_t* other_public_key;
      if (recv(socket_fd, &other_public_key, sizeof(uint16_t) * 768, 0) < 0) {
        fprintf(stderr, "Error receiving public key");
      }
      keyPair* pair = deserializePublicKey(other_public_key);
      CipherBatch* encrypted_private_key = encrypt16(private_key, pair);
      char* buff = strcat("EKEY", message + 7);
      write(socket_fd, buff, 4);
      send(socket_fd, &encrypted_private_key, n, 0);
    } else if (strncmp("EKEY", message, 4) == 0) {
      CipherBatch* encrypted_ukey;
      recv(socket_fd, &encrypted_ukey, n, 0);
      private_key = decrypt16(encrypted_ukey);
      s = deserializePrivateKey(private_key);
      pair = genKeyPair(A, s);
      public_key = serializePublicKey(pair);
      write(socket_fd, "UNHOLD", MAX_MSG_LEN);
    }
    printf("%s", message);
  }
  return NULL;
}

void write_public_key_cmd(int socket_fd, int id) {
  char buff[64] = "PUBKEY:";
  sprintf(buff, "%d", id);
  write(socket_fd, buff, 64);
}

void *write_messages(void* arg) {
  int socket_fd = *(int *)arg;

  char message[MAX_MSG_LEN] = "\0";

  while (1) {
    if (input_hold) {
      usleep(100000);
      continue;
    }
    fgets(message, sizeof(message), stdin);
    write(socket_fd, message, MAX_MSG_LEN);
  }
  return NULL;
}

int main() {
  // 2 threads of the client
  pthread_t read_thread, write_thread;
  // pointer to thread return value
  void *thread_return;

  // first create an ipv4 tcp socket
  int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  assert(socket_fd >= 0);

  // then populate the server address through the sockaddr_in struct
  // port 15000 arbitrarily chosen as the port for communication for this ap
  struct sockaddr_in server_address;
  server_address.sin_port = htons(PORT); // convert port from little endian to big endian
  server_address.sin_family = AF_INET;
  // dealing with local host for now
  inet_pton(AF_INET, LOCALHOST, &server_address.sin_addr);

  // now connect to the server


  int connection = connect(socket_fd, (struct sockaddr*)&server_address, sizeof(server_address));
  assert(connection >= 0);

  // create 2 threads to do read and write operations
  pthread_create(&read_thread, NULL, read_messages, (void *)&socket_fd);
  pthread_create(&write_thread, NULL, write_messages, (void *)&socket_fd);
  pthread_join(read_thread, &thread_return);
  pthread_join(write_thread, &thread_return);

  int id;
  recv(socket_fd, &id, sizeof(int), 0);

  generateKeys();
  write(socket_fd, "HOLD", MAX_MSG_LEN);

  write_public_key_cmd(socket_fd, id);
  send(socket_fd, &public_key, n, 0);

  // closing connection
  close(socket_fd);
  bzero(private_key, sizeof(private_key));
  bzero(public_key, sizeof(public_key));
}