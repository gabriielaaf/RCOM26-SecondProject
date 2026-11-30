#ifndef FTP_H
#define FTP_H

#define FTP_RESPONSE_SIZE 4096
#define FTP_COMMAND_SIZE 2048

int ftpSendCommand(int sockfd, const char *command);
int ftpReadResponse(int sockfd, char *response);

int ftpLogin(int sockfd, const char *user, const char *password);

#endif