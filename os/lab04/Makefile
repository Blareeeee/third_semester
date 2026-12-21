CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -O2 -Wall -Wextra

all: linked dynamic libfirst.so libsecond.so

lib%.so: %.c contracts.h
	$(CC) $(CFLAGS) -fPIC -shared $< -o $@

linked: main.c contracts.h libfirst.so
	$(CC) $(CFLAGS) main.c -L. -lfirst -Wl,-rpath,'$$ORIGIN' -o $@

dynamic: main.c contracts.h
	$(CC) $(CFLAGS) -DDYNAMIC main.c -ldl -o $@

clean:
	rm -f linked dynamic libfirst.so libsecond.so

.PHONY: all clean
