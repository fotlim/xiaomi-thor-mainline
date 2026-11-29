/*
 * thor 裸机 stage0 加载器
 *
 * 关键能力：
 *   - 从 ABL 给的 ROM DTB 里读 /psci/method，选对 PSCI conduit（smc / hvc）
 *   - 用 PSCI CPU_ON 启动一个"秒表看门狗"核：N 秒后无条件 SYSTEM_RESET
 *     → 内核无论卡死在哪儿，都会自己重启，不用再按电源键
 *   - 把内嵌的主线 Image / 我们自己的 DTB 拷到安全内存，按 arm64 协议交棒
 *
 * 档位（-DACT=n）：
 *   0 = 只做 PSCI SYSTEM_RESET（验证 conduit）
 *   1 = 读 conduit 并把结果编码成"复位次数"（0 次=smc，1 次=hvc，2 次=失败）→ 不可观测，仅调试
 *   6 = 只验证 conduit + SYSTEM_RESET
 *   7 = 完整：CPU_ON 看门狗 → 拷贝 → 跳内核（交我们的 DTB）
 *   8 = 同 7，但交回 ABL 原来的 ROM DTB（对照）
 *   9 = 显示链路探针：绿 → 等 10 秒 → 蓝 → 停机（不跳内核）
 *       用来判断 ABL 留下的 framebuffer 是否还能更新：
 *         变蓝 = 显示链路活着；一直绿 = 冻结（需要 DSI 刷新）；黑 = 面板灭
 *  10 = 从固定物理地址读回上次留下的日志并画成点阵条形码（读回通道）
 */

typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned char u8;

extern char __img_start[], __img_end[], __dtb_start[], __dtb_end[];
extern char __initrd_start[], __initrd_end[];
extern u64 boot_dtb;

#define IMG_DST 0xD0000000UL
#define DTB_DST 0xD4000000UL
/*
 * initrd 必须放在内核镜像**之外**！
 * 以前是 0xD2000000，而 Image 有 46.9 MB（0xD0000000 + 0x2CC2000），
 * 于是 initrd 那 1~3 KiB 正好写进内核镜像 +32 MiB 处，
 * 把内核数据打出一个洞 —— initrd 大小一变，"洞"的尾部就变，
 * 表现就是"某些探针的 init 一行都不写就卡到看门狗"。
 * 0xD8000000 = 内核起点 +128 MiB，仍在可用内存 0x80000000..0xEA000000 内。
 */
#define INITRD_DST 0xD8000000UL

#define FB_ADDR  0xb8000000UL
#define FB_SIZE  0x02b00000UL
#define FB_COLOR  0xff00ff00UL
#define FB_COLOR2 0xff0000ffUL

/*
 * ACT 7/8 阶段色带（A8R8G8B8）：
 *   红   刚进 loader，马上要拷载荷
 *   绿   载荷（内核 + DTB + initrd）已拷完并刷 cache
 *   黄   看门狗核已 CPU_ON 成功
 *   蓝   即将跳内核（停留在此色说明内核已接管或早期就挂了）
 * 人眼一眼就能看出到底卡在哪一步。
 */
#define FB_STAGE1 0xffff0000UL	/* red    */
#define FB_STAGE2 0xff00ff00UL	/* green  */
#define FB_STAGE3 0xffffff00UL	/* yellow */
#define FB_STAGE4 0xff0000ffUL	/* blue   */

#define PSCI_SYSTEM_RESET  0x84000009UL
#define PSCI_SYSTEM_RESET2 0xC4000009UL
#define PSCI_CPU_ON        0xC4000003UL

#ifndef ACT
#define ACT 7
#endif

/* 看门狗超时秒数；1 = smc, 2 = hvc（conduit 由 DTB 的 /psci/method 决定） */
#ifndef WD_SECONDS
#define WD_SECONDS 45
#endif

static volatile u8 psci_conduit = 1;
static volatile u64 wd_seconds = WD_SECONDS;

/* ---------- 极简 FDT 解析：只找 /psci/method ---------- */
static u32 be32r(u64 a)
{
	u32 v = *(volatile u32 *)a;

	return ((v >> 24) & 0xff) | ((v >> 8) & 0xff00) |
	       ((v << 8) & 0xff0000) | ((v << 24) & 0xff000000);
}

static int st_eq(const char *a, const char *b)
{
	while (*a && *a == *b) { a++; b++; }
	return *a == *b;
}

static int find_psci_method(u64 dtb)
{
	u32 total, off_s, off_str;
	u64 p;
	int depth = 0, in_psci = 0;

	if (!dtb || be32r(dtb) != 0xd00dfeed)
		return 0;
	total = be32r(dtb + 4);
	off_s = be32r(dtb + 8);
	off_str = be32r(dtb + 12);
	if (!total || total > 0x200000 || off_s >= total)
		return 0;

	p = dtb + off_s;
	while (p < dtb + total) {
		u32 tok = be32r(p);

		p += 4;
		if (tok == 1) {			/* BEGIN_NODE */
			const char *nm = (const char *)p;
			int len = 0;

			while (nm[len])
				len++;
			depth++;
			if (depth == 1 && st_eq(nm, "psci"))
				in_psci = depth;
			p += (len + 1 + 3) & ~3;
		} else if (tok == 2) {		/* END_NODE */
			if (in_psci == depth)
				in_psci = 0;
			depth--;
		} else if (tok == 3) {		/* PROP */
			u32 len = be32r(p), nameoff = be32r(p + 4);
			const char *vn = (const char *)(dtb + off_str + nameoff);
			const char *val = (const char *)(p + 8);

			if (in_psci && st_eq(vn, "method") && len >= 1) {
				if (val[0] == 's')
					return 1;
				if (val[0] == 'h')
					return 2;
			}
			p += 8 + ((len + 3) & ~3);
		} else if (tok == 4) {		/* NOP */
			continue;
		} else if (tok == 9) {		/* END */
			break;
		} else {
			break;
		}
	}
	return 0;
}

/* ---------- PSCI 调用（按 conduit 选 hvc / smc） ---------- */
static u64 psci_call(u64 fn, u64 a1, u64 a2, u64 a3)
{
	register u64 x0 asm("x0") = fn;
	register u64 x1 asm("x1") = a1;
	register u64 x2 asm("x2") = a2;
	register u64 x3 asm("x3") = a3;

	if (psci_conduit == 2)
		asm volatile("hvc #0" : "+r"(x0) : "r"(x1), "r"(x2), "r"(x3) : "memory");
	else
		asm volatile("smc #0" : "+r"(x0) : "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}

static void psci_reset(void)
{
	psci_call(PSCI_SYSTEM_RESET, 0, 0, 0);
	psci_call(PSCI_SYSTEM_RESET2, 1, 0, 0);
	for (;;)
		asm volatile("wfi");
}

/* ---------- 看门狗核：CNTPCT 数秒，到点就 SYSTEM_RESET ---------- */
/*
 * 在另一个核上运行，没有栈、没有 C 运行时，所以整段用汇编。
 * psci_conduit 为 2 走 hvc，否则走 smc。
 */
__asm__(
".section .text.wd, \"ax\"\n"
".balign 8\n"
".globl wd_entry\n"
"wd_entry:\n"
"	mrs	x1, cntfrq_el0\n"
"	adrp	x5, wd_seconds\n"
"	add	x5, x5, :lo12:wd_seconds\n"
"	ldr	x2, [x5]\n"
"	mul	x1, x1, x2\n"
"	mrs	x3, cntpct_el0\n"
"	add	x1, x1, x3\n"
"1:	mrs	x3, cntpct_el0\n"
"	cmp	x3, x1\n"
"	b.lo	1b\n"
"	adrp	x4, psci_conduit\n"
"	add	x4, x4, :lo12:psci_conduit\n"
"	ldrb	w4, [x4]\n"
"	cmp	w4, #2\n"
"	b.eq	3f\n"
"	mov	x0, #0x9\n"
"	movk	x0, #0x8400, lsl #16\n"
"	smc	#0\n"
"	b	2f\n"
"3:	mov	x0, #0x9\n"
"	movk	x0, #0x8400, lsl #16\n"
"	hvc	#0\n"
"2:	wfi\n"
"	b	2b\n"
);

void wd_entry(void);

/* ---------- 在引导核上按 CNTPCT 空转 N 秒 ---------- */
static void spin_seconds(u64 sec)
{
	u64 freq, target, now;

	asm volatile("mrs %0, cntfrq_el0" : "=r"(freq));
	asm volatile("mrs %0, cntpct_el0" : "=r"(target));
	target += freq * sec;
	for (;;) {
		asm volatile("mrs %0, cntpct_el0" : "=r"(now));
		if (now >= target)
			break;
	}
}

/* ---------- 内存拷贝 / 缓存 ---------- */
static void copy_16(u64 dst, u64 src, u64 len)
{
	while (len) {
		*(volatile u64 *)dst = *(volatile u64 *)src;
		*(volatile u64 *)(dst + 8) = *(volatile u64 *)(src + 8);
		dst += 16;
		src += 16;
		len -= 16;
	}
}

static void flush_dc(u64 start, u64 end)
{
	u64 a;

	for (a = start; a < end; a += 64)
		asm volatile("dc civac, %0" : : "r"(a) : "memory");
	asm volatile("dsb sy" : : : "memory");
}

static void fb_paint(u64 color)
{
	u64 a;

	for (a = FB_ADDR; a < FB_ADDR + FB_SIZE; a += 16) {
		*(volatile u64 *)a = color;
		*(volatile u64 *)(a + 8) = color;
	}
	flush_dc(FB_ADDR, FB_ADDR + FB_SIZE);
}

static void payload_copy(void)
{
	u64 ilen = (u64)__img_end - (u64)__img_start;
	u64 dlen = (u64)__dtb_end - (u64)__dtb_start;
	u64 rlen = (u64)__initrd_end - (u64)__initrd_start;

	ilen = (ilen + 15) & ~15UL;
	dlen = (dlen + 15) & ~15UL;
	rlen = (rlen + 15) & ~15UL;
	copy_16(IMG_DST, (u64)__img_start, ilen);
	copy_16(DTB_DST, (u64)__dtb_start, dlen);
	flush_dc(IMG_DST, IMG_DST + ilen);
	flush_dc(DTB_DST, DTB_DST + dlen);
	if (rlen) {
		copy_16(INITRD_DST, (u64)__initrd_start, rlen);
		flush_dc(INITRD_DST, INITRD_DST + rlen);
	}
}

static void jump_to_kernel(u64 dtb)
{
	asm volatile(
		"mov x4, %0\n\t"
		"mov x0, %1\n\t"
		"mov x1, xzr\n\t"
		"mov x2, xzr\n\t"
		"mov x3, xzr\n\t"
		"ic iallu\n\t"
		"dsb sy\n\t"
		"isb\n\t"
		"br x4"
		: : "r"(IMG_DST), "r"(dtb) : "x0", "x1", "x2", "x3", "x4", "memory");
}

/* 启动看门狗核；返回 0 表示成功 */
static int arm_watchdog(void)
{
	#ifndef WD_MPIDR0
#define WD_MPIDR0 0x100UL
#define WD_MPIDR1 0x200UL
#define WD_MPIDR2 0x300UL
#define WD_MPIDR3 0x600UL
#endif
	u64 mpidrs[4] = { WD_MPIDR0, WD_MPIDR1, WD_MPIDR2, WD_MPIDR3 };
	int i;

	for (i = 0; i < 4; i++) {
		u64 r = psci_call(PSCI_CPU_ON, mpidrs[i], (u64)wd_entry, 0);

		/* PSCI 成功返回 0；-1 参数错、-2 不支持、-4 已在线等 */
		if (r == 0)
			return 0;
	}
	return -1;
}

void loader_main(void)
{
	psci_conduit = (u8)find_psci_method(boot_dtb);
	if (psci_conduit == 0)
		psci_conduit = 1;

#if ACT == 0 || ACT == 6
	psci_reset();
#endif

#if ACT == 9
	/*
	 * 显示链路探针：先涂绿，等 10 秒再涂蓝，然后停机不跳内核。
	 * 这样人的眼睛就能区分三种情况：
	 *   10 秒后变蓝 → framebuffer 随时可更新，显示链路完全活着
	 *   一直绿     → 显示链路冻结（后续写入不可见），面板本身没坏
	 *   变黑       → 面板/背光自己灭了
	 */
	fb_paint(FB_COLOR);
	spin_seconds(10);
	fb_paint(FB_COLOR2);
#endif

#if ACT == 7 || ACT == 8
	fb_paint(FB_STAGE1);
	payload_copy();
	fb_paint(FB_STAGE2);
#ifndef NOWD
	/* -DNOWD: 不占第二个核。用于验证"EL1 空转核是不是随机冻死的元凶"。
	 * 代价：内核挂死时不会自己重启，只能长按电源键。 */
	arm_watchdog();
#endif
	fb_paint(FB_STAGE3);
	fb_paint(FB_STAGE4);
#if ACT == 7
	jump_to_kernel(DTB_DST);
#else
	jump_to_kernel(boot_dtb);
#endif
#endif

	for (;;)
		asm volatile("wfi");
}