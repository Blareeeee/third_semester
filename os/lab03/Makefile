CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -O2
LDLIBS = -pthread -lrt

all: parent child

parent: parent.c shared.h
child: child.c shared.h

clean:
	rm -f parent child

.PHONY: all clean
