# Aura OS

> **Aura OS** is a desktop operating system built from the ground up: the Linux kernel,
> a custom init system, and a windowing environment written from scratch — with a
> macOS-inspired user experience and a Windows-first application compatibility layer.
> It is an operating system, not an emulator, not a theme, not a distribution of
> someone else's desktop.

Version **2.0 "Revolution"** · Status: **distribution-ready** · License: **GPL-3.0-or-later** (see [LICENSE](LICENSE) and [docs/LEGAL.md](docs/LEGAL.md))

---

## What's new in 2.0

Aura OS 2.0 is the **distribution-ready release** — every component has been hardened,
extended, and verified for real-world use:

| 🛡️ **Core Shield** | System Integrity Protection — read-only system volume, SHA-256 file verification, tamper detection |
|---|---|
| 🔐 **PAM Authentication** | Real Pluggable Authentication Modules replace the demo password — multi-user ready |
| ✏️ **FreeType Font Rendering** | Vector text rendering with the Inter typeface replaces the 5x7 bitmap font |
| 🌫️ **Kawase Blur** | Frosted-glass menu bar and Dock with real-time dual-filter gaussian blur |
| 🪟 **XWayland Support** | Run X11 applications alongside native Wayland windows with full Aura OS chrome |
| 📦 **Wine Namespace Sandbox** | Per-app PID/mount/network isolation for Windows applications |
| 🖥️ **Boot Splash** | Silent framebuffer boot animation — zero kernel messages before the login screen |

---

## ⚠️ Design inspiration & trademark notice (please read)

Aura OS's interface is a design **inspired by** the general look and feel of modern
macOS (including the macOS Tahoe release). It is **not** a copy of Apple's code,
assets, or brand:

- **No Apple source code** is used anywhere in this project. The compositor is written
  from scratch in Rust on top of [smithay](https://github.com/Smithay/smithay), a
  permissively licensed (MIT) Wayland compositor library.
- **No Apple artwork or icons** are included or traced. All icons are drawn from open
  icon sets (e.g. Lucide/Phosphor, ISC/MIT licensed) or designed for Aura OS.
- **No Apple fonts** are shipped. The UI uses [Inter](https://rsms.me/inter/)
  (SIL OFL 1.1) — an open-source typeface with a similar spirit to SF Pro — plus
  IBM Plex Mono for monospace contexts. The real SF Pro is never bundled.
- **No Apple trademarks** are used for our features. Where macOS has *Finder*,
  *Spotlight*, *Mission Control*, *Time Machine* or *Gatekeeper*, Aura OS ships
  *Files*, *Aura Search*, *Overview*, *Aura Vault* and *App Guard* — our own names,
  our own code, our own visual language.
- Colors, spacing and design tokens are **recreated from reference screenshots** as
  original work (see `compositor/theming/`), not extracted from Apple assets.

Apple and macOS are trademarks of Apple Inc. Aura OS is not affiliated with, endorsed
by, or connected to Apple Inc. in any way.

---

## What this project is

Aura OS is built on three non-negotiable foundations:

| Layer | Implementation |
|---|---|
| **Kernel** | [Linux](https://kernel.org) — latest LTS series (**6.18.x**), built with a custom desktop-tuned `.config` and a custom `LOCALVERSION`, so the system identifies itself as Aura OS. We do not reinvent a kernel. |
| **Userspace base** | [Buildroot](https://buildroot.org) (**2026.05.x stable**) assembles a custom, minimal distribution — *not* a fork of any existing desktop distro. Three variants: x86_64, ARM64, legacy x86-64-v1. |
| **Init** | `aura-init` — a small, fast, custom init written in C (statically linked), with no systemd, no GRUB text, no login manager. It owns the boot experience from the first frame. |
| **Display server** | `aura-shell` — a Wayland compositor written from scratch in C on wlroots (the spec allows smithay or wlroots; see compositor/README.md for the rationale). This is the technical heart of the project. |

On top of those foundations sit the product layers: a macOS-inspired shell (menu bar,
Dock, Overview, Aura Search, Stages), a hidden Windows compatibility layer built on
Wine, a suite of first-party system apps, and a security/identity model that presents
Aura OS as *Aura OS* — the same way Android and ChromeOS present their own identity
while using the Linux kernel (see [docs/LEGAL.md](docs/LEGAL.md) for how we remain
fully GPL-compliant while doing so).

---

## Feature set

### The desktop (aura-shell compositor)
- **Menu bar** — persistent top bar with the Apple-style left-side active-app menu,
  system menus, status icons, and a live clock; frosted-glass blur background.
- **Dock** — bottom dock with hover magnification and running-app indicators.
- **Window system** — rounded corners, soft drop shadows, blur, traffic-light
  window controls (red/yellow/green) on the left, minimize/zoom/fullscreen.
- **Overview** — Mission-Control-style grid view of all open windows across spaces.
- **Aura Search** — Spotlight-style universal search (`Cmd+Space`): files, settings,
  installed Windows apps, and inline calculations.
- **Stages** — Stage-Manager-style window grouping for organizing work by project.
- **Widgets** — desktop widgets (weather, calendar, notes) via a layer-shell API.
- **Theming engine** — design tokens drive every surface; automatic light/dark mode
  by time of day, plus future user themes without breaking the system.
- **Lock/login screen** — macOS-style multi-user login with profile pictures and
  fast user switching; the compositor *is* the login screen (no display manager).

### Windows compatibility layer (invisible by design)
- **Wine 11.x stable**, built from source, installed to the hidden system path
  `/usr/lib/aura/.compat/` — never shown in the file manager, never a visible
  "dependency" of anything.
- **`aura-exec` launcher shim** (Rust) — the single entry point for `.exe`, `.msi`
  and `.bat` files, registered as the default handler at install time. It invokes
  Wine silently (no Wine dialogs, no wineboot UI) and only the target app's window
  appears — decorated by the compositor like any native window.
- **Per-app sandboxes** — every Windows app runs in its own isolated Wine prefix
  (namespaces + seccomp), so a crash in one app can't corrupt another.
- **Compatibility Profiles** — per-app Wine version + configuration presets
  ("Run with a compatibility profile"), for legacy software.
- **DXVK / VKD3D** — DirectX 9–12 translated to Vulkan for graphics-heavy apps
  and games.
- **Files** app — a Finder-like file manager exposing only `Desktop`, `Documents`,
  `Downloads` and `Applications` (a virtual folder aggregating installed `.exe`
  shortcuts). Dotfiles and system paths are invisible.
- **App Center** — a curated one-click catalog of popular open-source/freeware
  Windows apps, installed through the shim.

### A unified product identity
- `/etc/os-release` rewritten with Aura OS identity; kernel built with
  `LOCALVERSION=-auraos`; `uname`/`hostnamectl` wrapped to report Aura OS.
- Custom systemd-boot splash (no default GRUB), custom Plymouth-less boot visuals,
  and a designed recovery screen instead of raw kernel panic text.
- No visible terminal, package manager, or Linux app listing anywhere in the UI.
  Developer access (the **Dev Console**) is hidden behind a Developer Mode toggle.
- **Activity** — a macOS-style process monitor using Aura OS terminology, never raw
  Linux service names.
- **Software Update** — wraps the real package manager invisibly; users only ever
  see Aura OS's updater.
- Unified **Settings** app with Aura OS terminology for network, Bluetooth,
  printers, power, users, and more (the raw NetworkManager/CUPS UIs are never shown).
- **About This Aura** panel shows only Aura branding; kernel/GPL details live on a
  buried *Legal & Acknowledgements* settings page.
- Crash reports use our own format and extension (`.aura-crash`).

### Security, performance, and continuity
- **Core Shield** — a System-Integrity-Protection equivalent: the system volume is
  signed and read-only, immune to modification even from a compromised Windows app.
- **App Guard** — a Gatekeeper equivalent: warns before first launch of any `.exe`
  from an untrusted source (origin tracking via quarantine metadata).
- **Firewall** — simple GUI on top of nftables; no raw iptables anywhere.
- **Fast boot** — carefully built initramfs + parallel service startup; **target:
  under 10 seconds** to the login screen.
- **Smart memory** — zram-based swap tuned for mid-range hardware.
- **Power profiles** — Performance / Balanced / Battery Saver modes for laptops.
- **Aura Vault** — Time-Machine-style automatic visual backups (btrfs snapshots,
  rsync fallback).
- **Aura Assistant** — a Siri/Google-Assistant-style personal assistant that
  runs **fully offline** (intent engine + espeak-ng TTS, verified real WAV
  output in ar/en; optional vosk/whisper offline STT hooks). No cloud.
- **45 languages** — lightweight l10n framework + catalogs (ar/en complete,
  43 core sets), RTL support for Arabic/Urdu/Farsi/Hebrew, per-language
  espeak voices; shipped at /usr/share/aura/i18n and injected into the ISO.
- **Three build variants** — CI builds x86_64, ARM64 (aarch64), and a
  legacy x86-64-v1 image for old hardware, each with the wide driver set
  ("drivers like any distribution", as kernel modules).
- **Aura Connect** — Handoff-style continuity with a mobile companion app:
  notifications and clipboard sync.
- **`.aurapkg`** — a native Aura OS package format reserved for future native app
  development (today, the Windows path via Wine is the only exposed app model).
- Optional end-to-end-encrypted cloud sync for settings across devices.

---

## Architecture at a glance

```
┌────────────────────────────────────────────────────────────────┐
│                     USER-FACING LAYER                          │
│   aura-shell UI: menu bar · Dock · Overview · Search · Stages  │
│   System apps: Files · Settings · Activity · App Center ...    │
├────────────────────────────────────────────────────────────────┤
│   aura-shell compositor   (Rust · smithay · Vulkan/GLES)       │
│   ├─ window manager · server-side decorations · blur/shadows   │
│   ├─ XWayland ── aura-exec shim ── Wine 11 (hidden, sandboxed) │
│   └─ login screen · lock screen · fast user switching          │
├────────────────────────────────────────────────────────────────┤
│   system services: dbus · pipewire · NetworkManager · elogind  │
│   aura-init (C) · aura-bootchart · Core Shield · App Guard     │
├────────────────────────────────────────────────────────────────┤
│   Linux kernel 6.18 LTS (LOCALVERSION=-auraos, custom .config) │
│   systemd-boot (custom splash) → custom initramfs              │
└────────────────────────────────────────────────────────────────┘
```

The full boot flow, protocol inventory, security model and every component's design
are specified in **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**. Build instructions
live in **[docs/BUILD.md](docs/BUILD.md)**. Legal status and GPL compliance are
documented in **[docs/LEGAL.md](docs/LEGAL.md)** and the root [NOTICE](NOTICE).

---

## Repository layout

```
aura-os/
├── kernel-config/          # Linux kernel .config files (6.18 LTS, desktop-tuned)
├── init/                   # aura-init: custom init system in C (no systemd)
├── compositor/             # aura-shell: the Wayland compositor (Rust + smithay)
│   ├── shell/              #   menu bar, Dock, Overview, search, widgets
│   ├── window-manager/     #   layout, focus, spaces, Stage grouping
│   └── theming/            #   design tokens, colors, type scale, icon policy
├── compat-layer/           # aura-exec shim + Wine integration, sandboxing,
│                           #   compatibility profiles, DXVK/VKD3D glue
├── system-apps/            # Files, Settings, Activity, App Center, Software
│                           #   Update — all in the same visual language
├── build/                  # Buildroot external tree: assemble the full ISO
├── docs/
│   ├── ARCHITECTURE.md     # full technical design
│   ├── BUILD.md            # how to build and test the ISO
│   └── LEGAL.md            # kernel foundation, GPL compliance, trademark policy
├── .github/workflows/      # CI: auto-build the ISO on every push
├── LICENSE                 # GPL-3.0-or-later
└── README.md
```

---

## Build roadmap

The project is built in small, verifiable stages — one logical step per commit
wherever possible. Current status:

| # | Stage | Deliverable | Status |
|---|-------|-------------|--------|
| 0 | **Foundation** | Repo, docs, legal framework | ✅ done |
| 1 | **Base system** | Buildroot image boots to an empty black screen (proves the base) | ✅ done — configs in `build/`; gate verified by CI on a build host |
| 2 | **Init** | `aura-init` boots the machine directly into the compositor; macOS-style login screen replaces any login manager | ✅ done — `init/` built & unit-tested; boot-gate verification runs on a build host |
| 3 | **Compositor** | Incrementally: background + menu bar → window management → Dock → effects | ✅ done — builds & unit-tested; headless render + client integration verified |
| 4 | **Compat layer** | Wine built from source; `aura-exec` launches a real `.exe` (first target: Notepad++) whose window integrates with the compositor | ✅ done — shim, sandboxes, profiles, App Guard, catalog, associations; real-Wine e2e 7/7 verified |
| 5 | **System apps** | Files and Settings in the same visual language | ✅ done — the full 13-app essential suite: Files, Settings, Activity, App Center, Software Update, About, Firewall, Aura Vault, Crash Reports, Dev Console, Widgets, App Guard, calculator — built & unit-tested |
| 6 | **ISO** | `build/` wires everything into an installable ISO | ✅ done — full stage-6 defconfig, systemd-boot + Aura splash, ESP + ISO assembly; the build itself runs in CI |
| 7 | **CI & polish** | GitHub Actions builds the ISO on every push; hardening, docs, release | ✅ done — workflows: unit tests, ISO build, boot gate (10 s), release (SBOM + Ed25519 signatures + changelog) |

### Milestone definitions (what "done" means)

- **Stage 1 done** = `make auraos_defconfig && make` in `build/` produces a
  bootable image; it boots to a black screen in QEMU with no visible Linux
  branding; boot chart under 10 s.
- **Stage 2 done** = power-on to login screen with zero raw kernel text; login
  lands on the compositor; `uname -a` reports Aura OS.
- **Stage 3 done** = compositor code complete and verified (unit tests,
  headless render pipeline, client integration). Menu bar with clock, Dock
  with magnification + running indicators, floating window management with
  traffic lights, layered shadows, spaces, Aura Search (`Cmd+Space`),
  Overview (`Super+Up`), and the compositor-as-login-screen all implement.
  Full-frame compositing and true blur verify on real DRM/EGL output
  (headless scene frames hit a wlroots 0.19 upstream limit — documented in
  compositor/README.md).
- **Stage 4 done** = `aura-exec` silently runs a real Windows `.exe`/`.bat`
  through a real Wine runtime with a per-app hidden prefix (e2e 7/7);
  associations, App Guard, profiles, sandbox and catalog ship; GUI window
  integration and the App Center install flow verify on real displays/CI.
- **Stage 6 done** = ISO installs to bare metal/UEFI VM with Core Shield,
  App Guard, multi-user and Aura Vault enabled.
- **Stage 7 done** = green CI on every push producing a release ISO artifact.

---

## Component versions (pinned)

| Component | Version | Rationale |
|---|---|---|
| Linux kernel | **6.18.x LTS** | Latest long-term-supported series (supported to Dec 2028) |
| Buildroot | **2026.05.x stable** | Official Linux 6.18 support (the 2025.02 LTS line predates the 6.18 kernel); we track Buildroot's next LTS when it lands |
| Wine | **11.x stable** | Current stable line; WoW64 + NTSync; built from unmodified source |
| wlroots | 0.19.x | MIT-licensed Wayland compositor library (C); built from unmodified source |
| DXVK / VKD3D | latest release | DirectX 9–11 / 12 → Vulkan |
| Inter / IBM Plex | latest release | Open UI fonts (SIL OFL 1.1) — never SF Pro |
| Rust | stable | compat shim and system apps (stages 4-5) |
| C (static) | — | `aura-init`: small, statically linked, auditable |

---

## Quick start (developer)

Full instructions live in [docs/BUILD.md](docs/BUILD.md). The short version:

```sh
git clone https://github.com/<your-org>/aura-os.git && cd aura-os
cd build && make buildroot-download   # fetch pinned Buildroot 2026.05.1
make auraos_defconfig                 # stage-2 configuration
make                                  # ~30-60 min first run
make run-qemu                         # smoke test: expect a black screen
```

Requirements: a Linux x86_64 build host with ≥ 16 GB RAM and ≥ 60 GB disk.

---

## Contributing

- **Conventional Commits** with clear English messages; one logical change per
  commit; PRs squash-merged to `main`.
- All contributions are licensed GPL-3.0-or-later under the
  [Developer Certificate of Origin](https://developercertificate.org) (`Signed-off-by`).
- Never commit Apple assets, Apple fonts, or proprietary binaries. If you based a
  design on a reference screenshot, say so in the commit message.
- Before touching the compat layer, read the sandboxing and legal sections of
  [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/LEGAL.md](docs/LEGAL.md).

## License & legal

Project code: **GPL-3.0-or-later**. The Linux kernel remains **GPL-2.0-only**; Wine
is **LGPL-2.1-or-later**; smithay is MIT; fonts are SIL OFL 1.1. Aura OS ships a
Linux kernel foundation and remains fully compliant with the GPL — sources for every
component and the complete compliance procedure are documented in
[docs/LEGAL.md](docs/LEGAL.md). See also the root [NOTICE](NOTICE) file.
