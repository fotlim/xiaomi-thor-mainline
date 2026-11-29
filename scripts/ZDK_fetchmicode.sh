#!/bin/bash
# ZDK: 从 MiCode 的小米开源 kernel 里抓 vendor 的 phy-msm-snps-eusb2.c
OUT=/mnt/f/thor/work/dts-mainline/ref/vendor_mods/phy-msm-snps-eusb2-vendor.c
RAW=https://raw.githubusercontent.com/MiCode/Xiaomi_Kernel_OpenSource

for b in thor-s-oss diting-s-oss fuxi-t-oss diting-t-oss ; do
	for p in drivers/usb/phy/phy-msm-snps-eusb2.c \
	         drivers/phy/qualcomm/phy-msm-snps-eusb2.c \
	         drivers/usb/phy/msm/phy-msm-snps-eusb2.c \
	         drivers/phy/qcom/phy-msm-snps-eusb2.c ; do
		code=$(curl -s -o /tmp/try.c -w '%{http_code}' --max-time 40 "$RAW/$b/$p")
		sz=$(stat -c%s /tmp/try.c 2>/dev/null || echo 0)
		echo "$code $sz $b $p"
		if [ "$code" = "200" ] && [ "$sz" -gt 1000 ]; then
			cp -f /tmp/try.c "$OUT"
			echo "FOUND -> $OUT"
			exit 0
		fi
	done
done
echo "NOT FOUND"