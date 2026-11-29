/* 最小 glibc 静态 init（永不让 main 返回）：判断 glibc init 能不能活 */
#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <unistd.h>
#include <fcntl.h>

int main(void)
{
	char buf[1024];
	int r, fd;

	printf("\n[glibc-init-test] alive\n");
	fflush(stdout);

	r = mount("proc", "/proc", "proc", 0, NULL);
	printf("[glibc-init-test] mount proc -> %d\n", r);
	fflush(stdout);

	fd = open("/proc/cmdline", O_RDONLY);
	if (fd >= 0) {
		r = read(fd, buf, sizeof(buf) - 1);
		close(fd);
		if (r > 0) {
			buf[r] = 0;
			printf("[glibc-init-test] cmdline: %.160s\n", buf);
			fflush(stdout);
		}
	}

	printf("[glibc-init-test] holding forever (never return)\n");
	fflush(stdout);
	for (;;)
		sleep(3600);
}