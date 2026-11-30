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

    // Parse FTP URL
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

    // Resolve hostname
    struct in_addr address;

    if (resolveHost(url.host, &address) != 0) {
        return 1;
    }

    printf("IP Address: %s\n", inet_ntoa(address));

    // Establish control connection
    int controlSocket = connectTCP(address, url.port);

    if (controlSocket < 0) {
        return 1;
    }

    int result = 1;

    char response[FTP_RESPONSE_SIZE];

    printf("TCP connection established successfully\n");

    // Receive welcome message
    int code = ftpReadResponse(controlSocket, response);

    if (code == 120) {
        code = ftpReadResponse(controlSocket, response);
    }

    if (code != 220) {

        fprintf(stderr, "FTP welcome response failed\n");
        goto cleanup;
    }

    // Authenticate
    if (ftpLogin(controlSocket, url.user,
                 url.hasPassword ? url.password : NULL) != 0) {

        goto cleanup;
    }

    printf("FTP authentication successful\n");

    // Navigate to file directory
    if (ftpChangeDirectory(controlSocket, url.rawPath) != 0) {
        goto cleanup;
    }

    // Set binary mode
    if (ftpSetBinaryMode(controlSocket) != 0) {
        goto cleanup;
    }

    // Enter passive mode
    struct in_addr dataAddress;
    int dataPort;

    if (ftpEnterPassiveMode(controlSocket, &dataAddress, &dataPort) != 0) {
        goto cleanup;
    }

    // Keep the data connection on the same host as the control connection
    if (dataAddress.s_addr != address.s_addr) {

        fprintf(stderr, "Ignoring different PASV address; using control server IP\n");

        dataAddress = address;
    }

    printf("Data IP Address: %s\n", inet_ntoa(dataAddress));
    printf("Data Port: %d\n", dataPort);

    // Establish data connection
    int dataSocket = connectTCP(dataAddress, dataPort);

    if (dataSocket < 0) {

        fprintf(stderr, "Failed to establish FTP data connection\n");
        goto cleanup;
    }

    printf("Data connection established successfully\n");

    // Download file
    if (ftpDownload(controlSocket, dataSocket, url.filename) != 0) {
        goto cleanup;
    }

    // Terminate FTP session
    if (ftpSendCommand(controlSocket, "QUIT") != 0 ||
        ftpReadResponse(controlSocket, response) != 221) {

        fprintf(stderr, "Failed to terminate FTP session\n");
        goto cleanup;
    }

    result = 0;

cleanup:

    close(controlSocket);

    return result;
}