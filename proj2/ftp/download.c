/*
 * download.c - FTP download application (RCOM Lab 2).
 *
 * Initial skeleton: only validates the command line and shows the URL.
 * The FTP client itself (URL parsing, DNS, TCP, FTP commands) is still to be implemented.
 *
 * Usage: download ftp://[<user>:<password>@]<host>/<url-path>
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_STR 256
#define REPLY_BUF_SIZE 4096
#define FTP_DEFAULT_PORT 21

/* Structure that holds components extracted from an FTP URL */
struct URL {
    char user[MAX_STR];
    char password[MAX_STR];
    char host[MAX_STR];
    int port;
    char path[MAX_STR];
    char filename[MAX_STR];
};

/*
 * Parses an FTP URL adhering to: ftp://[<user>:<password>@]<host>/<url-path>.
 * Returns 0 on success, or -1 on failure.
 */
int urlParser(const char *url, struct URL *parsedURL) {
    /* Clear destination struct and set default FTP control port (21) */
    memset(parsedURL, 0, sizeof(struct URL));
    parsedURL->port = FTP_DEFAULT_PORT;

    /* Check for '@' which indicates explicit user credentials */
    if (strchr(url, '@') != NULL) {
        if (sscanf(url, "ftp://%255[^:]:%255[^@]@%255[^/]/%255[^\n]",
                   parsedURL->user, parsedURL->password,
                   parsedURL->host, parsedURL->path) != 4) {
            fprintf(stderr, "Error: invalid FTP URL with credentials.\n");
            return -1;
        }
    } else {
        /* Default anonymous credentials according to FTP conventions */
        strcpy(parsedURL->user, "anonymous");
        strcpy(parsedURL->password, "anonymous@");

        if (sscanf(url, "ftp://%255[^/]/%255[^\n]",
                   parsedURL->host, parsedURL->path) != 2) {
            fprintf(stderr, "Error: invalid FTP URL.\n");
            return -1;
        }
    }

    /* Extract local filename from the last segment of the path */
    const char *last_slash = strrchr(parsedURL->path, '/');
    const char *fname = (last_slash != NULL) ? last_slash + 1 : parsedURL->path;
    if (fname[0] == '\0') {
        fprintf(stderr, "Error: URL path must specify a filename.\n");
        return -1;
    }
    strncpy(parsedURL->filename, fname, MAX_STR - 1);
    parsedURL->filename[MAX_STR - 1] = '\0';

    return 0;
}

/*
 * Resolves a hostname via DNS (gethostbyname) and writes the IPv4 string to 'ip'.
 * Returns 0 on success, or -1 on error.
 */
int getIP(const char *host, char *ip, size_t ip_size) {
    struct hostent *h = gethostbyname(host);
    if (h == NULL || h->h_addr_list[0] == NULL) {
        herror("gethostbyname()");
        return -1;
    }

    /* Convert first binary address (network byte order) to dotted-decimal IPv4 string */
    const char *addr = inet_ntoa(*((struct in_addr *) h->h_addr_list[0]));
    if (strlen(addr) >= ip_size) {
        fprintf(stderr, "Error: IP address buffer too small.\n");
        return -1;
    }

    strcpy(ip, addr);
    return 0;
}

/*
 * Creates a TCP socket and establishes a connection to the specified IPv4 and port.
 * Returns the socket descriptor on success, or -1 on error.
 */
int connectSocket(const char *ip, int port) {
    int sockfd;
    struct sockaddr_in server_addr;

    /* Initialize target address structure in network byte order */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(port);

    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        return -1;
    }

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect()");
        close(sockfd);
        return -1;
    }

    return sockfd;
}

/*
 * Reads a complete FTP reply from the control connection (supports single and multiline).
 * Appends received message into 'reply' (if not NULL) and returns status code, or -1 on error.
 */
int ftpReadReply(int sockfd, char *reply, size_t reply_size) {
    char line[1024];
    char code[4] = {0};
    int multiline = 0;
    size_t reply_len = 0;

    if (reply != NULL && reply_size > 0) {
        reply[0] = '\0';
    }

    while (1) {
        size_t i = 0;
        char c = '\0';
        ssize_t n;

        /* Read 1 byte at a time to prevent consuming bytes from future replies on the TCP stream */
        while (i < sizeof(line) - 1) {
            n = read(sockfd, &c, 1);
            if (n < 0) {
                perror("read()");
                return -1;
            }
            if (n == 0) {
                if (i == 0) {
                    fprintf(stderr, "Error: connection closed by server.\n");
                    return -1;
                }
                break;
            }
            line[i++] = c;
            if (c == '\n') {
                break;
            }
        }
        line[i] = '\0';

        /* Accumulate line in reply buffer without exceeding its capacity */
        if (reply != NULL && reply_len + i < reply_size) {
            memcpy(reply + reply_len, line, i);
            reply_len += i;
            reply[reply_len] = '\0';
        }

        if (!multiline) {
            /* First line must begin with a 3-digit status code (RFC 959) */
            if (i >= 3 &&
                isdigit((unsigned char)line[0]) &&
                isdigit((unsigned char)line[1]) &&
                isdigit((unsigned char)line[2])) {
                memcpy(code, line, 3);
                code[3] = '\0';

                /* '-' denotes multiline response; ' ' or newline indicates last line */
                if (line[3] == '-') {
                    multiline = 1;
                } else if (line[3] == ' ' || line[3] == '\r' || line[3] == '\n') {
                    return atoi(code);
                }
            } else {
                fprintf(stderr, "Error: unexpected FTP reply: %s", line);
                return -1;
            }
        } else {
            /* In multiline responses, block ends when the initial code is repeated followed by space */
            if (i >= 4 && strncmp(line, code, 3) == 0 &&
                (line[3] == ' ' || line[3] == '\r' || line[3] == '\n')) {
                return atoi(code);
            }
        }
    }
}

/*
 * Formats an FTP command printf-style, appends CRLF ("\r\n"), and ensures full transmission.
 * Returns 0 on success, or -1 on error.
 */
int ftpSendCommand(int sockfd, const char *fmt, ...) {
    char cmd[1024];
    va_list args;

    /* Reserve 2 bytes at the end of the buffer for "\r\n" */
    va_start(args, fmt);
    int len = vsnprintf(cmd, sizeof(cmd) - 2, fmt, args);
    va_end(args);

    if (len < 0 || (size_t)len >= sizeof(cmd) - 2) {
        fprintf(stderr, "Error: FTP command too long.\n");
        return -1;
    }

    /* FTP commands strictly require trailing CR + LF */
    cmd[len++] = '\r';
    cmd[len++] = '\n';
    cmd[len] = '\0';

    /* Guarantee transmission of all bytes against short writes */
    size_t total_sent = 0;
    while (total_sent < (size_t)len) {
        ssize_t n = write(sockfd, cmd + total_sent, (size_t)len - total_sent);
        if (n <= 0) {
            perror("write()");
            return -1;
        }
        total_sent += (size_t)n;
    }

    return 0;
}

/*
 * Authenticates user credentials with USER and PASS commands.
 * Returns 0 on successful authentication (code 230), or -1 on failure.
 */
int ftpLogin(int sockfd, const char *user, const char *password) {
    char reply[REPLY_BUF_SIZE];

    if (ftpSendCommand(sockfd, "USER %s", user) != 0) {
        return -1;
    }

    int code = ftpReadReply(sockfd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    /* Code 230 Some servers allow immediate login without requiring a password */
    if (code == 230) {
        return 0;
    }
    /* Code 331 indicates user name accepted, password required */
    if (code != 331) {
        fprintf(stderr, "Error: USER failed with code %d.\n", code);
        return -1;
    }

    if (ftpSendCommand(sockfd, "PASS %s", password) != 0) {
        return -1;
    }

    code = ftpReadReply(sockfd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    /* Code 230 confirms user logged in */
    if (code != 230) {
        fprintf(stderr, "Error: authentication failed (code %d).\n", code);
        return -1;
    }

    return 0;
}

/*
 * Switches the FTP transfer mode to binary (Image / TYPE I) to avoid newline translation.
 * Returns 0 on success (code 200), or -1 on error.
 */
int ftpSetBinaryMode(int sockfd) {
    char reply[REPLY_BUF_SIZE];

    if (ftpSendCommand(sockfd, "TYPE I") != 0) {
        return -1;
    }

    int code = ftpReadReply(sockfd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    /* Code 200 confirms the transfer type was accepted */
    if (code != 200) {
        fprintf(stderr, "Error: TYPE I failed with code %d.\n", code);
        return -1;
    }

    return 0;
}

/*
 * Requests passive mode (PASV) and parses the server's data IP and TCP port.
 * Expected reply format: "227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)".
 * Returns 0 on success, or -1 on error.
 */
int ftpEnterPassiveMode(int sockfd, char *data_ip, size_t ip_size, int *data_port) {
    char reply[REPLY_BUF_SIZE];

    if (ftpSendCommand(sockfd, "PASV") != 0) {
        return -1;
    }

    int code = ftpReadReply(sockfd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    /* Code 227 carries the passive endpoint tuple */
    if (code != 227) {
        fprintf(stderr, "Error: PASV failed with code %d.\n", code);
        return -1;
    }

    /* Locate '(' so parsing does not depend on the exact server greeting text */
    const char *tuple = strchr(reply, '(');
    int h1, h2, h3, h4, p1, p2;
    if (tuple == NULL ||
        sscanf(tuple, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6) {
        fprintf(stderr, "Error: failed to parse PASV reply.\n");
        return -1;
    }

    /* Validate that all 6 fields are valid 8-bit octets (0..255) */
    if (h1 < 0 || h1 > 255 || h2 < 0 || h2 > 255 ||
        h3 < 0 || h3 > 255 || h4 < 0 || h4 > 255 ||
        p1 < 0 || p1 > 255 || p2 < 0 || p2 > 255) {
        fprintf(stderr, "Error: PASV reply contains out-of-range octet.\n");
        return -1;
    }

    int written = snprintf(data_ip, ip_size, "%d.%d.%d.%d", h1, h2, h3, h4);
    if (written < 0 || (size_t)written >= ip_size) {
        fprintf(stderr, "Error: data IP buffer too small.\n");
        return -1;
    }

    /* Port is encoded in big-endian as two octets: p1 * 256 + p2 */
    *data_port = p1 * 256 + p2;

    return 0;
}

/*
 * Requests 'remote_path' with RETR, streams bytes from 'data_fd' into 'local_filename',
 * and waits for the server's transfer completion reply (226).
 * Returns 0 on success, or -1 on error.
 */
int ftpDownloadFile(int control_fd, int data_fd, const char *remote_path, const char *local_filename) {
    char reply[REPLY_BUF_SIZE];

    /* Request file transfer over the control connection */
    if (ftpSendCommand(control_fd, "RETR %s", remote_path) != 0) {
        return -1;
    }

    /* Expect preliminary positive reply (150 Opening data connection, or 125 already open) */
    int code = ftpReadReply(control_fd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    if (code != 150 && code != 125) {
        fprintf(stderr, "Error: RETR failed with code %d.\n", code);
        return -1;
    }

    /* Open destination file in binary write mode in the current working directory */
    FILE *fp = fopen(local_filename, "wb");
    if (fp == NULL) {
        perror("fopen()");
        return -1;
    }

    /* Stream chunks from the data socket until the server closes it (EOF: n == 0) */
    char buf[4096];
    size_t total_bytes = 0;
    ssize_t n;
    while ((n = read(data_fd, buf, sizeof(buf))) > 0) {
        if (fwrite(buf, 1, (size_t)n, fp) != (size_t)n) {
            fprintf(stderr, "Error: failed writing to '%s'.\n", local_filename);
            fclose(fp);
            return -1;
        }
        total_bytes += (size_t)n;
    }

    if (n < 0) {
        perror("read()");
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        perror("fclose()");
        return -1;
    }

    /* Wait for final control confirmation (226 Transfer complete) */
    code = ftpReadReply(control_fd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    if (code != 226 && code != 250) {
        fprintf(stderr, "Error: transfer completion failed with code %d.\n", code);
        return -1;
    }

    printf("Downloaded %zu bytes to '%s'.\n", total_bytes, local_filename);
    return 0;
}

/*
 * Sends the QUIT command to close the FTP session gracefully.
 * Returns 0 on success (code 221), or -1 on error.
 */
int ftpQuit(int control_fd) {
    char reply[REPLY_BUF_SIZE];

    if (ftpSendCommand(control_fd, "QUIT") != 0) {
        return -1;
    }

    int code = ftpReadReply(control_fd, reply, sizeof(reply));
    if (code < 0) {
        return -1;
    }
    printf("%s", reply);

    /* Code 221 confirms the server is closing the control connection */
    if (code != 221) {
        fprintf(stderr, "Error: QUIT failed with code %d.\n", code);
        return -1;
    }

    return 0;
}


int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s ftp://[<user>:<password>@]<host>/<url-path>\n",
                argc > 0 ? argv[0] : "download");
        return 1;
    }

    /* Step 1: Parse URL components */
    struct URL parsedURL;
    if (urlParser(argv[1], &parsedURL) != 0) {
        return 1;
    }

    /* Step 2: Resolve hostname to IPv4 address */
    char ip[INET_ADDRSTRLEN];
    if (getIP(parsedURL.host, ip, sizeof(ip)) != 0) {
        fprintf(stderr, "Error: failed to resolve host '%s'.\n", parsedURL.host);
        return 1;
    }

    /* Step 3: Open control TCP connection (port 21) and read greeting (220) */
    printf("Connecting to %s (%s:%d)...\n", parsedURL.host, ip, parsedURL.port);
    int control_fd = connectSocket(ip, parsedURL.port);
    if (control_fd < 0) {
        fprintf(stderr, "Error: failed to establish control connection.\n");
        return 1;
    }

    char reply[REPLY_BUF_SIZE];
    int code = ftpReadReply(control_fd, reply, sizeof(reply));
    if (code != 220) {
        fprintf(stderr, "Error: expected 220 welcome reply, got %d.\n", code);
        close(control_fd);
        return 1;
    }
    printf("%s", reply);

    /* Step 4: Authenticate user using USER and PASS */
    if (ftpLogin(control_fd, parsedURL.user, parsedURL.password) != 0) {
        fprintf(stderr, "Error: failed during login phase.\n");
        close(control_fd);
        return 1;
    }

    /* Step 5: Set binary mode (TYPE I) and enter passive mode (PASV) */
    if (ftpSetBinaryMode(control_fd) != 0) {
        fprintf(stderr, "Error: failed to set binary transfer mode.\n");
        close(control_fd);
        return 1;
    }

    char data_ip[INET_ADDRSTRLEN];
    int data_port = 0;
    if (ftpEnterPassiveMode(control_fd, data_ip, sizeof(data_ip), &data_port) != 0) {
        fprintf(stderr, "Error: failed to enter passive mode.\n");
        close(control_fd);
        return 1;
    }

    /* Step 6: Open data connection and download the target file */
    printf("Opening data connection to %s:%d...\n", data_ip, data_port);
    int data_fd = connectSocket(data_ip, data_port);
    if (data_fd < 0) {
        fprintf(stderr, "Error: failed to establish data connection.\n");
        close(control_fd);
        return 1;
    }

    if (ftpDownloadFile(control_fd, data_fd, parsedURL.path, parsedURL.filename) != 0) {
        fprintf(stderr, "Error: failed during file download phase.\n");
        close(data_fd);
        close(control_fd);
        return 1;
    }
    close(data_fd);

    /* Step 7: Gracefully terminate the FTP control session */
    if (ftpQuit(control_fd) != 0) {
        fprintf(stderr, "Error: failed during QUIT phase.\n");
        close(control_fd);
        return 1;
    }
    close(control_fd);

    return 0;
}
