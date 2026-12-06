# Automated acceptance run for the BT+touch delivery image (no human tap needed).
param([string]$Image = "$PSScriptRoot\..\out\boot\thor-full-bt-touch.img")
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$serial = 'REDACTED'
$port = { [System.IO.Ports.SerialPort]::GetPortNames() -contains 'COM5' }
$say = { param($c, $w = 4) & powershell -NoProfile -File (Join-Path $here 'ZB2_serial.ps1') -Cmd $c -WaitSec $w }
$run = @{}

& pwsh -NoProfile -File (Join-Path $here 'boot_candidate.ps1') -Image $Image -TimeoutSec 190
Start-Sleep -Seconds 3

$result = [ordered]@{}
$result.kernel = (& $say 'v' 4) -join "`n"
$result.battery = (& $say 'cat /sys/class/power_supply/qcom-battmgr-bat/capacity' 3) -join "`n"
$result.drm = (& $say 'cat /sys/class/drm' 3) -join "`n"
$result.dmesg = (& $say 'k' 5) -join "`n"
$result.bt = (& $say 'hci' 40) -join "`n"

$checks = [ordered]@{
	kernel_6_14   = $result.kernel -match 'Linux version 6\.14\.0'
	battery_100   = $result.battery -match '(^|\s)100(\s|$)'
	display_dsi   = $result.drm -match 'card1-DSI-1'
	touch_id_ok   = $result.dmesg -match 'Thor HW ID 36 40 and scan echo verified'
	bt_fw_ok      = $result.dmesg -match 'QCA setup on UART is completed'
	bt_scan_found = $result.bt -match 'scan result=found'
}
$checks.GetEnumerator() | ForEach-Object { "{0,-14} {1}" -f $_.Key, $(if ($_.Value) { 'PASS' } else { 'FAIL' }) }
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$outFile = Join-Path $PSScriptRoot "..\out\validation\acceptance-$stamp.txt"
$result.GetEnumerator() | ForEach-Object { "===== $($_.Key) =====`n$($_.Value)`n" } | Set-Content -Encoding utf8 $outFile
"log: $outFile"
if ($checks.Values -contains $false) { exit 1 }
exit 0
