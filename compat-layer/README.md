# aura-exec — the Aura OS Windows compatibility layer

The silent execution path for Windows files on Aura OS. When the user opens
a `.exe`, `.msi` or `.bat`, this shim invokes Wine internally — no Wine
dialogs, no Wine branding, no visible dependency. Only the target app's own
window appears, decorated by the aura-shell compositor like any window.

Everything lives under the hidden, non-standard system path
**`/usr/lib/aura/.compat/`** — never listed by the file manager, never a
user-facing "dependency" (docs/ARCHITECTURE.md §5).

## Layout

```
compat-layer/
├── src/                   # aura-exec (Rust): the launcher shim
│   ├── main.rs            #   CLI, flow, exec
│   ├── config.rs          #   paths + file kinds
│   ├── profile.rs         #   compatibility profiles (TOML)
│   ├── prefix.rs          #   per-app prefix lifecycle + install records
│   ├── quarantine.rs      #   App Guard (Gatekeeper-equivalent)
│   ├── crash.rs           #   .aura-crash records
│   └── launcher.rs        #   launch plan: env, DXVK/VKD3D, sandbox
├── profiles/*.toml        # compatibility profiles (shipped into .compat/profiles/)
├── catalog/*.toml         # App Center catalog (9 verified open-source apps)
├── mime/                  # shared-mime-info XML + handler desktop entry
├── scripts/
│   ├── aura-compat-layout.sh        # creates the hidden tree (idempotent)
│   ├── aura-sandbox.sh              # bwrap wrapper: light/strict isolation
│   └── install-associations.sh      # registers .exe/.msi/.bat → aura-exec
├── data/dxvk.conf         # default DXVK config
├── data/seccomp-wine.bpf  # permissive bootstrap seccomp filter
└── tests/
    ├── (unit tests)       # cargo test — 11 tests
    └── e2e.sh             # real-Wine end-to-end suite — 7 checks
```

## What the shim does

```
aura-exec app.exe
  1. file kind check      — only .exe/.msi/.bat; ELF binaries are refused
                            outright (Aura exposes no other execution path)
  2. App Guard            — quarantined files (user.aura.quarantine xattr)
                            require approval; approvals are per-hash
  3. profile resolution   — --profile flag → install record → default by
                            kind (see Compatibility Profiles below)
  4. prefix lifecycle     — per-app WINEPREFIX under .compat/prefixes/<id>;
                            first run: silent wineboot (no display, no
                            Gecko/Mono, explorer disabled, hard timeout,
                            wineserver torn down afterwards), reported
                            Windows version + Wayland-first graphics set
  5. launch plan          — exe: wine <file>; msi: wine msiexec /i;
                            bat: wine cmd /c — with WINEDEBUG=-all,
                            DXVK/VKD3D overrides + per-app caches from the
                            profile, and the sandbox wrapper
  6. exec                 — aura-exec *becomes* the app; exit codes and
                            output propagate; abnormal deaths produce
                            .aura-crash records
```

## Compatibility Profiles

A profile = Wine runtime + reported Windows version + DXVK/VKD3D toggles +
sandbox level — the Aura "compatibility mode" (docs/ARCHITECTURE.md §5.5).
Shipped profiles: `wine-11-default` (production runtime), `wine-10-test`
(CI runtime), `legacy-win7` (strict isolation, no Vulkan translation),
`installer`, `script`.

## File associations

`scripts/install-associations.sh` (also `aura-exec --install`) installs the
shared-mime-info types (`application/x-ms-dos-executable`,
`application/x-msi`, `application/x-bat`) and the `aura-exec.desktop`
handler, then refreshes the mime/apps databases. After that, opening a
Windows file from any Aura surface routes to the shim — the only exposed
execution path for Windows files.

## Security posture

- **Per-app isolation:** separate WINEPREFIX per app-id (path SHA-256);
  corruption in one app never affects another.
- **Sandbox:** `aura-sandbox.sh` wraps launches in bubblewrap (ro /usr,
  rw prefix, private /tmp; strict adds net/pid/ipc/uts unsharing + the
  seccomp profile). Without bubblewrap it degrades to direct execution and
  logs that fact into the prefix log.
- **App Guard:** quarantine xattr + per-hash approvals (above).
- **Deterministic environment:** TMPDIR/XDG_RUNTIME_DIR are scrubbed for
  Wine (some builds crash on inherited values; the app's temp space lives
  inside its sandboxed prefix).

## Verification (run in this repository's CI environment)

| Check | Result |
|---|---|
| `cargo test` — 11 unit tests (kinds, profile resolution, app-id stability, override matrix, per-kind commands, quarantine roundtrip, crash writer) | ✅ pass |
| `sh tests/e2e.sh` — a real mingw-cross-compiled Windows `.exe` launched through the shim against **real Wine 10**: silent per-app prefix creation, output intact, exit code 23 propagated, prefix reuse, install record, `.bat` via `cmd /c` (exit 7), App Guard refusal + `--yes`, ELF refusal | ✅ 7/7 pass |
| Catalog URLs | ✅ 9 manifests, all verified live (HTTP 200 + real sizes) |
| GUI window | ✅ a mingw-cross-built Windows GUI app launched through the shim maps its window (Xvfb + X11 path; region analysis: window 253.5/255 vs 0 outside) — capture kept at docs/e2e-window-x11.png |

The production image builds Wine from source into the runtime tree
(`build/package/aura-wine`); the CI verification above runs against the
system Wine 10 via the `wine-10-test` profile and the runtime-tree lookup.

## Known environment notes

- Wine needs its server directory to be creatable by the user (`/tmp` or
  the compositor-provided `XDG_RUNTIME_DIR` — both true on the real
  system; `tests/e2e.sh` prepares it for containers).
- GUI window integration (traffic lights, shadows on Windows apps) verifies
  on the compositor's XWayland/Wayland path on real displays; the console
  launch pipeline above is fully verified headless.
