param([string]$Img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-s0-act3-full.img', [int]$MaxWait = 260)
$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$fb="$pt\fastboot.exe"

function AdbState {
  $s = (& $adb get-state 2>$null | Out-String).Trim()
  if($s -eq 'device'){ return 'device' } else { return 'no' }
}

if((AdbState) -eq 'device'){
  & $adb reboot bootloader 2>&1 | Out-Null
}
$ok=$false
for($j=0;$j -lt 40;$j++){
  Start-Sleep -Seconds 2
  if((& $fb devices 2>&1) -match 'fastboot'){ $ok=$true; break }
}
if(-not $ok){ "NO FASTBOOT DEVICE"; exit 1 }

Start-Sleep -Seconds 2
$t0=Get-Date
"=== BOOT {0:HH:mm:ss}  img={1} ===" -f $t0, (Split-Path $Img -Leaf)
(& $fb boot $Img 2>&1 | Out-String) | Out-Null

"=== waiting for adb (max $MaxWait s) ==="
$back=$false; $el=0
for($s=3;$s -le $MaxWait;$s+=3){
  Start-Sleep -Seconds 3
  $el=[int]((Get-Date)-$t0).TotalSeconds
  if((AdbState) -eq 'device'){ $back=$true; break }
}

"=== RESULT ==="
if($back){
  Start-Sleep -Seconds 3
  $up = (& $adb shell 'cat /proc/uptime' 2>&1 | Out-String).Trim()
  $upsec = 0.0
  if($up -match '^([0-9.]+)'){ $upsec = [double]$matches[1] }
  $resetAt = (Get-Date) - [TimeSpan]::FromSeconds($upsec)
  $delta = [math]::Round(($resetAt - $t0).TotalSeconds, 1)
  "  adb back after $el s (wall)"
  "  uptime=$upsec s -> reset at {0:HH:mm:ss}" -f $resetAt
  "  ==> RESET DELAY AFTER BOOT CMD = $delta s"
  if($delta -lt 35){ "  [PANIC] kernel died fast (~15-30 s expected) -> same as ROM DT behaviour" }
  elseif($delta -lt 80){ "  [WATCHDOG] our 45 s watchdog fired -> kernel hung (and PSCI works!)" }
  else { "  [LATE] some other watchdog" }
} else {
  "  [NO RETURN within $MaxWait s]"
}