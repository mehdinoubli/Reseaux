#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#define BUF_SIZE 128

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <server_address> <port> <command>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    struct addrinfo hints, *res;
    int sockfd;
    char buffer[BUF_SIZE];

    /* Prepare getaddrinfo hints */
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;        // IPv4 or IPv6
    hints.ai_socktype = SOCK_DGRAM;     // UDP

    if (getaddrinfo(argv[1], argv[2], &hints, &res) != 0) {
        perror("getaddrinfo");
        exit(EXIT_FAILURE);
    }

    /* Create UDP socket */
    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    /* Send command (one character) */
    sendto(sockfd, argv[3], 1, 0,
           res->ai_addr, res->ai_addrlen);

    /* Receive response (if any) */
    int n = recvfrom(sockfd, buffer, BUF_SIZE - 1, 0, NULL, NULL);
    if (n > 0) {
        buffer[n] = '\0';
        printf("%s\n", buffer);
    }

    freeaddrinfo(res);
    close(sockfd);
    return 0;
}
