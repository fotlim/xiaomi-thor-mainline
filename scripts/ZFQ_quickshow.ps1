param(
  [Parameter(Mandatory=$true)][string]$Image,
  [string]$Dtb = 'thor-panel8.dtb',
  [string]$Color = '00ff00',
  [int]$Brightness = 300
)
# 一键：启动指定镜像 -> 填色 -> 开背光 -> 打印客观状态
$S = 'F:\thor\work\dts-mainline\scripts'
$O = 'F:\thor\work\dts-mainline\out'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$sc = Join-Path $S 'ZB2_serial.ps1'

$img = Join-Path $O "boot\thor-quick.img"
Write-Host "== 打包 $Image + $Dtb =="
wsl bash -c "BOOTARGS='loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M' bash /mnt/f/thor/work/dts-mainline/scripts/E4_build_logdump.sh /mnt/f/thor/work/dts-mainline/out/boot/$Image /mnt/f/thor/work/dts-mainline/scripts/init_p178.c 3600 /mnt/f/thor/work/dts-mainline/out/$Dtb /mnt/f/thor/work/dts-mainline/out/boot/thor-quick.img >/dev/null 2>&1; ls -l /mnt/f/thor/work/dts-mainline/out/boot/thor-quick.img"

Write-Host "== 重启到 bootloader =="
powershell -NoProfile -File $sc -Cmd 'b' -WaitSec 1 | Out-Null
Start-Sleep -Seconds 7
for ($i=0; $i -lt 20; $i++) { $a=(& "$pt\adb.exe" devices 2>&1 | Out-String); if ($a -match 'REDACTED\s+device') { break }; Start-Sleep -Seconds 3 }
$a=(& "$pt\adb.exe" devices 2>&1 | Out-String)
if ($a -match 'REDACTED\s+device') { & "$pt\adb.exe" reboot bootloader 2>&1 | Out-Null }
for ($i=0; $i -lt 40; $i++) { Start-Sleep -Seconds 2; if ((& "$pt\fastboot.exe" devices 2>&1 | Out-String) -match 'fastboot') { break } }
& "$pt\fastboot.exe" boot $img 2>&1 | Select-Object -Last 1
Start-Sleep -Seconds 20

Write-Host "== 填色 $Color / 背光 $Brightness =="
powershell -NoProfile -File $sc -Cmd "fbmap $Color" -WaitSec 8 | Select-Object -Last 2
powershell -NoProfile -File $sc -Cmd "write /sys/class/backlight/ae94000.dsi.0/brightness $Brightness" -WaitSec 3 | Select-Object -Last 2

Write-Host "== 客观状态 =="
powershell -NoProfile -File $sc -Cmd 'cat /sys/kernel/debug/dri/1/encoder-0/status' -WaitSec 4 | Select-Object -Last 2
powershell -NoProfile -File $sc -Cmd 'cat /sys/kernel/debug/dri/1/crtc-0/status' -WaitSec 4 | Select-Object -Last 2
Write-Host "== 看完请执行:  powershell -NoProfile -File $sc -Cmd 'write /sys/class/backlight/ae94000.dsi.0/brightness 0'"