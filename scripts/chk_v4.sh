#!/bin/bash
IMG=/mnt/f/thor/work/dts-mainline/out/boot/Image-thor-614vid
for s in "xiaomi,l1-38-0c-0a-v3" "panel-xiaomi-l138-v4"; do
	n=$(grep -c "$s" "$IMG" 2>/dev/null)
	echo "$s: ${n:-0}"
done
ls -l "$IMG"