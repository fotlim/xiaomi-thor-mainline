#!/bin/bash
# E1: 官方合并 DT + "只等 90 秒然后 reboot" 的 stage1 init（完全不碰 kexec）
# 目的：判定 stage1 内核在这个 DT 上到底能不能跑到用户态
#   回 ~45s  => 内核 panic（15s）+ panic=10 + Android 启动
#   回 ~110s => 用户态真的跑了（90s + 重启 + Android 启动）
#   不回     => 内核 hang
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/e1test
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
DT=/mnt/f/thor/work/dts-mainline/dt
DELAY=90

rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp}
cd "$K" || exit 1

echo "=== (1) stage1 init: 忙等 ${DELAY}s 后 reboot(RESTART) ==="
cat > "$W/init.c" <<'EOF'
typedef long s64;
static inline s64 sys3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n; register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b; register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static inline s64 sys4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n; register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b; register s64 x2 asm("x2") = c; register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}
void _start(void)
{
	static long ts[2] = {90, 0};
	static const char msg[] = "\n[E1] stage1 userland alive, rebooting in 90s\n";
	sys3(64, 1, (s64)msg, sizeof(msg) - 1);
	sys3(101, (s64)ts, 0, 0);            /* nanosleep 90s */
	sys4(142, 0xfee1dead, 672274793, 0x01234567, 0);  /* reboot(RESTART) */
	for (;;) sys3(101, (s64)ts, 0, 0);
}
EOF
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -o "$W/root/init" "$W/init.c" || exit 1
chmod +x "$W/root/init"

echo "=== (2) 官方合并 DT + 真内存图 + chosen ==="
cp -f "$DT/merged_vb_01.dtb" "$W/thor-kexec.dtb"
D="$W/thor-kexec.dtb"
fdtput -t x "$D" /memory reg \
  0x0 0x80000000 0x0 0x6a000000 \
  0x0 0xf4600000 0x0 0xba00000 \
  0x8 0x0 0x0 0x37500000 \
  0x9 0x0 0x1 0x80000000 \
  0x8 0x40000000 0x0 0xc000000 \
  0x8 0x37b00000 0x0 0x1e00000 || exit 1
fdtput -t s "$D" /chosen bootargs "console=tty0 loglevel=8 ignore_loglevel panic=10" || exit 1
fdtput -d "$D" /chosen linux,initrd-start 2>/dev/null
fdtput -d "$D" /chosen linux,initrd-end   2>/dev/null
echo "  dtb=$(stat -c%s "$D") bytes"
fdtget -t s "$D" /chosen bootargs

echo "=== (3) 打包 initramfs（只有 /init）==="
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"; gzip -9 -f "$W/ir.cpio"
echo "  initramfs gz = $(stat -c%s "$W/ir.cpio.gz") bytes"

echo "=== (4) 打镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-slim" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=8 ignore_loglevel panic=10" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-e1reboot90.img" || exit 1
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-e1reboot90.img" | tail -4
ls -l "$O/boot/thor-boot-e1reboot90.img"