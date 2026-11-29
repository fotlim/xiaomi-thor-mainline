$ErrorActionPreference = 'Continue'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"
$dump = 'F:\thor\work\dts-mainline\out\mtdoops-logdump.bin'
$txt = 'F:\thor\work\dts-mainline\out\mtdoops-logdump.txt'

& $adb root 2>&1 | Out-Null
Start-Sleep -Seconds 2

"=== dump mtdoops(sda15) offset 8MB, 512KB ==="
& $adb shell 'rm -f /data/local/tmp/tlog.bin; dd if=/dev/block/sda15 of=/data/local/tmp/tlog.bin bs=4096 skip=2048 count=128 2>/dev/null; ls -l /data/local/tmp/tlog.bin' 2>&1 | Out-String

if (Test-Path $dump) { Remove-Item $dump -Force }
& $adb pull /data/local/tmp/tlog.bin $dump 2>&1 | Out-String
if (-not (Test-Path $dump)) { "!! pull failed"; exit 1 }

$b = [System.IO.File]::ReadAllBytes($dump)
"  bytes = $($b.Length)"
if ($b.Length -lt 24) { "!! too short"; exit 1 }

$magic = [System.Text.Encoding]::ASCII.GetString($b, 0, 8)
"  magic = '$magic'"
if ($magic -ne 'THORLOG1') {
  "  !! no THORLOG1 record -> writer did not work / wrong offset"
  exit 1
}
$ver = [BitConverter]::ToUInt32($b, 8)
$len = [BitConverter]::ToUInt32($b, 12)
$ndev = [BitConverter]::ToUInt32($b, 16)
$flags = [BitConverter]::ToUInt32($b, 20)
"  version=$ver log_len=$len ndev=$ndev flags=$flags"

$off = 24
if ($ndev -gt 0) { $off += $ndev * 8 }
$len = [Math]::Min([int]$len, $b.Length - $off)
$log = [System.Text.Encoding]::UTF8.GetString($b, $off, $len)
[System.IO.File]::WriteAllText($txt, $log, [System.Text.Encoding]::UTF8)
"  log saved -> $txt ($len bytes)"
""
"=== first 40 lines ==="
($log -split "`n" | Select-Object -First 40) -join "`n"