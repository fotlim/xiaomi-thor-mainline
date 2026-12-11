#!/bin/sh
# store-up.sh : USB-NCM + NFSv4 store + FEX RootFS config + binfmt_misc + devtmpfs fixups
#   (idempotent, soft-timeout; RAM-boot loses kernel state each boot, so re-run every boot)
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin

# 1) USB-NCM address
ip link set usb0 up 2>/dev/null
ip addr show usb0 2>/dev/null | grep -q '192.168.42.2' || ip addr add 192.168.42.2/24 dev usb0 2>/dev/null
ip route 2>/dev/null | grep -q '192.168.42.1' || ip route add default via 192.168.42.1 dev usb0 2>/dev/null

# 2) NFSv4 store (soft, short timeout so PC/NFS off won't block boot)
mkdir -p /mnt/store
if mount 2>/dev/null | grep -q ' /mnt/store '; then
  echo "[store-up] /mnt/store already mounted"
else
  mount -t nfs4 -o vers=4.2,addr=192.168.42.1,nolock,soft,timeo=100,retrans=2 \
    192.168.42.1:/ /mnt/store 2>/dev/null && echo "[store-up] NFS mounted" \
    || echo "[store-up] WARN: NFS unavailable (PC/NFS off?)"
fi

# 3) FEX RootFS config (guest x86_64 Ubuntu 24.04)
mkdir -p /root/.fex-emu
printf '%s\n' '{"Config":{"RootFS":"/mnt/store/ubuntu24"}}' > /root/.fex-emu/Config.json

# 4) binfmt_misc: x86_64/i386 -> FEX (idempotent; RAM-boot loses it each boot)
mount 2>/dev/null | grep -q binfmt_misc || mount -t binfmt_misc none /proc/sys/fs/binfmt_misc 2>/dev/null
if [ -e /proc/sys/fs/binfmt_misc/register ]; then
  [ -e /proc/sys/fs/binfmt_misc/fex-x86_64 ] || echo ':fex-x86_64:M::\x7fELF\x02\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\x3e\x00:\xff\xff\xff\xff\xff\xfe\xfe\xff\xff\xff\xff\xff\xff\xff\xff\xff\xfe\xff\xff\xff:/usr/bin/FEX:POC' > /proc/sys/fs/binfmt_misc/register 2>/dev/null
  [ -e /proc/sys/fs/binfmt_misc/fex-i386 ] || echo ':fex-i386:M::\x7fELF\x01\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\x03\x00:\xff\xff\xff\xff\xff\xfe\xfe\xff\xff\xff\xff\xff\xff\xff\xff\xff\xfe\xff\xff\xff:/usr/bin/FEX:POC' > /proc/sys/fs/binfmt_misc/register 2>/dev/null
fi
[ -e /proc/sys/fs/binfmt_misc/fex-x86_64 ] && echo "[store-up] binfmt fex-x86_64 ok" || echo "[store-up] WARN binfmt not registered"

# 5) render node access for non-root
chmod 666 /dev/dri/renderD128 2>/dev/null; chmod 666 /dev/dri/card1 2>/dev/null

# 6) devtmpfs fixups (极简 init 不建 /dev/fd、/dev/std*、/dev/pts、/dev/shm)
#    steam-runtime setup.sh 用 bash 进程替换需 /dev/fd；steamwebhelper/CEF 需 POSIX shm
ln -sfn /proc/self/fd /dev/fd
ln -sfn /proc/self/fd/0 /dev/stdin
ln -sfn /proc/self/fd/1 /dev/stdout
ln -sfn /proc/self/fd/2 /dev/stderr
mkdir -p /dev/pts /dev/shm
mountpoint -q /dev/pts 2>/dev/null || mount -t devpts devpts /dev/pts
mountpoint -q /dev/shm 2>/dev/null || mount -t tmpfs -o mode=1777 tmpfs /dev/shm

echo "[store-up] done"; mount 2>/dev/null | grep ' /mnt/store ' || echo "  (no /mnt/store)"