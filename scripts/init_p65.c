/*
 * Probe 65: self-rendered log screen (reliable channel)
 *
 *  - Never writes to the console (no fd 1 output).
 *  - Uses /dev/fb0 instead of /dev/mem: /dev/mem maps normal RAM as
 *    write-back (cached), so writes stay in the CPU cache and the display
 *    controller never sees them (verified: painting red still shows blue).
 *    /dev/fb0 is simpledrm's write-combining mapping, so writes are visible.
 *  - Reads /sys/class/graphics/fb0/{stride,virtual_size} for the real geometry,
 *    then lays out text as an 8x16 bitmap.
 *  - Does not panic; halts and lets the 30 min watchdog reset.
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

#define O_RDONLY 0
#define O_RDWR   2
#define SEEK_SET 0
#define SYSLOG_ACTION_READ_ALL 3

#define FB_ADDR  0xb8000000ULL
#define MAXW     3840
#define MAXROWS  2000

#define KLOG_MAX (192 * 1024)
#define MOFF_MAX 1024

static char klog[KLOG_MAX];
static char small[512];
static int moff[MOFF_MAX];
static u32 rowbuf[MAXW];

static int fb_w, fb_h, fb_stride;
static u64 fb_base;
static s64 fb_fd;

static const char *KW_LOG[] = {
	"1d84000", "1d80000", "ufs", "scsi", "sd 0", "sda", "block",
	"deferred", "failed", "error", "tlmm", "pinctrl", "serial",
	"usb", "dwc3", "smmu", "gcc", "clk", "rcg", "rpmh", "regulat",
	"ramoops", "pstore",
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

static s64 rd(const char *path)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_read, fd, (s64)small, 500);
	sc1(SYS_close, fd);
	if (n > 0)
		small[n] = 0;
	return n;
}

static int atoi_(const char *s, int *out)
{
	int v = 0, got = 0;

	while (*s) {
		if (*s >= '0' && *s <= '9') {
			v = v * 10 + (*s - '0');
			got = 1;
		} else if (got) {
			break;
		}
		s++;
	}
	*out = v;
	return got;
}

/* 画一行（cols = fb_w/8） */
static void draw_line(int r, const char *s, int len)
{
	int cols = fb_w / FONT_W;
	int sy, c, x;

	if (r < 0 || r >= fb_h / FONT_H)
		return;
	if (len > cols)
		len = cols;
	for (sy = 0; sy < FONT_H; sy++) {
		for (x = 0; x < fb_w; x++)
			rowbuf[x] = 0xff000000u;
		for (c = 0; c < len; c++) {
			int ch = (unsigned char)s[c];
			unsigned char bits;
			int b, base = c * FONT_W;

			if (ch < FONT_FIRST || ch > FONT_LAST)
				ch = ' ';
			bits = font8x16[ch - FONT_FIRST][sy];
			for (b = 0; b < 8; b++)
				if (bits & (0x80 >> b))
					rowbuf[base + b] = 0xffffffffu;
		}
		sc3(SYS_lseek, fb_fd, (s64)(fb_base + (u64)(r * FONT_H + sy) * fb_stride), SEEK_SET);
		sc3(SYS_write, fb_fd, (s64)rowbuf, (s64)fb_stride);
	}
}

static void puts_row(int *r, const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	draw_line(*r, s, n);
	(*r)++;
}

static void num_row(int *r, const char *label, s64 v)
{
	char buf[128];
	int p = 0, q;
	char tmp[24];
	int neg = 0;

	while (label[p] && p < 100) {
		buf[p] = label[p];
		p++;
	}
	if (v < 0) {
		neg = 1;
		v = -v;
	}
	q = 0;
	if (v == 0) {
		tmp[q++] = '0';
	} else {
		while (v) {
			tmp[q++] = (char)('0' + (int)(v % 10));
			v /= 10;
		}
	}
	if (neg)
		buf[p++] = '-';
	while (q) {
		buf[p++] = tmp[--q];
	}
	draw_line(*r, buf, p);
	(*r)++;
}

void _start(void)
{
	s64 total;
	int i, s0, cnt = 0, r = 0, first, t;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	/* 读真实几何 */
	fb_w = 1440;
	fb_h = 3200;
	fb_stride = 1440 * 4;
	if (rd("/sys/class/graphics/fb0/stride") > 0) {
		if (atoi_(small, &t))
			fb_stride = t;
	}
	if (rd("/sys/class/graphics/fb0/virtual_size") > 0) {
		/* 形如 "1440,3200" */
		if (atoi_(small, &t))
			fb_w = t;
		{
			const char *p = small;

			while (*p && *p != ',')
				p++;
			if (*p == ',') {
				p++;
				if (atoi_(p, &t))
					fb_h = t;
			}
		}
	}
	if (fb_w > MAXW)
		fb_w = MAXW;
	if (fb_h > MAXROWS * FONT_H)
		fb_h = MAXROWS * FONT_H;

	fb_fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
	fb_base = 0;
	if (fb_fd < 0) {
		fb_fd = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
		fb_base = FB_ADDR;
	}
	if (fb_fd < 0)
		for (;;)
			slp(3600);

	slp(30);

	puts_row(&r, "==== THOR P65 self-rendered log (no console) ====");
	num_row(&r, "fb_w=", fb_w);
	num_row(&r, "fb_h=", fb_h);
	num_row(&r, "fb_stride=", fb_stride);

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

	num_row(&r, "matched=", cnt);
	puts_row(&r, "--- tail ---");

	first = cnt - (fb_h / FONT_H - r - 2);
	if (first < 0)
		first = 0;
	for (i = first; i < cnt && r < fb_h / FONT_H - 1; i++) {
		int k = moff[i % MOFF_MAX];
		int e = k;

		while (e < (int)total && klog[e] != '\n')
			e++;
		draw_line(r, &klog[k], e - k);
		r++;
	}
	puts_row(&r, "==== end P65 ====");

	for (;;)
		slp(3600);
}