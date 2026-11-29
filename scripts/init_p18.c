/*
 * 探针18：自带点阵渲染，把过滤后的内核日志直接画进 ABL 留下的 framebuffer。
 *
 * 为什么要自己画：
 *   - fbcon / simpledrm 有时挂不上（连日志都看不到），太脆弱；
 *   - 写 0xb8000000 这条路由 loader 验证过有效，而且 10 秒后仍可更新、不会灭。
 *
 * 版面：8x16 点阵，180 列 x 200 行（1440x3200，stride 5760，ARGB8888）。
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
#define COLS      180		/* 1440 / 8 */
#define ROWS      200		/* 3200 / 16 */

#define KLOG_MAX  (192 * 1024)
#define MOFF_MAX  2048
#define FG 0xffffffffu
#define BG 0xff000000u

static char klog[KLOG_MAX];
static int moff[MOFF_MAX];
static u32 rowbuf[W_PX];

static const char *KW_LOG[] = {
	"rpmh", "regulat", "supply", "supplier", "ldo", "8350", "8450",
	"deferred probe pending", "sync_state", "rcg", "didn't update",
	"probe with driver", "failed", "error", "vreg", "ufs", "clk",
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

/* 在第 row 行写 len 个字符 */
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

static int fmt_int(char *buf, int v);

void _start(void)
{
	s64 fd, total;
	int i, s0, cnt = 0, row = 2, first, shown = 0;
	char num[24];

	slp(25);

	fd = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);

	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX, 0);
	if (total < 0)
		total = 0;
	klog[(int)total] = 0;

	/* 过滤：记下命中行起始偏移（环形，只保留最后 MOFF_MAX 行） */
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

	if (fd < 0)
		for (;;)
			slp(3600);

	fb_puts(fd, 0, "==== THOR P18: filtered dmesg on raw framebuffer ====");

	first = cnt - (ROWS - 4);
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

	/* 最后一行：matched / shown 统计 */
	{
		const char *a = "==== end. matched=";
		const char *b = " shown=";
		int p = 0, q;

		for (q = 0; a[q]; q++)
			num[p++] = a[q];
		p += fmt_int(&num[p], cnt);
		for (q = 0; b[q]; q++)
			num[p++] = b[q];
		p += fmt_int(&num[p], shown);
		fb_putline(fd, ROWS - 1, num, p);
	}

	for (;;)
		slp(3600);
}

/* 把十进制写进 buf，返回长度 */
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