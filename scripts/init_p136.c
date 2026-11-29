/*
 * probe136: 修正版 —— 之前 read_udc 用 O_DIRECTORY(0x10000) 打开目录，
 *           本机内核直接 -EINVAL，于是所有"sclass/udc 是空的"结论都是假的！
 *           （p135 实测：plain O_RDONLY 打开 /sys/class/udc → getdents 80 字节、1 个条目）
 *
 * 本探针：
 *   1) 目录一律用 plain O_RDONLY 打开
 *   2) 等 UDC → 建 ACM gadget → 绑 UDC → 读 state
 *   3) 把 trace（4 KiB，+128 KiB）和内核日志（+700 KiB）都写进 8 个 slot
 *
 * 读回：
 *   trace: dd if=/dev/block/sda bs=4096 skip=$((8224+i*512)) count=1 | strings
 *   log  : dd if=/dev/block/sda bs=4096 skip=$((8367+i*512)) count=128 of=/sdcard/k.raw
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
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101

#define O_RDONLY    0
#define O_WRONLY    1
#define O_RDWR      2
#define O_NONBLOCK  0x800

#define MTD_BASE   33554432L
#define SLOT_SIZE  2097152L
#define NSLOT      8
#define T_OFF      131072L	/* trace: +128 KiB */
#define L_OFF      716800L	/* log:   +700 KiB */
#define LOGSZ      (512 * 1024)

static char rep[4096];
static long rl;
static char logb[LOGSZ];
static long ts[2];

static void slp_ms(long ms)
{
	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void ap(const char *s)
{
	while (*s && rl < 4000)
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
		if (rl < 4000)
			rep[rl++] = b[j];
}

static void apnl(void)
{
	if (rl < 4000)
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

/* 注意：不要 O_DIRECTORY（本机内核 -EINVAL） */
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
		return n ? n : -1;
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

void _start(void)
{
	char udc[64];
	char q[160];
	s64 fd, n, total = 0;
	int tries, i;

	rl = 0;
	ap("# p136 gadget state\n");
	flush();

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc2(SYS_mkdir, (s64)"/sys", 0755);
	step("M dev", sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0));
	step("M proc", sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0));
	step("M sysfs", sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0));
	sc2(SYS_mkdir, (s64)"/sys/kernel/config", 0755);
	step("M configfs",
	     sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0));

	udc[0] = 0;
	for (tries = 0; tries < 60; tries++) {
		if (first_entry("/sys/class/udc", udc, sizeof(udc)) == 0 && udc[0])
			break;
		slp_ms(500);
	}
	step("UDC tries", udc[0] ? tries : -1);
	if (udc[0]) {
		ap("udc=");
		ap(udc);
		apnl();
		flush();
	} else {
		goto dumplog;
	}

	/* gadget */
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1", 0755);
	step("idVendor", wf("/sys/kernel/config/usb_gadget/g1/idVendor", "1d6b"));
	step("idProduct", wf("/sys/kernel/config/usb_gadget/g1/idProduct", "0104"));
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/strings/0x409", 0755);
	step("serialnumber",
	     wf("/sys/kernel/config/usb_gadget/g1/strings/0x409/serialnumber", "thor0001"));
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions", 0755);
	sc2(SYS_mkdir, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0", 0755);
	step("symlink",
	     sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
		 -100, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0"));
	step("bind UDC", wf("/sys/kernel/config/usb_gadget/g1/UDC", udc));

	slp_ms(2000);

	/* state */
	{
		int j = 0, k = 0;

		while ("/sys/class/udc/"[j]) {
			q[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[k] && j < 150)
			q[j++] = udc[k++];
		q[j++] = '/';
		q[j++] = 's';
		q[j++] = 't';
		q[j++] = 'a';
		q[j++] = 't';
		q[j++] = 'e';
		q[j] = 0;
	}
	{
		char b[64];

		fd = sc4(SYS_openat, -100, (s64)q, O_RDONLY, 0);
		if (fd >= 0) {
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
	}

	/* ttyGS0 */
	step("ttyGS0", sc4(SYS_faccessat, -100, (s64)"/dev/ttyGS0", 0, 0));
	{
		s64 t = sc4(SYS_openat, -100, (s64)"/dev/ttyGS0", O_RDWR | O_NONBLOCK, 0);

		step("open GS", t);
		if (t >= 0) {
			sc3(SYS_write, t, (s64)"HELLO FROM THOR\r\n", 18);
			sc1(SYS_close, t);
			step("hello", 0);
		}
	}

dumplog:
	/* 内核日志 → +700 KiB（每个 slot 都写） */
	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd >= 0) {
		for (;;) {
			long room = LOGSZ - total;

			if (room > 16384)
				room = 16384;
			if (room <= 0)
				break;
			n = sc3(SYS_read, fd, (s64)(logb + total), room);
			if (n <= 0)
				break;
			total += n;
		}
		sc1(SYS_close, fd);
	}
	step("log bytes", total);
	{
		long len = (total + 4095) & ~4095L;
		s64 w = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);

		if (len < 4096)
			len = 4096;
		for (i = total; i < len; i++)
			logb[i] = 0;
		if (w >= 0) {
			for (i = 0; i < NSLOT; i++) {
				s64 off = MTD_BASE + (s64)i * SLOT_SIZE + L_OFF;

				if (sc3(SYS_lseek, w, off, 0) < 0)
					continue;
				sc3(SYS_write, w, (s64)logb, len);
			}
			sc1(SYS_fsync, w);
			sc1(SYS_close, w);
		}
	}

	step("DONE", 0);
	{
		s64 b = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

		if (b >= 0)
			sc3(SYS_write, b, (s64)"b", 1);
	}
	for (;;)
		slp_ms(1000);
}