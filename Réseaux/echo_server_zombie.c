#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define BUF_SIZE 1024

/* Signal handler to reap zombie children */
void reap_children(int sig) {
    int saved_errno = errno;
    int status;
    pid_t pid;
    
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        if (WIFEXITED(status)) {
            printf("Child %d exited with status %d\n", 
                   pid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("Child %d killed by signal %d\n", 
                   pid, WTERMSIG(status));
        }
    }
    
    errno = saved_errno;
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

    /* Allow address reuse */
    int optval = 1;
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    if (bind(listenfd, res->ai_addr, res->ai_addrlen) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    if (listen(listenfd, 10) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(res);

    /* Setup signal handler using sigaction (more portable) */
    struct sigaction sa;
    sa.sa_handler = reap_children;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;  /* Restart interrupted system calls */
    if (sigaction(SIGCHLD, &sa, NULL) < 0) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    printf("Concurrent echo server listening (PID %d)...\n", getpid());

    while (1) {
        cli_len = sizeof(cliaddr);
        connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &cli_len);
        
        if (connfd < 0) {
            if (errno == EINTR) {
                /* Interrupted by signal, just continue */
                continue;
            }
            perror("accept");
            continue;
        }

        pid_t pid = fork();
        
        if (pid < 0) {
            perror("fork");
            close(connfd);
            continue;
        }

        if (pid == 0) {  /* Child process */
            close(listenfd);  /* Child doesn't need listening socket */

            /* Get client information */
            int ret = getnameinfo((struct sockaddr *)&cliaddr, cli_len,
                                  host, sizeof(host),
                                  serv, sizeof(serv),
                                  NI_NUMERICHOST | NI_NUMERICSERV);
            if (ret != 0) {
                fprintf(stderr, "getnameinfo: %s\n", gai_strerror(ret));
                strcpy(host, "unknown");
                strcpy(serv, "unknown");
            }

            printf("Connection from %s port %s (PID %d)\n",
                   host, serv, getpid());

            /* Echo loop */
            ssize_t n;
            while ((n = read(connfd, buf, BUF_SIZE)) > 0) {
                if (write(connfd, buf, n) != n) {
                    perror("write");
                    break;
                }
            }

            if (n < 0) {
                perror("read");
            }

            printf("Connection terminated (PID %d)\n", getpid());
            close(connfd);
            exit(EXIT_SUCCESS);
        }

        /* Parent process */
        close(connfd);  /* Parent doesn't need client socket */
    }

    close(listenfd);
    return 0;
}