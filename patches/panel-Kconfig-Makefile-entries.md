# 新 panel 驱动需要在主线内核树里加的两处改动（其它文件不动）

## 1. drivers/gpu/drm/panel/Kconfig（在 endmenu 之前插入）

config DRM_PANEL_XIAOMI_L138
	tristate "Xiaomi l1-38-0c-0a panel (12S Ultra / thor)"
	depends on OF
	depends on DRM_MIPI_DSI
	depends on BACKLIGHT_CLASS_DEVICE
	help
	  Say Y here if you want to enable support for the Xiaomi 12S Ultra
	  (thor) AMOLED panel (1440x3200, command mode, DSC).

## 2. drivers/gpu/drm/panel/Makefile（末尾追加一行）

obj-$(CONFIG_DRM_PANEL_XIAOMI_L138) += panel-xiaomi-l138-0c-0a.o

## 3. 需要的内核 config

CONFIG_DRM_MSM=y
CONFIG_DRM_MSM_DSI=y
CONFIG_DRM_MSM_DSI_7NM_PHY=y
CONFIG_DRM_PANEL_XIAOMI_L138=y
CONFIG_BACKLIGHT_CLASS_DEVICE=y
CONFIG_QCOM_OCMEM=y      # 这两个是 DRM_MSM 能 =y 的前提（Kconfig 依赖坑）
CONFIG_QCOM_LLCC=y

## 4. 用法

scripts/ZC14_buildpnl.sh 会把这棵树拷到 /dev/shm 再编，产出 out/boot/Image-thor-614pnl。