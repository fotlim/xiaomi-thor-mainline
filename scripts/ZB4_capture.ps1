# ZB4_capture.ps1 - 打开串口持续抓输出到文件
param(
	[string]$Port = 'COM5',
	[int]$Baud = 115200,
	[int]$Seconds = 90,
	[string]$OutFile = 'F:\thor\work\dts-mainline\out\serial_capture.txt'
)
$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, 'None', 8, 'One'
$sp.ReadTimeout = 500
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sw = [System.IO.StreamWriter]::new($OutFile, $false, [System.Text.Encoding]::UTF8)
try {
	$sp.Open()
	$deadline = (Get-Date).AddSeconds($Seconds)
	while ((Get-Date) -lt $deadline) {
		try {
			$s = $sp.ReadExisting()
			if ($s) { $sw.Write($s); $sw.Flush() }
		} catch { }
		Start-Sleep -Milliseconds 100
	}
} finally {
	$sw.Close()
	try { $sp.Close() } catch { }
}
Write-Output ("captured to " + $OutFile)