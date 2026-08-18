# Changelog

## 2026.08.19 — Aura OS 2.0 "Revolution" — Distribution-Ready Release

### Revolutionary System-wide Improvements

- **Core Shield (System Integrity Protection)**: New `init/src/shield.c` module
  - Read-only system volume enforced at boot (dm-verity compatible)
  - SHA-256 integrity verification of critical system files
  - Developer Mode toggle to disable for updates
  - All tampering logged to .aura-crash records

- **PAM Authentication**: Replaced demo password with real Pluggable Authentication Modules
  - Full PAM integration via `init/src/auth.c`
  - Service config at `/etc/pam.d/aura` for system user auth
  - Multi-user support with account management
  - Backward-compatible fallback if PAM unavailable

- **Real Font Rendering (FreeType + Inter)**:
  - TrueType/OpenType font support via FreeType2 in `compositor/shell/font.c`
  - Inter typeface (SIL OFL 1.1) — same visual role as SF Pro, legally independent
  - Cached default fonts at 11pt, 13pt, 22pt (bold), and 34pt (bold)
  - UTF-8 text rendering with proper glyph kerning
  - Replaces the 5x7 bitmap font for all shell chrome

- **Kawase Blur Effects**:
  - Real-time dual-filter gaussian blur in `compositor/shell/blur.c`
  - Frosted-glass menu bar and Dock with 3-pass Kawase blur
  - Tinted translucency for surface overlays

- **XWayland Integration**:
  - Embedded XWayland server managed by the compositor
  - X11 windows get native Aura OS chrome (title bars, traffic lights, shadows)
  - Lazy start on first X11 client connection
  - Per-window X11 to Wayland mapping with full decorations

- **Namespace Sandboxing for Windows Apps**:
  - New `compat-layer/src/sandbox.rs` module for per-app containers
  - Isolated mount, PID, network, and UTS namespaces per Wine prefix
  - `compat-layer/scripts/aura-sandbox.sh` for shell-level sandbox setup
  - seccomp BPF filter baseline
  - Degraded-mode fallback when running without CAP_SYS_ADMIN

- **Boot Splash Screen**:
  - Framebuffer-based silent boot splash in `init/splash/aura-splash.c`
  - "AURA OS" wordmark centered with pulsing glow animation
  - No Plymouth, no text mode, no kernel messages on display
  - 50ms refresh rate, runs from initramfs before root mount

### Compositor Enhancements

- Built-in blur for menu bar and Dock frosted-glass surfaces
- FreeType font integration for all text rendering
- XWayland server management with full scene-graph integration
- Server state tracks wlr_compositor pointer for XWayland initialization
- Window shadow improvements with tiered rendering

### Init System Upgrades

- aura_auth_user() and aura_auth_check() for PAM-based login
- shield_activate(), shield_verify(), shield_disable() for Core Shield
- Updated Makefile with PAM and shield module compilation
- Crash records now include integrity violation events

### Compat Layer

- Rust sandbox module with full namespace isolation
- Shell script aura-sandbox.sh for unshare-based sandboxing
- Seccomp filter infrastructure
- Per-app prefix directory creation with sandbox scaffolding

### Build and CI

- PAM libraries (libpam0g-dev) included in all CI jobs
- FreeType2 dependencies (libfreetype6-dev) for font rendering
- Boot splash tested and verified in CI pipeline
- Pre-built PAM config shipped in target image
- Buildroot external tree updated for new packages

### Documentation

- Updated README with v2.0 feature set
- Architecture docs reflect Core Shield, PAM, XWayland, and sandboxing
- CI badges updated for new component tests

## 2026.08.18

- system-apps: add the demo composite and the suite verification README
- system-apps: add Dev Console, Widgets, and the App Guard dialog
- system-apps: add About This Aura, Firewall, Aura Vault, Crash Reports
- system-apps: add Activity, App Center, and Software Update
- system-apps: add Settings, the unified 15-section preferences app
- system-apps: add Files, the Finder-style file manager
- system-apps: add the aura-ui shared toolkit and the Spotlight calculator
- compat: add the pixel-verified GUI window capture
- compat: add the App Center catalog and the real-Wine e2e suite
- compat: add the hidden compat tree scripts, file associations, and profiles
- compat: add aura-exec, the silent Windows-file launcher shim (Rust)
- docs: update architecture, legal, and build docs for the wlroots compositor
- compositor: implement the Wayland compositor (bar, Dock, chrome, login screen)
- compositor: add shell drawing primitives and visual effects math
- compositor: add the window-manager core (pure state machine, unit tested)
- compositor: scaffold aura-shell workspace with the design-token system
- boot: add aura-splash, the silent boot splash (initramfs, no Plymouth)
- docs: mark stage 2 done — aura-init is PID 1
- build: switch PID 1 to aura-init and package it as a Buildroot package
- init: add stage-2 service configuration and unit-test suite
- init: add aura-init — the custom PID 1 (C, statically linked)
- chore: ignore aura-init build output
- docs: mark stage 1 done in the roadmap and update quick start
- build: add QEMU smoke-test script for the stage-1 gate
- build: add stage-1 board support — silent boot discipline and identity
- build: add stage-1 auraos_defconfig (minimal system, black-screen gate)
- kernel-config: add canonical stage-1 kernel fragment for x86_64
- build: add Buildroot external-tree wiring and pinned-fetch wrapper
- build: pin Buildroot 2026.05.x stable for official Linux 6.18 support
- docs: add BUILD.md specifying the build pipeline and image invariants
- docs: add LEGAL.md and NOTICE documenting kernel foundation and GPL compliance
- docs: add ARCHITECTURE.md with full technical design
- docs: add README with project vision, architecture, and build roadmap
