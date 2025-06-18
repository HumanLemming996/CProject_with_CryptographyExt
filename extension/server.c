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


void broadcast_message(char *message, int sender_id) {
  pthread_mutex_lock(&clients_mutex);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id != sender_id) {
      ssize_t sent = write(clients[i]->socket_fd, message, MAX_MSG_LEN);
    }
  }

  pthread_mutex_unlock(&clients_mutex);
}

void broadcast_cipher(uint16_t *message, int sender_id) {
  pthread_mutex_lock(&clients_mutex);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (clients[i] && clients[i]->id != sender_id) {
      //ssize_t sent = write(clients[i]->socket_fd, message, MAX_MSG_LEN);
      send(clients[i]->socket_fd, message, sizeof(uint16_t) * MAX_MSG_LEN * 8, 0);
    }
  }

  pthread_mutex_unlock(&clients_mutex);
}

void *handle_client(void *arg) {
  client_t *client = (client_t *) arg;
  //char message[MAX_MSG_LEN];
  char broadcast_buffer[MAX_MSG_LEN + 50];

  printf("Client %d connected\n",client->id);


  snprintf(broadcast_buffer, sizeof(broadcast_buffer),
           "Server: Client %d joined the chat\n", client->id);

  //broadcast_message(broadcast_buffer, client->id);

  while(1) {
    //memset(message, 0, MAX_MSG_LEN);
    //ssize_t received = read(client->socket_fd, message, MAX_MSG_LEN);
    int size = sizeof(uint16_t) * MAX_MSG_LEN * 8;
    uint16_t *message = malloc(size);
    ssize_t received = -1;
    while (received < 0) {
      received = read(client->socket_fd, message, size);

    }
    printf("received");

    // if (received <= 0) {
    //   printf("Client %d disconnected\n", client->id);
    //   break;
    // }

    //message[strcspn(message, "\n")] = '\0';

    // if (strncmp(message, "exit", 4) == 0) {
    //   printf("Client %d requested to disconnect\n", client->id);
    //   break;
    // }

    // snprintf(broadcast_buffer, sizeof(broadcast_buffer),
    //          "Client %d: %s\n", client->id, message);

    //printf("Broadcasting: %s", broadcast_buffer);

    broadcast_cipher(message, client->id);

    //broadcast_message(broadcast_buffer, client->id);
  }

  snprintf(broadcast_buffer, sizeof(broadcast_buffer),
           "Server: Client %d left the chat\n", client->id);

  //broadcast_message(broadcast_buffer, client->id);

  close(client->socket_fd);

  remove_client(client->id);

  free(client);

  return NULL;
}


int main() {
  // initialising thread and mutex
  pthread_t thread;
  pthread_mutex_init(&clients_mutex, NULL);

  // first create an ipv4 tcp socket
  int server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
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


    // create a thread to handle the client
    pthread_create(&thread, NULL, handle_client, client);

    // detach thread so it gets automatically destroyed when client leaves
    pthread_detach(thread);

    printf("new client ip: %s\n", inet_ntoa(client_address.sin_addr));
  }

  // closing the socket
  close(server_socket_fd);
}
