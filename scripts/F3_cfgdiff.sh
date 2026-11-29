#!/bin/bash
CFG=/home/builder/thor-mainline/linux/build/.config
BAK=$CFG.bak-before-ufs
echo "=== 配置差异（昨天能启动的 -> 今天卡死的）==="
diff <(sort "$BAK") <(sort "$CFG") | grep -E '^[<>]' | sort -k2 | head -80
echo
echo "=== 统计 ==="
diff <(sort "$BAK") <(sort "$CFG") | grep -c '^[<>]'