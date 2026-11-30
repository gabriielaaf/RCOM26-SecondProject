# FTP Download Application

## Overview

This project was developed for the Computer Networks (RCOM)
course at the Faculty of Engineering of the University of Porto
(FEUP).

The application implements an FTP client in C, using Berkeley
Sockets and the TCP/IP protocol stack, to download a single
file from an FTP server.

The implementation follows the FTP protocol described in
RFC 959 and supports a subset of the FTP URL syntax defined
in RFC 1738.

## Features

- FTP URL parsing and validation
- Percent-encoded URL decoding
- DNS resolution using `gethostbyname()`
- TCP control and data connections
- Anonymous and authenticated FTP sessions
- Interactive password input
- Custom FTP server ports
- Multiline FTP response handling
- Remote directory navigation
- Passive mode (PASV)
- Binary file transfers
- Socket timeouts
- Protection against overwriting existing files
- Automatic removal of incomplete files on handled errors
- Error handling and resource management

## Project Structure

```text
.
├── examples/
│   ├── clientTCP.c
│   └── getip.c
├── src/
│   ├── connection.c
│   ├── connection.h
│   ├── ftp.c
│   ├── ftp.h
│   ├── main.c
│   ├── url.c
│   └── url.h
├── .gitignore
├── Makefile
└── README.md
```

## Architecture

The application is divided into four main modules:

| Module | Responsibility |
|--------|----------------|
| `main` | Application execution and resource coordination |
| `url` | FTP URL parsing, validation and decoding |
| `connection` | DNS resolution, TCP connections and socket timeouts |
| `ftp` | FTP commands, responses, authentication and file transfer |

The `examples` directory contains the reference implementations
provided for the laboratory assignment.

## Requirements

- Linux
- GCC
- GNU Make
- Network access to an FTP server

No additional external libraries are required.

## Compilation

To compile the application, run:

```bash
make
```

This generates an executable named `download`.

To remove the generated executable:

```bash
make clean
```

## Usage

```bash
./download <ftp-url>
```

Supported URL format:

```text
ftp://[user[:password]@]host[:port]/path[;type=i]
```

If no credentials are provided, anonymous authentication is used.

If a username is provided without a password, the application
requests it when required by the server.

The downloaded file is stored in the current working directory.

## Usage Examples

### Anonymous authentication

```bash
./download ftp://example.com/pub/file.txt
```

### Authenticated access

```bash
./download ftp://username:password@example.com/file.txt
```

### Interactive password input

```bash
./download ftp://username@example.com/file.txt
```

### Custom server port

```bash
./download ftp://127.0.0.1:2121/file.txt
```

### Encoded URL

```bash
./download ftp://example.com/pub/hello%20world.txt
```

### Explicit binary transfer

```bash
./download 'ftp://example.com/file.txt;type=i'
```

## FTP Communication

The application performs the following operations:

1. Parse and validate the FTP URL.
2. Resolve the server hostname.
3. Establish the TCP control connection.
4. Receive the server welcome message.
5. Authenticate using USER and PASS.
6. Navigate to the remote directory using CWD.
7. Select binary transfer mode using TYPE I.
8. Request passive mode using PASV.
9. Establish the TCP data connection.
10. Request the file using RETR.
11. Receive and save the file.
12. Confirm successful transfer completion.
13. Terminate the FTP session using QUIT.
14. Release allocated resources.

## Testing

The application was tested locally using a Python FTP server
based on `pyftpdlib`.

| Test | Result |
|------|--------|
| Anonymous authentication | Passed |
| Interactive password input | Passed |
| Text file download | Passed |
| Binary file download | Passed |
| Empty file download | Passed |
| File integrity verification | Passed |
| Remote directory navigation | Passed |
| Percent-encoded URLs | Passed |
| Invalid credentials | Passed |
| Invalid FTP URLs | Passed |
| Nonexistent remote file | Passed |
| Existing local file protection | Passed |
| Socket receive timeout | Passed |
| Multiline FTP responses | Passed |

File integrity was verified using `cmp` and `sha256sum`.

Wireshark was used to inspect the FTP control and data
connections, TCP handshakes, sequence numbers,
acknowledgements and connection termination.

## Limitations

- IPv4 connections only.
- Passive FTP mode only.
- Binary file transfers only.
- One file per execution.
- Files are downloaded to the current working directory.
- Existing local files are not overwritten.
- Socket operations have a timeout of 10 seconds.
- The data connection uses the control server IP if the
  PASV response announces a different address.
- FTP communication is unencrypted.

## References

- [RFC 959 - File Transfer Protocol](https://www.rfc-editor.org/rfc/rfc959)
- [RFC 1738 - Uniform Resource Locators](https://www.rfc-editor.org/rfc/rfc1738)
- [Wireshark](https://www.wireshark.org/)
- RCOM Laboratory Assignment 2