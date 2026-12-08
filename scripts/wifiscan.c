/* wifiscan.c — static raw-netlink nl80211 helper for WCN6855 bring-up.
 *   wifiscan                      : bring wlan0 up, set reg CN, dump wiphy bands
 *                                   (with per-channel DISABLED/NO_IR flags) + scan
 *   wifiscan join <ssid> [ip/prefix gw] : open (no-auth) connect + static IP + ICMP ping
 * No libnl. Runs as root (CAP_NET_ADMIN / CAP_NET_RAW).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <linux/netlink.h>
#include <linux/genetlink.h>
#include <linux/nl80211.h>

#ifndef NLA_ALIGNTO
#define NLA_ALIGNTO 4
#endif
#ifndef NLA_ALIGN
#define NLA_ALIGN(len) (((len) + NLA_ALIGNTO - 1) & ~(NLA_ALIGNTO - 1))
#endif
#ifndef NLA_HDRLEN
#define NLA_HDRLEN ((int)NLA_ALIGN(sizeof(struct nlattr)))
#endif
#define NLA_DATA(na) ((void *)((char *)(na) + NLA_HDRLEN))
#define NLA_NEXT(na, attrlen) \
	((attrlen) -= NLA_ALIGN((na)->nla_len), \
	 (struct nlattr *)((char *)(na) + NLA_ALIGN((na)->nla_len)))
#define NLA_OK(na, attrlen) \
	((attrlen) >= (int)sizeof(struct nlattr) && \
	 (na)->nla_len >= sizeof(struct nlattr) && \
	 (int)(na)->nla_len <= (attrlen))
#ifndef NLA_TYPE_MASK
#define NLA_TYPE_MASK ~(NLA_F_NESTED | NLA_F_NET_BYTEORDER)
#endif

#define NL_BUFSZ 16384

static int nl_open(void)
{
	int fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_GENERIC);
	struct sockaddr_nl sa;
	if (fd < 0) { perror("socket"); return -1; }
	memset(&sa, 0, sizeof(sa));
	sa.nl_family = AF_NETLINK;
	if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) { perror("bind"); close(fd); return -1; }
	return fd;
}

static int genl_resolve(int fd, const char *name)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	struct nlattr *na;
	int len, fam_id = -1;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = GENL_ID_CTRL;
	nh->nlmsg_flags = NLM_F_REQUEST;
	nh->nlmsg_seq = 1;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = CTRL_CMD_GETFAMILY;
	gh->version = 1;
	na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
	na->nla_type = CTRL_ATTR_FAMILY_NAME;
	na->nla_len = NLA_HDRLEN + strlen(name) + 1;
	strcpy((char *)NLA_DATA(na), name);
	nh->nlmsg_len += NLA_ALIGN(na->nla_len);
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send ctrl"); return -1; }
	len = recv(fd, buf, sizeof(buf), 0);
	if (len < 0) { perror("recv ctrl"); return -1; }
	for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
		int alen;
		gh = (struct genlmsghdr *)NLMSG_DATA(nh);
		na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
		alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
		for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen))
			if ((na->nla_type & NLA_TYPE_MASK) == CTRL_ATTR_FAMILY_ID)
				fam_id = *(uint16_t *)NLA_DATA(na);
	}
	return fam_id;
}

static int if_up(const char *ifname)
{
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	struct ifreq ifr;
	if (s < 0) return -1;
	memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
	if (ioctl(s, SIOCGIFFLAGS, &ifr) < 0) { perror("SIOCGIFFLAGS"); close(s); return -1; }
	ifr.ifr_flags |= IFF_UP;
	if (ioctl(s, SIOCSIFFLAGS, &ifr) < 0) { perror("SIOCSIFFLAGS"); close(s); return -1; }
	close(s);
	return 0;
}

static void put_attr(char *buf, int *off, int type, const void *data, int dlen)
{
	struct nlattr *na = (struct nlattr *)(buf + *off);
	na->nla_type = type;
	na->nla_len = NLA_HDRLEN + dlen;
	if (dlen && data) memcpy(NLA_DATA(na), data, dlen);
	*off += NLA_ALIGN(na->nla_len);
}

static void reg_get_wiphy(int fd, int fam, int widx)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int off, len;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST;
	nh->nlmsg_seq = 6;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_GET_REG;
	gh->version = 0;
	off = NLMSG_LENGTH(GENL_HDRLEN);
	put_attr(buf, &off, NL80211_ATTR_WIPHY, &widx, 4);
	nh->nlmsg_len = off;
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send getreg_wiphy"); return; }
	len = recv(fd, buf, sizeof(buf), 0);
	if (len <= 0) return;
	for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
		int alen;
		gh = (struct genlmsghdr *)NLMSG_DATA(nh);
		if (gh->cmd != NL80211_CMD_GET_REG) continue;
		alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
		struct nlattr *na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
		for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen))
			if ((na->nla_type & NLA_TYPE_MASK) == NL80211_ATTR_REG_ALPHA2)
				printf("[phy%d reg country = \"%s\"]\n", widx, (char *)NLA_DATA(na));
	}
}

static void reg_get(int fd, int fam)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int len;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST;
	nh->nlmsg_seq = 5;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_GET_REG;
	gh->version = 0;
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send getreg"); return; }
	len = recv(fd, buf, sizeof(buf), 0);
	if (len <= 0) return;
	for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
		int alen;
		gh = (struct genlmsghdr *)NLMSG_DATA(nh);
		if (gh->cmd != NL80211_CMD_GET_REG) continue;
		alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
		struct nlattr *na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
		for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen)) {
			int t = na->nla_type & NLA_TYPE_MASK;
			if (t == NL80211_ATTR_REG_ALPHA2)
				printf("[reg country = \"%s\"]\n", (char *)NLA_DATA(na));
		}
	}
}

static void wiphy_bands(int fd, int fam)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int len, done = 0;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
	nh->nlmsg_seq = 11;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_GET_WIPHY;
	gh->version = 0;
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send getwiphy"); return; }
	while (!done) {
		len = recv(fd, buf, sizeof(buf), 0);
		if (len < 0) break;
		for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
			int alen, widx = -1;
			if (nh->nlmsg_type == NLMSG_DONE || nh->nlmsg_type == NLMSG_ERROR) { done = 1; break; }
			gh = (struct genlmsghdr *)NLMSG_DATA(nh);
			if (gh->cmd != NL80211_CMD_NEW_WIPHY) continue;
			alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
			struct nlattr *na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
			for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen)) {
				int t = na->nla_type & NLA_TYPE_MASK;
				if (t == NL80211_ATTR_WIPHY) widx = *(uint32_t *)NLA_DATA(na);
				if (t != NL80211_ATTR_WIPHY_BANDS) continue;
				int blen = na->nla_len - NLA_HDRLEN;
				struct nlattr *nb = (struct nlattr *)NLA_DATA(na);
				int bi = 0;
				for (; NLA_OK(nb, blen); nb = NLA_NEXT(nb, blen), bi++) {
					int flen0 = nb->nla_len - NLA_HDRLEN;
					struct nlattr *nf = (struct nlattr *)NLA_DATA(nb);
					int cnt = 0, dis = 0, minf = 0x7fffffff, maxf = 0;
					for (; NLA_OK(nf, flen0); nf = NLA_NEXT(nf, flen0)) {
						if ((nf->nla_type & NLA_TYPE_MASK) != NL80211_BAND_ATTR_FREQS) continue;
						int qlen = nf->nla_len - NLA_HDRLEN;
						struct nlattr *nq = (struct nlattr *)NLA_DATA(nf);
						for (; NLA_OK(nq, qlen); nq = NLA_NEXT(nq, qlen)) {
							int zlen = nq->nla_len - NLA_HDRLEN;
							struct nlattr *nz = (struct nlattr *)NLA_DATA(nq);
							int f = -1, d = 0, noir = 0;
							for (; NLA_OK(nz, zlen); nz = NLA_NEXT(nz, zlen)) {
								int tz = nz->nla_type & NLA_TYPE_MASK;
								if (tz == NL80211_FREQUENCY_ATTR_FREQ) f = *(uint32_t *)NLA_DATA(nz);
								else if (tz == NL80211_FREQUENCY_ATTR_DISABLED) d = 1;
								else if (tz == NL80211_FREQUENCY_ATTR_NO_IR ||
									 tz == NL80211_FREQUENCY_ATTR_PASSIVE_SCAN) noir = 1;
							}
							if (f < 0) continue;
							cnt++; if (d) dis++;
							if (f < minf) minf = f;
							if (f > maxf) maxf = f;
							if (bi >= 1 && f >= 5000)
								printf("[5G] %d MHz %s%s\n", f,
								       d ? "DISABLED" : "enabled", noir ? " NO_IR" : "");
						}
					}
					printf("[wiphy%d band%d] freqs=%d %d..%d MHz%s%s\n", widx, bi,
					       cnt, minf, maxf,
					       maxf >= 5000 ? " (5GHz)" : " (2.4GHz)",
					       dis ? " some-DISABLED" : " all-enabled");
				}
			}
		}
	}
}

static int set_reg(int fd, int fam, const char *a2)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int off, len;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
	nh->nlmsg_seq = 9;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_REQ_SET_REG;
	gh->version = 0;
	off = NLMSG_LENGTH(GENL_HDRLEN);
	put_attr(buf, &off, NL80211_ATTR_REG_ALPHA2, a2, strlen(a2) + 1);
	nh->nlmsg_len = off;
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send setreg"); return -1; }
	len = recv(fd, buf, sizeof(buf), 0);
	if (len >= 0) {
		nh = (struct nlmsghdr *)buf;
		if (nh->nlmsg_type == NLMSG_ERROR) {
			struct nlmsgerr *e = (struct nlmsgerr *)NLMSG_DATA(nh);
			printf("[set_reg %s ret=%d]\n", a2, e->error);
		}
	}
	return 0;
}

static int scan(int fd, int fam, int ifidx)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int off, len;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
	nh->nlmsg_seq = 2;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_TRIGGER_SCAN;
	gh->version = 0;
	off = NLMSG_LENGTH(GENL_HDRLEN);
	put_attr(buf, &off, NL80211_ATTR_IFINDEX, &ifidx, 4);
	nh->nlmsg_len = off;
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send scan"); return -1; }
	len = recv(fd, buf, sizeof(buf), 0);
	if (len >= 0) {
		nh = (struct nlmsghdr *)buf;
		if (nh->nlmsg_type == NLMSG_ERROR) {
			struct nlmsgerr *e = (struct nlmsgerr *)NLMSG_DATA(nh);
			if (e->error) printf("trigger_scan error: %d (%s)\n", e->error, strerror(-e->error));
		}
	}
	printf("[scan triggered, waiting...]\n");
	sleep(5);

	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
	nh->nlmsg_seq = 3;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_GET_SCAN;
	gh->version = 0;
	off = NLMSG_LENGTH(GENL_HDRLEN);
	put_attr(buf, &off, NL80211_ATTR_IFINDEX, &ifidx, 4);
	nh->nlmsg_len = off;
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send getscan"); return -1; }

	int count = 0, done = 0;
	while (!done) {
		len = recv(fd, buf, sizeof(buf), 0);
		if (len < 0) break;
		for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
			int alen, freq = 0, sig = 0;
			char ssid[64] = ""; unsigned char bssid[6] = {0};
			if (nh->nlmsg_type == NLMSG_DONE || nh->nlmsg_type == NLMSG_ERROR) { done = 1; break; }
			gh = (struct genlmsghdr *)NLMSG_DATA(nh);
			if (gh->cmd != NL80211_CMD_NEW_SCAN_RESULTS) continue;
			alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
			struct nlattr *na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
			for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen)) {
				int t = na->nla_type & NLA_TYPE_MASK;
				struct nlattr *pa; int plen;
				if (t == NL80211_ATTR_BSS) { pa = (struct nlattr *)NLA_DATA(na); plen = na->nla_len - NLA_HDRLEN; }
				else if (t <= 40) { pa = na; plen = -1; }
				else continue;
				for (; plen < 0 || NLA_OK(pa, plen); pa = (plen < 0 ? NULL : NLA_NEXT(pa, plen))) {
					int tt = pa->nla_type & NLA_TYPE_MASK;
					void *d = NLA_DATA(pa);
					if (tt == NL80211_BSS_FREQUENCY) freq = *(uint32_t *)d;
					else if (tt == NL80211_BSS_SIGNAL_MBM) sig = *(int32_t *)d;
					else if (tt == NL80211_BSS_BSSID) memcpy(bssid, d, 6);
					else if (tt == NL80211_BSS_INFORMATION_ELEMENTS) {
						int ilen = pa->nla_len - NLA_HDRLEN;
						unsigned char *ie = (unsigned char *)d; int p = 0;
						while (p + 2 <= ilen) {
							int id = ie[p], el = ie[p + 1];
							if (p + 2 + el > ilen) break;
							if (id == 0) { int n = el > 63 ? 63 : el; memcpy(ssid, &ie[p + 2], n); ssid[n] = 0; }
							p += 2 + el;
						}
					}
					if (plen < 0) break;
				}
			}
			count++;
			printf("BSS %02x:%02x:%02x:%02x:%02x:%02x freq=%d MHz signal=%d dBm SSID=\"%s\"\n",
			       bssid[0], bssid[1], bssid[2], bssid[3], bssid[4], bssid[5], freq, sig / 100, ssid);
		}
	}
	printf("[wifiscan done: %d BSS]\n", count);
	return count;
}

/* ---- open network connect + static IP + ICMP ping ---- */
static int nl_connect_open(int fd, int fam, int ifidx, const char *ssid)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int off, len;
	memset(buf, 0, sizeof(buf));
	nh->nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	nh->nlmsg_type = fam;
	nh->nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
	nh->nlmsg_seq = 21;
	gh = (struct genlmsghdr *)NLMSG_DATA(nh);
	gh->cmd = NL80211_CMD_CONNECT;
	gh->version = 0;
	off = NLMSG_LENGTH(GENL_HDRLEN);
	put_attr(buf, &off, NL80211_ATTR_IFINDEX, &ifidx, 4);
	put_attr(buf, &off, NL80211_ATTR_SSID, ssid, strlen(ssid));
	uint32_t authtype = NL80211_AUTHTYPE_OPEN_SYSTEM;
	put_attr(buf, &off, NL80211_ATTR_AUTH_TYPE, &authtype, 4);
	nh->nlmsg_len = off;
	if (send(fd, nh, nh->nlmsg_len, 0) < 0) { perror("send connect"); return -1; }
	/* read the ACK (request accepted); association completes asynchronously,
	 * the caller sleeps then verifies by ping. */
	struct timeval tv = { 3, 0 };
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	len = recv(fd, buf, sizeof(buf), 0);
	if (len > 0) {
		nh = (struct nlmsghdr *)buf;
		if (nh->nlmsg_type == NLMSG_ERROR) {
			struct nlmsgerr *e = (struct nlmsgerr *)NLMSG_DATA(nh);
			printf("CONNECT ack err=%d%s\n", e->error, e->error ? "" : " (accepted)");
			if (e->error && e->error != -114 /* EALREADY */)
				return -1;
		}
	}
	return 0;
}

static int set_static_ip(const char *ifname, const char *ip, int prefix, const char *gw)
{
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	struct ifreq ifr;
	struct sockaddr_in *sin;
	if (s < 0) return -1;
	memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
	sin = (struct sockaddr_in *)&ifr.ifr_addr;
	sin->sin_family = AF_INET;
	inet_pton(AF_INET, ip, &sin->sin_addr);
	if (ioctl(s, SIOCSIFADDR, &ifr) < 0) perror("SIOCSIFADDR");
	memset(&ifr.ifr_addr, 0, sizeof(ifr.ifr_addr));
	sin = (struct sockaddr_in *)&ifr.ifr_netmask;
	sin->sin_family = AF_INET;
	uint32_t m = prefix ? (0xffffffffu << (32 - prefix)) : 0;
	sin->sin_addr.s_addr = htonl(m);
	if (ioctl(s, SIOCSIFNETMASK, &ifr) < 0) perror("SIOCSIFNETMASK");
	if (ioctl(s, SIOCGIFFLAGS, &ifr) < 0) perror("SIOCGIFFLAGS");
	ifr.ifr_flags |= IFF_UP | IFF_RUNNING;
	if (ioctl(s, SIOCSIFFLAGS, &ifr) < 0) perror("SIOCSIFFLAGS");
	close(s);
	printf("ip %s/%d set (gw %s)\n", ip, prefix, gw ? gw : "-");
	return 0;
}

static unsigned short icmp_cksum(void *data, int len)
{
	unsigned int sum = 0; unsigned short *p = data;
	while (len > 1) { sum += *p++; len -= 2; }
	if (len == 1) sum += *(unsigned char *)p;
	sum = (sum >> 16) + (sum & 0xffff);
	sum += (sum >> 16);
	return (unsigned short)~sum;
}

static int icmp_ping(const char *dst, int count, int payload)
{
	int s = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	struct sockaddr_in to;
	struct timeval tv = { 1, 0 };
	int ok = 0, i;
	if (s < 0) { perror("raw socket"); return -1; }
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	memset(&to, 0, sizeof(to));
	to.sin_family = AF_INET;
	inet_pton(AF_INET, dst, &to.sin_addr);
	int pktsz = 8 + payload;
	unsigned char *pkt = malloc(pktsz);
	unsigned char *rb = malloc(1500);
	for (i = 0; i < count; i++) {
		memset(pkt, 0, pktsz);
		pkt[0] = 8; pkt[1] = 0; /* echo request */
		pkt[4] = (i >> 8) & 0xff; pkt[5] = i & 0xff;
		memset(pkt + 8, 0x41 + (i & 0xf), payload);
		unsigned short cs = icmp_cksum(pkt, pktsz);
		pkt[2] = cs & 0xff; pkt[3] = cs >> 8;
		if (sendto(s, pkt, pktsz, 0, (struct sockaddr *)&to, sizeof(to)) < 0) { perror("sendto"); break; }
		int n = recv(s, rb, 1500, 0);
		if (n > 0) { ok++; }
	}
	printf("ping %s: %d/%d replies (payload=%d)\n", dst, ok, count, payload);
	close(s); free(pkt); free(rb);
	return ok;
}

/* minimal DHCP client: DISCOVER->OFFER->REQUEST->ACK, returns ip/mask/gw */
static int prefix_from_mask(unsigned char *m)
{
	int i, p = 0;
	for (i = 0; i < 4; i++) { unsigned char b = m[i]; while (b & 0x80) { p++; b <<= 1; } }
	return p;
}

static int dhcp_configure(const char *ifname, char *ip_out, char *gw_out, int *plen)
{
	int s = socket(AF_INET, SOCK_DGRAM, 0), one = 1, rc = -1;
	unsigned char pkt[320], rbuf[600], yiaddr[4] = {0}, mask[4] = {255,255,255,0}, gw[4] = {0}, sid[4] = {0}, mac[6] = {0};
	struct ifreq ifr; struct sockaddr_in a, to; struct timeval tv = {3,0};
	unsigned xid = (unsigned)(getpid() ^ 0x51ab37c9), o, n; int i, try, offered = 0, acked = 0;
	if (s < 0) return -1;
	setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof one);
	setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
	setsockopt(s, SOL_SOCKET, SO_BINDTODEVICE, ifname, strlen(ifname));
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
	memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(68); a.sin_addr.s_addr = INADDR_ANY;
	if (bind(s, (void *)&a, sizeof a) < 0) { perror("dhcp bind"); close(s); return -1; }
	{ int c = socket(AF_INET, SOCK_DGRAM, 0); memset(&ifr,0,sizeof ifr); strncpy(ifr.ifr_name,ifname,IFNAMSIZ-1);
	  if (ioctl(c, SIOCGIFHWADDR, &ifr) == 0) memcpy(mac, ifr.ifr_hwaddr.sa_data, 6); close(c); }
	memset(&to, 0, sizeof to); to.sin_family = AF_INET; to.sin_port = htons(67); to.sin_addr.s_addr = INADDR_BROADCAST;

	for (try = 0; try < 3 && !offered; try++) {
		memset(pkt, 0, sizeof pkt);
		pkt[0] = 1; pkt[1] = 1; pkt[2] = 6; pkt[3] = 0;
		pkt[4] = xid >> 24; pkt[5] = xid >> 16; pkt[6] = xid >> 8; pkt[7] = xid;
		pkt[10] = 0x80; memcpy(pkt + 28, mac, 6);
		pkt[236] = 0x63; pkt[237] = 0x82; pkt[238] = 0x53; pkt[239] = 0x63;
		o = 240; pkt[o++] = 53; pkt[o++] = 1; pkt[o++] = 1;
		pkt[o++] = 55; pkt[o++] = 3; pkt[o++] = 1; pkt[o++] = 3; pkt[o++] = 6;
		pkt[o++] = 255;
		if (sendto(s, pkt, o, 0, (void *)&to, sizeof to) < 0) continue;
		n = recv(s, rbuf, sizeof rbuf, 0);
		if ((int)n > 0 && rbuf[0] == 2 && !memcmp(rbuf + 4, pkt + 4, 4)) {
			int p = 240; memcpy(yiaddr, rbuf + 16, 4);
			while (p < (int)n && rbuf[p] != 255) {
				int opt, len; if (rbuf[p] == 0) { p++; continue; }
				opt = rbuf[p]; len = rbuf[p+1];
				if (opt == 1 && len >= 4) memcpy(mask, rbuf + p + 2, 4);
				else if (opt == 3 && len >= 4) memcpy(gw, rbuf + p + 2, 4);
				else if (opt == 54 && len >= 4) memcpy(sid, rbuf + p + 2, 4);
				p += 2 + len;
			}
			offered = 1;
		}
	}
	if (!offered) { printf("DHCP: no OFFER (data path may be down)\n"); close(s); return -1; }
	/* REQUEST */
	memset(pkt, 0, sizeof pkt);
	pkt[0]=1; pkt[1]=1; pkt[2]=6; pkt[4]=xid>>24; pkt[5]=xid>>16; pkt[6]=xid>>8; pkt[7]=xid;
	pkt[10]=0x80; memcpy(pkt+28, mac, 6); pkt[236]=0x63;pkt[237]=0x82;pkt[238]=0x53;pkt[239]=0x63;
	o=240; pkt[o++]=53;pkt[o++]=1;pkt[o++]=3;
	pkt[o++]=50;pkt[o++]=4; memcpy(pkt+o, yiaddr, 4); o+=4;
	if (sid[0]||sid[1]||sid[2]||sid[3]) { pkt[o++]=54;pkt[o++]=4; memcpy(pkt+o, sid, 4); o+=4; }
	pkt[o++]=55;pkt[o++]=3;pkt[o++]=1;pkt[o++]=3;pkt[o++]=6; pkt[o++]=255;
	sendto(s, pkt, o, 0, (void*)&to, sizeof to);
	for (i = 0; i < 3 && !acked; i++) {
		n = recv(s, rbuf, sizeof rbuf, 0);
		if ((int)n > 0 && rbuf[0] == 2 && !memcmp(rbuf+4, pkt+4, 4)) {
			int p = 240;
			while (p < (int)n && rbuf[p] != 255) {
				int opt, len; if (rbuf[p]==0){p++;continue;} opt=rbuf[p]; len=rbuf[p+1];
				if (opt == 53 && len >= 1 && rbuf[p+2] == 5) acked = 1;
				if (opt == 1 && len>=4) memcpy(mask, rbuf+p+2, 4);
				if (opt == 3 && len>=4) memcpy(gw, rbuf+p+2, 4);
				p += 2 + len;
			}
		}
	}
	*plen = prefix_from_mask(mask);
	sprintf(ip_out, "%u.%u.%u.%u", yiaddr[0], yiaddr[1], yiaddr[2], yiaddr[3]);
	sprintf(gw_out, "%u.%u.%u.%u", gw[0], gw[1], gw[2], gw[3]);
	printf("DHCP: ip=%s/%d gw=%s %s\n", ip_out, *plen, gw_out, acked ? "ACKED" : "OFFER-only");
	rc = 0;
	close(s);
	return rc;
}

int main(int argc, char **argv)
{
	const char *ifname = "wlan0";
	int ifidx, fd, fam;
	int is_join = (argc >= 2 && (!strcmp(argv[1], "join") || !strcmp(argv[1], "joinhex")));
	if (argc >= 2 && !strcmp(argv[1], "regcheck")) {
		/* strict order: iface up -> reg set CN -> wait -> read phy0 reg (with WIPHY) + flags */
		if (if_up(ifname) < 0) return 1;
		fd = nl_open(); if (fd < 0) return 1;
		fam = genl_resolve(fd, "nl80211"); if (fam < 0) return 1;
		printf("regcheck: set CN then wait 2s...\n");
		set_reg(fd, fam, "CN");
		sleep(2);
		reg_get_wiphy(fd, fam, 0);
		wiphy_bands(fd, fam);
		close(fd);
		return 0;
	}
	if (is_join) {
		static char ssidbuf[128];
		const char *ssid;
		const char *ip = (argc >= 4) ? argv[3] : "192.168.43.100";
		const char *gw = (argc >= 5) ? argv[4] : "192.168.43.1";
		if (!strcmp(argv[1], "joinhex") && argc >= 3) {
			int n = 0, i; const char *h = argv[2]; ssid = ssidbuf;
			for (i = 0; h[i] && h[i + 1] && n < 127; i += 2) {
				int hi = (h[i] <= '9') ? h[i] - '0' : (h[i] | 0x20) - 'a' + 10;
				int lo = (h[i+1] <= '9') ? h[i+1] - '0' : (h[i+1] | 0x20) - 'a' + 10;
				ssidbuf[n++] = (char)((hi << 4) | lo);
			}
			ssidbuf[n] = 0;
		} else {
			ssid = (argc >= 3) ? argv[2] : "";
		}
		if (if_up(ifname) < 0) return 1;
		ifidx = if_nametoindex(ifname);
		fd = nl_open(); if (fd < 0) return 1;
		fam = genl_resolve(fd, "nl80211"); if (fam < 0) return 1;
		set_reg(fd, fam, "CN");
		if (nl_connect_open(fd, fam, ifidx, ssid) < 0) { close(fd); return 2; }
		close(fd);
		sleep(8); /* allow open-network auth+assoc to complete */
		{ FILE *fp = fopen("/sys/class/net/wlan0/operstate", "r");
		  if (fp) { char st[32] = ""; if (fgets(st, sizeof st, fp)) printf("[wlan0 operstate=%s]", st); fclose(fp); } }
		{ char dip[32] = "", dgw[32] = ""; int dplen = 24;
		  if (dhcp_configure(ifname, dip, dgw, &dplen) < 0) {
			strncpy(dip, ip, sizeof dip - 1); strncpy(dgw, gw, sizeof dgw - 1); dplen = 24;
			printf("DHCP failed -> static %s/%d gw %s\n", dip, dplen, dgw);
		  }
		  set_static_ip(ifname, dip, dplen, dgw);
		  sleep(1);
		  icmp_ping(dgw, 20, 56);
		  icmp_ping(dgw, 10, 1400);
		}
		return 0;
	}
	/* default: scan */
	if (if_up(ifname) < 0) return 1;
	ifidx = if_nametoindex(ifname);
	if (!ifidx) { fprintf(stderr, "no ifindex for %s\n", ifname); return 1; }
	fd = nl_open(); if (fd < 0) return 1;
	fam = genl_resolve(fd, "nl80211");
	if (fam < 0) { fprintf(stderr, "nl80211 family not found\n"); close(fd); return 1; }
	printf("wifiscan: iface=%s ifindex=%d nl80211_fam=%d\n", ifname, ifidx, fam);
	reg_get(fd, fam);
	wiphy_bands(fd, fam);
	set_reg(fd, fam, "CN");
	int n = scan(fd, fam, ifidx);
	close(fd);
	return n >= 0 ? 0 : 1;
}
