#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== errno 131 ==="
python3 - <<'PY'
import errno
print(131, errno.errorcode.get(131))
PY

echo "=== ENOTRECOVERABLE in regulator core ==="
grep -rn 'ENOTRECOVERABLE' drivers/regulator/ include/linux/regulator/ 2>/dev/null | head -20

echo "=== where is the rcg warning ==="
grep -rn "update its configuration" drivers/clk/qcom/ | head

echo "=== clk-rcg2.c 120-150 ==="
sed -n '120,150p' drivers/clk/qcom/clk-rcg2.c