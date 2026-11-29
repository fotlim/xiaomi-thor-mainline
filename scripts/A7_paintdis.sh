#!/bin/bash
W=/home/builder/thor-mainline/stage0
echo "=== fb_paint (0x60..0xa0) ==="
aarch64-linux-gnu-objdump -d --start-address=0x58 --stop-address=0xa2 "$W/stage0.elf" | sed -n '7,40p'