#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>

#define BUF_SIZE 1024

int main(int argc, char *argv[]) {

    if ( argc != 3 ){
        fprintf(stderr, "Usage: %s <address> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    struct addrinfo hints, *res;
    int sockfd;
    char buffer[BUF_SIZE];

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_protocol = SOCK_STREAM;

    if ( getaddrinfo(argv[1], argv[2], &hints, &res) != 0 ){
        perror("getaddrinfo");
        exit(EXIT_FAILURE);
    }

    sockfd = socket(res->ai_family, res->ai_protocol, res->ai_socktype);
    if ( sockfd < 0 ){
        perror("sockfd");
        exit(EXIT_FAILURE);
    }

    if ( connect(sockfd, res->ai_addr, res->ai_addrlen) < 0 ){
        perror("connect");
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(res);

    while (1){
        if ( fgets(buffer, BUF_SIZE, stdin) == NULL ){
            break;
        }

        if ( strcmp(buffer, "Q\n") == 0) {
            break;
        }

        write(sockfd, buffer, strlen(buffer));

        ssize_t n = read(sockfd, buffer, BUF_SIZE-1);
        if ( n <= 0 ) break;

        buffer[n] = '\0';
        printf("%s", buffer);
    }
    close(sockfd);
    return 0;
}