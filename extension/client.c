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
#include "vectors.c"

// #define LOCALHOST "2.tcp.eu.ngrok.io"
// #define PORT 16144

// #include "vectors.c"

// 1 - create a socket using socket()
// 2 - populate the fields in sockaddr_in to represent the server address
// 3 - connect to the server by connect()
// 4 - send and receive data by read()/write()
// 5 - to do: implement multithreading by pthreads to allow the client to
//            simultaneously listen to server broadcasts and send messages

int is_first_client = 0;
int id;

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

  return s;
}

uint16_t* serializePublicKey(keyPair* pair) {
  int matrixElements = pair->A->nrows * pair->A->ncols;
  int size = 3 + matrixElements + pair->b->dim; // nrows + ncols + dim + matrix data + vector data

  printf("DEBUG: Serializing - matrix elements: %d, vector dim: %d, total size: %d\n",
           matrixElements, pair->b->dim, size);
  printf("DEBUG: Expected size should be 16515, actual calculated: %d\n", size);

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

  printf("DEBUG: Deserializing - nrows: %d, ncols: %d\n", nrows, ncols);

  Matrix* A = createMatrix(nrows, ncols);
  for (int col = 0; col < ncols; col++) {
    for (int row = 0; row < nrows; row++) {
      A->columns[col]->data[row] = binary[idx++];
    }
  }

  uint16_t dim = binary[idx++];
  printf("DEBUG: Deserializing - vector dim: %d\n", dim);

  Vector* b = makeEmptyVector(dim);
  for (int i = 0; i < dim; i++) {
    b->data[i] = binary[idx++];
  }

  printf("DEBUG: Deserialized - matrix: %d x %d, vector: %d\n", A->nrows, A->ncols, b->dim);

  keyPair* pair = malloc(sizeof(keyPair));
  pair->A = A;
  pair->b = b;

  return pair;
}

void generateKeys() {
  s = genSecret(128);
  A = genPublicMatrix(128, 128);
  pair = genKeyPair(A, s);

  printf("DEBUG: Generated secret dim = %d\n", s->dim);
  printf("DEBUG: Generated matrix = %d x %d\n", A->nrows, A->ncols);
  printf("DEBUG: Generated keypair vector dim = %d\n", pair->b->dim);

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
  static int initialized = 0;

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

      printf("DEBUG: Key data:");
      // printMatrix(pair->A);
      // printf("---------------------------------------------------------------------------\n");
      printVector(pair->b);
      printf("---------------------------------------------------------------------------\n");
      printVector(s);

      continue;
    }

    // if (!initialized && !is_first_client) {
    //   printf("Generating temporary keys and requesting universal key...\n");
    //   generateKeys();
    //   write_public_key_cmd(socket_fd, id);
    //   send(socket_fd, public_key, 16515 * sizeof(uint16_t), 0);
    //   printf("Sent public key, waiting for universal key...\n");
    //   initialized = 1;
    // }

    // if (strncmp("HOLD", message, 4) == 0) {
    //   input_hold = 1;
    //   printf("[🔒 Key handshake in progress... input disabled]\n");
    // } else if (strncmp("UNHOLD", message, 6) == 0) {
    //   input_hold = 0;
    //   printf("[🔓 Key handshake complete. You may now chat.]\n");
    // // } else if (strncmp("CREATE_KEY", message, 10) == 0) {
    // //   generateKeys();

    if (strncmp("PUBKEY:", message, 7) == 0 && is_first_client) {
      int from_id = atoi(message + 7);
      printf("Received public key from client %d, encrypting universal key...\n", from_id);

      uint16_t* other_public_key = malloc(16515 * sizeof(uint16_t));
      recv(socket_fd, other_public_key, 16515 * sizeof(uint16_t), 0);

      keyPair* other_pair = deserializePublicKey(other_public_key);

      printf("DEBUG: My private key dim = %d\n", s->dim);
      printf("DEBUG: My matrix A: %d x %d\n", A->nrows, A->ncols);
      printf("DEBUG: Other public key matrix: %d x %d\n", other_pair->A->nrows, other_pair->A->ncols);
      printf("DEBUG: Other public key vector dim = %d\n", other_pair->b->dim);

      printf("DEBUG: About to call encrypt16...\n");
      CipherBatch** encrypted_key_ptr = encrypt16(private_key, other_pair, NUM_CIPHER_BATCHES);
      // CipherBatch* encrypted_key = *encrypted_key_ptr;

      char buff[32];
      snprintf(buff, sizeof(buff), "EKEY%d", from_id);
      write(socket_fd, buff, strlen(buff));
      usleep(10000);

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        FlatCipherBatch flat = serializeCipherBatch(encrypted_key_ptr[i]);
        send(socket_fd, &flat, sizeof(FlatCipherBatch), 0);
      }

      printf("Sent encrypted universal key to client %d\n", from_id);

      free(other_public_key);
      continue;
    }

    if (strncmp("EKEY", message, 4) == 0 && !is_first_client) {
      printf("Receiving encrypted universal key...\n");

      printf("DEBUG: Client - Entering EKEY block.\n");
      printf("DEBUG: Client - Size of CipherBatch: %zu bytes\n", sizeof(CipherBatch));
      printf("DEBUG: Client - Total bytes to malloc: %zu bytes\n", NUM_CIPHER_BATCHES * sizeof(CipherBatch));

      CipherBatch** encrypted_key_ptr = malloc(NUM_CIPHER_BATCHES * sizeof(CipherBatch*));

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        FlatCipherBatch flat;
        ssize_t received = recv(socket_fd, &flat, sizeof(FlatCipherBatch), MSG_WAITALL);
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

      // Decrypt all batches
      uint16_t** decrypted_batches = decrypt16(encrypted_key_ptr, s, NUM_CIPHER_BATCHES);

      // Debug: Check what each batch contains
      printf("DEBUG: First few batches content:\n");
      for (int i = 0; i < (NUM_CIPHER_BATCHES < 5 ? NUM_CIPHER_BATCHES : 5); i++) {
        printf("DEBUG: Batch %d: %d\n", i, decrypted_batches[i][0]);
      }

      // Each batch should decrypt to 1 element of the original private key
      // Total elements = NUM_CIPHER_BATCHES (should be 129: 1 for dim + 128 for secret)
      int total_elements = NUM_CIPHER_BATCHES;
      printf("DEBUG: Total elements expected: %d\n", total_elements);

      // Concatenate all decrypted batches into a single array
      uint16_t* decrypted_private_key = malloc(total_elements * sizeof(uint16_t));

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        // Each batch should decrypt to exactly 1 element
        decrypted_private_key[i] = decrypted_batches[i][0];

        // Free the individual batch
        free(decrypted_batches[i]);
      }

      // Free the array of pointers
      free(decrypted_batches);

      printf("DEBUG: Reconstructed key first 10 elements: ");
      for(int i = 0; i < 10 && i < total_elements; i++) {
        printf("%d ", decrypted_private_key[i]);
      }
      printf("\n");

      // Continue with the rest of your code...
      if (s) {
        free(s->data);
        free(s);
      }
      if (pair) {
        free(pair);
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

      printf("DEBUG: Key data:");
      // printMatrix(pair->A);
      // printf("---------------------------------------------------------------------------\n");
      printVector(pair->b);
      printf("---------------------------------------------------------------------------\n");
      printVector(s);

      // Clean up encrypted batches
      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        if (encrypted_key_ptr[i]) freeCipherBatch2(encrypted_key_ptr[i]);
      }
      free(encrypted_key_ptr);
      continue;
    }

    if (strncmp("MSG", message, 3) == 0) {
      uint16_t *sb = malloc(sizeof(uint16_t) * MAX_SERIALISED_LEN);
      ssize_t received = recv(socket_fd, sb, sizeof(uint16_t) * MAX_SERIALISED_LEN, 0);

      CipherBatch *cb = deserializeBatch(sb);
      printCipherBatch(cb);
      char *decrypted = decryptBatch(cb, s);

      if (*decrypted == '\0') {
        continue;
      }

      printf("%s\n", decrypted);
    
      free(decrypted);
      freeCipherBatch(cb);
      continue;
    }


    //
    //
    // if (strncmp("EKEY", message, 4) == 0 && !is_first_client) {
    //   printf("Receiving encrypted universal key...\n");
    //
    //   printf("DEBUG: Client - Entering EKEY block.\n");
    //   printf("DEBUG: Client - Size of CipherBatch: %zu bytes\n", sizeof(CipherBatch));
    //   printf("DEBUG: Client - Total bytes to malloc: %zu bytes\n", 129 * sizeof(CipherBatch));
    //
    //   CipherBatch** encrypted_key_ptr = malloc(NUM_CIPHER_BATCHES * sizeof(CipherBatch*));
    //
    //   for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
    //     FlatCipherBatch flat;
    //     ssize_t received = recv(socket_fd, &flat, sizeof(FlatCipherBatch), MSG_WAITALL);
    //     if (received != sizeof(FlatCipherBatch)) {
    //       fprintf(stderr, "ERROR: Expected %zu bytes, received %zd\n", sizeof(FlatCipherBatch), received);
    //       for (int j = 0; j < i; j++) {
    //         if (encrypted_key_ptr[j]) free(encrypted_key_ptr[j]);
    //       }
    //       free(encrypted_key_ptr);
    //       return NULL;
    //     }
    //
    //     encrypted_key_ptr[i] = deserializeCipherBatch(&flat);
    //   }
    //
    //   uint16_t** decrypted_key_ptr = decrypt16(encrypted_key_ptr, s, NUM_CIPHER_BATCHES);
    //   uint16_t* decrypted_private_key = *decrypted_key_ptr;
    //
    //   printf("DEBUG: Decrypted key first 10 elements: ");
    //   for(int i = 0; i < 10; i++) {
    //     printf("%d ", decrypted_private_key[i]);
    //   }
    //   printf("\n");
    //
    //   // Also check the total size
    //   printf("DEBUG: Expected private key size: %d elements\n", 1 + 128);
    //
    //   if (s) {
    //     free(s->data);
    //     free(s);
    //   }
    //   if (pair) {
    //     free(pair);
    //   }
    //
    //   s = deserializePrivateKey(decrypted_private_key);
    //   pair = genKeyPair(A, s);
    //
    //   if (private_key) {
    //     free(private_key);
    //   }
    //   private_key = decrypted_private_key;
    //
    //   if (public_key) {
    //     free(public_key);
    //   }
    //   public_key = serializePublicKey(pair);
    //
    //   printf("Universal key received! Ready to chat!\n");
    //
    //   printf("DEBUG: Key data:");
    //   // printMatrix(pair->A);
    //   // printf("---------------------------------------------------------------------------\n");
    //   // printVector(pair->b);
    //   // printf("---------------------------------------------------------------------------\n");
    //   printVector(s);
    //
    //   for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
    //     if (encrypted_key_ptr[i]) free(encrypted_key_ptr[i]);
    //   }
    //   free(encrypted_key_ptr);
    //   continue;
    // }

    printf("%s", message);
  }
  return NULL;
}



void *write_messages(void* arg) {
  int socket_fd = *(int *)arg;
  char *message = malloc(MAX_MSG_LEN);
  char buff[64] = "\0";

  while (1) {
    fgets(message, MAX_MSG_LEN, stdin);

    if (strncmp(message, "exit", 4) == 0) {
      break;
    }

    char *new_line = strchr(message, '\n');
    if (new_line != NULL) {
      *new_line = '\0';
    }

    printf("DEBUG: Before encrypt\n");

    CipherBatch *cb = encryptBatch(message, pair);
    printf("DEBUG: Before serialize\n");
    //printCipherBatch(cb);
    uint16_t *sb = serializeBatch(cb);
    printf("DEBUG: After encrypt/serialize\n");


    snprintf(buff, sizeof(buff), "MSG");
    write(socket_fd, buff, strlen(buff));
    usleep(10000);
    send(socket_fd, sb, sizeof(uint16_t) * MAX_SERIALISED_LEN, 0);

    printf("DEBUG: Before free");
    //free(sb);
    //freeCipherBatch(cb);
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

  recv(socket_fd, &id, sizeof(int), 0);

  printf("DEBUG: My ID is %d, is_first_client is %d\n", id, is_first_client);

  pthread_create(&read_thread, NULL, read_messages, (void *)&socket_fd);
  pthread_create(&write_thread, NULL, write_messages, (void *)&socket_fd);

  sleep(1);  // 1 second delay

  printf("DEBUG: After delay - is_first_client = %d\n", is_first_client);

  if (!is_first_client) {
    printf("Generating temporary keys and requesting universal key...\n");
    generateKeys();
    write_public_key_cmd(socket_fd, id);
    usleep(10000);
    ssize_t sent = send(socket_fd, public_key, 16515 * sizeof(uint16_t), MSG_NOSIGNAL);
    printf("DEBUG: Client sent %zd bytes (expected %zu)\n", sent, 16515 * sizeof(uint16_t));
    printf("Sent public key, waiting for universal key...\n");
  }

  pthread_join(read_thread, &thread_return);
  pthread_join(write_thread, &thread_return);
  //
  // usleep(100000); // 100ms delay
  //
  // if (!is_first_client) {
  //   printf("DEBUG: I should send public key now\n");
  //   printf("Generating temporary keys and requesting universal key...\n");
  //   generateKeys();
  //   write_public_key_cmd(socket_fd, id);
  //   send(socket_fd, public_key, 16515 * sizeof(uint16_t), 0);
  //   printf("Sent public key, waiting for universal key...\n");
  // }

  close(socket_fd);
  if (private_key) {
    bzero(private_key, sizeof(uint16_t) * 129);
    free(private_key);
  }
  if (public_key) {
    bzero(public_key, sizeof(uint16_t) * 16515);
    free(public_key);
  }
}