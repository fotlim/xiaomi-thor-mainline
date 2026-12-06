#!/bin/bash
# Variant: BT built into the kernel (no module load needed at boot).
set -euo pipefail
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
repo=/mnt/f/thor/work/dts-mainline
cd /var/tmp/kbuild
cp .config /tmp/config-r21mod
./scripts/config --enable BT --enable BT_HCIUART --enable BT_QCA --enable BT_HCIUART_SERDEV --enable BT_HCIUART_QCA
make olddefconfig >/dev/null
for k in BT BT_QCA BT_HCIUART; do
    [[ $(scripts/config -s "$k") == y ]] || { echo "not builtin: $k"; exit 1; }
done
for k in QCOM_APR SND_SOC_QDSP6; do
    [[ $(scripts/config -s "$k") == m ]] || { echo "audio changed: $k"; exit 1; }
done
make -j12 Image > "$repo/out/validation/r21/build-btin.log" 2>&1
cp arch/arm64/boot/Image "$repo/out/boot/Image-thor-r22-btin"
cp /tmp/config-r21mod .config
make olddefconfig >/dev/null
cd "$repo"
bash -e scripts/E5_build_adsp.sh "$repo/out/boot/Image-thor-r22-btin" "$repo/scripts/init_p186.c" 300 "$repo/out/thor-r21-native.dtb" "$repo/out/boot/thor-r22-btin.img" > out/validation/r21/pack-btin.log
python3 scripts/verify_bootimg.py out/boot/thor-r22-btin.img | tail -2
