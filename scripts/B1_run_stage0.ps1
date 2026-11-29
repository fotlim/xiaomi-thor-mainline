param([string]$Img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-s0-act0-minimal.img', [int]$Wait = 120)
$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$fb="$pt\fastboot.exe"

"=== image: $Img ==="
Get-Item $Img | Select-Object Name,Length | Format-List

$ok=$false
for($i=0;$i -lt 60;$i++){
  if((& $fb devices 2>&1) -match 'fastboot'){ $ok=$true; break }
  $a = & $adb devices 2>&1
  if($a -match "\sdevice$"){
    "adb present -> reboot bootloader"
    & $adb reboot bootloader 2>&1 | Out-String
    for($j=0;$j -lt 40;$j++){
      Start-Sleep -Seconds 2
      if((& $fb devices 2>&1) -match 'fastboot'){ $ok=$true; break }
    }
    break
  }
  Start-Sleep -Seconds 2
}
if(-not $ok){ "NO DEVICE - need physical power cycle"; exit 1 }
"fastboot ready"

Start-Sleep -Seconds 2
$t0=Get-Date
"=== boot ==="
(& $fb boot $Img 2>&1 | Out-String)

$cameBack=$false
"=== sampling ==="
for($s=2;$s -le $Wait;$s+=2){
  Start-Sleep -Seconds 2
  $el=[int]((Get-Date)-$t0).TotalSeconds
  $a=(& $adb devices 2>&1 | Out-String)
  $f=(& $fb devices 2>&1 | Out-String)
  $st = if($a -match "\sdevice$"){'ADB'} elseif($f -match 'fastboot'){'FASTBOOT'} else {'none'}
  "[{0,3}s] {1}" -f $el, $st
  if($st -eq 'ADB'){ $cameBack=$true; break }
}
"=== RESULT ==="
if($cameBack){
  "  [OK] device rebooted by itself -> bare-metal loader WAS executed"
} else {
  "  [FAIL] not back within $Wait s: loader not executed, or PSCI failed"
}