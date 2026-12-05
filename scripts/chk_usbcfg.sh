#!/bin/bash
C=/var/tmp/kbuild/.config
for s in USB_CONFIGFS USB_CONFIGFS_ACM USB_F_ACM USB_CONFIGFS_RNDIS USB_F_RNDIS \
	USB_CONFIGFS_ECM USB_F_ECM USB_CONFIGFS_NCM USB_F_NCM USB_GADGET; do
	v=$(grep -E "^CONFIG_${s}=" "$C")
	[ -z "$v" ] && v="MISSING"
	printf '%-24s %s\n' "$s" "$v"
done