param([string]$Img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-s0-act4-full.img', [int]$Wait = 150)
$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$fb="$pt\fastboot.exe"

function Get-Pureason {
  $c = (& $adb shell 'cat /proc/cmdline' 2>&1 | Out-String)
  if($c -match 'bootinfo\.pureason=(\S+)'){ "pureason=" + $matches[1] } else { "pureason=?" }
}

"=== BEFORE ==="
"  " + (Get-Pureason)
(Get-Item $Img).Length

$ok=$false
for($i=0;$i -lt 40;$i++){
  if((& $fb devices 2>&1) -match 'fastboot'){ $ok=$true; break }
  if((& $adb devices 2>&1) -match "\sdevice$"){
    "  reboot bootloader"
    & $adb reboot bootloader 2>&1 | Out-Null
    for($j=0;$j -lt 40;$j++){
      Start-Sleep -Seconds 2
      if((& $fb devices 2>&1) -match 'fastboot'){ $ok=$true; break }
    }
    break
  }
  Start-Sleep -Seconds 2
}
if(-not $ok){ "NO DEVICE"; exit 1 }

Start-Sleep -Seconds 2
$t0=Get-Date
"=== BOOT at {0:HH:mm:ss} ===" -f $t0
(& $fb boot $Img 2>&1 | Out-String)

$back=$false
for($s=2;$s -le $Wait;$s+=2){
  Start-Sleep -Seconds 2
  $el=[int]((Get-Date)-$t0).TotalSeconds
  $a=(& $adb devices 2>&1 | Out-String)
  $f=(& $fb devices 2>&1 | Out-String)
  $st = if($a -match "\sdevice$"){'ADB'} elseif($f -match 'fastboot'){'FASTBOOT'} else {'none'}
  "[{0,3}s {1:HH:mm:ss}] {2}" -f $el, (Get-Date), $st
  if($st -eq 'ADB'){ $back=$true; break }
}

"=== RESULT ==="
if($back){
  "  [OK] came back by itself"
  Start-Sleep -Seconds 3
  & $adb root 2>&1 | Out-Null
  Start-Sleep -Seconds 4
  "  AFTER " + (Get-Pureason)
  "  uptime: " + (& $adb shell 'cat /proc/uptime' 2>&1 | Out-String).Trim()
  & $adb shell 'dmesg | grep -i -E "bootinfo|pureason|reset|watchdog|wdt" | head -25' 2>&1 | Out-String
} else {
  "  [FAIL] not back within $Wait s -> loader/jump problem"
}