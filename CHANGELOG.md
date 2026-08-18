# Changelog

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
