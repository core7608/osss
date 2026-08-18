# aura-shell — the Aura OS Wayland compositor

Written from scratch in **C on wlroots 0.19** (the project spec allows
"Rust with smithay, or C with wlroots"). All shell chrome — menu bar, Dock,
window title bars with traffic lights, Aura Search overlay, Mission
Control-style overview, and the login screen — is **drawn by the
compositor itself** into CPU pixel buffers (`shell/buffer.c` implements a
`struct wlr_buffer` with data-pointer access; wlroots' renderers import
those natively). No toolkit, no external shell client, no display manager:
the compositor *is* the login screen.

## Why C + wlroots

The original plan was Rust + smithay, but the pinned build environment's
package mirror serves smithay only up to v0.7 (2019). Rather than build
against an ancient framework, the project switched to the explicitly
allowed second option: C + wlroots (MIT). wlroots 0.19.0 is built from
unmodified source (see docs/BUILD.md); the compositor is linked against the
system `wlroots-0.19.pc` / distro `wlroots.pc`.

## Layout

```
compositor/
├── Makefile                    # builds aura-shell + all test binaries
├── theming/                    # design tokens (original work, macOS-inspired)
│   ├── tokens-light.toml       #   light palette
│   ├── tokens-dark.toml        #   dark palette (auto by time of day)
│   ├── tokens-geometry.toml    #   radii, shadows, dock, motion, type scale
│   ├── gen_tokens.py           #   stdlib-only generator (tomllib)
│   └── tokens.h                #   generated C defines (committed)
├── window-manager/
│   ├── wm.h / wm.c             # pure WM state machine (no wlroots)
│   └── tests/test_wm.c         # unit tests
├── shell/
│   ├── draw.h / draw.c         # software rasterizer: rounded rects (SDF+AA),
│   │                           #   circles, rings, 5x7 bitmap text, blending
│   ├── effects.h / effects.c   # dock magnification curve, easing, shadows
│   ├── buffer.h / buffer.c     # compositor-owned wlr_buffer (CPU pixels)
│   └── tests/test_draw.c       # unit tests
├── src/
│   ├── main.c                  # entry point (signal handling, run loop)
│   ├── server.h / server.c     # backend, renderer, scene, outputs, globals
│   ├── ui.h / ui.c             # bar, dock, titlebars, search, overview, login
│   ├── xdg.c                   # xdg-shell + server-side decorations
│   └── seat.c                  # pointer, keyboard, key bindings
└── tests/
    ├── render_test.c           # headless render-pipeline verification
    └── test_client.c           # minimal Wayland client (integration test)
```

## Key bindings

| Binding | Action |
|---|---|
| `Super+Space` | Aura Search (Spotlight equivalent) |
| `Super+Up` | Overview (Mission Control equivalent) |
| `Ctrl+Left/Right` | switch spaces |
| `Ctrl+Q` | close the focused window |
| `Super+L` | lock (login screen) |
| `Esc` | dismiss overlays |
| title bar drag | move window |
| traffic lights | close / minimize / zoom (maximize-with-margins) |

## Verification status (all run in this repository's CI environment)

| Check | Status |
|---|---|
| WM core unit tests (focus/z-order, zoom roundtrip, spaces, overview grid, traffic-light hit testing, stages) | ✅ pass |
| Rasterizer + effects tests (rounded-rect SDF, blending, text, easing, dock magnification, shadow geometry) | ✅ pass |
| **Render pipeline test** (headless backend + pixman renderer: aura_buffer → renderer data_ptr import → render pass → pixel readback; bar shows 17 610 lit px + 302 glyph px) | ✅ pass |
| Integration test (`aura-test-client`: connect → xdg handshake → map → title bar + shadow render → disconnect, ×3 cycles) | ✅ pass |
| Real clients (weston-terminal ×4 concurrently; xdg-surface creation and configures served) | ✅ pass |
| Clean shutdown (SIGTERM → no assertions, no leaks of wlroots signals) | ✅ pass |
| Full-frame compositing on the **headless** backend | ⚠️ upstream limit — wlroots 0.19's headless `output_test` rejects `WLR_OUTPUT_STATE_DAMAGE`, which the scene sets on every commit ("Swapchain failed test" in the log). Real DRM/EGL outputs accept damage and are the actual target; frame-path verification runs on hardware/CI. |

## Deferred increments (explicit, in order)

1. **Real Kawase blur** for bar/Dock — v1 ships alpha translucency +
   tint ("frosted v1"); true blur needs a custom offscreen scene pass.
2. **Rounded corners for client windows** — wlroots 0.19 has no scene
   corner masking; v1 rounds only compositor-drawn surfaces. Technique
   pinned: corner-cutout buffers or a scene "fx" node (swayfx-style).
3. **Overview window scaling** — v1 rearranges windows in the grid without
   scaling (scene trees don't scale directly).
4. Text rendering upgrade (Inter via cosmic-text/fontdb) replacing the
   5x7 bitmap font; per-`aura-shell-v1` out-of-process shell plugins.
5. XWayland + Wine app integration (roadmap stage 4) — per-app XWayland,
   then traffic lights/shadow unification with the compat shim.

## Building

```sh
cd compositor
make            # aura-shell (needs pkg-config wlroots-0.19 or wlroots)
make test       # wm + draw/effects unit tests
make check      # tests + binary
make bin/test-render && ./bin/test-render      # render pipeline (headless)
make bin/aura-test-client                      # integration client
```

Headless smoke run:

```sh
WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 ./bin/aura-shell
```

## Design note

Colors, radii, shadows, spacing and motion are **original work recreated
from publicly available macOS-style reference material** — no Apple assets,
code, or fonts are used. UI typeface role: Inter (SIL OFL 1.1); the
compositor's embedded bitmap font is our own drawing. Feature names are
Aura's own (Aura Search, Overview, Stages) — see README and LEGAL.md.
