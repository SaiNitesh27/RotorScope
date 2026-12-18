CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror -pedantic

rotor: src/rotor.c src/rotor.h src/cli.c src/sine.h
	$(CC) $(CFLAGS) src/rotor.c src/cli.c -o rotor

.PHONY: test demo clean
test: rotor
	python3 tests/check.py
demo: rotor
	python3 tools/demo.py
clean:
	rm -f rotor
