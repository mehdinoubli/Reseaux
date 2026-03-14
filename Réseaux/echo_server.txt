#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>

#define BUF_SIZE 1024

int main(int argc, char *argv[]) {

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <address> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    struct addrinfo hints, *res;
    struct sockaddr_storage cliaddr;
    socklen_t cli_len;
    char buf[BUF_SIZE];
    char service[NI_MAXSERV], host[NI_MAXHOST];
    int listenfd, connfd;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags    = AI_PASSIVE;

    if (getaddrinfo(argv[1], argv[2], &hints, &res) != 0) {
        perror("getaddrinfo");
        exit(EXIT_FAILURE);
    }

    listenfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (listenfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    if (bind(listenfd, res->ai_addr, res->ai_addrlen) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    if (listen(listenfd, 5) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(res);

    printf("Echo server listening...\n");

    while (1) {
        cli_len = sizeof(cliaddr);
        connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &cli_len);
        if (connfd < 0) continue;

        getnameinfo((struct sockaddr *)&cliaddr, cli_len,
                    host, sizeof(host),
                    service, sizeof(service),
                    NI_NUMERICHOST | NI_NUMERICSERV);

        printf("Connection from %s %s\n", host, service);

        ssize_t n;
        while ((n = read(connfd, buf, BUF_SIZE)) > 0) {
            write(connfd, buf, n);
        }

        printf("Connection terminated\n");
        close(connfd);
    }

    return 0;
}
