################################################################################
#
# aura-init — the Aura OS init system (custom PID 1)
#
################################################################################

AURA_INIT_VERSION = 1.0.0
AURA_INIT_SITE = $(BR2_EXTERNAL_AURAOS_PATH)/init
AURA_INIT_SITE_METHOD = local
AURA_INIT_LICENSE = GPL-3.0-or-later
AURA_INIT_LICENSE_FILES = LICENSE

define AURA_INIT_BUILD_CMDS
	# Force a clean rebuild: the workspace may carry host-built objects.
	$(MAKE) -C $(@D) clean
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D) \
		CC="$(TARGET_CC)" CFLAGS="$(TARGET_CFLAGS)" static
endef

define AURA_INIT_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/bin/aura-init.static \
		$(TARGET_DIR)/sbin/aura-init
	ln -sf aura-init $(TARGET_DIR)/sbin/init
	$(INSTALL) -D -m 0644 $(@D)/config/init.conf \
		$(TARGET_DIR)/etc/aura/init.conf
	for f in $(@D)/config/services/*.service; do \
		$(INSTALL) -D -m 0644 $$f \
			$(TARGET_DIR)/etc/aura/services/$$(basename $$f); \
	done
endef

$(eval $(generic-package))
