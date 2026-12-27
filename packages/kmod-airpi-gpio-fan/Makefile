include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=kmod-airpi-gpio-fan
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

define KernelPackage/airpi-gpio-fan
  SUBMENU:=Other modules
  TITLE:=AirPi AP3000M software-PWM fan driver
  FILES:=$(PKG_BUILD_DIR)/airpi-gpio-fan.ko
  AUTOLOAD:=$(call AutoLoad,60,airpi-gpio-fan)
endef

define KernelPackage/airpi-gpio-fan/description
  Software PWM (hrtimer, 1kHz) fan control for the AirPi AP3000M
  16GB eMMC version. Exposes /sys/kernel/airpi_fan/duty_cycle (0-255).
  GPIO number is a module parameter (483 old kernel / 540 new kernel).
endef

define Build/Compile
	$(MAKE) -C "$(LINUX_DIR)" \
		$(KERNEL_MAKE_FLAGS) \
		M="$(PKG_BUILD_DIR)" \
		modules
endef

$(eval $(call KernelPackage,airpi-gpio-fan))
