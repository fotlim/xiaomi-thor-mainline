# bare-metal kexec run with fine-grained timing (2s poll, up to 100s)
$fb = 'C:\Users\user\Downloads\adb-fastboot\fastboot.exe'
$adb = 'C:\Users\user\android-toolchain\sdk\platform-tools\adb.exe'
$img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-barekexec.img'

& $adb reboot bootloader 2>&1 | Out-Null
Start-Sleep -Seconds 12
& $fb devices
Write-Output '--- boot bare-metal kexec image ---'
& $fb boot $img 2>&1 | Select-String 'Sending|Booting|FAILED'

$t0 = Get-Date
$lastState = ''
for ($i = 1; $i -le 50; $i++) {
    Start-Sleep -Seconds 2
    $el = [int]((Get-Date) - $t0).TotalSeconds
    $f = (& $fb devices 2>&1) -join ' '
    $d = (& $adb devices 2>&1) -join ' '
    $state = if ($f -match 'fastboot') { 'BOOTLOADER' } elseif ($d -match "`tdevice") { 'ANDROID' } else { 'away' }
    if ($state -ne $lastState) {
        Write-Output ("[{0,3}s] -> {1}" -f $el, $state)
        $lastState = $state
        if ($state -eq 'ANDROID') { Write-Output ("ANDROID came back at ~{0}s" -f $el); break }
    }
}
Write-Output ("final state: " + $lastState)