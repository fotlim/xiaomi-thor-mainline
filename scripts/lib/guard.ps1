<#
  scripts/lib/guard.ps1 —— 刷写守护函数（Windows / PowerShell 版，阶段 1.0.5）
  ============================================================================
  与 guard.sh 等价，供本工程在 Windows 上用 adb/fastboot 的脚本引用。
  用法（点源后调用）：
      . "$PSScriptRoot\lib\guard.ps1"
      Guard-Init
      Guard-FastbootFlash -Partition boot_b -File out\boot\xxx.img
      Guard-FastbootBoot  -File out\boot\xxx.img
  铁律同 guard.sh：
    - 绝不裸 dd 写 /dev/block（这里直接拒绝含 dd of=/dev/block 的 shell 命令）
    - Bootloader 分区(xbl/abl/hyp/tz/aop/...)一票否决
    - 写前输入分区名确认
    - 写前记录 partition-size
    - A/B 隔离：默认只允许 _b 槽
    - fastboot boot 优先
#>

$script:GuardRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $script:GuardLogDir) { $script:GuardLogDir = Join-Path $script:GuardRoot 'out\security' }
if (-not $script:Fastboot)   { $script:Fastboot   = (Get-Command fastboot -ErrorAction SilentlyContinue).Source }
$script:GuardLog = Join-Path $script:GuardLogDir 'flash-guard.log'
$script:ForbiddenRe = '^(xbl|abl|hyp|tz|aop|devcfg|keymaster|spss|km4|uefi|xbl_sc|qhee|qweslic|shrm)(_|$)'

function Guard-Log {
    param([string]$Message)
    if (-not (Test-Path $script:GuardLogDir)) { New-Item -ItemType Directory -Force -Path $script:GuardLogDir | Out-Null }
    $line = ('[{0}] {1}' -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $Message)
    Write-Output $line
    Add-Content -Path $script:GuardLog -Value $line -Encoding UTF8
}

function Guard-Init {
    if (-not (Test-Path $script:GuardLogDir)) { New-Item -ItemType Directory -Force -Path $script:GuardLogDir | Out-Null }
    if (-not $script:Fastboot) { Write-Warning ' 未找到 fastboot，请在 PATH 或设置 $script:Fastboot' }
    Guard-Log ("guard init: root=$script:GuardRoot fastboot=$script:Fastboot")
}

function Guard-AssertNoRawDd {
    param([string]$CommandText)
    if ($CommandText -match 'dd[^|;]*of=/dev/(block|sd|mmcblk)') {
        Guard-Log "BLOCK raw-dd: $CommandText"
        throw "❌ 检出裸分区写入（dd ... of=/dev/...），已拒绝: $CommandText"
    }
}

function Guard-AssertPartitionAllowed {
    param([string]$Partition)
    if ($Partition -match $script:ForbiddenRe) {
        Guard-Log "BLOCK forbidden-partition: $Partition"
        throw "❌ 禁止刷 Bootloader/校验链分区: $Partition（刷坏只能 EDL）"
    }
}

function Guard-AssertBSlot {
    param([string]$Partition)
    if ($Partition -match '_b$') { return }
    if ($Partition -match '_a$') {
        Guard-Log "BLOCK a-slot flash: $Partition"
        throw "❌ A/B 隔离：实验只允许刷 _b 槽，$Partition 是 _a 槽（保命槽）"
    }
    Guard-Log "BLOCK unslotted flash: $Partition"
    throw "❌ A/B 隔离：目标 '$Partition' 未标明槽位，拒绝（请显式用 _b）"
}

function Guard-Confirm {
    param([string]$Partition)
    if ($env:GUARD_NO_CONFIRM -eq '1') { Guard-Log "confirm skipped for $Partition"; return }
    if ([Console]::IsInputRedirected) {
        Guard-Log "BLOCK non-interactive flash: $Partition"
        throw "❌ 非交互环境且未设置 GUARD_NO_CONFIRM，拒绝写操作: $Partition"
    }
    $confirm = Read-Host "⚠️  即将写分区 [$Partition]，请输入分区名以确认"
    if ($confirm -ne $Partition) {
        Guard-Log "ABORT confirm mismatch for $Partition (got '$confirm')"
        throw "❌ 确认不匹配，已中止。"
    }
}

function Guard-PartitionSize {
    param([string]$Partition)
    $out = & $script:Fastboot getvar "partition-size:$Partition" 2>&1 | Out-String
    $m = [regex]::Match($out, 'partition-size:[^:]*:\s*([0-9A-Fa-fx]+)')
    $sz = if ($m.Success) { $m.Groups[1].Value } else { 'unknown' }
    Guard-Log "pre-flash size[$Partition] = $sz"
    return $sz
}

function Guard-FastbootFlash {
    param([string]$Partition, [string]$File)
    Guard-AssertPartitionAllowed $Partition
    if (-not (Test-Path $File)) { throw "❌ 镜像文件不存在: $File" }
    Guard-PartitionSize $Partition | Out-Null
    Guard-Confirm $Partition
    $len = (Get-Item $File).Length
    Guard-Log "FLASH $Partition <- $File ($len bytes)"
    & $script:Fastboot flash $Partition $File
    $rc = $LASTEXITCODE
    Guard-Log "FLASH rc=$rc $Partition"
    if ($rc -ne 0) { throw "fastboot flash 失败 rc=$rc" }
}

function Guard-FastbootBoot {
    param([string]$File)
    if (-not (Test-Path $File)) { throw "❌ 镜像文件不存在: $File" }
    $len = (Get-Item $File).Length
    Guard-Log "BOOT $File ($len bytes) —— fastboot boot（不落盘）"
    & $script:Fastboot boot $File
    $rc = $LASTEXITCODE
    Guard-Log "BOOT rc=$rc $File"
    if ($rc -ne 0) { throw "fastboot boot 失败 rc=$rc" }
}
