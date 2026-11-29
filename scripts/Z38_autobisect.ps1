param(
  [string]$Probes = 'x1,x2',
  [int]$WaitDevice = 2400,
  [int]$PerProbeWait = 620
)
$Probes = ($Probes -join ',') -split '[,\s]+' | Where-Object { $_ }
# Fully automatic bisect: each boot only reports "reset delay seconds".
#   ~30s  -> SError / immediate reset (crash)
#   ~300s -> normal panic, panic=300 rebooted (crash)
#   ~400s -> no crash (400s watchdog)
$ErrorActionPreference = 'Continue'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"
$fb = "$pt\fastboot.exe"
$log = 'F:\thor\work\dts-mainline\out\auto-probe-log.txt'

function Log($msg) {
  $line = "[{0:HH:mm:ss}] {1}" -f (Get-Date), $msg
  $line | Tee-Object -FilePath $log -Append | Write-Output
}

function AdbState {
  $s = (& $adb get-state 2>$null | Out-String).Trim()
  if ($s -eq 'device') { return 'device' } else { return 'no' }
}

function HaveFastboot {
  return ((& $fb devices 2>&1 | Out-String) -match 'fastboot')
}

Log "=== auto bisect start (probes: $($Probes -join ', ')) ==="

$found = $false
for ($i = 0; $i -lt [int]($WaitDevice / 5); $i++) {
  if ((AdbState) -eq 'device' -or (HaveFastboot)) { $found = $true; break }
  Start-Sleep -Seconds 5
}
if (-not $found) { Log "device never appeared, abort"; exit 1 }
Log "device present"

foreach ($p in $Probes) {
  $img = "F:\thor\work\dts-mainline\out\boot\thor-$p.img"
  if (-not (Test-Path $img)) { Log "$p : IMG MISSING, skip"; continue }

  # Wait until the device is usable again (previous probe may have just crashed)
  $ready = $false
  for ($w = 0; $w -lt 120; $w++) {
    if ((AdbState) -eq 'device' -or (HaveFastboot)) { $ready = $true; break }
    Start-Sleep -Seconds 5
  }
  if (-not $ready) { Log "$p : device not ready, abort"; exit 1 }

  if ((AdbState) -eq 'device') {
    & $adb reboot bootloader 2>&1 | Out-Null
    for ($j = 0; $j -lt 60; $j++) {
      Start-Sleep -Seconds 1
      if (HaveFastboot) { break }
    }
  }
  if (-not (HaveFastboot)) { Log "$p : NO FASTBOOT, abort"; exit 1 }

  Start-Sleep -Seconds 2
  $t0 = Get-Date
  & $fb boot $img 2>&1 | Out-Null

  $back = $false
  for ($s = 0; $s -lt [int]($PerProbeWait / 5); $s++) {
    Start-Sleep -Seconds 5
    if ((AdbState) -eq 'device') { $back = $true; break }
  }

  if (-not $back) {
    Log "$p : no adb return within $PerProbeWait s"
    continue
  }

  Start-Sleep -Seconds 2
  $up = (& $adb shell 'cat /proc/uptime' 2>&1 | Out-String).Trim()
  $upsec = 0.0
  if ($up -match '^([0-9.]+)') { $upsec = [double]$matches[1] }
  $resetAt = (Get-Date) - [TimeSpan]::FromSeconds($upsec)
  $delay = [math]::Round(($resetAt - $t0).TotalSeconds, 1)

  $verdict = 'other'
  if ($delay -lt 60) { $verdict = 'SError-immediate CRASH' }
  elseif ($delay -lt 200) { $verdict = 'other-timing' }
  elseif ($delay -lt 360) { $verdict = 'PANIC300 CRASH' }
  elseif ($delay -lt 470) { $verdict = 'WATCHDOG400 no-crash' }

  Log ("{0} : delay={1}s  => {2}" -f $p, $delay, $verdict)
  Start-Sleep -Seconds 5
}

Log "=== auto bisect done ==="