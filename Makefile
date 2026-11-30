CC      = cc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -O2 -g
# chemins.c sera reintegre apres son adaptation a GrapheRoutier.
SOURCES = src/graphe.c src/donnees.c src/accessibilite.c
ENTETES = src/graphe.h src/donnees.h src/accessibilite.h

ifeq ($(OS),Windows_NT)
TEST_BINARY = tests.exe
APP_BINARY = novapolis.exe
else
TEST_BINARY = tests
APP_BINARY = novapolis
endif

.PHONY: all test clean

all: $(APP_BINARY)

$(APP_BINARY): $(SOURCES) src/main.c $(ENTETES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES) src/main.c

# make test : compile et lance les tests
test: $(TEST_BINARY)
	./$(TEST_BINARY)

$(TEST_BINARY): $(SOURCES) src/tests.c $(ENTETES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES) src/tests.c

clean:
ifeq ($(OS),Windows_NT)
	if exist tests.exe del /Q tests.exe
	if exist novapolis.exe del /Q novapolis.exe
else
	rm -f tests novapolis
	rm -rf tests.dSYM novapolis.dSYM
endif
