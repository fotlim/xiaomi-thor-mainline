#!/bin/bash
# fetch_gunyah.sh: 抓上游 v6.14 的 drivers/virt/gunyah 与被裁剪的相关文件
set -e
K=/mnt/f/thor/work/kernels/linux-6.14
DEST=$K/drivers/virt/gunyah
mkdir -p "$DEST"

API='https://api.github.com/repos/torvalds/linux/contents/drivers/virt/gunyah?ref=v6.14'
echo "=== 目录清单 ==="
curl -sSL "$API" | grep -o '"name": *"[^"]*"' | sed 's/.*"name": *"//; s/"//' | tee /tmp/gh_files.txt
echo "=== 下载 ==="
BASE='https://raw.githubusercontent.com/torvalds/linux/v6.14/drivers/virt/gunyah'
while read -r n; do
	[ -z "$n" ] && continue
	curl -sSL -o "$DEST/$n" "$BASE/$n"
	echo "  $n -> $(stat -c%s "$DEST/$n" 2>/dev/null) B"
done < /tmp/gh_files.txt