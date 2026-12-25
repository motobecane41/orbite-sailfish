CC ?= gcc
CFLAGS ?= -O2 -g
override CFLAGS += -std=gnu99 -Wall -Wextra -Wno-unused-parameter $(shell pkg-config --cflags sdl2)
LIBS = $(shell pkg-config --libs sdl2) -lm

orbite: src/main.c src/font.h src/base.h src/course.h src/scenery.h
	$(CC) $(CFLAGS) $(LDFLAGS) src/main.c $(LIBS) -o $@

clean:
	rm -f orbite orbite-test

.PHONY: clean

.PHONY: test
test:
	$(CC) $(CFLAGS) tests/simulation.c $(LIBS) -o orbite-test
	./orbite-test
