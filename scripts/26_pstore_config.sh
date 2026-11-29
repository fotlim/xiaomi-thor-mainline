#!/bin/bash
# 打开 pstore/ramoops（无屏调试闭环的关键：内核日志写进 ramoops，重启回 Android 再读）
set -o pipefail
K=/home/builder/thor-mainline/linux
cd "$K" || exit 1
./scripts/config --file build/.config -e PSTORE
./scripts/config --file build/.config -e PSTORE_RAM
./scripts/config --file build/.config -e PSTORE_CONSOLE
./scripts/config --file build/.config -e PSTORE_PMSG
./scripts/config --file build/.config -e PSTORE_FTRACE
./scripts/config --file build/.config -e PSTORE_DEFAULT_KMSG_BYTES
make O=build olddefconfig >/dev/null 2>&1
grep -E '^CONFIG_(PSTORE|PSTORE_RAM|PSTORE_CONSOLE|PSTORE_PMSG|PSTORE_FTRACE)=' build/.config