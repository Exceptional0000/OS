CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror -O2 -pthread
ifeq ($(shell uname),Linux)
LDLIBS += -lrt
endif
PROGRAMS = parent child1 child2
.PHONY: all test clean
all: $(PROGRAMS)
$(PROGRAMS): %: %.c ipc.c ipc.h io.h
	$(CC) $(CFLAGS) $< ipc.c -o $@ $(LDLIBS)
test: all
	python3 tests.py
clean:
	$(RM) $(PROGRAMS)
