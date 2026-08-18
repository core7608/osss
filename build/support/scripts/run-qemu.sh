#!/bin/sh
# Aura OS — stage-1 smoke test.
#
# Boots the stage-1 image in QEMU with a directly-loaded kernel (no
# bootloader yet; systemd-boot + the Aura splash land in stages 3/6).
#
#   make run-qemu             GUI window shows the guest display (must be
#                             black) while the serial console mirrors to
#                             this terminal via mon:stdio
#   make run-qemu --serial    headless serial-only mode (for CI)
#
# Stage-1 gate: the display shows nothing but black; the serial console
# yields a debug shell.
set -eu

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
IMAGES="${IMAGES_DIR:-$ROOT/build/output/images}"

KERNEL="$IMAGES/auraos-kernel"
ROOTFS="$IMAGES/rootfs.ext4"

[ -f "$KERNEL" ] || { echo "missing $KERNEL — run: make" >&2; exit 1; }
[ -f "$ROOTFS" ] || { echo "missing $ROOTFS — run: make" >&2; exit 1; }

# All kernel text goes to serial; the framebuffer console never takes over.
CMDLINE="root=/dev/vda rw console=ttyS0,115200 quiet loglevel=3 vt.global_cursor_default=0"

if [ "${1:-}" = "--serial" ]; then
    exec qemu-system-x86_64 \
        -m 2G -machine q35,accel=kvm:tcg -smp 4 -nographic \
        -kernel "$KERNEL" -append "$CMDLINE" \
        -drive "file=$ROOTFS,format=raw,if=virtio"
fi

exec qemu-system-x86_64 \
    -m 2G -machine q35,accel=kvm:tcg -smp 4 \
    -serial mon:stdio \
    -kernel "$KERNEL" -append "$CMDLINE" \
    -drive "file=$ROOTFS,format=raw,if=virtio"
