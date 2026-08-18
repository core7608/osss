#!/bin/sh
# Aura OS — boot-gate: the CI boot budget.
# Boots the image in QEMU and fails when the boot target exceeds budget.
set -eu
IMAGE="${1:?usage: boot-gate.sh <image> [budget]}"
BUDGET="${2:-10000}"
[ -f "$IMAGE" ] || { echo "boot-gate: $IMAGE not found"; exit 1; }
LOG="$(mktemp)"; QPID=""
trap '[ -n "$QPID" ] && kill $QPID 2>/dev/null || true; rm -f "$LOG"' EXIT
qemu-system-x86_64 -m 2048 -machine q35,accel=kvm:tcg -smp 4 -nographic \
    -drive "file=$IMAGE,format=raw,if=virtio" -serial "file:$LOG" &
QPID=$!
START=$(date +%s%N)
for _ in $(seq 1 600); do
    if grep -q "boot target reached" "$LOG" 2>/dev/null; then
        END=$(date +%s%N); MS=$(( (END - START) / 1000000 ))
        echo "boot-gate: boot target reached in ${MS} ms (budget ${BUDGET} ms)"
        if [ "$MS" -le "$BUDGET" ]; then echo "boot-gate: PASS"; exit 0; fi
        echo "boot-gate: FAIL — exceeded the boot budget" >&2; exit 1
    fi
    sleep 1
done
echo "boot-gate: FAIL — boot target never reached" >&2; exit 1
