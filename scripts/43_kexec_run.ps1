# kexec 两级启动实验：bootloader -> stage1(厂商DT) -> kexec -> stage2(我们的DT) -> 回 Android 读 pstore
$fb = 'C:\Users\user\Downloads\adb-fastboot\fastboot.exe'
$adb = 'C:\Users\user\android-toolchain\sdk\platform-tools\adb.exe'
$img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-kexec.img'

Write-Output '--- reboot to bootloader ---'
& $adb reboot bootloader 2>&1 | Out-Null
Start-Sleep -Seconds 12
& $fb devices

Write-Output '--- fastboot boot kexec image ---'
& $fb boot $img 2>&1 | Select-String 'Sending|Booting|FAILED'

$t0 = Get-Date
for ($i = 1; $i -le 45; $i++) {
    Start-Sleep -Seconds 1
    $out = & $fb devices 2>&1 | Out-String
    $el = [int]((Get-Date) - $t0).TotalSeconds
    if ($out -match 'fastboot') { Write-Output ("[{0,3}s] in bootloader" -f $el) }
    else { Write-Output ("[{0,3}s] away from bootloader (kernel running)" -f $el) }
}

Write-Output '--- wait for Android to come back ---'
for ($i = 1; $i -le 20; $i++) {
    Start-Sleep -Seconds 5
    $d = & $adb devices 2>&1 | Out-String
    if ($d -match 'device$' -or $d -match "`tdevice") { Write-Output ("android back after " + ($i*5) + "s"); break }
}
& $adb devices -l