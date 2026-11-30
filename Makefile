CC      = cc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -O2 -g
SOURCES = src/graphe.c src/chemins.c
ENTETES = src/graphe.h src/chemins.h

.PHONY: test clean

# make test : compile et lance les tests
test: tests
	./tests

tests: $(SOURCES) src/tests.c $(ENTETES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES) src/tests.c

clean:
	rm -rf tests tests.dSYM
