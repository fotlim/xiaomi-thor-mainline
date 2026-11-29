#!/bin/bash
# ZDJ: 在 codeberg 的 samsung sm8650 vendor kernel 里找 phy-msm-snps-eusb2.c
BASE=https://codeberg.org/samsung-sm8650/android_kernel_samsung_sm8650/raw/branch
OUT=/mnt/f/thor/work/dts-mainline/ref/vendor_mods/phy-msm-snps-eusb2.c

for p in drivers/usb/phy/phy-msm-snps-eusb2.c \
         drivers/phy/qualcomm/phy-msm-snps-eusb2.c \
         drivers/usb/phy/msm/phy-msm-snps-eusb2.c ; do
	for b in lineage-23.0 lineage-22.2 lineage-23.1 ; do
		url="$BASE/$b/$p"
		code=$(curl -s -o /tmp/try.c -w '%{http_code}' --max-time 40 "$url")
		sz=$(stat -c%s /tmp/try.c 2>/dev/null || echo 0)
		echo "$code  $sz  $b  $p"
		if [ "$code" = "200" ] && [ "$sz" -gt 1000 ]; then
			cp -f /tmp/try.c "$OUT"
			echo "FOUND -> $OUT"
			exit 0
		fi
	done
done
echo "NOT FOUND"