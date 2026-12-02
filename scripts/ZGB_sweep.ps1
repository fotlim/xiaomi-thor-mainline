param(
  [Parameter(Mandatory=$true)][string]$Dtb,
  [string]$Image = 'Image-thor-614tune',
  [string]$Color = '00ff00',
  [int]$Brightness = 200,
  [int]$WindowSec = 7200
)
# 一键：打包指定 DTB -> 启动 -> 填色 -> 开背光 -> 打印客观状态
$S = 'F:\thor\work\dts-mainline\scripts'
$O = 'F:\thor\work\dts-mainline\out'
$sc = "$S\ZB2_serial.ps1"
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$out = 'thor-sweep.img'

Write-Host "== 打包 $Image + $Dtb =="
wsl bash "$S/ZFY_pack.sh" $Image $Dtb $out $WindowSec

Write-Host "== 回到 bootloader =="
& powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd 'b' -WaitSec 1 | Out-Null
Start-Sleep -Seconds 8
for ($i=0; $i -lt 25; $i++) {
  $a = (& "$pt\adb.exe" devices 2>&1 | Out-String)
  if ($a -match 'REDACTED\s+device') { break }
  Start-Sleep -Seconds 3
}
$a = (& "$pt\adb.exe" devices 2>&1 | Out-String)
if ($a -match 'REDACTED\s+device') { & "$pt\adb.exe" reboot bootloader 2>&1 | Out-Null }
for ($i=0; $i -lt 45; $i++) {
  Start-Sleep -Seconds 2
  if ((& "$pt\fastboot.exe" devices 2>&1 | Out-String) -match 'fastboot') { break }
}
Write-Host "== fastboot boot =="
& "$pt\fastboot.exe" boot "$O\boot\$out" 2>&1 | Select-Object -Last 1
Start-Sleep -Seconds 20

Write-Host "== 状态 =="
& powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd 'cat /sys/class/drm/card1-DSI-1/status' -WaitSec 3 | Select-Object -Last 2
& powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd 'cat /sys/kernel/debug/dri/1/encoder-0/status' -WaitSec 4 | Select-Object -Last 2

Write-Host "== 填色 $Color / 背光 $Brightness =="
& powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd "fbmap $Color" -WaitSec 8 | Select-Object -Last 2
& powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd "write /sys/class/backlight/ae94000.dsi.0/brightness $Brightness" -WaitSec 3 | Select-Object -Last 2

Write-Host ""
Write-Host "看图后请关背光:"
Write-Host "  powershell -NoProfile -File `"$sc`" -Cmd 'write /sys/class/backlight/ae94000.dsi.0/brightness 0'"
