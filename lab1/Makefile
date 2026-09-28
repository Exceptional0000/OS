CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
PROGRAMS = parent child1 child2

.PHONY: all test clean
all: $(PROGRAMS)

$(PROGRAMS): %: %.c io.h
	$(CC) $(CFLAGS) $< -o $@

test: all
	python3 tests.py

clean:
	$(RM) $(PROGRAMS)
