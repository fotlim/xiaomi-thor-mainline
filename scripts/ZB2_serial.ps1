# ZB2_serial.ps1 - talk to the phone's USB gadget console (CDC-ACM)
#
# Usage:
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd v -WaitSec 3
#   powershell ... -List      (only list ports / gadget device)
#
# The gadget uses VID/PID 1D6B:0104 and shows up as "USB serial device (COMx)".
param(
  [string]$Cmd = 'h',
  [string]$Follow = '',
  [int]$WaitSec = 3,
  [int]$Baud = 115200,
  [switch]$List
)

$ErrorActionPreference = 'Continue'

function Find-GadgetPort {
  $devs = Get-PnpDevice -Class Ports -ErrorAction SilentlyContinue
  $hit = $devs | Where-Object { $_.InstanceId -match 'VID_1D6B&PID_0104' } | Select-Object -First 1
  if (-not $hit) { return $null }
  if ($hit.FriendlyName -match '\((COM\d+)\)') { return $matches[1] }
  return $null
}

$all = Get-PnpDevice -Class Ports -ErrorAction SilentlyContinue |
  Select-Object Status, FriendlyName, InstanceId
if ($List) {
  $all | Format-Table -AutoSize
  exit 0
}

$port = Find-GadgetPort
if (-not $port) {
  "gadget port not found (VID_1D6B&PID_0104). current ports:"
  $all | Format-Table -AutoSize
  exit 2
}

"gadget port = $port"
$sp = New-Object System.IO.Ports.SerialPort($port, $Baud, 'None', 8, 'One')
$sp.ReadTimeout = 500
$sp.WriteTimeout = 2000
$sp.DtrEnable = $true
$sp.RtsEnable = $true
try {
  $sp.Open()
  Start-Sleep -Milliseconds 300
  $pre = $sp.ReadExisting()
  if ($pre) { "--- pending data on open ---"; $pre }

  $sp.Write("$Cmd`n")
  if ($Follow -ne '') {
    Start-Sleep -Milliseconds 600
    $sp.Write("$Follow`n")
  }
  $sb = New-Object System.Text.StringBuilder
  $deadline = (Get-Date).AddSeconds($WaitSec)
  while ((Get-Date) -lt $deadline) {
    try {
      $chunk = $sp.ReadExisting()
      if ($chunk) { [void]$sb.Append($chunk) }
      else { Start-Sleep -Milliseconds 120 }
    } catch { Start-Sleep -Milliseconds 120 }
  }
  $out = $sb.ToString()
  if ($out) { $out } else { "(command '$Cmd' gave no reply)" }
} catch {
  "open/read failed: $($_.Exception.Message)"
  exit 3
} finally {
  try { $sp.Close() } catch {}
}