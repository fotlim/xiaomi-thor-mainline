# Timeline probe: after `fastboot boot`, poll every second to see if the device stays in bootloader.
param($img)
$fb = 'C:\Users\user\Downloads\adb-fastboot\fastboot.exe'
Write-Output "=== fastboot boot $img ==="
& $fb boot $img 2>&1 | Out-String | Write-Output
$t0 = Get-Date
$left = $false
for ($i = 1; $i -le 40; $i++) {
    Start-Sleep -Seconds 1
    $out = & $fb devices 2>&1 | Out-String
    $present = $out -match 'fastboot'
    $el = [int]((Get-Date) - $t0).TotalSeconds
    if ($present) {
        Write-Output ("[{0,3}s] in bootloader (fastboot)" -f $el)
    } else {
        Write-Output ("[{0,3}s] LEFT bootloader -> our kernel is probably running" -f $el)
        $left = $true
    }
}
if ($left) { Write-Output "RESULT: device left bootloader and did not come back within 40s => kernel ran" }
else { Write-Output "RESULT: device stayed in bootloader the whole time => image rejected / kernel died instantly" }