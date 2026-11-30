#include "connection.h"

#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>

#define SOCKET_TIMEOUT 10

int resolveHost(const char *hostname, struct in_addr *address) {

    if (hostname == NULL || address == NULL) {
        fprintf(stderr, "Invalid DNS arguments\n");
        return -1;
    }

    struct hostent *host = gethostbyname(hostname);

    if (host == NULL) {
        herror("DNS resolution failed");
        return -1;
    }

    if (host->h_addrtype != AF_INET || host->h_length != (int) sizeof(*address) || host->h_addr_list == NULL || host->h_addr_list[0] == NULL) {

        fprintf(stderr, "No valid IPv4 address found\n");
        return -1;
    }

    memcpy(address, host->h_addr_list[0], sizeof(*address));

    return 0;
}

static int configureTimeouts(int sockfd) {

    struct timeval timeout = {
        .tv_sec = SOCKET_TIMEOUT,
        .tv_usec = 0
    };

    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {

        perror("Receive timeout configuration");
        return -1;
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {

        perror("Send timeout configuration");
        return -1;
    }

    return 0;
}

int connectTCP(struct in_addr address, int port) {

    if (port < 1 || port > 65535) {
        fprintf(stderr, "Invalid TCP port\n");
        return -1;
    }

    struct sockaddr_in server_addr = {0};

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr = address;
    server_addr.sin_port = htons(port);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0) {
        perror("socket()");
        return -1;
    }

    if (configureTimeouts(sockfd) != 0) {
        close(sockfd);
        return -1;
    }

    if (connect(sockfd, (struct sockaddr *) &server_addr,
                sizeof(server_addr)) < 0) {

        if (errno == EINPROGRESS || errno == ETIMEDOUT) {
            fprintf(stderr, "TCP connection timed out\n");
        } else {
            perror("connect()");
        }

        close(sockfd);
        return -1;
    }

    return sockfd;
}