# Builds the Lab 2 FTP download application.

CC     = gcc
CFLAGS = -Wall -Wextra

.PHONY: all clean

all: download

download: download.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f download
