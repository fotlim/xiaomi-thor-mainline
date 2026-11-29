$ErrorActionPreference='Continue'
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
$adb="$pt\adb.exe"
$dump='F:\thor\work\dts-mainline\out\misc-logdump.bin'
$txt='F:\thor\work\dts-mainline\out\misc-logdump.txt'

& $adb root 2>&1 | Out-Null
Start-Sleep -Seconds 2

"=== 设备侧 dump sda11 偏移 2MB 的 512KB ==="
& $adb shell 'rm -f /data/local/tmp/logdump.bin; dd if=/dev/block/sda11 of=/data/local/tmp/logdump.bin bs=4096 skip=512 count=128 2>/dev/null; ls -l /data/local/tmp/logdump.bin' 2>&1 | Out-String

if(Test-Path $dump){ Remove-Item $dump -Force }
& $adb pull /data/local/tmp/logdump.bin $dump 2>&1 | Out-String
if(-not (Test-Path $dump)){ "!! pull 失败"; exit 1 }

$b=[System.IO.File]::ReadAllBytes($dump)
"  文件大小 = $($b.Length)"
if($b.Length -lt 24){ "!! 太短"; exit 1 }

$magic=[System.Text.Encoding]::ASCII.GetString($b,0,8)
"  magic = '$magic'"
if($magic -ne 'THORLOG1'){
  "  !! 没有我们的记录 -> UFS 没起来 / init 没走到写日志 / 内核没换成功"
  exit 1
}
$ver=[BitConverter]::ToUInt32($b,8)
$len=[BitConverter]::ToUInt32($b,12)
$ndev=[BitConverter]::ToUInt32($b,16)
$flags=[BitConverter]::ToUInt32($b,20)
"  version=$ver log_len=$len ndev=$ndev flags=$flags"

$off = 24
if($ndev -gt 0){
  "  --- 设备表 ---"
  for($i=0; $i -lt [Math]::Min($ndev,24); $i++){
    $p = $off + $i*8
    if($p + 8 -gt $b.Length){ break }
    $lun = $b[$p]; $part = $b[$p+1]
    $kb  = [BitConverter]::ToUInt32($b, $p+4)
    "    /dev/sd{0}{1}  {2} KB" -f ([char](97+$lun)), $part, $kb | Write-Output
  }
  $off += $ndev*8
}

$len=[Math]::Min([int]$len, $b.Length-$off)
$log=[System.Text.Encoding]::UTF8.GetString($b,$off,$len)
[System.IO.File]::WriteAllText($txt,$log,[System.Text.Encoding]::UTF8)
"  日志已导出 -> $txt ($len 字节)"
""
"=== 关键报错行（ufs / phy / error / fail / probe）==="
($log -split "`n" | Where-Object { $_ -match 'ufs|phy|error|fail|probe|Call trace|panic' } | Select-Object -First 40) -join "`n"
""
"=== 开头 40 行 ==="
($log -split "`n" | Select-Object -First 40) -join "`n"