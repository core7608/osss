AURA_DXVK_VERSION = 2.6
AURA_DXVK_SOURCE = dxvk-$(AURA_DXVK_VERSION).tar.gz
AURA_DXVK_SITE = https://github.com/doitsujin/dxvk/releases/download/v$(AURA_DXVK_VERSION)
AURA_DXVK_LICENSE = zlib
AURA_DXVK_LICENSE_FILES = LICENSE
AURA_DXVK_DEPENDENCIES = host-meson host-mingw-w64 glslang host-pkgconf

define AURA_DXVK_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64
	$(INSTALL) -m 0644 $(@D)/build-x64/src/d3d9/d3d9.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/src/d3d11/d3d11.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/src/d3d10core/d3d10core.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/src/dxgi/dxgi.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/x64/
endef

$(eval $(meson-package))
