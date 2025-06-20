#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <netdb.h>
#include "chat_utilities.h"
#include "vectors.h"

// #define LOCALHOST "2.tcp.eu.ngrok.io"
// #define PORT 16144

int is_first_client = 0;
int id;

Secret s;
Matrix *A;
keyPair *pair;

uint16_t* private_key;
uint16_t* public_key;

ssize_t recv_all(int socket, void *buffer, size_t length) {
  size_t total_received = 0;
  while (total_received < length) {
    ssize_t received = recv(socket, (char*)buffer + total_received, length - total_received, 0);
    if (received <= 0) return -1;
    total_received += received;
  }
  return total_received;
}

ssize_t send_all(int socket, const void *buffer, size_t length) {
  size_t total_sent = 0;
  while (total_sent < length) {
    ssize_t sent = send(socket, (char*)buffer + total_sent, length - total_sent, 0);
    if (sent <= 0) return -1;
    total_sent += sent;
  }
  return total_sent;
}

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
  //free(binary);
  return s;
}

uint16_t* serializePublicKey(keyPair* pair) {
  int matrixElements = pair->A->nrows * pair->A->ncols;
  // nrows + ncols + dim + matrix data + vector data
  int size = 3 + matrixElements + pair->b->dim; 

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

  return pair;
}

void generateKeys() {
  s = genSecret(128);
  A = genPublicMatrix(128, 128);
  pair = genKeyPair(A, s);

  private_key = serializePrivateKey(s);
  public_key = serializePublicKey(pair);
}

void write_public_key_cmd(int socket_fd, int id) {
  char buff[64];
  snprintf(buff, sizeof(buff), "PUBKEY:%d", id);
  write(socket_fd, buff, strlen(buff));
}

void *read_messages(void *arg) {
  int socket_fd = *(int *)arg;

  // now read broadcasted messages
  char message[MAX_MSG_LEN] = "\0";

  while (1) {
    bzero(message, MAX_MSG_LEN);
    read(socket_fd, message, MAX_MSG_LEN);

    if (strncmp("FIRST_CLIENT", message, 12) == 0) {
      is_first_client = 1;
      printf("You are the first client - generating universal key...\n");
      generateKeys();
      printf("Universal key generated. Ready to chat!\n");

      //printVector(s); Checks secret is same initiator client

      continue;
    }

    if (strncmp("PUBKEY:", message, 7) == 0 && is_first_client) {
      int from_id = atoi(message + 7);
      printf("Received public key from client %d, encrypting universal key...\n", from_id);

      uint16_t* other_public_key = malloc(16515 * sizeof(uint16_t));
      recv_all(socket_fd, other_public_key, 16515 * sizeof(uint16_t));

      keyPair* other_pair = deserializePublicKey(other_public_key);

      CipherBatch** encrypted_key_ptr = encrypt16(private_key, other_pair, NUM_CIPHER_BATCHES);

      char buff[32];
      snprintf(buff, sizeof(buff), "EKEY%d", from_id);
      write(socket_fd, buff, strlen(buff));
      usleep(10000);

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        FlatCipherBatch flat = serializeCipherBatch(encrypted_key_ptr[i]);
        send_all(socket_fd, &flat, sizeof(FlatCipherBatch));
        freeCipherBatch2(encrypted_key_ptr[i]);
      }

      free(encrypted_key_ptr);

      printf("Sent encrypted universal key to client %d\n", from_id);

      free(other_public_key);
      freeKeyPair(other_pair);
      continue;
    }

    if (strncmp("EKEY", message, 4) == 0 && !is_first_client) {
      printf("Receiving encrypted universal key...\n");

      CipherBatch** encrypted_key_ptr = malloc(NUM_CIPHER_BATCHES * sizeof(CipherBatch*));

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        FlatCipherBatch flat;
        ssize_t received = recv_all(socket_fd, &flat, sizeof(FlatCipherBatch));
        if (received != sizeof(FlatCipherBatch)) {
          fprintf(stderr, "ERROR: Expected %zu bytes, received %zd\n", sizeof(FlatCipherBatch), received);
          for (int j = 0; j < i; j++) {
            if (encrypted_key_ptr[j]) free(encrypted_key_ptr[j]);
          }
          free(encrypted_key_ptr);
          return NULL;
        }

        encrypted_key_ptr[i] = deserializeCipherBatch(&flat);
      }

      uint16_t** decrypted_batches = decrypt16(encrypted_key_ptr, s, NUM_CIPHER_BATCHES);

      int total_elements = NUM_CIPHER_BATCHES;

      uint16_t* decrypted_private_key = malloc(total_elements * sizeof(uint16_t));

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        decrypted_private_key[i] = decrypted_batches[i][0];

        free(decrypted_batches[i]);
      }

      free(decrypted_batches);

      if (s) {
        free(s->data);
        free(s);
      }
      if (pair) {
        freeKeyPair(pair);
      }

      s = deserializePrivateKey(decrypted_private_key);
      pair = genKeyPair(A, s);

      if (private_key) {
        free(private_key);
      }
      private_key = decrypted_private_key;

      if (public_key) {
        free(public_key);
      }
      public_key = serializePublicKey(pair);

      printf("Universal key received! Ready to chat!\n");

      // printVector(s);

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        if (encrypted_key_ptr[i]) freeCipherBatch2(encrypted_key_ptr[i]);
      }
      free(encrypted_key_ptr);
      continue;
    }

    if (strncmp("MSG", message, 3) == 0) {
      uint16_t *sb = malloc(sizeof(uint16_t) * MAX_SERIALISED_LEN);
      recv(socket_fd, sb, sizeof(uint16_t) * MAX_SERIALISED_LEN, 0);

      CipherBatch *cb = deserializeBatch(sb);
      char *decrypted = decryptBatch(cb, s);

      if (*decrypted == '\0') {
        free(decrypted);
        freeCipherBatch(cb);
        continue;
      }

      printf("Client%s: %s\n", message + 3, decrypted);
    
      free(decrypted);
      freeCipherBatch(cb);

      continue;
    }
    //printf("%s", message);
  }
  return NULL;
}

void *write_messages(void* arg) {
  int socket_fd = *(int *)arg;
  char *message = malloc(MAX_MSG_LEN);
  char buff[64] = "\0";

  while (1) {
    fgets(message, MAX_MSG_LEN, stdin);

    if (strncmp(message, "EXIT", 4) == 0) {
      snprintf(buff, sizeof(buff), "EXIT");
      write(socket_fd, buff, strlen(buff));
      break;
    }

    char *new_line = strchr(message, '\n');
    if (new_line != NULL) {
      *new_line = '\0';
    }

    CipherBatch *cb = encryptBatch(message, pair);
    uint16_t *sb = serializeBatch(cb);

    snprintf(buff, sizeof(buff), "MSG%d", id);
    write(socket_fd, buff, strlen(buff));
    usleep(10000);
    send(socket_fd, sb, sizeof(uint16_t) * MAX_SERIALISED_LEN, 0);

    free(sb);
    //freeCipherBatch(cb);
  }
  free(message);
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
  struct hostent *he = gethostbyname(LOCALHOST);
  if (he == NULL) {
    fprintf(stderr, "Failed to resolve hostname %s\n", LOCALHOST);
    exit(1);
  }
  memcpy(&server_address.sin_addr, he->h_addr_list[0], he->h_length);
  // inet_pton(AF_INET, LOCALHOST, &server_address.sin_addr);
  // now connect to the server
  int connection = connect(socket_fd, (struct sockaddr*)&server_address, sizeof(server_address));
  assert(connection >= 0);

  // create 2 threads to do read and write operations
  recv_all(socket_fd, &id, sizeof(int));

  pthread_create(&read_thread, NULL, read_messages, (void *)&socket_fd);
  pthread_create(&write_thread, NULL, write_messages, (void *)&socket_fd);

  sleep(1);  // 1 second delay

  if (!is_first_client) {
    printf("Generating temporary keys and requesting universal key...\n");
    generateKeys();
    write_public_key_cmd(socket_fd, id);
    usleep(10000);
    send_all(socket_fd, public_key, 16515 * sizeof(uint16_t));
    printf("Sent public key, waiting for universal key...\n");
  }

  //pthread_join(read_thread, &thread_return);
  pthread_join(write_thread, &thread_return);
  pthread_cancel(read_thread);
  pthread_join(read_thread, NULL);


  close(socket_fd);
  if (private_key) {
    bzero(private_key, sizeof(uint16_t) * 129);
    free(private_key);
  }
  if (public_key) {
    bzero(public_key, sizeof(uint16_t) * 16515);
    free(public_key);
  }
  freeVector(s);
  freeKeyPair(pair);
  freeMatrix(A);
}