AURA_EXEC_VERSION = 1.0.0
AURA_EXEC_SITE = $(BR2_EXTERNAL_AURAOS_PATH)/compat-layer
AURA_EXEC_SITE_METHOD = local
AURA_EXEC_LICENSE = GPL-3.0-or-later
AURA_EXEC_LICENSE_FILES = Cargo.toml

define AURA_EXEC_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/target/$(RUSTC_TARGET_NAME)/release/aura-exec \
		$(TARGET_DIR)/usr/bin/aura-exec
	$(INSTALL) -D -m 0755 $(@D)/scripts/aura-compat-layout.sh \
		$(TARGET_DIR)/usr/lib/aura/scripts/aura-compat-layout.sh
	$(INSTALL) -D -m 0755 $(@D)/scripts/aura-sandbox.sh \
		$(TARGET_DIR)/usr/lib/aura/scripts/aura-sandbox.sh
	$(INSTALL) -D -m 0755 $(@D)/scripts/install-associations.sh \
		$(TARGET_DIR)/usr/lib/aura/scripts/install-associations.sh
	for f in $(@D)/profiles/*.toml; do \
		$(INSTALL) -D -m 0644 $$f \
			$(TARGET_DIR)/usr/lib/aura/.compat/profiles/$$(basename $$f); \
	done
	for f in $(@D)/catalog/*.toml; do \
		$(INSTALL) -D -m 0644 $$f \
			$(TARGET_DIR)/usr/lib/aura/.compat/catalog/$$(basename $$f); \
	done
	$(INSTALL) -D -m 0644 $(@D)/data/dxvk.conf \
		$(TARGET_DIR)/usr/lib/aura/.compat/dxvk/dxvk.conf
	$(INSTALL) -D -m 0644 $(@D)/data/seccomp-wine.bpf \
		$(TARGET_DIR)/usr/lib/aura/.compat/data/seccomp-wine.bpf
	$(INSTALL) -D -m 0644 $(@D)/mime/aura-windows.xml \
		$(TARGET_DIR)/usr/share/mime/packages/aura-windows.xml
	$(INSTALL) -D -m 0644 $(@D)/mime/aura-exec.desktop \
		$(TARGET_DIR)/usr/share/applications/aura-exec.desktop
	sh $(@D)/scripts/aura-compat-layout.sh $(TARGET_DIR)/usr/lib/aura/.compat
endef

$(eval $(cargo-package))
