# run and then WAIT 60s: if device is neither Android nor fastboot => stage2 is alive (holding)
$fb = 'C:\Users\user\Downloads\adb-fastboot\fastboot.exe'
$adb = 'C:\Users\user\android-toolchain\sdk\platform-tools\adb.exe'
$img = 'F:\thor\work\dts-mainline\out\boot\thor-boot-barekexec2.img'

& $adb reboot bootloader 2>&1 | Out-Null
Start-Sleep -Seconds 12
& $fb devices
& $fb boot $img 2>&1 | Select-String 'Sending|Booting|FAILED'
Write-Output '--- waiting 60s ---'
Start-Sleep -Seconds 60
$f = (& $fb devices 2>&1) -join ' '
$d = (& $adb devices 2>&1) -join ' '
$usb = (Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -match '14436A9D|VID_18D1|VID_0525' } | ForEach-Object { $_.FriendlyName }) -join ' | '
Write-Output ("fastboot: [" + $f.Trim() + "]")
Write-Output ("adb     : [" + $d.Trim() + "]")
Write-Output ("usb     : [" + $usb + "]")
if ($f -match 'fastboot') { Write-Output 'VERDICT: back in bootloader' }
elseif ($d -match "`tdevice") { Write-Output 'VERDICT: Android came back -> kernel died' }
else { Write-Output 'VERDICT: device alive but not Android -> STAGE2 IS RUNNING (check the screen!)' }