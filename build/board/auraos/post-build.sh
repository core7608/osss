#!/bin/sh
# Aura OS — stage-1 post-build hook.
#
# Runs at the very end of target finalization. Enforces the product identity
# and strips every trace of Buildroot branding from the target. These checks
# are part of the stage-1 gate (see board/auraos/readme.txt).
set -eu

TARGET_DIR="${1}"
BOARD_DIR="$(dirname "$0")"

# 1. /etc/os-release — Aura OS identity. Buildroot ships its own os-release
#    (in some releases /etc/os-release is a symlink into /usr/lib); we own
#    this file, so replace both locations with the real file.
install -D -m 0644 "${BOARD_DIR}/os-release" "${TARGET_DIR}/etc/os-release"
if [ -e "${TARGET_DIR}/usr/lib/os-release" ] || [ -L "${TARGET_DIR}/usr/lib/os-release" ]; then
    install -D -m 0644 "${BOARD_DIR}/os-release" "${TARGET_DIR}/usr/lib/os-release"
fi

# 2. No banners anywhere: the display and the serial console must never show
#    "Welcome to Buildroot" or any Linux-distro branding.
: > "${TARGET_DIR}/etc/issue"
: > "${TARGET_DIR}/etc/motd"

# 3. Hostname (BR2_TARGET_GENERIC_HOSTNAME should already have set it; make
#    it deterministic).
printf 'auraos\n' > "${TARGET_DIR}/etc/hostname"

# 4. Aura system roots. /usr/lib/aura/.compat is the hidden compatibility
#    tree (populated from stage 4); shims/ carries the identity-wrapping
#    command shims; crash/ holds .aura-crash records.
mkdir -p "${TARGET_DIR}/usr/lib/aura/.compat" \
         "${TARGET_DIR}/usr/lib/aura/shims" \
         "${TARGET_DIR}/usr/lib/aura/crash"

# 5. Sanity: no leftover Buildroot banner files.
if grep -rq "Buildroot" "${TARGET_DIR}/etc/issue" "${TARGET_DIR}/etc/motd" 2>/dev/null; then
    echo "ERROR: Buildroot branding found in target banners" >&2
    exit 1
fi

echo "Aura OS target finalized: identity enforced, banners stripped."
