# kexec two-stage run + watch for USB enumeration (machine-readable success hint)
$fb = 'C:\Users\user\Downloads\adb-fastboot\fastboot.exe'
$adb = 'C:\Users\user\android-toolchain\sdk\platform-tools\adb.exe'
$img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-kexec.img'

& $adb reboot bootloader 2>&1 | Out-Null
Start-Sleep -Seconds 12
& $fb devices
Write-Output '--- fastboot boot kexec image (stage1 -> kexec -> stage2) ---'
& $fb boot $img 2>&1 | Select-String 'Sending|Booting|FAILED'

$t0 = Get-Date
for ($i = 1; $i -le 30; $i++) {
    Start-Sleep -Seconds 2
    $el = [int]((Get-Date) - $t0).TotalSeconds
    $usb = Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -match '14436A9D|VID_18D1|VID_0525|VID_1D6B' }
    $fbout = & $fb devices 2>&1 | Out-String
    $state = if ($fbout -match 'fastboot') { 'bootloader' } else { 'away' }
    $un = ($usb | ForEach-Object { $_.FriendlyName }) -join ' | '
    Write-Output ("[{0,3}s] {1}  usb=[{2}]" -f $el, $state, $un)
}
Write-Output '--- 30s 后仍不在 bootloader = stage2 还活着（我们让它 hold 不重启）---'