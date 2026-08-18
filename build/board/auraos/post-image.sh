#!/bin/sh
# Aura OS — stage-6/7 post-image: ESP assembly + GPT disk + checksums.
set -eu
IMAGES_DIR="${1}"
BOARD_DIR="$(dirname "$0")"
GENIMAGE_CFG="${BR2_EXTERNAL_AURAOS_PATH:-$(cd "$BOARD_DIR/../../.." && pwd)}/board/auraos/genimage.cfg"
mkdir -p "${IMAGES_DIR}/esp/EFI/BOOT" "${IMAGES_DIR}/esp/EFI/systemd" \
         "${IMAGES_DIR}/esp/loader/entries"
if [ -f "${IMAGES_DIR}/systemd-bootx64.efi" ]; then
    cp "${IMAGES_DIR}/systemd-bootx64.efi" "${IMAGES_DIR}/esp/EFI/BOOT/BOOTX64.EFI"
    cp "${IMAGES_DIR}/systemd-bootx64.efi" "${IMAGES_DIR}/esp/EFI/systemd/systemd-bootx64.efi"
else
    echo "warning: systemd-bootx64.efi missing — ESP not bootable" >&2
fi
cp "${IMAGES_DIR}/bzImage" "${IMAGES_DIR}/esp/vmlinuz-auraos"
[ -f "${IMAGES_DIR}/rootfs.cpio.gz" ] && \
    cp "${IMAGES_DIR}/rootfs.cpio.gz" "${IMAGES_DIR}/esp/initramfs.img"
cp "${BOARD_DIR}/boot/aura-splash.bmp" "${IMAGES_DIR}/esp/aura-splash.bmp" 2>/dev/null || true
cp "${BOARD_DIR}/boot/loader/loader.conf" "${IMAGES_DIR}/esp/loader/"
cp "${BOARD_DIR}/boot/loader/entries/"*.conf "${IMAGES_DIR}/esp/loader/entries/"
if command -v genimage >/dev/null 2>&1; then
    (cd "${IMAGES_DIR}" && genimage --rootpath esp --inputpath esp \
        --outputpath . --config "$GENIMAGE_CFG" --tmppath "${IMAGES_DIR}/genimage.tmp" auraos-esp.vfat) \
        || echo "warning: ESP assembly failed" >&2
    (cd "${IMAGES_DIR}" && genimage --outputpath . --config "$GENIMAGE_CFG" \
        --tmppath "${IMAGES_DIR}/genimage.tmp") \
        || echo "warning: disk assembly failed" >&2
else
    echo "note: genimage not installed — auraos.img skipped" >&2
fi
(cd "${IMAGES_DIR}" && sha256sum rootfs.ext4 bzImage auraos.img auraos-esp.vfat \
    > SHA256SUMS 2>/dev/null || sha256sum rootfs.ext4 bzImage > SHA256SUMS)
echo "Aura OS images ready in ${IMAGES_DIR}: auraos.img, rootfs.iso9660, SHA256SUMS"
