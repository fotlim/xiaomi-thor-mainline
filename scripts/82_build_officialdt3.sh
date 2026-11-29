#!/bin/bash
# 对照 v4：用 fdtput 直接改官方包合并 DT（加真实 memory 图 + chosen 的 bootargs/initrd）
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/vdtest4
S=/mnt/f/thor/work/dts-mainline/scripts
O=/mnt/f/thor/work/dts-mainline/out
DT=/mnt/f/thor/work/dts-mainline/dt
INITRD_ADDR=0xa610000000
rm -rf "$W"; mkdir -p "$W/root"/{proc,sys,dev,tmp} "$W/s2"
cd "$K" || exit 1

echo "=== ① 第二级 init（5 秒自重启）==="
cat > "$W/s2init.c" <<'EOF'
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
	static long ts[2] = {5, 0};
	static const char msg[] = "\n[stage2-fdtput] alive, rebooting in 5s\n";
	sys3(64, 1, (s64)msg, sizeof(msg) - 1);
	sys3(101, (s64)ts, 0, 0);
	sys4(142, 0xfee1dead, 672274793, 0x01234567, 0);
	for (;;) sys3(101, (s64)ts, 0, 0);
}
EOF
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -o "$W/s2/init" "$W/s2init.c" || exit 1
chmod +x "$W/s2/init"
python3 "$S/mkcpio.py" "$W/s2" "$W/s2.cpio"; gzip -9 -f "$W/s2.cpio"
S2SZ=$(stat -c%s "$W/s2.cpio.gz")

echo "=== ② 改 DT（fdtput 直接操作二进制）==="
cp -f "$DT/merged_vb_01.dtb" "$W/root/thor-kexec.dtb"
D="$W/root/thor-kexec.dtb"
# 真实内存图（12 个 cell）
fdtput -t x "$D" /memory reg \
  0x0 0x80000000 0x0 0x6a000000 \
  0x0 0xf4600000 0x0 0xba00000 \
  0x8 0x0 0x0 0x37500000 \
  0x9 0x0 0x1 0x80000000 \
  0x8 0x40000000 0x0 0xc000000 \
  0x8 0x37b00000 0x0 0x1e00000 || exit 1
fdtput -t s "$D" /chosen bootargs "console=tty0 loglevel=7 ignore_loglevel panic=10" || exit 1
fdtput -d "$D" /chosen linux,initrd-start 2>/dev/null
fdtput -d "$D" /chosen linux,initrd-end 2>/dev/null
fdtput -t x "$D" /chosen linux,initrd-start 0xa6 0x10000000 || exit 1
fdtput -t x "$D" /chosen linux,initrd-end 0xa6 0x$(printf '%x' $(( INITRD_ADDR + S2SZ ))) || exit 1
echo "  dtb size=$(stat -c%s "$D")"
echo "--- 回读 ---"
fdtget -t x "$D" /memory reg
fdtget -t s "$D" /chosen bootargs
fdtget -t x "$D" /chosen linux,initrd-start
fdtget -t x "$D" /chosen linux,initrd-end

echo "=== ③ 组装 ==="
aarch64-linux-gnu-gcc -nostdlib -static -O2 -fno-stack-protector -I "$S" \
    -DINITRD_ADDR_UL=0xa610000000UL -DINITRD_MAX=0x2000000UL \
    -o "$W/root/init" "$S/54_init_kexec_bare.c" "$S/puff.c" "$S/puff_stubs.c" || exit 1
cp -f "$O/boot/Image-slim" "$W/root/Image"
cp -f "$W/s2.cpio.gz" "$W/root/stage2.cpio.gz"
chmod +x "$W/root/init"
python3 "$S/mkcpio.py" "$W/root" "$W/ir.cpio"; gzip -9 -f "$W/ir.cpio"
echo "  stage1 initramfs gz: $(stat -c%s "$W/ir.cpio.gz")"

echo "=== ④ 打镜像 ==="
python3 "$S/bootimg_pack.py" --kernel "$O/boot/Image-slim" --ramdisk "$W/ir.cpio.gz" \
  --cmdline "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH" \
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-officialdt3.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-officialdt3.img" | tail -3