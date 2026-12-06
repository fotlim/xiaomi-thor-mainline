#!/bin/bash
# Audio bring-up DTB: delivery DTB + qcom,vmids for the ADSP audio static PD.
set -euo pipefail
S=$(cd "$(dirname "$0")" && pwd)
K=/mnt/f/thor/work/kernels/linux-6.14
Q=$K/arch/arm64/boot/dts/qcom
O=/mnt/f/thor/work/dts-mainline/out
OUT="${1:-thor-audio}"

THOR_BT_ADDR=${THOR_BT_ADDR:-02:e8:fa:bb:ed:5f} bash "$S/ZR20_final.sh" audio-base >/dev/null
python3 - /tmp/audio-base.dts "/tmp/$OUT.dts" <<'PY'
import sys
s = open(sys.argv[1], encoding='utf-8').read()
extra = '''
/* Audio PD: hand the 3 MB remote heap to LPASS/ADSP (QCOM_SCM_VMID_LPASS/ADSP_HEAP). */
&{/soc@0/remoteproc@3000000/glink-edge/fastrpc} {
	qcom,vmids = <0x16 0x25>;
};
'''
open(sys.argv[2], 'w', encoding='utf-8').write(s + extra)
PY
cpp -nostdinc -I "$K/include" -I "$Q" -I "$K/arch/arm64/boot/dts" -undef -D__DTS__ \
	-x assembler-with-cpp -o "/tmp/$OUT.cpp.dts" "/tmp/$OUT.dts"
dtc -q -I dts -O dtb -o "$O/$OUT.dtb" "/tmp/$OUT.cpp.dts"
ls -l "$O/$OUT.dtb"
