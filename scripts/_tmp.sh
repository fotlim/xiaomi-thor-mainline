#!/bin/bash
cd /mnt/f/thor/work/dts-mainline
dtc -I dtb -O dts out/thor-nomap.dtb 2>/dev/null > /tmp/nomap.dts
echo "--- cpu nodes ---"
grep -n -E 'cpu@[0-9a-f]+ \{|reg = <0x0 0x[0-9a-f]+>|cpu-idle-states' /tmp/nomap.dts | head -40
echo "--- psci ---"
sed -n '/psci {/,/};/p' /tmp/nomap.dts | head -20