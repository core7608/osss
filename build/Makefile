################################################################################
# Aura OS — build wrapper
#
# Fetches the pinned Buildroot release into buildroot/ (gitignored), then
# forwards every target to it with BR2_EXTERNAL pointing at this directory.
#
#   make buildroot-download   fetch pinned Buildroot (2026.05.1)
#   make auraos_defconfig     load configs/auraos_defconfig
#   make                      build the stage-1 image
#   make run-qemu             smoke test (expect a black screen)
################################################################################

BR_VERSION  := 2026.05.1
BR_TARBALL  := https://github.com/buildroot/buildroot/archive/refs/tags/$(BR_VERSION).tar.gz
BR_DIR      := buildroot

export BR2_EXTERNAL := $(abspath .)

.DEFAULT_GOAL := all

.PHONY: help all FORCE buildroot-download run-qemu

help:
	@printf 'Aura OS build wrapper (Buildroot %s external tree)\n\n' '$(BR_VERSION)'
	@printf '  make buildroot-download   fetch pinned Buildroot into buildroot/\n'
	@printf '  make auraos_defconfig     configure the stage-1 system\n'
	@printf '  make                      build the image (output/images/)\n'
	@printf '  make run-qemu             smoke test in QEMU (expect a black screen)\n'
	@printf '  make run-qemu --serial    headless serial-only smoke test\n'
	@printf '\nAll other targets are forwarded to Buildroot.\n'

# Default goal: build the image (Buildroot's `world`), as documented above.
all: $(BR_DIR)/.fetched
	$(MAKE) -C $(BR_DIR) BR2_EXTERNAL=$(BR2_EXTERNAL) world

# Never let GNU make try to "remake" this Makefile. Without this guard,
# make's makefile-rebuild step matches the catch-all % rule below and
# forwards a bogus `Makefile` target to Buildroot on EVERY invocation —
# which also made every wrapper target (even `help` and `*defconfig`)
# die on the legacy-config gate whenever buildroot/.config was stale.
Makefile: ;

$(BR_DIR)/.fetched:
	@mkdir -p $(BR_DIR)
	@echo "Fetching Buildroot $(BR_VERSION) ..."
	@curl -fL '$(BR_TARBALL)' | tar xz --strip-components=1 -C $(BR_DIR)
	@touch $@

buildroot-download: $(BR_DIR)/.fetched
	@echo "Buildroot $(BR_VERSION) ready in $(BR_DIR)/"

run-qemu:
	@sh support/scripts/run-qemu.sh $(filter-out run-qemu,$(MAKECMDGOALS))

# Forward every other target to Buildroot (fetching it first if missing).
%: $(BR_DIR)/.fetched FORCE
	$(MAKE) -C $(BR_DIR) BR2_EXTERNAL=$(BR2_EXTERNAL) $@

FORCE:
