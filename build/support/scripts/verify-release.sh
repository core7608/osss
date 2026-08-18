#!/bin/sh
# Aura OS — release verification.
set -eu
DIR="${1:-build/output/images}"
KEY="${2:-$DIR/auraos-release-key.pub}"
fail=0
for sig in "$DIR"/*.sig; do
    [ -f "$sig" ] || continue
    src="${sig%.sig}"
    if openssl pkeyutl -verify -pubin -inkey "$KEY" -rawin -in "$src" -sigfile "$sig" >/dev/null 2>&1; then
        echo "OK      $src"
    else echo "FAILED  $src"; fail=1; fi
done
[ "$fail" -eq 0 ] || exit 1
echo "all signatures verified"
