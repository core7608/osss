#!/bin/sh
# Aura OS — register .exe/.msi/.bat file associations to aura-exec.
# GPL-3.0-or-later. Run at install time (also via `aura-exec --install`).
#
# After this runs, opening a Windows file from any Aura surface routes to
# the silent shim — the ONLY execution path exposed for Windows files.
set -eu

HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
DESTDIR="${DESTDIR:-}"
PREFIX="${PREFIX:-/usr}"
MIME_DIR="$DESTDIR$PREFIX/share/mime/packages"
APPS_DIR="$DESTDIR$PREFIX/share/applications"
BIN_DIR="$DESTDIR$PREFIX/bin"

install -D -m 0644 "$HERE/../mime/aura-windows.xml" \
    "$MIME_DIR/aura-windows.xml"
install -D -m 0644 "$HERE/../mime/aura-exec.desktop" \
    "$APPS_DIR/aura-exec.desktop"

if command -v update-mime-database >/dev/null 2>&1; then
    update-mime-database "$DESTDIR$PREFIX/share/mime" 2>/dev/null || true
fi
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$APPS_DIR" 2>/dev/null || true
fi

echo "aura-exec: .exe/.msi/.bat are now handled by the Aura launcher"
