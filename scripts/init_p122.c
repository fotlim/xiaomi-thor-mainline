/*
 * probe122: USB gadget 串口 console（configfs + ACM）
 *
 * 目标：把手机 USB-C 插在 PC 上，PC 端出现一个 COMx，就能：
 *   - 看到内核 /dev/kmsg 里还剩什么
 *   - 用单字母命令问内核状态（列出 /dev、/sys/bus/platform/drivers、/sys/class/udc ...）
 *   - 让机器自己重启（b）
 * 这样以后不用再靠"时间编码 + 看门狗"猜了。
 *
 * 依赖（已在新内核 Image-thor-614usb 里内置）：
 *   CONFIG_CONFIGFS_FS=y, USB_GADGET=y, USB_LIBCOMPOSITE=y, USB_CONFIGFS=y,
 *   USB_CONFIGFS_ACM=y, USB_F_ACM=y, PHY_QCOM_*EUSB2* =y, I2C_QCOM_GENI=y
 *
 * 命令：
 *   k  把 /dev/kmsg 里现有内容全吐出来（可重复，只吐新增）
 *   d  列 /dev
 *   p  列 /sys/bus/platform/drivers
 *   u  列 /sys/class/udc
 *   n  列 /sys/class/net
 *   i  列 /sys/bus/i2c/devices
 *   s  列 /sys/bus/platform/devices
 *   v  打印 /proc/version、/proc/uptime、/proc/cmdline
 *   b  立刻 sysrq-b 重启回 Android（也可以不管，看门狗 600 s 后自己重启）
 *   h  帮助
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
static char obuf[8192];

static s64 slen(const char *s)
{
	s64 n = 0;

	while (s[n])
		n++;
	return n;
}

static int streq(const char *a, const char *b)
{
	while (*a && *b) {
		if (*a != *b)
			return 0;
		a++;
		b++;
	}
	return *a == 0 && *b == 0;
}

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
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

static int mkdir_p(const char *path)
{
	return sc2(SYS_mkdir, (s64)path, 0755);
}

static s64 gfd = -1;	/* /dev/ttyGS0 */

static void tout(const char *s)
{
	if (gfd < 0)
		return;
	sc3(SYS_write, gfd, (s64)s, slen(s));
}

/* 列目录 */
static void listdir(const char *path, const char *tag)
{
	static char db[4096];
	s64 fd, n;

	tout("\r\n--- ");
	tout(tag);
	tout(" ");
	tout(path);
	tout(" ---\r\n");

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0) {
		tout("(打不开)\r\n");
		return;
	}
	for (;;) {
		long off = 0;

		n = sc3(SYS_getdents64, fd, (s64)db, 4096);
		if (n <= 0)
			break;
		while (off < n) {
			unsigned short reclen = *(unsigned short *)(db + off + 16);
			char *nm = db + off + 19;

			if (nm[0] != '.') {
				tout(nm);
				tout("\r\n");
			}
			off += reclen;
		}
	}
	sc1(SYS_close, fd);
}

static void dumpfile(const char *path)
{
	static char b[2048];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		tout("(打不开) ");
		tout(path);
		tout("\r\n");
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, 2047);
	sc1(SYS_close, fd);
	if (n > 0) {
		b[n] = 0;
		tout(b);
	}
}

/* 把 /dev/kmsg 里当前所有内容吐出来 */
static void dumpkmsg(void)
{
	static char b[4096];
	s64 fd, n, total = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		tout("(/dev/kmsg 打不开)\r\n");
		return;
	}
	for (;;) {
		n = sc3(SYS_read, fd, (s64)b, 4095);
		if (n <= 0)
			break;
		total += n;
		if (total > 400000) {
			tout("[截断]\r\n");
			break;
		}
		sc3(SYS_write, gfd, (s64)b, n);
	}
	sc1(SYS_close, fd);
	tout("\r\n[kmsg 共 ");
	{
		char num[24];
		int i = 0, j;
		s64 v = total;

		do {
			num[i++] = '0' + (v % 10);
			v /= 10;
		} while (v && i < 20);
		for (j = i - 1; j >= 0; j--)
			sc3(SYS_write, gfd, (s64)&num[j], 1);
	}
	tout(" 字节]\r\n");
}

/* 读 /sys/class/udc 里的第一个名字（UDC 名） */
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
	s64 cmd;
	int i, tries;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config", 0755);
	sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0);

	/* 等 dwc3 起来 */
	udc[0] = 0;
	for (tries = 0; tries < 40; tries++) {
		if (read_udc(udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}

	if (!udc[0]) {
		/* 没有 UDC：别干等，直接重启回 Android（看门狗之外再给一条快路） */
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
		for (;;)
			slp_ms(1000);
	}

	/* 搭 gadget */
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1", 0755);
	wfile("/sys/kernel/config/usb_gadget/g1/idVendor", "1d6b");
	wfile("/sys/kernel/config/usb_gadget/g1/idProduct", "0104");
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings/0x409", 0755);
	wfile("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
	wfile("/sys/kernel/config/usb_gadget/g1/strings/0x409/manufacturer", "xiaomi");
	wfile("/sys/kernel/config/usb_gadget/g1/strings/0x409/product", "thor-mainline");
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/strings", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/strings/0x409", 0755);
	wfile("/sys/kernel/config/usb_gadget/g1/configs/c.1/strings/0x409/configuration", "ACM");
	wfile("/sys/kernel/config/usb_gadget/g1/configs/c.1/MaxPower", "250");
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0", 0755);
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	    -100, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");
	wfile("/sys/kernel/config/usb_gadget/g1/UDC", udc);

	/* 等 /dev/ttyGS0 */
	gfd = -1;
	for (tries = 0; tries < 60; tries++) {
		gfd = sc4(SYS_openat, -100, (s64)"/dev/ttyGS0", O_RDWR | O_NONBLOCK, 0);
		if (gfd >= 0)
			break;
		slp_ms(500);
	}
	if (gfd < 0) {
		s64 fd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (fd >= 0)
			sc3(SYS_write, fd, (s64)"b", 1);
		for (;;)
			slp_ms(1000);
	}

	tout("\r\n=================================\r\n");
	tout(" THOR mainline usb console\r\n");
	tout(" udc: ");
	tout(udc);
	tout("\r\n h = help\r\n");
	tout("=================================\r\n");

	for (;;) {
		s64 n;

		/* 收命令 */
		n = sc3(SYS_read, gfd, (s64)obuf, 64);
		if (n > 0) {
			for (i = 0; i < n; i++) {
				char c = obuf[i];

				if (c == '\r' || c == '\n')
					continue;
				if (c == 'h') {
					tout("\r\nk=kmsg d=/dev p=platdrv u=udc n=net i=i2c s=platdev v=version b=reboot\r\n");
				} else if (c == 'k') {
					dumpkmsg();
				} else if (c == 'd') {
					listdir("/dev", "dev");
				} else if (c == 'p') {
					listdir("/sys/bus/platform/drivers", "platdrv");
				} else if (c == 'u') {
					listdir("/sys/class/udc", "udc");
				} else if (c == 'n') {
					listdir("/sys/class/net", "net");
				} else if (c == 'i') {
					listdir("/sys/bus/i2c/devices", "i2c");
				} else if (c == 's') {
					listdir("/sys/bus/platform/devices", "platdev");
				} else if (c == 'v') {
					tout("\r\n");
					dumpfile("/proc/version");
					dumpfile("/proc/uptime");
					dumpfile("/proc/cmdline");
					tout("\r\n");
				} else if (c == 'b') {
					cmd = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
					if (cmd >= 0)
						sc3(SYS_write, cmd, (s64)"b", 1);
				} else {
					tout("\r\n? ");
					sc3(SYS_write, gfd, (s64)&c, 1);
					tout("\r\n");
				}
			}
		} else {
			slp_ms(100);
		}
	}
}