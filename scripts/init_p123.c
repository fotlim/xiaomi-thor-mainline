/*
 * probe123: USB 链路"到底断在哪一环" —— 每个环节有没有驱动绑上
 *
 * 结果编码：T = 20 + bits，delay = T + 13.6
 *   bit0 (1)   /sys/bus/platform/devices/1c00000.usb/driver          wrapper 绑了
 *   bit1 (2)   /sys/bus/platform/devices/a600000.usb/driver          dwc3 core 绑了
 *   bit2 (4)   /sys/bus/platform/devices/88e3000.phy/driver          hsphy 绑了
 *   bit3 (8)   /sys/bus/i2c/devices/5-004f/driver                    eUSB2 repeater 绑了
 *   bit4 (16)  /sys/class/udc 非空                                   有 gadget 控制器
 *   bit5 (32)  /sys/class/tty/ttyGS0 存在                            串口节点出来了
 *
 * 例：全链通 -> bits=63 -> T=83 -> delay 96.6
 *     只有 wrapper+dwc3 -> bits=3 -> T=23 -> delay 36.6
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
#define SYS_mount      40
#define SYS_faccessat  48
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_write      64
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_DIRECTORY 0x10000

static long ts[2];

static void slp(long sec)
{
	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static int exists(const char *p)
{
	return sc4(SYS_faccessat, -100, (s64)p, 0, 0) == 0;
}

static int nonempty(const char *p)
{
	static char db[2048];
	s64 fd, n;
	int cnt = 0;

	fd = sc4(SYS_openat, -100, (s64)p, O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0)
		return 0;
	n = sc3(SYS_getdents64, fd, (s64)db, 2048);
	sc1(SYS_close, fd);
	if (n <= 0)
		return 0;
	{
		long off = 0;

		while (off < n) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;

			if (nm[0] != '.')
				cnt++;
			off += reclen;
		}
	}
	return cnt > 0;
}

void _start(void)
{
	s64 T;
	int bits = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);

	slp(8);

	if (exists("/sys/bus/platform/devices/1c00000.usb/driver"))
		bits |= 1;
	if (exists("/sys/bus/platform/devices/a600000.usb/driver"))
		bits |= 2;
	if (exists("/sys/bus/platform/devices/88e3000.phy/driver"))
		bits |= 4;
	if (exists("/sys/bus/i2c/devices/5-004f/driver"))
		bits |= 8;
	if (nonempty("/sys/class/udc"))
		bits |= 16;
	if (exists("/sys/class/tty/ttyGS0"))
		bits |= 32;

	T = 20 + bits;
	{
		int rest = (int)T - 8;

		if (rest > 0)
			slp(rest);
	}
	{
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
	}
	for (;;)
		slp(3600);
}