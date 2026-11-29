#!/bin/bash
# ZC10:
#   1) 给 linux-6.14 打上 sm8450-mainline 的 I2C eUSB2 repeater 驱动补丁
#      （只保留 Kconfig / Makefile / 新驱动文件三个 hunk，配置 hunk 丢掉）
#   2) 重编交付 DTB（本轮 DTS 改了 i2c5/repeater/usb/uart7 的 pinctrl 与 reset 极性）
set -o pipefail
K=/mnt/f/thor/work/kernels/linux-6.14
O=/mnt/f/thor/work/dts-mainline/out
S=/mnt/f/thor/work/dts-mainline/scripts
Q=$K/arch/arm64/boot/dts/qcom

echo "=== 1) 过滤掉 arch/arm64/configs 那个 hunk ==="
python3 - <<'PY'
import re
src = open('/tmp/20ac166.patch', encoding='utf-8').read()
parts = re.split(r'(?m)^(?=diff --git )', src)
keep = [p for p in parts if p.startswith('diff --git') and 'arch/arm64/configs' not in p.split('\n')[0]]
out = ''.join(keep)
open('/tmp/20ac166.filt.patch', 'w', encoding='utf-8').write(out)
print('保留 hunk 数:', len(keep))
PY

echo "=== 2) 应用补丁 ==="
cd "$K" || exit 1
patch -p1 --forward --batch < /tmp/20ac166.filt.patch && echo PATCH_OK
ls -l drivers/phy/qualcomm/phy-qcom-i2c-eusb2-repeater.c
grep -n 'I2C_EUSB2' drivers/phy/qualcomm/Kconfig drivers/phy/qualcomm/Makefile

echo "=== 3) 重编 DTB ==="
bash "$S/ZA5_build614b.sh" 2>&1 | tail -6
md5sum "$O/sm8475-xiaomi-thor-614b.dtb"