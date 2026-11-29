#!/bin/bash
cd /home/builder/thor-mainline/linux/build || exit 1
echo "=== pstore/ramoops initcall entries ==="
grep -E '__initcall.*(pstore|ramoops)' System.map
echo
echo "=== source initcall levels ==="
grep -nE 'initcall|module_init|late_initcall|core_initcall|postcore_initcall' /home/builder/thor-mainline/linux/fs/pstore/inode.c | tail -5
echo "--- ram.c ---"
grep -nE 'initcall|module_init|late_initcall|core_initcall|postcore_initcall' /home/builder/thor-mainline/linux/fs/pstore/ram.c | tail -5
echo
echo "=== sysfs_init level ==="
grep -nE 'initcall' /home/builder/thor-mainline/linux/fs/sysfs/mount.c | tail -3