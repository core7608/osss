# Aura OS releases

## 2.0 "Revolution" — 2026.08.19

Aura OS 2.0 is the **distribution-ready release** — the operating system is now
ready for real-world deployment with professional-grade security, typography,
graphics, and application compatibility.

### What's new

| Feature | Description |
|---|---|
| **Core Shield** | System Integrity Protection — read-only system volume, checksum verification, tamper detection |
| **PAM Login** | Real Pluggable Authentication Modules — no more demo passwords |
| **FreeType Text** | Vector font rendering with Inter typeface replaces the 5x7 bitmap font |
| **Kawase Blur** | Frosted-glass menu bar and Dock with real-time gaussian blur |
| **XWayland** | Run X11 applications alongside native Wayland windows |
| **Wine Sandbox** | Per-app namespace isolation for Windows applications |
| **Boot Splash** | Silent framebuffer boot animation — no kernel text |

### Artifacts

- `auraos.img` — bootable GPT disk image (ESP + root)
- `rootfs.iso9660` — live ISO for USB media
- `SHA256SUMS` — checksums for all artifacts
- `sbom.json` — software bill of materials
- `auraos-2.0-sources.tar.gz` — all source code (kernel, buildroot, Aura components)

### Signing

All artifacts are signed with Ed25519 (public key in the release notes).

### Build variants

- **x86_64** — modern desktop/laptop (x86-64-v3)
- **aarch64** — ARM64 devices (Raspberry Pi, etc.)
- **Legacy x86** — older hardware (x86-64-v1)

### Requirements

- UEFI boot (x86_64, aarch64)
- 4 GB RAM minimum (8 GB recommended)
- 32 GB storage minimum
- GPU with Vulkan or OpenGL ES 3.0 support (for compositor)