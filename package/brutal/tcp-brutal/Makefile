include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=tcp-brutal
PKG_VERSION:=2.0.2
PKG_RELEASE:=1

PKG_SOURCE:=tcp-brutal-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://codeload.github.com/HyNetworks/tcp-brutal/tar.gz/v$(PKG_VERSION)?
PKG_HASH:=f9742160f60904de5a984a0246f729f160ba1da8a1bc528bdf2ff1d41f34d639
PKG_LICENSE:=GPL-3.0
PKG_LICENSE_FILES:=LICENSE
PKG_MAINTAINER:=Potterli20 <Potterli20@users.noreply.github.com>

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/kernel-defaults.mk

define KernelPackage/brutal
	SECTION:=kernel
	SUBMENU:=Network Support
	TITLE:=TCP Brutal Kernel module
	URL:=https://github.com/HyNetworks/tcp-brutal
	DEPENDS:=@(LINUX_5_10||LINUX_5_15||LINUX_6_1||LINUX_6_6||LINUX_6_12||LINUX_7_3)
	FILES:=$(PKG_BUILD_DIR)/brutal.$(LINUX_KMOD_SUFFIX)
	AUTOLOAD:=$(call AutoLoad,30,brutal)
endef

define KernelPackage/brutal/description
	Hysteria's congestion control algorithm ported to kernel mode TCP.

	Since v2 no application support is needed: add a rate rule for a
	destination with brutalctl and every TCP connection to it uses
	Brutal. The v1 TCP_BRUTAL_PARAMS sockopt API (used by e.g.
	Hysteria2) is still accepted. Requires Linux 5.10 or later.
endef

define Build/Configure
endef

define Build/Compile
	$(KERNEL_MAKE) M="$(PKG_BUILD_DIR)" modules
endef

$(eval $(call KernelPackage,brutal))
