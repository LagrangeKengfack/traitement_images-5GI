# Compilation commune : make / make test / make clean
# Chaque lot place ses .c dans src/lotN/ et ses tests dans tests/lotN/test_*.c.
CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -pedantic -O2 -Iinclude -Itests
LDLIBS  := -lm

SRC     := $(shell find src -name '*.c')
OBJ     := $(patsubst src/%.c,build/obj/%.o,$(SRC))
TESTS   := $(shell find tests -name 'test_*.c')
TESTBIN := $(patsubst tests/%.c,build/tests/%,$(TESTS))

.PHONY: all test clean
all: $(OBJ)

build/obj/%.o: src/%.c include/tdi.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/tests/%: tests/%.c $(OBJ) tests/tdi_test.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(OBJ) -o $@ $(LDLIBS)

test: $(TESTBIN)
	@for t in $(TESTBIN); do echo "== $$t"; ./$$t || exit 1; done
	@echo "Tous les tests passent."

clean:
	rm -rf build
