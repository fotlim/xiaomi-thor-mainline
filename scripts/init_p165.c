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
#define SYS_mmap       222
#define SYS_clone      220
#define SYS_wait4      260
#define SYS_exit       93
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

static inline s64 sc6(s64 n, s64 a, s64 b, s64 c, s64 d, s64 e, s64 f)
{
	register s64 x8 asm("x8") = n;
	register s64 x0 asm("x0") = a;
	register s64 x1 asm("x1") = b;
	register s64 x2 asm("x2") = c;
	register s64 x3 asm("x3") = d;
	register s64 x4 asm("x4") = e;
	register s64 x5 asm("x5") = f;
	asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory");
	return x0;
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
						static char db2[2048];
						s64 dn = sc3(SYS_getdents64, pf, (s64)db2, 2047);
						int kk;

						if (dn > 0) {
							long o2 = 0;

							tout("(dir) ");
							while (o2 < dn) {
								unsigned short rl2 = *(unsigned short *)(db2 + o2 + 16);
								char *nm2 = db2 + o2 + 19;

								if (rl2 == 0)
									break;
								if (nm2[0] != '.') {
									tout(nm2);
									tout(" ");
								}
								o2 += rl2;
							}
							tout("\r\n[end]\r\n");
							sc1(SYS_close, pf);
							continue;
						}
						for (kk = 0; kk < 32; kk++) {
							s64 r2 = sc3(SYS_read, pf,
								     (s64)fb2, 2047);

							if (r2 < 0) {
								tout("[read ret=");
								tonum(r2);
								tout("]");
								break;
							}
							if (r2 == 0)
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
				} else if (c == 'R') {
					/* 把 ramoops(0xa7000000, 4 MiB) 里含 Oops/BUG/Unable to handle
					 * 之类关键字的片段打到串口上（崩溃现场）*/
					static const char *keys[5] = {
						"Oops", "BUG:", "Unable to handle",
						"Internal error", "kernel BUG at"
					};
					s64 mf = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
					char *base;
					s64 mp;

					tout("\r\nramoops scan, mem=");
					tonum(mf);
					if (mf < 0) {
						tout("\r\n");
					} else {
						mp = sc6(SYS_mmap, 0, 0x400000, 3, 1, mf, 0xa7000000L);
						tout(" mmap=");
						tonum(mp);
						tout("\r\n");
						if (mp > 0 || mp < -4096) {
							base = (char *)mp;
							{
								long i, hits = 0;

								for (i = 0; i < 0x400000 - 8 && hits < 6; i++) {
									int kk, m2 = 0;

									if (base[i] < 'A' || base[i] > 'z')
										continue;
									for (kk = 0; kk < 5; kk++) {
										const char *s2 = keys[kk];
										int j2 = 0;

										while (s2[j2] && base[i + j2] == s2[j2])
											j2++;
										if (!s2[j2]) {
											m2 = 1;
											break;
										}
									}
									if (m2) {
										long st = i, en, q;

										while (st > 0 && base[st - 1] != '\n' && i - st < 200)
											st--;
										en = i;
										while (en < 0x400000 && en - st < 1400) {
											if (base[en] == '\0')
												break;
											en++;
										}
										tout("\r\n--- hit ---\r\n");
										for (q = st; q < en; q++) {
											char ch = base[q];

											if (ch == '\0')
												break;
											if (ch == '\n')
												ch = '\r';
											sc3(SYS_write, gfd, (s64)&ch, 1);
										}
										tout("\r\n");
										hits++;
										i = en;
									}
								}
								tout("hits=");
								tonum(hits);
								tout("\r\n");
							}
						}
						sc1(SYS_close, mf);
					}
				} else if (c == 'F') {
					/* 和 f 一样，但把 cat 放到 fork 出来的子进程里：
					 * 万一读某个 sysfs 属性触发 oops，死的是子进程而不是 PID 1。*/
					static char path2[200];
					int pl2 = 0, tr2;
					s64 pid2;

					tout("\r\npath(fork)> ");
					for (tr2 = 0; tr2 < 60; tr2++) {
						static char bt[4];
						s64 r2 = sc3(SYS_read, gfd, (s64)bt, 1);

						if (r2 == 1) {
							if (bt[0] == '\r' || bt[0] == '\n')
								break;
							if (pl2 < 190)
								path2[pl2++] = bt[0];
						} else {
							slp_ms(100);
						}
					}
					path2[pl2] = 0;
					tout("\r\n[fc] ");
					tout(path2);
					tout("\r\n");
					pid2 = sc5(SYS_clone, 17 /*SIGCHLD*/, 0, 0, 0, 0);
					if (pid2 == 0) {
						/* 子进程 */
						static char cb[2048];
						s64 cf = sc4(SYS_openat, -100, (s64)path2, O_RDONLY, 0);

						if (cf >= 0) {
							int k3;

							for (k3 = 0; k3 < 32; k3++) {
								s64 r3 = sc3(SYS_read, cf, (s64)cb, 2047);

								if (r3 <= 0)
									break;
								cb[r3] = 0;
								sc3(SYS_write, gfd, (s64)cb, r3);
							}
							sc1(SYS_close, cf);
						} else {
							tout("[open fail]");
						}
						sc1(SYS_exit, 0);
						for (;;)
							slp_ms(1000);
					} else {
						static long st;
						s64 wr = sc4(SYS_wait4, -1, (s64)&st, 0, 0);

						tout("\r\n[fc done] wait=");
						tonum(wr);
						tout(" status=");
						tonum(st);
						tout("\r\n[end]\r\n");
					}
				} else if (c == 'X') {
					/* 逐项测试危险属性：每项之前把 checkpoint 落到 /dev/sda 的 trace 区，
					 * 这样哪怕读完就整机重启，重启后也能在 Android 里看到死在第几项。*/
					static const char *seq[11] = {
						"/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq",
						"/sys/devices/system/cpu/cpufreq/policy0/scaling_min_freq",
						"/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq",
						"/sys/devices/system/cpu/cpufreq/policy0/cpuinfo_max_freq",
						"/sys/devices/system/cpu/cpufreq/policy0/cpuinfo_min_freq",
						"/sys/devices/system/cpu/cpufreq/policy0/affected_cpus",
						"/sys/devices/system/cpu/cpufreq/policy0/related_cpus",
						"/sys/devices/system/cpu/cpufreq/policy0/scaling_driver",
						"/sys/devices/system/cpu/cpufreq/policy0/scaling_available_governors",
						"/sys/devices/system/cpu/cpufreq/policy0/scaling_boost_frequencies",
						"/sys/devices/system/cpu/cpufreq/policy0/scaling_available_frequencies"
					};
					int n5;

					for (n5 = 0; n5 < 11; n5++) {
						s64 kf5 = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
						s64 pid5;

						if (kf5 >= 0) {
							char cb5[160];
							int cl5 = 0, q5 = 0;
							const char *tag = "CK ";

							while (tag[q5])
								cb5[cl5++] = tag[q5++];
							{
								char nb[8];
								int nd = 0;

								if (n5 >= 10)
									nb[nd++] = '0' + (n5 / 10);
								nb[nd++] = '0' + (n5 % 10);
								nb[nd] = 0;
								q5 = 0;
								while (nb[q5])
									cb5[cl5++] = nb[q5++];
							}
							cb5[cl5++] = ' ';
							q5 = 0;
							while (seq[n5][q5] && cl5 < 150)
								cb5[cl5++] = seq[n5][q5++];
							cb5[cl5++] = '\n';
							if (sc3(SYS_lseek, kf5, MTD_BASE + T_OFF, 0) >= 0)
								sc3(SYS_write, kf5, (s64)cb5, cl5);
							sc1(SYS_fsync, kf5);
							sc1(SYS_close, kf5);
						}
						tout("\r\n[");
						tonum(n5);
						tout("] ");
						tout(seq[n5]);
						tout("\r\n");
						pid5 = sc5(SYS_clone, 17, 0, 0, 0, 0);
						if (pid5 == 0) {
							static char cb6[4096];
							s64 f6 = sc4(SYS_openat, -100, (s64)seq[n5], O_RDONLY, 0);
							s64 tot6 = 0;

							if (f6 >= 0) {
								int q6;

								for (q6 = 0; q6 < 8; q6++) {
									s64 rr6 = sc3(SYS_read, f6, (s64)cb6, 2047);

									if (rr6 <= 0)
										break;
									tot6 += rr6;
								}
								sc1(SYS_close, f6);
							} else {
								tot6 = f6;
							}
							tout("   -> got=");
							tonum(tot6);
							tout(" bytes\r\n");
							sc1(SYS_exit, 0);
							for (;;)
								slp_ms(1000);
						} else {
							static long st6;
							s64 w6 = sc4(SYS_wait4, -1, (s64)&st6, 0, 0);

							tout("   -> child wait=");
							tonum(w6);
							tout(" status=");
							tonum(st6);
							tout("\r\n");
						}
						slp_ms(150);
					}
					tout("\r\n[X done]\r\n");
				} else if (c == 'z') {
					/* 看 ramoops 区开头到底是什么（判断 pstore 有没有在写、内容是谁的）*/
					static char zb[256];
					s64 mf3 = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
					char *bb;

					tout("\r\nramoops head:\r\n");
					if (mf3 >= 0) {
						s64 mp3 = sc6(SYS_mmap, 0, 0x1000, 3, 1, mf3, 0xa7000000L);

						tout("mmap=");
						tonum(mp3);
						tout("\r\n");
						if (mp3 > 0 || mp3 < -4096) {
							long q, nz = 0;

							bb = (char *)mp3;
							for (q = 0; q < 0x1000; q++)
								if (bb[q])
									nz++;
							tout("nonzero(4k)=");
							tonum(nz);
							tout("\r\n");
							for (q = 0; q < 200; q++) {
								char ch = bb[q];

								if (ch == 0)
									ch = '.';
								if (ch == '\n')
									ch = '|';
								sc3(SYS_write, gfd, (s64)&ch, 1);
							}
							tout("\r\n");
						}
						sc1(SYS_close, mf3);
					}
					tout("[end]\r\n");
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