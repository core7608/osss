# Aura OS — Technical Architecture

Version 0.1 · Foundation phase · Owner: platform team

This document is the authoritative technical design for Aura OS. It describes how
the system boots, how the compositor works, how the Windows compatibility layer is
integrated, how Aura OS presents a unified product identity on a Linux foundation,
and how the security model protects the user. Legal status of every component is in
[LEGAL.md](LEGAL.md); build mechanics are in [BUILD.md](BUILD.md).

---

## 1. Design principles

1. **Own the boot.** From firmware handoff to the login screen, every frame is
   rendered by Aura OS code. No GRUB menu, no distro splash, no kernel text.
2. **One visual language.** Every surface — compositor chrome, system apps, error
   and recovery screens — is driven by a single design-token system.
3. **Windows-first apps, invisibly.** The user installs and runs `.exe`/`.msi`
   files; Wine is an implementation detail, hidden and sandboxed.
4. **Product identity, honest internals.** The UI never presents itself as
   "Linux" — exactly as Android and ChromeOS do not — while the kernel foundation
   and GPL obligations remain fully documented (LEGAL.md) and the source is
   published for every binary we ship.
5. **Defense in depth.** A compromised Windows app must not be able to touch the
   system volume, other apps' data, or the network without permission.
6. **Fast and light.** Boot under 10 seconds; idle memory under ~700 MB; smooth on
   mid-range hardware.

---

## 2. System overview

```
┌─────────────────────────────────────────────────────────────────────────┐
│                              USER SESSION                                │
│  ┌───────────────────────────────────────────────────────────────────┐   │
│  │ aura-shell compositor (Rust + smithay)                             │   │
│  │  ├─ shell/      menu bar · Dock · Overview · Stages · widgets      │   │
│  │  ├─ wm/         layout · focus · spaces · traffic lights · FX      │   │
│  │  ├─ theming/    design tokens · type scale · icon policy           │   │
│  │  ├─ search/     Aura Search daemon + UI                            │   │
│  │  └─ session/    login screen · lock · fast user switching          │   │
│  └───────────────┬───────────────────────────────────────────────────┘   │
│  system apps ────┤  Files · Settings · Activity · App Center · Updater  │
│                  │  (all Rust, aura-ui toolkit, one design language)     │
├──────────────────┼───────────────────────────────────────────────────────┤
│  Wayland         │ xdg-shell, layer-shell, session-lock, aura-shell-v1   │
├──────────────────┼───────────────────────────────────────────────────────┤
│  XWayland (one   │  aura-exec shim (Rust) ──► Wine 11 (hidden)           │
│   per Windows    │  sandboxed prefixes · profiles · DXVK/VKD3D           │
│   app, sandbox)  │                                                       │
├──────────────────┼───────────────────────────────────────────────────────┤
│  System bus      │  dbus · elogind · pipewire · NetworkManager · CUPS    │
│  aura-init (C)   │  boot orchestration · service supervision · recovery  │
│  Core Shield     │  signed read-only system volume                       │
├──────────────────┼───────────────────────────────────────────────────────┤
│  Linux 6.18 LTS  │  LOCALVERSION=-auraos · desktop-tuned .config         │
│  systemd-boot    │  custom Aura splash theme                             │
│  initramfs       │  custom, minimal, silent                              │
└──────────────────┴───────────────────────────────────────────────────────┘
```

---

## 3. Boot path

### 3.1 Firmware → bootloader

UEFI-only (x86_64 first; CSM/BIOS unsupported). We use **systemd-boot**
(`systemd-boot` is a simple, auditable EFI stub manager) with a fully custom
Aura splash theme — never the default GRUB. Entry selection is hidden: a single
"Aura OS" entry, with a recovery entry reachable only by holding a key during
boot (the **Aura Recovery** environment, §9).

### 3.2 Initramfs

Built by Buildroot as a minimal static busybox/musl image, extended with our own
pieces:

- `aura-splash` — a tiny DRM/KMS framebuffer program that paints the Aura wordmark
  and progress bar directly, before the compositor exists. No Plymouth dependency,
  no text mode.
- `aura-recovery` — panic/error capture (§9).
- Only drivers needed to mount the real root (NVMe/SATA, filesystem) are included.

The initramfs hands off to the real root silently; any kernel message is captured
and re-rendered by `aura-splash` as a designed error state.

### 3.3 aura-init (custom init, C + musl, static)

`aura-init` replaces systemd/OpenRC as PID 1. It is small (~4–6 kLOC), static,
seccomp-confined, and deliberately boring:

- **Stage 0 (early):** mount virtual filesystems, set hostname/identity
  (`Aura OS`), apply zram swap (§12), start `audit`-style logging into the
  Aura log store.
- **Stage 1 (services):** start the system bus, elogind, pipewire/wireplumber,
  NetworkManager, CUPS — **in parallel with an explicit dependency graph**, not a
  sequential rc order. A minimal readiness protocol (dbus name + health check)
  gates what waits on what.
- **Stage 2 (session):** spawn the compositor on the seat. The compositor *is*
  the login screen; there is no display manager at all. On logout, aura-init
  respawns it (supervision with exponential backoff, crash dumps written as
  `.aura-crash`, §8.7).
- **Stage 3 (target reached):** systemd-boot-style "target" semantics replaced by
  a single `aura-init.target` marker; `aura-bootchart` records the timeline.

### 3.4 Boot time budget (target < 10 s, measured cold on SSD)

| Phase | Budget | Technique |
|---|---|---|
| Firmware (UEFI) | ≤ 2.0 s | out of our control; documented baseline |
| systemd-boot | ≤ 0.3 s | silent, single entry |
| Kernel + initramfs | ≤ 1.5 s | trimmed config, gzip/xz initramfs, no module probing beyond needs |
| aura-init stages 0–1 | ≤ 1.5 s | parallel startup, static binaries, zram early |
| Compositor to login screen | ≤ 2.5 s | precompiled shaders, cached fonts, deferred services |
| **Total to interactive login** | **≤ 8 s** | `aura-bootchart` enforces this in CI |

Everything after login (Dock populated, widgets live) proceeds opportunistically
so perceived startup is never blocked by it.

---

## 4. aura-shell — the Wayland compositor

Written from scratch in **C on wlroots 0.19** (the spec allows smithay or
wlroots; the pinned build environment's registry serves smithay only up to
v0.7/2019, so the project uses the explicitly allowed second option — see
compositor/README.md). This is the most important component; it is also the
login screen, the lock screen, and the host of all shell chrome. Implemented
in `compositor/` and verified (unit tests, headless render-pipeline pixel
checks, 3-cycle client integration) in the build environment.

### 4.1 Process/thread model

- **Single-threaded server core:** wlroots backend (DRM/Wayland/X11, headless
  for CI), renderer (gles2, pixman fallback), allocator (gbm/dmabuf, shm
  fallback), and the wlr_scene scene graph. Frame flow: output frame →
  `wlr_scene_output_commit` with damage tracking; headless testing uses a
  manual swapchain-free path plus the dedicated render-pipeline harness
  (`compositor/tests/render_test.c`).
- **Compositor-drawn chrome:** the menu bar, Dock, window title bars, search
  overlay and login screen are drawn by the compositor itself into CPU pixel
  buffers (`shell/buffer.c` — a `struct wlr_buffer` exposing data-pointer
  access, imported natively by both renderers) and composited as scene nodes.
  Out-of-process shell plugins over a private `aura-shell-v1` protocol remain
  the plan for widgets and heavy panels (ARCHITECTURE §4.2), keeping the core
  crash-proof.

### 4.2 Protocols implemented

| Protocol | Use |
|---|---|
| `xdg-shell` (stable) | all client windows |
| `layer-shell` | bar, Dock, widgets, overlays |
| `ext-session-lock-v1` | lock screen |
| `xdg-activation-v1` | focus handoff for App Center installs, search |
| `xdg-decoration` | server-side decorations (traffic lights drawn by us) |
| `viewporter`, `fractional-scale-v1`, `damage`, `presentation-time` | correctness + crisp HiDPI |
| `screencopy` + `pipewire` | Overview thumbnails, screen recording |
| `aura-shell-v1` (private) | global menu (app name + menu model), Dock registration (icon, badge, progress), widget surface roles, Stage grouping hints |
| XWayland | rootless; see §5.3 |

### 4.3 Window management

- **Model:** floating (macOS-style), never tiling (implemented in
  `window-manager/wm.c`, pure C, unit tested). Policies: focus follows
  click/app-activation only (MRU stack), minimization to Dock, zoom =
  maximize-with-margins, fullscreen, window snapping assist.
- **Spaces:** per-monitor virtual desktops, `Ctrl+←/→` navigation, animated
  slide. Overview shows all spaces as a grid of window thumbnails (live via
  `screencopy`, idle-refreshed).
- **Stages (Stage-Manager-like grouping):** windows carry a user-assigned *stage*
  label; the left edge of the desktop shows stage piles; switching stages
  animates the grouped set in/out. Implemented entirely in the WM as window
  grouping — no client cooperation required.
- **Traffic lights:** server-side decoration buttons (close/minimize/zoom) drawn
  by the compositor at the left of every title bar (xdg-decoration forced to
  server mode; hit testing in `wm_traffic_light_at`). XWayland windows join
  this path in stage 4 (§5.3). Hover shows the ×/−/+ glyphs.
- **Aura Search:** `Cmd+Space` opens a centered overlay. A system-wide search
  daemon (in-process, sqlite + live index) covers files, settings actions,
  installed Windows apps, and math/unit expressions. Launched apps get focus via
  `xdg-activation`.

### 4.4 Rendering pipeline (visual parity)

Implemented: **damage-tracked scene compositing** → compositor-drawn chrome
with **anti-aliased rounded corners** (signed-distance coverage in the
software rasterizer, 12 px window/tile radii) → **layered soft shadows**
(three concentric rounded rects under every window) → translucent
"frosted v1" bar/Dock backgrounds (alpha + tint). **True dual-Kawase blur**
(½/¼-resolution passes, ~24 px) and **rounded-corner masking of client
surfaces** are the next two rendering increments — both pinned in
compositor/README.md (custom scene pass; corner-cutout/fx-node technique).

XWayland windows are X11 surfaces: the compositor draws them into an offscreen
buffer, applies the same corner mask + shadow (server-side decoration), and
composites them — Windows apps look identical to native ones. CSD-capable X11
apps have their own decorations hidden by the shim (§5.2).

### 4.5 Theming engine

- **Design tokens** in TOML (`compositor/theming/tokens/`): color scales (system
  accent, grays, semantic colors), radii, shadows, spacing, type ramp, motion
  curves (spring/bounce easing for Dock magnification).
- Every compositor surface and every system app reads tokens at runtime through
  a shared `aura-ui` crate — apps *cannot* hardcode colors. This is what makes
  future theming safe.
- **Appearance:** Light / Dark / Auto (Auto follows local sunrise/sunset and
  optionally the light sensor). Token sets are hot-swapped live, no restart.
- **Type:** Inter for UI (SIL OFL 1.1), IBM Plex Mono for code contexts. Fonts
  ship as buildroot packages; no Apple fonts ever.
- **Icons:** Lucide (ISC) base set + custom Aura system icons (our own SVG
  artwork); icon policy forbids tracing Apple glyphs.

### 4.6 Login / lock / fast user switching

The compositor boots into a login screen (macOS-style: user list with profile
pictures, password field with inline shake-on-error, restart/shutdown controls).
Authentication via PAM; sessions via elogind. Lock screen is the same code path
(`ext-session-lock`). Fast user switching keeps other users' compositor
instances alive on background VTs with per-session input isolation.

---

## 5. Windows compatibility layer

Implemented in `compat-layer/` (the `aura-exec` shim, Rust) and
`build/package/aura-wine` + `aura-dxvk` + `aura-vkd3d-proton`. Verified in
the build environment against a real Wine runtime: a mingw-cross-compiled
Windows `.exe` and `.bat` run through the shim with silent per-app prefix
creation, intact output, exact exit-code propagation, App Guard refusal and
approval, and ELF refusal (7/7 e2e checks; see compat-layer/README.md).

### 5.1 Layout under the hidden path `/usr/lib/aura/.compat/`

```
/usr/lib/aura/.compat/
├── runtimes/          wine-11.0, wine-10.x, … (each built from unmodified source)
├── dxvk/  vkd3d/      built per wine-abi, wired via WINEDLLOVERRIDES
├── prefixes/<app-id>/ per-app isolated WINEPREFIX (sandboxed, §5.4)
├── profiles/          compatibility profiles (wine version + config presets)
├── quarantine/        App Guard metadata for untrusted files (§8.4)
├── install/           .exe/.msi install records, shortcut database
└── catalog/           App Center manifests (signed)
```

Nothing under `/usr/lib/aura/.compat/` is ever listed by Files (§6.1), indexed by
Aura Search, or exposed in Settings.

### 5.2 aura-exec — the launcher shim (Rust)

`aura-exec` is the **only** registered handler for `application/x-ms-dos-executable`
(`.exe`), `application/x-msi` (`.msi`), and `application/x-bat` (`.bat`), wired at
image-build time via shared-mime-info + desktop-file entries. Flow:

1. **App Guard check** — read quarantine xattr (§8.4); if untrusted and not yet
   approved, present the Aura warning dialog ("[name] was downloaded from the
   internet. Are you sure you want to open it?") — a compositor-native dialog,
   never a Wine window.
2. **Profile resolution** — map the executable to an install record; if none,
   create a sandboxed prefix on demand (`wineboot` run with UI suppressed:
   `DISPLAY` to a null X server, `WINEDLLOVERRIDES=mscoree,mshtml=`,
   `WINEDEBUG=-all`). Compatibility Profiles (§5.5) select the Wine runtime.
3. **Launch** — `exec` into the selected runtime with the sandbox wrapper
   (§5.4). Environment is scrubbed: no visible Wine branding variables, default
   virtual desktop size off, DPI matched to the compositor scale.
4. **Window integration** — the app connects to the per-app XWayland; the
   compositor applies the standard corner/shadow decoration and shows the app in
   the Dock (via the aura-shell protocol) with its real icon. No Wine window
   chrome, dialogs, or taskbar icons can appear.
5. **Crash handling** — Wine failures produce a `.aura-crash` record with a
   friendly "The application quit unexpectedly" dialog offering Reopen / Report.

`.bat` files are wrapped in a generated launcher that runs them through
`wine cmd /c` invisibly (console output captured, never a visible Wine console).
`.msi` files run `wine msiexec /i` with progress reported by the Aura installer
UI, then register the result in `install/`.

### 5.3 XWayland isolation

Each Windows app gets **its own rootless XWayland server** (chosen at launch by
the shim from a managed pool), which gives three wins: a crash of X11 state kills
only that app; X11 security boundaries map 1:1 to sandboxes (§5.4); and the
compositor can decorate X11 surfaces with the same effects as native ones.
XWayland instances run inside the app sandbox and communicate with the
compositor over a per-app Wayland socket — the app itself never sees the real
session socket.

### 5.4 Per-app sandboxing

Wrapped with a small `aura-sandbox` executor (namespaces + seccomp, modeled on
bubblewrap but compiled into the shim):

- new mount/PID/UTS/net-namespace; **no user namespace by default** (kept
  optional for apps that need it — App Guard shows a stronger warning then)
- the app's `prefixes/<app-id>` bind-mounted r/w; the Wine runtime bind-mounted
  r/o; `/usr`, `/etc` read-only
- seccomp allowlist tuned per profile; `HOME` mapped to the prefix's virtual
  profile; private `/tmp`; no access to the real user home **unless** the user
  grants a folder in the Aura permissions dialog (persisted per app)
- GPU access via the DRI/Vulkan ICD path only; network via the system firewall's
  per-app rules (§8.5)
- crash isolation: prefix corruption affects only that app; a reinstall button
  in App Center rebuilds the prefix

### 5.5 Compatibility Profiles

A *profile* = (Wine runtime version, config preset: Windows version reported,
DXVK on/off + version, virtual desktop, CPU/GPU tweaks, seccomp profile).
Shipped profiles cover Windows 7/10/11 behavior modes and a "Maximum
compatibility" legacy mode. Per-app overrides are stored in
`prefixes/<app-id>/profile.toml`. The UI presents this as a single dropdown in
app settings — "compatibility mode" without ever saying "Wine version".

### 5.6 Graphics

- **DXVK** (D3D9–11) and **VKD3D** (D3D12) translate to Vulkan; built per Wine
  ABI, activated per profile via `WINEDLLOVERRIDES`.
- The compositor owns the Vulkan/GL device and does not share the display with
  Wine — apps render into their XWayland buffer which the compositor composites
  (no fullscreen-exclusive bypass in v1; a future `aura-shell` protocol will add
  zero-copy direct scanout for fullscreen games).

### 5.7 App Center (the "App Store")

A signed catalog of open-source/freeware Windows apps (installers mirrored in
our repository, checksummed, provenance-recorded). One click: App Center
downloads, verifies, runs the installer through `aura-exec` with the progress UI,
registers the app in `install/`, and drops the shortcut into the virtual
Applications folder. No user-visible Wine concepts, ever.

---

## 6. System apps

Implemented in `system-apps/` (C on the shared `aura-ui` toolkit — the same
rasterizer and token system the compositor uses, so one design language is
enforced by construction, not linting). The full essential suite ships and
is unit-tested: Files, Settings (15 sections), Activity, App Center,
Software Update, About This Aura, Firewall, Aura Vault, Crash Reports,
Dev Console (hidden), Widgets, App Guard, and the Spotlight calculator.
Details and the verification matrix live in `system-apps/README.md`.

### 6.1 Files (the file manager)

A virtual-view file manager: the real filesystem is *mapped*, not shown.

- **Sidebar:** Desktop, Documents, Downloads, Applications, media, network
  shares, Aura Vault timelines. Nothing else.
- **Applications** is a virtual folder aggregating the shortcut database from
  `install/` — installed Windows apps only.
- Dotfiles, `/etc`, `/usr`, `/var`, `.bashrc`, `.profile` etc. are structurally
  unreachable: path resolution goes through a FUSE vfs (`aura-vfs`) that only
  exposes whitelisted roots. Shell config files are excluded even inside the
  visible roots.
- Windows-style affordances where users expect them (`.exe` opens via the shim),
  macOS-style presentation (column view, spring-loaded folders, quick look).

### 6.2 Settings (unified)

A schema-driven settings app (TOML schema + generated UI). Sections: Appearance,
Wallpaper, Dock, Network (wraps NetworkManager over dbus — never its UI),
Bluetooth (BlueZ), Printers (CUPS over IPP — never the CUPS web UI), Sound,
Notifications, Power & battery (profiles §12), Users & Groups, Privacy &
Security (App Guard, Core Shield, firewall §8), Time Vault, Software Update,
Developer Mode (hidden until unlocked), About This Aura (§8.1).

### 6.3 Activity (task manager)

Process list through a **name registry**: every shipped service carries a
`.aura-name` metadata file mapping the binary to friendly terminology
("Aura Shell", "App Bridge — Notepad++", "Network Service"). Unknown binaries
are grouped as "Background process". Memory/CPU/energy tabs, per-app quit, and
a per-Windows-app view (prefix, profile, sandbox status). Raw service names
(systemd-style units) do not exist here.

### 6.4 Software Update

Wraps the real package manager (opkg over the buildroot image) behind a
macOS-style panel: check → download → "Restart to finish updating". A/B
partition updates (§9) make restarts transactional. The word "opkg" is not
user-visible.

---

## 7. Concealing the Linux foundation (product identity)

The user experience must never read as "a Linux distribution" — while compliance
stays fully honest (LEGAL.md). Mechanisms:

| Surface | Mechanism |
|---|---|
| `/etc/os-release` | `NAME="Aura OS"`, `ID=auraos`, `PRETTY_NAME="Aura OS 1.0 (Horizon)"`, custom VERSION/HOME_URL; a dpkg-style `os-release(5)` override pins it against upgrades |
| `uname`/`hostnamectl` | PATH-shim directory `/usr/lib/aura/shims` prepended in the session: `uname` reports "Aura OS" kernel naming; `hostnamectl`-style queries answer via `aura-sysinfo` |
| Kernel identity | `LOCALVERSION=-auraos` in `kernel-config/` → `uname -r` reads `6.18.x-auraos` |
| Boot visuals | custom systemd-boot theme + `aura-splash` (§3.2); zero raw kernel text; panics → designed recovery screen (§9) |
| Menus / apps | no Terminal entry anywhere; no package-manager UI; Dev Console exists only after Developer Mode unlock (Settings → About → Legal & Acknowledgements → Developer Mode; then `Cmd+Shift+T` reveals it) |
| File system | FUSE vfs whitelist (§6.1); user-facing paths are `/Applications`, `/Users/<name>`, … (aliased from the real tree) |
| Process names | name registry (§6.3) |
| Crashes/logs | `.aura-crash` (JSON: friendly summary, stack trace, app id, system snapshot) — never `core` dumps in user paths |
| About | About This Aura shows Aura branding only; kernel/GPL credits on a buried Legal & Acknowledgements page (which is *also* where the GPL source offer lives) |
| Dev SDK (future) | all tools carry Aura names (e.g. `aura-c`, `aura-pack` for `.aurapkg`) — no generic Linux tool names |

---

## 8. Security model

### 8.1 Core Shield (SIP equivalent)

The system volume is **signed and read-only**: dm-verity-verified squashfs,
mounted ro; writes go to an overlay that the OS itself can never enable without
a signed update. Even root-level compromise of a Windows app cannot modify the
system image. Recovery and updates re-sign through a dedicated update key
(§9).

### 8.2 Kernel & userspace hardening

Lockdown mode (integrity) on; `CONFIG_SECURITY_DMESG_RESTRICT`;
unprivileged-userns off by default (enabled per-app with App Guard escalation,
§5.4); seccomp on all first-party daemons; `aura-init` itself minimal and
confined; Wayland per-app socket isolation (§5.3) means no keylogging/X11
grabbing between apps.

### 8.3 Multi-user & data protection

PAM login, per-user LUKS2-encrypted home subvolumes (btrfs) unlocked at login,
elogind session isolation, Wayland input isolation. Windows prefixes live in the
user's encrypted home mount-namespaced into the sandbox — another user (or a
compromised app) cannot read another user's Wine data.

### 8.4 App Guard (Gatekeeper equivalent)

Files arriving from the network (browser downloads, App Center is pre-trusted,
removable media is marked) carry a **quarantine xattr** (origin URL, download
time, hash). First launch triggers the Aura dialog; approval persists per
file-hash. Untrusted `.bat` files require explicit double confirmation and run
with the strictest seccomp profile.

### 8.5 Firewall

nftables backend managed exclusively by `aura-firewalld` (a single policy
owner; nothing else writes rules). The Settings UI offers per-app allow/deny
rules including per-Windows-app entries (matched by sandbox netns). Default:
deny inbound, allow outbound with per-app override. No raw iptables anywhere in
the product.

### 8.6 Threat model & residual risks (documented deliberately)

| Risk | Mitigation | Residual |
|---|---|---|
| Malicious `.exe` escapes Wine | sandbox namespaces + seccomp + read-only system | Wine is not a security boundary; a kernel 0-day beats all sandboxes — same posture as macOS/Windows |
| X11 keylogging | per-app XWayland (§5.3) | native X11 protocols remain legacy |
| Supply chain (Wine, drivers) | source builds, checksums, provenance in CI | mirrors must stay signed |
| GPL non-compliance | LEGAL.md + source publishing pipeline | none if process is followed |

---

## 9. Updates, recovery, and backups

- **A/B system partitions:** updates download to the inactive slot, verify
  signature, atomically switch the boot entry. "Restart to finish updating" is
  therefore real and safe.
- **Aura Recovery:** an `aura-recovery` environment (minimal initramfs) that
  captures kernel panics and boot failures and renders them as a designed
  screen (Aura wordmark, friendly explanation, error code, "Restart" / "Reinstall
  Aura OS" / "Export diagnostics"). Raw kernel text is captured to
  `.aura-crash` but never displayed.
- **Aura Vault:** automatic hourly/daily snapshots on btrfs (user home + prefix
  database), with a Time-Machine-like browsing UI (timeline scrubber, visual
  restore). rsync-to-external-disk fallback where btrfs is unavailable.

---

## 10. Continuity (Aura Connect)

A mobile companion app (Android/iOS) pairs over LAN (mDNS + TLS pinning) and an
optional relay:

- notification mirroring (Wayland `aura-shell` notification hub → push to phone;
  phone replies route back to the desktop)
- clipboard sync (rate-limited, E2E-encrypted, 30-item history)
- file handoff (share sheet ↔ Downloads)
- optional encrypted cloud sync of settings/tokens across Aura devices
  (zero-knowledge: tokens encrypted client-side)

No telemetry ships by default; anything enabled is opt-in and disclosed.

---

## 11. Native future: `.aurapkg`

Reserved today. Design: signed squashfs bundle + manifest (permissions,
`aura-shell` integrations), installed into the Core-Shielded overlay as a
system-approved native app; a future `aura-sdk` (Aura-named toolchain) targets
it. This exists so the Windows-only app model can evolve without breaking the
design.

---

## 11b. Offline personal assistant (Aura Assistant)

Implemented in `system-apps/assistant/`: a pure-C intent engine (greetings
ar/en, time/date, arithmetic via the calculator, app launching through
aura-exec, settings changes, notes, search, live system status, help and a
friendly fallback), espeak-ng offline text-to-speech (verified: real WAV
output in Arabic and English; classic espeak fallback for the Buildroot
image), and optional offline speech-recognition hooks (vosk / whisper.cpp —
documented, not shipped by default). The compositor renders the orb UI.

## 11c. Internationalization (45 languages)

`aura-ui/l10n.c` + catalogs under `system-apps/docs/i18n/` (generated by
`tools/gen-i18n.py`): English fallback, locale wins per key, RTL flags for
ar/ur/fa/he (right alignment), and an espeak voice map per language. Full
script glyph rendering (Arabic/CJK/Indic/Ethiopic) lands with the embedded
font upgrade (proposal #22); catalogs already carry correct strings and are
injected into every image by `build/board/auraos/inject.sh`.

## 12. Performance

- **zram** swap (lz4/zstd) sized ~150% RAM, enabled in initramfs stage; swap
  priority tuning for mid-range hardware (4–8 GB laptops).
- **Power profiles:** Performance / Balanced / Battery Saver via a single
  `aura-powerd` (cpufreq governor + EPP, USB autosuspend, display backlight
  policy, app CPU-class hints). Battery Saver additionally throttles background
  compositor effects (blur off, 60 Hz).
- **Bootchart:** `aura-bootchart` samples the whole §3.4 budget and CI fails
  releases over the 10 s target on the reference VM.

---

## 12b. Build variants

Three defconfigs, all validated against Buildroot 2026.05.1:
`auraos_defconfig` (x86_64 desktop), `auraos_aarch64_defconfig` (ARM64,
virt + GICv3 + pl011 + panel backlights), `auraos_legacy_defconfig`
(x86-64-v1 baseline via BR2_TARGET_OPTIMIZATION for 2004+ machines). All
variants share `auraos-drivers.fragment` — the wide driver set (network,
wireless, GPU, sound, input/controllers, USB, filesystems) as modules.
CI builds all three, injects languages + assistant + pre-approved
essentials (Chrome, Notepad++, 7-Zip, VLC, Firefox — pre-downloaded and
checksummed), and publishes per-variant ISOs.

## 13. CI & delivery

Implemented in `.github/workflows/ci.yml` (see also BUILD.md §4e): on
every push and PR —

1. build the full Buildroot image (cached toolchain, sccache for Rust),
2. run `aura-bootchart` in QEMU and assert the boot budget,
3. run the compositor test suite (headless seat via `headless` backend +
   wlcs-style protocol tests),
4. smoke-test the compat layer (Notepad++ installs, launches, window
   integrates — screenshot-diffed against baselines),
5. publish the ISO + SHA256 + provenance as a release artifact.

Hardware targets for v1: x86_64 UEFI, Intel/AMD iGPU + common dGPUs
(Vulkan 1.3), ≥ 4 GB RAM, ≥ 32 GB disk.

---

## 14. Repo-level rules

- `kernel-config/` holds only the `.config` and fragment files — never vendored
  kernel source.
- `build/` is a Buildroot *external tree* (BR2_EXTERNAL) — the buildroot source
  itself is fetched by CI/make, not committed.
- No binaries, no fonts-as-binaries beyond source tarballs referenced by hash.
- Commit convention: Conventional Commits, one logical change per commit.
