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

// 1 - create a socket using socket()
// 2 - populate the fields in sockaddr_in to represent the server address
// 3 - connect to the server by connect()
// 4 - send and receive data by read()/write()
// 5 - to do: implement multithreading by pthreads to allow the client to
//            simultaneously listen to server broadcasts and send messages

static int terminate = 0;

void *read_messages(void *arg) {
  int socket_fd = *(int *)arg;

  // now read broadcasted messages
  char message[MAX_MSG_LEN] = "\0";

  while (1) {
    read(socket_fd, message, MAX_MSG_LEN);
    printf("%s", message);

    if (terminate) {
      break;
    }
  }
  return NULL;
}

void *write_messages(void* arg) {
  int socket_fd = *(int *)arg;

  char message[MAX_MSG_LEN] = "\0";

  while (1) {
    fgets(message, MAX_MSG_LEN, stdin);

    write(socket_fd, message, MAX_MSG_LEN);

    if (strncmp(message, "exit", 4) == 0) {
      terminate = 1;
      break;
    }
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
