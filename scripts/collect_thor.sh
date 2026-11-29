#!/system/bin/sh
# thor 诊断收集：复位原因 + pstore + 内核启动线索
echo "===== uptime ====="
cat /proc/uptime
echo
echo "===== bootreason / boot props ====="
getprop ro.boot.bootreason
getprop | sed -n '/ro.boot/p'
echo
echo "===== pstore ====="
ls -l /sys/fs/pstore/ 2>/dev/null || echo "(no pstore dir)"
for f in /sys/fs/pstore/*; do
  [ -e "$f" ] && { echo "--- $f ---"; head -c 4000 "$f"; echo; }
done
echo
echo "===== dmesg: 复位/复位原因/IMEM ====="
dmesg 2>/dev/null | grep -i -E "reset|bootinfo|pureason|imem|pon|watchdog|abort|wdt|restart reason" | head -60
echo
echo "===== dmesg 开头 40 行 ====="
dmesg 2>/dev/null | head -40
echo
echo "===== 是否有 sda15 / mtdoops 数据 ====="
ls -l /dev/block/sda15 2>/dev/null
echo
echo "===== 当前是否 root ====="
id