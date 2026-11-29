#!/bin/bash
echo "=== /mnt/f/thor/work ==="
ls /mnt/f/thor/work/

echo
echo "=== dirs containing drivers/pinctrl (candidate kernel trees) ==="
for d in /mnt/f/thor/work/*/ /mnt/f/thor/*/; do
	if [ -d "$d/drivers/pinctrl" ]; then
		echo "PINCTRL: $d"
	fi
done

echo
echo "=== local kernel tarballs / api files ==="
find /mnt/f/thor -maxdepth 2 -name '*.tar.*' -o -maxdepth 2 -name 'boot.img' -o -maxdepth 2 -name 'vendor_boot*.img' 2>/dev/null | head -10

echo
echo "=== any 'avium' trace ==="
ls /mnt/f/thor 2>/dev/null