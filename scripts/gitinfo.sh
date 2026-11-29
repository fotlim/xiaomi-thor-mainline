#!/bin/bash
# gitinfo.sh: 看看工作区体积、大文件、git/gh 工具情况
cd /mnt/f/thor/work/dts-mainline || exit 1
echo "=== 目录体积 ==="
du -sh . dt out ref scripts 2>/dev/null
echo
echo "=== >5MB 的文件 ==="
find . -type f -size +5M -printf '%10s  %p\n' 2>/dev/null | sort -rn | head -20
echo
echo "=== 大文件总量 ==="
find . -type f -size +5M -printf '%s\n' 2>/dev/null | awk '{s+=$1} END {printf "%.1f MiB\n", s/1048576}'
echo
echo "=== 全部文件数 / 总量 ==="
find . -type f | wc -l
du -sh --exclude=.git . 2>/dev/null
echo
echo "=== 工具 ==="
command -v git && git --version
command -v gh || echo "gh: 没有安装"
echo
echo "=== 现有 .git? ==="
ls -d .git 2>/dev/null || echo "没有 .git"