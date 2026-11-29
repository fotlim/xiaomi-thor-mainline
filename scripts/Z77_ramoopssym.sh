#!/bin/bash
cd /home/builder/thor-mainline/linux/build || exit 1
echo "=== ramoops symbols in System.map ==="
grep -i 'ramoops' System.map | head -30
echo
echo "=== pstore symbols ==="
grep -iE ' (pstore|ramoops|persistent_ram)' System.map | head -40
echo
echo "=== strings in vmlinux for driver registration ==="
strings -a vmlinux | grep -E '^ramoops$' | head
echo
echo "=== config ==="
grep -E 'CONFIG_PSTORE|CONFIG_PSTORE_RAM' .config