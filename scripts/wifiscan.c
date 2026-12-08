/* wifiscan.c — minimal static nl80211 scan tool (no libnl).
 * Brings <iface> up, triggers a scan, then dumps the scan results
 * (freq / signal dBm / SSID). Usage: wifiscan [iface]   (default wlan0)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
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

#define NL_BUFSZ 8192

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

/* resolve genetlink family id for name */
static int genl_ctrl_resolve(int fd, const char *name)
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
		for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen)) {
			if (na->nla_type == CTRL_ATTR_FAMILY_ID)
				fam_id = *(uint16_t *)NLA_DATA(na);
		}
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
	if (dlen) memcpy(NLA_DATA(na), data, dlen);
	*off += NLA_ALIGN(na->nla_len);
}

static void wiphy_bands(int fd, int fam)
{
	char buf[NL_BUFSZ];
	struct nlmsghdr *nh = (struct nlmsghdr *)buf;
	struct genlmsghdr *gh;
	int off, len, done = 0;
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
			if (nh->nlmsg_type == NLMSG_DONE) { done = 1; break; }
			if (nh->nlmsg_type == NLMSG_ERROR) { done = 1; break; }
			gh = (struct genlmsghdr *)NLMSG_DATA(nh);
			if (gh->cmd != NL80211_CMD_NEW_WIPHY) continue;
			alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
			struct nlattr *na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
			for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen)) {
				int t = na->nla_type & NLA_TYPE_MASK;
				if (t == NL80211_ATTR_WIPHY) widx = *(uint32_t *)NLA_DATA(na);
				if (t != NL80211_ATTR_WIPHY_BANDS) continue;
				/* iterate bands */
				int blen = na->nla_len - NLA_HDRLEN;
				struct nlattr *nb = (struct nlattr *)NLA_DATA(na);
				int bi = 0;
				for (; NLA_OK(nb, blen); nb = NLA_NEXT(nb, blen), bi++) {
					int flen0 = nb->nla_len - NLA_HDRLEN;
					struct nlattr *nf = (struct nlattr *)NLA_DATA(nb);
					int minf = 0x7fffffff, maxf = 0, cnt = 0;
					for (; NLA_OK(nf, flen0); nf = NLA_NEXT(nf, flen0)) {
						int tf = nf->nla_type & NLA_TYPE_MASK;
						if (tf != NL80211_BAND_ATTR_FREQS) continue;
						int qlen = nf->nla_len - NLA_HDRLEN;
						struct nlattr *nq = (struct nlattr *)NLA_DATA(nf);
						for (; NLA_OK(nq, qlen); nq = NLA_NEXT(nq, qlen)) {
							int zlen = nq->nla_len - NLA_HDRLEN;
							struct nlattr *nz = (struct nlattr *)NLA_DATA(nq);
							for (; NLA_OK(nz, zlen); nz = NLA_NEXT(nz, zlen)) {
								int tz = nz->nla_type & NLA_TYPE_MASK;
								if (tz == NL80211_FREQUENCY_ATTR_FREQ) {
									int f = *(uint32_t *)NLA_DATA(nz);
									if (f < minf) minf = f;
									if (f > maxf) maxf = f;
									cnt++;
								}
							}
						}
					}
					printf("[wiphy%d band%d] freqs=%d  %d..%d MHz  %s\n",
					       widx, bi, cnt, minf, maxf, maxf >= 5000 ? "HAS-5GHz" : "2.4GHz");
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

	/* TRIGGER_SCAN */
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
			if (e->error) { printf("trigger_scan error: %d (%s)\n", e->error, strerror(-e->error)); }
		}
	}
	printf("[scan triggered, waiting...]\n");
	sleep(4);

	/* GET_SCAN dump */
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
		if (len < 0) { perror("recv getscan"); break; }
		for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len)) {
			int alen;
			int freq = 0; int sig = 0; char ssid[64] = ""; unsigned char bssid[6] = {0};
			if (nh->nlmsg_type == NLMSG_DONE) { done = 1; break; }
			if (nh->nlmsg_type == NLMSG_ERROR) { done = 1; break; }
			gh = (struct genlmsghdr *)NLMSG_DATA(nh);
			if (gh->cmd != NL80211_CMD_NEW_SCAN_RESULTS) continue;
			alen = nh->nlmsg_len - NLMSG_LENGTH(GENL_HDRLEN);
			struct nlattr *na = (struct nlattr *)((char *)gh + GENL_HDRLEN);
			for (; NLA_OK(na, alen); na = NLA_NEXT(na, alen)) {
				int t = na->nla_type & NLA_TYPE_MASK;
				struct nlattr *pa;
				int plen;
				if (t == NL80211_ATTR_BSS) {
					pa = (struct nlattr *)NLA_DATA(na);
					plen = na->nla_len - NLA_HDRLEN;
				} else if (t <= 40) { /* already bss-level attrs (direct) */
					pa = na;
					plen = -1; /* signal single */
				} else {
					continue;
				}
				for (; plen < 0 || NLA_OK(pa, plen); pa = (plen < 0 ? NULL : NLA_NEXT(pa, plen))) {
					int tt = pa->nla_type & NLA_TYPE_MASK;
					void *d = NLA_DATA(pa);
					if (tt == NL80211_BSS_FREQUENCY) freq = *(uint32_t *)d;
					else if (tt == NL80211_BSS_SIGNAL_MBM) sig = *(int32_t *)d;
					else if (tt == NL80211_BSS_BSSID) memcpy(bssid, d, 6);
					else if (tt == NL80211_BSS_INFORMATION_ELEMENTS) {
						int ilen = pa->nla_len - NLA_HDRLEN;
						unsigned char *ie = (unsigned char *)d;
						int p = 0;
						while (p + 2 <= ilen) {
							int id = ie[p], elen = ie[p + 1];
							if (p + 2 + elen > ilen) break;
							if (id == 0) { int n = elen > 63 ? 63 : elen; memcpy(ssid, &ie[p + 2], n); ssid[n] = 0; }
							p += 2 + elen;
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

int main(int argc, char **argv)
{
	const char *ifname = (argc > 1) ? argv[1] : "wlan0";
	int fam, fd, ifidx;
	if (if_up(ifname) < 0) return 1;
	ifidx = if_nametoindex(ifname);
	if (!ifidx) { fprintf(stderr, "no ifindex for %s\n", ifname); return 1; }
	fd = nl_open();
	if (fd < 0) return 1;
	fam = genl_ctrl_resolve(fd, "nl80211");
	if (fam < 0) { fprintf(stderr, "nl80211 family not found\n"); close(fd); return 1; }
	printf("wifiscan: iface=%s ifindex=%d nl80211_fam=%d\n", ifname, ifidx, fam);
	wiphy_bands(fd, fam);
	set_reg(fd, fam, "CN");
	int n = scan(fd, fam, ifidx);
	close(fd);
	return n >= 0 ? 0 : 1;
}
