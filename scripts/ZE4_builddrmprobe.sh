#!/bin/bash
# ZE4: 显示第一步 —— 只把 mdss / dsi0 / dsi0_phy 打开，看驱动能不能 probe
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom

python3 - <<'PY'
src = '/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts'
dst = '/tmp/thor_drm.dts'
s = open(src, encoding='utf-8').read()
extra = '''
/* 显示探针：只打开 MDSS/DSI/PHY，先看驱动能不能 probe（还没有 panel 驱动） */
&mdss {
	status = "okay";
};

&mdss_dsi0 {
	status = "okay";
};

&mdss_dsi0_phy {
	status = "okay";
};
'''
open(dst, 'w', encoding='utf-8').write(s + extra)
print('ok: 加了 mdss/dsi0/dsi0_phy = okay')
PY

cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" \
	-undef -D__DTS__ -x assembler-with-cpp -o /tmp/thor_drm.cpp.dts /tmp/thor_drm.dts 2>&1 | head -10
dtc -q -I dts -O dtb -o "$O/thor-drm.dtb" /tmp/thor_drm.cpp.dts 2>&1 | head -10
ls -l "$O/thor-drm.dtb"

BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
	bash "$S/E4_build_logdump.sh" "$O/boot/Image-thor-614drm" "$S/init_p168.c" 900 \
	"$O/thor-drm.dtb" "$O/boot/thor-drm.img" >/dev/null 2>&1
ls -l "$O/boot/thor-drm.img"
echo "built drm probe"