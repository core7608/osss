# Aura OS packages (Buildroot external tree)

Each Aura OS component is a Buildroot package so the whole system assembles
from one configuration. Landing order follows the roadmap:

| Package | Stage | Description |
|---|---|---|
| `aura-init` | 2 ✅ | Custom init (C, statically linked, PID 1): parallel service startup, silent boot, crash supervision, `.aura-crash` dumps — shipped |
| `aura-shell` | 3 | The smithay Wayland compositor + shell clients (menu bar, Dock, Overview, search UI) |
| `aura-exec` | 4 | Windows-file launcher shim (Rust): `.exe`/`.msi`/`.bat` → sandboxed Wine, no visible Wine UI |
| `aura-wine` | 4 | Wine 11.x built from unmodified source into the hidden `/usr/lib/aura/.compat/` tree, plus DXVK/VKD3D |
| `aura-system-apps` | 5 | Files, Settings, Activity, App Center, Software Update — one visual language |
| `aura-fonts` | 3 | Inter + IBM Plex Mono (SIL OFL 1.1) |
| `aura-icons` | 3 | Lucide (ISC) + original Aura artwork |

Stage 1 intentionally ships none of these: its job is proving the base boots
to a black screen.
