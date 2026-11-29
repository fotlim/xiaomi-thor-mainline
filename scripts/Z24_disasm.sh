#!/bin/bash
cd /home/builder/thor-mainline/linux/build || exit 1
SYM=$(aarch64-linux-gnu-nm vmlinux | awk '/ ufshcd_init$/{print $1}')
S=$((16#$SYM))
A=$((S + 0x170))
B=$((S + 0x220))
aarch64-linux-gnu-objdump -d --start-address=$A --stop-address=$B vmlinux | sed -n '5,60p'