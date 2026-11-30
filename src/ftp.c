#include "ftp.h"
#include "url.h"

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <errno.h>
#include <arpa/inet.h>
#include <unistd.h>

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

            if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {

                fprintf(stderr, "FTP command send timed out\n");

            } else {

                fprintf(stderr, "Failed to send FTP command\n");
            }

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

            if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {

                fprintf(stderr, "FTP response timed out\n");

            } else {

                fprintf(stderr, "Failed to receive FTP response\n");
            }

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

        // Request password if not provided
    if (password == NULL) {

        password = getpass("FTP password: ");

        if (password == NULL) {

            fprintf(stderr, "Failed to read FTP password\n");
            return -1;
        }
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

int ftpChangeDirectory(int sockfd, const char *path) {

    char command[FTP_COMMAND_SIZE];
    char response[FTP_RESPONSE_SIZE];
    char directory[MAX_URL_LENGTH];

    const char *start = path;
    const char *slash;

    while ((slash = strchr(start, '/')) != NULL) {

        size_t directoryLength = slash - start;

        if (directoryLength == 0 || directoryLength >= sizeof(directory)) {

            fprintf(stderr, "Invalid directory length\n");
            return -1;
        }

        // Extract directory
        memcpy(directory, start, directoryLength);
        directory[directoryLength] = '\0';

        // Decode directory
        if (decodeURL(directory) != 0) {

            fprintf(stderr, "Invalid encoded directory\n");
            return -1;
        }

        // Build command
        int length = snprintf(command, sizeof(command), "CWD %s", directory);

        if (length < 0 || length >= (int) sizeof(command)) {

            fprintf(stderr, "Invalid directory command\n");
            return -1;
        }

        if (ftpSendCommand(sockfd, command) != 0) {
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

    // Find passive mode parameters
    const char *start = strchr(response, '(');

    if (start == NULL) {

        fprintf(stderr, "Invalid passive mode response\n");
        return -1;
    }

    int h1, h2, h3, h4, p1, p2;
    int end = 0;

    // Extract IP address and port components
    if (sscanf(start, "(%3d,%3d,%3d,%3d,%3d,%3d)%n", &h1, &h2, &h3, &h4, &p1, &p2, &end) != 6 || end == 0) {

        fprintf(stderr, "Invalid passive mode parameters\n");
        return -1;
    }

    // Validate parameters
    if (h1 < 0 || h1 > 255 || h2 < 0 || h2 > 255 || h3 < 0 || h3 > 255 || h4 < 0 || h4 > 255 || p1 < 0 || p1 > 255 || p2 < 0 || p2 > 255) {

        fprintf(stderr, "Invalid passive mode values\n");
        return -1;
    }

    // Calculate port
    *port = p1 * 256 + p2;

    if (*port == 0) {

        fprintf(stderr, "Invalid passive mode port\n");
        return -1;
    }

    // Build IP address
    char ip[INET_ADDRSTRLEN];

    snprintf(ip, sizeof(ip), "%d.%d.%d.%d", h1, h2, h3, h4);

    if (inet_pton(AF_INET, ip, address) != 1) {

        fprintf(stderr, "Invalid passive mode IP address\n");
        return -1;
    }

    return 0;
}

int ftpDownload(int controlSocket, int dataSocket, const char *path, const char *filename) {

    char command[FTP_COMMAND_SIZE];
    char response[FTP_RESPONSE_SIZE];
    char buffer[FTP_DATA_SIZE];

    size_t totalBytes = 0;
    int result = -1;

    // Create local file
    FILE *file = fopen(filename, "wbx");

    if (file == NULL) {
        perror("fopen()");
        close(dataSocket);
        return -1;
    }

    // Build RETR command
    int length = snprintf(command, sizeof(command), "RETR %s", path);

    if (length < 0 || length >= (int) sizeof(command)) {

        fprintf(stderr, "Invalid file path length\n");
        goto cleanup;
    }

    // Request file
    if (ftpSendCommand(controlSocket, command) != 0) {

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

            if (errno == EAGAIN || errno == EWOULDBLOCK) {

                fprintf(stderr, "FTP data transfer timed out\n");

            } else {

                perror("recv()");
            }

            goto cleanup;
        }

        if (bytes == 0) {

            break;
        }

        if (fwrite(buffer, 1, bytes, file) != (size_t) bytes) {

            fprintf(stderr, "Failed to write file\n");
            goto cleanup;
        }

        totalBytes += bytes;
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

    if (result != 0) {

        if (remove(filename) != 0) {

            perror("remove()");
        }
    }

    return result;
}