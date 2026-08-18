# Aura OS — aura-splash. GPL-3.0-or-later.
#
# The silent boot splash: draws the Aura wordmark + progress bar into the
# EFI framebuffer (/dev/fb0) from the initramfs, using the compositor's
# rasterizer. No Plymouth, no text mode, no kernel text on the display.
#
#   make                 build aura-splash
#   make check           unit tests + BMP generation + pixel verification
#   make splash.bmp      generate the boot asset (1920x1080)

CC      ?= cc
CFLAGS  ?= -O2 -g
CPPFLAGS = -I../../compositor/shell -I../../compositor/theming

OBJ = bin
DRAW = $(OBJ)/draw.o

.PHONY: all check clean splash.bmp

all: bin/aura-splash

bin:
	mkdir -p bin

$(DRAW): ../../compositor/shell/draw.c | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra -c $< -o $@

bin/aura-splash: aura-splash.c $(DRAW) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra $^ -o $@ -lm

bin/test-splash: tests/test_splash.c $(DRAW) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra $^ -o $@ -lm

# generate the boot asset and verify it renders (ImageMagick optional)
splash.bmp: bin/aura-splash
	./bin/aura-splash --to-bmp $@
	@echo "splash.bmp written"

check: bin/test-splash splash.bmp
	./bin/test-splash

clean:
	rm -rf bin splash.bmp
