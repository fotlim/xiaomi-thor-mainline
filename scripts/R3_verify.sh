#!/bin/bash
echo "=== 解码内容核对（前 8 行）==="
head -c 400 /mnt/f/thor/work/dts-mainline/out/fake_decoded.txt
echo
echo "=== 与原文比对 ==="
python3 - <<'PY'
orig = ("[fake] deferred probe pending: 100000.clock-controller\n"
        "[fake] deferred probe pending: 1d80000.phy qmp-ufs\n"
        "[fake] ufs_qcom_probe failed, ret=-517\n") * 40
got = open('/mnt/f/thor/work/dts-mainline/out/fake_decoded.txt', encoding='utf-8', errors='replace').read()
print('长度一致:', len(orig) == len(got), len(orig), len(got))
print('内容一致:', orig == got)
if orig != got:
    for i, (a, b) in enumerate(zip(orig, got)):
        if a != b:
            print('首个差异位置', i, repr(a), repr(b)); break
PY