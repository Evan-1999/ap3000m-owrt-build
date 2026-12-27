include $(TOPDIR)/rules.mk

PKG_NAME:=airpi-fanctl
PKG_VERSION:=1.0.0
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

define Package/airpi-fanctl
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=AirPi AP3000M fan temperature daemon
  DEPENDS:=+kmod-airpi-gpio-fan
endef

define Package/airpi-fanctl/conffiles
/etc/config/airpi-fancontrol
endef

define Build/Compile
endef

define Package/airpi-fanctl/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) ./files/airpi-fanctl $(1)/usr/sbin/airpi-fanctl
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/airpi-fancontrol.init $(1)/etc/init.d/airpi-fancontrol
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/airpi-fancontrol.config $(1)/etc/config/airpi-fancontrol
endef

$(eval $(call BuildPackage,airpi-fanctl))
