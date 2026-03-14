#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#define WORKERS 4
#define BUF_SIZE 128

int sockfd;

void sigterm_handler(int sig) {
    printf("[PID %d] exiting\n", getpid());
    close(sockfd);
    exit(0);
}

int main(int argc, char *argv[]) {
    struct addrinfo hints, *res;
    struct sockaddr_storage cliaddr;
    socklen_t cli_len;
    char buf[BUF_SIZE];
    char host[NI_MAXHOST], serv[NI_MAXSERV];

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <address> <port>\n", argv[0]);
        exit(1);
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;      // IPv4 + IPv6
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(argv[1], argv[2], &hints, &res) != 0) {
        perror("getaddrinfo");
        exit(1);
    }

    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd < 0) {
        perror("socket");
        exit(1);
    }

    if (bind(sockfd, res->ai_addr, res->ai_addrlen) < 0) {
        perror("bind");
        exit(1);
    }

    freeaddrinfo(res);

    signal(SIGTERM, sigterm_handler);

    printf("Server parent PID: %d\n", getpid());

    /* ===== PRE-FORK ===== */
    for (int i = 0; i < WORKERS; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            exit(1);
        }

        if (pid == 0) {   // Child
            while (1) {
                cli_len = sizeof(cliaddr);
                ssize_t n = recvfrom(sockfd, buf, BUF_SIZE - 1, 0,
                                     (struct sockaddr *)&cliaddr, &cli_len);
                if (n <= 0) continue;

                buf[n] = '\0';

                getnameinfo((struct sockaddr *)&cliaddr, cli_len,
                            host, sizeof(host),
                            serv, sizeof(serv),
                            NI_NUMERICHOST | NI_NUMERICSERV);

                printf("[PID %d] %ld bytes from %s:%s\n",
                       getpid(), n, host, serv);

                if (buf[0] == 'q') {
                    printf("[PID %d] termination requested\n", getpid());
                    kill(0, SIGTERM);   // kill process group
                }

                time_t now = time(NULL);
                struct tm *tm = localtime(&now);
                char reply[64];

                if (buf[0] == 't') {
                    strftime(reply, sizeof(reply), "%H:%M:%S", tm);
                    sendto(sockfd, reply, strlen(reply), 0,
                           (struct sockaddr *)&cliaddr, cli_len);
                } else if (buf[0] == 'd') {
                    strftime(reply, sizeof(reply), "%Y-%m-%d", tm);
                    sendto(sockfd, reply, strlen(reply), 0,
                           (struct sockaddr *)&cliaddr, cli_len);
                } else if (buf[0] != 'q') {
                    char *msg = "Command not supported";
                    sendto(sockfd, msg, strlen(msg), 0,
                           (struct sockaddr *)&cliaddr, cli_len);
                }
            }
        }
    }

    /* Parent does nothing */
    while (1) pause();
}
