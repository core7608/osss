AURA_WINE_VERSION = $(call qstrip,$(BR2_PACKAGE_AURA_WINE_VERSION))
AURA_WINE_SOURCE = wine-$(AURA_WINE_VERSION).tar.xz
AURA_WINE_SITE = https://dl.winehq.org/wine/source/$(AURA_WINE_VERSION)
AURA_WINE_LICENSE = LGPL-2.1-or-later
AURA_WINE_LICENSE_FILES = COPYING.LIB LICENSE
AURA_WINE_INSTALL_STAGING = NO

AURA_WINE_DEPENDENCIES = \
	host-bison host-flex host-gettext host-pkgconf \
	freetype fontconfig libpng libxml2 zlib \
	libx11 xlib_libXrender xlib_libXext xlib_libXfixes xlib_libXxf86vm \
	libxcb xcb-util \
	wayland wayland-protocols \
	mesa3d mesa3d-vulkan-driver

AURA_WINE_CONF_OPTS = \
	--prefix=/usr/lib/aura/.compat/runtimes/wine-$(AURA_WINE_VERSION) \
	--enable-win64 --disable-win16 --disable-tests \
	--without-capi --without-coreaudio --without-cups --without-dbus \
	--without-gphoto --without-gssapi --without-gstreamer --without-inotify \
	--without-krb5 --without-mingw --without-netapi --without-odbc \
	--without-opencl --without-osmesa --without-oss --without-pcap \
	--without-pulse --without-sane --without-sdl --without-udev \
	--without-unwind --without-usb --without-v4l2 --without-vkd3d \
	--with-freetype --with-gettext --with-opengl --with-png --with-wayland \
	--with-x --with-xfixes --with-xkb2 --with-xrender --with-xslt \
	--with-xxf86vm

$(eval $(autotools-package))
