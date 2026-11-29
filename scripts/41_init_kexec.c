/*
 * thor 两级启动 init（glibc 静态）—— 屏幕版
 *  stage1（厂商 DT）: 打印 → kexec 装载我们的 Image + DTB → kexec -e
 *  stage2（我们的 DT）: 打印醒目横幅并**一直停在这里**（方便人看屏幕）
 * 编译：aarch64-linux-gnu-gcc -static -O2 -o init init.c
 */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *CMDLINE =
    "console=tty0 loglevel=7 ignore_loglevel panic=10 PMOS_NOSPLASH thor_stage2";

static int read_all(const char *path, char *buf, int n)
{
	int fd = open(path, O_RDONLY), r;
	if (fd < 0)
		return -1;
	r = read(fd, buf, n - 1);
	close(fd);
	if (r < 0)
		return -1;
	buf[r] = 0;
	return r;
}

static void kmsg(const char *msg)
{
	int fd = open("/dev/kmsg", O_WRONLY);
	char line[600];
	int len = snprintf(line, sizeof(line), "thor-init: %s", msg);
	if (fd < 0) {
		mknod("/dev/kmsg", S_IFCHR | 0600, makedev(1, 11));
		fd = open("/dev/kmsg", O_WRONLY);
	}
	if (fd >= 0) {
		if (write(fd, line, len) < 0)
			;
		close(fd);
	}
}

static void say(const char *msg)
{
	printf("%s\n", msg);
	fflush(stdout);
	kmsg(msg);
}

static void say_file(const char *label, const char *path)
{
	char buf[1024];
	if (read_all(path, buf, sizeof(buf)) < 0) {
		printf("%s<读不到 %s>\n", label, path);
		fflush(stdout);
		return;
	}
	printf("%s%s\n", label, buf);
	fflush(stdout);
}

static void hold(const char *why)
{
	say(why);
	say("[hold] 停在 initramfs 里不动了（长按电源 10 秒可重启）");
	for (;;)
		sleep(3600);
}

int main(void)
{
	char cmd[1024];
	int ok = 1;

	mount("proc", "/proc", "proc", 0, NULL);
	mount("sysfs", "/sys", "sysfs", 0, NULL);
	mount("devtmpfs", "/dev", "devtmpfs", 0, NULL);

	printf("\n\n");
	printf("##################################################\n");
	printf("#   mainline Linux on Xiaomi 12S Ultra (thor)    #\n");
	printf("##################################################\n");
	fflush(stdout);

	if (read_all("/proc/cmdline", cmd, sizeof(cmd)) < 0) {
		ok = 0;
		say("[warn] 读 cmdline 失败，按 stage1 处理");
	}

	if (ok && strstr(cmd, "thor_stage2")) {
		printf("\n\n");
		printf("##################################################\n");
		printf("#  STAGE 2 : RUNNING ON **OUR OWN DEVICE TREE**   #\n");
		printf("##################################################\n");
		say("STAGE 2 alive -> 说明 kexec 成功，第二个内核用的是我们的 DTB");
		say_file("[model  ] ", "/proc/device-tree/model");
		say_file("[kernel ] ", "/proc/version");
		say_file("[compat ] ", "/proc/device-tree/compatible");
		hold("[ok] 第二级启动完成");
	}

	printf("\n>>> STAGE 1 : stock DT, loading our kernel + DTB via kexec <<<\n");
	fflush(stdout);
	say("STAGE 1 alive (stock DT)");
	say_file("[model  ] ", "/proc/device-tree/model");

	say("[1/2] kexec -l /Image --dtb /thor-local.dtb ...");
	pid_t p = fork();
	if (p == 0) {
		char *argv[] = {
			"/kexec", "-l", "/Image",
			"--dtb", "/thor-local.dtb",
			"--command-line", (char *)CMDLINE,
			NULL
		};
		execv("/kexec", argv);
		perror("execv kexec -l");
		_exit(127);
	}
	if (p < 0)
		hold("[fail] fork() 失败");

	int st = 0;
	waitpid(p, &st, 0);
	if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) {
		char m[128];
		snprintf(m, sizeof(m), "[fail] kexec -l 退出码=%d", WEXITSTATUS(st));
		hold(m);
	}
	say("[2/2] kexec -e 跳转到新内核 ...");
	{
		char *argv[] = { "/kexec", "-e", NULL };
		execv("/kexec", argv);
		perror("execv kexec -e");
	}
	hold("[fail] kexec -e 没跳成功");
	return 0;
}