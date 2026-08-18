# Aura OS — VKD3D-Proton runtime.
#
# VKD3D-Proton's Windows DLLs are cross-compiled with mingw-w64;
# Buildroot 2026.05.1 has no mingw-w64 toolchain package, so we install
# the prebuilt DLLs from the official release tarball (same policy as
# the pre-downloaded "essential" Windows installers).
AURA_VKD3D_PROTON_VERSION = 2.14.1
AURA_VKD3D_PROTON_SOURCE = vkd3d-proton-$(AURA_VKD3D_PROTON_VERSION).tar.gz
AURA_VKD3D_PROTON_SITE = https://github.com/HansKristian-Work/vkd3d-proton/releases/download/v$(AURA_VKD3D_PROTON_VERSION)
AURA_VKD3D_PROTON_LICENSE = LGPL-2.1-or-later
AURA_VKD3D_PROTON_LICENSE_FILES = LICENSE

define AURA_VKD3D_PROTON_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64
	$(INSTALL) -m 0644 $(@D)/x64/libvkd3d-1.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/x64/libvkd3d-proton-utils-3.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/x64/d3d12.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/x64/d3d11.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
	$(INSTALL) -m 0644 $(@D)/x64/dxgi.dll \
		$(TARGET_DIR)/usr/lib/aura/.compat/vkd3d/x64/
endef

$(eval $(generic-package))
