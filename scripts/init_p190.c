/*
 * probe186(NCM网卡+usb0静态IP+netcheck): p180 + ls/getdents64 p177 的 ramlog 改成"默认 dump 最新 16 KiB"（tail） p176 + ramlog [offset_kb]（分页 dump，每次 16 KiB，避免串口丢数据） p175 + ramlog 修正起始位置（pos<dsize 时从 0 开始） p174 + ramlog（dump 0xa7400000 的 RAM console 环形缓冲，按写入顺序） p173 + ramtext（从 ramoops DRAM 里把 pstore 控制台文本全 dump 出来） p172 + fbmap <hex>（mmap /dev/fb0 整屏填色 —— msm 的 fbdev 不支持 write，只支持 mmap） p171 + peek/poke <addr> [val]（直接读/写 32 位 MMIO，用 /dev/mem mmap） p170 + paint <hex>（整屏填一种颜色到 /dev/fb0，验证显示链路） p169 + write <path> <text>（往文件里写字符串，便于 echo 到 sysfs） p168 + 额外挂 debugfs（能看 /sys/kernel/debug/devices_deferred） 行式 console（重写 p143/p164 的字符式命令循环）
 *
 * 为什么要重写：字符式循环有个致命缺陷 —— 主机把 "f\n" 和路径分两批发过来时，
 * 如果两批恰好被同一次 read() 吃掉，路径里的字符就会被当成命令执行
 * （路径里有 'b' 就直接 sysrq-b 重启整机）。今天两次"读某个 sysfs 就整机重启"
 * 的假象就是这么来的。
 *
 * 现在改成：攒一整行，收到 '\n' 之后再解析（第一个空格前的词是命令，后面是参数）。
 *
 * 命令：
 *   h / help                     帮助
 *   v                            内核版本 + uptime + cmdline
 *   s                            读 /sys/class/udc 下那个设备的状态
 *   d                            列 /dev
 *   l                            /dev/kmsg 里能读多少条
 *   k                            把 /dev/kmsg 内容全吐出来
 *   p                            /proc/sys/kernel/printk
 *   c                            /proc/consoles
 *   cat <path>                   打文件内容；如果 path 是目录就列目录
 *   catf <path>                  同上，但 fork 子进程去读（读危险属性时用）
 *   ramoops                      扫 0xa7000000 里 Oops/BUG 关键字
 *   ramhead                      dump 0xa7000000 开头 200 字节 + 非零统计
 *   b                            sysrq-b 重启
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

#define SYS_clone      220
#define SYS_execve     221
#define SYS_dup3       24
#define SYS_mmap       222
#define SYS_wait4      260
#define SYS_exit       93
#define SYS_mkdirat    34
#define SYS_symlinkat  36
#define SYS_mount      40
#define SYS_openat     56
#define SYS_close      57
#define SYS_getdents64 61
#define SYS_lseek      62
#define SYS_read       63
#define SYS_write      64
#define SYS_fsync      82
#define SYS_nanosleep  101
#define SYS_finit_module 273
#define SYS_reboot     142
#define SYS_sync       81
#define SYS_chdir      49
#define SYS_chroot     51
#define MS_MOVE        8192
#define LOOP_SET_FD        0x4C00
#define LOOP_CTL_GET_FREE  0x4C82

#define AT_FDCWD (-100)
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_CREAT  0x40
#define O_NONBLOCK 0x800

#define RAMOOPS_BASE 0x900000000L
#define RAMOOPS_LEN  0x800000L

static s64 gfd = -1;

/* 供 cfgz 用：asm-generic termios（aarch64），NCCS=19 */
struct ktermios_dsh {
	unsigned int c_iflag, c_oflag, c_cflag, c_lflag;
	unsigned char c_line;
	unsigned char c_cc[19];
};

static int seq(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return *a == *b;
}

static void slp_ms(long ms)
{
	long ts[2];

	ts[0] = ms / 1000;
	ts[1] = (ms % 1000) * 1000000L;
	sc2(SYS_nanosleep, (s64)ts, 0);
}

static void put(const char *s);
static void putn(s64 v);
static void wait_bounded(s64 pid, int secs);

struct linux_dirent64 {
	u64 d_ino;
	s64 d_off;
	unsigned short d_reclen;
	unsigned char d_type;
	char d_name[];
};

static void put(const char *s)
{
	s64 l = 0;

	if (gfd < 0)
		return;
	while (s[l])
		l++;
	sc3(SYS_write, gfd, (s64)s, l);
}

static void puthex(u32 v)
{
	char b[11];
	int i;

	b[0] = '0'; b[1] = 'x';
	for (i = 0; i < 8; i++) {
		u32 d = (v >> ((7 - i) * 4)) & 0xf;

		b[2 + i] = d < 10 ? '0' + d : 'a' + d - 10;
	}
	b[10] = 0;
	put(b);
}

static void putn(s64 v)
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

/* Never let a wedged test binary hold the console forever. */
static void wait_bounded(s64 pid, int secs)
{
	long st = 0;
	int i;

	if (pid < 0) {
		put("[clone failed]\r\n");
		return;
	}
	for (i = 0; i < secs * 10; i++) {
		s64 r = sc4(SYS_wait4, pid, (s64)&st, 1, 0); /* WNOHANG */

		if (r == pid) {
			put("[wait status=");
			putn(st);
			put("]\r\n");
			return;
		}
		if (r < 0)
			break;
		slp_ms(100);
	}
	sc2(129 /* SYS_kill */, pid, 9);
	sc4(SYS_wait4, pid, (s64)&st, 0, 0);
	put("[timeout: test killed]\r\n");
}

static s64 mkdirat(const char *p)
{
	return sc3(SYS_mkdirat, AT_FDCWD, (s64)p, 0755);
}


#define SYS_ioctl 29
#define SYS_socket 198
#define SYS_connect 203
/* ===== 极简网络配置（ioctl）：给 USB RNDIS 的 usb0 配静态 IP ===== */
#define AF_INET_ 2
#define SOCK_DGRAM_ 2
#define SIOCGIFFLAGS   0x8913
#define SIOCSIFFLAGS   0x8914
#define SIOCSIFADDR    0x8916
#define SIOCSIFNETMASK 0x891c
#define SIOCADDRT      0x890B
#define IFF_UP_ 0x1
#define RTF_UP_ 0x1
#define RTF_GATEWAY_ 0x2

struct sa_in { unsigned short sin_family; unsigned short sin_port; unsigned int sin_addr; unsigned char pad[8]; };
struct ifrq { char name[16]; union { struct sa_in addr; short flags; char pad[24]; } u; };
struct sockaddr_ { unsigned short sa_family; char sa_data[14]; };
struct rtent {
	unsigned long rt_pad1;
	struct sockaddr_ rt_dst;
	struct sockaddr_ rt_gateway;
	struct sockaddr_ rt_genmask;
	unsigned short rt_flags;
	short rt_pad2;
	unsigned long rt_pad3;
	void *rt_pad4;
	short rt_metric;
	char *rt_dev;
	unsigned long rt_mtu;
	unsigned long rt_window;
	unsigned short rt_irtt;
};

static void memzero_(void *p, long n) { char *c = (char *)p; while (n-- > 0) *c++ = 0; }
static void strcpyn_(char *d, const char *s, int max) { int i = 0; while (s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static unsigned int ip4_(int a, int b, int c, int d)
{
	return (unsigned)(a & 0xff) | ((unsigned)(b & 0xff) << 8) | ((unsigned)(c & 0xff) << 16) | ((unsigned)(d & 0xff) << 24);
}

static int net_cfg_usb0(unsigned int ip, unsigned int mask, unsigned int gw)
{
	int fd = (int)sc3(SYS_socket, AF_INET_, SOCK_DGRAM_, 0);
	struct ifrq ifr;
	struct rtent rt;
	int r1, r2, r3, r4;

	if (fd < 0)
		return -1;

	memzero_(&ifr, sizeof(ifr));
	strcpyn_(ifr.name, "usb0", 16);
	ifr.u.addr.sin_family = AF_INET_;
	ifr.u.addr.sin_addr = ip;
	r1 = (int)sc3(SYS_ioctl, fd, SIOCSIFADDR, (s64)&ifr);

	memzero_(&ifr, sizeof(ifr));
	strcpyn_(ifr.name, "usb0", 16);
	ifr.u.addr.sin_family = AF_INET_;
	ifr.u.addr.sin_addr = mask;
	r2 = (int)sc3(SYS_ioctl, fd, SIOCSIFNETMASK, (s64)&ifr);

	memzero_(&ifr, sizeof(ifr));
	strcpyn_(ifr.name, "usb0", 16);
	sc3(SYS_ioctl, fd, SIOCGIFFLAGS, (s64)&ifr);
	ifr.u.flags = (short)(ifr.u.flags | IFF_UP_);
	r3 = (int)sc3(SYS_ioctl, fd, SIOCSIFFLAGS, (s64)&ifr);

	memzero_(&rt, sizeof(rt));
	rt.rt_dst.sa_family = AF_INET_;
	rt.rt_gateway.sa_family = AF_INET_;
	*(unsigned int *)(rt.rt_gateway.sa_data + 2) = gw;
	rt.rt_genmask.sa_family = AF_INET_;
	rt.rt_flags = RTF_UP_ | RTF_GATEWAY_;
	rt.rt_dev = (char *)"usb0";
	r4 = (int)sc3(SYS_ioctl, fd, SIOCADDRT, (s64)&rt);

	sc1(SYS_close, fd);
	return (r1 == 0 && r2 == 0 && r3 == 0) ? 0 : -2;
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

/* 读一个文件（或列目录）到串口上；forkit!=0 时在子进程里做 */
static void cat_path(const char *path, int forkit)
{
	static char buf[2048];
	static char db[2048];
	s64 pid, fd, n;

	if (!forkit) {
		fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
		if (fd < 0) {
			put("[open ");
			putn(fd);
			put("]\r\n");
			return;
		}
		n = sc3(SYS_getdents64, fd, (s64)db, 2047);
		if (n > 0) {
			long off = 0;

			put("[dir] ");
			while (off < n) {
				unsigned short rl = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (rl == 0)
					break;
				if (nm[0] != '.') {
					put(nm);
					put(" ");
				}
				off += rl;
			}
			put("\r\n");
			sc1(SYS_close, fd);
			return;
		}
		for (;;) {
			n = sc3(SYS_read, fd, (s64)buf, 2047);
			if (n < 0) {
				put("[read ");
				putn(n);
				put("]\r\n");
				break;
			}
			if (n == 0)
				break;
			buf[n] = 0;
			sc3(SYS_write, gfd, (s64)buf, n);
		}
		sc1(SYS_close, fd);
		return;
	}

	pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
	if (pid == 0) {
		s64 cf = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
		long long tot = 0;

		if (cf >= 0) {
			for (;;) {
				s64 r = sc3(SYS_read, cf, (s64)buf, 2047);

				if (r <= 0)
					break;
				tot += r;
			}
			sc1(SYS_close, cf);
			put("[child read ");
			putn(tot);
			put(" bytes]\r\n");
		} else {
			put("[child open ");
			putn(cf);
			put("]\r\n");
		}
		sc1(SYS_exit, 0);
		for (;;)
			slp_ms(1000);
	} else {
		long st = 0;

		sc4(SYS_wait4, -1, (s64)&st, 0, 0);
		put("[child done status=");
		putn(st);
		put("]\r\n");
	}
}

static void do_version(void)
{
	static char b[512];
	s64 fd, n;

	fd = sc4(SYS_openat, -100, (s64)"/proc/version", O_RDONLY, 0);
	if (fd >= 0) {
		n = sc3(SYS_read, fd, (s64)b, 500);
		sc1(SYS_close, fd);
		if (n > 0) {
			b[n] = 0;
			put(b);
			put("\r\n");
		}
	}
	fd = sc4(SYS_openat, -100, (s64)"/proc/uptime", O_RDONLY, 0);
	if (fd >= 0) {
		n = sc3(SYS_read, fd, (s64)b, 500);
		sc1(SYS_close, fd);
		if (n > 0) {
			b[n] = 0;
			put("uptime: ");
			put(b);
			put("\r\n");
		}
	}
	fd = sc4(SYS_openat, -100, (s64)"/proc/cmdline", O_RDONLY, 0);
	if (fd >= 0) {
		n = sc3(SYS_read, fd, (s64)b, 500);
		sc1(SYS_close, fd);
		if (n > 0) {
			b[n] = 0;
			put("cmdline: ");
			put(b);
			put("\r\n");
		}
	}
}

static void do_state(void)
{
	static char b[256];
	char path[160];
	s64 fd, n;
	int i = 0, k = 0;
	const char *base = "/sys/class/udc/";

	/* 找一个 udc 名字，再拼 /state */
	fd = sc4(SYS_openat, -100, (s64)"/sys/class/udc", O_RDONLY, 0);
	if (fd < 0) {
		put("[no /sys/class/udc]\r\n");
		return;
	} else {
		static char db[1024];
		s64 dn = sc3(SYS_getdents64, fd, (s64)db, 1023);

		sc1(SYS_close, fd);
		if (dn <= 0) {
			put("[udc empty]\r\n");
			return;
		}
		{
			long off = 0;

			while (off < dn) {
				unsigned short rl = *(unsigned short *)(db + off + 16);
				char *nm = db + off + 19;

				if (rl == 0)
					break;
				if (nm[0] != '.') {
					while (base[i]) {
						path[i] = base[i];
						i++;
					}
					k = 0;
					while (nm[k] && i < 150) {
						path[i] = nm[k];
						i++;
						k++;
					}
					path[i] = 0;
					put("udc=");
					put(nm);
					put(" state=");
					break;
				}
				off += rl;
			}
		}
		if (!i) {
			put("[no entry]\r\n");
			return;
		}
	}
	{
		int j = 0;

		while (path[j])
			j++;
		path[j] = '/';
		path[j + 1] = 's';
		path[j + 2] = 't';
		path[j + 3] = 'a';
		path[j + 4] = 't';
		path[j + 5] = 'e';
		path[j + 6] = 0;
	}
	fd = sc4(SYS_openat, -100, (s64)path, O_RDONLY, 0);
	if (fd < 0) {
		put("[state ");
		putn(fd);
		put("]\r\n");
		return;
	}
	n = sc3(SYS_read, fd, (s64)b, 250);
	sc1(SYS_close, fd);
	if (n > 0) {
		int q;

		b[n] = 0;
		for (q = 0; q < n; q++)
			if (b[q] == '\n')
				b[q] = ' ';
		put(b);
	}
	put("\r\n");
}

static int khas(const char *s, s64 n, const char *nd)
{
	s64 nl = 0, i, j;

	while (nd[nl])
		nl++;
	for (i = 0; i + nl <= n; i++) {
		j = 0;
		while (j < nl && s[i + j] == nd[j])
			j++;
		if (j == nl)
			return 1;
	}
	return 0;
}

static void do_kmsg(void)
{
	static char b[1024];
	s64 fd, n, total = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		put("[no /dev/kmsg]\r\n");
		return;
	}
	for (;;) {
		n = sc3(SYS_read, fd, (s64)b, 1023);
		if (n <= 0)
			break;
		total += n;
		if (khas(b, n, "thor-") || khas(b, n, "panel-xiaomi") ||
		    khas(b, n, "msm_dpu") || khas(b, n, "msm_dsi") ||
		    khas(b, n, "underrun") || khas(b, n, "dsi-err") ||
		    khas(b, n, "battmgr") || khas(b, n, "glink") ||
		    khas(b, n, "qmi") || khas(b, n, "power_supply") ||
		    khas(b, n, "geni") || khas(b, n, "894000") ||
		    khas(b, n, "qup") || khas(b, n, "fts5") || khas(b, n, "spi0.") ||
		    khas(b, n, "bluetooth") || khas(b, n, "hci") ||
		    khas(b, n, "qca") || khas(b, n, "serdev") ||
		    khas(b, n, "q6apm") || khas(b, n, "qcom-apm") || khas(b, n, "asoc") ||
		    khas(b, n, "GRAPH_OPEN") || khas(b, n, "tdm_ibit") ||
		    khas(b, n, "PUP dump") ||
		    khas(b, n, "cs35l41") || khas(b, n, "soc_pcm") ||
		    khas(b, n, "dpcm") || khas(b, n, "MultiMedia") ||
		    khas(b, n, "DSP returned") ||
		    khas(b, n, "linkdai: match") || khas(b, n, "linkdai: skip") ||
		    khas(b, n, "linkdai: widget=MultiMedia") ||
		    khas(b, n, "bound ae94000"))
			sc3(SYS_write, gfd, (s64)b, n);
		if (total > 64000000)
			break;
	}
	sc1(SYS_close, fd);
	put("\r\n[kmag done total=");
	putn(total);
	put("]\r\n");
}

static void do_kall(void)
{
	static char b[1024];
	s64 fd, n, total = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		put("[no /dev/kmsg]\r\n");
		return;
	}
	for (;;) {
		n = sc3(SYS_read, fd, (s64)b, 1023);
		if (n <= 0)
			break;
		total += n;
		sc3(SYS_write, gfd, (s64)b, n);
		if (total > 2000000)
			break;
	}
	sc1(SYS_close, fd);
	put("\r\n[kall done total=");
	putn(total);
	put("]\r\n");
}

static void do_ring(void)
{
	static char b[1024];
	s64 fd, n, total = 0;
	long lines = 0;

	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		put("[no /dev/kmsg]\r\n");
		return;
	}
	for (;;) {
		long q;

		n = sc3(SYS_read, fd, (s64)b, 1023);
		if (n <= 0)
			break;
		total += n;
		for (q = 0; q < n; q++)
			if (b[q] == '\n')
				lines++;
	}
	sc1(SYS_close, fd);
	put("ring bytes=");
	putn(total);
	put(" lines=");
	putn(lines);
	put("\r\n");
}

static void do_ramoops(void)
{
	static const char *keys[5] = {
		"Oops", "BUG:", "Unable to handle", "Internal error", "kernel BUG at"
	};
	s64 mf = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	char *base;
	s64 mp;

	if (mf < 0) {
		put("[no /dev/mem]\r\n");
		return;
	}
	mp = sc6(SYS_mmap, 0, RAMOOPS_LEN, 3, 1, mf, RAMOOPS_BASE);
	if (mp < 0 && mp > -4096) {
		put("[mmap ");
		putn(mp);
		put("]\r\n");
		sc1(SYS_close, mf);
		return;
	}
	base = (char *)mp;
	{
		long i, hits = 0;

		for (i = 0; i < RAMOOPS_LEN - 8 && hits < 6; i++) {
			int kk, hit = 0;

			if (base[i] < 'A' || base[i] > 'z')
				continue;
			for (kk = 0; kk < 5; kk++) {
				const char *s = keys[kk];
				int j = 0;

				while (s[j] && base[i + j] == s[j])
					j++;
				if (!s[j]) {
					hit = 1;
					break;
				}
			}
			if (hit) {
				long st = i, en, q;

				while (st > 0 && base[st - 1] != '\n' && i - st < 200)
					st--;
				en = i;
				while (en < RAMOOPS_LEN && en - st < 1400) {
					if (base[en] == 0)
						break;
					en++;
				}
				put("\r\n--- hit ---\r\n");
				for (q = st; q < en; q++) {
					char ch = base[q];

					if (ch == 0)
						break;
					if (ch == '\n')
						ch = '\r';
					sc3(SYS_write, gfd, (s64)&ch, 1);
				}
				put("\r\n");
				hits++;
				i = en;
			}
		}
		put("hits=");
		putn(hits);
		put("\r\n");
	}
	sc1(SYS_close, mf);
}

static void do_ramhead(void)
{
	s64 mf = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	char *base;
	s64 mp;

	if (mf < 0) {
		put("[no /dev/mem]\r\n");
		return;
	}
	mp = sc6(SYS_mmap, 0, 0x1000, 3, 1, mf, RAMOOPS_BASE);
	if (mp < 0 && mp > -4096) {
		put("[mmap ");
		putn(mp);
		put("]\r\n");
		sc1(SYS_close, mf);
		return;
	}
	base = (char *)mp;
	{
		long q, nz = 0;

		for (q = 0; q < 0x1000; q++)
			if (base[q])
				nz++;
		put("nonzero(4k)=");
		putn(nz);
		put("\r\n");
		for (q = 0; q < 200; q++) {
			char ch = base[q];

			if (ch == 0)
				ch = '.';
			if (ch == '\n')
				ch = '|';
			sc3(SYS_write, gfd, (s64)&ch, 1);
		}
		put("\r\n");
	}
	sc1(SYS_close, mf);
}

/* ---- 阶段 1.2：持久根 cust(ext4 明文) -> losetup(thor-rootfs.img) -> /newroot ---- */
static s64 openat_(const char *p, int fl)
{
	return sc4(SYS_openat, AT_FDCWD, (s64)p, fl, 0);
}

static void mk_dev_loop(char *buf, int n)
{
	const char *pre = "/dev/loop";
	int i = 0, k = 0;
	int d[12];

	while (pre[i]) {
		buf[i] = pre[i];
		i++;
	}
	if (n <= 0) {
		buf[i++] = '0';
		buf[i] = 0;
		return;
	}
	while (n > 0 && k < 12) {
		d[k++] = n % 10;
		n /= 10;
	}
	while (k > 0)
		buf[i++] = (char)('0' + d[--k]);
	buf[i] = 0;
}

static int do_mountroot(void)
{
	s64 lc, lf, bf, r, n;
	char ldp[32];
	int t;

	for (t = 0; t < 3; t++) {
		mkdirat("/cust");
		mkdirat("/newroot");
		r = sc5(SYS_mount, (s64)"/dev/sda27", (s64)"/cust",
			(s64)"ext4", 0, 0);
		if (r == 0)
			break;
		put("[mountroot] mount cust fail=");
		putn(r);
		put(" pass ");
		putn(t + 1);
		put("/3\r\n");
		slp_ms(500);
	}
	if (t >= 3) {
		put("[mountroot] give up (cust mount failed 3x) -> stay in debug shell\r\n");
		return -1;
	}
	put("[mountroot] cust mounted on /cust\r\n");

	n = 0;
	lc = openat_("/dev/loop-control", O_RDWR);
	if (lc >= 0) {
		n = sc3(SYS_ioctl, lc, LOOP_CTL_GET_FREE, 0);
		sc1(SYS_close, lc);
		if (n < 0)
			n = 0;
	}
	mk_dev_loop(ldp, (int)n);
	put("[mountroot] loopdev=");
	put(ldp);
	put("\r\n");

	lf = openat_(ldp, O_RDWR);
	bf = openat_("/cust/thor-rootfs.img", O_RDWR);
	if (lf < 0 || bf < 0) {
		put("[mountroot] open fail lf=");
		putn(lf);
		put(" bf=");
		putn(bf);
		put("\r\n");
		if (lf >= 0)
			sc1(SYS_close, lf);
		if (bf >= 0)
			sc1(SYS_close, bf);
		return -2;
	}
	r = sc3(SYS_ioctl, lf, LOOP_SET_FD, bf);
	put("[mountroot] LOOP_SET_FD=");
	putn(r);
	put("\r\n");
	sc1(SYS_close, bf);
	sc1(SYS_close, lf);
	if (r < 0)
		return -3;

	r = sc5(SYS_mount, (s64)ldp, (s64)"/newroot", (s64)"ext4", 0, 0);
	put("[mountroot] mount /newroot=");
	putn(r);
	put("\r\n");
	if (r != 0)
		return -4;

	put("[mountroot] OK: persistent root mounted on /newroot (empty ext4 image is expected at stage 1)\r\n");
	return 0;
}

static void do_switchroot(void)
{
	s64 fd, r;

	fd = openat_("/newroot/sbin/init", O_RDONLY);
	if (fd < 0) {
		put("[switchroot] /newroot/sbin/init missing (Arch not installed yet) -> keep debug shell (escape path)\r\n");
		return;
	}
	sc1(SYS_close, fd);

	r = sc1(SYS_chroot, (s64)"/newroot");
	put("[switchroot] chroot=");
	putn(r);
	put("\r\n");
	if (r != 0)
		return;
	sc1(SYS_chdir, (s64)"/");
	{
		char *av[2];
		char *ep[1];

		av[0] = (char *)"/sbin/init";
		av[1] = 0;
		ep[0] = 0;
		sc3(SYS_execve, (s64)"/sbin/init", (s64)av, (s64)ep);
	}
	put("[switchroot] execve /sbin/init failed\r\n");
}

static void do_tail(const char *path, long n)
{
	static char buf[1024];
	s64 fd, sz, r;

	fd = openat_(path, O_RDONLY);
	if (fd < 0) {
		put("[open ");
		putn(fd);
		put("]\r\n");
		return;
	}
	sz = sc3(SYS_lseek, fd, 0, 2);	/* SEEK_END */
	if (sz < 0) {
		put("[lseek ");
		putn(sz);
		put("]\r\n");
		sc1(SYS_close, fd);
		return;
	}
	if (n <= 0 || n > 65536)
		n = 8192;
	if (sz > n)
		sc3(SYS_lseek, fd, sz - n, 0);
	else
		sc3(SYS_lseek, fd, 0, 0);
	put("[tail ");
	put(path);
	put(" size=");
	putn(sz);
	put(" ->]\r\n");
	for (;;) {
		r = sc3(SYS_read, fd, (s64)buf, 1024);
		if (r <= 0)
			break;
		sc3(SYS_write, gfd, (s64)buf, r);
	}
	sc1(SYS_close, fd);
	put("\r\n[end]\r\n");
}

static void do_ramfind(const char *needle)
{
	s64 mf, mp;
	char *b;
	long i, nl = 0, hits = 0;

	while (needle[nl])
		nl++;
	if (nl <= 0) {
		put("[usage: ramfind <text>]\r\n");
		return;
	}
	mf = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
	put("[ramfind ");
	put(needle);
	put("] mem=");
	putn(mf);
	if (mf < 0) {
		put("\r\n");
		return;
	}
	mp = sc6(SYS_mmap, 0, RAMOOPS_LEN, 3, 1, mf, RAMOOPS_BASE);
	put(" mmap=");
	putn(mp);
	put("\r\n");
	if (mp > 0 || mp < -4096) {
		b = (char *)mp;
		for (i = 0; i < RAMOOPS_LEN - nl; i++) {
			long j = 0;

			while (j < nl && b[i + j] == needle[j])
				j++;
			if (j == nl) {
				put("hit @0x");
				puthex((u32)(RAMOOPS_BASE + i));
				put("\r\n");
				if (++hits >= 8)
					break;
			}
		}
		put("hits=");
		putn(hits);
		put("\r\n");
	}
	sc1(SYS_close, mf);
}

static void do_arch(void)
{
	if (do_mountroot() != 0)
		return;

	mkdirat("/run");
	mkdirat("/newroot/dev");
	mkdirat("/newroot/proc");
	mkdirat("/newroot/sys");
	mkdirat("/newroot/run");
	/* bind 而不是 move：即使 exec 失败，老 root 的 /dev 仍在 */
	sc5(SYS_mount, (s64)"/dev", (s64)"/newroot/dev", 0, 4096, 0);
	sc5(SYS_mount, (s64)"/proc", (s64)"/newroot/proc", 0, 4096, 0);
	sc5(SYS_mount, (s64)"/sys", (s64)"/newroot/sys", 0, 4096, 0);
	sc5(SYS_mount, (s64)"/run", (s64)"/newroot/run", 0, 4096, 0);

	/* switch_root 语义：把 /newroot(loop ext4) MS_MOVE 到 /，再 chroot(".")，
	 * 使进程 fs_root 与 mount-ns root 对齐，解除 current_chrooted() 导致的
	 * unshare(CLONE_NEWUSER) EPERM（Steam 需要非特权 userns）。 */
	put("[arch] switch_root /newroot (MS_MOVE) -> /thorinit\r\n");
	sc1(SYS_chdir, (s64)"/newroot");
	sc5(SYS_mount, (s64)".", (s64)"/", 0, 8192 /* MS_MOVE */, 0);
	sc1(SYS_chroot, (s64)".");
	sc1(SYS_chdir, (s64)"/");

	sc3(SYS_dup3, gfd, 0, 0);
	sc3(SYS_dup3, gfd, 1, 0);
	sc3(SYS_dup3, gfd, 2, 0);
	/* 优先用极简 PID1 回收器（/thorinit）拉起交互 shell，避免 bash 当 PID1 卡死 */
	{
		char *a2[2];
		char *e2[4];

		a2[0] = (char *)"/thorinit";
		a2[1] = 0;
		e2[0] = (char *)"TERM=dumb";
		e2[1] = (char *)"PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin";
		e2[2] = (char *)"HOME=/root";
		e2[3] = 0;
		sc3(SYS_execve, (s64)"/thorinit", (s64)a2, (s64)e2);
		put("[arch] /thorinit exec failed, fallback /bin/bash\r\n");
	}
	{
		char *av[3];
		char *ep[3];

		av[0] = (char *)"/bin/bash";
		av[1] = (char *)"-i";
		av[2] = 0;
		ep[0] = (char *)"TERM=dumb";
		ep[1] = (char *)"PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin";
		ep[2] = 0;
		sc3(SYS_execve, (s64)"/bin/bash", (s64)av, (s64)ep);
	}
	put("[arch] execve /bin/bash failed\r\n");
}

static void do_kgrep(const char *needle)
{
	static char b[1024];
	s64 fd, n, total = 0, hits = 0;

	if (!needle[0]) {
		put("[usage: kgrep <text>]\r\n");
		return;
	}
	fd = sc4(SYS_openat, -100, (s64)"/dev/kmsg", O_RDONLY | O_NONBLOCK, 0);
	if (fd < 0) {
		put("[no /dev/kmsg]\r\n");
		return;
	}
	for (;;) {
		n = sc3(SYS_read, fd, (s64)b, 1023);
		if (n <= 0)
			break;
		total += n;
		if (khas(b, n, needle)) {
			sc3(SYS_write, gfd, (s64)b, n);
			hits++;
		}
	}
	sc1(SYS_close, fd);
	put("\r\n[kgrep total=");
	putn(total);
	put(" hits=");
	putn(hits);
	put("]\r\n");
}

void _start(void)
{
	static char line[240];
	int ll = 0;
	char udc[64];
	int tries, i;

	mkdirat("/dev");
	mkdirat("/proc");
	mkdirat("/sys");
	sc5(SYS_mount, (s64)"dev", (s64)"/dev", (s64)"devtmpfs", 0, 0);
	sc5(SYS_mount, (s64)"proc", (s64)"/proc", (s64)"proc", 0, 0);
	sc5(SYS_mount, (s64)"sysfs", (s64)"/sys", (s64)"sysfs", 0, 0);
	mkdirat("/sys/kernel/config");
	sc5(SYS_mount, (s64)"configfs", (s64)"/sys/kernel/config", (s64)"configfs", 0, 0);
	mkdirat("/sys/kernel/debug");
	sc5(SYS_mount, (s64)"debugfs", (s64)"/sys/kernel/debug", (s64)"debugfs", 0, 0);
	/* pstorefs：ramoops 已注册，但需用户态挂上才能看到 console-ramoops-0 等 */
	mkdirat("/sys/fs/pstore");
	sc5(SYS_mount, (s64)"pstore", (s64)"/sys/fs/pstore", (s64)"pstore", 0, 0);

	/* gadget */
	udc[0] = 0;
	for (tries = 0; tries < 80; tries++) {
		s64 fd = sc4(SYS_openat, -100, (s64)"/sys/class/udc", O_RDONLY, 0);

		if (fd >= 0) {
			static char db[1024];
			s64 dn = sc3(SYS_getdents64, fd, (s64)db, 1023);

			sc1(SYS_close, fd);
			if (dn > 0) {
				long off = 0;

				while (off < dn) {
					unsigned short rl = *(unsigned short *)(db + off + 16);
					char *nm = db + off + 19;
					int k = 0;

					if (rl == 0)
						break;
					if (nm[0] != '.') {
						while (nm[k] && k < 60) {
							udc[k] = nm[k];
							k++;
						}
						udc[k] = 0;
						break;
					}
					off += rl;
				}
			}
		}
		if (udc[0])
			break;
		slp_ms(500);
	}
	if (!udc[0]) {
		/* 没有 UDC：直接把 init 挂住，等看门狗 */
		for (;;)
			slp_ms(1000);
	}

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

	/* ---- NCM：USB 网卡（Windows 11 原生支持；RNDIS 已从 Win11 移除）---- */
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0");
	wf("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0/dev_addr", "02:11:22:33:44:55");
	wf("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0/host_addr", "02:11:22:33:44:66");
	mkdirat("/sys/kernel/config/usb_gadget/g1/os_desc");
	wf("/sys/kernel/config/usb_gadget/g1/os_desc/use", "1");
	wf("/sys/kernel/config/usb_gadget/g1/os_desc/b_vendor_code", "0xcd");
	wf("/sys/kernel/config/usb_gadget/g1/os_desc/qw_sign", "MSFT100");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0/os_desc");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0/os_desc/interface.ncm");
	wf("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0/os_desc/interface.ncm/compatible_id", "WINNCM");
	wf("/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0/os_desc/interface.ncm/sub_compatible_id", "5162001");
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/ncm.usb0",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/rndis.usb0");
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/os_desc/c.1");

	wf("/sys/kernel/config/usb_gadget/g1/UDC", udc);

	{
		char sc[200];
		int j = 0, k = 0;

		while ("/sys/class/udc/"[j]) {
			sc[j] = "/sys/class/udc/"[j];
			j++;
		}
		while (udc[k])
			sc[j++] = udc[k++];
		{
			const char *suf = "/soft_connect";
			int m = 0;

			while (suf[m])
				sc[j++] = suf[m++];
		}
		sc[j] = 0;
		wf(sc, "connect");
	}

	/* 等 /dev/ttyGS0 */
	gfd = -1;
	for (tries = 0; tries < 80; tries++) {
		gfd = sc4(SYS_openat, -100, (s64)"/dev/ttyGS0", O_RDWR | O_NONBLOCK, 0);
		if (gfd >= 0)
			break;
		slp_ms(200);
	}
	if (gfd < 0)
		for (;;)
			slp_ms(1000);

	/* 等 usb0 出现，配置静态 IP（配合 Windows ICS：host 192.168.137.1） */
	{
		int t2, rr = -99;
		for (t2 = 0; t2 < 60; t2++) {
			s64 f2 = sc4(SYS_openat, -100, (s64)"/sys/class/net/usb0/operstate", O_RDONLY, 0);
			if (f2 >= 0) { sc1(SYS_close, f2); break; }
			slp_ms(200);
		}
		rr = net_cfg_usb0(ip4_(192,168,42,2), ip4_(255,255,255,0), ip4_(192,168,42,1));
		put("[net] usb0 cfg ret=");
		putn(rr);
		put("\r\n");
	}

	/* ---- one-shot auto suspend test (only when cmdline contains "autosusp") ---- */
	{
		s64 cf = sc4(SYS_openat, -100, (s64)"/proc/cmdline", O_RDONLY, 0);
		static char cb[1024];
		s64 cn = -1;
		int autot = 0;

		if (cf >= 0) { cn = sc3(SYS_read, cf, (s64)cb, sizeof(cb) - 1); sc1(SYS_close, cf); }
		if (cn > 0) { cb[cn] = 0; if (khas(cb, cn, "autosusp")) autot = 1; }
		if (autot) {
			s64 f, w;
			long i;
			static u32 arow[1440];
			put("[autosusp] booted: BLUE=ready, unplug USB within 15s\r\n");
			f = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
			if (f >= 0) { for (i = 0; i < 1440; i++) arow[i] = 0xff0000ffu; for (i = 0; i < 3200; i++) { w = sc3(SYS_write, f, (s64)arow, 1440*4); if (w != 1440*4) break; } sc1(SYS_close, f); }
			slp_ms(15000);
			f = sc4(SYS_openat, -100, (s64)"/sys/power/pm_async", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"0", 1); sc1(SYS_close, f); }
			f = sc4(SYS_openat, -100, (s64)"/sys/module/kernel/parameters/initcall_debug", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"1", 1); sc1(SYS_close, f); }
			f = sc4(SYS_openat, -100, (s64)"/sys/power/pm_test", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"devices", 7); sc1(SYS_close, f); }
			put("[autosusp] freeze(devices)...\r\n");
			f = sc4(SYS_openat, -100, (s64)"/sys/power/state", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"freeze", 6); sc1(SYS_close, f); }
			put("[autosusp] RESUMED -> paint GREEN\r\n");
			f = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
			if (f >= 0) { for (i = 0; i < 1440; i++) arow[i] = 0xff00ff00u; for (i = 0; i < 3200; i++) { w = sc3(SYS_write, f, (s64)arow, 1440*4); if (w != 1440*4) break; } sc1(SYS_close, f); }
		}
	}

	put("\r\n=== THOR mainline console (line mode) ===\r\n");
	put("udc=");
	put(udc);
	put("  h=help\r\n");
	put("thor> ");

	for (;;) {
		char c;
		s64 r = sc3(SYS_read, gfd, (s64)&c, 1);

		if (r != 1) {
			slp_ms(20);
			continue;
		}
		if (c == '\r')
			continue;
		if (c != '\n') {
			if (ll < 230)
				line[ll++] = c;
			continue;
		}

		/* 收到一整行 */
		line[ll] = 0;
		if (ll == 0) {
			put("thor> ");
			continue;
		}

		/* 解析：第一个空格分开命令和参数 */
		{
			char *arg = line;
			int cmdlen = 0;

			while (arg[cmdlen] && arg[cmdlen] != ' ')
				cmdlen++;
			if (arg[cmdlen] == ' ') {
				arg[cmdlen] = 0;
				arg = arg + cmdlen + 1;
			} else {
				arg = arg + cmdlen;	/* 指向 '\0' */
			}

			if (!cmdlen) {
				put("thor> ");
				continue;
			}

			if (seq(line, "h") || seq(line, "help")) {
				put("h v s d l k p c b\r\ncat <path>   (file or dir)\r\ncatf <path>  (in child)\r\nramoops / ramhead\r\nkall         (dump all kmsg)\r\naud          (load fastrpc.ko + start adsprpcd audiopd)\r\nq6load       (load QDSP6/APR module set)\r\nfrhc         (fastrpc-healthcheck)\r\nmix          (list ALSA controls)\r\nmixon        (enable AudioReach mixer routes)\r\ntone         (play /test-tone.wav)\r\ntone24       (play S24_LE 24-in-32 tone)\r\nwlan         (bring up wlan0 + nl80211 scan)\r\nfb           (reboot)\r\nmountroot    (mount cust ext4 -> losetup thor-rootfs.img -> /newroot)\r\nswitchroot   (chroot /newroot + exec /sbin/init; keeps shell if missing)\r\narch         (mountroot + bind dev/proc/sys/run + chroot /newroot -> /bin/bash)\r\nsync         (fsync/sync)\r\nmkdir <path> (create dir)\r\ntail <path> [bytes] (read file tail, default 8K)\r\nramfind <text> (search ramoops region for ASCII text)\r\nkgrep <text> (print matching lines from /dev/kmsg)\r\nreb          (normal reboot to Android)\r\n");
			} else if (seq(line, "v")) {
				do_version();
			} else if (seq(line, "s")) {
				do_state();
			} else if (seq(line, "d")) {
				cat_path("/dev", 0);
			} else if (seq(line, "l")) {
				do_ring();
			} else if (seq(line, "k")) {
				do_kmsg();
			} else if (seq(line, "kall")) {
				do_kall();
			} else if (seq(line, "p")) {
				cat_path("/proc/sys/kernel/printk", 0);
			} else if (seq(line, "c")) {
				cat_path("/proc/consoles", 0);
			} else if (seq(line, "b")) {
				s64 bf = sc4(SYS_openat, -100, (s64)"/proc/sysrq-trigger", O_WRONLY, 0);

				put("bye\r\n");
				if (bf >= 0)
					sc3(SYS_write, bf, (s64)"b", 1);
			} else if (seq(line, "write")) {
				/* write <path> <text>：把 text 写到 path（相当于 echo text > path）*/
				char wpath[200];
				int wl = 0, wp = 0;

				while (arg[wp] && arg[wp] != ' ' && wl < 190)
					wpath[wl++] = arg[wp++];
				wpath[wl] = 0;
				while (arg[wp] == ' ')
					wp++;
				if (wl > 0 && arg[wp]) {
					s64 wf = sc4(SYS_openat, -100, (s64)wpath, O_WRONLY | O_CREAT, 0644);
					s64 wr = -1, ln = 0;

					while (arg[wp + ln])
						ln++;
					if (wf >= 0) {
						wr = sc3(SYS_write, wf, (s64)(arg + wp), ln);
						sc1(SYS_close, wf);
					}
					put("[write ");
					put(wpath);
					put(" = ");
					putn(wr);
					put("]\r\n");
				} else {
					put("[usage: write <path> <text>]\r\n");
				}
			} else if (seq(line, "paint")) {
				/* paint <RRGGBB>：把整个 /dev/fb0 填成这个颜色（XRGB8888）*/
				unsigned int col = 0;
				int q = 0, ok = 0;
				s64 fd, i;
				u32 px;

				while (arg[q]) {
					char ch = arg[q++];
					unsigned int v;

					if (ch >= '0' && ch <= '9') v = ch - '0';
					else if (ch >= 'a' && ch <= 'f') v = ch - 'a' + 10;
					else if (ch >= 'A' && ch <= 'F') v = ch - 'A' + 10;
					else { ok = 0; break; }
					col = (col << 4) | v;
					ok = 1;
				}
				px = 0xff000000u | (col & 0x00ffffffu);
				fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
				put("[paint ");
				putn(col);
				put(" fb0=");
				putn(fd);
				if (fd >= 0) {
					static u32 row[1440];
					long n = 0;

					for (i = 0; i < 1440; i++)
						row[i] = px;
					for (i = 0; i < 3200; i++) {
						s64 w = sc3(SYS_write, fd, (s64)row, 1440 * 4);

						if (w != 1440 * 4)
							break;
						n++;
					}
					put(" rows=");
					putn(n);
					sc1(SYS_close, fd);
				}
				put("]\r\n");
			} else if (seq(line, "peek") || seq(line, "poke")) {
				/* peek <addr> / poke <addr> <val>：32 位 MMIO 读/写 */
				unsigned long a = 0, v = 0;
				int q = 0, ok = 1, wr = (line[0] == 'p' && line[1] == 'o');
				s64 mf, mp;

				while (arg[q]) {
					char ch = arg[q++];
					unsigned long d;

					if (ch == ' ') break;
					if (ch >= '0' && ch <= '9') d = ch - '0';
					else if (ch >= 'a' && ch <= 'f') d = ch - 'a' + 10;
					else if (ch >= 'A' && ch <= 'F') d = ch - 'A' + 10;
					else { ok = 0; break; }
					a = (a << 4) | d;
				}
				if (wr) {
					while (arg[q] == ' ') q++;
					while (arg[q]) {
						char ch = arg[q++];
						unsigned long d;

						if (ch >= '0' && ch <= '9') d = ch - '0';
						else if (ch >= 'a' && ch <= 'f') d = ch - 'a' + 10;
						else if (ch >= 'A' && ch <= 'F') d = ch - 'A' + 10;
						else { ok = 0; break; }
						v = (v << 4) | d;
					}
				}
				mf = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
				put("[");
				put(wr ? "poke " : "peek ");
				put("mem=");
				putn(mf);
				if (mf >= 0 && ok) {
					unsigned long page = a & ~0xffful;

					mp = sc6(SYS_mmap, 0, 0x1000, 3, 1, mf, (s64)page);
					put(" map=");
					putn(mp);
					if (mp > 0 || mp < -4096) {
						volatile u32 *p = (volatile u32 *)(mp + (a - page));

						if (wr) {
							p[0] = (u32)v;
							(void)p[0];
							put(" wrote=");
							putn(v);
						}
						put(" val=");
						putn(p[0]);
					}
					sc1(SYS_close, mf);
				}
				put("]\r\n");
			} else if (seq(line, "fbmap")) {
				/* fbmap <RRGGBB>：mmap /dev/fb0 然后整屏填色（msm 的 fbdev write() 会失败，只能 mmap）*/
				unsigned int col = 0;
				int q = 0, ok = 0;
				s64 fd, mp;
				u32 px;
				long i, n;

				while (arg[q]) {
					char ch = arg[q++];
					unsigned int v;

					if (ch >= '0' && ch <= '9') v = ch - '0';
					else if (ch >= 'a' && ch <= 'f') v = ch - 'a' + 10;
					else if (ch >= 'A' && ch <= 'F') v = ch - 'A' + 10;
					else { ok = 0; break; }
					col = (col << 4) | v;
					ok = 1;
				}
				px = 0xff000000u | (col & 0x00ffffffu);
				fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
				put("[fbmap ");
				putn(col);
				put(" fb0=");
				putn(fd);
				if (fd >= 0) {
					n = 1440L * 3200L * 4L;
					mp = sc6(SYS_mmap, 0, n, 3, 1, fd, 0);
					put(" mmap=");
					putn(mp);
					if (mp > 0 || mp < -4096) {
						u32 *p = (u32 *)mp;

						for (i = 0; i < 1440L * 3200L; i++)
							p[i] = px;
						put(" filled");
					}
					sc1(SYS_close, fd);
				}
				put("]\r\n");
			} else if (seq(line, "ramtext")) {
				/* 把 0xa7000000 那 4 MiB 里的可打印文本整段 dump 出来（pstore 控制台落在这里）*/
				s64 mf4 = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
				s64 mp4;
				char *b4;
				long i4, start4 = -1, nprint = 0;

				put("\r\nramtext: mem=");
				putn(mf4);
				if (mf4 >= 0) {
					mp4 = sc6(SYS_mmap, 0, RAMOOPS_LEN, 3, 1, mf4, RAMOOPS_BASE);
					put(" mmap=");
					putn(mp4);
					put("\r\n");
					if (mp4 > 0 || mp4 < -4096) {
						b4 = (char *)mp4;
						/* 先找最后一段可打印文本的起点 */
						for (i4 = 0; i4 < RAMOOPS_LEN; i4++) {
							char ch = b4[i4];

							if (ch >= 32 && ch < 127) {
								nprint++;
							} else {
								nprint = 0;
							}
							if (nprint == 1 && i4 - start4 > 0x20000L)
								start4 = i4;
						}
						if (start4 < 0)
							start4 = 0;
						put("text start=");
						putn(start4);
						put(" ->\r\n");
						/* dump 最后 16 KiB 的可打印文本（可打印/换行保留，其它转空格）*/
						{
							long from = start4;
							long to = start4 + 0x4000;

							if (to > RAMOOPS_LEN)
								to = RAMOOPS_LEN;
							for (i4 = from; i4 < to; i4++) {
								char ch = b4[i4];

								if (ch == 0)
									ch = ' ';
								if (ch != '\n' && (ch < 32 || ch >= 127))
									ch = ' ';
								sc3(SYS_write, gfd, (s64)&ch, 1);
							}
							put("\r\n[end]\r\n");
						}
					}
					sc1(SYS_close, mf4);
				}
				put("]\r\n");
			} else if (seq(line, "ramlog")) {
				/* dump ramcon 的 RAM console：0xa7400000，256 KiB，前 16 字节是头 */
				s64 mf5 = sc4(SYS_openat, -100, (s64)"/dev/mem", O_RDWR, 0);
				s64 mp5;
				unsigned char *b5;
				u32 magic, pos, dsize;
				long i5;

				put("\r\nramlog: mem=");
				putn(mf5);
				if (mf5 >= 0) {
					mp5 = sc6(SYS_mmap, 0, 0x40000, 3, 1, mf5, 0xa7400000L);
					put(" mmap=");
					putn(mp5);
					put("\r\n");
					if (mp5 > 0 || mp5 < -4096) {
						b5 = (unsigned char *)mp5;
						magic = *(u32 *)b5;
						pos = *(u32 *)(b5 + 4);
						dsize = *(u32 *)(b5 + 8);
						put("magic=");
						putn(magic);
						put(" pos=");
						putn(pos);
						put(" dsize=");
						putn(dsize);
						put("\r\n---- log ----\r\n");
						if (magic == 0x4e4f4352u && dsize > 0 && dsize <= 0x40000 - 16) {
							long start = (pos >= (u32)dsize) ? (long)(pos % (u32)dsize) : 0;
							long avail = (pos >= (u32)dsize) ? (long)dsize : (long)pos;
							long off = 0, n5;

							/* 可选参数：offset（字节）——分页 dump 用 */
							{
								long v6 = 0;
								int q6 = 0, any6 = 0;

								while (arg[q6]) {
									char ch = arg[q6++];
									unsigned long d6;

									if (ch >= '0' && ch <= '9') d6 = ch - '0';
									else if (ch >= 'a' && ch <= 'f') d6 = ch - 'a' + 10;
									else if (ch >= 'A' && ch <= 'F') d6 = ch - 'A' + 10;
									else break;
									v6 = v6 * 16 + (long)d6;
									any6 = 1;
								}
								if (any6)
									off = v6;
								else
									off = avail > 0x4000 ? avail - 0x4000 : 0;	/* 默认看最新 16 KiB */
							}
							if (off > avail)
								off = avail;
							n5 = avail - off;
							if (n5 > 0x4000)
								n5 = 0x4000;

							/* 从最老的一字节开始按顺序输出 */
							for (i5 = 0; i5 < n5; i5++) {
								long idx = (start + off + i5) % dsize;
								char ch = (char)b5[16 + idx];

								if (ch == 0)
									ch = ' ';
								if (ch != '\n' && (ch < 32 || ch >= 127))
									ch = ' ';
								sc3(SYS_write, gfd, (s64)&ch, 1);
							}
						}
						put("\r\n---- end ----\r\n");
					}
					sc1(SYS_close, mf5);
				}
				put("]\r\n");
			} else if (seq(line, "ls")) {
				/* ls <path>：列目录（getdents64） */
				const char *larg = arg;
				s64 fd;
				static char buf[4096];
				long n;
				s64 pos = 0;

				while (*larg == ' ') larg++;
				if (!*larg) larg = "/";
				fd = sc4(SYS_openat, -100, (s64)larg, O_RDONLY, 0);
				put("[ls ");
				put(larg);
				put(" fd=");
				putn(fd);
				put("]\r\n");
				if (fd >= 0) {
					for (;;) {
						struct linux_dirent64 *d;
						long i = 0;

						n = sc3(SYS_getdents64, fd, (s64)buf, sizeof(buf));
						if (n <= 0) break;
						while (i < n) {
							d = (struct linux_dirent64 *)(buf + i);
							put("  ");
							put(d->d_name);
							put("\r\n");
							i += d->d_reclen;
						}
					}
					sc1(SYS_close, fd);
				}
				put("[end]\r\n");
			} else if (seq(line, "fbck")) {
				/* fbck：读回 framebuffer，打印前 8 个像素 + 前 1MB 的异或校验和 */
				s64 fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
				long n = 1440L * 3200L * 4L;
				s64 mp;

				put("[fbck fb0=");
				putn(fd);
				if (fd >= 0) {
					mp = sc6(SYS_mmap, 0, n, 3, 1, fd, 0);
					if (mp > 0 || mp < -4096) {
						u32 *p = (u32 *)mp;
						u32 ck = 0;
						long i, k;

						put(" px:");
						for (k = 0; k < 8; k++) {
							puthex(p[k * 180]);
							put(" ");
						}
						for (i = 0; i < (1L << 18); i++)
							ck ^= p[i];
						put(" ck=");
						puthex(ck);
					}
					sc1(SYS_close, fd);
				}
				put("]\r\n");
			} else if (seq(line, "fbbars")) {
				/* fbbars：画 8 条黑白相间的竖条，只用亮度判断解码是否工作 */
				s64 fd = sc4(SYS_openat, -100, (s64)"/dev/fb0", O_RDWR, 0);
				long n = 1440L * 3200L * 4L, i;
				s64 mp;

				put("[fbbars fb0=");
				putn(fd);
				if (fd >= 0) {
					mp = sc6(SYS_mmap, 0, n, 3, 1, fd, 0);
					put(" mmap=");
					putn(mp);
					if (mp > 0 || mp < -4096) {
						u32 *p = (u32 *)mp;
						long y, x, bar;

						for (y = 0; y < 3200; y++) {
							for (x = 0; x < 1440; x++) {
								bar = (x * 8) / 1440;
								p[y * 1440 + x] = (bar & 1) ? 0xffffffffu : 0xff000000u;
							}
						}
						put(" bars8");
					}
					sc1(SYS_close, fd);
				}
				put("]\r\n");
			} else if (seq(line, "net")) {
				int rr = net_cfg_usb0(ip4_(192,168,42,2), ip4_(255,255,255,0), ip4_(192,168,42,1));
				put("[net] usb0 cfg ret=");
				putn(rr);
				put("\r\n");
			} else if (seq(line, "netcheck")) {
				struct sa_in sa;
				int fd = (int)sc3(SYS_socket, AF_INET_, 1, 0); /* SOCK_STREAM */
				int cr;

				memzero_(&sa, sizeof(sa));
				sa.sin_family = AF_INET_;
				sa.sin_port = 0x5000;      /* 80，网络序 */
				sa.sin_addr = ip4_(1, 1, 1, 1);
				cr = (int)sc3(SYS_connect, fd, (s64)&sa, sizeof(sa));
				put("[netcheck] tcp 1.1.1.1:80 connect ret=");
				putn(cr);
				put("\r\n");
				sc1(SYS_close, fd);
			} else if (seq(line, "dt")) {
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[2];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/drmtest";
					av[1] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/drmtest", (s64)av, (s64)ep);
					put("[execve fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					long st = 0;
					sc4(SYS_wait4, -1, (s64)&st, 0, 0);
					put("[drmtest done]\r\n");
				}
			} else if (seq(line, "dloop")) {
				/* 后台常驻显示 demo：fork 后不等，drmtest 以 loop 模式无限循环 */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[3];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/drmtest";
					av[1] = (char *)"loop";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/drmtest", (s64)av, (s64)ep);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					put("[drmtest started in background (loop)]\r\n");
				}
			} else if (seq(line, "cfgz")) {
				/* raw dump /proc/config.gz（关 OPOST，避免 tty 把 0x0a 变成 0x0d0x0a 破坏 gzip）*/
				struct ktermios_dsh t;
				s64 fd2;
				char cb[1024];
				s64 n;
				if (sc3(SYS_ioctl, gfd, 0x5401, (s64)&t) == 0) {
					t.c_oflag &= ~1u;
					sc3(SYS_ioctl, gfd, 0x5402, (s64)&t);
				}
				fd2 = sc4(SYS_openat, -100, (s64)"/proc/config.gz", 0, 0);
				if (fd2 >= 0) {
					for (;;) {
						n = sc3(SYS_read, fd2, (s64)cb, 1024);
						if (n <= 0)
							break;
						sc3(SYS_write, gfd, (s64)cb, n);
					}
					sc1(SYS_close, fd2);
				}
				if (sc3(SYS_ioctl, gfd, 0x5401, (s64)&t) == 0) {
					t.c_oflag |= 1u;
					sc3(SYS_ioctl, gfd, 0x5402, (s64)&t);
				}
				put("\r\n[cfgz done]\r\n");
			} else if (seq(line, "spi")) {
				/* 运行 /spitest（SPI 传输探测），阻塞等待 */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[2];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/spitest";
					av[1] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/spitest", (s64)av, (s64)ep);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					long st = 0;
					sc4(SYS_wait4, -1, (s64)&st, 0, 0);
					put("[spitest done]\r\n");
				}
			} else if (seq(line, "bt")) {
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[2];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/attach";
					av[1] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/attach", (s64)av, (s64)ep);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					long st = 0;
					sc4(SYS_wait4, -1, (s64)&st, 0, 0);
					put("[attach done]\r\n");
				}
			} else if (seq(line, "hci") || seq(line, "btload")) {
				char *program = seq(line, "hci") ? "/hcitest" : "/btload";
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[2];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = program;
					av[1] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)program, (s64)av, (s64)ep);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 75);
				}
			} else if (seq(line, "ev")) {
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[3];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/evread";
					av[1] = (char *)"40";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/evread", (s64)av, (s64)ep);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 60);
				}
			} else if (seq(line, "aud")) {
				/* audio PD probe: load fastrpc.ko then run the open-source adsprpcd */
				s64 mf = sc4(SYS_openat, -100, (s64)"/lib/thor-audio/fastrpc.ko", O_RDONLY, 0);
				s64 mr = -1;

				if (mf >= 0) {
					mr = sc4(SYS_finit_module, mf, (s64)"", 0, 0);
					sc1(SYS_close, mf);
				}
				put("[fastrpc module load=");
				putn(mr);
				put("]\r\n");
				{
					s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

					if (pid == 0) {
						char *av[4];
						char *ep[1];

						sc3(SYS_dup3, gfd, 1, 0);
						sc3(SYS_dup3, gfd, 2, 0);
						av[0] = (char *)"/usr/bin/adsprpcd";
						av[1] = (char *)"audiopd";
						av[2] = (char *)"adsp";
						av[3] = 0;
						ep[0] = 0;
						sc3(SYS_execve, (s64)"/usr/bin/adsprpcd", (s64)av, (s64)ep);
						put("[execve adsprpcd fail]\r\n");
						sc1(SYS_exit, 127);
						for (;;)
							slp_ms(1000);
					} else {
						put("[adsprpcd audiopd adsp started pid=");
						putn(pid);
						put("]\r\n");
					}
				}
			} else if (seq(line, "q6load")) {
				/* load the QDSP6/APR module set from /lib/thor-audio */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[3];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/btload";
					av[1] = (char *)"/lib/thor-audio";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/btload", (s64)av, (s64)ep);
					put("[execve btload fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 30);
				}
			} else if (seq(line, "frhc")) {
				/* fastrpc-healthcheck：DSP 在线/可卸载状态 */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[3];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/fastrpc-healthcheck";
					av[1] = (char *)"-l";
					av[2] = (char *)"adsp:/usr/lib/rfsa/adsp";
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/fastrpc-healthcheck", (s64)av, (s64)ep);
					put("[execve fastrpc-healthcheck fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 20);
				}
			} else if (seq(line, "fb")) {
				/* ask the bootloader for fastboot; if unsupported it just reboots */
				s64 r;
				put("[reboot bootloader...]\r\n");
				r = sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, (s64)"bootloader");
				put("[reboot ret=");
				putn(r);
				put("]\r\n");
			} else if (seq(line, "tone")) {
				/* play a known 1 kHz stereo test tone on card0/device0 */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[17];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/tinyplay";
					av[1] = (char *)"/test-tone.wav";
					av[2] = (char *)"-D";
					av[3] = (char *)"0";
					av[4] = (char *)"-d";
					av[5] = (char *)"0";
					av[6] = (char *)"-p";
					av[7] = (char *)"480";
					av[8] = (char *)"-n";
					av[9] = (char *)"8";
					av[10] = (char *)"-c";
					av[11] = (char *)"2";
					av[12] = (char *)"-r";
					av[13] = (char *)"48000";
					av[14] = (char *)"-b";
					av[15] = (char *)"16";
					av[16] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/tinyplay", (s64)av, (s64)ep);
					put("[execve tinyplay fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 20);
				}
			} else if (seq(line, "suspd")) {
				/* suspd <sec>: arm delayed device-suspend N seconds later (child),
				 * so the operator can physically unplug USB-C (removing dwc3's
				 * active-connection suspend) before it triggers. Child then plays
				 * a 3s tone after resume as non-USB feedback. */
				int sec = 0, q2 = 0;
				while (arg[q2] >= '0' && arg[q2] <= '9') { sec = sec * 10 + (arg[q2] - '0'); q2++; }
				if (sec <= 0) sec = 5;
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/power/pm_async", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"0", 1); sc1(SYS_close, f); } }
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/module/kernel/parameters/initcall_debug", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"1", 1); sc1(SYS_close, f); } }
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/power/pm_test", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"devices", 7); sc1(SYS_close, f); } }
				s64 dpid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (dpid == 0) {
					char *av2[17];
					char *ep2[1];

					slp_ms((long)sec * 1000);
					{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/power/state", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"freeze", 6); sc1(SYS_close, f); } }
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av2[0] = (char *)"/usr/bin/tinyplay"; av2[1] = (char *)"/test-tone.wav";
					av2[2] = (char *)"-D"; av2[3] = (char *)"0"; av2[4] = (char *)"-d"; av2[5] = (char *)"0";
					av2[6] = (char *)"-p"; av2[7] = (char *)"4800"; av2[8] = (char *)"-n"; av2[9] = (char *)"30";
					av2[10] = (char *)"-c"; av2[11] = (char *)"2"; av2[12] = (char *)"-r"; av2[13] = (char *)"48000";
					av2[14] = (char *)"-b"; av2[15] = (char *)"16"; av2[16] = 0; ep2[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/tinyplay", (s64)av2, (s64)ep2);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				}
				put("[suspd armed: UNPLUG USB-C NOW, suspend in ");
				putn((long)sec);
				put("s]\r\n");
			} else if (seq(line, "susptest")) {
				/* Arm single-threaded device-suspend (initcall_debug) and, in a
				 * child, play the test tone ~7s later as a NON-USB feedback so we
				 * can tell "devices stage returned" from "wedged" even when the
				 * dwc3 USB gadget/console drops during suspend. */
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/power/pm_async", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"0", 1); sc1(SYS_close, f); } }
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/module/kernel/parameters/initcall_debug", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"1", 1); sc1(SYS_close, f); } }
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/power/pm_test", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"devices", 7); sc1(SYS_close, f); } }
				s64 spid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (spid == 0) {
					char *av[17];
					char *ep[1];

					slp_ms(7000);
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/tinyplay"; av[1] = (char *)"/test-tone.wav";
					av[2] = (char *)"-D"; av[3] = (char *)"0"; av[4] = (char *)"-d"; av[5] = (char *)"0";
					av[6] = (char *)"-p"; av[7] = (char *)"4800"; av[8] = (char *)"-n"; av[9] = (char *)"30";
					av[10] = (char *)"-c"; av[11] = (char *)"2"; av[12] = (char *)"-r"; av[13] = (char *)"48000";
					av[14] = (char *)"-b"; av[15] = (char *)"16"; av[16] = 0; ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/tinyplay", (s64)av, (s64)ep);
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				}
				put("[susptest: freeze (devices, single-thread, initcall_debug)]\r\n");
				{ s64 f = sc4(SYS_openat, -100, (s64)"/sys/power/state", O_WRONLY, 0); if (f >= 0) { sc3(SYS_write, f, (s64)"freeze", 6); sc1(SYS_close, f); } }
				put("[susptest: RESUMED]\r\n");
			} else if (seq(line, "tone24")) {
				/* play S24_LE (24-in-32) tone via s24play on card0/device0 */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[4];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/s24play";
					av[1] = (char *)"0";
					av[2] = (char *)"0";
					av[3] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/s24play", (s64)av, (s64)ep);
					put("[execve s24play fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 20);
				}
			} else if (seq(line, "wlan")) {
				/* bring up wlan0 and run an nl80211 scan via /usr/bin/wifiscan */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[3];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/wifiscan";
					av[1] = (char *)"wlan0";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/wifiscan", (s64)av, (s64)ep);
					put("[execve wifiscan fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 25);
				}
			} else if (seq(line, "join")) {
				/* open-network connect + static IP + ping: join <ssid> */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[4];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/wifiscan";
					av[1] = (char *)"join";
					av[2] = arg;
					av[3] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/wifiscan", (s64)av, (s64)ep);
					put("[execve wifiscan join fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 60);
				}
			} else if (seq(line, "joinhex")) {
				/* open connect with hex-encoded SSID: joinhex <hexbytes> */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[4];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/wifiscan";
					av[1] = (char *)"joinhex";
					av[2] = arg;
					av[3] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/wifiscan", (s64)av, (s64)ep);
					put("[execve wifiscan joinhex fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 60);
				}
			} else if (seq(line, "regcheck")) {
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[3];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/wifiscan";
					av[1] = (char *)"regcheck";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/wifiscan", (s64)av, (s64)ep);
					put("[execve regcheck fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 30);
				}
			} else if (seq(line, "mix")) {
				/* list all ALSA controls */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[3];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/tinymix";
					av[1] = (char *)"contents";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/tinymix", (s64)av, (s64)ep);
					put("[execve tinymix fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 15);
				}
			} else if (seq(line, "mixon")) {
				/* enable the AudioReach mixer routes for MultiMedia1/2 */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);

				if (pid == 0) {
					char *av[2];
					char *ep[1];

					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/mixset";
					av[1] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/mixset", (s64)av, (s64)ep);
					put("[execve mixset fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 15);
				}
						} else if (seq(line, "rxonly")) {
				/* only RX_CODEC_DMA_RX_0 mixer; TDM mixer off -> isolate WCD path */
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[3];
					char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/mixset";
					av[1] = (char *)"rx";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/mixset", (s64)av, (s64)ep);
					put("[execve mixset fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;)
						slp_ms(1000);
				} else {
					wait_bounded(pid, 15);
				}
						} else if (seq(line, "mixmm1")) {
				s64 pid = sc5(SYS_clone, 17, 0, 0, 0, 0);
				if (pid == 0) {
					char *av[3]; char *ep[1];
					sc3(SYS_dup3, gfd, 1, 0);
					sc3(SYS_dup3, gfd, 2, 0);
					av[0] = (char *)"/usr/bin/mixset";
					av[1] = (char *)"mm1";
					av[2] = 0;
					ep[0] = 0;
					sc3(SYS_execve, (s64)"/usr/bin/mixset", (s64)av, (s64)ep);
					put("[execve mixset fail]\r\n");
					sc1(SYS_exit, 127);
					for (;;) slp_ms(1000);
				} else {
					wait_bounded(pid, 15);
				}
			} else if (seq(line, "sync")) {
				sc1(SYS_sync, 0);
				put("[sync]\r\n");
			} else if (seq(line, "mkdir")) {
				s64 mr = mkdirat(arg);
				put("[mkdir ");
				put(arg);
				put(" = ");
				putn(mr);
				put("]\r\n");
			} else if (seq(line, "tail")) {
				char tpath[200];
				int tl = 0, tp = 0;
				long tb = 8192;

				while (arg[tp] == ' ')
					tp++;
				while (arg[tp] && arg[tp] != ' ' && tl < 190)
					tpath[tl++] = arg[tp++];
				tpath[tl] = 0;
				while (arg[tp] == ' ')
					tp++;
				if (arg[tp] >= '0' && arg[tp] <= '9') {
					tb = 0;
					while (arg[tp] >= '0' && arg[tp] <= '9')
						tb = tb * 10 + (arg[tp++] - '0');
				}
				if (tl > 0)
					do_tail(tpath, tb);
				else
					put("[usage: tail <path> [bytes]]\r\n");
			} else if (seq(line, "kgrep")) {
				const char *gn = arg;

				while (*gn == ' ')
					gn++;
				do_kgrep(gn);
			} else if (seq(line, "ramfind")) {
				const char *rn = arg;

				while (*rn == ' ')
					rn++;
				do_ramfind(rn);
			} else if (seq(line, "mountroot")) {
				do_mountroot();
			} else if (seq(line, "reb")) {
				/* 普通重启（回 Android），比 fb 的 bootloader reason 可靠 */
				put("[reboot]\r\n");
				sc4(SYS_reboot, 0xfee1dead, 672274793, 0x01234567, 0);
			} else if (seq(line, "arch")) {
				do_arch();
			} else if (seq(line, "switchroot")) {
				do_switchroot();
			} else if (seq(line, "cat")) {
				cat_path(arg, 0);
			} else if (seq(line, "catf")) {
				cat_path(arg, 1);
			} else if (seq(line, "ramoops")) {
				do_ramoops();
			} else if (seq(line, "ramhead")) {
				do_ramhead();
			} else {
				put("?\r\n");
			}
		}
		ll = 0;
		put("thor> ");
	}
}