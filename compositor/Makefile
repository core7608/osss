# Aura OS — aura-shell: the Aura OS Wayland compositor
#
# Written from scratch in C on wlroots 0.19 (the spec allows "C with wlroots";
# see README.md for the rationale and verification notes).
#
# The pure modules (window-manager, shell/draw, shell/effects) build and unit-
# test without wlroots. The full binary needs libwlroots + wayland + xkbcommon.

PKG ?= wlroots-0.19
WLR_CFLAGS := $(shell pkg-config --cflags $(PKG))
WLR_LIBS   := $(shell pkg-config --libs $(PKG))
XKB_CFLAGS := $(shell pkg-config --cflags xkbcommon)
XKB_LIBS   := $(shell pkg-config --libs xkbcommon)
# The wlroots-0.19 .pc does not propagate wayland-server; link it explicitly.
WAYLAND_LIBS := $(shell pkg-config --libs wayland-server)

CC      ?= cc
CFLAGS  ?= -O2 -g
CWARN    = -Wall -Wextra -Werror=implicit-function-declaration
CPPFLAGS = -Isrc -Ishell -Iwindow-manager -Itheming $(WLR_CFLAGS) $(XKB_CFLAGS)

# wlr_buffer_init lives in wlroots' unstable interface header.
UNSTABLE = -DWLR_USE_UNSTABLE

CORE = shell/draw.c shell/effects.c shell/blur.c shell/font.c window-manager/wm.c

BIN = bin/aura-shell

# FreeType and XCB for font rendering and XWayland
FT_CFLAGS := $(shell pkg-config --cflags freetype2 2>/dev/null || echo "")
FT_LIBS   := $(shell pkg-config --libs freetype2 2>/dev/null || echo "-lfreetype")
XCB_LIBS  := $(shell pkg-config --libs xcb xcb-composite 2>/dev/null || echo "-lxcb -lxcb-composite")

.PHONY: all test clean check

all: $(BIN)

bin:
	mkdir -p bin

bin/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(FT_CFLAGS) $(UNSTABLE) $(CFLAGS) $(CWARN) -c $< -o $@

$(BIN): $(CORE:%.c=bin/%.o) $(addprefix bin/,src/server.o src/ui.o src/xdg.o src/seat.o src/main.o src/xwayland.o shell/buffer.o)
	$(CC) $(CFLAGS) -o $@ $^ $(WLR_LIBS) $(XKB_LIBS) $(WAYLAND_LIBS) $(FT_LIBS) $(XCB_LIBS) -lm -pthread

# --- pure unit tests (no wlroots needed) --------------------------------

bin/test-wm: bin/window-manager/wm.o bin/window-manager/tests/test_wm.o
	$(CC) $(CFLAGS) -o $@ $^ -lm

bin/test-draw: bin/shell/draw.o bin/shell/effects.o bin/shell/tests/test_draw.o
	$(CC) $(CFLAGS) -o $@ $^ -lm

test: bin/test-wm bin/test-draw
	./bin/test-wm
	./bin/test-draw

check: test $(BIN)
	@echo "aura-shell: build + unit tests OK"

clean:
	rm -rf bin

# headless smoke test (no GPU required)
run-headless: $(BIN)
	timeout 5 env WLR_BACKENDS=headless WLR_RENDERER=pixman ./$(BIN) \
		|| test $$? -eq 124 && echo "headless smoke test: OK (ran 5s)"

# --- render pipeline verification (headless, no scene) ------------------

bin/test-render: bin/tests/render_test.o bin/shell/draw.o bin/shell/effects.o bin/shell/buffer.o
	$(CC) $(CFLAGS) -o $@ $^ $(WLR_LIBS) $(WAYLAND_LIBS) -lm -pthread

bin/tests/render_test.o: tests/render_test.c
	@mkdir -p bin/tests
	$(CC) $(CPPFLAGS) $(UNSTABLE) $(CFLAGS) $(CWARN) -c $< -o $@

# --- integration test client --------------------------------------------

WAYLAND_CFLAGS := $(shell pkg-config --cflags wayland-client)
WAYLAND_CLIENT_LIBS := $(shell pkg-config --libs wayland-client)

bin/tests/xdg-shell-client-protocol.h bin/tests/xdg-shell-protocol.c:
	@mkdir -p bin/tests
	wayland-scanner client-header \
		/usr/local/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml \
		bin/tests/xdg-shell-client-protocol.h
	wayland-scanner private-code \
		/usr/local/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml \
		bin/tests/xdg-shell-protocol.c

bin/tests/test_client.o: tests/test_client.c bin/tests/xdg-shell-client-protocol.h
	$(CC) -Ibin/tests $(WAYLAND_CFLAGS) $(CFLAGS) $(CWARN) -c $< -o $@

bin/tests/xdg-shell-protocol.o: bin/tests/xdg-shell-protocol.c
	$(CC) -Ibin/tests $(WAYLAND_CFLAGS) $(CFLAGS) $(CWARN) -c $< -o $@

bin/aura-test-client: bin/tests/test_client.o bin/tests/xdg-shell-protocol.o
	$(CC) $(CFLAGS) -o $@ $^ $(WAYLAND_CLIENT_LIBS)

# --- compositor screen gallery (same render paths as ui.c) --------------
bin/test-gallery: tests/gallery.c bin/shell/draw.o bin/shell/effects.o bin/window-manager/wm.o
	$(CC) -Isrc -Ishell -Iwindow-manager -Itheming $(CFLAGS) $(CWARN) $^ -o $@ -lm

gallery: bin/test-gallery
	mkdir -p ../system-apps/docs/gallery
	./bin/test-gallery ../system-apps/docs/gallery
