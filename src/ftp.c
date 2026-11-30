#include "ftp.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <errno.h>

int ftpSendCommand(int sockfd, const char *command) {

    char buffer[FTP_COMMAND_SIZE];

    if (strpbrk(command, "\r\n") != NULL) {

        fprintf(stderr, "Invalid FTP command\n");
        return -1;
    }

    int length = snprintf(buffer, sizeof(buffer), "%s\r\n", command);

    if (length < 0 || length >= (int) sizeof(buffer)) {

        fprintf(stderr, "Invalid command length\n");
        return -1;
    }

    size_t total = 0;

    while (total < (size_t) length) {

        ssize_t bytes = send(sockfd, buffer + total,
                             length - total, MSG_NOSIGNAL);

        if (bytes < 0 && errno == EINTR) {
            continue;
        }

        if (bytes <= 0) {
            fprintf(stderr, "Failed to send FTP command\n");
            return -1;
        }

        total += bytes;
    }

    return 0;
}

static int ftpReadLine(int sockfd, char *buffer) {

    size_t total = 0;

    while (total < FTP_RESPONSE_SIZE - 1) {

        ssize_t bytes = recv(sockfd, buffer + total, 1, 0);

        if (bytes < 0 && errno == EINTR) {

            continue;
        }

        if (bytes <= 0) {

            fprintf(stderr, "Failed to receive FTP response\n");
            return -1;
        }

        total++;

        if (buffer[total - 1] == '\n') {

            buffer[total] = '\0';
            return 0;
        }
    }

    fprintf(stderr, "FTP response too long\n");

    return -1;
}

int ftpReadResponse(int sockfd, char *response) {

    if (ftpReadLine(sockfd, response) != 0) {

        return -1;
    }

    printf("%s", response);

    if (strlen(response) < 4 || strspn(response, "0123456789") != 3 || (response[3] != ' ' && response[3] != '-')) {

        fprintf(stderr, "Invalid FTP response\n");
        return -1;
    }

    char code[4];

    memcpy(code, response, 3);
    code[3] = '\0';

    int responseCode = (code[0] - '0') * 100 + (code[1] - '0') * 10 + (code[2] - '0');

    if (response[3] == '-') {

        do {

            if (ftpReadLine(sockfd, response) != 0) {

                return -1;
            }

            printf("%s", response);

        } while (strncmp(response, code, 3) != 0 || response[3] != ' ');
    }

    return responseCode;
}

int ftpLogin(int sockfd, const char *user, const char *password) {
    
    char command[FTP_COMMAND_SIZE];
    char response[FTP_RESPONSE_SIZE];

    // Send username
    int length = snprintf(command, sizeof(command), "USER %s", user);

    if (length < 0 || length >= (int) sizeof(command)) {

        fprintf(stderr, "Invalid username length\n");
        return -1;
    }

    if (ftpSendCommand(sockfd, command) != 0) {

        return -1;
    }

    int code = ftpReadResponse(sockfd, response);

    // Already authenticated
    if (code == 230) {

        return 0;
    }

    // Password required
    if (code != 331) {

        fprintf(stderr, "FTP username rejected\n");
        return -1;
    }

    // Send password
    length = snprintf(command, sizeof(command), "PASS %s", password);

    if (length < 0 || length >= (int) sizeof(command)) {

        fprintf(stderr, "Invalid password length\n");
        return -1;
    }

    if (ftpSendCommand(sockfd, command) != 0) {

        return -1;
    }

    code = ftpReadResponse(sockfd, response);

    if (code != 230) {
        
        fprintf(stderr, "FTP authentication failed\n");
        return -1;
    }

    return 0;
}