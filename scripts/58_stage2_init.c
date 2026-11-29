// 第二级内核的 init：打印横幅 → 停 45 秒 → 自动重启（用"多久回来"来判断第二级是否真的跑起来了）
typedef long s64;

static inline s64 sys3(s64 n, s64 a, s64 b, s64 c)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
	return x0;
}
static inline s64 sys4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
	return x0;
}

#define SYS_write 64
#define SYS_openat 56
#define SYS_read 63
#define SYS_close 57
#define SYS_nanosleep 101
#define SYS_reboot 142

static long slen(const char *s) { long n = 0; while (s[n]) n++; return n; }
static void out(const char *s) { sys3(SYS_write, 1, (s64)s, slen(s)); }
static void outn(const char *s, long n) { sys3(SYS_write, 1, (s64)s, n); }

static void sleep_s(long sec)
{
	static long ts[2];
	ts[0] = sec;
	ts[1] = 0;
	sys3(SYS_nanosleep, (s64)ts, 0, 0);
}

static void show(const char *label, const char *path)
{
	char buf[512];
	s64 fd = sys3(SYS_openat, -100, (s64)path, 0);
	s64 n;
	long i;

	out(label);
	if (fd < 0) {
		out("<open failed>\n");
		return;
	}
	n = sys3(SYS_read, fd, (s64)buf, sizeof(buf) - 1);
	sys3(SYS_close, fd, 0, 0);
	if (n <= 0) {
		out("<empty>\n");
		return;
	}
	buf[n] = 0;
	for (i = 0; i < n; i++)
		if (buf[i] == '\n')
			buf[i] = ' ';
	outn(buf, n);
	out("\n");
}

void _start(void)
{
	out("\n\n");
	out("##################################################\n");
	out("#  STAGE 2 : mainline Linux on OUR OWN DEVICE TREE #\n");
	out("##################################################\n");
	show("[model   ] ", "/proc/device-tree/model");
	show("[compat  ] ", "/proc/device-tree/compatible");
	show("[version ] ", "/proc/version");
	out("[stage2  ] 30 s 后自动重启（回到 Android）\n");
	sleep_s(30);
	out("[stage2  ] rebooting now\n");
	sys4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567 /* RESTART */, 0);
	for (;;)
		sleep_s(3600);
}