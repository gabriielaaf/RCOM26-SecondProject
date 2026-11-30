#ifndef FTP_H
#define FTP_H

#define FTP_RESPONSE_SIZE 4096
#define FTP_COMMAND_SIZE 2048
#define FTP_DATA_SIZE 8192

#include <netinet/in.h>

int ftpSendCommand(int sockfd, const char *command);
int ftpReadResponse(int sockfd, char *response);

int ftpLogin(int sockfd, const char *user, const char *password);

int ftpSetBinaryMode(int sockfd);

int ftpEnterPassiveMode(int sockfd, struct in_addr *address, int *port);

int ftpDownload(int controlSocket, int dataSocket, const char *path, const char *filename);

int ftpChangeDirectory(int sockfd, const char *path);

#endif