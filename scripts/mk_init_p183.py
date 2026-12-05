#!/usr/bin/env python3
# mk_init_p183.py: p182 + usb0 静态 IP/路由配置 + net 命令
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p182.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p183.c'
s = open(src, encoding='utf-8').read()
s = s.replace('probe182(p181+RNDIS USB网卡):', 'probe183(p182+RNDIS网卡+usb0静态IP):', 1)

helpers = r'''
#define SYS_ioctl 29
#define SYS_socket 198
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
	put("[net] addr=%d mask=%d up=%d route=%d\r\n", 0, 0, 0, 0); /* placeholder replaced below */
	return (r1 == 0 && r2 == 0 && r3 == 0) ? 0 : -2;
}
'''

# 去掉上面占位的 put（freestanding 没有 printf）
helpers = helpers.replace('\tput("[net] addr=%d mask=%d up=%d route=%d\\r\\n", 0, 0, 0, 0); /* placeholder replaced below */\n', '')

anchor_wf = 'static s64 wf(const char *path, const char *val)'
assert anchor_wf in s
s = s.replace(anchor_wf, helpers + '\n' + anchor_wf, 1)

# 启动时：等 usb0 出现后配置一次
anchor_boot = '\tput("\\r\\n=== THOR mainline console (line mode) ===\\r\\n");'
assert anchor_boot in s
boot_code = '''	/* 等 usb0 出现，配置静态 IP（配合 Windows ICS：host 192.168.137.1） */
	{
		int t2, rr = -99;
		for (t2 = 0; t2 < 60; t2++) {
			s64 f2 = sc4(SYS_openat, -100, (s64)"/sys/class/net/usb0/operstate", O_RDONLY, 0);
			if (f2 >= 0) { sc1(SYS_close, f2); break; }
			slp_ms(200);
		}
		rr = net_cfg_usb0(ip4_(192,168,137,2), ip4_(255,255,255,0), ip4_(192,168,137,1));
		put("[net] usb0 cfg ret=");
		putn(rr);
		put("\\r\\n");
	}

''' + anchor_boot
s = s.replace(anchor_boot, boot_code, 1)

# net 命令
anchor_cmd = '\t\t\t} else if (seq(line, "cat")) {'
assert anchor_cmd in s
cmd = '''\t\t\t} else if (seq(line, "net")) {
\t\t\t\tint rr = net_cfg_usb0(ip4_(192,168,137,2), ip4_(255,255,255,0), ip4_(192,168,137,1));
\t\t\t\tput("[net] usb0 cfg ret=");
\t\t\t\tputn(rr);
\t\t\t\tput("\\r\\n");
\t\t\t} else if (seq(line, "cat")) {'''
s = s.replace(anchor_cmd, cmd, 1)

open(dst, 'w', encoding='utf-8').write(s)
print('init_p183.c 已生成')
