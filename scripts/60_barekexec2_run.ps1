# two-stage bare kexec run: stage2 should HOLD (device stays away = success)
$fb = 'C:\Users\user\Downloads\adb-fastboot\fastboot.exe'
$adb = 'C:\Users\user\android-toolchain\sdk\platform-tools\adb.exe'
$img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-barekexec2.img'

& $adb reboot bootloader 2>&1 | Out-Null
Start-Sleep -Seconds 12
& $fb devices
Write-Output '--- boot two-stage bare kexec image ---'
& $fb boot $img 2>&1 | Select-String 'Sending|Booting|FAILED'

$t0 = Get-Date
$last = ''
for ($i = 1; $i -le 60; $i++) {
    Start-Sleep -Seconds 2
    $el = [int]((Get-Date) - $t0).TotalSeconds
    $f = (& $fb devices 2>&1) -join ' '
    $d = (& $adb devices 2>&1) -join ' '
    $state = if ($f -match 'fastboot') { 'BOOTLOADER' } elseif ($d -match "`tdevice") { 'ANDROID' } else { 'AWAY(stage1/stage2 running)' }
    if ($state -ne $last) {
        Write-Output ("[{0,3}s] -> {1}" -f $el, $state)
        $last = $state
        if ($state -eq 'ANDROID') { Write-Output ("ANDROID back at ~{0}s (means our kernel died)" -f $el); break }
    }
}
Write-Output ("final: " + $last)