// SPDX-License-Identifier: GPL-2.0-only
/*
 * ramcon.c - 极简 "RAM console"（thor 本地补丁）
 *
 * 用途：这块板子没有可用的串口（UART 引脚在 tlmm 上、拿不到），而 printk 环形缓冲
 * 在打开显示驱动后 ~100ms 就卡死，导致完全看不到启动日志。这个 console 把所有
 * console 输出**额外**镜像到一段保留 DRAM（0xa7400000，256 KiB 环形缓冲），
 * 用户态可以直接 mmap 这段物理内存把日志读回来。
 *
 * 内存布局（小端）：
 *   0x00 : magic  "RCON" (0x4e4f4352)
 *   0x04 : 累计写入字节数（环形缓冲的写指针 = 该值 % DATA_SIZE）
 *   0x08 : 数据区大小
 *   0x0c : 保留
 *   0x10 : 环形文本数据
 */
#include <linux/console.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>

#define RAMCON_ADDR	0xa7400000UL
#define RAMCON_SIZE	(256 * 1024)
#define RAMCON_MAGIC	0x4e4f4352	/* "RCON" */
#define RAMCON_HDR	16
#define RAMCON_DATA_SIZE (RAMCON_SIZE - RAMCON_HDR)

static void __iomem *ramcon_base;
static u32 ramcon_pos;
static DEFINE_SPINLOCK(ramcon_lock);

static void ramcon_write(struct console *con, const char *s, unsigned int n)
{
	unsigned long flags;
	unsigned int i;

	if (!ramcon_base)
		return;

	spin_lock_irqsave(&ramcon_lock, flags);
	for (i = 0; i < n; i++) {
		iowrite8(s[i],
			 ramcon_base + RAMCON_HDR + (ramcon_pos % RAMCON_DATA_SIZE));
		ramcon_pos++;
	}
	iowrite32(ramcon_pos, ramcon_base + 4);
	spin_unlock_irqrestore(&ramcon_lock, flags);
}

static struct console ramcon_console = {
	.name	= "ramcon",
	.write	= ramcon_write,
	.flags	= CON_PRINTBUFFER | CON_ENABLED | CON_ANYTIME,
	.index	= -1,
};

static int __init ramcon_init(void)
{
	/*
	 * 注意：这块区域是"保留 RAM"，arm64 上 ioremap() 对 RAM 会失败，
	 * 必须用 memremap()（实测 ioremap 失败 → console 根本没注册）。
	 */
	ramcon_base = memremap(RAMCON_ADDR, RAMCON_SIZE, MEMREMAP_WB);
	if (!ramcon_base) {
		pr_err("ramcon: memremap 0x%lx failed\n", (unsigned long)RAMCON_ADDR);
		return -ENOMEM;
	}

	iowrite32(RAMCON_MAGIC, ramcon_base + 0);
	iowrite32(0, ramcon_base + 4);
	iowrite32(RAMCON_DATA_SIZE, ramcon_base + 8);
	iowrite32(0, ramcon_base + 12);
	ramcon_pos = 0;

	register_console(&ramcon_console);
	pr_info("ramcon: mirroring console to 0x%lx (%u KiB)\n",
		(unsigned long)RAMCON_ADDR, RAMCON_SIZE / 1024);
	return 0;
}
console_initcall(ramcon_init);
