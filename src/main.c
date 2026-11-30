#include <stdio.h>
#include "url.h"

int main(int argc, char *argv[]) {
    
    if (argc != 2) {

        fprintf(stderr, "Usage: %s <ftp-url>\n", argv[0]);
        return 1;
    }

    URL url;

    if (parseURL(argv[1], &url) != 0) {

        return 1;
    }

    printf("User:     %s\n", url.user);
    printf("Password: [hidden]\n");
    printf("Host:     %s\n", url.host);
    printf("Path:     %s\n", url.path);
    printf("Filename: %s\n", url.filename);

    return 0;
}