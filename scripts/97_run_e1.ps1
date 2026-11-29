$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$fb="$pt\fastboot.exe"
$img='F:\thor\work\dts-mainline\out\boot\thor-boot-e1reboot90.img'
$log='F:\thor\work\dts-mainline\out\boot\e1-run.log'
$ps='F:\thor\work\dts-mainline\out\boot\e1-pstore.txt'

"=== image ==="
Get-Item $img | Select-Object Name,Length,LastWriteTime | Format-List

$ok=$false
for($i=0;$i -lt 60;$i++){
  $d = & $fb devices 2>&1
  if($d -match 'fastboot'){ $ok=$true; break }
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
if(-not $ok){ "NO FASTBOOT DEVICE - need physical power cycle"; exit 1 }
"fastboot ready"
& $fb getvar product 2>&1 | Select-Object -First 2 | Out-String

Start-Sleep -Seconds 2
$t0=Get-Date
"=== fastboot boot E1 ==="
(& $fb boot $img 2>&1 | Out-String)

$seen=$false
"=== sampling every 2s ==="
for($s=2;$s -le 200;$s+=2){
  Start-Sleep -Seconds 2
  $el=(Get-Date)-$t0
  $ad=(& $adb devices 2>&1 | Out-String)
  $fd=(& $fb devices 2>&1 | Out-String)
  $st = if($ad -match "\sdevice$"){'ADB'} elseif($fd -match 'fastboot'){'FASTBOOT'} else {'none'}
  "[{0,4}s] {1}" -f [int]$el.TotalSeconds, $st | Tee-Object -FilePath $log -Append
  if($st -eq 'ADB' -and -not $seen){
    $seen=$true
    # 抢在 Android init 清掉 pstore 之前尽量多抓几轮
    "--- POLL PSTORE ---" | Tee-Object -FilePath $log -Append
    for($k=0;$k -lt 12;$k++){
      $o = (& $adb shell 'ls -l /sys/fs/pstore/ 2>/dev/null; echo ---; for f in /sys/fs/pstore/*; do echo "== $f"; cat "$f" 2>/dev/null; done' 2>&1 | Out-String)
      $o | Out-File -FilePath $ps -Append -Encoding utf8
      if($o -match 'console|dmesg|record'){ break }
      Start-Sleep -Milliseconds 400
    }
    "pstore dump written: $ps"
    break
  }
}
"=== final ==="
(& $adb devices 2>&1 | Out-String)
(& $fb devices 2>&1 | Out-String)