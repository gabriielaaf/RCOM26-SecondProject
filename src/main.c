#include <stdio.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "url.h"
#include "connection.h"
#include "ftp.h"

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
    printf("Port:     %d\n", url.port);

    struct in_addr address;

    if (resolveHost(url.host, &address) != 0) {

        return 1;
    }

    printf("IP Address: %s\n", inet_ntoa(address));

    int controlSocket = connectTCP(address, url.port);

    if (controlSocket < 0) {

        return 1;
    }

    printf("TCP connection established successfully\n");

    char response[FTP_RESPONSE_SIZE];

    // Receive welcome message
    if (ftpReadResponse(controlSocket, response) != 220) {

        fprintf(stderr, "FTP server rejected connection\n");
        close(controlSocket);
        return 1;
    }

    // Authenticate
    if (ftpLogin(controlSocket, url.user, url.hasPassword ? url.password : NULL) != 0) {

        close(controlSocket);
        return 1;
    }

    printf("FTP authentication successful\n");

    // Navigate to the file directory
    if (ftpChangeDirectory(controlSocket, url.rawPath) != 0) {

        close(controlSocket);
        return 1;
    }

    // Set binary mode
    if (ftpSetBinaryMode(controlSocket) != 0) {

        close(controlSocket);
        return 1;
    }

    // Enter passive mode
    struct in_addr dataAddress;
    int dataPort;

    if (ftpEnterPassiveMode(controlSocket, &dataAddress, &dataPort) != 0) {

        close(controlSocket);
        return 1;
    }

    printf("Data IP Address: %s\n", inet_ntoa(dataAddress));
    printf("Data Port: %d\n", dataPort);

    // Establish data connection
    int dataSocket = connectTCP(dataAddress, dataPort);

    if (dataSocket < 0) {
        
        close(controlSocket);
        return 1;
    }

    printf("Data connection established successfully\n");

    // Download file
    if (ftpDownload(controlSocket, dataSocket, url.filename, url.filename) != 0) {

        close(controlSocket);
        return 1;
    }

    // Send QUIT command
    if (ftpSendCommand(controlSocket, "QUIT") != 0) {

        close(controlSocket);
        return 1;
    }

    // Receive goodbye message
    if (ftpReadResponse(controlSocket, response) != 221) {

        fprintf(stderr, "Failed to terminate FTP session\n");
        close(controlSocket);
        return 1;
    }

    close(controlSocket);

    return 0;
}