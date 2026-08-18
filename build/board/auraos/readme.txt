# Aura OS — board support: stage-1 base system

## Goal (the stage-1 gate)

- The image boots to a **completely black screen**: no bootloader text, no
  kernel messages on the display, no Buildroot banner, no cursor blink.
- The serial console (ttyS0, 115200) provides a debug shell — proving the
  base system actually booted.
- `/etc/os-release` already identifies the system as **Aura OS**;
  `uname -r` reports `6.18.x-auraos`.

## Artifacts (build/output/images/)

| File | Purpose |
|---|---|
| `rootfs.ext4` | root filesystem (ext4, label `auraos`) |
| `auraos-kernel` | bzImage (Linux 6.18.x, LOCALVERSION=-auraos) |
| `SHA256SUMS` | checksums |

## Boot flow (stage 2)

QEMU loads the kernel directly (see `support/scripts/run-qemu.sh`); there is
no bootloader yet. The kernel cmdline pins `console=ttyS0 quiet` so all
kernel text goes to serial, and the framebuffer console uses deferred
takeover so the display never lights up. **aura-init** (init/) is PID 1:
it mounts the filesystems, then starts services in dependency waves —
device (mdev), console (serial getty), session (aura-shell, once it
exists). The display stays black until the compositor renders the login
screen; systemd-boot with the custom Aura splash arrives with the UEFI
image in stages 3/6.

## Files

- `kernel.config.fragment` — symlink to the canonical fragment in
  `kernel-config/auraos-x86_64.fragment`
- `os-release` — Aura OS identity (installed by post-build.sh)
- `rootfs-overlay/` — inittab, fstab, rcS/rcK (silent boot discipline)
- `post-build.sh` — identity enforcement + banner stripping
- `post-image.sh` — test artifacts + checksums
