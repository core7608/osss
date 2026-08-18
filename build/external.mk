################################################################################
# Aura OS — Buildroot external-tree makefile
#
# Includes the package makefiles of every Aura OS package under package/.
# Stage 1 ships no packages yet (busybox init, kernel, rootfs only);
# aura-init lands in Stage 2, aura-shell/aura-exec in Stages 3-4.
################################################################################

include $(sort $(wildcard $(BR2_EXTERNAL_AURAOS_PATH)/package/*/*.mk))
