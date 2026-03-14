#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>

#define BUF_SIZE 1024

void reap_children(int sig) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int main(int argc, char *argv[]) {

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <address> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    struct addrinfo hints, *res;
    struct sockaddr_storage cliaddr;
    socklen_t cli_len;
    char buf[BUF_SIZE];
    char host[NI_MAXHOST], serv[NI_MAXSERV];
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

    if (listen(listenfd, 10) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(res);

    /* Avoid zombie processes */
    signal(SIGCHLD, reap_children);

    printf("Concurrent echo server listening...\n");

    while (1) {
        cli_len = sizeof(cliaddr);
        connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &cli_len);
        if (connfd < 0)
            continue;

        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            close(connfd);
            continue;
        }

        if (pid == 0) {  /* Child */
            close(listenfd);  // child doesn't accept others

            getnameinfo((struct sockaddr *)&cliaddr, cli_len,
                        host, sizeof(host),
                        serv, sizeof(serv),
                        NI_NUMERICHOST | NI_NUMERICSERV);

            printf("Connection from %s %s (PID %d)\n",
                   host, serv, getpid());

            ssize_t n;
            while ((n = read(connfd, buf, BUF_SIZE)) > 0) {
                write(connfd, buf, n);
            }

            printf("Connection terminated (PID %d)\n", getpid());
            close(connfd);
            exit(0);
        }

        /* Parent */
        close(connfd);   // REQUIRED by the exercise
    }
}
