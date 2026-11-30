#include "url.h"

#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

static int hexToInt(char c) {

    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;

    return -1;
}

int decodeURL(char *text) {

    char *read = text;
    char *write = text;

    while (*read != '\0') {

        unsigned char c = (unsigned char) *read++;

        if (c == '%') {

            if (read[0] == '\0' || read[1] == '\0') {
                return -1;
            }

            int high = hexToInt(read[0]);
            int low = hexToInt(read[1]);

            if (high < 0 || low < 0) {
                return -1;
            }

            c = (unsigned char) (high * 16 + low);

            read += 2;
        }

        if (c < 32 || c == 127) {
            return -1;
        }

        *write++ = (char) c;
    }

    *write = '\0';

    return 0;
}

static int copyPart(char *dest, const char *start, size_t length) {

    if (length >= MAX_URL_LENGTH) {
        return -1;
    }

    memcpy(dest, start, length);
    dest[length] = '\0';

    return 0;
}

static int parseCredentials(const char *start, const char *at, URL *url) {

    // Anonymous authentication
    if (at == NULL) {

        strcpy(url->user, "anonymous");
        strcpy(url->password, "anonymous@");

        url->hasPassword = 1;

        return 0;
    }

    const char *colon = memchr(start, ':', at - start);
    const char *userEnd = colon != NULL ? colon : at;

    // Extract username
    if (userEnd == start ||
        copyPart(url->user, start, userEnd - start) != 0) {

        fprintf(stderr, "Invalid username\n");
        return -1;
    }

    // Extract optional password
    url->hasPassword = colon != NULL;
    url->password[0] = '\0';

    if (colon != NULL &&
        copyPart(url->password, colon + 1, at - colon - 1) != 0) {

        fprintf(stderr, "Password too long\n");
        return -1;
    }

    // Decode credentials
    if (decodeURL(url->user) != 0 ||
        decodeURL(url->password) != 0) {

        fprintf(stderr, "Invalid encoded credentials\n");
        return -1;
    }

    return 0;
}

static int parseHost(const char *start, const char *slash, URL *url) {

    const char *separator = memchr(start, ':', slash - start);

    const char *hostEnd = separator != NULL ? separator : slash;

    // Extract and validate hostname
    if (hostEnd == start ||
        copyPart(url->host, start, hostEnd - start) != 0 ||
        url->host[strspn(url->host,
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")] != '\0') {

        fprintf(stderr, "Invalid host\n");
        return -1;
    }

    // Default FTP port
    url->port = FTP_PORT;

    // Extract optional port
    if (separator != NULL) {

        const char *portStart = separator + 1;

        if (portStart == slash ||
            portStart + strspn(portStart, "0123456789") != slash) {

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

    return 0;
}

static int parsePath(const char *path, URL *url) {

    // Preserve original path
    if (copyPart(url->rawPath, path, strlen(path)) != 0) {

        fprintf(stderr, "File path too long\n");
        return -1;
    }

    // Extract optional transfer type
    char *type = strchr(url->rawPath, ';');

    if (type != NULL) {

        if (strcasecmp(type, ";type=i") != 0) {

            fprintf(stderr, "Unsupported FTP transfer type\n");
            return -1;
        }

        *type = '\0';
    }

    // Validate path components
    if (url->rawPath[0] == '\0' ||
        url->rawPath[0] == '/' ||
        strstr(url->rawPath, "//") != NULL) {

        fprintf(stderr, "Invalid file path\n");
        return -1;
    }

    // Decode path
    strcpy(url->path, url->rawPath);

    if (decodeURL(url->path) != 0) {

        fprintf(stderr, "Invalid encoded file path\n");
        return -1;
    }

    // Extract filename from original path
    const char *filename = strrchr(url->rawPath, '/');

    strcpy(url->filename,
           filename == NULL ? url->rawPath : filename + 1);

    // Decode and validate local filename
    if (decodeURL(url->filename) != 0 ||
        url->filename[0] == '\0' ||
        strchr(url->filename, '/') != NULL ||
        strcmp(url->filename, ".") == 0 ||
        strcmp(url->filename, "..") == 0) {

        fprintf(stderr, "Invalid filename\n");
        return -1;
    }

    return 0;
}

int parseURL(const char *input, URL *url) {

    // Validate protocol
    if (input == NULL || url == NULL ||
        strncasecmp(input, "ftp://", 6) != 0) {

        fprintf(stderr, "Invalid FTP URL\n");
        return -1;
    }

    const char *start = input + 6;
    const char *slash = strchr(start, '/');

    // Validate file path
    if (slash == NULL || slash[1] == '\0') {

        fprintf(stderr, "Missing file path\n");
        return -1;
    }

    // Locate credentials
    const char *at = memchr(start, '@', slash - start);

    if (parseCredentials(start, at, url) != 0) {
        return -1;
    }

    if (at != NULL) {
        start = at + 1;
    }

    // Parse hostname and port
    if (parseHost(start, slash, url) != 0) {
        return -1;
    }

    // Parse file path and filename
    return parsePath(slash + 1, url);
}