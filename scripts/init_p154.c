/*
 * probe154: 用 mmap(/dev/mem) 真正把 PHY 的 vendor "connect 序列" 写进去
 *   （p152 用 pread/pwrite 失败，返回不是 4；这里改用 mmap 直接写）
 *
 * 顺序（来自 vendor phy-msm-snps-eusb2.ko 的 msm_eusb2_phy_notify_connect）：
 *   wmask(PHY+0x130, 0xff, 0x00)
 *   wmask(PHY+0x138, 0xff, 0x05)
 *   wmask(PHY+0x13c, 0xff, 0x80)
 *   wmask(PHY+0x13c, 0xff, 0xc0)
 *   wmask(PHY+0x130, 0xff, 0x03)
 *   delay
 *   wmask(PHY+0x130, 0xff, 0x00)
 *   wmask(PHY+0x13c, 0xff, 0x00)
 *   wmask(PHY+0x130, 0xff, 0x03)
 *   delay
 *   wmask(PHY+0x130, 0xff, 0x00)
 *
 * 写完再读一次 repeater 的 LINK_STATUS(0x10) / DEVICE_STATUS(0x0f)，
 * 看链路有没有"活"过来。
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

#define SYS_ioctl      29
#define SYS_mkdirat    34
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_mmap       222
#define SYS_write      64
#define SYS_fsync      82
#define SYS_lseek      62
#define SYS_nanosleep  101

#define AT_FDCWD (-100)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_NONBLOCK 0x800

#define I2C_RDWR    0x0707
#define I2C_M_RD    0x0001

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define T_OFF      131072L

#define PHY_BASE   0x088e3000L

struct i2c_msg {
	unsigned short addr;
	unsigned short flags;
	unsigned short len;
	unsigned short pad;
	unsigned char *buf;
};

struct i2c_rdwr_ioctl_data {
	struct i2c_msg *msgs;
	unsigned int nmsgs;
	unsigned int pad;
};

static char rep[4096];
static long rl;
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

static void apn(s64 v)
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

static void aphex(u32 v)
{
	char h[] = "0123456789abcdef";

	if (rl + 4 < 3990) {
		rep[rl++] = h[(v >> 12) & 0xf];
		rep[rl++] = h[(v >> 8) & 0xf];
		rep[rl++] = h[(v >> 4) & 0xf];
		rep[rl++] = h[v & 0xf];
	}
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
	apn(v);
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

static int i2c_read(s64 fd, unsigned char reg, unsigned char *val)
{
	struct i2c_msg m[2];
	struct i2c_rdwr_ioctl_data d;

	m[0].addr = 0x4f;
	m[0].flags = 0;
	m[0].len = 1;
	m[0].pad = 0;
	m[0].buf = &reg;
	m[1].addr = 0x4f;
	m[1].flags = I2C_M_RD;
	m[1].len = 1;
	m[1].pad = 0;
	m[1].buf = val;
	d.msgs = m;
	d.nmsgs = 2;
	d.pad = 0;
	return sc3(SYS_ioctl, fd, I2C_RDWR, (s64)&d) < 0 ? -1 : 0;
}

void _start(void)
{
	char udc[64];
	char q[200];
	s64 fd, n, mfd, pfd;
	volatile u32 *phy;
	int tries;

	rl = 0;
	mkdirat("/dev");
	mkdirat("/proc");
	mkdirat("/sys");
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p154 mmap phy connect\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	mkdirat("/sys/kernel/config");
	sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0);

	/* 先建 gadget + soft_connect（让控制器进 device 运行态） */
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
	wf("/sys/kernel/config/usb_gadget/g1/idProduct", "0x0104");
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings");
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings/0x409");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs/c.1");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/acm.GS0");
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");
	step("bind UDC", wf("/sys/kernel/config/usb_gadget/g1/UDC", udc));
	{
		int j = 0, k = 0;

		while ("/sys/class/udc/"[j]) {
			q[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[k] && j < 170)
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
	slp_ms(800);

	/* mmap PHY */
	mfd = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	step("open /dev/mem", mfd);
	if (mfd < 0)
		goto out;

	pfd = sc6(SYS_mmap, 0, 0x1000, 3 /*RW*/, 1 /*SHARED*/, mfd, PHY_BASE);
	step("mmap phy", pfd);
	if (pfd < 0 && pfd > -4096) {
		ap("mmap errno=");
		apn(-pfd);
		apnl();
		flush();
		goto out;
	}
	phy = (volatile u32 *)pfd;

	ap("before 130=");
	aphex(phy[0x130 / 4]);
	ap(" 138=");
	aphex(phy[0x138 / 4]);
	ap(" 13c=");
	aphex(phy[0x13c / 4]);
	apnl();
	flush();

#define WMASK(off, val) do { \
	u32 _v = phy[(off) / 4]; \
	_v = (_v & ~0xffu) | ((val) & 0xffu); \
	phy[(off) / 4] = _v; \
	(void)phy[(off) / 4]; \
} while (0)

	WMASK(0x130, 0x00);
	WMASK(0x138, 0x05);
	WMASK(0x13c, 0x80);
	WMASK(0x13c, 0xc0);
	WMASK(0x130, 0x03);
	slp_ms(20);
	WMASK(0x130, 0x00);
	WMASK(0x13c, 0x00);
	WMASK(0x130, 0x03);
	slp_ms(20);
	WMASK(0x130, 0x00);

	ap("after  130=");
	aphex(phy[0x130 / 4]);
	ap(" 138=");
	aphex(phy[0x138 / 4]);
	ap(" 13c=");
	aphex(phy[0x13c / 4]);
	apnl();
	flush();

	/* 再读 repeater 关键寄存器 */
	{
		char p[40];
		s64 ifd;
		int k = 0;

		while ("/dev/i2c-0"[k]) {
			p[k] = "/dev/i2c-0"[k];
			k++;
		}
		p[k] = 0;
		ifd = sc4(SYS_openat, -100, (s64)p, O_RDWR, 0);
		step("open i2c", ifd);
		if (ifd >= 0) {
			unsigned char v;

			ap("rep:");
			if (i2c_read(ifd, 0x02, &v) == 0) { ap(" 02="); aphex(v); }
			if (i2c_read(ifd, 0x06, &v) == 0) { ap(" 06="); aphex(v); }
			if (i2c_read(ifd, 0x0f, &v) == 0) { ap(" 0f="); aphex(v); }
			if (i2c_read(ifd, 0x10, &v) == 0) { ap(" 10="); aphex(v); }
			apnl();
			flush();
			sc1(SYS_close, ifd);
		}
	}

	step("hold 30s", 0);
	slp_ms(30000);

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