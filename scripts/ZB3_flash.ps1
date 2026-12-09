# ZB3_flash.ps1 - robust flash: cleanup stale procs -> console reboot -> fastboot -> boot image
# Usage: ZB3_flash.ps1 -Img <image path> [-Serial REDACTED] [-BootWaitSec 40]
param(
	[string]$Img = 'F:\thor\work\dts-mainline\out\boot\thor-final2.img',
	[string]$Serial = 'REDACTED',
	[int]$BootWaitSec = 40
)

$pt = Join-Path $env:USERPROFILE 'android-toolchain\sdk\platform-tools'
$sc = 'F:\thor\work\dts-mainline\scripts\ZB2_serial.ps1'

function Log($m) { Write-Output ("[" + (Get-Date -Format 'HH:mm:ss') + "] " + $m) }

Get-Process -Name fastboot -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 1
& "$pt\adb.exe" kill-server 2>&1 | Out-Null
Start-Sleep -Seconds 1
& "$pt\adb.exe" start-server 2>&1 | Out-Null
Start-Sleep -Seconds 2
Log "procs cleaned, adb server restarted"

$fb = (& "$pt\fastboot.exe" devices 2>&1 | Out-String)
$ad = (& "$pt\adb.exe" devices 2>&1 | Out-String)

if ($fb -match $Serial) {
	Log "already in fastboot"
} elseif ($ad -match "$Serial\s+device") {
	Log "in Android, switching to fastboot"
	& "$pt\adb.exe" -s $Serial reboot bootloader 2>&1 | Out-Null
} else {
	Log "neither adb nor fastboot, trying console reboot"
	& powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd 'b' -WaitSec 1 2>&1 | Out-Null
	Start-Sleep -Seconds 15
	$ad = (& "$pt\adb.exe" devices 2>&1 | Out-String)
	if ($ad -match "$Serial\s+device") {
		& "$pt\adb.exe" -s $Serial reboot bootloader 2>&1 | Out-Null
	} else {
		Log "no adb after console reboot, maybe already fastboot"
	}
}

$ok = $false
for ($i = 0; $i -lt 45; $i++) {
	Start-Sleep -Seconds 2
	if ((& "$pt\fastboot.exe" devices 2>&1 | Out-String) -match $Serial) { $ok = $true; break }
}
if (-not $ok) { Log "fastboot timeout"; exit 1 }
Log "fastboot ready"

$out = & "$pt\fastboot.exe" -s $Serial boot $Img 2>&1
Log ("flash: " + (($out | Select-Object -Last 1) -replace "\r|\n", " "))

$deadline = (Get-Date).AddSeconds($BootWaitSec)
$found = $false
while ((Get-Date) -lt $deadline) {
	Start-Sleep -Seconds 2
	if (([System.IO.Ports.SerialPort]::GetPortNames()) -contains 'COM5') { $found = $true; break }
}
if ($found) { Log "console port appeared: COM5" } else { Log "console port did NOT appear (boot may have failed)" }
exit 0