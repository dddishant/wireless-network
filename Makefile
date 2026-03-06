CC = gcc
CFLAGS = -Wall -Wextra -std=c99
TARGETS = client ap

all: $(TARGETS)

client: client.c frame.h checksum.h
	$(CC) $(CFLAGS) -o client client.c

ap: ap.c frame.h checksum.h
	$(CC) $(CFLAGS) -o ap ap.c

clean:
	rm -f $(TARGETS)

.PHONY: all clean
