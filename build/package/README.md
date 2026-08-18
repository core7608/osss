# Aura OS packages (Buildroot external tree)

| Package | Stage | Description |
|---|---|---|
| `aura-init` | 2 ✅ | Custom init (C, statically linked, PID 1) — shipped |
| `aura-wlroots` | 6 ✅ | wlroots 0.19 (MIT) built from source — the compositor library |
| `aura-systemd-boot` | 6 ✅ | silent UEFI bootloader with the Aura splash (timeout 0) |
| `aura-shell` | 3 ✅ | The wlroots Wayland compositor (C) — built & verified |
| `aura-exec` | 4 ✅ | Windows-file launcher shim (Rust) — built & e2e-verified |
| `aura-wine` | 4 ✅ | Wine 11.x built from unmodified source into the hidden tree |
| `aura-dxvk` / `aura-vkd3d-proton` | 4 ✅ | D3D9-12 → Vulkan translators (mingw cross-builds) |
| `aura-system-apps` | 5 ✅ | The full 13-app suite — built & unit-tested |
| `aura-fonts` / `aura-icons` | 3 | Inter + IBM Plex (OFL); Lucide + original artwork |
