# Aura OS — Legal Status, Licensing, and Compliance

This file is the authoritative statement of Aura OS's legal posture. It is
deliberately boring and deliberately public: **Aura OS's product identity hides
its Linux foundation from the user interface, but never from the law.** The GPL
is a license with obligations, and this project meets them in full, regardless
of how the desktop presents itself. This is a legal requirement, not an option —
it applies to every release image, and to this repository.

---

## 1. What Aura OS is

Aura OS is an original operating system assembled from the Linux kernel, a
custom userspace, and original Aura OS components. It is **not** a fork of
Apple's macOS, Windows, or any Linux desktop distribution. Its visual design is
*inspired by* modern macOS; it contains no Apple code or assets.

## 2. Component inventory and licenses

Every binary shipped in an Aura OS image has a source URL and license recorded
in the per-release **software bill of materials (SBOM)** and in the Buildroot
license manifest (`make legal-info`). Summary of the major components:

| Component | License | Notes |
|---|---|---|
| Linux kernel (6.18.x LTS) | **GPL-2.0-only** | Used unmodified except: custom `.config` (see `kernel-config/`), `CONFIG_LOCALVERSION=-auraos`, and any patches shipped in `kernel-config/patches/` (none at foundation stage). Kernel source URL and our configuration are published with every release. |
| Buildroot (2026.05.x stable) | GPL-2.0-or-later | Build tool; each built package's license is recorded in the per-image legal-info manifest. |
| Aura OS project code (`init/`, `compositor/`, `compat-layer/`, `system-apps/`, `build/`) | **GPL-3.0-or-later** | See `LICENSE` at the repository root. |
| Wine (11.x stable) | **LGPL-2.1-or-later** | Built from unmodified upstream source. `aura-exec` (GPL-3.0-or-later) does **not** link against Wine; it *executes* the Wine loader as a separate process and communicates via documented interfaces. Because the shim and Wine are separate programs exchanging data only at arm's length, Wine's LGPL does not extend to the shim, and the shim's GPL does not extend to Wine. Wine's source tarball URL and build recipe are published with every release. |
| smithay, smithay-client-toolkit, wlroots-adjacent crates | MIT | Permissive; attribution preserved in the SBOM. |
| Inter, IBM Plex fonts | SIL Open Font License 1.1 | Bundled unmodified; OFL terms permit embedding and distribution. **Apple's SF Pro is never bundled.** |
| Lucide icons (ISC), Phosphor icons (MIT), Aura original icon artwork | ISC / MIT / GPL-3.0-or-later (ours) | No Apple icon artwork is included, traced, or derived from. |
| DXVK | zlib | Built from source; D3D9–11 → Vulkan translation. |
| VKD3D-Proton | LGPL-2.1-or-later | Built from source; D3D12 → Vulkan translation. |
| busybox, musl, and other buildroot packages | GPL-2.0-or-later, MIT, and others | Itemized per package in the release SBOM. |

## 3. GPL compliance procedure (per release)

Because Aura OS distributes GPL-2.0 (kernel) and GPL-3.0 (project code)
binaries, every release — including CI-built ISOs — ships with:

1. **Complete Corresponding Source** for the kernel: exact upstream tarball +
   our `.config` + all patches (published as a source archive next to the ISO,
   plus a written offer in `About → Legal & Acknowledgements`).
2. **Complete Corresponding Source** for all GPL/LGPL userspace components:
   Buildroot's `legal-info` output (tarballs, patches, license texts, host
   toolchain sources) published alongside the image.
3. **The SBOM** mapping every binary → source URL → license → license text.
4. **This document**, reachable from the About panel, and the offer text
   required by GPLv3 §6.
5. The source repository itself: `github.com/<org>/aura-os` contains everything
   we wrote; upstream sources are referenced by pinned version and hash in
   `build/` and CI provenance.

Compliance is verified in CI (a release job fails if the SBOM/legal-info output
is missing or if a binary lacks a source entry). Hiding the kernel foundation
from the *user interface* does not and cannot remove these obligations; the
"Legal & Acknowledgements" page in Settings exists precisely to carry them.

## 4. Trademarks and design policy

- **Apple, macOS, Tahoe, Finder, Spotlight, Mission Control, Time Machine,
  Gatekeeper, System Integrity Protection, SF Pro** are trademarks or trade
  dress of Apple Inc. Aura OS is not affiliated with, endorsed by, or sponsored
  by Apple Inc.
- Aura OS uses **none** of Apple's names for its features, none of Apple's
  icons, none of Apple's fonts, and none of Apple's code. Where the user
  experience parallels macOS, it does so through an original implementation in
  our own visual language, documented in `compositor/theming/`.
- "Windows" and related marks are trademarks of Microsoft. Aura OS does not
  ship Windows binaries; it runs third-party Windows applications through the
  Wine compatibility layer under the user's own license for those applications.
- "Aura OS", the Aura wordmark, and "Horizon" are project marks.
- **Repository rule:** no Apple assets, no Apple fonts, no proprietary
  binaries of any kind. Commits adding design work must cite their reference
  (e.g., "layout recreated from publicly available screenshots of macOS
  Tahoe").

## 5. User-facing honesty

The UI presents Aura OS as *Aura OS*. The legal reality — that the system is
built on the Linux kernel and GPL software — is disclosed in:

- `About This Aura → Legal & Acknowledgements` (Settings), including license
  texts, the GPL source offer, and a plain-language explanation;
- this repository, `README.md`, and the root `NOTICE` file;
- the SBOM attached to every release.

We do not relabel upstream copyright notices in binaries, help output, or the
SBOM. Identity wrapping (§7 of ARCHITECTURE.md) applies to *product surfaces*,
not to legal artifacts.

## 6. Privacy

Aura OS ships with **no telemetry by default**. Optional features (Aura Connect
relay, cloud sync) are opt-in, end-to-end-encrypted, and disclosed at first
enablement. Crash reports (`.aura-crash`) are local unless the user chooses to
send one.

## 7. Contributions

Contributions are licensed GPL-3.0-or-later under the Developer Certificate of
Origin (DCO). Contributors warrant their work is original or properly licensed,
and must not submit Apple assets, Apple fonts, or third-party proprietary
binaries.
