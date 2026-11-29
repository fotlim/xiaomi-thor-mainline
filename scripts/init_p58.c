/*
 * 探针58：绕开控制台，直接把文字画进 framebuffer（8x16 点阵，180 列 x 200 行）
 *
 * 目的：控制台在 UFS 写卡死之后会一起卡，所以改用 /dev/mem 直接写 0xb8000000，
 *      把「ramoops/pstore 到底怎么了」画出来。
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
#define SYS_close     57
#define SYS_lseek     62
#define SYS_read      63
#define SYS_write     64
#define SYS_nanosleep 101
#define SYS_syslog    116
#define SYS_reboot    142

#define O_RDONLY  0
#define O_RDWR    2
#define SEEK_SET  0
#define SYSLOG_ACTION_READ_ALL 3

#define FB_ADDR   0xb8000000ULL
#define W_PX      1440
#define STRIDE_B  5760
#define COLS      180
#define ROWS      200

#define KLOG_MAX  (192 * 1024)
#define FILE_MAX  (200 * 1024)
#define MOFF_MAX  2048
#define FG 0xffffffffu
#define BG 0xff000000u

static char klog[KLOG_MAX];
static char pbuf[FILE_MAX];
static int moff[MOFF_MAX];
static u32 rowbuf[W_PX];
static int row;

static const char *KW_LOG[] = {
	"ramoops", "pstore", "reserved", "memory@a", "invalid", "record",
	"memremap", "reserve", "ufs", "sda", "scsi", "crash",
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

/* ---------- 点阵渲染 ---------- */
static void fb_putline(s64 fd, int r, const char *s, int len)
{
	int sy, c, x;

	if (r < 0 || r >= ROWS)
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
		sc3(SYS_lseek, fd, (s64)(FB_ADDR + (u64)(r * FONT_H + sy) * STRIDE_B), SEEK_SET);
		sc3(SYS_write, fd, (s64)rowbuf, (s64)STRIDE_B);
	}
}

static void puts_(s64 fd, const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	fb_putline(fd, row++, s, n);
}

static void putnum(s64 fd, const char *label, s64 v)
{
	char buf[96];
	int p = 0, k;
	s64 t;
	char digits[24];

	while (label[p] && p < 80) {
		buf[p] = label[p];
		p++;
	}

	{
		char tmp[24];
		int q = 0;
		int neg = 0;

		if (v < 0) {
			neg = 1;
			v = -v;
		}
		if (v == 0) {
			tmp[q++] = '0';
		} else {
			while (v) {
				tmp[q++] = (char)('0' + (int)(v % 10));
				v /= 10;
			}
		}
		if (neg && p < 80)
			buf[p++] = '-';
		for (k = q - 1; k >= 0 && p < 84; k--)
			buf[p++] = tmp[k];
	}
	(void)t;
	(void)digits;
	fb_putline(fd, row++, buf, p);
}

static s64 rd(const char *path)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_read, fd, (s64)pbuf, FILE_MAX - 1);
	sc1(SYS_close, fd);
	return n;
}

void _start(void)
{
	s64 fd, total, m1, m2, m3, nd, nc;
	int i, s0, cnt = 0, first;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	m1 = sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/dbg", 0755);
	m2 = sc5(SYS_mount, (s64)"none", (s64)"/dbg", (s64)"debugfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/fs", 0755);
	sc2(SYS_mkdir, (s64)"/fs/pstore", 0755);
	m3 = sc5(SYS_mount, (s64)"pstore", (s64)"/fs/pstore", (s64)"pstore", 0, 0);

	fd = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	if (fd < 0)
		for (;;)
			slp(3600);

	slp(30);

	row = 0;
	puts_(fd, "=== THOR P58: ramoops / pstore diagnosis (raw fb) ===");
	putnum(fd, "mount sysfs=", m1);
	putnum(fd, "mount debugfs=", m2);
	putnum(fd, "mount pstore=", m3);

	nd = rd("/fs/pstore/dmesg-ramoops-0");
	nc = rd("/fs/pstore/console-ramoops-0");
	putnum(fd, "dmesg-ramoops-0 bytes=", nd);
	putnum(fd, "console-ramoops-0 bytes=", nc);

	puts_(fd, "");
	puts_(fd, "--- dmesg: ramoops/pstore/reserved/memory ---");
	total = sc4(SYS_syslog, SYSLOG_ACTION_READ_ALL, (s64)klog, KLOG_MAX - 1, 0);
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
	first = cnt - (ROWS - row - 4);
	if (first < 0)
		first = 0;
	for (i = first; i < cnt && row < ROWS - 2; i++) {
		int k = moff[i % MOFF_MAX];
		int e = k;

		while (e < (int)total && klog[e] != '\n')
			e++;
		fb_putline(fd, row++, &klog[k], e - k);
	}
	putnum(fd, "matched lines=", cnt);
	puts_(fd, "=== end P58 (screen stays) ===");

	for (;;)
		slp(3600);
}