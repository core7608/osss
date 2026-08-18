AURA_VKD3D_PROTON_VERSION = 2.14.1
AURA_VKD3D_PROTON_SOURCE = vkd3d-proton-$(AURA_VKD3D_PROTON_VERSION).tar.gz
AURA_VKD3D_PROTON_SITE = https://github.com/HansKristian-Work/vkd3d-proton/releases/download/v$(AURA_VKD3D_PROTON_VERSION)
AURA_VKD3D_PROTON_LICENSE = LGPL-2.1-or-later
AURA_VKD3D_PROTON_LICENSE_FILES = LICENSE
AURA_VKD3D_PROTON_DEPENDENCIES = host-meson host-mingw-w64 host-pkgconf

define AURA_VKD3D_PROTON_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64
	$(INSTALL) -m 0644 $(@D)/build-x64/lib/libvkd3d-1.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/lib/libvkd3d-proton-utils-3.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/lib/d3d12/d3d12.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/lib/d3d11/d3d11.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/build-x64/lib/dxgi/dxgi.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
endef

$(eval $(meson-package))
