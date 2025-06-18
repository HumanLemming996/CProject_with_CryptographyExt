#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "chat_utilities.h"
#include "vectors.c"

// 1 - create a socket using socket()
// 2 - populate the fields in sockaddr_in to represent the server address
// 3 - connect to the server by connect()
// 4 - send and receive data by read()/write()
// 5 - to do: implement multithreading by pthreads to allow the client to
//            simultaneously listen to server broadcasts and send messages
static int terminate = 0;
Secret s;

keyPair *saveKey() {
    keyPair *keyP = malloc(sizeof(keyPair));
    // Dimensions
    int nrows = 8;
    int ncols = 8;

    // Allocate Matrix A
    Matrix *A = malloc(sizeof(Matrix));
    A->nrows = nrows;
    A->ncols = ncols;
    A->columns = malloc(ncols * sizeof(Vector*));

    // The matrix data as columns of Vectors
    int matrix_data[8][8] = {
        {624, 969, 292, 589, 339, 902, 619, 288},
        {152, 799, 226, 395, 512, 790, 624, 729},
        {640, 775, 200, 856, 932, 222, 178, 936},
        {794, 371, 482, 665, 956, 293, 778, 838},
        {995, 988, 471, 342, 452, 246, 160, 17},
        {619, 422, 648, 974, 612, 341, 1009, 362},
        {844, 863, 382, 827, 959, 790, 917, 95},
        {491, 153, 453, 777, 620, 703, 829, 506}
    };

    // Allocate each column Vector and fill data
    for (int j = 0; j < ncols; ++j) {
        A->columns[j] = malloc(sizeof(Vector));
        A->columns[j]->dim = nrows;
        A->columns[j]->data = malloc(nrows * sizeof(int));
        for (int i = 0; i < nrows; ++i) {
            A->columns[j]->data[i] = matrix_data[i][j];
        }
    }

    // Allocate Vector b
    Vector *b = malloc(sizeof(Vector));
    b->dim = 8;
    b->data = malloc(8 * sizeof(int));
    int b_data[8] = {41, 233, 256, 162, 935, 529, 335, 994};
    for (int i = 0; i < 8; ++i) {
        b->data[i] = b_data[i];
    }

    // Initialize keyPair
    keyP->A = A;
    keyP->b = b;
    // keyPair kp;
    // kp.A = A;
    // kp.b = b;
    //
    // Free memory
    // for (int j = 0; j < A->ncols; ++j) {
    //     free(A->columns[j]->data);
    //     free(A->columns[j]);
    // }
    // free(A->columns);
    // free(A);
    //
    // free(b->data);
    // free(b);

    return keyP;
    // keyP = &kp;
}


void saveSecret() {
  Secret sec = malloc(sizeof(Vector));
  sec->dim = 8;
  sec->data = malloc(sec->dim * sizeof(int));
  sec->data[0] = 357;
  sec->data[1] = 19;
  sec->data[2] = 74;
  sec->data[3] = 601;
  sec->data[4] = 505;
  sec->data[5] = 481;
  sec->data[6] = 636;
  sec->data[7] = 852;

  s = sec;
}


void *read_messages(void *arg) {
  saveSecret();
  int socket_fd = *(int *)arg;

  while (1) {
    // read(socket_fd, message, MAX_MSG_LEN);
    // printf("%s", message);

    uint16_t *sb = malloc(sizeof(uint16_t) * MAX_SERIALISED_LEN);
    ssize_t received = recv(socket_fd, sb, sizeof(uint16_t) * MAX_SERIALISED_LEN, 0);

    CipherBatch *cb = deserializeBatch(sb);
    char *message = decryptBatch(cb, s);

    printf("%s\n", message);
    // now read broadcasted messages
    //char message[MAX_MSG_LEN] = "\0";

    free(message);
    freeCipherBatch(cb);
  }
  return NULL;
}

void *write_messages(void* arg) {
  keyPair *keyP = saveKey();
  int socket_fd = *(int *)arg;
  char *message = malloc(MAX_MSG_LEN);

  while (1) {
    fgets(message, MAX_MSG_LEN, stdin);

    if (strncmp(message, "exit", 4) == 0) {
      break;
    }

    char *new_line = strchr(message, '\n');
    if (new_line != NULL) {
      *new_line = '\0';
    }

    CipherBatch *cb = encryptBatch(message, keyP);
    uint16_t *sb = serializeBatch(cb);
    // int size = (cb->numBits) + (cb->u->dim) + 2;
    int size = 24;

    send(socket_fd, sb, sizeof(uint16_t) * MAX_SERIALISED_LEN, 0);

    free(sb);
    freeCipherBatch(cb);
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

  // closing connection
  close(socket_fd);
}
