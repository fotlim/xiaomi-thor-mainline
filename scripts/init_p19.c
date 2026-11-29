/*
 * 探针19：分段色带 + 自带点阵渲染
 *
 * 目的：蓝屏连续出现两次，「内核没起来」还是「/dev/mem 写不进」分不清。
 * 所以按阶段画色带，肉眼一看就知道走到哪：
 *   屏幕顶部 第 0-1 行  红：init 起来了，且 /dev/mem 能写
 *            第 2-3 行  绿：内核日志读到了
 *            第 4-5 行  蓝：日志已渲染完毕
 *
 * 版面：8x16 点阵，180 列 x 200 行；文字从第 7 行开始。
 */
typedef unsigned long u64;
typedef unsigned int u32;
typedef long s64;

#include "font8x16.h"

static inline s64 sc1(s64 n, s64 a)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory");
	return x0;
}
static inline s64 sc2(s64 n, s64 a, s64 b)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory");
	return x0;
}
static inline s64 sc3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static inline s64 sc4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}
static inline s64 sc5(s64 n, s64 a, s64 b, s64 c, s64 d, s64 e)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	register s64 x4 asm("x4") = e;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory");
	return x0;
}

#define SYS_mkdir     34
#define SYS_mount     40
#define SYS_openat    56
#define SYS_lseek     62
#define SYS_write     64
#define SYS_nanosleep 101
#define SYS_syslog    116

#define O_RDWR    2
#define SEEK_SET  0
#define SYSLOG_ACTION_READ_ALL 3

#define FB_ADDR   0xb8000000ULL
#define W_PX      1440
#define STRIDE_B  5760
#define COLS      180
#define ROWS      200
#define TEXT_TOP  7

#define KLOG_MAX  (192 * 1024)
#define MOFF_MAX  2048
#define FG  0xffffffffu
#define BG  0xff000000u
#define RED    0xffff0000u
#define GREEN  0xff00ff00u
#define BLUE   0xff0000ffu

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];
static u32 rowbuf[W_PX];

static const char *KW_LOG[] = {
	"rpmh", "regulat", "supply", "supplier", "ldo", "8350", "8450",
	"deferred probe pending", "sync_state", "rcg", "didn't update",
	"probe with driver", "failed", "error", "vreg", "ufs", "clk",
	"unused clocks", "Disabling unused",
};
#define N_KW_LOG (int)(sizeof(KW_LOG) / sizeof(KW_LOG[0]))

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int lc(int c)
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static int has_kw(const char *line, int len)
{
	int k, i, j;

	for (k = 0; k < N_KW_LOG; k++) {
		const char *w = KW_LOG[k];
		int wl = 0;

		while (w[wl])
			wl++;
		for (i = 0; i + wl <= len; i++) {
			for (j = 0; j < wl; j++)
				if (lc(line[i + j]) != w[j])
					break;
			if (j == wl)
				return 1;
		}
	}
	return 0;
}

/* 把第 r0 行起的 nr 行刷成纯色 */
static void fb_band(s64 fd, int r0, int nr, u32 color)
{
	int r, sy, x;

	for (r = r0; r < r0 + nr && r < ROWS; r++) {
		for (x = 0; x < W_PX; x++)
			rowbuf[x] = color;
		for (sy = 0; sy < FONT_H; sy++) {
			sc3(SYS_lseek, fd, (s64)(FB_ADDR + (u64)(r * FONT_H + sy) * STRIDE_B), SEEK_SET);
			sc3(SYS_write, fd, (s64)rowbuf, (s64)STRIDE_B);
		}
	}
}

static void fb_putline(s64 fd, int row, const char *s, int len)
{
	int sy, c, x;

	if (row < 0 || row >= ROWS)
		return;
	if (len > COLS)
		len = COLS;
	for (sy = 0; sy < FONT_H; sy++) {
		for (x = 0; x < W_PX; x++)
			rowbuf[x] = BG;
		for (c = 0; c < len; c++) {
			int ch = (unsigned char)s[c];
			unsigned char bits;
			int b;

			if (ch < FONT_FIRST || ch > FONT_LAST)
				ch = ' ';
			bits = font8x16[ch - FONT_FIRST][sy];
			for (b = 0; b < 8; b++)
				if (bits & (0x80 >> b))
					rowbuf[c * 8 + b] = FG;
		}
		sc3(SYS_lseek, fd, (s64)(FB_ADDR + (u64)(row * FONT_H + sy) * STRIDE_B), SEEK_SET);
		sc3(SYS_write, fd, (s64)rowbuf, (s64)STRIDE_B);
	}
}

static void fb_puts(s64 fd, int row, const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	fb_putline(fd, row, s, n);
}

static int fmt_int(char *buf, int v)
{
	char t[12];
	int k = 0, i;

	if (v == 0) {
		buf[0] = '0';
		return 1;
	}
	while (v) {
		t[k++] = (char)('0' + v % 10);
		v /= 10;
	}
	for (i = 0; i < k; i++)
		buf[i] = t[k - 1 - i];
	return k;
}

void _start(void)
{
	s64 fd, total;
	int i, s0, cnt = 0, row = TEXT_TOP, first, shown = 0;

	/* ① 挂 devtmpfs —— initramfs 场景下内核不会自动挂，不挂就没有 /dev/mem */
	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);

	/* ② 清屏 + 红色带：证明 init 起来了、/dev/mem 写得进去 */
	fd = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	if (fd < 0)
		for (;;)
			slp(3600);

	fb_band(fd, 0, ROWS, BG);

	fb_band(fd, 0, 2, RED);

	/* ② 读日志，绿带 */
	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;
	fb_band(fd, 2, 2, total > 0 ? GREEN : RED);

	/* ③ 等内核把最后那批消息打完，再重新读一遍 */
	slp(23);
	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;

	s0 = 0;
	for (i = 0; i < (int)total; i++) {
		if (klog[i] != '\n')
			continue;
		if (has_kw(&klog[s0], i - s0)) {
			moff[cnt % MOFF_MAX] = s0;
			cnt++;
		}
		s0 = i + 1;
	}

	fb_putline(fd, 6, "==== THOR P19: raw-framebuffer dmesg ====", 42);

	first = cnt - (ROWS - TEXT_TOP - 2);
	if (first < 0)
		first = 0;
	for (i = first; i < cnt && row < ROWS - 1; i++) {
		int k = moff[i % MOFF_MAX];
		int e = k;

		while (e < (int)total && klog[e] != '\n')
			e++;
		fb_putline(fd, row, &klog[k], e - k);
		row++;
		shown++;
	}

	{
		char tail[80];
		int p = 0, q;
		const char *a = "==== end matched=";
		const char *b = " shown=";

		for (q = 0; a[q] && p < 70; q++)
			tail[p++] = a[q];
		p += fmt_int(&tail[p], cnt);
		for (q = 0; b[q] && p < 70; q++)
			tail[p++] = b[q];
		p += fmt_int(&tail[p], shown);
		fb_putline(fd, ROWS - 1, tail, p);
	}

	/* ④ 蓝带：渲染完成 */
	fb_band(fd, 4, 2, BLUE);

	for (;;)
		slp(3600);
}