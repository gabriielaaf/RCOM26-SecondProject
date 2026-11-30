#include "url.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

static int hexToInt(char c) {

    if (c >= '0' && c <= '9') {
        return c - '0';
    }

    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }

    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }

    return -1;
}

int decodeURL(char *text) {

    char *read = text;
    char *write = text;

    while (*read != '\0') {

        if (*read == '%') {

            if (read[1] == '\0' || read[2] == '\0') {
                return -1;
            }

            int high = hexToInt(read[1]);
            int low = hexToInt(read[2]);

            if (high < 0 || low < 0) {
                return -1;
            }

            unsigned char decoded = high * 16 + low;

            if (decoded < 32 || decoded == 127) {
                return -1;
            }

            *write++ = (char) decoded;

            read += 3;

        } else {

            unsigned char c = (unsigned char) *read;

            if (c < 32 || c == 127) {
                return -1;
            }

            *write++ = *read++;
        }
    }

    *write = '\0';

    return 0;
}

int parseURL(const char *input, URL *url) {

    // Validate protocol
    if (input == NULL || url == NULL || strncmp(input, "ftp://", 6) != 0) {

        fprintf(stderr, "Invalid FTP URL\n");
        return -1;
    }

    // Reject characters that could interfere with FTP commands
    if (strchr(input, '\r') != NULL || strchr(input, '\n') != NULL) {

        fprintf(stderr, "Invalid URL characters\n");
        return -1;
    }

    const char *start = input + 6;

    const char *slash = strchr(start, '/');
    const char *at = strchr(start, '@');

    // Validate file path
    if (slash == NULL || *(slash + 1) == '\0') {

        fprintf(stderr, "Missing file path\n");
        return -1;
    }

    // Extract credentials
    if (at != NULL && at < slash) {

        const char *colon = memchr(start, ':', at - start);

        const char *userEnd = colon != NULL ? colon : at;

        size_t userLength = userEnd - start;

        if (userLength == 0 || userLength >= MAX_URL_LENGTH) {

            fprintf(stderr, "Invalid username\n");
            return -1;
        }

        memcpy(url->user, start, userLength);
        url->user[userLength] = '\0';

        url->hasPassword = 0;
        url->password[0] = '\0';

        if (colon != NULL) {

            size_t passwordLength = at - colon - 1;

            if (passwordLength >= MAX_URL_LENGTH) {

                fprintf(stderr, "Password too long\n");
                return -1;
            }

            memcpy(url->password, colon + 1, passwordLength);
            url->password[passwordLength] = '\0';

            url->hasPassword = 1;
        }

        start = at + 1;

    } else {

        strcpy(url->user, "anonymous");
        strcpy(url->password, "anonymous@");

        url->hasPassword = 1;
    }
    
    // Decode credentials
    if (decodeURL(url->user) != 0 || decodeURL(url->password) != 0) {

        fprintf(stderr, "Invalid encoded credentials\n");
        return -1;
    }

    // Extract host and port
    const char *portSeparator = memchr(start, ':', slash - start);

    const char *hostEnd = portSeparator != NULL
                        ? portSeparator
                        : slash;

    size_t hostLength = hostEnd - start;

    if (hostLength == 0 || hostLength >= MAX_URL_LENGTH) {

        fprintf(stderr, "Invalid host\n");
        return -1;
    }

    memcpy(url->host, start, hostLength);
    url->host[hostLength] = '\0';

    if (strpbrk(url->host, "@: \t") != NULL) {

        fprintf(stderr, "Invalid host characters\n");
        return -1;
    }

    // Extract port
    url->port = FTP_PORT;

    if (portSeparator != NULL) {

        const char *portStart = portSeparator + 1;

        if (portStart == slash || portStart + strspn(portStart, "0123456789") != slash) {

            fprintf(stderr, "Invalid port\n");
            return -1;
        }

        errno = 0;
        long port = strtol(portStart, NULL, 10);

        if (errno == ERANGE || port < 1 || port > 65535) {

            fprintf(stderr, "Invalid port\n");
            return -1;
        }

        url->port = (int) port;
    }

    // Extract path
    const char *path = slash + 1;

    if (strlen(path) >= MAX_URL_LENGTH) {

        fprintf(stderr, "File path too long\n");
        return -1;
    }

    strcpy(url->rawPath, path);

    // Extract optional transfer type
    char *type = strchr(url->rawPath, ';');

    if (type != NULL) {

        if (strcmp(type, ";type=i") != 0 &&
            strcmp(type, ";type=I") != 0) {

            fprintf(stderr, "Unsupported FTP transfer type\n");
            return -1;
        }

        *type = '\0';
    }

    strcpy(url->path, url->rawPath);

    // Decode file path
    if (decodeURL(url->path) != 0) {

        fprintf(stderr, "Invalid encoded file path\n");
        return -1;
    }

    // Extract filename from original path
    const char *filename = strrchr(url->rawPath, '/');

    if (filename == NULL) {

        filename = url->rawPath;

    } else {

        filename++;
    }

    strcpy(url->filename, filename);

    // Decode filename
    if (decodeURL(url->filename) != 0) {

        fprintf(stderr, "Invalid encoded filename\n");
        return -1;
    }

    // Validate local filename
    if (url->filename[0] == '\0' ||
        strchr(url->filename, '/') != NULL ||
        strcmp(url->filename, ".") == 0 ||
        strcmp(url->filename, "..") == 0) {

        fprintf(stderr, "Invalid filename\n");
        return -1;
    }

    return 0;
}