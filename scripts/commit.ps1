# commit.ps1 - 一键提交 + 推到 GitHub
# 用法：
#   powershell -NoProfile -ExecutionPolicy Bypass -File scripts\commit.ps1 -Msg "说明"
#   powershell ... -Msg "说明" -NoPush     (只本地提交)
param(
  [Parameter(Mandatory=$true)][string]$Msg,
  [switch]$NoPush
)
$ErrorActionPreference = 'Stop'
$repo = 'F:\thor\work\dts-mainline'
$git = 'C:\Program Files\Git\cmd\git.exe'
$stamp = Get-Date -Format 'yyyy-MM-dd HH:mm'
& $git -C $repo add -A
$pending = (& $git -C $repo status --porcelain | Measure-Object -Line).Lines
if ($pending -eq 0) { "nothing to commit"; exit 0 }
& $git -C $repo commit -m "[$stamp] $Msg" 2>&1 | Select-Object -Last 3
if (-not $NoPush) {
  & $git -C $repo push origin main 2>&1 | Select-Object -Last 3
}
& $git -C $repo log --oneline -1