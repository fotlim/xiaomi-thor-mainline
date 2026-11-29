/*
 * probe93: THE LOG CHANNEL.  Snapshot /dev/kmsg to the UFS in four segments
 * while the box is still alive, so whatever survives after the freeze can be
 * read from Android with plain `dd`.
 *
 * Layout inside the (16 MiB) mtdoops partition, byte offsets from the start
 * of /dev/sda:
 *
 *     LOG_BASE = 48365568  (last slot + 128 KiB, i.e. the slot Android JUST wrote)  3 x 512 KiB
 *     seg0 37748736 .. 38267903   snapshot at ~8 s
 *     seg1 38267904 .. 38792191   snapshot at ~13 s
 *     seg2 38792192 .. 39316479   snapshot at ~18 s
 *     seg3 39316480 .. 39840767   snapshot at ~23 s
 *
 * These stay clear of the pattern region at 41943040 (mtdoops + 8 MiB) and the
 * write-test region at 44040192 (mtdoops + 10 MiB).
 *
 * Finally sysrq "b" at T so the phone comes back to Android for the dd.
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

#define SYS_mkdir     34
#define SYS_mount     40
#define SYS_openat    56
#define SYS_close     57
#define SYS_lseek     62
#define SYS_read      63
#define SYS_write     64
#define SYS_fsync     82
#define SYS_nanosleep 101

#define O_RDONLY   0
#define O_RDWR     2
#define O_WRONLY   1
#define O_NONBLOCK 2048
#define SEEK_SET   0

#define LOG_BASE 48365568L
#define LOG_SEG  524288L
#define NSEG     3

static char lbuf[524288];

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

/* read everything currently in the kernel ring buffer, non-blocking */
static s64 slurp_kmsg(void)
{
	s64 fd, n, total = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0)
		return -1;

	while (total < LOG_SEG) {
		s64 room = LOG_SEG - total;

		if (room > 8192)
			room = 8192;
		n = sc3(SYS_read, fd, (s64)(lbuf + total), room);
		if (n <= 0)
			break;
		total += n;
	}
	sc1(SYS_close, fd);
	return total;
}

static int write_seg(int idx, s64 len)
{
	s64 fd, n;
	s64 off = LOG_BASE + (s64)idx * LOG_SEG;

	if (len <= 0)
		return -1;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0)
		return -1;
	if (sc3(SYS_lseek, fd, off, SEEK_SET) < 0) {
		sc1(SYS_close, fd);
		return -1;
	}
	len = (len + 511) & ~511L;
	n = sc3(SYS_write, fd, (s64)lbuf, len);
	if (n != len) {
		sc1(SYS_close, fd);
		return -1;
	}
	n = sc1(SYS_fsync, fd);
	sc1(SYS_close, fd);
	return n < 0 ? -1 : 0;
}

void _start(void)
{
	s64 n, T, total_bytes = 0, first_n = 0;
	int i, written = 0;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(8);

	for (i = 0; i < NSEG; i++) {
		n = slurp_kmsg();
		if (i == 0 && n > 0)
			first_n = n;
		if (n > 0) {
			if (write_seg(i, n) < 0)
				break;	/* storage died; keep the earlier segments */
			written++;
			total_bytes += n;
		}
		slp(5);
	}

	/*
	 * Report both "did the channel work" and "how much was in the log".
	 * On the broken 6.13-next kernel the ring buffer died at 0.23 s and
	 * held only ~23.6 KiB (326 records).  A working printk keeps growing
	 * well past that.
	 *
	 *   T=40    kmsg read ok, but <= 32 KiB   (same as the broken kernel)
	 *   T=80    kmsg read ok, 32..120 KiB     (printk recovering)
	 *   T=120   kmsg read ok, > 120 KiB       (printk fully working)
	 *   T=160   kmsg could not be read at all
	 */
	if (first_n <= 0 && total_bytes == 0)
		T = 160;
	else if (first_n <= 32768)
		T = 40;
	else if (first_n <= 122880)
		T = 80;
	else
		T = 120;
	{
		int rest = (int)T - 8 - 5 * NSEG;

		if (rest > 0)
			slp(rest);
	}

	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}