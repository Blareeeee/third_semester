CFLAGS = -std=c11 -D_GNU_SOURCE -Wall -Wextra -O2

all: server client

server: server.c game.h
client: client.c game.h

clean:
	rm -f server client

.PHONY: all clean
