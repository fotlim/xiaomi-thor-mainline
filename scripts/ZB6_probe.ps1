# ZB6_probe.ps1 - 刷镜像并在启动早期抓 ramlog，判断 panic/defer 原因
param(
	[string]$Img = 'F:\thor\work\dts-mainline\out\boot\thor-both.img',
	[string]$Serial = 'REDACTED',
	[string]$Tag = 'both'
)
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$sc = 'F:\thor\work\dts-mainline\scripts\ZB2_serial.ps1'
$out = "F:\thor\work\dts-mainline\out\probe_$Tag.txt"
$r1 = "F:\thor\work\dts-mainline\out\probe_${Tag}_early.txt"

# 确保在 Android
$ad = (& "$pt\adb.exe" devices 2>&1 | Out-String)
if ($ad -notmatch "$Serial\s+device") { Write-Output "not in adb"; exit 1 }
& "$pt\adb.exe" -s $Serial reboot bootloader 2>&1 | Out-Null
$ok = $false
for ($i = 0; $i -lt 25; $i++) { Start-Sleep -Seconds 2; if ((& "$pt\fastboot.exe" devices 2>&1 | Out-String) -match $Serial) { $ok = $true; break } }
if (-not $ok) { Write-Output "fastboot timeout"; exit 1 }

& "$pt\fastboot.exe" -s $Serial boot $Img 2>&1 | Select-Object -Last 1 | Out-Null
Write-Output "booted, waiting for console..."
# 等 COM5
for ($i = 0; $i -lt 40; $i++) { Start-Sleep -Seconds 1; if (([System.IO.Ports.SerialPort]::GetPortNames()) -contains 'COM5') { break } }
# 刚出现就立刻读（此时 pcie 探测日志还在环里）
Start-Sleep -Seconds 6
powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd 'ramlog' -WaitSec 12 2>&1 | Out-File $r1 -Encoding utf8
Write-Output ("early log -> " + $r1)
# 20 秒后再读一次（看是否有 panic）
Start-Sleep -Seconds 20
powershell -NoProfile -ExecutionPolicy Bypass -File $sc -Cmd 'cat /proc/uptime' -WaitSec 6 2>&1 | Out-File $out -Encoding utf8
Get-Content $out | Select-Object -Last 3