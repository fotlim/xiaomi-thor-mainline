$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$fb="$pt\fastboot.exe"
$img='F:\thor\work\dts-mainline\out\boot\thor-boot-officialdt3.img'

Write-Host "=== image ==="
Get-Item $img | Select-Object Name,Length,LastWriteTime | Format-List

Write-Host "=== reboot to bootloader ==="
& $adb reboot bootloader 2>&1 | Out-String

$ok=$false
for($i=0;$i -lt 30;$i++){
  Start-Sleep -Seconds 2
  $d = & $fb devices 2>&1
  if($d -match 'fastboot'){ $ok=$true; Write-Host "fastboot ready after $($i*2+2)s : $d"; break }
}
if(-not $ok){ Write-Host "NO FASTBOOT DEVICE"; exit 1 }

Start-Sleep -Seconds 3
Write-Host "=== product ==="
& $fb getvar product 2>&1 | Select-Object -First 3 | Out-String

Write-Host "=== fastboot boot ==="
$t0=Get-Date
& $fb boot $img 2>&1 | Out-String

Write-Host "=== sampling (every 3s) ==="
for($s=3;$s -le 150;$s+=3){
  Start-Sleep -Seconds 3
  $el=(Get-Date)-$t0
  $ad = (& $adb devices 2>&1 | Out-String)
  $fd = (& $fb devices 2>&1 | Out-String)
  $a = if($ad -match "\sdevice$"){ if($ad -match 'recovery'){'adb-recovery'}else{'ADB'} } else {''}
  $f = if($fd -match 'fastboot'){'FASTBOOT'}else{''}
  $state = if($a){$a}elseif($f){$f}else{'none'}
  Write-Host ("t={0,4}s  {1}" -f [int]$el.TotalSeconds, $state)
  if($a -eq 'ADB'){ break }
}
Write-Host "=== done, final ==="
& $adb devices 2>&1 | Out-String
& $fb devices 2>&1 | Out-String