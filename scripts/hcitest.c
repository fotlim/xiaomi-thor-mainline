/* Initramfs hci0 smoke test. Run as the sole HCI command issuer, not alongside
 * bluetoothd. Default: passive LE, then BR/EDR inquiry if LE unsupported/empty.
 * --le-only never sends inquiry; --inquiry skips LE. Count reports, not unique
 * devices; never log identities or payloads. Exit: 0 found, 2 empty, 3 timeout,
 * 1 error. Empty describes this observation window, not RF functionality. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

/* Linux HCI raw socket ABI; keep the initramfs independent of libbluetooth. */
#define BTPROTO_HCI 1
#define SOL_HCI 0
#define HCI_FILTER 2
#define HCIDEVUP _IOW('H', 201, int)
struct sockaddr_hci { sa_family_t family; uint16_t dev, channel; };
struct hci_filter { uint32_t type_mask, event_mask[2]; uint16_t opcode; };

enum { INQ_DONE = 0x01, INQ_RESULT = 0x02, INQ_RSSI = 0x22, INQ_EXT = 0x2f,
       INQUIRY = 0x0401, CANCEL = 0x0402 };
enum { COMMAND_PKT = 1, EVENT_PKT = 4, CMD_COMPLETE = 0x0e, CMD_STATUS = 0x0f,
       HW_ERROR = 0x10, LE_META = 0x3e, ADV_REPORT = 0x02,
       EXT_ADV_REPORT = 0x0d, SCAN_TIMEOUT = 0x11 };
enum { LE_PARAMS = 0x200b, LE_ENABLE = 0x200c,
       EXT_PARAMS = 0x2041, EXT_ENABLE = 0x2042 };
enum { ACK_MS = 2000, SCAN_MS = 5000, INQUIRY_MS = 7200, MAX_EVENT = 3 + 255 };
enum { LE_UNAVAILABLE = 4 }; /* internal fallback signal, never an exit code */

static volatile sig_atomic_t interrupted;
static void interrupt_scan(int sig) { (void)sig; interrupted = 1; }

static int64_t now_ms(void)
{
	struct timespec ts;
	if (clock_gettime(CLOCK_MONOTONIC, &ts) < 0) return -1;
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* All deadlines are absolute, including when irrelevant events arrive nonstop.
 * Return 1 for a complete H4 event, 0 for deadline, -1 for error. */
static int next_event(int fd, int64_t until, uint8_t *b, int cleanup)
{
	struct pollfd p = { .fd = fd, .events = POLLIN };
	for (;;) {
		int64_t now = now_ms();
		int r;
		ssize_t n;
		if (now < 0) return -1;
		if (interrupted && !cleanup) { errno = EINTR; return -1; }
		if (now >= until) return 0;
		r = poll(&p, 1, (int)(until - now));
		if (r < 0 && errno == EINTR) continue;
		if (r <= 0) return r;
		if (p.revents & (POLLERR | POLLHUP | POLLNVAL)) { errno = EIO; return -1; }
		n = recv(fd, b, MAX_EVENT, MSG_TRUNC | MSG_DONTWAIT);
		if (n < 0 && (errno == EINTR || errno == EAGAIN)) continue;
		if (n < 0) return -1;
		if (n < 3 || b[0] != EVENT_PKT || n != 3 + b[2]) { errno = EPROTO; return -1; }
		if (b[1] == HW_ERROR) { errno = EIO; return -1; }
		return 1;
	}
}

/* Inquiry is asynchronous (wait for Command Status then Inquiry Complete).
 * Scan commands and Inquiry Cancel require Command Complete, not Status. */
static int command(int fd, uint16_t op, const uint8_t *args, size_t len,
                   int cleanup, int *sent)
{
	uint8_t pkt[4 + 255] = { COMMAND_PKT, (uint8_t)op, (uint8_t)(op >> 8), (uint8_t)len };
	uint8_t b[MAX_EVENT];
	int64_t start = now_ms();
	ssize_t n;
	*sent = 0;
	if (start < 0) return -1;
	if (interrupted && !cleanup) { errno = EINTR; return -1; }
	if (len) memcpy(pkt + 4, args, len);
	n = send(fd, pkt, 4 + len, MSG_DONTWAIT);
	if (n < 0) return -1;
	if ((size_t)n != 4 + len) { errno = EIO; return -1; }
	*sent = 1;
	for (;;) {
		int r = next_event(fd, start + ACK_MS, b, cleanup);
		if (r == 0) errno = ETIMEDOUT;
		if (r <= 0) return -1;
		if (b[1] == CMD_COMPLETE) {
			if (b[2] < 3) break;
			if ((b[4] | b[5] << 8) != op) continue;
			if (b[2] != 4 || (op == INQUIRY && !b[6])) break;
			return b[6];
		}
		if (b[1] == CMD_STATUS) {
			if (b[2] != 4) break;
			if ((b[5] | b[6] << 8) == op && (b[3] || op == INQUIRY)) return b[3];
		}
	}
	errno = EPROTO;
	return -1;
}

/* Validate the entire variable-length event before counting any reports. */
static int count_reports(const uint8_t *b, int ext)
{
	const uint8_t *p = b + 3;
	size_t left = b[2], fixed = ext ? 24 : 10, len_at = ext ? 23 : 8;
	unsigned int count, i;
	if (b[1] != LE_META) return 0;
	if (left < 1) goto malformed;
	if (ext && p[0] == SCAN_TIMEOUT) {
		if (left != 1) goto malformed;
		errno = ETIMEDOUT;
		return -1;
	}
	if (p[0] != (ext ? EXT_ADV_REPORT : ADV_REPORT)) return 0;
	if (left < 2 || p[1] == 0) goto malformed;
	count = p[1]; p += 2; left -= 2;
	for (i = 0; i < count; i++) {
		size_t size;
		if (left < fixed) goto malformed;
		size = fixed + p[len_at]; /* legacy fixed includes trailing RSSI */
		if (size > left) goto malformed;
		p += size; left -= size;
	}
	if (left == 0) return (int)count;
malformed:
	errno = EPROTO;
	return -1;
}

static int failure(const char *phase, int rc)
{
	int e = errno;
	if (rc < 0)
		fprintf(stderr, "%s: %s\n", phase, strerror(e));
	else
		fprintf(stderr, "%s: HCI status=0x%02x\n", phase, rc);
	return rc < 0 && e == ETIMEDOUT ? 3 : 1;
}

static int inquiry(int fd)
{
	/* GIAC (little-endian), 4 * 1.28 s, unlimited responses. */
	static const uint8_t args[] = { 0x33, 0x8b, 0x9e, 4, 0 };
	uint8_t b[MAX_EVENT];
	unsigned int reports = 0;
	int sent, r, ret;
	int64_t start;
	printf("hci0 BR/EDR inquiry: window_ms=5120\n");
	r = command(fd, INQUIRY, args, sizeof(args), 0, &sent);
	if (r) {
		ret = failure("start inquiry", r);
		if (r > 0 || !sent) return ret;
	} else if ((start = now_ms()) < 0) {
		ret = failure("clock", -1);
	} else {
		while ((r = next_event(fd, start + INQUIRY_MS, b, 0)) == 1) {
			if (b[1] == INQ_DONE) {
				if (b[2] != 1) break;
				if (b[3]) return failure("inquiry complete", b[3]);
				printf("inquiry result=%s reports=%u\n", reports ? "found" : "empty", reports);
				return reports ? 0 : 2;
			}
			if (b[1] == INQ_RESULT || b[1] == INQ_RSSI || b[1] == INQ_EXT) {
				unsigned int n = b[2] ? b[3] : 0;
				if (!n) break;
				if (b[1] == INQ_EXT) {
					if (n != 1 || b[2] != 255) break;
				} else if (b[2] != 1 + 14 * n &&
				           !(b[1] == INQ_RSSI && b[2] == 1 + 15 * n)) break;
				reports += n;
			}
		}
		if (r >= 0) errno = r == 0 ? ETIMEDOUT : EPROTO;
		ret = failure("inquiry events", -1);
	}
	r = command(fd, CANCEL, NULL, 0, 1, &sent);
	if (r) (void)failure("cancel inquiry", r);
	return ret;
}

static int scan(int fd)
{
	/* Public own address, accept all, passive on 1M PHY. Both 16-bit
	 * intervals are little-endian 0x0010 (10 ms), window == interval. */
	static const uint8_t ext_params[] = { 0, 0, 1, 0, 16, 0, 16, 0 };
	static const uint8_t le_params[] = { 0, 16, 0, 16, 0, 0, 0 };
	/* Filter duplicates; extended controller stops after 10 s as a backup. */
	static const uint8_t on[] = { 1, 1, 0xe8, 0x03, 0, 0 }, off[6] = { 0 };
	uint8_t b[MAX_EVENT];
	unsigned int reports = 0;
	int sent, ext = 1, r, ret = 0;
	int64_t start;

	r = command(fd, EXT_PARAMS, ext_params, sizeof(ext_params), 0, &sent);
	/* Unknown command, unsupported feature, or controller in legacy mode.
	 * Do not retry a missing acknowledgement or turn off another scan. */
	if (r == 0x01 || r == 0x11 || r == 0x0c) {
		ext = 0;
		r = command(fd, LE_PARAMS, le_params, sizeof(le_params), 0, &sent);
	}
	if (r) {
		int err = failure("set scan parameters", r);
		return r == 0x01 || r == 0x11 ? LE_UNAVAILABLE : err;
	}
	printf("hci0 LE passive scan: mode=%s window_ms=%d\n", ext ? "extended" : "legacy", SCAN_MS);
	r = command(fd, ext ? EXT_ENABLE : LE_ENABLE, on, ext ? 6 : 2, 0, &sent);
	if (r) {
		ret = failure("enable scan", r);
		if (r == 0x01 || r == 0x11) return LE_UNAVAILABLE;
		if (r > 0 || !sent) return ret;
		/* On a lost enable ACK the controller might have started scanning. */
	} else if ((start = now_ms()) < 0) {
		ret = failure("clock", -1);
	} else {
		while ((r = next_event(fd, start + SCAN_MS, b, 0)) == 1) {
			r = count_reports(b, ext);
			if (r < 0) break;
			reports += (unsigned int)r;
		}
		if (r < 0) ret = failure("scan events", r);
	}
	/* Enable/disable share an opcode. A delayed enable ACK cannot turn an
	 * earlier failure into success; an uncertain stop is never called empty. */
	r = command(fd, ext ? EXT_ENABLE : LE_ENABLE, off, ext ? 6 : 2, 1, &sent);
	if (r) {
		int stop = failure("disable scan", r);
		if (!ret) ret = stop;
	}
	if (ret) return ret;
	printf("scan result=%s reports=%u\n", reports ? "found" : "empty", reports);
	return reports ? 0 : 2;
}

int main(int argc, char **argv)
{
	struct sockaddr_hci addr = { .family = AF_BLUETOOTH, .dev = 0, .channel = 0 };
	struct hci_filter filter = { .type_mask = 1U << EVENT_PKT,
		.event_mask = { (1U << CMD_COMPLETE) | (1U << CMD_STATUS) | (1U << HW_ERROR) |
		                (1U << INQ_RESULT) | (1U << INQ_DONE),
		                (1U << (LE_META - 32)) | (1U << (INQ_RSSI - 32)) | (1U << (INQ_EXT - 32)) } };
	int le_only = argc == 2 && !strcmp(argv[1], "--le-only");
	int classic = argc == 2 && !strcmp(argv[1], "--inquiry");
	struct sigaction sa = { .sa_handler = interrupt_scan };
	int fd, ret = 1;
	if (argc != 1 && !le_only && !classic) {
		fprintf(stderr, "usage: hcitest [--le-only | --inquiry]\n");
		return 1;
	}
	setvbuf(stdout, NULL, _IONBF, 0);
	sa.sa_flags = 0;
	sigemptyset(&sa.sa_mask);
	if (sigaction(SIGINT, &sa, NULL) || sigaction(SIGTERM, &sa, NULL) ||
	    sigaction(SIGALRM, &sa, NULL)) { perror("sigaction"); return 1; }
	/* Hard bound: a wedged controller must never leave the console blocked
	 * in wait4() for an unbounded time. */
	alarm(SCAN_MS / 1000 * 2 + INQUIRY_MS / 1000 + 30);
	fd = socket(AF_BLUETOOTH, SOCK_RAW, BTPROTO_HCI);
	if (fd < 0) { perror("HCI socket"); return 1; }
	if (ioctl(fd, HCIDEVUP, 0) < 0 && errno != EALREADY) perror("HCIDEVUP");
	else if (setsockopt(fd, SOL_HCI, HCI_FILTER, &filter, sizeof(filter)) < 0) perror("HCI_FILTER");
	else if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) perror("HCI bind");
	else if (classic) ret = inquiry(fd);
	else {
		ret = scan(fd);
		if (!le_only && (ret == 2 || ret == LE_UNAVAILABLE)) ret = inquiry(fd);
		if (ret == LE_UNAVAILABLE) ret = 1;
	}
	printf("hcitest result=%s\n", ret == 0 ? "found" : ret == 2 ? "empty" : ret == 3 ? "timeout" : "error");
	close(fd);
	return ret;
}
