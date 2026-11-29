#!/bin/bash
cd /mnt/f/thor/work/dts-mainline/out/boot || exit 1
for f in Image-thor-step Image-thor-hung; do
	echo "=== $f ==="
	echo -n "  pstore hits: "
	strings -a "$f" | grep -c 'pstore'
	echo "  sample lines:"
	strings -a "$f" | grep -E 'pstore|ramoops|persistent_ram' | head -12
done