#!/bin/bash
for f in /mnt/f/thor/work/dts-mainline/backup/dtbo_a.img /mnt/f/thor/work/dts-mainline/backup/boot_a.img /mnt/f/thor/work/dts-mainline/backup2/dtbo_a.img; do
	echo "===$f"
	strings "$f" | grep -i -E 'cs35|cirrus|spkr|tdm' | head -20
done
