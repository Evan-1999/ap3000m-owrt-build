include $(TOPDIR)/rules.mk

PKG_NAME:=luci-app-airpi-fancontrol
PKG_VERSION:=1.0.0
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

LUCI_TITLE:=LuCI support for AirPi AP3000M fan control
LUCI_DEPENDS:=+airpi-fanctl
LUCI_PKGARCH:=all

include $(TOPDIR)/feeds/luci/luci.mk

$(eval $(call BuildPackage,luci-app-airpi-fancontrol))
