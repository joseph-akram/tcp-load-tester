# TCP Load Tester - build with `make`, test with `make test`, clean with `make clean`.
CFLAGS = -std=c11 -Wall -Wextra -O2
B = build

all: $(B)/loadtest $(B)/testserver $(B)/gui

$(B):
	mkdir -p $(B)

LT_SRC = src/loadtest.c src/cli.c src/conn.c src/conn_io.c src/sched.c src/report.c

$(B)/loadtest: $(LT_SRC) $(wildcard src/*.h) | $(B)
	$(CC) $(CFLAGS) -D_GNU_SOURCE -o $@ $(LT_SRC) -lm

$(B)/testserver: src/testserver.c | $(B)
	$(CC) $(CFLAGS) -D_DEFAULT_SOURCE -o $@ $<

$(B)/gui: src/gui.c | $(B)
	$(CC) $(CFLAGS) -Wno-missing-field-initializers -D_DEFAULT_SOURCE -o $@ $< $$(pkg-config --cflags --libs gtk+-3.0)

$(B)/test_stats: tests/test_stats.c src/stats.h | $(B)
	$(CC) $(CFLAGS) -Isrc -o $@ $< -lm

test: $(B)/loadtest $(B)/testserver $(B)/test_stats
	bash tests/test.sh

clean:
	rm -rf $(B)

help:
	@echo "make        build loadtest, testserver and gui into build/"
	@echo "make test   run the automated tests"
	@echo "make clean  remove build/"

.PHONY: all test clean help
