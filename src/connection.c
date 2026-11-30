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

    struct hostent *host = gethostbyname(hostname);

    if (host == NULL) {

        herror("DNS resolution failed");
        return -1;
    }

    memcpy(address, host->h_addr_list[0], sizeof(struct in_addr));

    return 0;
}

static int configureTimeouts(int sockfd) {

    struct timeval timeout;

    timeout.tv_sec = SOCKET_TIMEOUT;
    timeout.tv_usec = 0;

    // Receive timeout
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout)) < 0) {

        perror("Failed to configure receive timeout");
        return -1;
    }

    // Send timeout
    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO,
                   &timeout, sizeof(timeout)) < 0) {

        perror("Failed to configure send timeout");
        return -1;
    }

    return 0;
}

int connectTCP(struct in_addr address, int port) {

    struct sockaddr_in server_addr = {0};

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr = address;
    server_addr.sin_port = htons(port);

    // Create TCP socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0) {

        perror("socket()");
        return -1;
    }

    // Configure socket timeouts
    if (configureTimeouts(sockfd) != 0) {

        close(sockfd);
        return -1;
    }

    // Establish TCP connection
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