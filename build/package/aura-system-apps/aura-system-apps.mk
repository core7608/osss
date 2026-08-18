AURA_SYSTEM_APPS_VERSION = 1.0.0
AURA_SYSTEM_APPS_SITE = $(BR2_EXTERNAL_AURAOS_PATH)/system-apps
AURA_SYSTEM_APPS_SITE_METHOD = local
AURA_SYSTEM_APPS_LICENSE = GPL-3.0-or-later
AURA_SYSTEM_APPS_LICENSE_FILES = README.md

AURA_SYSTEM_APPS_BINARIES = \
	aura-files aura-settings aura-activity aura-appcenter aura-update \
	aura-about aura-firewall aura-vault aura-crash aura-devconsole \
	aura-widgets aura-guard aura-calc

define AURA_SYSTEM_APPS_BUILD_CMDS
	$(MAKE) -C $(@D) clean
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) \
		CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS)" all
endef

define AURA_SYSTEM_APPS_INSTALL_TARGET_CMDS
	for b in $(AURA_SYSTEM_APPS_BINARIES); do \
		$(INSTALL) -D -m 0755 $(@D)/bin/$$b $(TARGET_DIR)/usr/bin/$$b; \
	done
endef

$(eval $(generic-package))
