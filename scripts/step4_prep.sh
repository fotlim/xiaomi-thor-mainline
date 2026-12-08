#!/bin/bash
# step4_prep.sh — instrument BUFFER_DONE, build s24play, stage artifacts.
set -e
K=/var/tmp/kbuild
R=/mnt/f/thor/work/dts-mainline
TA=/mnt/f/thor/work/third_party/tinyalsa
O=$R/out
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

echo "=== 1) patch q6apm.c: count WR_SH_MEM_EP_DATA_BUFFER_DONE_V2 ==="
python3 - "$K/sound/soc/qcom/qdsp6/q6apm.c" <<'PY'
import sys
p=sys.argv[1]; s=open(p).read()
if 'WR_BUFFER_DONE #' in s:
    print('already patched'); sys.exit(0)
anchor="\tcase DATA_CMD_RSP_WR_SH_MEM_EP_DATA_BUFFER_DONE_V2:\n\t\tif (!graph->ar_graph)\n"
assert s.count(anchor)==1, s.count(anchor)
ins=("\tcase DATA_CMD_RSP_WR_SH_MEM_EP_DATA_BUFFER_DONE_V2:\n"
     "\t\t{ static unsigned long _bd_cnt; _bd_cnt++;\n"
     "\t\t  if (_bd_cnt <= 5 || (_bd_cnt % 50) == 0)\n"
     "\t\t\tdev_info(dev, \"APM WR_BUFFER_DONE #%lu status=%u\\n\", _bd_cnt,\n"
     "\t\t\t\t ((struct data_cmd_rsp_wr_sh_mem_ep_data_buffer_done_v2 *)data->payload)->status); }\n"
     "\t\tif (!graph->ar_graph)\n")
s=s.replace(anchor,ins,1)
open(p,'w').write(s); print('q6apm.c: BUFFER_DONE counter added')
PY

echo "=== 2) rebuild snd-q6apm.ko ==="
cd $K
make -j4 KBUILD_MODPOST_WARN=1 sound/soc/qcom/qdsp6/snd-q6apm.ko 2>&1 | tail -4
KO=$K/sound/soc/qcom/qdsp6/snd-q6apm.ko
strings -n 8 "$KO" | grep -F "WR_BUFFER_DONE" | head -1 && echo "  (counter string present in ko)"
cp -v "$KO" "$O/audio-modules-full/snd-q6apm.ko"

echo "=== 3) build s24play (static) ==="
aarch64-linux-gnu-gcc -static -O2 -I "$TA/include" -o "$O/s24play" "$R/scripts/s24play.c" \
    "$TA/build-aarch64/libtinyalsa.a" -lpthread -lm
cp -v "$O/s24play" "$O/audio-root/usr/bin/s24play"
cp -v "$O/s24play" "$O/audio-root/s24play"
file "$O/s24play"
echo "=== step4_prep done ==="
