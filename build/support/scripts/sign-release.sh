#!/bin/sh
# Aura OS — release signing (Ed25519, openssl only).
set -eu
DIR="${1:-build/output/images}"
KEY="${2:-/dev/null}"
[ -f "$KEY" ] || openssl genpkey -algorithm ED25519 -out "$KEY"
sign() { src="$1"; [ -f "$src" ] || return 0
    openssl pkeyutl -sign -inkey "$KEY" -rawin -in "$src" -out "$src.sig"
    echo "signed: $src"; }
for f in "$DIR"/SHA256SUMS "$DIR"/*.iso "$DIR"/*.img "$DIR"/*.ext4; do sign "$f"; done
openssl pkey -in "$KEY" -pubout -out "$DIR/auraos-release-key.pub"
echo "public key: $DIR/auraos-release-key.pub"
