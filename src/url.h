#ifndef URL_H
#define URL_H

#define MAX_URL_LENGTH 1024
#define FTP_PORT 21

typedef struct {
    char user[MAX_URL_LENGTH];
    char password[MAX_URL_LENGTH];
    int hasPassword;
    char host[MAX_URL_LENGTH];
    int port;
    char rawPath[MAX_URL_LENGTH];
    char path[MAX_URL_LENGTH];
    char filename[MAX_URL_LENGTH];
} URL;

int decodeURL(char *text);

int parseURL(const char *input, URL *url);

#endif