#!/bin/bash
cd /home/builder/thor-mainline/logdump || exit 1
dtc -q -I dtb -O dts dtb2.dtb -o /tmp/payload.dts 2>/dev/null
grep -n 'bootargs' /tmp/payload.dts