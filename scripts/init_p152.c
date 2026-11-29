/*
 * probe152: 用 /dev/mem 直接给 eUSB2 PHY 补上 vendor 的 "VBUS connect 序列"
 *
 * 依据（从 vendor 的 phy-msm-snps-eusb2.ko 反汇编得到 msm_eusb2_phy_notify_connect）：
 *   write_mask(PHY+0x130, 0xff, 0x00)
 *   write_mask(PHY+0x138, 0xff, 0x05)
 *   write_mask(PHY+0x13c, 0xff, 0x80)
 *   write_mask(PHY+0x13c, 0xff, 0xc0)
 *   write_mask(PHY+0x130, 0xff, 0x03)
 *   udelay(x)
 *   write_mask(PHY+0x130, 0xff, 0x00)
 *   write_mask(PHY+0x13c, 0xff, 0x00)
 *   write_mask(PHY+0x130, 0xff, 0x03)
 *   udelay(x)
 *   write_mask(PHY+0x130, 0xff, 0x00)
 * 其中 write_mask 是 32 位 read-modify-write 只改低 8 位。
 *
 * 目的：让 PHY 对控制器报 "VBUS valid"（DSTS.SESSVLD），主机才可能枚举。
 * 同时把前后两次 dwc3 regdump 都落盘，好对比 DSTS。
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
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_pread64    67
#define SYS_pwrite64   68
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
#define T_OFF      131072L	/* trace */
#define R1_OFF     135168L	/* dump before  (2 blocks) */
#define R2_OFF     143360L	/* dump after   (2 blocks) */

#define PHY_BASE   0x088e3000L

static char rep[4096];
static long rl;
static char rd[8192];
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

/* 把 dwc3 regdump 抓到 rd[]，返回字节数；失败返回负值 */
static s64 grab_regdump(void)
{
	s64 fd, n, total = 0;

	fd = sc4(SYS_openat, -100, (s64)"/sys/kernel/debug/usb/a600000.usb/regdump", O_RDONLY, 0);
	if (fd < 0)
		return fd;
	for (;;) {
		long room = 8192 - total;

		if (room <= 0)
			break;
		n = sc3(SYS_read, fd, (s64)(rd + total), room);
		if (n <= 0)
			break;
		total += n;
	}
	sc1(SYS_close, fd);
	return total;
}

static int dump_to_slots(s64 off0, s64 len)
{
	s64 w = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	int i;
	long k;

	if (len < 4096)
		len = 4096;
	if (len > 8192)
		len = 8192;
	for (k = len - 2048; k < len; k++)
		if (k >= 0)
			rd[k] = 0;
	if (w < 0)
		return -1;
	for (i = 0; i < NSLOT; i++) {
		s64 off = MTD_BASE + (s64)i * SLOT_SIZE + off0;

		if (sc3(SYS_lseek, w, off, 0) < 0)
			continue;
		sc3(SYS_write, w, (s64)rd, len);
	}
	sc1(SYS_fsync, w);
	sc1(SYS_close, w);
	return 0;
}

/* /dev/mem 上的 32 位 RMW，只改低 8 位 */
static s64 phy_wmask(s64 mfd, s64 off, u32 val)
{
	u32 cur = 0;
	s64 r;

	if (mfd < 0)
		return -1;
	r = sc4(SYS_pread64, mfd, (s64)&cur, 4, PHY_BASE + off);
	if (r != 4)
		return -2;
	cur = (cur & ~0xffu) | (val & 0xffu);
	r = sc4(SYS_pwrite64, mfd, (s64)&cur, 4, PHY_BASE + off);
	return r == 4 ? 0 : -3;
}

void _start(void)
{
	char udc[64];
	char q[200];
	s64 fd, n, mfd;
	int tries;

	rl = 0;
	mkdirat("/dev");
	mkdirat("/proc");
	mkdirat("/sys");
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	ap("# p152 phy vbus connect\n");
	flush();
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	mkdirat("/sys/kernel/config");
	sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0);
	mkdirat("/sys/kernel/debug");
	sc5(SYS_mount, (s64)"debugfs", (s64)"/sys/kernel/debug", (s64)"debugfs", 0, 0);

	/* 等 UDC 出现 */
	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (first_entry("/sys/class/udc", udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}
	step("udc", udc[0] ? 0 : -1);
	ap("udc=");
	ap(udc);
	apnl();
	flush();
	if (!udc[0])
		goto out;

	/* 1) 建 gadget 并绑定（先让控制器处于 device 状态） */
	mkdirat("/sys/kernel/config/usb_gadget/g1");
	wf("/sys/kernel/config/usb_gadget/g1/idVendor", "0x1d6b");
	wf("/sys/kernel/config/usb_gadget/g1/idProduct", "0x0104");
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings");
	mkdirat("/sys/kernel/config/usb_gadget/g1/strings/0x409");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/manufacturer", "xiaomi");
	wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/product", "thor-mainline");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs");
	mkdirat("/sys/kernel/config/usb_gadget/g1/configs/c.1");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/acm.GS0");
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");
	step("bind UDC", wf("/sys/kernel/config/usb_gadget/g1/UDC", udc));

	/* 2) 抓一次改动前的 regdump */
	{
		s64 got = grab_regdump();

		step("dump1 bytes", got);
		if (got > 0)
			dump_to_slots(R1_OFF, got);
	}

	/* 3) /dev/mem 上补 vendor 的 connect 序列 */
	mfd = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	step("open /dev/mem", mfd);
	if (mfd >= 0) {
		step("w 130=00", phy_wmask(mfd, 0x130, 0x00));
		step("w 138=05", phy_wmask(mfd, 0x138, 0x05));
		step("w 13c=80", phy_wmask(mfd, 0x13c, 0x80));
		step("w 13c=c0", phy_wmask(mfd, 0x13c, 0xc0));
		step("w 130=03", phy_wmask(mfd, 0x130, 0x03));
		slp_ms(50);
		step("w 130=00b", phy_wmask(mfd, 0x130, 0x00));
		step("w 13c=00", phy_wmask(mfd, 0x13c, 0x00));
		step("w 130=03b", phy_wmask(mfd, 0x130, 0x03));
		slp_ms(50);
		step("w 130=00c", phy_wmask(mfd, 0x130, 0x00));
		sc1(SYS_close, mfd);
	}

	slp_ms(500);

	/* 4) soft_connect + 再抓一次 regdump */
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
	slp_ms(1000);

	{
		s64 got = grab_regdump();

		step("dump2 bytes", got);
		if (got > 0)
			dump_to_slots(R2_OFF, got);
	}

	/* 5) state */
	{
		int j = 0, k = 0;

		while ("/sys/class/udc/"[j]) {
			q[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[k] && j < 170)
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

	/* 6) 保持 40 s，方便在 PC 上观察是否枚举 */
	step("hold 40s", 0);
	slp_ms(40000);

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