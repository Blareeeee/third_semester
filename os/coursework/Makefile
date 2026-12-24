CFLAGS = -std=c11 -Wall -Wextra -O2

all: server client

server client: %: %.c game.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@

clean:
	rm -f server client

.PHONY: all clean
