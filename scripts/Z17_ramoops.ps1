param(
  [string]$A = 'F:\thor\work\dts-mainline\out\boot\thor-a1.img',
  [string]$B = 'F:\thor\work\dts-mainline\out\boot\thor-b1.img'
)
# 先打 A（会崩溃并把日志留在 ramoops），等它自己回到安卓，再打 B（把上次日志打出来）
$ErrorActionPreference = 'Continue'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"
$fb = "$pt\fastboot.exe"

function AdbState {
  $s = (& $adb get-state 2>$null | Out-String).Trim()
  if ($s -eq 'device') { return 'device' } else { return 'no' }
}

"=== stage 1: boot A (crash, log -> ramoops) ===" | Write-Output
& powershell -NoProfile -ExecutionPolicy Bypass -File F:\thor\work\dts-mainline\scripts\Z1_boot.ps1 -Img $A 2>&1 | Select-Object -Last 4

"=== waiting for android after crash ===" | Write-Output
$back = $false
for ($i = 0; $i -lt 60; $i++) {
  Start-Sleep -Seconds 5
  if ((AdbState) -eq 'device') { $back = $true; break }
  if ((& $fb devices 2>&1) -match 'fastboot') { $back = $true; break }
}
if (-not $back) { "device did not come back"; exit 1 }
"device back after {0:N0}s" -f ($i * 5) | Write-Output
Start-Sleep -Seconds 8

"=== stage 2: boot B (dump previous boot's pstore) ===" | Write-Output
& powershell -NoProfile -ExecutionPolicy Bypass -File F:\thor\work\dts-mainline\scripts\Z1_boot.ps1 -Img $B 2>&1 | Select-Object -Last 4
"=== done: screen should show previous boot log for 30 min ===" | Write-Output