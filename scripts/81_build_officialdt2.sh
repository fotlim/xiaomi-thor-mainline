#!/bin/bash
# 对照实验 v3：官方包 DT + 真实 /memory 图 + 改好的 /chosen
set -o pipefail
K=/home/builder/thor-mainline/linux
W=/home/builder/thor-mainline/vdtest3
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
	static const char msg[] = "\n[stage2-officialDT-mem] alive, rebooting in 5s\n";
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

echo "=== ② 官方 DT + 真实 memory + chosen ==="
I_HI=$(printf '%x' $(( (INITRD_ADDR >> 32) & 0xffffffff ))); I_LO=$(printf '%x' $(( INITRD_ADDR & 0xffffffff )))
E_HI=$(printf '%x' $(( ((INITRD_ADDR + S2SZ) >> 32) & 0xffffffff ))); E_LO=$(printf '%x' $(( (INITRD_ADDR + S2SZ) & 0xffffffff )))
python3 "$S/80_patch_official_dt.py" "$DT/merged_vb_01.dts" "$W/patched.dts" \
    "$I_HI" "$I_LO" "$E_HI" "$E_LO" "console=tty0 loglevel=7 ignore_loglevel panic=10" || exit 1
build/scripts/dtc/dtc -I dts -O dtb -o "$W/root/thor-kexec.dtb" "$W/patched.dts" 2>"$W/dtc.err"
echo "  dtc exit=$? size=$(stat -c%s "$W/root/thor-kexec.dtb" 2>/dev/null)"
build/scripts/dtc/dtc -I dtb -O dts "$W/root/thor-kexec.dtb" 2>/dev/null | grep -A2 'memory {' | head -8
build/scripts/dtc/dtc -I dtb -O dts "$W/root/thor-kexec.dtb" 2>/dev/null | grep -E 'linux,initrd' | head -3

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
  --header-version 4 --page-size 4096 --output "$O/boot/thor-boot-officialdt2.img"
python3 "$S/verify_bootimg.py" "$O/boot/thor-boot-officialdt2.img" | tail -3