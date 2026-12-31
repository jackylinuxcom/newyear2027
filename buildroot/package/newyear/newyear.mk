NEWYEAR_VERSION = 2027
NEWYEAR_SITE = $(BR2_EXTERNAL_NEWYEAR_PATH)/package/newyear/src
NEWYEAR_SITE_METHOD = local
NEWYEAR_LICENSE = MIT

define NEWYEAR_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_LDFLAGS) -Wall -Wextra -o $(@D)/newyear $(@D)/newyear.c
endef

define NEWYEAR_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/newyear $(TARGET_DIR)/usr/bin/newyear
endef

$(eval $(generic-package))
