# Aura OS — DXVK runtime.
#
# DXVK's Windows DLLs are cross-compiled with mingw-w64; Buildroot
# 2026.05.1 has no mingw-w64 toolchain package, so we install the
# prebuilt DLLs from the official release tarball (same policy as the
# pre-downloaded "essential" Windows installers).
AURA_DXVK_VERSION = 2.6
AURA_DXVK_SOURCE = dxvk-$(AURA_DXVK_VERSION).tar.gz
AURA_DXVK_SITE = https://github.com/doitsujin/dxvk/releases/download/v$(AURA_DXVK_VERSION)
AURA_DXVK_LICENSE = zlib
AURA_DXVK_LICENSE_FILES = LICENSE

define AURA_DXVK_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64
	$(INSTALL) -m 0644 $(@D)/x64/d3d9.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
	$(INSTALL) -m 0644 $(@D)/x64/d3d10core.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
	$(INSTALL) -m 0644 $(@D)/x64/d3d11.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
	$(INSTALL) -m 0644 $(@D)/x64/dxgi.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
endef

$(eval $(generic-package))
