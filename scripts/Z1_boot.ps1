param([string]$Img, [switch]$NoReboot)
$ErrorActionPreference = 'Continue'
$pt = 'C:\Users\user\android-toolchain\sdk\platform-tools'
$adb = "$pt\adb.exe"
$fb = "$pt\fastboot.exe"

function AdbState {
  $s = (& $adb get-state 2>$null | Out-String).Trim()
  if ($s -eq 'device') { return 'device' } else { return 'no' }
}

if (-not (Test-Path $Img)) { "IMG NOT FOUND: $Img"; exit 1 }
"img = $Img ($((Get-Item $Img).Length) bytes)"

if (-not $NoReboot) {
  if ((AdbState) -eq 'device') {
    "adb device -> reboot bootloader"
    & $adb reboot bootloader 2>&1 | Out-Null
  } elseif ((& $fb devices 2>&1) -match 'fastboot') {
    "already in fastboot"
  } else {
    "NO ADB / NO FASTBOOT - power cycle needed"; exit 1
  }
}

$ok = $false
for ($j = 0; $j -lt 40; $j++) {
  Start-Sleep -Seconds 1
  if ((& $fb devices 2>&1) -match 'fastboot') { $ok = $true; break }
}
if (-not $ok) { "NO FASTBOOT DEVICE"; exit 1 }

Start-Sleep -Seconds 2
$t0 = Get-Date
"=== fastboot boot @ {0:HH:mm:ss} ===" -f $t0
& $fb boot $Img 2>&1 | Out-String | Write-Output
"=== done @ {0:HH:mm:ss} ===" -f (Get-Date)