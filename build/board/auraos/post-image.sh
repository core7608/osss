#!/bin/sh
# Aura OS — stage-1 post-image hook.
#
# Prepares the artifacts the smoke test consumes. No bootloader yet: the
# stage-1 gate boots the kernel directly in QEMU (support/scripts/run-qemu.sh);
# the UEFI image with systemd-boot + the Aura splash lands in stages 3/6.
set -eu

IMAGES_DIR="${1}"

if [ ! -f "${IMAGES_DIR}/bzImage" ]; then
    echo "error: bzImage missing in ${IMAGES_DIR}" >&2
    exit 1
fi

cp "${IMAGES_DIR}/bzImage" "${IMAGES_DIR}/auraos-kernel"
(
    cd "${IMAGES_DIR}"
    sha256sum rootfs.ext4 auraos-kernel > SHA256SUMS
)

echo "Aura OS stage-1 artifacts ready in ${IMAGES_DIR}:"
echo "  rootfs.ext4     root filesystem (ext4, label 'auraos')"
echo "  auraos-kernel   Linux 6.18.x-auraos (bzImage)"
echo "  SHA256SUMS      checksums"
echo
echo "Smoke test: make run-qemu   (expect: black screen; serial console on stdio)"
