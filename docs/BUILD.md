# Aura OS — Build Guide

Status: **Stage 2 landed.** The Buildroot external tree in `build/` assembles
a minimal Aura OS system that boots to a completely black screen — no
bootloader text, no kernel messages on the display, no Buildroot banner —
with **aura-init** (custom PID 1, `init/`) starting services in dependency
waves: device (mdev), console (serial debug shell), and the session
compositor (once it exists). Stages 3+ extend this tree per the roadmap in
[README.md](../README.md).

---

## 1. Build host requirements

- Linux x86_64 host (any distro; containerized builds are canonical)
- ≥ 16 GB RAM, ≥ 60 GB free disk, 4+ cores
- Packages: `git`, `make`, `gcc`, `g++`, `binutils`, `flex`, `bison`,
  `gettext`, `rsync`, `cpio`, `python3`, `unzip`, `bc`, `wget`, `file`,
  `curl`, `qemu-system-x86_64` (for smoke tests), Rust toolchain (from Stage 3)
- 64-bit UEFI target machine or QEMU for testing

## 2. Toolchain strategy

- **Buildroot internal toolchain**, glibc — selected at Stage 1 because the
  session and the compat layer (Wine) require glibc. A musl-static
  `aura-init` (Stage 2) is built against the same sysroot, guaranteeing ABI
  consistency.
- **Kernel headers 6.18** — must be ≥ the kernel version, or Buildroot's
  header check fails the build.
- `aura-init` (stage 2) is built against the same sysroot and **statically
  linked** (glibc-static; a musl-static variant is possible with a future
  toolchain profile) — no dynamic loader is needed in early boot.
- The compositor (`aura-shell`, Stage 3) is C against **wlroots 0.19** —
  built from unmodified source (gitlab.freedesktop.org) or the distro
  package; see `compositor/README.md` for the environment specifics
  (PKG_CONFIG_PATH for `wlroots-0.19.pc`, the generated protocol headers).
- Rust components (`aura-exec`, system apps) are built by Buildroot's rust
  package against the same sysroot (Stages 4-5).

## 3. Repository layout of `build/` (Buildroot external tree)

```
build/
├── external.mk / external.desc       # BR2_EXTERNAL=auraos wiring
├── Config.in                         # external-tree menu entry points
├── Makefile                          # wrapper: fetches pinned Buildroot, forwards targets
├── configs/auraos_defconfig          # the one true configuration
├── board/auraos/
│   ├── kernel.config.fragment        # -> ../../../kernel-config/auraos-x86_64.fragment
│   ├── os-release                    # Aura OS identity for /etc/os-release
│   ├── rootfs-overlay/               # inittab, fstab, rcS/rcK (silent boot)
│   ├── post-build.sh                 # identity enforcement, banner stripping
│   ├── post-image.sh                 # test artifacts + checksums
│   └── readme.txt                    # stage gates description
├── package/
│   └── aura-init/                    # shipped: Config.in + aura-init.mk
│                                     # aura-shell, aura-exec, aura-wine,
│                                     # aura-system-apps land in Stages 3–4
└── support/scripts/run-qemu.sh       # smoke test: black-screen gate
```

Buildroot itself is fetched by the wrapper Makefile (pinned version + tarball
URL) into `build/buildroot/` — never vendored into git.

## 4. Building

```sh
cd build
make buildroot-download          # fetch pinned Buildroot 2026.05.1
make auraos_defconfig            # load configs/auraos_defconfig
make                             # ~30–60 min first run
```

Outputs (in `build/output/images/`):

| Artifact | Purpose |
|---|---|
| `rootfs.ext4` | root filesystem (ext4, label `auraos`) |
| `auraos-kernel` | the bzImage (Linux 6.18.x, `LOCALVERSION=-auraos`) |
| `SHA256SUMS` | checksums of the artifacts |

No bootloader yet: Stage 1 boots the kernel directly in QEMU. The UEFI image
with systemd-boot and the custom Aura splash arrives with the compositor
(Stages 3/6), along with `sources.tar.xz` and `legal-info/` for the GPL
compliance package (see [LEGAL.md](LEGAL.md) §3).

## 4b. Compositor build & test (stage 3)

```sh
cd compositor
make            # aura-shell (needs wlroots-0.19.pc / wlroots.pc + xkbcommon)
make test       # wm + draw/effects unit tests
make bin/test-render && ./bin/test-render    # headless render pipeline
make bin/aura-test-client                    # integration client
WLR_BACKENDS=headless WLR_RENDERER=pixman ./bin/aura-shell   # smoke run
```

The stage-3 verification matrix (unit tests, pixel readback, client
connect→map→disconnect cycles, and the documented wlroots 0.19 headless
frame limitation) lives in `compositor/README.md`.

## 4c. Compat layer build & test (stage 4)

```sh
cd compat-layer
cargo test            # 11 unit tests (kinds, profiles, quarantine, plans)
cargo build --release
sh tests/e2e.sh       # real-Wine end-to-end: Windows exe+bat through the
                      # shim, App Guard, ELF refusal — 7/7 checks
```

The e2e suite needs `x86_64-w64-mingw32-gcc` and any recent Wine on PATH
(or `AURA_WINE_BIN`); it builds a temporary hidden compat tree and drives
the production lookup paths. Environment notes (Wine server-directory and
TMPDIR handling) live in `compat-layer/README.md`.

## 4b. Compositor build & test (stage 3)

```sh
cd compositor
make            # aura-shell (needs wlroots-0.19.pc / wlroots.pc + xkbcommon)
make test       # wm + draw/effects unit tests
make bin/test-render && ./bin/test-render    # headless render pipeline
make bin/aura-test-client                    # integration client
WLR_BACKENDS=headless WLR_RENDERER=pixman ./bin/aura-shell   # smoke run
```

The stage-3 verification matrix (unit tests, pixel readback, client
connect→map→disconnect cycles, and the documented wlroots 0.19 headless
frame limitation) lives in `compositor/README.md`.

## 4c. Compat layer build & test (stage 4)

```sh
cd compat-layer
cargo test            # 11 unit tests (kinds, profiles, quarantine, plans)
cargo build --release
sh tests/e2e.sh       # real-Wine end-to-end: Windows exe+bat through the
                      # shim, App Guard, ELF refusal — 7/7 checks
```

The e2e suite needs `x86_64-w64-mingw32-gcc` and any recent Wine on PATH
(or `AURA_WINE_BIN`); it builds a temporary hidden compat tree and drives
the production lookup paths. Environment notes (Wine server-directory and
TMPDIR handling) live in `compat-layer/README.md`.

## 4d. System apps build & test (stage 5)

```sh
cd system-apps
make            # 13 apps + demo composite (no external deps)
make test       # per-app unit tests (logic + pixel checks)
make demo       # docs/system-apps-demo.png (needs ImageMagick for PNG)
```

The suite links the compositor's rasterizer + tokens through aura-ui;
the demo composite is pixel-verified. Buildroot packaging lives in
`build/package/aura-system-apps`.

## 4e. ISO assembly and CI (stages 6-7)

Three defconfigs: `auraos_defconfig` (x86_64), `auraos_aarch64_defconfig`,
`auraos_legacy_defconfig` (x86-64-v1). After the rootfs build, CI runs
`board/auraos/inject.sh <target> <profile>` — 45 language catalogs, the
offline assistant config, pre-approved essentials (pre-downloaded from
`build/support/essentials-manifest.txt`, checksummed) — then re-assembles
the images. All three defconfigs were validated against Buildroot
2026.05.1 (zero unknown symbols).

The stage-6 defconfig (`build/configs/auraos_defconfig`) assembles the
full image: aura-init + aura-shell + the compat layer + the 13-app
suite, booted by systemd-boot with the Aura splash (built from
unmodified source; ESP assembled by `post-image.sh` via genimage).
The live ISO uses grub2 only as the container bootloader with the
custom silent Aura theme — never the default look.

```sh
cd build
make buildroot-download && make auraos_defconfig && make
# artifacts: build/output/images/{auraos.img, rootfs.iso9660, SHA256SUMS}
```

CI (`.github/workflows/ci.yml`): unit tests for every component on each
push, the full ISO build on main, a **boot gate** that fails the image
if the boot target is not reached within the budget (10 s on KVM, 15 s
on TCG), and on tags: SBOM generation, Ed25519 artifact signing +
verification, changelog, and the GitHub release. Tools live in
`build/support/scripts/` (sbom.sh, sign-release.sh, verify-release.sh,
changelog.sh, boot-gate.sh).

## 5. Testing — the stage gates

```sh
make run-qemu              # QEMU window = black screen; serial console on stdio
make run-qemu --serial     # headless, serial-only (for CI)
```

### Stage 1 gate (base system)

1. the guest's display shows **nothing but black** from first frame onward —
   no bootloader text, no kernel messages, no Buildroot banner;
2. the serial console (ttyS0, 115200) yields a debug shell — proving the base
   system actually booted;
3. `cat /etc/os-release` inside the guest identifies the system as
   **Aura OS** (stage-1 identity already enforced);
4. `uname -r` reports `6.18.x-auraos`.

### Stage 2 gate (aura-init as PID 1)

1. the boot log (`/run/aura/log/init.log`) shows the dependency waves —
   device, console, session (skipped until aura-shell exists) — and
   "boot completed cleanly";
2. `ps -p 1` is `/sbin/aura-init` (busybox init is gone);
3. killing a supervised service produces a `.aura-crash` record in
   `/run/aura/crash` and the service is restarted per its policy;
4. the serial shell still works; poweroff/reboot go through aura-init's
   clean shutdown path.

Later gates (login screen in zero text, Notepad++ via the shim, UEFI install)
are defined in [README.md](../README.md) and enforced by
`aura-bootchart` in CI from Stage 7.

## 6. Image invariants (never regress)

- `/etc/os-release`: Aura OS identity only (see [ARCHITECTURE.md](ARCHITECTURE.md) §7).
- `/usr/lib/aura/.compat/` exists, hidden, owned by the compat layer.
- `.exe/.msi/.bat` → `aura-exec` associations registered via
  shared-mime-info + desktop entries (Stage 4).
- No Terminal/package-manager entries in any menu; Dev Console gated.
- Custom systemd-boot theme installed; no GRUB default branding (Stage 3+).
- SBOM + legal-info present in every published release (Stage 6+).
- No Apple assets/fonts anywhere in the image (CI lints for SF Pro names,
  Apple icon hashes, and trademark strings).

## 7. CI

`.github/workflows/` (implemented at Stage 7): build → QEMU bootchart →
compositor protocol tests → compat-layer smoke test → publish ISO + SBOM +
sources as release artifacts.
