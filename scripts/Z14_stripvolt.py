#!/usr/bin/env python3
"""把 regulators-1（pm8350c）块里所有 regulator-min/max-microvolt 去掉。

理由：pm8350c 的 ldo9 在 devm_regulator_register() 里返回 -131
(ENOTRECOVERABLE)，正是 core 的 machine_constraints_voltage() 在
apply_uV 路径上读/设电压失败导致的。去掉 min/max 后 apply_uV 为 0，
这段逻辑直接跳过，稳压器按 bootloader 留下的电压工作。
"""
import re
import sys

src = sys.argv[1]
dst = sys.argv[2]
data = open(src).read().split('\n')

out = []
depth = 0
inside = False
base_depth = None
removed = 0

for line in data:
    stripped = line.strip()

    if not inside and re.match(r'^\s*regulators-1\s*\{', line):
        inside = True
        base_depth = depth
        out.append(line)
        depth += line.count('{') - line.count('}')
        continue

    if inside:
        if stripped.startswith('regulator-min-microvolt') or stripped.startswith('regulator-max-microvolt'):
            removed += 1
            depth += line.count('{') - line.count('}')
            if depth <= base_depth:
                inside = False
            continue
        out.append(line)
        depth += line.count('{') - line.count('}')
        if depth <= base_depth:
            inside = False
        continue

    out.append(line)

open(dst, 'w').write('\n'.join(out))
print(f"removed {removed} lines -> {dst}")