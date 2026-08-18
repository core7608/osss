# kernel-config/

Canonical Linux kernel configuration for Aura OS.

## Policy

- Kernel source is **never vendored** into this repository. The kernel is
  fetched from kernel.org by Buildroot at the version pinned in
  `build/configs/auraos_defconfig` (Linux **6.18.x LTS**, currently 6.18.44).
- This directory holds **fragments and curated `.config` files**, not full
  kernel trees. Fragments are merged onto the architecture default config
  (`x86_64_defconfig`) by Buildroot via `BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES`.
- `CONFIG_LOCALVERSION="-auraos"` is mandatory: `uname -r` must read
  `6.18.x-auraos` (see docs/ARCHITECTURE.md §7 — product identity, and
  docs/LEGAL.md — the identity change does not alter GPL obligations; the
  exact source tarball and config ship with every release).
- Full `.config` snapshots per release are published in the release SBOM;
  checked-in curated snapshots land here as the config stabilizes.

## Files

| File | Purpose |
|---|---|
| `auraos-x86_64.fragment` | Stage-1 fragment (canonical; consumed via symlink from `build/board/auraos/`) |

Future stages add: desktop GPU driver fragments (amdgpu/i915/nouveau), the
compositor-tuning fragment (drm, dma-buf, swap/zram tuning), and the hardened
security fragment (lockdown, module signing keys are generated out-of-tree and
never committed).
