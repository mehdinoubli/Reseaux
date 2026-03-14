#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netdb.h>

#define BUF_SIZE 128

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <address> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    struct addrinfo hints, *res;
    int sockfd;
    struct sockaddr_storage client_addr;
    socklen_t client_len;
    char buffer[BUF_SIZE];
    char host[NI_MAXHOST], service[NI_MAXSERV];

    /* -------- Address resolution -------- */
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;        // IPv4 or IPv6
    hints.ai_socktype = SOCK_DGRAM;     // UDP
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(argv[1], argv[2], &hints, &res) != 0) {
        perror("getaddrinfo");
        exit(EXIT_FAILURE);
    }

    /* -------- Socket creation -------- */
    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    /* -------- Bind socket -------- */
    if (bind(sockfd, res->ai_addr, res->ai_addrlen) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(res);

    printf("UDP time server listening on %s:%s\n", argv[1], argv[2]);

    /* -------- Multiplexing setup -------- */
    fd_set readfds;
    int maxfd = (sockfd > STDIN_FILENO) ? sockfd : STDIN_FILENO;

    /* -------- Main loop -------- */
    while (1) {
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);          // Network
        FD_SET(STDIN_FILENO, &readfds);    // Terminal

        select(maxfd + 1, &readfds, NULL, NULL, NULL);

        /* ===== Command from network ===== */
        if (FD_ISSET(sockfd, &readfds)) {
            client_len = sizeof(client_addr);

            int n = recvfrom(sockfd, buffer, BUF_SIZE, 0,
                             (struct sockaddr *)&client_addr, &client_len);

            if (n <= 0)
                continue;

            getnameinfo((struct sockaddr *)&client_addr, client_len,
                        host, sizeof(host),
                        service, sizeof(service),
                        NI_NUMERICHOST | NI_NUMERICSERV);

            printf("%d bytes from %s:%s\n", n, host, service);

            char cmd = buffer[0];
            time_t now = time(NULL);
            struct tm *tm_info;
            char response[BUF_SIZE];

            if (cmd == 't') {
                tm_info = localtime(&now);
                strftime(response, sizeof(response), "%I:%M:%S %p", tm_info);
                sendto(sockfd, response, strlen(response), 0,
                       (struct sockaddr *)&client_addr, client_len);

            } else if (cmd == 'd') {
                tm_info = localtime(&now);
                strftime(response, sizeof(response), "%Y-%m-%d", tm_info);
                sendto(sockfd, response, strlen(response), 0,
                       (struct sockaddr *)&client_addr, client_len);

            } else if (cmd == 'q') {
                printf("Exiting...\n");
                break;

            } else {
                printf("Command %c not supported\n", cmd);
            }
        }

        /* ===== Command from terminal ===== */
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            char input[2];
            read(STDIN_FILENO, input, 2);  // command + '\n'
            char cmd = input[0];

            time_t now = time(NULL);
            struct tm *tm_info;
            char response[BUF_SIZE];

            if (cmd == 't') {
                tm_info = localtime(&now);
                strftime(response, sizeof(response), "%I:%M:%S %p", tm_info);
                printf("%s\n", response);

            } else if (cmd == 'd') {
                tm_info = localtime(&now);
                strftime(response, sizeof(response), "%Y-%m-%d", tm_info);
                printf("%s\n", response);

            } else if (cmd == 'q') {
                printf("Exiting...\n");
                break;

            } else {
                printf("Command %c not supported\n", cmd);
            }
        }
    }

    close(sockfd);
    return 0;
}
