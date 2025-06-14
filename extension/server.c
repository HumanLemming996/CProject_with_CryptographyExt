#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>

#define PORT 15000
#define MAX_MSG_LEN 1024
#define LOCALHOST "127.0.0.1"
#define BACKLOG 10

// 1 - create a socket using socket()
// 2 - define the server_address and client_address variables
// 3 - bind the socket to the server address using bind()
// 4 - listen for connections using listen()
// 5 - accept connections using accept()
// 6 - send and receive data by read()/write()
// 7 - to do: implement multithreading by pthreads to allow for each thread
//            to process each connected client

int main() {
  // first create an ipv4 tcp socket
  int server_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  assert(server_socket_fd >= 0);

  // then populate the server address through the sockaddr_in struct
  // port 15000 arbitrarily chosen as the port for communication for this ap
  struct sockaddr_in server_address, client_address;
  server_address.sin_port = htons(PORT); // convert port from little endian to big endian
  server_address.sin_family = AF_INET;
  // accept any inbound connections
  server_address.sin_addr.s_addr = INADDR_ANY;

  // binding socket to address
  int binding = bind(server_socket_fd, &server_address, sizeof(server_address));
  assert(binding >= 0);

  // start listening with a defined backlog
  int listening = listen(server_socket_fd, BACKLOG);
  assert(listening >= 0);

  // gather information about the client address and then accept
  int client_address_size = sizeof(client_address);
  int client_socket_fd = accept(server_socket_fd, &client_address, &client_address_size);
  assert(client_socket_fd >= 0);

  // now read in the message sent by the client
  char message[MAX_MSG_LEN] = "\0";

  while (1) {
    ssize_t received = read(client_socket_fd, message, MAX_MSG_LEN);

    if (strncmp(message, "exit", 4) == 0) {
      printf("client has disconnected");
      break;
    }

    printf("%s", message);
  }

  // closing the sockets
  close(client_socket_fd);
  close(server_socket_fd);
}