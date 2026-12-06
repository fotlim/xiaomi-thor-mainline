/* Read a bounded sample of /dev/input/event0 and print decoded fields.
 * Used to prove the FTM5 driver reports real multi-touch coordinates.
 */
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	struct input_event ev;
	int fd, frames = 0, touches = 0, reports = 0;
	int seconds = argc > 1 ? atoi(argv[1]) : 40;
	time_t end;

	setvbuf(stdout, NULL, _IONBF, 0);
	fd = open("/dev/input/event0", O_RDONLY | O_NONBLOCK);
	if (fd < 0) {
		perror("/dev/input/event0");
		return 1;
	}
	printf("listening on event0 for %d s\n", seconds);
	end = time(NULL) + seconds;
	while (time(NULL) < end) {
		struct pollfd p = { .fd = fd, .events = POLLIN };
		if (poll(&p, 1, 500) <= 0)
			continue;
		while (read(fd, &ev, sizeof(ev)) == sizeof(ev)) {
			if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
				frames++;
				continue;
			}
			if (ev.type == EV_ABS) {
				if (ev.code == ABS_MT_POSITION_X || ev.code == ABS_MT_POSITION_Y)
					touches++;
				if (ev.code == ABS_MT_TRACKING_ID)
					reports++;
				printf("ABS code=%u value=%d\n", ev.code, ev.value);
			} else if (ev.type == EV_KEY && ev.code == BTN_TOUCH) {
				printf("BTN_TOUCH value=%d\n", ev.value);
			}
		}
	}
	printf("summary: syn_frames=%d mt_pos=%d tracking_ids=%d\n",
	       frames, touches, reports);
	close(fd);
	return touches ? 0 : 2;
}
