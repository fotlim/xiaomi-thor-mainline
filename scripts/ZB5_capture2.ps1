# ZB5_capture2.ps1 - 从头抓串口输出（等端口出现、DTR 置位），写到文件
param(
	[string]$Port = 'COM5',
	[int]$Baud = 115200,
	[int]$Seconds = 60,
	[string]$OutFile = 'F:\thor\work\dts-mainline\out\serial_capture2.txt'
)
$sw = [System.IO.StreamWriter]::new($OutFile, $false, [System.Text.Encoding]::UTF8)
$deadline = (Get-Date).AddSeconds($Seconds)
$sp = $null
while ((Get-Date) -lt $deadline) {
	$ports = [System.IO.Ports.SerialPort]::GetPortNames()
	if ($ports -contains $Port) {
		try {
			$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, 'None', 8, 'One'
			$sp.ReadTimeout = 200
			$sp.DtrEnable = $true
			$sp.RtsEnable = $true
			$sp.Open()
			break
		} catch {
			if ($sp) { try { $sp.Dispose() } catch {} }
			$sp = $null
			Start-Sleep -Milliseconds 300
		}
	} else {
		Start-Sleep -Milliseconds 300
	}
}
if (-not $sp) {
	$sw.WriteLine("[capture] port never appeared")
	$sw.Close()
	Write-Output "port never appeared"
	exit 1
}
try {
	while ((Get-Date) -lt $deadline) {
		try {
			$s = $sp.ReadExisting()
			if ($s) { $sw.Write($s); $sw.Flush() }
		} catch {}
		Start-Sleep -Milliseconds 80
	}
} finally {
	$sw.Close()
	try { $sp.Close() } catch {}
}
Write-Output ("captured " + (Get-Item $OutFile).Length + " bytes")