#ifndef FTP_H
#define FTP_H

#include <netinet/in.h>

#define FTP_RESPONSE_SIZE 4096
#define FTP_COMMAND_SIZE 2048
#define FTP_DATA_SIZE 8192

int ftpSendCommand(int sockfd, const char *command);

int ftpReadResponse(int sockfd, char *response);

int ftpLogin(int sockfd, const char *user, const char *password);

int ftpChangeDirectory(int sockfd, const char *path);

int ftpSetBinaryMode(int sockfd);

int ftpEnterPassiveMode(int sockfd, struct in_addr *address, int *port);

int ftpDownload(int controlSocket, int dataSocket, const char *filename);

#endif