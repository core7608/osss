# Aura OS — system apps

The complete suite of essential system applications, all in one visual
language: every window is drawn through `aura-ui` (the shared toolkit),
which builds on the compositor's own rasterizer (`compositor/shell/draw.c`)
and design tokens (`compositor/theming/tokens.h`). Apps **cannot** hardcode
colors — the token system is enforced by construction.

## The suite

| App | Binary | What it does |
|---|---|---|
| **Files** | `aura-files` | Finder-style file manager. Four roots only — Desktop, Documents, Downloads, Applications. Dotfiles and shell configs are structurally invisible; `/Applications` is a virtual folder aggregating installed Windows apps; path resolution is whitelisted (no escape to /etc, /usr, /var). |
| **Settings** | `aura-settings` | Unified settings (15 sections): Appearance, Wallpaper, Dock, Network, Bluetooth, Printers, Sound, Notifications, Battery, Users, Privacy & Security, Aura Vault, Software Update, Developer Mode, About This Aura. Raw NetworkManager/CUPS UIs are never shown. Persists to the hidden `~/.config/aura/`. |
| **Activity** | `aura-activity` | The task manager. Processes appear under Aura terminology via the name registry ("Aura Shell", "App Bridge", "Audio Service"); unknown binaries group as "Background process" — never raw service names. |
| **App Center** | `aura-appcenter` | One-click catalog of open-source Windows apps. Install plans hand everything to the silent `aura-exec` shim — Wine is never visible in the flow. |
| **Software Update** | `aura-update` | Wraps the real package manager invisibly; A/B boot slots; "Restart to finish updating". The word "opkg" never appears. |
| **About This Aura** | `aura-about` | Branding only. The kernel/GPL disclosure lives on the buried **Legal & Acknowledgements** page (required; see LEGAL.md). |
| **Firewall** | `aura-firewall` | Simple GUI over nftables (no raw iptables anywhere). Default: inbound blocked, outbound allowed, per-app rules. |
| **Aura Vault** | `aura-vault` | Time-Machine-style snapshot timeline; retention curve 24 hourly / 30 daily / 12 weekly. |
| **Crash Reports** | `aura-crash` | Reads `.aura-crash` records (aura-init + aura-exec format) with friendly summaries. |
| **Dev Console** | `aura-devconsole` | The hidden developer terminal. No Terminal entry exists in any menu; Developer Mode (Settings) + a secret shortcut reveal it. Tools carry Aura names only (`aura-calc`, `aura-pack` …). |
| **Widgets** | `aura-widgets` | Desktop widgets: calendar (leap-aware) and notes. |
| **App Guard** | `aura-guard` | The Gatekeeper-style dialog for quarantined downloads; feeds decisions back to the shim's policy. |
| **Calculator** | `aura-calc` | Shunting-yard evaluator powering Spotlight quick math (`Cmd+Space` → "2+2*2"). |

## Architecture

```
system-apps/
├── aura-ui/          # shared toolkit: windows, sidebar, rows, dialogs,
│                     #   toggles, buttons, progress, cards (draw.c + tokens)
├── <app>/
│   ├── <app>.c       # pure logic — unit tested, no UI deps
│   ├── main.c        # CLI + --render <out.ppm>
│   └── tests/        # logic + pixel-verification tests
├── demo/demo.c       # composite of the whole suite (docs/system-apps-demo.png)
└── Makefile          # builds all binaries + tests (no external deps)
```

## Verification (run in this repository's CI environment)

- **`make test`** — 13 per-app test suites, all passing:
  - calc: precedence, parens, power, unary minus, div-by-zero, malformed input
  - files: alias resolution, whitelist escapes refused, dotfile/shell-config
    hiding, virtual Applications aggregation, render pixels
  - settings: 15-section registry integrity, get/set + persistence roundtrip,
    Developer-Mode gating, toggle state changes pixels
  - activity: name registry, /proc fixture parsing, grouping + memory sort
  - appcenter: catalog parsing, installed detection, install-plan argv,
    checksum-pin logic, render
  - update: manifest parse, A/B slot flip, stage→pixel differences
  - about: main panel carries **zero** Linux/GNU branding; the legal page
    carries the GPL disclosure (enforced by test)
  - firewall: nftables script generation (policy drop/accept, per-app rules)
  - vault: 100-snapshot fixture, retention bound ≤ 66, newest always kept
  - crash: record parsing, escaping, directory scan
  - devconsole: gate refuses everything without Developer Mode; tool dispatch
  - widgets: leap years, weekdays (2026-08-01 = Saturday), notes roundtrip
  - guard: decision parsing, dialog dim + surface pixels
- **CLI smoke tests against real data**: activity reads the real `/proc`;
  appcenter loads the real 9-app catalog; about reads the real CPU/memory.
- **`make demo`** → `docs/system-apps-demo.png`: the full suite composited in
  one frame, pixel-verified (2,994 accent-blue UI pixels; per-window regions
  differ from the background as expected).

## Building

```sh
cd system-apps
make            # all binaries (no external deps beyond libc)
make test       # per-app unit tests
make demo       # composite screenshot (needs ImageMagick for PNG)
```
