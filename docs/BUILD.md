# Aura OS — Build Guide

Status: **Stage 1 landed.** The Buildroot external tree in `build/` assembles a
minimal Aura OS system that boots to a completely black screen — no bootloader
text, no kernel messages on the display, no Buildroot banner — with a debug
shell on the serial console. Stages 2+ extend this tree per the roadmap in
[README.md](../README.md).

---

## 1. Build host requirements

- Linux x86_64 host (any distro; containerized builds are canonical)
- ≥ 16 GB RAM, ≥ 60 GB free disk, 4+ cores
- Packages: `git`, `make`, `gcc`, `g++`, `binutils`, `flex`, `bison`,
  `gettext`, `rsync`, `cpio`, `python3`, `unzip`, `bc`, `wget`, `file`,
  `curl`, `qemu-system-x86_64` (for smoke tests), Rust toolchain (from Stage 3)
- 64-bit UEFI target machine or QEMU for testing

## 2. Toolchain strategy

- **Buildroot internal toolchain**, glibc — selected at Stage 1 because the
  session and the compat layer (Wine) require glibc. A musl-static
  `aura-init` (Stage 2) is built against the same sysroot, guaranteeing ABI
  consistency.
- **Kernel headers 6.18** — must be ≥ the kernel version, or Buildroot's
  header check fails the build.
- Rust components (`aura-shell`, `aura-exec`, system apps) are built by
  Buildroot's rust package against the same sysroot (Stage 3+).

## 3. Repository layout of `build/` (Buildroot external tree)

```
build/
├── external.mk / external.desc       # BR2_EXTERNAL=auraos wiring
├── Config.in                         # external-tree menu entry points
├── Makefile                          # wrapper: fetches pinned Buildroot, forwards targets
├── configs/auraos_defconfig          # the one true configuration
├── board/auraos/
│   ├── kernel.config.fragment        # -> ../../../kernel-config/auraos-x86_64.fragment
│   ├── os-release                    # Aura OS identity for /etc/os-release
│   ├── rootfs-overlay/               # inittab, fstab, rcS/rcK (silent boot)
│   ├── post-build.sh                 # identity enforcement, banner stripping
│   ├── post-image.sh                 # test artifacts + checksums
│   └── readme.txt                    # stage-1 gate description
├── package/                          # aura-init, aura-shell, aura-exec, …
│                                     #   aura-wine, aura-system-apps (Stages 2–4)
└── support/scripts/run-qemu.sh       # smoke test: black-screen gate
```

Buildroot itself is fetched by the wrapper Makefile (pinned version + tarball
URL) into `build/buildroot/` — never vendored into git.

## 4. Building

```sh
cd build
make buildroot-download          # fetch pinned Buildroot 2026.05.1
make auraos_defconfig            # load configs/auraos_defconfig
make                             # ~30–60 min first run
```

Outputs (in `build/output/images/`):

| Artifact | Purpose |
|---|---|
| `rootfs.ext4` | root filesystem (ext4, label `auraos`) |
| `auraos-kernel` | the bzImage (Linux 6.18.x, `LOCALVERSION=-auraos`) |
| `SHA256SUMS` | checksums of the artifacts |

No bootloader yet: Stage 1 boots the kernel directly in QEMU. The UEFI image
with systemd-boot and the custom Aura splash arrives with the compositor
(Stages 3/6), along with `sources.tar.xz` and `legal-info/` for the GPL
compliance package (see [LEGAL.md](LEGAL.md) §3).

## 5. Testing — the Stage 1 gate

```sh
make run-qemu              # QEMU window = black screen; serial console on stdio
make run-qemu --serial     # headless, serial-only (for CI)
```

The Stage 1 gate passes when:

1. the guest's display shows **nothing but black** from first frame onward —
   no bootloader text, no kernel messages, no Buildroot banner;
2. the serial console (ttyS0, 115200) yields a debug shell — proving the base
   system actually booted;
3. `cat /etc/os-release` inside the guest identifies the system as
   **Aura OS** (stage-1 identity already enforced);
4. `uname -r` reports `6.18.x-auraos`.

Later gates (login screen in zero text, Notepad++ via the shim, UEFI install)
are defined in [README.md](../README.md) and enforced by
`aura-bootchart` in CI from Stage 7.

## 6. Image invariants (never regress)

- `/etc/os-release`: Aura OS identity only (see [ARCHITECTURE.md](ARCHITECTURE.md) §7).
- `/usr/lib/aura/.compat/` exists, hidden, owned by the compat layer.
- `.exe/.msi/.bat` → `aura-exec` associations registered via
  shared-mime-info + desktop entries (Stage 4).
- No Terminal/package-manager entries in any menu; Dev Console gated.
- Custom systemd-boot theme installed; no GRUB default branding (Stage 3+).
- SBOM + legal-info present in every published release (Stage 6+).
- No Apple assets/fonts anywhere in the image (CI lints for SF Pro names,
  Apple icon hashes, and trademark strings).

## 7. CI

`.github/workflows/` (implemented at Stage 7): build → QEMU bootchart →
compositor protocol tests → compat-layer smoke test → publish ISO + SBOM +
sources as release artifacts.
