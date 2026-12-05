#!/usr/bin/env python3
# mk_init_p182.py: 在 init_p181.c 基础上给 gadget 增加 RNDIS 功能（含 Windows os_desc）
src = '/mnt/f/thor/work/dts-mainline/scripts/init_p181.c'
dst = '/mnt/f/thor/work/dts-mainline/scripts/init_p182.c'
s = open(src, encoding='utf-8').read()

s = s.replace('probe181:', 'probe182(p181+RNDIS USB网卡):', 1)

anchor = '''	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");
	wf("/sys/kernel/config/usb_gadget/g1/UDC", udc);'''
assert anchor in s, 'gadget anchor not found'

block = '''	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/acm.GS0",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0");

	/* ---- RNDIS：USB 网卡（Windows 通过 os_desc 免驱自动识别）---- */
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0");
	wf("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0/dev_addr", "02:11:22:33:44:55");
	wf("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0/host_addr", "02:11:22:33:44:66");
	mkdirat("/sys/kernel/config/usb_gadget/g1/os_desc");
	wf("/sys/kernel/config/usb_gadget/g1/os_desc/use", "1");
	wf("/sys/kernel/config/usb_gadget/g1/os_desc/b_vendor_code", "0xcd");
	wf("/sys/kernel/config/usb_gadget/g1/os_desc/qw_sign", "MSFT100");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0/os_desc");
	mkdirat("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0/os_desc/interface.rndis");
	wf("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0/os_desc/interface.rndis/compatible_id", "RNDIS");
	wf("/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0/os_desc/interface.rndis/sub_compatible_id", "5162001");
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/functions/rndis.usb0",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1/rndis.usb0");
	sc3(SYS_symlinkat, (s64)"/sys/kernel/config/usb_gadget/g1/configs/c.1",
	    AT_FDCWD, (s64)"/sys/kernel/config/usb_gadget/g1/os_desc/c.1");

	wf("/sys/kernel/config/usb_gadget/g1/UDC", udc);'''

s = s.replace(anchor, block, 1)
open(dst, 'w', encoding='utf-8').write(s)
print('init_p182.c 已生成')
