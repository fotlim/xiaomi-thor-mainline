#!/bin/bash
set -e
cd /mnt/f/thor/work/dts-mainline/out || exit 1
mkdir -p experiments experiments/boot
# 日志/位图/原始 dump
mv -f *.txt *.log *.raw *.jpg *.bin experiments/ 2>/dev/null || true
# 实验 DTB/DTS 变体
for f in thor-phyonly.dtb thor-ctlonly.dtb thor-both.dtb thor-gpu.dtb thor-gpu2.dtb thor-vid.dtb thor-bt.dtb; do
	[ -f "$f" ] && mv -f "$f" experiments/ || true
done
for f in sm8475-xiaomi-thor-phyonly.dts sm8475-xiaomi-thor-ctlonly.dts sm8475-xiaomi-thor-both.dts \
	 sm8475-xiaomi-thor-gpu.dts sm8475-xiaomi-thor-gpu2.dts sm8475-xiaomi-thor-vid.dts sm8475-xiaomi-thor-bt.dts; do
	[ -f "$f" ] && mv -f "$f" experiments/ || true
done
mv -f diting-*.dtb* experiments/ 2>/dev/null || true
# 测试镜像：只保留 thor-final.img 和 thor-deliv-gpu.img
cd boot || exit 1
for f in *.img; do
	case "$f" in
		thor-final.img|thor-deliv-gpu.img) : ;;
		*) mv -f "$f" ../experiments/boot/ ;;
	esac
done
cd ..
echo "=== out 根 ==="
ls -1 | head -40
echo "=== out/boot ==="
ls -1 boot
echo "=== experiments 文件数 ==="
find experiments -type f | wc -l