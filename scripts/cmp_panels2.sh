#!/bin/bash
cd /mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel || exit 1
for f in panel-xiaomi-l138-v4.c panel-xiaomi-l138-v6.c panel-xiaomi-l138-0c-0a.c; do
	echo "=== $f ==="
	grep -nE 'compatible|of_device_id|name = "panel' "$f" | head -8
done