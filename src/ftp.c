#include "ftp.h"
#include "url.h"

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <errno.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdint.h>

static int isTimeout(void) {

    return errno == EAGAIN || errno == EWOULDBLOCK;
}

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

    // Ensure the entire command is sent
    while (total < (size_t) length) {

        ssize_t bytes = send(sockfd, buffer + total,
                             (size_t) length - total, MSG_NOSIGNAL);

        if (bytes < 0 && errno == EINTR) {
            continue;
        }

        if (bytes <= 0) {

            if (bytes < 0 && isTimeout()) {

                fprintf(stderr, "FTP command send timed out\n");

            } else if (bytes < 0) {

                perror("FTP command send");

            } else {

                fprintf(stderr, "Failed to send FTP command\n");
            }

            return -1;
        }

        total += (size_t) bytes;
    }

    return 0;
}

static int ftpReadLine(int sockfd, char *buffer) {

    size_t total = 0;

    // Read one complete line
    while (total < FTP_RESPONSE_SIZE - 1) {

        ssize_t bytes = recv(sockfd, buffer + total, 1, 0);

        if (bytes < 0 && errno == EINTR) {
            continue;
        }

        if (bytes <= 0) {

            if (bytes < 0 && isTimeout()) {

                fprintf(stderr, "FTP response timed out\n");

            } else if (bytes < 0) {

                perror("FTP response receive");

            } else {

                fprintf(stderr, "FTP control connection closed\n");
            }

            return -1;
        }

        if (buffer[total] == '\0') {

            fprintf(stderr, "Invalid FTP response character\n");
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

    // Validate response format
    if (strlen(response) < 4 ||
        strspn(response, "0123456789") != 3 ||
        response[0] < '1' || response[0] > '5' ||
        (response[3] != ' ' && response[3] != '-')) {

        fprintf(stderr, "Invalid FTP response\n");
        return -1;
    }

    // Extract response code
    char code[4];

    memcpy(code, response, 3);
    code[3] = '\0';

    int responseCode = (code[0] - '0') * 100
                     + (code[1] - '0') * 10
                     + (code[2] - '0');

    // Handle multiline responses
    if (response[3] == '-') {

        do {

            if (ftpReadLine(sockfd, response) != 0) {
                return -1;
            }

            printf("%s", response);

        } while (strncmp(response, code, 3) != 0 ||
                 response[3] != ' ');
    }

    return responseCode;
}

static int ftpCommandWithArgument(int sockfd, const char *verb,
                                  const char *argument) {

    char command[FTP_COMMAND_SIZE];

    int length = snprintf(command, sizeof(command),
                          "%s %s", verb, argument);

    if (length < 0 || length >= (int) sizeof(command)) {

        fprintf(stderr, "Invalid %s command length\n", verb);
        return -1;
    }

    return ftpSendCommand(sockfd, command);
}

int ftpLogin(int sockfd, const char *user, const char *password) {

    char response[FTP_RESPONSE_SIZE];

    // Send username
    if (ftpCommandWithArgument(sockfd, "USER", user) != 0) {
        return -1;
    }

    int code = ftpReadResponse(sockfd, response);

    // Already authenticated
    if (code == 230) {
        return 0;
    }

    // Password required
    if (code != 331) {

        fprintf(stderr, "FTP username rejected or login response failed\n");
        return -1;
    }

    // Request password if not provided
    if (password == NULL) {

        password = getpass("FTP password: ");

        if (password == NULL) {

            fprintf(stderr, "Failed to read FTP password\n");
            return -1;
        }
    }

    // Send password
    if (ftpCommandWithArgument(sockfd, "PASS", password) != 0) {
        return -1;
    }

    if (ftpReadResponse(sockfd, response) != 230) {

        fprintf(stderr, "FTP authentication failed\n");
        return -1;
    }

    return 0;
}

int ftpChangeDirectory(int sockfd, const char *path) {

    char response[FTP_RESPONSE_SIZE];
    char directory[MAX_URL_LENGTH];

    const char *start = path;
    const char *slash;

    // Navigate through each directory component
    while ((slash = strchr(start, '/')) != NULL) {

        size_t length = slash - start;

        if (length == 0 || length >= sizeof(directory)) {

            fprintf(stderr, "Invalid directory length\n");
            return -1;
        }

        memcpy(directory, start, length);
        directory[length] = '\0';

        // Decode directory after separating components
        if (decodeURL(directory) != 0) {

            fprintf(stderr, "Invalid encoded directory\n");
            return -1;
        }

        if (ftpCommandWithArgument(sockfd, "CWD", directory) != 0) {
            return -1;
        }

        if (ftpReadResponse(sockfd, response) != 250) {

            fprintf(stderr, "Failed to change FTP directory\n");
            return -1;
        }

        start = slash + 1;
    }

    return 0;
}

int ftpSetBinaryMode(int sockfd) {

    char response[FTP_RESPONSE_SIZE];

    if (ftpSendCommand(sockfd, "TYPE I") != 0) {
        return -1;
    }

    if (ftpReadResponse(sockfd, response) != 200) {

        fprintf(stderr, "Failed to set binary mode\n");
        return -1;
    }

    return 0;
}

int ftpEnterPassiveMode(int sockfd, struct in_addr *address, int *port) {

    char response[FTP_RESPONSE_SIZE];

    if (ftpSendCommand(sockfd, "PASV") != 0) {
        return -1;
    }

    if (ftpReadResponse(sockfd, response) != 227) {

        fprintf(stderr, "Failed to enter passive mode\n");
        return -1;
    }

    // Locate passive mode parameters
    const char *start = strchr(response, '(');

    int values[6];
    int end = 0;

    // Extract IP address and port components
    if (start == NULL ||
        sscanf(start, "(%3d,%3d,%3d,%3d,%3d,%3d)%n",
               &values[0], &values[1], &values[2],
               &values[3], &values[4], &values[5], &end) != 6 ||
        end == 0) {

        fprintf(stderr, "Invalid passive mode response\n");
        return -1;
    }

    // Validate all six components
    for (int i = 0; i < 6; i++) {

        if (values[i] < 0 || values[i] > 255) {

            fprintf(stderr, "Invalid passive mode values\n");
            return -1;
        }
    }

    // Calculate data connection port
    *port = values[4] * 256 + values[5];

    if (*port == 0) {

        fprintf(stderr, "Invalid passive mode port\n");
        return -1;
    }

    // Build IPv4 address
    uint32_t ip = ((uint32_t) values[0] << 24) |
                  ((uint32_t) values[1] << 16) |
                  ((uint32_t) values[2] << 8) |
                   (uint32_t) values[3];

    address->s_addr = htonl(ip);

    return 0;
}

// Owns and closes dataSocket on every return path.
int ftpDownload(int controlSocket, int dataSocket, const char *filename) {

    char response[FTP_RESPONSE_SIZE];
    char buffer[FTP_DATA_SIZE];

    size_t totalBytes = 0;
    int result = -1;

    // Create local file without overwriting existing files
    FILE *file = fopen(filename, "wbx");

    if (file == NULL) {

        perror("fopen()");
        close(dataSocket);
        return -1;
    }

    // Request file
    if (ftpCommandWithArgument(controlSocket, "RETR", filename) != 0) {
        goto cleanup;
    }

    // Receive preliminary response
    int code = ftpReadResponse(controlSocket, response);

    if (code != 150 && code != 125) {

        fprintf(stderr, "FTP file request failed\n");
        goto cleanup;
    }

    // Receive file data
    while (1) {

        ssize_t bytes = recv(dataSocket, buffer, sizeof(buffer), 0);

        if (bytes < 0 && errno == EINTR) {
            continue;
        }

        if (bytes < 0) {

            if (isTimeout()) {

                fprintf(stderr, "FTP data transfer timed out\n");

            } else {

                perror("FTP data receive");
            }

            goto cleanup;
        }

        if (bytes == 0) {
            break;
        }

        if (fwrite(buffer, 1, (size_t) bytes, file) != (size_t) bytes) {

            fprintf(stderr, "Failed to write file\n");
            goto cleanup;
        }

        totalBytes += (size_t) bytes;
    }

    // Close data connection
    close(dataSocket);
    dataSocket = -1;

    // Close local file
    int fileResult = fclose(file);
    file = NULL;

    if (fileResult != 0) {

        perror("fclose()");
        goto cleanup;
    }

    // Receive final transfer response
    code = ftpReadResponse(controlSocket, response);

    if (code != 226 && code != 250) {

        fprintf(stderr, "FTP transfer failed\n");
        goto cleanup;
    }

    printf("File downloaded successfully: %s\n", filename);
    printf("Total bytes received: %zu\n", totalBytes);

    result = 0;

cleanup:

    if (file != NULL) {
        fclose(file);
    }

    if (dataSocket >= 0) {
        close(dataSocket);
    }

    // Remove incomplete file
    if (result != 0 && remove(filename) != 0) {
        perror("remove()");
    }

    return result;
}