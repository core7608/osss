#!/bin/sh
# Aura OS — aura-exec end-to-end test against a real Wine runtime.
# GPL-3.0-or-later.
#
# Verifies the entire silent-launch pipeline:
#   1. a real Windows .exe (cross-built with mingw) runs through the shim
#      with a silently-created per-app prefix; stdout and the exit code
#      propagate untouched;
#   2. a .bat runs via wine cmd /c with output captured;
#   3. the prefix is reused on the second launch;
#   4. App Guard refuses a quarantined file and --yes approves it;
#   5. native ELF binaries are refused outright (no second execution path).
#
# Requirements: cargo (release build), x86_64-w64-mingw32-gcc, and a Wine
# runtime (any recent wine64 on PATH, or $AURA_WINE_BIN).
#
#   sh tests/e2e.sh
set -eu

HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
ROOT="$HERE/.."
BIN="$ROOT/target/release/aura-exec"
WORK="${AURA_TEST_DIR:-$HOME/.aura-test-tmp}/e2e-$$"
COMPAT="$WORK/compat"
PASS=0
FAIL=0

note() { printf '\n== %s ==\n' "$*"; }
ok()   { printf 'PASS: %s\n' "$*"; PASS=$((PASS+1)); }
bad()  { printf 'FAIL: %s\n' "$*"; FAIL=$((FAIL+1)); }

cleanup() { rm -rf "$WORK"; rm -rf "/tmp/.wine-$(id -u)"; }
WATCHDOG() { timeout -s KILL "$@"; }
trap cleanup EXIT INT TERM

# --- prerequisites -----------------------------------------------------

[ -x "$BIN" ] || {
    echo "building aura-exec (release) ..."
    (cd "$ROOT" && cargo build --release --quiet)
}

command -v wine64 >/dev/null 2>&1 || command -v wine-stable >/dev/null 2>&1 \
    || command -v wine >/dev/null 2>&1 || {
    echo "SKIP: no Wine runtime on PATH (set AURA_WINE_BIN)"; exit 0; }

WINE_BIN="${AURA_WINE_BIN:-$(command -v wine64 || command -v wine-stable || command -v wine)}"
if [ -z "${AURA_WINE_BIN:-}" ]; then
    # discover the runtime root so the shim resolves it through the
    # real runtime-tree lookup path
    WINE_ROOT="$(dirname "$(dirname "$WINE_BIN")")"
else
    WINE_ROOT="$(dirname "$(dirname "$WINE_BIN")")"
fi

MINGW="$(command -v x86_64-w64-mingw32-gcc || true)"

# --- test tree ----------------------------------------------------------

mkdir -p "$WORK"
# keep wine's tmpdir pressure off small tmpfs filesystems (sandbox/CI)
export TMPDIR="$WORK/tmp"
mkdir -p -m 0700 "$TMPDIR"
mkdir -p "$COMPAT"
# On the real system the compositor session provides a user-owned
# XDG_RUNTIME_DIR and Wine uses it; in containers neither may exist, and
# Wine then needs /tmp/.wine-$UID to exist with the right owner (some Wine
# builds abort on a missing/foreign server dir).
mkdir -p -m 0700 "/tmp/.wine-$(id -u)" 2>/dev/null || true
sh "$ROOT/scripts/aura-compat-layout.sh" "$COMPAT" >/dev/null
cp "$ROOT/profiles/"*.toml "$COMPAT/profiles/"
cp "$ROOT/data/dxvk.conf" "$COMPAT/dxvk/"
mkdir -p "$COMPAT/runtimes"
ln -s "$WINE_ROOT" "$COMPAT/runtimes/wine-10.0"

export AURA_COMPAT_ROOT="$COMPAT"

# --- build a real Windows executable -------------------------------------

if [ -n "$MINGW" ]; then
    cat > "$WORK/hello.c" <<'SRC'
#include <stdio.h>
int main(void) {
    printf("AURA-OK 42\n");
    return 23;
}
SRC
    "$MINGW" -O2 "$WORK/hello.c" -o "$WORK/hello.exe"
else
    note "mingw not found — .exe test skipped"
fi
printf '@echo off\r\necho BAT-OK\r\nexit /b 7\r\n' > "$WORK/hello.bat"
cp "$(command -v true)" "$WORK/not-windows.exe" 2>/dev/null || true

# --- 1. Windows .exe through the shim ------------------------------------

if [ -f "$WORK/hello.exe" ]; then
    note "1. Windows .exe through the shim (silent prefix creation)"
    if out="$(WATCHDOG 180 "$BIN" "$WORK/hello.exe" 2>/dev/null)"; then code=0; else code=$?; fi
    printf '   stdout: %s\n' "$out"
    if [ "$code" -eq 23 ] && printf '%s' "$out" | grep -q "AURA-OK 42"; then
        ok "exe ran, output intact, exit code 23 propagated"
    else
        bad "exe run (code=$code, out=$out)"
    fi

    note "2. prefix reuse (second launch must not re-initialize)"
    if [ -f "$COMPAT/prefixes/"*/system.reg ]; then
        ok "per-app prefix exists under .compat/prefixes/"
    else
        bad "per-app prefix missing"
    fi
    if out2="$(WATCHDOG 180 "$BIN" "$WORK/hello.exe" 2>/dev/null)"; then code2=0; else code2=$?; fi
    if [ "$code2" -eq 23 ]; then
        ok "second launch ok (prefix reused)"
    else
        bad "second launch (code=$code2)"
    fi

    note "3. install record (virtual Applications folder)"
    if ls "$COMPAT/install/"*.toml >/dev/null 2>&1; then
        ok "shortcut record registered in the virtual Applications folder"
    else
        bad "no install record"
    fi
fi

# --- 4. .bat through the shim ---------------------------------------------

note "4. Windows .bat through the shim"
if out3="$(WATCHDOG 180 "$BIN" "$WORK/hello.bat" 2>/dev/null)"; then code3=0; else code3=$?; fi
printf '   stdout: %s\n' "$out3"
if [ "$code3" -eq 7 ] && printf '%s' "$out3" | grep -q "BAT-OK"; then
    ok "bat ran via cmd /c, output captured, exit code 7 propagated"
else
    bad "bat run (code=$code3, out=$out3)"
fi

# --- 5. App Guard (quarantine) --------------------------------------------

note "5. App Guard: quarantined files need approval"
if [ -f "$WORK/hello.exe" ]; then
    q="$WORK/quarantined.exe"
    cp "$WORK/hello.exe" "$q"
    if setfattr -n user.aura.quarantine -v "origin=https://example.com/dl" "$q" 2>/dev/null; then
        if WATCHDOG 30 "$BIN" "$q" >/dev/null 2>&1; then
            bad "quarantined file ran without approval"
        else
            ok "quarantined file refused (exit $?)"
        fi
        if out4="$(WATCHDOG 180 "$BIN" --yes "$q" 2>/dev/null)"; then code4=0; else code4=$?; fi
        if [ "$code4" -eq 23 ] && printf '%s' "$out4" | grep -q "AURA-OK"; then
            ok "--yes approved and ran"
        else
            bad "--yes approval (code=$code4)"
        fi
    else
        echo "   (setfattr unavailable — quarantine check skipped)"
    fi
fi

# --- 6. native binaries are refused ----------------------------------------

note "6. native ELF binaries are refused"
if [ -f "$WORK/not-windows.exe" ]; then
    if WATCHDOG 30 "$BIN" "$WORK/not-windows.exe" >/dev/null 2>&1; then
        bad "ELF ran through the shim"
    else
        ok "ELF refused (only Windows files execute)"
    fi
fi

# --- summary ----------------------------------------------------------------

printf '\n========================================\n'
printf 'aura-exec e2e: %d passed, %d failed\n' "$PASS" "$FAIL"
printf '========================================\n'
[ "$FAIL" -eq 0 ]
