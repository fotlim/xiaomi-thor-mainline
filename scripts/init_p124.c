/*
 * probe124: USB gadget 到底卡在哪一步（用 delay 编码 code，每档 5 s）
 *
 * code 0 = 30 s 内都没有 UDC                      -> T=20  delay 33.6
 * code 1 = 有 UDC，但 configfs 搭/绑定失败         -> T=25  delay 38.6
 * code 2 = 绑上了，udc/state = "not attached"     -> T=30  delay 43.6  (主机没看到设备/VBUS没起来)
 * code 3 = "powered"                              -> T=35  delay 48.6
 * code 4 = "default"                              -> T=40  delay 53.6
 * code 5 = "addressed"                            -> T=45  delay 58.6
 * code 6 = "configured"                           -> T=50  delay 63.6  (主机枚举成功!)
 * code 7 = "suspended"                            -> T=55  delay 68.6
 * code 8 = 其它 / 没有 /dev/ttyGS0                -> T=60  delay 73.6
 *
 * 看门狗 110 s。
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

#define SYS_mkdir      34
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_faccessat  48
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_read       63
#define SYS_write      64
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_NONBLOCK  0x800
#define O_DIRECTORY 0x10000

static long ts[2];

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static s64 slen(const char *s)
{
	s64 n = 0;

	while (s[n])
		n++;
	return n;
}

static int prefix(const char *s, const char *p)
{
	while (*p) {
		if (*s != *p)
			return 0;
		s++;
		p++;
	}
	return 1;
}

static int wfile(const char *path, const char *val)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_WRONLY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_write, fd, (s64)val, slen(val));
	sc1(SYS_close, fd);
	return n < 0 ? -1 : 0;
}

static s64 rfile(const char *path, char *b, s64 max)
{
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_read, fd, (s64)b, max - 1);
	sc1(SYS_close, fd);
	if (n < 0)
		n = 0;
	b[n] = 0;
	return n;
}

static int read_udc(char *out, int max)
{
	static char db[1024];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/sys/class/udc", O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0)
		return -1;
	n = sc3(SYS_getdents64, fd, (s64)db, 1024);
	sc1(SYS_close, fd);
	if (n <= 0)
		return -1;
	{
		long off = 0;

		while (off < n) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;
			int i = 0;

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

void _start(void)
{
	char udc[64];
	char p[192];
	char b[64];
	s64 T;
	int tries, code = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config", 0755);
	sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0);

	/* 固定等满 30 s（这样 delay 的编码是确定的） */
	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (!udc[0] && read_udc(udc, sizeof(udc)) == 0 && udc[0])
			;	/* 记下名字，继续等满 */
		slp_ms(500);
	}
	if (!udc[0]) {
		code = 0;
		goto done;
	}

	/* 搭 gadget 并绑定 */
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1", 0755);
	wfile("/sys/kernel/config/usb_gadget/g1/idVendor", "1d6b");
	wfile("/sys/kernel/config/usb_gadget/g1/idProduct", "0104");
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings/0x409", 0755);
	wfile("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0", 0755);
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	    -100, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");

	if (wfile("/sys/kernel/config/usb_gadget/g1/UDC", udc) < 0) {
		code = 1;
		goto done;
	}

	slp_ms(3000);

	/* 读 udc/state */
	{
		int i = 0;

		while (udc[i] && i < 60) {
			p[i] = udc[i];
			i++;
		}
		p[i] = 0;
	}
	{
		char q[192];
		int i = 0, j;

		/* "/sys/class/udc/" + udc + "/state" */
		j = 0;
		while ("/sys/class/udc/"[j]) { q[j] = "/sys/class/udc/"[j]; j++; }
		for (i = 0; udc[i] && j < 180; i++)
			q[j++] = udc[i];
		q[j++] = '/';
		q[j++] = 's';
		q[j++] = 't';
		q[j++] = 'a';
		q[j++] = 't';
		q[j++] = 'e';
		q[j] = 0;

		if (rfile(q, b, sizeof(b)) < 0) {
			code = 8;
			goto done;
		}
	}

	if (prefix(b, "not attached"))
		code = 2;
	else if (prefix(b, "powered"))
		code = 3;
	else if (prefix(b, "default"))
		code = 4;
	else if (prefix(b, "addressed"))
		code = 5;
	else if (prefix(b, "configured"))
		code = 6;
	else if (prefix(b, "suspended"))
		code = 7;
	else
		code = 8;

	/* 有 ttyGS0 才说明 ACM 功能真的建起来了 */
	if (code >= 2 && sc4(SYS_faccessat, -100, (s64)"/dev/ttyGS0", 0, 0) != 0)
		code = 8;

done:
	/*
	 * 时间线（确定）：
	 *   0..30 s 等 UDC      + ~3 s 绑定/读 state   = 33 s
	 *   再睡 5*code 秒      + sysrq-b
	 * => delay ≈ 13.6 + 33 + 5*code ≈ 47 + 5*code
	 *    code0 47.1 / 1 52.1 / 2 57.1 / 3 62.1 / 4 67.1
	 *    code5 72.1 / 6 77.1 / 7 82.1 / 8 87.1
	 */
	if (code > 0)
		slp_ms(5000L * code);
	else
		slp_ms(0);

	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
	}
	(void)T;
	for (;;)
		slp_ms(1000);
}