#!/bin/sh
# Aura OS — SBOM generation. GPL-3.0-or-later.
# Produces the per-release software bill of materials (GPL compliance
# backbone, docs/LEGAL.md §3).
set -eu
OUT="${1:-sbom.json}"
cat > "$OUT" <<JSON
{
  "format": "aura-sbom-1",
  "product": "Aura OS",
  "version": "1.0 (Horizon)",
  "generated": "$(date -u +%Y-%m-%dT%H:%M:%SZ)",
  "components": [
    { "name": "linux", "version": "6.18.44", "license": "GPL-2.0-only",
      "source": "https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.18.44.tar.xz",
      "modified": true,
      "modifications": ["kernel-config/auraos-x86_64.fragment (LOCALVERSION=-auraos)"] },
    { "name": "aura-init", "version": "1.0.0", "license": "GPL-3.0-or-later", "source": "init/ (this repository)" },
    { "name": "aura-shell", "version": "1.0.0", "license": "GPL-3.0-or-later", "source": "compositor/ (this repository)" },
    { "name": "wlroots", "version": "0.19.0", "license": "MIT",
      "source": "https://gitlab.freedesktop.org/wlroots/wlroots/-/archive/0.19.0/wlroots-0.19.0.tar.gz" },
    { "name": "aura-exec", "version": "1.0.0", "license": "GPL-3.0-or-later", "source": "compat-layer/ (this repository)" },
    { "name": "wine", "version": "11.0", "license": "LGPL-2.1-or-later",
      "source": "https://dl.winehq.org/wine/source/11.0/wine-11.0.tar.xz" },
    { "name": "dxvk", "version": "2.6", "license": "zlib",
      "source": "https://github.com/doitsujin/dxvk/releases/download/v2.6/dxvk-2.6.tar.gz" },
    { "name": "vkd3d-proton", "version": "2.14.1", "license": "LGPL-2.1-or-later",
      "source": "https://github.com/HansKristian-Work/vkd3d-proton/releases/download/v2.14.1/vkd3d-proton-2.14.1.tar.gz" },
    { "name": "aura-system-apps", "version": "1.0.0", "license": "GPL-3.0-or-later", "source": "system-apps/ (this repository)" },
    { "name": "buildroot", "version": "2026.05.1", "license": "GPL-2.0-or-later",
      "source": "https://github.com/buildroot/buildroot/archive/refs/tags/2026.05.1.tar.gz",
      "package_licenses": "build/output/legal-info/ (make legal-info)" },
    { "name": "systemd-boot", "version": "257", "license": "LGPL-2.1-or-later",
      "source": "https://github.com/systemd/systemd/archive/refs/tags/v257.tar.gz" }
  ],
  "corresponding_source": {
    "kernel": "linux-6.18.44.tar.xz + kernel-config/",
    "gpl_userspace": "build/output/legal-info/",
    "repository": "https://github.com/aura-os/aura-os"
  }
}
JSON
echo "SBOM written: $OUT"
