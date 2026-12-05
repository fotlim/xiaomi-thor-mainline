#!/bin/bash
# cmp_panels.sh
cd /mnt/f/thor/work/kernels/linux-6.14/drivers/gpu/drm/panel || exit 1
for f in panel-xiaomi-l138-v3.c panel-xiaomi-l138-v4.c panel-xiaomi-l138-v6.c panel-xiaomi-l138-v7.c panel-xiaomi-l138-nodsc.c; do
	echo "=== $f ==="
	grep -nE '\.name =|\.clock =|mode_flags|dsi->dsc =|\.dsc =|slice_width|thor,bpc' "$f" | head -10
done