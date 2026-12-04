#!/usr/bin/env python3
# add_sweep_printk.py: 扫描结束后立刻 printk 输出（绕过 sysfs/日志环问题）
P = '/mnt/f/thor/work/kernels/linux-6.14/drivers/power/supply/qcom_battmgr.c'
s = open(P, encoding='utf-8').read()

if 'thor-sw:' in s:
    print('已有 printk')
    raise SystemExit(0)

old = """		thor_sweep_len += scnprintf(thor_sweep_buf + thor_sweep_len - 1,
					    sizeof(thor_sweep_buf) - thor_sweep_len + 1,
					    ret ? "%d:x " : "%d:%u ",
					    i, ret ? 0 : battmgr->thor_last);
	}
}"""
new = """		thor_sweep_len += scnprintf(thor_sweep_buf + thor_sweep_len - 1,
					    sizeof(thor_sweep_buf) - thor_sweep_len + 1,
					    ret ? "%d:x " : "%d:%u ",
					    i, ret ? 0 : battmgr->thor_last);
	}

	/* 直接用 printk 输出（sysfs 参数目录没被创建，日志环又容易被冲掉） */
	{
		int off = 0, total = (int)strlen(thor_sweep_buf);

		while (off < total) {
			char part[200];
			int n = total - off;

			if (n > 190)
				n = 190;
			memcpy(part, thor_sweep_buf + off, n);
			part[n] = 0;
			printk(KERN_ERR "thor-sw: %s\\n", part);
			off += n;
		}
	}
}"""

assert old in s, 'anchor not found'
s = s.replace(old, new, 1)
open(P, 'w', encoding='utf-8').write(s)
print('已加 printk 输出')