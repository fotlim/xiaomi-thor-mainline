param([string]$Out = 'F:\thor\work\dts-mainline\out\snap.bin')
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"

& $adb root 2>&1 | Out-Null
Start-Sleep -Seconds 2
& $adb wait-for-device 2>&1 | Out-Null
Write-Output "state: $(& $adb get-state 2>&1)"

# LOG_BASE 34603008 / 4096 = 8448 ; 4 segments x 512 KiB = 2 MiB = 512 blocks
& $adb shell 'dd if=/dev/block/sda15 of=/data/local/tmp/snap.bin bs=4096 skip=8448 count=512 2>&1' 2>&1
& $adb pull /data/local/tmp/snap.bin $Out 2>&1 | Out-String | Write-Output
Write-Output ("saved: " + $Out + "  size=" + (Get-Item $Out).Length)