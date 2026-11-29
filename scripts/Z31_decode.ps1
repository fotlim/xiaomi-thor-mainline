param([string]$BootTime, [int]$MaxWait = 420)
# 不重新开机，只等设备自己回来，然后反推复位时刻
$ErrorActionPreference = 'Continue'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"

$t0 = [datetime]::ParseExact($BootTime, 'HH:mm:ss', $null)
"boot cmd at $BootTime, waiting for adb ..." | Write-Output

$back = $false
for ($i = 0; $i -lt [int]($MaxWait / 5); $i++) {
  Start-Sleep -Seconds 5
  $s = (& $adb get-state 2>$null | Out-String).Trim()
  if ($s -eq 'device') { $back = $true; break }
}
if (-not $back) { "NO ADB after $MaxWait s"; exit 1 }

Start-Sleep -Seconds 2
$up = (& $adb shell 'cat /proc/uptime' 2>&1 | Out-String).Trim()
$upsec = 0.0
if ($up -match '^([0-9.]+)') { $upsec = [double]$matches[1] }
$now = Get-Date
$resetAt = $now - [TimeSpan]::FromSeconds($upsec)
$delta = [math]::Round(($resetAt - $t0).TotalSeconds, 1)
"  uptime = $upsec s"
"  now    = {0:HH:mm:ss}" -f $now
"  reset  = {0:HH:mm:ss}" -f $resetAt
"  ==> RESET DELAY = $delta s"
if ($delta -lt 120) { "  => T=40  -> /dev/sda MISSING (UFS 没起来)" }
else { "  => T=200 -> /dev/sda PRESENT (UFS 起来了!)" }