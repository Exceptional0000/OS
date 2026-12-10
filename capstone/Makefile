CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -O2
dag: main.c config.c dag.h io.h
	$(CC) $(CFLAGS) main.c config.c -o dag
.PHONY: test clean
test: dag
	python3 tests.py
clean:
	$(RM) dag
