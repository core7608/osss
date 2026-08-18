AURA_SHELL_VERSION = 1.0.0
AURA_SHELL_SITE = $(BR2_EXTERNAL_AURAOS_PATH)/compositor
AURA_SHELL_SITE_METHOD = local
AURA_SHELL_LICENSE = GPL-3.0-or-later
AURA_SHELL_LICENSE_FILES = README.md

AURA_SHELL_DEPENDENCIES = aura-wlroots libxkbcommon mesa3d eudev

define AURA_SHELL_BUILD_CMDS
	$(MAKE) -C $(@D) clean
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) \
		CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS) -I$(STAGING_DIR)/usr/include/wlroots-0.19" \
		PKG_CONFIG_PATH="$(STAGING_DIR)/usr/lib/pkgconfig" all
endef

define AURA_SHELL_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/bin/aura-shell \
		$(TARGET_DIR)/usr/bin/aura-shell
endef

$(eval $(generic-package))
