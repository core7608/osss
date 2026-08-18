#!/bin/sh
# Aura OS — per-app Wine sandbox wrapper. GPL-3.0-or-later.
#
#   aura-sandbox.sh <level> <prefix> <command> [args...]
#
# level:  light  = default namespace mounts (ro /usr, rw prefix, private
#                   /tmp), network preserved
#         strict = light + network/pid/ipc/uts isolation (+ seccomp profile
#                   when present)
#
# Uses bubblewrap when installed; otherwise executes the command directly
# (logged to the prefix's init.log — sandbox enforcement lands with the
# hardened image profile).
set -u

LEVEL="${1:-light}"
PREFIX="$2"
shift 2

log() { printf '%s\n' "$*" >> "$PREFIX/init.log" 2>/dev/null || true; }

if ! command -v bwrap >/dev/null 2>&1; then
    log "aura-sandbox: bubblewrap not present — running unsandboxed (dev build)"
    exec "$@"
fi

set -- \
    bwrap --new-session --die-with-parent \
    --ro-bind /usr /usr \
    --bind "$PREFIX" "$PREFIX" \
    --ro-bind /etc /etc \
    --dev /dev --proc /proc \
    --tmpfs /tmp \
    --chdir "$HOME" \
    "$@"

if [ "$LEVEL" = "strict" ]; then
    SECCOMP="/usr/lib/aura/.compat/data/seccomp-wine.bpf"
    [ -f "$SECCOMP" ] && set -- --seccomp 7 "$SECCOMP" "$@"
    set -- --unshare-net --unshare-pid --unshare-ipc --unshare-uts "$@"
fi

exec "$@"
