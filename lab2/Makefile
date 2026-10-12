CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -pthread
lab2: main.c filter.c filter.h
	$(CC) $(CFLAGS) main.c filter.c -o lab2
.PHONY: test bench clean
test: lab2
	python3 tests.py
bench: lab2
	python3 bench.py
clean:
	$(RM) lab2
