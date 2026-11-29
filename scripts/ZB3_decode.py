#!/usr/bin/env python3
# ZB3: 精确解码 auto-probe-log.txt
#
# 背景（今天下午重新核算出来的、之前一直被粗略判读掩盖的规律）：
#   正常完成 : delay ≈ T + 13.6   (T = init 里最后一次 sysrq-b 之前的秒数)
#   挂死     : delay ≈ WD + 10.7  (看门狗核到点自己 SYSTEM_RESET；WD = loader 的看门狗秒数)
#   两者相差 22 s（WD = T + 25），所以只要知道 T/WD 就能一刀切开。
#
# 旧脚本只按 "delay < 60 => 崩溃" 判，把 s60/s90/s120 都误判成"正常"了。
# 用法: python3 ZB3_decode.py [log] [TT]
import sys, re

LOG = sys.argv[1] if len(sys.argv) > 1 else '/mnt/f/thor/work/dts-mainline/out/auto-probe-log.txt'

# 探针 -> (T, WD)；None 表示这轮构建的宏不在手上，只报原始 delay
TABLE = {
    's10': (18, 43), 's20': (28, 53), 's30': (38, 63), 's40': (48, 73),
    's60': (68, 93), 's90': (98, 123), 's120': (128, 153),
    't2x10': (28, 53), 't2x20': (48, 73),
    't1x30': (39, 64), 't30x1': (39, 64),
    't5x30': (43, 68), 't15x30': (53, 78), 't25x30': (63, 88), 't30x30': (68, 93),
    'bnomap': (60, 100), 'bmt1': (60, 100),
    'nhz1': (60, 150), 'nhz2': (60, 150), 'nhz3': (60, 150),
    'zb90': (60, 90), 'zbidoff': (60, 90), 'zbmc1': (60, 90),
    'zbg1': (60, 90), 'zbnwd': (60, 0),
}

rows = []
for line in open(LOG, encoding='utf-16', errors='replace'):
    m = re.search(r'RESULT\s+(\S+)\s*:\s*delay=([0-9.]+)s', line)
    if m:
        rows.append((m.group(1), float(m.group(2))))

print('%-8s %7s  %8s %8s   %s' % ('probe', 'delay', 'T+13.6', 'WD+10.7', 'verdict'))
surv = hung = 0
for name, d in rows:
    tw = TABLE.get(name)
    if not tw:
        print('%-8s %7.1f  %8s %8s   ?' % (name, d, '-', '-'))
        continue
    T, WD = tw
    exp_ok = T + 13.6
    exp_wd = WD + 10.7
    # 12 s 容差：两个假设本身就差 22 s
    e_ok = abs(d - exp_ok)
    e_wd = abs(d - exp_wd) if WD else 1e9
    if e_ok < 12 and e_ok <= e_wd:
        verdict = 'OK  (正常完成)'; surv += 1
    elif e_wd < 12:
        verdict = 'HUNG(看门狗救人)'; hung += 1
    else:
        verdict = '??  两头都不像'
    print('%-8s %7.1f  %8.1f %8.1f   %s' % (name, d, exp_ok, exp_wd, verdict))

print('\n合计: 正常 %d 次 / 挂死 %d 次  (挂死率 %.0f%%)' %
      (surv, hung, 100.0 * hung / max(1, surv + hung)))