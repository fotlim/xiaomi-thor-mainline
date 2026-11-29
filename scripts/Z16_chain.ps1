param(
  [Parameter(Mandatory = $true)][string]$Img,
  [int]$WaitAdb = 480,
  [int]$B4Wait = 400
)
$ErrorActionPreference = 'Continue'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"
$fb = "$pt\fastboot.exe"

function AdbState {
  $s = (& $adb get-state 2>$null | Out-String).Trim()
  if ($s -eq 'device') { return 'device' } else { return 'no' }
}

$t0 = Get-Date
"stage 1: waiting for adb (up to $WaitAdb s) from {0:HH:mm:ss}" -f $t0 | Write-Output
$got = $false
for ($i = 0; $i -lt [int]($WaitAdb / 5); $i++) {
  Start-Sleep -Seconds 5
  if ((AdbState) -eq 'device') { $got = $true; break }
  if ((& $fb devices 2>&1) -match 'fastboot') { $got = $true; break }
}
if (-not $got) { "NO DEVICE after $WaitAdb s"; exit 1 }
"device present after {0:N0}s" -f ((Get-Date) - $t0).TotalSeconds | Write-Output
Start-Sleep -Seconds 5

"stage 2: run B4 (boot $Img and measure reset delay)" | Write-Output
& powershell -NoProfile -ExecutionPolicy Bypass -File F:\thor\work\dts-mainline\scripts\B4_run_uptime.ps1 -Img $Img -MaxWait $B4Wait 2>&1