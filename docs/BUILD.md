# Aura OS — Build Guide

Status: **foundation phase.** This document specifies the build pipeline and its
invariants. The exact scripts land in `build/` during Stage 1 of the roadmap
(see README) — the commands below are the contract those scripts will implement
and that CI will enforce.

---

## 1. Build host requirements

- Linux x86_64 host (any distro; containerized builds are canonical)
- ≥ 16 GB RAM, ≥ 60 GB free disk, 4+ cores
- Packages: `git`, `make`, `gcc`, `g++`, `binutils`, `flex`, `bison`,
  `gettext`, `rsync`, `cpio`, `python3`, `unzip`, `bc`, `wget`, `file`,
  `qemu-system-x86_64` (for smoke tests), Rust toolchain (for host-side tools)
- 64-bit UEFI target machine or QEMU (OVMF) for testing

## 2. Toolchain strategy

- **Buildroot external toolchain** (musl, glibc for the compat layer):
  - `musl` static for `aura-init` and boot-critical binaries (small, auditable,
    no early dynamic-linking failures)
  - `glibc` for the session (Wine requires glibc; `aura-shell` links glibc)
- Rust components (`aura-shell`, `aura-exec`, system apps) are built by
  Buildroot's rust package against the same sysroot, guaranteeing ABI
  consistency across the image.

## 3. Repo layout of `build/` (Buildroot external tree)

```
build/
├── external.mk / external.desc       # BR2_EXTERNAL=auraos wiring
├── configs/auraos_defconfig          # the one true configuration
├── board/auraos/
│   ├── kernel.config.fragment        # merged into the 6.18 LTS .config
│   ├── rootfs-overlay/               # /etc/os-release, fstab, identities, shims
│   ├── post-build.sh                 # identity, associations, hidden .compat
│   ├── post-image.sh                 # ISO + EFI image assembly, SBOM hook
│   └── genimage.cfg
├── package/aura-init/                # our init (C, musl)
├── package/aura-shell/               # compositor + shell clients
├── package/aura-exec/                # Windows-file launcher shim
├── package/aura-wine/                # Wine 11 from source, into .compat
├── package/aura-system-apps/         # Files, Settings, Activity, App Center…
├── package/aura-fonts/               # Inter, IBM Plex (OFL)
├── package/aura-icons/               # Lucide + original Aura artwork
└── support/scripts/run-qemu.sh       # OVMF smoke test + bootchart capture
```

Buildroot itself is fetched by `make` (pinned version + hash in
`external.desc`/CI) — never vendored into git.

## 4. Building

```sh
cd build
make BR2_EXTERNAL=$PWD -C buildroot auraos_defconfig   # one-time setup
make BR2_EXTERNAL=$PWD -C buildroot                    # ~30–60 min first run
```

Outputs (in `build/output/images/`):

| Artifact | Purpose |
|---|---|
| `auraos.iso` | installable/live ISO (UEFI) |
| `auraos.img` | direct-to-disk image |
| `sources.tar.xz` | corresponding source archive (GPL compliance, see LEGAL.md §3) |
| `legal-info/` | per-package license manifest + texts |
| `sbom.json` | software bill of materials |

## 5. Testing

```sh
make run-qemu        # boots the ISO under QEMU/OVMF
```

Stage gates enforced by `aura-bootchart` in CI:

1. **Stage 1 gate:** image boots; black screen; no visible Linux branding in
   any frame; boot ≤ 10 s.
2. **Stage 2 gate:** power-on → login screen (zero raw kernel text);
   `uname -a` → Aura OS.
3. **Stage 4 gate:** Notepad++ installs from App Center, launches sandboxed,
   its window integrates (screenshot diff).
4. **Stage 6 gate:** ISO installs to a fresh UEFI VM; Core Shield, App Guard,
   multi-user, Aura Vault verified.

## 6. Image invariants (never regress)

- `/etc/os-release`: Aura OS identity only (see ARCHITECTURE.md §7).
- `/usr/lib/aura/.compat/` exists, hidden, owned by the compat layer.
- `.exe/.msi/.bat` → `aura-exec` associations registered via
  shared-mime-info + desktop entries.
- No Terminal/package-manager entries in any menu; Dev Console gated.
- Custom systemd-boot theme installed; no GRUB default branding.
- SBOM + legal-info present in every published release.
- No Apple assets/fonts anywhere in the image (CI lints for SF Pro names,
  Apple icon hashes, and trademark strings).

## 7. CI

`.github/workflows/` (implemented at Stage 7): build → QEMU bootchart →
compositor protocol tests → compat-layer smoke test → publish ISO + SBOM +
sources as release artifacts.

---

*This file will be replaced/extended by the concrete buildroot tree in Stage 1
of the roadmap; the invariants above stay in force for all later stages.*
