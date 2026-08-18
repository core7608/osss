# Aura OS — aura-init
#
# The Aura OS init system: PID 1, statically linked C, no systemd, no
# busybox-init. Boots the machine silently, starts services in parallel
# according to a dependency graph, supervises them, records failures as
# .aura-crash, and (from stage 3) lands the seat directly on the aura-shell
# compositor — which renders the macOS-style login screen. No display
# manager exists anywhere in the stack.

CC      ?= gcc
CFLAGS  ?= -O2
WARN     = -Wall -Wextra -Werror
CPPFLAGS = -D_GNU_SOURCE -Isrc

# Optional PAM support (for login auth) — auto-detect
PAM_H := $(shell echo '#include <security/pam_appl.h>' | cc -x c -c - -o /dev/null 2>/dev/null && echo yes || echo no)
PAM_CFLAGS := $(if $(filter yes,$(PAM_H)),-DHAVE_PAM=1,)
PAM_LIBS   := $(if $(filter yes,$(PAM_H)),-lpam,)

CORE_SRC = src/log.c src/util.c src/config.c src/graph.c src/proc.c src/crash.c src/auth.c src/shield.c
CORE_OBJ = $(CORE_SRC:src/%.c=bin/%.o)

BIN = bin/aura-init
TEST = bin/aura-init-test

.PHONY: all static test check clean

all: $(BIN)

bin:
	mkdir -p bin

bin/%.o: src/%.c | bin
	$(CC) $(CPPFLAGS) $(PAM_CFLAGS) $(CFLAGS) $(WARN) -c $< -o $@

bin/main.o: src/main.c | bin
	$(CC) $(CPPFLAGS) $(PAM_CFLAGS) $(CFLAGS) $(WARN) -c $< -o $@

bin/test_main.o: tests/test_main.c | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-unused-parameter -c $< -o $@

$(BIN): $(CORE_OBJ) bin/main.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(PAM_LIBS)

test: $(TEST)

$(TEST): $(CORE_OBJ) bin/test_main.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(PAM_LIBS)

# Buildroot builds this target with its cross-compiler and adds -static to
# LDFLAGS (statically linked PID 1: no dynamic loader in early boot).
.PHONY: static
static: $(BIN)
	$(CC) $(CFLAGS) -static -o $(BIN).static $(CORE_OBJ) bin/main.o $(PAM_LIBS)

check: $(TEST) $(BIN)
	./$(TEST)
	@./$(BIN) --dry-run --services tests/root/etc/aura/services \
		| grep -q "wave" && echo "dry-run: OK"

clean:
	rm -rf bin