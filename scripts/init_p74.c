/*
 * probe74: does a 512-byte WRITE + fsync actually hang?
 *
 * Trick: fork.  The CHILD performs the risky write+fsync, the PARENT sleeps
 * 40 s and then polls waitpid(WNOHANG).  If the child is stuck in D state the
 * parent still knows it and can report the result with sysrq "b", which needs
 * no console output and therefore cannot deadlock.
 *
 * Writes 512 bytes at byte offset 44040192 (mtdoops + 10 MiB), i.e. away from
 * the 4 KiB pattern region at 41943040 that p73 verified.
 *
 * Encoding (sysrq "b", measured overhead ~= 13.6 s):
 *   T=45    /dev/sda could not be opened
 *   T=90    child still alive after 40 s  -> write or fsync HUNG
 *   T=150   child exited with a non-zero status -> write/fsync returned error
 *   T=240   child exited cleanly -> write and fsync both returned success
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
#define SYS_clone     220
#define SYS_wait4     260
#define SYS_exit      93

#define O_RDONLY 0
#define O_RDWR   2
#define O_WRONLY 1
#define SEEK_SET 0

#define SIGCHLD    17
#define WNOHANG    1
#define EXIT_CODE(x) (((x) >> 8) & 0xff)

#define WR_OFF 44040192L

static u32 payload[128];
static int status_word;

static void slp(long sec)
{
	static long ts[2];

	ts[0] = sec;
	ts[1] = 0;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void _exit(int code)
{
	for (;;)
		sc1(SYS_exit, code);
}

static void child_work(void)
{
	s64 fd, n;
	int i;

	for (i = 0; i < 128; i++)
		payload[i] = 0xa5c33c5au;

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDWR, 0);
	if (fd < 0)
		_exit(10);
	if (sc3(SYS_lseek, fd, WR_OFF, SEEK_SET) < 0)
		_exit(11);
	n = sc3(SYS_write, fd, (s64)payload, 512);
	if (n != 512)
		_exit(12);
	n = sc1(SYS_fsync, fd);
	if (n < 0)
		_exit(13);
	sc1(SYS_close, fd);
	_exit(0);
}

void _start(void)
{
	s64 fd, n, T, pid, w;
	int can_open;

	sc2(SYS_mkdir, (s64)"/dev", 0755);
	sc5(SYS_mount, (s64)"devtmpfs", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc2(SYS_mkdir, (s64)"/proc", 0755);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);

	slp(20);

	fd = sc4(SYS_openat, -100, (s64)"/dev/sda", O_RDONLY, 0);
	can_open = (fd >= 0);
	if (can_open)
		sc1(SYS_close, fd);

	if (!can_open) {
		T = 45;
		goto report;
	}

	pid = sc5(SYS_clone, SIGCHLD, 0, 0, 0, 0);
	if (pid == 0)
		child_work();		/* never returns */
	if (pid < 0) {
		T = 150;
		goto report;
	}

	/* parent: give the child 40 s, then ask */
	slp(40);
	status_word = 0;
	w = sc4(SYS_wait4, pid, (s64)&status_word, WNOHANG, 0);

	if (w == 0) {
		/* child still there -> stuck in write() or fsync() */
		T = 90;
	} else if (w < 0) {
		T = 150;
	} else if (EXIT_CODE(status_word) == 0) {
		T = 240;
	} else {
		T = 150;
	}

report:
	{
		int rest = (int)T - 20;

		if (rest > 0)
			slp(rest);
	}
	n = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);
	if (n >= 0)
		sc3(SYS_write, n, (s64)"b", 1);

	for (;;)
		slp(3600);
}