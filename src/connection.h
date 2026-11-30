#ifndef CONNECTION_H
#define CONNECTION_H

#include <netinet/in.h>

int resolveHost(const char *hostname, struct in_addr *address);

int connectTCP(struct in_addr address, int port);

#endif