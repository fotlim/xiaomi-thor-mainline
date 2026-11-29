/*
 * 裸机环境下的 setjmp/longjmp 桩：
 * puff 只在出错时用 longjmp；正常解压时 setjmp 返回 0 就够了。
 * 万一真出错，直接原地停住（比带着错误状态继续跑安全）。
 */
typedef unsigned long ulong;

int _setjmp(void *buf)
{
	(void)buf;
	return 0;
}

void __longjmp_chk(void *buf, int val)
{
	(void)buf;
	(void)val;
	for (;;)
		;
}

/* 某些编译路径会直接引用 longjmp */
void longjmp(void *buf, int val)
{
	__longjmp_chk(buf, val);
}