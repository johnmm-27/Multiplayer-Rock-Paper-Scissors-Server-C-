#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>

int connect_inet(const char *host, const char *port) {
    struct addrinfo hints = {0}, *res, *rp;
    int sock;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, port, &hints, &res) != 0) {
        perror("getaddrinfo");
        return -1;
    }

    for (rp = res; rp != NULL; rp = rp->ai_next) {
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == -1) continue;

        if (connect(sock, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(sock);
    }

    freeaddrinfo(res);

    if (rp == NULL) return -1; // No connection succeeded
    return sock;
}

int listen_inet(const char *port) {
    struct addrinfo hints = {0}, *res, *rp;
    int sock;
    int yes = 1;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, port, &hints, &res) != 0) {
        perror("getaddrinfo");
        return -1;
    }

    for (rp = res; rp != NULL; rp = rp->ai_next) {
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == -1) continue;

        setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));

        if (bind(sock, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(sock);
    }

    freeaddrinfo(res);

    if (rp == NULL) return -1;

    if (listen(sock, 10) == -1) {
        perror("listen");
        close(sock);
        return -1;
    }

    return sock;
}
