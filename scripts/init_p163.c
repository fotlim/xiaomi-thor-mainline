/*
 * probe143: 建 ACM gadget（mkdirat 已修正）→ **soft_connect=connect 强制拉高 D+**
 *           （core.c 的 soft_connect 直接调 usb_gadget_connect_locked，绕开 udc->vbus 检查）
 *           → 打开 /dev/ttyGS0 → 简单命令循环（k/d/p/u/n/v/b/h）
 *
 * PC 侧：应当出现 "USB 串行设备 (COMx)"，用 scripts/ZB2_serial.ps1 对话。
 * 看门狗 300 s 兜底。
 */
typedef unsigned long u64;
typedef unsigned int u32;
typedef long s64;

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

#define SYS_mkdirat    34
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_faccessat  48
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define AT_FDCWD (-100)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_NONBLOCK 0x800

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define T_OFF      131072L

static char rep[4096];
static long rl;
static char obuf[512];
static long ts[2];

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void ap(const char *s)
{
	while (*s && rl < 3900)
		rep[rl++] = *s++;
}

static void apln(s64 v)
{
	char b[24];
	int i = 0, j;

	if (v < 0) {
		ap("-");
		v = -v;
	}
	do {
		b[i++] = '0' + (v % 10);
		v /= 10;
	} while (v && i < 20);
	for (j = i - 1; j >= 0; j--)
		if (rl < 3990)
			rep[rl++] = b[j];
}

static void apnl(void)
{
	if (rl < 3990)
		rep[rl++] = '\n';
}

static void flush(void)
{
	s64 fd;
	int i;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0) {
		ap("!! no /dev/sda\n");
		return;
	}
	for (i = 0; i < NSLOT; i++) {
		s64 off = MTD_BASE + (s64)i * SLOT_SIZE + T_OFF;

		if (sc3(SYS_lseek, fd, off, 0) < 0)
			continue;
		sc3(SYS_write, fd, (s64)rep, 4096);
	}
	sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
}

static void step(const char *tag, s64 v)
{
	ap(tag);
	ap(" ret=");
	apln(v);
	apnl();
	flush();
}

static s64 mkdirat(const char *p)
{
	return sc3(SYS_mkdirat, AT_FDCWD, (s64)p, 0755);
}

static s64 wf(const char *path, const char *val)
{
	s64 fd, n, l = 0;

	while (val[l])
		l++;
	fd = sc4(SYS_openat, -100, (s64)path, O_WRONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_write, fd, (s64)val, l);
	sc1(SYS_close, fd);
	return n;
}

static s64 first_entry(const char *path, char *out, int max)
{
	static char db[2048];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	n = sc3(SYS_getdents64, fd, (s64)db, 2048);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -1;
	{
		long off = 0;
		int guard = 0;

		while (off < n && guard++ < 128) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;
			int i = 0;

			if (reclen == 0)
				break;
			if (nm[0] != '.') {
				while (nm[i] && i < max - 1) {
					out[i] = nm[i];
					i++;
				}
				out[i] = 0;
				return 0;
			}
			off += reclen;
		}
	}
	return -1;
}

static s64 gfd = -1;

static void tout(const char *s)
{
	s64 l = 0;

	if (gfd < 0)
		return;
	while (s[l])
		l++;
	sc3(SYS_write, gfd, (s64)s, l);
}

static void tonum(s64 v)
{
	char b[24];
	int i = 0, j;

	if (gfd < 0)
		return;
	if (v < 0) {
		sc3(SYS_write, gfd, (s64)"-", 1);
		v = -v;
	}
	do {
		b[i++] = '0' + (v % 10);
		v /= 10;
	} while (v && i < 20);
	for (j = i - 1; j >= 0; j--)
		sc3(SYS_write, gfd, (s64)&b[j], 1);
}

static void dumpkmsg(void)
{
	static char b[4096];
	s64 fd, n, total = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		tout("(no /dev/kmsg)\r\n");
		return;
	}
	for (;;) {
		n = sc3(SYS_read, fd, (s64)b, 4095);
		if (n <= 0)
			break;
		total += n;
		if (total > 400000) {
			tout("[truncated]\r\n");
			break;
		}
		sc3(SYS_write, gfd, (s64)b, n);
	}
	sc1(SYS_close, fd);
	tout("\r\n[kmsg done]\r\n");
}

static void catfile(const char *p)
{
	static char b[512];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)p, O_RDONLY, 0);
	if (fd < 0) {
		tout("(no ");
		tout(p);
		tout(")\r\n");
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, 511);
	sc1(SYS_close, fd);
	if (n > 0) {
		b[n] = 0;
		tout(b);
	}
	tout("\r\n");
}

void _start(void)
{
	char udc[64];
	char q[180];
	s64 fd, n;
	int tries;

	rl = 0;
	mkdirat("/dev");
	mkdirat("/proc");
	mkdirat("/sys");
	step("M dev", sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	ap("# p143 usb console\n");
	flush();
	step("M proc", sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	step("M sysfs", sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));
	mkdirat("/sys/kernel/config");
	step("M configfs",
	     sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0));

	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (first_entry("/sys/class/udc", udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}
	step("udc", udc[0] ? 0 : -1);
	if (!udc[0])
		goto out;
	ap("udc=");
	ap(udc);
	apnl();
	flush();

	mkdirat("/sys/kernel/config/usb_gadget/g1");
	wf("/sys/kernel/config/usb_gadget/g1/idVendor", "0x1d6b");
	step("idProduct", wf("/sys/kernel/config/usb_gadget/g1/idProduct", "0x0104"));
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings");
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings/0x409");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/manufacturer", "xiaomi");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/product", "thor-mainline");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs/c.1");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/acm.GS0");
	step("symlink", sc3(SYS_symlinkat,
	     (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	     AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0"));
	step("bind UDC", wf("/sys/kernel/config/usb_gadget/g1/UDC", udc));

	/* soft_connect：绕开 udc->vbus，直接拉高 D+ */
	{
		int j = 0, k = 0;

		while ("/sys/class/udc/"[j]) {
			q[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[k] && j < 150)
			q[j++] = udc[k++];
		{
			char *suf = "/soft_connect";
			int m = 0;

			while (suf[m])
				q[j++] = suf[m++];
		}
		q[j] = 0;
	}
	step("soft_connect", wf(q, "connect"));
	slp_ms(1000);

	/* state */
	{
		int j = 0, k = 0;

		while ("/sys/class/udc/"[j]) {
			q[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[k] && j < 150)
			q[j++] = udc[k++];
		{
			char *suf = "/state";
			int m = 0;

			while (suf[m])
				q[j++] = suf[m++];
		}
		q[j] = 0;
	}
	fd = sc4(SYS_openat, -100, (s64)q, O_RDONLY, 0);
	if (fd >= 0) {
		char b[64];

		n = sc3(SYS_read, fd, (s64)b, 63);
		sc1(SYS_close, fd);
		if (n > 0) {
			b[n] = 0;
			ap("state=");
			ap(b);
			apnl();
			flush();
		}
	}

	gfd = -1;
	for (tries = 0; tries < 40; tries++) {
		gfd = sc4(SYS_openat, -100, (s64)"/dev/ttyGS0", O_RDWR | O_NONBLOCK, 0);
		if (gfd >= 0)
			break;
		slp_ms(500);
	}
	step("open GS", gfd);
	if (gfd < 0)
		goto out;

	tout("\r\n=== THOR mainline usb console ===\r\n");
	tout("udc=");
	tout(udc);
	tout("\r\nh=help\r\n");

	for (;;) {
		n = sc3(SYS_read, gfd, (s64)obuf, 64);
		if (n > 0) {
			int i;

			for (i = 0; i < n; i++) {
				char c = obuf[i];

				if (c == '\r' || c == '\n' || c == ' ')
					continue;
				if (c == 'h') {
					tout("\r\nk=kmsg d=/dev p=platdrv u=udc n=net v=version s=state b=reboot\r\n");
				} else if (c == 'k') {
					dumpkmsg();
				} else if (c == 'v') {
					catfile("/proc/version");
					catfile("/proc/uptime");
					catfile("/proc/cmdline");
				} else if (c == 's') {
					{
						int j = 0, k = 0;

						while ("/sys/class/udc/"[j]) {
							q[j] = "/sys/class/udc/"[j];
							j++;
						}
						while (udc[k] && j < 150)
							q[j++] = udc[k++];
						{
							char *suf = "/state";
							int m = 0;

							while (suf[m])
								q[j++] = suf[m++];
						}
						q[j] = 0;
					}
					catfile(q);
				} else if (c == 'd') {
					static char db[2048];
					s64 dfd, dn;
					int cnt = 0;

					dfd = sc4(SYS_openat, -100, (s64)"/dev", O_RDONLY, 0);
					if (dfd >= 0) {
						dn = sc3(SYS_getdents64, dfd, (s64)db, 2048);
						if (dn > 0) {
							long off = 0;

							while (off < dn) {
								unsigned short reclen =
									*(unsigned short *)(db + off + 16);
								char *nm = db + off + 19;

								if (reclen == 0)
									break;
								if (nm[0] != '.') {
									tout(nm);
									tout(" ");
									cnt++;
								}
								off += reclen;
							}
							sc1(SYS_close, dfd);
							sc1(SYS_close, dfd);
						}
					}
					tout("\r\n");
				} else if (c == 'w') {
					/* 往 /dev/kmsg 写一条：如果这里卡住，printk 写侧就是死的 */
					s64 kf = sc4(SYS_openat, -100, (s64)"/dev/kmsg",
						     O_WRONLY, 0);

					tout("\r\nopen WB=");
					tonum(kf);
					if (kf >= 0) {
						s64 r = sc3(SYS_write, kf,
							    (s64)"PINGPING-ZZ\n", 13);

						tout(" write=");
						tonum(r);
						sc1(SYS_close, kf);
					}
					tout("\r\n");
				} else if (c == 'f') {
					/* f <回车> 之后从串口读一行路径，然后 cat 出来 */
					static char path[200];
					static char fb2[2048];
					int pl = 0, tries2;
					s64 pf;

					tout("\r\npath> ");
					for (tries2 = 0; tries2 < 60; tries2++) {
						s64 r2 = sc3(SYS_read, gfd, (s64)fb2, 1);

						if (r2 == 1) {
							char ch = fb2[0];

							if (ch == '\r' || ch == '\n')
								break;
							if (pl < 190)
								path[pl++] = ch;
						} else {
							slp_ms(100);
						}
					}
					path[pl] = 0;

					tout("\r\n[cat] ");
					tout(path);
					tout("\r\n");
					pf = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
					if (pf < 0) {
						tout("open=");
						tonum(pf);
						tout("\r\n");
					} else {
						int kk;

						for (kk = 0; kk < 32; kk++) {
							s64 r2 = sc3(SYS_read, pf,
								     (s64)fb2, 2047);

							if (r2 <= 0)
								break;
							fb2[r2] = 0;
							sc3(SYS_write, gfd, (s64)fb2, r2);
						}
						sc1(SYS_close, pf);
						tout("\r\n[end]\r\n");
					}
				} else if (c == 'W') {
					/* 解除 devkmsg 限流后写一条，看看 ring 到底还收不收新记录 */
					s64 sf = sc4(SYS_openat, -100,
						     (s64)"/proc/sys/kernel/printk_devkmsg", 1, 0);

					tout("\r\nsetdevkmsg open=");
					tonum(sf);
					if (sf >= 0) {
						s64 r2 = sc3(SYS_write, sf, (s64)"on\n", 3);

						tout(" w=");
						tonum(r2);
						sc1(SYS_close, sf);
					}
					{
						s64 kf2 = sc4(SYS_openat, -100, (s64)"/dev/kmsg",
							      1, 0);

						tout(" kmsg=");
						tonum(kf2);
						if (kf2 >= 0) {
							s64 r2 = sc3(SYS_write, kf2,
								     (s64)"PINGPING-QQ\n", 13);

							tout(" w=");
							tonum(r2);
							sc1(SYS_close, kf2);
						}
					}
					tout("\r\n");
				} else if (c == 'p') {
					tout("\r\nprintk=");
					catfile("/proc/sys/kernel/printk");
				} else if (c == 'c') {
					tout("\r\nconsoles:\r\n");
					catfile("/proc/consoles");
				} else if (c == 'l') {
					/* 数现在 ring 里能读多少条 */
					static char b2[2048];
					s64 kf = sc4(SYS_openat, -100, (s64)"/dev/kmsg",
						     O_RDONLY | O_NONBLOCK, 0);
					s64 nb = 0;
					long lines = 0;
					int kk;

					if (kf >= 0) {
						for (kk = 0; kk < 64; kk++) {
							s64 r2 = sc3(SYS_read, kf,
								     (s64)b2, 2047);
							long q;

							if (r2 <= 0)
								break;
							nb += r2;
							for (q = 0; q < r2; q++)
								if (b2[q] == '\n')
									lines++;
						}
						sc1(SYS_close, kf);
					}
					tout("\r\nring bytes=");
					tonum(nb);
					tout(" lines=");
					tonum(lines);
					tout("\r\n");
				} else if (c == 'b') {
					s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

					if (b >= 0)
						sc3(SYS_write, b, (s64)"b", 1);
				} else {
					tout("?");
				}
			}
		} else {
			slp_ms(100);
		}
	}

out:
	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}