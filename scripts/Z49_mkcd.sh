#!/bin/bash
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
export BOOTARGS='console=tty0 loglevel=7 panic=10 iomem=relaxed'
K="$O/boot/Image-thor-step"

echo "=== PC: O_PATH 检查节点 ==="
bash "$S/E4_build_logdump.sh" "$K" "$S/init_p47.c" 400 "$O/thor-final.dtb" "$O/boot/thor-pc.img" 7 >/dev/null 2>&1
echo "pc -> $(stat -c%s "$O/boot/thor-pc.img")"

echo "=== PD: 只 open(/dev/sda) 就 panic（复用 p37） ==="
bash "$S/E4_build_logdump.sh" "$K" "$S/init_p37.c" 400 "$O/thor-final.dtb" "$O/boot/thor-pd.img" 7 >/dev/null 2>&1
echo "pd -> $(stat -c%s "$O/boot/thor-pd.img")"

printf 'pc\npd\n' > "$O/probes.txt"
cat "$O/probes.txt"