#!/bin/sh
# store-up.sh : bring up USB-NCM + mount PC-side 40G NFSv4 store + FEX RootFS config
# soft mount with timeout so a missing PC/NFS does NOT block boot.
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

# 1) USB-NCM address (init usually already set usb0=192.168.42.2)
ip link set usb0 up 2>/dev/null
ip addr show usb0 2>/dev/null | grep -q '192.168.42.2' || ip addr add 192.168.42.2/24 dev usb0 2>/dev/null
ip route 2>/dev/null | grep -q '192.168.42.1' || ip route add default via 192.168.42.1 dev usb0 2>/dev/null

# 2) mount NFSv4 store (soft, short timeout)
mkdir -p /mnt/store
if mount 2>/dev/null | grep -q ' /mnt/store '; then
	echo "[store-up] /mnt/store already mounted"
else
	mount -t nfs4 -o vers=4.2,addr=192.168.42.1,nolock,soft,timeo=100,retrans=2 \
		192.168.42.1:/ /mnt/store 2>/dev/null \
		&& echo "[store-up] NFS mounted" \
		|| echo "[store-up] WARN: NFS not available (PC/NFS off?) - continuing"
fi

# 3) FEX RootFS config
mkdir -p /root/.fex-emu
[ -f /root/.fex-emu/Config.json ] || printf '%s\n' '{"Config":{"RootFS":"/mnt/store/rootfs64"}}' > /root/.fex-emu/Config.json
echo "[store-up] done. mounts:"; mount 2>/dev/null | grep ' /mnt/store ' || echo "  (no /mnt/store)"
