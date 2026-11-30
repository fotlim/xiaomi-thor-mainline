#!/bin/bash
# scan_crlf.sh: 扫一下脚本目录里哪些 .sh/.c/.py 被写成了 CRLF（bash 会报 $'\r'）
cd /mnt/f/thor/work/dts-mainline/scripts || exit 1
echo "=== 带 CRLF 的文件（应为空）==="
for f in *.sh *.c *.py; do
	[ -f "$f" ] || continue
	if grep -q $'\r' "$f" 2>/dev/null; then
		echo "CRLF: $f"
	fi
done
echo "=== 检查完 ==="