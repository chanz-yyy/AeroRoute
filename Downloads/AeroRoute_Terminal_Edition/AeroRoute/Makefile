CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Iinclude
CORE = src/engine.c src/heap.c src/output.c
ifeq ($(OS),Windows_NT)
EXE = .exe
endif
.PHONY: all test benchmark clean
all: aeroroute$(EXE)
aeroroute$(EXE): src/main.c $(CORE) include/engine.h
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c $(CORE) -o $@
test_engine$(EXE): tests/test_engine.c $(CORE) include/engine.h
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_engine.c $(CORE) -o $@
test: test_engine$(EXE)
	./test_engine$(EXE)
benchmark: aeroroute$(EXE)
	./aeroroute$(EXE) --benchmark 42 120
clean:
	$(RM) aeroroute aeroroute.exe test_engine test_engine.exe
