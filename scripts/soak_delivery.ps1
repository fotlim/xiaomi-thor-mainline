# Idle soak test for the delivery image: verify the board stays alive and subsystems stay healthy.
param(
	[string]$Image = "$PSScriptRoot\..\out\boot\thor-soak.img",
	[int]$Minutes = 8
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$say = { param($c, $w = 4) (& powershell -NoProfile -File (Join-Path $here 'ZB2_serial.ps1') -Cmd $c -WaitSec $w) -join "`n" }

& pwsh -NoProfile -File (Join-Path $here 'boot_candidate.ps1') -Image $Image -TimeoutSec 190
$rows = @()
$deadline = (Get-Date).AddMinutes($Minutes)
$i = 0
while ((Get-Date) -lt $deadline) {
	$i++
	$v = & $say 'v' 3
	$b = & $say 'cat /sys/class/power_supply/qcom-battmgr-bat/capacity' 2
	$up = if ($v -match 'uptime:\s*([\d.]+)') { $matches[1] } else { 'NO-REPLY' }
	$cap = if ($b -match '(?m)^\s*(\d+)\s*$') { $matches[1] } else { '?' }
	$row = [pscustomobject]@{ minute = [math]::Round(((Get-Date) - ($deadline.AddMinutes(-$Minutes))).TotalMinutes, 1); uptime = $up; battery = $cap }
	$rows += $row
	$row | Format-Table -AutoSize | Out-String | Write-Output
	Start-Sleep -Seconds 55
}
$final = & $say 'hci' 40
$rows | ForEach-Object { "$($_.minute)`t$($_.uptime)`t$($_.battery)" } | Set-Content "$PSScriptRoot\..\out\validation\soak-$(Get-Date -Format yyyyMMdd-HHmmss).txt"
"final scan: $(if ($final -match 'scan result=found') { 'PASS' } else { 'FAIL' })"
$alive = ($rows | Where-Object { $_.uptime -eq 'NO-REPLY' }).Count -eq 0
"alive_all_samples: $(if ($alive) { 'PASS' } else { 'FAIL' })"
if (-not $alive -or $final -notmatch 'scan result=found') { exit 1 }
