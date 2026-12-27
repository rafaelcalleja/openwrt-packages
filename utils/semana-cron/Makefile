include $(TOPDIR)/rules.mk

PKG_NAME:=semana-cron
PKG_VERSION:=0.1.0
PKG_RELEASE:=2

PKG_MAINTAINER:=Rafael Calleja <rafaelcalleja@gmail.com>
PKG_LICENSE:=MIT

PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)

include $(INCLUDE_DIR)/package.mk

define Package/semana-cron
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=Deterministic weekly cron schedule generator and rotator
endef

define Package/semana-cron/description
  Standalone C99 weekly cron schedule generator exported from pixel-dsl,
  paired with an OpenWrt UCI-backed crontab rotator for weekly self-rotation.
endef

define Package/semana-cron/conffiles
/etc/config/semana-cron
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) -std=c99 -O2 -Wall -Wextra \
		-o $(PKG_BUILD_DIR)/semana-cron $(PKG_BUILD_DIR)/semana-cron.c
endef

define Package/semana-cron/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/semana-cron $(1)/usr/bin/semana-cron
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) ./files/semana-cron-rotate.sh $(1)/usr/sbin/semana-cron-rotate
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/semana-cron.config $(1)/etc/config/semana-cron
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/semana-cron.init $(1)/etc/init.d/semana-cron
endef

$(eval $(call BuildPackage,semana-cron))
