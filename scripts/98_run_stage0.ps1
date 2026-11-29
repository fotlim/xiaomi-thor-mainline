$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$fb="$pt\fastboot.exe"
$img='F:\thor\work\dts-mainline\out\boot\thor-boot-stage0.img'

"=== image ==="
Get-Item $img | Select-Object Name,Length,LastWriteTime | Format-List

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
"=== fastboot boot stage0 (47MB, 需要几秒) ==="
(& $fb boot $img 2>&1 | Out-String)

"=== 观察 60 秒（看屏幕！）==="
for($s=2;$s -le 60;$s+=2){
  Start-Sleep -Seconds 2
  $el=[int]((Get-Date)-$t0).TotalSeconds
  $ad=(& $adb devices 2>&1 | Out-String)
  $fd=(& $fb devices 2>&1 | Out-String)
  $st = if($ad -match "\sdevice$"){'ADB'} elseif($fd -match 'fastboot'){'FASTBOOT'} else {'none'}
  "[{0,3}s] {1}" -f $el, $st
}
"=== 完毕 ==="