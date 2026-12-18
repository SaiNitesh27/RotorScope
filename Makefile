CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Werror -pedantic

rotor: src/rotor.c src/rotor.h src/cli.c src/sine.h
	$(CC) $(CFLAGS) src/rotor.c src/cli.c -o rotor

.PHONY: test demo clean
test: rotor
	python3 tests/check.py
demo: rotor
	python3 tools/demo.py
clean:
	rm -f rotor board-core.o board-test

.PHONY: board-test
board-test:
	$(CC) $(CFLAGS) -DROTOR_SAMPLE_HZ=1600 -c src/rotor.c -o board-core.o
	$(CXX) -std=c++14 -Wall -Wextra -Werror -Itests/mock -DROTOR_SAMPLE_HZ=1600 tests/board.cpp board-core.o -o board-test
	./board-test
