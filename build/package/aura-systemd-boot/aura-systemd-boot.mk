AURA_SYSTEMD_BOOT_VERSION = 257
AURA_SYSTEMD_BOOT_SOURCE = systemd-$(AURA_SYSTEMD_BOOT_VERSION).tar.gz
AURA_SYSTEMD_BOOT_SITE = https://github.com/systemd/systemd/archive/refs/tags/v$(AURA_SYSTEMD_BOOT_VERSION)
AURA_SYSTEMD_BOOT_LICENSE = LGPL-2.1-or-later
AURA_SYSTEMD_BOOT_LICENSE_FILES = LICENSE.LGPL2.1
AURA_SYSTEMD_BOOT_INSTALL_STAGING = NO

AURA_SYSTEMD_BOOT_DEPENDENCIES = host-meson host-pkgconf host-python3 host-gnu-efi

define AURA_SYSTEMD_BOOT_BUILD_CMDS
	rm -rf $(@D)/build
	meson setup $(@D)/build $(@D) \
		-Dbootloader=true \
		-Dman=false -Dhtml=false -Dtests=false \
		-Dukify=false -Dkernel-install=false \
		-Defi=true -Dgnu-efi=true
	ninja -C $(@D)/build src/boot/efi/systemd-bootx64.efi
endef

define AURA_SYSTEMD_BOOT_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/build/src/boot/efi/systemd-bootx64.efi \
		$(BINARIES_DIR)/systemd-bootx64.efi
endef

$(eval $(generic-package))
