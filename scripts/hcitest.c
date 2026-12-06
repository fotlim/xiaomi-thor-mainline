/* hcitest: bring hci0 up and run a short BR/EDR inquiry.
 * Proves the QCA BT controller is fully functional after firmware download.
 * Built static, run from the thor initramfs console as "hci".
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <sys/time.h>

#ifndef AF_BLUETOOTH
#define AF_BLUETOOTH 31
#endif
#define BTPROTO_HCI 1
#define HCI_CHANNEL_RAW 0

struct sockaddr_hci {
	unsigned short hci_family;
	unsigned short hci_dev;
	unsigned short hci_channel;
};

struct hci_dev_req {
	uint16_t dev_id;
	uint32_t dev_opt;
};

#define HCIDEVUP   _IOW('H', 201, int)
#define HCIDEVDOWN _IOW('H', 202, int)
#define HCIGETDEVINFO _IOR('H', 211, int)

typedef struct { uint8_t b[6]; } bdaddr_t;

struct hci_dev_info {
	uint16_t dev_id;
	char name[8];
	bdaddr_t bdaddr;
	uint32_t flags;
	uint8_t type;
	uint8_t features[8];
	uint32_t pkt_type;
	uint32_t link_policy;
	uint32_t link_mode;
	uint16_t acl_mtu;
	uint16_t acl_pkts;
	uint16_t sco_mtu;
	uint16_t sco_pkts;
	uint32_t stat[10];
};

static int hci_open_dev(int dev)
{
	struct sockaddr_hci a;
	int fd = socket(AF_BLUETOOTH, SOCK_RAW, BTPROTO_HCI);
	if (fd < 0) { perror("socket"); return -1; }
	memset(&a, 0, sizeof(a));
	a.hci_family = AF_BLUETOOTH;
	a.hci_dev = dev;
	a.hci_channel = HCI_CHANNEL_RAW;
	if (bind(fd, (struct sockaddr *)&a, sizeof(a)) < 0) {
		perror("bind"); close(fd); return -1;
	}
	return fd;
}

int main(void)
{
	int fd, ctl;
	int dev = 0;
	unsigned char cmd[8];
	unsigned char buf[512];
	int n, i, results = 0, complete = 0, status = -1;

	setvbuf(stdout, NULL, _IONBF, 0);

	ctl = socket(AF_BLUETOOTH, SOCK_RAW, BTPROTO_HCI);
	if (ctl < 0) { perror("socket ctl"); return 1; }
	if (ioctl(ctl, HCIDEVUP, dev) < 0 && errno != EALREADY) {
		printf("HCIDEVUP failed: %s\n", strerror(errno));
		return 1;
	}
	printf("hci%d up\n", dev);
	{
		struct hci_dev_info di;
		memset(&di, 0, sizeof(di));
		di.dev_id = dev;
		if (ioctl(ctl, HCIGETDEVINFO, &di) == 0) {
			printf("name=%s bdaddr=%02x:%02x:%02x:%02x:%02x:%02x flags=0x%x\n",
			       di.name, di.bdaddr.b[5], di.bdaddr.b[4], di.bdaddr.b[3],
			       di.bdaddr.b[2], di.bdaddr.b[1], di.bdaddr.b[0], di.flags);
		} else {
			printf("HCIGETDEVINFO failed: %s\n", strerror(errno));
		}
	}
	close(ctl);
	sleep(2);

	fd = hci_open_dev(dev);
	if (fd < 0) return 1;
	{
		struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
		setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	}

	/* HCI_Inquiry: GIAC, length 8 (10.24 s), unlimited responses */
	cmd[0] = 0x01;            /* HCI_COMMAND_PKT */
	cmd[1] = 0x01; cmd[2] = 0x04; /* opcode 0x0401 */
	cmd[3] = 0x05;
	cmd[4] = 0x33; cmd[5] = 0x8b; cmd[6] = 0x9e;
	cmd[7] = 0x08;

	printf("sending HCI_Inquiry...\n");
	if (write(fd, cmd, 8) != 8) { perror("write"); return 1; }

	time_t t0 = time(NULL);
	while (time(NULL) - t0 < 15) {
		n = read(fd, buf, sizeof(buf));
		if (n < 0) {
			if (errno == EAGAIN || errno == EINTR) { usleep(100000); continue; }
			perror("read"); break;
		}
		if (n >= 2) {
			unsigned ev = buf[0];
			printf("evt type=0x%02x len=%d", ev, buf[1]);
			if (ev == 0x0f && n >= 3) { /* HCI_EV_CMD_STATUS */
				status = buf[3];
				printf(" status=0x%02x", status);
			}
			if (ev == 0x02) results++;
			if (ev == 0x01) { complete = 1; }
			printf("\n");
		}
		if (complete) break;
	}
	printf("inquiry done: results=%d complete=%d status=%d\n",
	       results, complete, status);
	close(fd);
	return 0;
}
