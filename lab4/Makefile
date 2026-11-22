CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror
ifeq ($(shell uname),Darwin)
EXT = dylib
SHARED = -dynamiclib -Wl,-install_name,@rpath/$@
RPATH = -Wl,-rpath,@loader_path
else
EXT = so
SHARED = -shared
RPATH = -Wl,-rpath,'$$ORIGIN'
DL = -ldl
endif

.PHONY: all test clean
all: program1 program2 lib2.$(EXT)

lib%.$(EXT): lib%.c contracts.h cosine.h
	$(CC) $(CFLAGS) -fPIC $(SHARED) $< -o $@

program1: program1.c cli.c cli.h contracts.h lib1.$(EXT)
	$(CC) $(CFLAGS) program1.c cli.c -L. -l1 $(RPATH) -o $@

program2: program2.c cli.c cli.h
	$(CC) $(CFLAGS) program2.c cli.c $(DL) -o $@

test: all
	python3 tests.py
clean:
	$(RM) program1 program2 lib1.$(EXT) lib2.$(EXT)
