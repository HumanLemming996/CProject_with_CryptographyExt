
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include "chat_utilities.h"
#include "vectors.h"

// 1 - create a socket using socket()
// 2 - define the server_address and client_address variables
// 3 - bind the socket to the server address using bind()
// 4 - listen for connections using listen()
// 5 - accept connections using accept()
// 6 - send and receive data by read()/write()
// 7 - to do: implement multithreading by pthreads to allow for each thread
//            to process each connected client

typedef struct {
  int socket_fd;
  struct sockaddr_in address;
  int id;
} client_t;


static client_t *clients[MAX_CLIENTS];
static pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;
static int client_count = 0;
static int client_id_counter = 0;
static int server_socket_fd;


void add_client(client_t *client) {
  pthread_mutex_lock(&clients_mutex);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (!clients[i]) {
      clients[i] = client;
      client_count++;
      break;
    }
  }

  pthread_mutex_unlock(&clients_mutex);
}

void remove_client(int id) {
  pthread_mutex_lock(&clients_mutex);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id == id) {
      clients[i] = NULL;
      client_count--;
      break;
    }
  }

  pthread_mutex_unlock(&clients_mutex);
}

void broadcast_cipher(uint16_t *message, int sender_id) {
  pthread_mutex_lock(&clients_mutex);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id != sender_id) {
      int size = MAX_SERIALISED_LEN * sizeof(uint16_t);
      send(clients[i]->socket_fd, message, size, 0);
    }
  }

  pthread_mutex_unlock(&clients_mutex);
}

void broadcast_message(char *message, int sender_id) {
  pthread_mutex_lock(&clients_mutex);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id != sender_id) {
      ssize_t sent = write(clients[i]->socket_fd, message, strlen(message));
    }
  }

  pthread_mutex_unlock(&clients_mutex);
}

void forward_to_client(int target_id, const char *message) {
  pthread_mutex_lock(&clients_mutex);
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id == target_id) {
      write(clients[i]->socket_fd, message, strlen(message));
      break;
    }
  }
  pthread_mutex_unlock(&clients_mutex);
}

void send_to_client(int target_id, CipherBatch **message) {
  pthread_mutex_lock(&clients_mutex);
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id == target_id) {
      for (int j = 0; j < NUM_CIPHER_BATCHES; j++) {
        FlatCipherBatch flat = serializeCipherBatch(message[j]);
        send(clients[i]->socket_fd, &flat, sizeof(FlatCipherBatch), 0);
      }
      break;
    }
  }
  pthread_mutex_unlock(&clients_mutex);
}

void send_to_client_PB(int target_id, uint16_t *message) {
  pthread_mutex_lock(&clients_mutex);
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id == target_id) {
      send(clients[i]->socket_fd, message, 16515 * sizeof(uint16_t), 0);
      break;
    }
  }
  pthread_mutex_unlock(&clients_mutex);
}

void *handle_client(void *arg) {
  client_t *client = (client_t *) arg;
  char message[MAX_MSG_LEN];
  char broadcast_buffer[MAX_MSG_LEN + 50];

  printf("Client %d connected\n",client->id);


  snprintf(broadcast_buffer, sizeof(broadcast_buffer),
           "Server: Client %d joined the chat\n", client->id);

  broadcast_message(broadcast_buffer, client->id);

  while(1) {
    memset(message, 0, MAX_MSG_LEN);
    ssize_t received = read(client->socket_fd, message, MAX_MSG_LEN - 1);

    if (received <= 0) {
      printf("Client %d disconnected\n", client->id);
      break;
    }

    message[strcspn(message, "\n")] = '\0';

    if (strncmp(message, "EXIT", 4) == 0) {
      printf("Client %d requested to disconnect\n", client->id);
      break;
    }

    if (strncmp(message, "PUBKEY:", 7) == 0) {
      uint16_t* other_public_key = malloc(16515 * sizeof(uint16_t));
      ssize_t received_bytes = recv(client->socket_fd, other_public_key, 16515 * sizeof(uint16_t), 0);

      if (received_bytes != 16515 * sizeof(uint16_t)) {
        printf("Error: Expected %zu bytes, received %zd bytes\n",
               16515 * sizeof(uint16_t), received_bytes);
        free(other_public_key);
        continue;
      }

      printf("Server: Successfully received %zd bytes of public key data\n", received_bytes);

      forward_to_client(0, message);
      usleep(10000);
      send_to_client_PB(0, other_public_key);

      free(other_public_key);
      continue;
    }

    if (strncmp(message, "EKEY", 4) == 0) {
      int target_id = atoi(message + 4);

      CipherBatch** encrypted_key_ptr = malloc(NUM_CIPHER_BATCHES * sizeof(CipherBatch*));

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        FlatCipherBatch flat;
        ssize_t rcvd = recv(client->socket_fd, &flat, sizeof(FlatCipherBatch), MSG_WAITALL);
        if (rcvd != sizeof(FlatCipherBatch)) {
          fprintf(stderr, "Error: Expected %zu bytes for FlatCipherBatch, got %zd\n", sizeof(FlatCipherBatch), rcvd);
          for (int j = 0; j < i; j++) freeCipherBatch2(encrypted_key_ptr[j]);
          free(encrypted_key_ptr);
          continue;
        }

        encrypted_key_ptr[i] = deserializeCipherBatch(&flat);
      }

      forward_to_client(target_id, message);
      usleep(10000);
      send_to_client(target_id, encrypted_key_ptr);

      for (int i = 0; i < NUM_CIPHER_BATCHES; i++) {
        freeCipherBatch2(encrypted_key_ptr[i]);
      }
      free(encrypted_key_ptr);
      continue;
    }

    if (strncmp(message, "MSG", 3) == 0) {
      int size = MAX_SERIALISED_LEN *sizeof(uint16_t);
      uint16_t *encrypted = malloc(size);
      recv(client->socket_fd, encrypted, size, 0);
      

      printf("Debug: Received message\n");

      if (received <= 0) {
      printf("Client %d disconnected\n", client->id);
      break;
      }

      printf("Received %zd bytes", received);

      broadcast_message(message, client->id);
      broadcast_cipher(encrypted, client->id);
    }
  }

  snprintf(broadcast_buffer, sizeof(broadcast_buffer),
           "Server: Client %d left the chat\n", client->id);

  broadcast_message(broadcast_buffer, client->id);

  close(client->socket_fd);

  remove_client(client->id);
  close(server_socket_fd);

  free(client);

  return NULL;
}
//
// bool universal_key_handshake(int first_user) {
//   if (first_user < 0 || clients[first_user] == NULL) {
//     fprintf(stderr, "Handshake error: Invalid first user\n");
//     return 0;
//   }
//
//   int initiator_fd = clients[first_user]->socket_fd;
//   write(initiator_fd, "GEN_UKEY", strlen("GEN_UKEY"));
//
// }

int main() {
  // initialising thread and mutex
  pthread_t thread;
  pthread_mutex_init(&clients_mutex, NULL);

  server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  // first create an ipv4 tcp socket

  assert(server_socket_fd >= 0);

  // then populate the server address through the sockaddr_in struct
  // port 15000 arbitrarily chosen as the port for communication for this ap
  struct sockaddr_in server_address, client_address;
  int opt = 1;
  setsockopt(server_socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt,sizeof(opt));
  server_address.sin_port = htons(PORT); // convert port from little endian to big endian
  server_address.sin_family = AF_INET;
  // accept any inbound connections
  server_address.sin_addr.s_addr = INADDR_ANY;

  // binding socket to address
  int binding = bind(server_socket_fd, (struct sockaddr *) &server_address, sizeof(server_address));
  assert(binding >= 0);

  // start listening with a defined backlog
  int listening = listen(server_socket_fd, BACKLOG);
  assert(listening >= 0);

  printf("chat server running\n");

  while (1) {
    // gather information about the client address and then accept

    // if (!ukey_flag && client_count > 0) {
    //   int first_user = -1;
    //   for (int i = 0; i < MAX_CLIENTS; i++) {
    //     if (clients[i]) {
    //       first_user = i;
    //       break;
    //     }
    //   }
    //   broadcast_message("HOLD", -1);
    //   if (universal_key_handshake(first_user)) {
    //     broadcast_message("UNHOLD", -1);
    //   } else {
    //     close(server_socket_fd);
    //   }

      socklen_t client_address_size = sizeof(client_address);
      int client_socket_fd = accept(server_socket_fd, (struct sockaddr *) &client_address, &client_address_size);
      assert(client_socket_fd >= 0);

      // adding the client to the list of known clients
      client_t *client = (client_t*)malloc(sizeof(client_t));
      assert(client!= NULL);
      client->socket_fd = client_socket_fd;
      client->address = client_address;
      client->id = client_id_counter++;
      add_client(client);
      send(client->socket_fd, &(client->id), sizeof(int), 0);

      if (client_count == 1) {
        printf("DEBUG: Sending FIRST_CLIENT to client %d\n", client->id);
        write(client->socket_fd, "FIRST_CLIENT", MAX_MSG_LEN);
      }

      // create a thread to handle the client
      pthread_create(&thread, NULL, handle_client, client);

      // detach thread so it gets automatically destroyed when client leaves
      pthread_detach(thread);

      printf("new client ip: %s\n", inet_ntoa(client_address.sin_addr));
    }

    // closing the socket
    close(server_socket_fd);

}



