param(
  [Parameter(Mandatory = $true)][string]$Img,
  [int]$MaxWait = 480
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
"waiting for adb up to $MaxWait s ... (start {0:HH:mm:ss})" -f $t0 | Write-Output

$got = $false
for ($i = 0; $i -lt [int]($MaxWait / 5); $i++) {
  Start-Sleep -Seconds 5
  if ((AdbState) -eq 'device') { $got = $true; break }
  if ((& $fb devices 2>&1) -match 'fastboot') { $got = $true; break }
}
if (-not $got) {
  "[NO DEVICE after $MaxWait s] (elapsed {0:N0}s)" -f ((Get-Date) - $t0).TotalSeconds | Write-Output
  exit 1
}
"device present after {0:N0}s" -f ((Get-Date) - $t0).TotalSeconds | Write-Output
Start-Sleep -Seconds 3
& powershell -NoProfile -ExecutionPolicy Bypass -File F:\thor\work\dts-mainline\scripts\Z1_boot.ps1 -Img $Img 2>&1 | Select-Object -Last 6