/*
 * download.c - FTP download application (RCOM Lab 2).
 *
 * Initial skeleton: only validates the command line and shows the URL.
 * The FTP client itself (URL parsing, DNS, TCP, FTP commands) is still to be implemented.
 *
 * Usage: download ftp://[<user>:<password>@]<host>/<url-path>
 */

#include <stdio.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s ftp://[<user>:<password>@]<host>/<url-path>\n",
                argc > 0 ? argv[0] : "download");
        return 1;
    }

    printf("FTP URL: %s\n", argv[1]);

    return 0;
}
