#!/bin/sh
# Aura OS — create the hidden compatibility layer layout. GPL-3.0-or-later.
#
# Everything lives under /usr/lib/aura/.compat/ — hidden from the file
# manager, never a user-visible dependency. Idempotent; safe to re-run.
set -eu

COMPAT="${1:-/usr/lib/aura/.compat}"
SCRIPTS_DIR="$(dirname "$COMPAT")/scripts"

mkdir -p "$COMPAT"/runtimes \
         "$COMPAT"/prefixes \
         "$COMPAT"/profiles \
         "$COMPAT"/catalog \
         "$COMPAT"/quarantine/approved \
         "$COMPAT"/crash \
         "$COMPAT"/install \
         "$COMPAT"/dxvk \
         "$COMPAT"/vkd3d \
         "$COMPAT"/data \
         "$SCRIPTS_DIR"

# Mark the layout so later stages can verify it.
printf 'aura-compat-1\n' > "$COMPAT/.layout"

# The compat tree is system-internal: group-readable for the session
# service, but never listed by the file manager (which only exposes
# whitelisted roots — see the Files app).
chmod 0755 "$COMPAT"
chmod 0755 "$COMPAT"/runtimes "$COMPAT"/profiles "$COMPAT"/catalog \
           "$COMPAT"/dxvk "$COMPAT"/vkd3d "$COMPAT"/install
chmod 0711 "$COMPAT"/prefixes "$COMPAT"/quarantine "$COMPAT"/crash

echo "aura-compat: layout ready under $COMPAT"
