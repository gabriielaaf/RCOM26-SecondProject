#include "connection.h"
#include <netdb.h>
#include <stdio.h>
#include <string.h>

int resolveHost(const char *hostname, struct in_addr *address) {
    struct hostent *host = gethostbyname(hostname);

    if (host == NULL) {
        herror("DNS resolution failed");
        return -1;
    }

    memcpy(address, host->h_addr_list[0], sizeof(struct in_addr));

    return 0;
}