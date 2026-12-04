#!/bin/bash
# fetch_wcn6855.sh: 从 linux-firmware 下载 WCN6855 hw2.0 固件
set -e
D=/mnt/f/thor/work/dts-mainline/firmware/ath11k/WCN6855/hw2.0
BASE="https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/plain/ath11k/WCN6855/hw2.0"
mkdir -p "$D"
cd "$D"
for f in amss.bin m3.bin board-2.bin; do
	if [ -s "$f" ]; then
		echo "$f 已存在"
		continue
	fi
	curl -sSL -o "$f" "$BASE/$f?h=main"
	echo "$f -> $(stat -c%s "$f") 字节"
done
ls -l