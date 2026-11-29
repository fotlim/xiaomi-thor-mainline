#!/bin/bash
# ZB7: 造一个"没有 ramoops/pstore"的 DTB，并列出 reserved-memory 子节点
set -o pipefail
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out

echo "--- reserved-memory 子节点 ---"
dtc -I dtb -O dts "$O/thor-nomap.dtb" 2>/dev/null | sed -n '/reserved-memory {/,/^\t};/p' | grep -E '^\t\t[a-z@0-9-]+ \{' 

if [ -d "$O/noram" ]; then :; fi
python3 "$S/dtb_variant.py" "$O/thor-nomap.dtb" "$O/thor-noram.dtb" \
	--drop /reserved-memory/ramoops@a7000000
echo "--- 确认 ramoops 已删 ---"
dtc -I dtb -O dts "$O/thor-noram.dtb" 2>/dev/null | grep -c ramoops || true