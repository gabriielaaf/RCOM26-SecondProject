#include "connection.h"
#include <netdb.h>
#include <stdio.h>
#include <string.h>

#include <sys/socket.h>
#include <unistd.h>

int resolveHost(const char *hostname, struct in_addr *address) {
    struct hostent *host = gethostbyname(hostname);

    if (host == NULL) {
        herror("DNS resolution failed");
        return -1;
    }

    memcpy(address, host->h_addr_list[0], sizeof(struct in_addr));

    return 0;
}

int connectTCP(struct in_addr address, int port) {
    
    struct sockaddr_in server_addr = {0};

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr = address;
    server_addr.sin_port = htons(port);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0) {

        perror("socket()");
        return -1;
    }

    if (connect(sockfd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {

        perror("connect()");
        close(sockfd);
        return -1;
    }

    return sockfd;
}