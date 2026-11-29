// 裸机（无 libc）init：屏幕上看一眼 + 20 秒后自动重启（省得手动长按电源）
// 编译：aarch64-linux-gnu-gcc -nostdlib -static -O2 -o init init.c

typedef long s64;

static inline s64 sys4(s64 n, s64 a, s64 b, s64 c, s64 d)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	asm volatile("svc #0"
		     : "+r"(x0)
		     : "r"(x8), "r"(x1), "r"(x2), "r"(x3)
		     : "memory");
	return x0;
}

static inline s64 sys3(s64 n, s64 a, s64 b, s64 c)
{
	return sys4(n, a, b, c, 0);
}

static inline s64 sys1(s64 n, s64 a)
{
	return sys4(n, a, 0, 0, 0);
}

#define SYS_write 64
#define SYS_openat 56
#define SYS_read 63
#define SYS_close 57
#define SYS_nanosleep 101
#define SYS_reboot 142

#define LINUX_REBOOT_MAGIC1 0xfee1dead
#define LINUX_REBOOT_MAGIC2 672274793
#define LINUX_REBOOT_CMD_RESTART 0x01234567

static long slen(const char *s)
{
	long n = 0;
	while (s[n])
		n++;
	return n;
}

static void out(const char *s)
{
	sys3(SYS_write, 1, (s64)s, slen(s));
}

static void outn(const char *s, long n)
{
	sys3(SYS_write, 1, (s64)s, n);
}

static void show_file(const char *path, const char *label)
{
	char buf[512];
	long fd;
	int i;

	out(label);
	fd = sys3(SYS_openat, -100, (s64)path, 0);
	if (fd < 0) {
		out("  <cannot open>\n");
		return;
	}
	for (i = 0; i < 4; i++) {
		long n = sys3(SYS_read, fd, (s64)buf, sizeof(buf) - 1);
		if (n <= 0)
			break;
		buf[n] = 0;
		outn(buf, n);
	}
	out("\n");
	sys1(SYS_close, fd);
}

static void sleep_ms(long ms)
{
	/* struct timespec { s64 tv_sec; s64 tv_nsec; } */
	static long ts[2];
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000;
	sys3(SYS_nanosleep, (s64)ts, 0, 0);
}

void _start(void)
{
	out("\n");
	out("==================================================\n");
	out("  mainline Linux on Xiaomi 12S Ultra (thor)\n");
	out("  initramfs took over -> the kernel really runs\n");
	out("==================================================\n");

	show_file("/proc/device-tree/model", "[dtb model ] ");
	show_file("/proc/version", "[kernel    ] ");
	show_file("/proc/cmdline", "[cmdline   ] ");
	show_file("/proc/meminfo", "[meminfo   ] ");

	out("\n[auto] rebooting in 20 s (this is intentional)\n");
	sleep_ms(20000);

	out("[auto] rebooting now\n");
	sys4(SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
	     LINUX_REBOOT_CMD_RESTART, 0);

	for (;;)
		sleep_ms(1000);
}