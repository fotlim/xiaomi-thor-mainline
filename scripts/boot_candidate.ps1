# RAM boot a single known handset. Never flash partitions or change slots.
param([Parameter(Mandatory)][string]$Image, [string]$Tools = "$env:USERPROFILE\android-toolchain\sdk\platform-tools", [int]$TimeoutSec=90)
$ErrorActionPreference='Stop'
$serial='REDACTED'; $adb=Join-Path $Tools 'adb.exe'; $fb=Join-Path $Tools 'fastboot.exe'
$imagePath=(Resolve-Path -LiteralPath $Image).Path
if (!(Test-Path -LiteralPath $imagePath -PathType Leaf)) {throw 'not a boot image'}
$deadline=(Get-Date).AddSeconds($TimeoutSec); $askedAndroid=$false; $askedLinux=$false
while ((Get-Date) -lt $deadline) {
    if ((& $fb devices) -match "^$serial\s+fastboot") {break}
    if (!$askedAndroid -and ((& $adb devices) -match "^$serial\s+device")) {
        & $adb -s $serial reboot bootloader
        if ($LASTEXITCODE -ne 0) {throw 'adb reboot failed'}; $askedAndroid=$true
    } elseif (!$askedLinux -and !$askedAndroid -and ([IO.Ports.SerialPort]::GetPortNames() -contains 'COM5')) {
        $answer = & powershell -NoProfile -File "$PSScriptRoot\ZB2_serial.ps1" -Cmd v -WaitSec 2
        if (($answer -join "`n") -match 'Linux version|/proc/version|6\.14\.0') {
            & powershell -NoProfile -File "$PSScriptRoot\ZB2_serial.ps1" -Cmd b -WaitSec 1
        }
        $askedLinux=$true
    }
    Start-Sleep -Seconds 1
}
if (!((& $fb devices) -match "^$serial\s+fastboot")) {throw 'no matching bootloader; no image sent'}
$product=& $fb -s $serial getvar product 2>&1 | Out-String
if ($product -notmatch 'product:\s*thor\b') {throw 'product mismatch; no image sent'}
& $fb -s $serial boot $imagePath
if ($LASTEXITCODE -ne 0) {throw 'fastboot boot failed'}
$until=(Get-Date).AddSeconds(50)
while ((Get-Date) -lt $until) {
    if ([IO.Ports.SerialPort]::GetPortNames() -contains 'COM5') {
        $answer=& powershell -NoProfile -File "$PSScriptRoot\ZB2_serial.ps1" -Cmd v -WaitSec 2
        if (($answer -join "`n") -match '6\.14\.0') {$answer; exit 0}
    }
    Start-Sleep -Seconds 1
}
throw 'temporary boot sent; no verified 6.14 console reply'
