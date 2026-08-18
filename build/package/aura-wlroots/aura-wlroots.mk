AURA_WLROOTS_VERSION = 0.19.0
AURA_WLROOTS_SOURCE = wlroots-$(AURA_WLROOTS_VERSION).tar.gz
AURA_WLROOTS_SITE = https://gitlab.freedesktop.org/wlroots/wlroots/-/archive/$(AURA_WLROOTS_VERSION)
AURA_WLROOTS_LICENSE = MIT
AURA_WLROOTS_LICENSE_FILES = LICENSE
AURA_WLROOTS_INSTALL_STAGING = YES

AURA_WLROOTS_DEPENDENCIES = \
	host-meson host-pkgconf host-wayland host-wayland-protocols \
	libdrm libinput libxkbcommon pixman mesa3d \
	wayland wayland-protocols

AURA_WLROOTS_CONF_OPTS = \
	-Dexamples=false \
	-Dxwayland=disabled \
	-Drenderers=gles2 \
	-Dbackends=drm,libinput

$(eval $(meson-package))
