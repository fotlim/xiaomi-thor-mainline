#!/bin/bash
# 去掉 splash/ramoops 的 no-map 后重编 DTB，并打两个静默探针：
#   pdm : /dev/mem 能不能画 framebuffer（T=120 成功）
#   psm : pstore 里有没有上一次开机的记录（T=120 有）
set -o pipefail
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/home/builder/thor-mainline/linux
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'

echo "=== 编译 DTB ==="
cp -f "$O/sm8475-xiaomi-thor.dts" "$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts"
cd "$K" || exit 1
make O=build qcom/sm8475-xiaomi-thor.dtb 2>&1 | tail -3
cp -f build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb "$O/thor-nomap.dtb"
ls -l "$O/thor-nomap.dtb"

echo "=== 确认 no-map 已去掉 ==="
dtc -q -I dtb -O dts "$O/thor-nomap.dtb" -o /tmp/nm.dts
grep -n -A4 'ramoops@a7000000' /tmp/nm.dts
grep -n -A3 'splash_region@b8000000' /tmp/nm.dts

echo "=== 打探针 ==="
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p59.c" 400 "$O/thor-nomap.dtb" "$O/boot/thor-pdm.img" 7 >/dev/null 2>&1
echo "pdm -> $(stat -c%s "$O/boot/thor-pdm.img")"
bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-step" "$S/init_p57.c" 400 "$O/thor-nomap.dtb" "$O/boot/thor-psm.img" 7 >/dev/null 2>&1
echo "psm -> $(stat -c%s "$O/boot/thor-psm.img")"
printf 'pdm\npsm\n' > "$O/probes.txt"
cat "$O/probes.txt"