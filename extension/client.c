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

// 1 - create a socket using socket()
// 2 - populate the fields in sockaddr_in to represent the server address
// 3 - connect to the server by connect()
// 4 - send and receive data by send()/recv()
// 5 - to do: implement multithreading by pthreads to allow the client to
//            simultaneously listen to server broadcasts and send messages

int main() {
  // first create an ipv4 tcp/ip socket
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
  int connection = connect(socket_fd, &server_address, sizeof(server_address));
  assert(connection >= 0);

  // now read input messages
  char message[MAX_MSG_LEN] = "\0";
  printf("Send your messages:\n");

  while (1) {
    fgets(message, sizeof(message), stdin);

    if (strcmp(message, "exit") == 0) {
      break;
    }

    // send to server
    ssize_t sent = write(socket_fd, message, strlen(message));
    assert(sent >= 0);
  }

  // closing connection
  close(socket_fd);
}
