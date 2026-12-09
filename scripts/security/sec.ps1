<#
  scripts/security/sec.ps1 —— 阶段 1.0 安全底座工具（Windows / PowerShell）
  ============================================================================
  子命令：
    status    显示工具/设备/磁盘状态（不碰设备数据）
    snapshot  1.0.1 设备指纹 + 分区表快照  -> out/security/device-snapshot-YYYYMMDD.txt
    backup    1.0.2 关键分区备份 + sha256   -> F:\thor\backup\partition + out/security/manifest.sha256
    verify    1.0.7 校验备份完整性（sha256 复核）
    drill     1.0.4 恢复演练分步助手（backup/break/restore/verify，破坏/恢复需 -Execute）
    list      列出 by-name 分区与容量（只读）

  安全约定：
    - 本脚本只「读」设备分区；唯一「写」路径是 drill 的 break/restore，
      且经过 guard.ps1 的分区黑名单 + 输入分区名确认。
    - 绝不 `dd` 到 /dev/block/*（只 dd 到 /data/local/tmp 下的新文件再 pull）。
    - serialno 会写进快照，快照已被 .gitignore 排除，不入库。

  示例：
    pwsh scripts/security/sec.ps1 status
    pwsh scripts/security/sec.ps1 snapshot                 # Android 态
    pwsh scripts/security/sec.ps1 snapshot -RebootToFastboot  # 采集 getvar all
    pwsh scripts/security/sec.ps1 backup
    pwsh scripts/security/sec.ps1 verify
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [ValidateSet('status', 'snapshot', 'backup', 'verify', 'drill', 'list')]
    [string]$Action,

    [string]$Serial = 'REDACTED',
    [ValidateSet('auto', 'android', 'fastboot')] [string]$Mode = 'auto',
    [switch]$RebootToFastboot,
    [string[]]$Partitions,
    [switch]$IncludeUserdata,
    [string]$BackupDir = 'F:\thor\backup\partition',
    [string]$BackupDir2 = 'F:\thor\backup2\partition',
    [string]$DrillPartition = 'dtbo_a',
    [ValidateSet('backup', 'break', 'restore', 'verify')] [string]$DrillPhase = 'backup',
    [switch]$Execute
)

$ErrorActionPreference = 'Stop'

# ---------------------------------------------------------------- 路径/工具 ---
$Root    = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$SecDir  = Join-Path $Root 'out\security'
$LibDir  = Join-Path $Root 'scripts\lib'
if (-not (Test-Path $SecDir)) { New-Item -ItemType Directory -Force -Path $SecDir | Out-Null }
. (Join-Path $LibDir 'guard.ps1')

$PtCandidates = @(
    (Join-Path $env:USERPROFILE 'android-toolchain\sdk\platform-tools'),
    (Join-Path $env:LOCALAPPDATA 'Android\Sdk\platform-tools')
) | Where-Object { Test-Path $_ }
$Pt = if ($PtCandidates) { @($PtCandidates)[0] } else { $null }
$Adb = if ($Pt) { Join-Path $Pt 'adb.exe' } else { (Get-Command adb -ErrorAction SilentlyContinue).Source }
$Fb  = if ($Pt) { Join-Path $Pt 'fastboot.exe' } else { (Get-Command fastboot -ErrorAction SilentlyContinue).Source }
$script:Fastboot = $Fb

function Log([string]$m) {
    $line = ('[{0}] {1}' -f (Get-Date -Format 'HH:mm:ss'), $m)
    Write-Host $line
    Add-Content -Path (Join-Path $SecDir 'sec.log') -Value $line -Encoding UTF8
}

function Show-Status {
    Write-Host '===== 阶段 1.0 工具/设备状态 ====='
    Write-Host ("adb      : {0}" -f ($(if ($Adb) { $Adb } else { 'MISSING' })))
    Write-Host ("fastboot : {0}" -f ($(if ($Fb) { $Fb } else { 'MISSING' })))
    if ($Adb) { Write-Host ((& $Adb version 2>&1 | Select-Object -First 1)) }
    if ($Fb)  { Write-Host ((& $Fb --version 2>&1 | Select-Object -First 1)) }
    Write-Host '--- adb devices ---'
    if ($Adb) { & $Adb devices -l 2>&1 | Write-Host }
    Write-Host '--- fastboot devices ---'
    if ($Fb) { & $Fb devices 2>&1 | Write-Host }
    Write-Host '--- 目标 Serial ---'
    Write-Host "期望 serial: $Serial"
    Write-Host '--- 磁盘 ---'
    Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Name -in 'C', 'F' } |
        ForEach-Object { Write-Host ("{0}: free {1} GB / total {2} GB" -f $_.Name, [math]::Round($_.Free/1GB,1), [math]::Round(($_.Used+$_.Free)/1GB,1)) }
    Write-Host '--- 备份目录 ---'
    foreach ($d in @($BackupDir, $BackupDir2)) {
        Write-Host ("{0} : {1}" -f $d, $(if (Test-Path $d) { '存在' } else { '不存在(backup 时创建)' }))
    }
}

function Test-AdbReady {
    if (-not $Adb) { return $false }
    $out = (& $Adb devices 2>&1 | Out-String)
    return ($out -match [regex]::Escape($Serial) + '\s+device')
}
function Test-FastbootReady {
    if (-not $Fb) { return $false }
    $out = (& $Fb devices 2>&1 | Out-String)
    return ($out -match [regex]::Escape($Serial))
}

function Invoke-AdbShell([string]$cmd) {
    (& $Adb -s $Serial shell $cmd 2>&1 | Out-String)
}
function Invoke-AdbShellRoot([string]$cmd) {
    if ($script:IsRoot) { return (Invoke-AdbShell $cmd) }
    return (& $Adb -s $Serial shell "su -c `"$cmd`"" 2>&1 | Out-String)
}
function Ensure-AdbRoot {
    $id = (Invoke-AdbShell 'id' 2>&1 | Out-String).Trim()
    if ($id -match 'uid=0') { $script:IsRoot = $true; Log 'adb shell 已是 root'; return $true }
    Log '尝试 adb root ...'
    & $Adb -s $Serial root 2>&1 | Out-Null
    Start-Sleep -Seconds 2
    & $Adb -s $Serial wait-for-device 2>&1 | Out-Null
    $id = (Invoke-AdbShell 'id' 2>&1 | Out-String).Trim()
    if ($id -match 'uid=0') { $script:IsRoot = $true; Log 'adb root 成功'; return $true }
    Log 'adb root 不可用，将用 su -c 前缀'
    $script:IsRoot = $false
    # 验证 su 是否可用
    $t = (Invoke-AdbShellRoot 'id' 2>&1 | Out-String)
    if ($t -match 'uid=0') { Log 'su 可用'; return $true }
    Log '!! 既非 root 也无 su，备份将无法读取块设备'
    return $false
}

# 解析 by-name -> {name, target, bytes}
function Get-PartitionMap {
    $map = @{}
    $ls = (Invoke-AdbShell 'ls -l /dev/block/by-name/' 2>&1 | Out-String)
    $parts = (Invoke-AdbShell 'cat /proc/partitions' 2>&1 | Out-String)
    $sizeByDev = @{}
    foreach ($line in ($parts -split "`n")) {
        $t = $line.Trim() -split '\s+'
        if ($t.Count -ge 4 -and $t[0] -match '^\d+$') {
            $sizeByDev[$t[3]] = [int64]$t[2] * 1024
        }
    }
    foreach ($line in ($ls -split "`n")) {
        $m = [regex]::Match($line, '(\S+)\s*->\s*(\S+)')
        if ($m.Success) {
            $name = $m.Groups[1].Value.Trim()
            $target = Split-Path $m.Groups[2].Value -Leaf
            $bytes = if ($sizeByDev.ContainsKey($target)) { $sizeByDev[$target] } else { 0 }
            $map[$name] = [pscustomobject]@{ Name = $name; Target = $target; Bytes = $bytes }
        }
    }
    return $map
}

function Format-Size([int64]$b) {
    if ($b -le 0) { return '?' }
    if ($b -ge 1GB) { return ('{0:N1} GiB' -f ($b/1GB)) }
    if ($b -ge 1MB) { return ('{0:N1} MiB' -f ($b/1MB)) }
    return ('{0:N0} KiB' -f ($b/1KB))
}

function Do-List {
    if (-not (Test-AdbReady)) { throw '设备未通过 adb 连接，无法列分区。' }
    $map = Get-PartitionMap
    $map.Values | Sort-Object Name | Format-Table Name, Target, @{n='Size';e={ Format-Size $_.Bytes }} -AutoSize | Out-String | Write-Host
    Log ("列分区 {0} 个" -f $map.Count)
}

function Do-Snapshot {
    $stamp = Get-Date -Format 'yyyyMMdd'
    $out = Join-Path $SecDir "device-snapshot-$stamp.txt"
    $sb = New-Object System.Text.StringBuilder
    function Add([string]$s) { [void]$sb.AppendLine($s) }

    $mAndroid = Test-AdbReady
    $mFastboot = Test-FastbootReady
    if ($Mode -eq 'android' -and -not $mAndroid) { throw '要求 android 模式但 adb 未就绪。' }
    if ($Mode -eq 'fastboot' -and -not $mFastboot) { throw '要求 fastboot 模式但 fastboot 未就绪。' }
    if (-not $mAndroid -and -not $mFastboot) { throw '未检测到设备（adb/fastboot 都没有）。请连接手机并开启 USB 调试。' }

    Add "=================================================================="
    Add ("设备快照  {0}" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
    Add ("mode: android={0} fastboot={1} serial(期望)={2}" -f $mAndroid, $mFastboot, $Serial)
    Add "=================================================================="

    if ($mAndroid) {
        Add ''
        Add '##### [A] Android 侧 #####'
        Add '--- getprop（关键项）---'
        foreach ($k in 'ro.product.model','ro.product.device','ro.product.name','ro.build.fingerprint','ro.build.version.release','ro.build.version.incremental','ro.serialno','ro.boot.serialno','ro.boot.slot_suffix','ro.boot.verifiedbootstate','ro.boot.flash.locked','sys.oem_unlock_allowed','ro.secure','ro.debuggable') {
            $v = (Invoke-AdbShell ("getprop " + $k) 2>&1 | Out-String).Trim()
            Add ("{0} = {1}" -f $k, $v)
        }
        Add ''
        Add '--- /proc/partitions ---'
        Add ((Invoke-AdbShell 'cat /proc/partitions' 2>&1 | Out-String).TrimEnd())
        Add ''
        Add '--- ls -l /dev/block/by-name/ ---'
        Add ((Invoke-AdbShell 'ls -l /dev/block/by-name/' 2>&1 | Out-String).TrimEnd())
        Add ''
        Add '--- df -h /data ---'
        Add ((Invoke-AdbShell 'df -h /data' 2>&1 | Out-String).TrimEnd())
    }

    $needFastboot = $mFastboot
    if (-not $mFastboot -and $RebootToFastboot -and $mAndroid) {
        Log '重启到 bootloader 以采集 fastboot getvar all ...'
        & $Adb -s $Serial reboot bootloader 2>&1 | Out-Null
        for ($i = 0; $i -lt 30; $i++) { Start-Sleep -Seconds 2; if (Test-FastbootReady) { $needFastboot = $true; break } }
        if (-not $needFastboot) { Add ''; Add '!! 重启后未进入 fastboot，getvar all 未采集'; }
    }

    if ($needFastboot) {
        Add ''
        Add '##### [B] Fastboot 侧 #####'
        Add '--- fastboot getvar all ---'
        $gv = (& $Fb -s $Serial getvar all 2>&1 | Out-String)
        Add ($gv.TrimEnd())
        Add ''
        Add '--- 关键 getvar ---'
        foreach ($k in 'product','serialno','slot-count','current-slot','unlocked','secure','partition-type:userdata','partition-size:userdata') {
            $v = (& $Fb -s $Serial getvar $k 2>&1 | Out-String).Trim()
            Add ("{0} = {1}" -f $k, $v)
        }
    }

    Add ''
    Add ("===== 快照结束 {0} =====" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
    Add-Content -Path $out -Value $sb.ToString() -Encoding UTF8
    Log "快照已写入 $out"
    Write-Host "✅ 快照 -> $out"
    Write-Host '   （该文件含 serialno，已被 .gitignore 排除，勿提交公开仓库）'
}

function Get-DefaultPartitions {
    @('persist','persistbak','vbmeta_a','vbmeta_b','dtbo_a','dtbo_b','boot_a','boot_b','metadata','modem_a','modem_b','bluetooth')
}

function Read-Manifest {
    $mf = Join-Path $SecDir 'manifest.sha256'
    $h = @{}
    if (Test-Path $mf) {
        foreach ($line in Get-Content $mf) {
            $m = [regex]::Match($line, '^([0-9a-fA-F]{64})\s+\*?(.+)$')
            if ($m.Success) { $h[$m.Groups[2].Value.Trim()] = $m.Groups[1].Value.ToLower() }
        }
    }
    return $h
}
function Write-Manifest($hashTable) {
    $mf = Join-Path $SecDir 'manifest.sha256'
    $lines = $hashTable.Keys | Sort-Object | ForEach-Object { "{0}  {1}" -f $hashTable[$_], $_ }
    Set-Content -Path $mf -Value $lines -Encoding ASCII
    Log "manifest -> $mf ($($hashTable.Count) 项)"
    return $mf
}

function Do-Backup {
    if (-not (Test-AdbReady)) { throw '设备未通过 adb 连接，无法备份。' }
    if (-not (Ensure-AdbRoot)) { throw '需要 root 才能 dd 块设备；请先 adb root 或用带 su 的 ROM。' }
    foreach ($d in @($BackupDir, $BackupDir2)) { New-Item -ItemType Directory -Force -Path $d | Out-Null }

    # 兼容 pwsh -File 把 -Partitions a,b,c 当成单个字符串传入
    $Partitions = @($Partitions | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })
    $map = Get-PartitionMap
    $list = if ($Partitions.Count -gt 0) { $Partitions } else { Get-DefaultPartitions }
    $manifest = Read-Manifest
    $ok = 0; $skip = 0; $fail = 0

    foreach ($p in $list) {
        if (-not $map.ContainsKey($p)) { Log "跳过（by-name 中不存在）: $p"; $skip++; continue }
        $info = $map[$p]
        Log ("备份 {0}  ({1}, {2}) ..." -f $p, $info.Target, (Format-Size $info.Bytes))
        $remote = "/data/local/tmp/$p.bin"
        try {
            $dd = (Invoke-AdbShellRoot ("dd if=/dev/block/by-name/$p of=$remote bs=4M")) 2>&1 | Out-String
            # 拉回
            $local = Join-Path $BackupDir "$p.bin"
            & $Adb -s $Serial pull $remote $local 2>&1 | Out-Null
            if (-not (Test-Path $local)) { throw "pull 后本地文件不存在: $local" }
            $sz = (Get-Item $local).Length
            $hash = (Get-FileHash -Algorithm SHA256 -Path $local).Hash.ToLower()
            Log ("  -> {0}  {1}  sha256={2}" -f $local, (Format-Size $sz), $hash.Substring(0,16) + '…')
            # 第二副本
            Copy-Item -Force $local (Join-Path $BackupDir2 "$p.bin")
            $manifest["$p.bin"] = $hash
            Invoke-AdbShellRoot ("rm -f $remote") | Out-Null
            $ok++
        } catch {
            Log ("  !! 失败 {0}: {1}" -f $p, $_.Exception.Message)
            $fail++
        }
    }

    $mf = Write-Manifest $manifest
    Copy-Item -Force $mf (Join-Path $BackupDir 'manifest.sha256')
    Copy-Item -Force $mf (Join-Path $BackupDir2 'manifest.sha256')

    if ($IncludeUserdata) {
        Log '⚠️ userdata 不整分区 dd：thor userdata≈485GB，宿主机 F: 剩余不足且耗时数小时。'
        Log '   按方案：阶段 1 只在 userdata 内新建可删除的镜像文件（见 ROADMAP 1.1.4），不 dd 裸分区。'
    }
    Log ("备份完成: 成功 {0} / 跳过 {1} / 失败 {2}" -f $ok, $skip, $fail)
    if ($fail -gt 0) { throw "有 $fail 个分区备份失败，请检查后重试。" }
}

function Do-Verify {
    $manifest = Read-Manifest
    if ($manifest.Count -eq 0) { throw "manifest 为空或不存在: $(Join-Path $SecDir 'manifest.sha256')" }
    $bad = 0; $miss = 0
    foreach ($name in ($manifest.Keys | Sort-Object)) {
        $expect = $manifest[$name]
        $path = Join-Path $BackupDir $name
        $path2 = Join-Path $BackupDir2 $name
        foreach ($pth in @($path, $path2)) {
            if (-not (Test-Path $pth)) { Write-Host ("MISSING {0}" -f $pth); $miss++; continue }
            $h = (Get-FileHash -Algorithm SHA256 -Path $pth).Hash.ToLower()
            if ($h -eq $expect) { Write-Host ("OK      {0}" -f $pth) }
            else { Write-Host ("BAD     {0}`n   expect {1}`n   actual {2}" -f $pth, $expect, $h); $bad++ }
        }
    }
    Log ("校验完成: bad=$bad missing=$miss 共 $($manifest.Count) 项 x2 副本")
    if ($bad -or $miss) { throw '校验未通过！' } else { Write-Host '✅ 全部副本校验通过' }
}

function Do-Drill {
    # 分步助手：只操作 DrillPartition（默认 dtbo_a），破坏/恢复需 -Execute
    $rd = Join-Path $SecDir ("recovery-drill-{0}.md" -f (Get-Date -Format 'yyyyMMdd'))
    $p = $DrillPartition
    $backup = Join-Path $BackupDir "$p.bin"
    function DrillLog([string]$s) {
        Add-Content -Path $rd -Value $s -Encoding UTF8
        Log $s
    }
    if (-not (Test-Path $rd)) {
        Add-Content -Path $rd -Value "# 恢复演练记录 $p ($(Get-Date -Format 'yyyy-MM-dd HH:mm'))`n" -Encoding UTF8
    }

    switch ($DrillPhase) {
        'backup' {
            if (-not (Test-Path $backup)) { throw "演练对象备份不存在: $backup（先运行 backup）" }
            $h = (Get-FileHash -Algorithm SHA256 -Path $backup).Hash.ToLower()
            $expect = (Read-Manifest)["$p.bin"]
            $okHash = ($expect -and $h -eq $expect)
            DrillLog "- [backup] $((Get-Date -Format 'HH:mm:ss')) 对象=$p 文件=$backup sha256=$h 与manifest一致=$okHash"
            if (-not $okHash) { throw '备份 hash 与 manifest 不一致，先修复备份再做演练！' }
            Write-Host "✅ 演练用备份就绪（hash 已与 manifest 对齐）：$backup"
        }
        'break' {
            if (-not (Test-FastbootReady)) { throw '破坏步骤需要设备处于 fastboot 模式。' }
            if (-not $Execute) { Write-Host "DRY-RUN：将向 $p 刷入一个 1MiB 全零错误镜像制造『真破坏』。确认无误后加 -Execute 执行。"; return }
            $wrong = Join-Path $SecDir 'drill-wrong-1m.bin'
            $bytes = New-Object byte[] (1MB)
            [System.IO.File]::WriteAllBytes($wrong, $bytes)
            DrillLog "- [break] $((Get-Date -Format 'HH:mm:ss')) 向 $p 刷入错误镜像 $wrong (1MiB 全零)"
            Guard-FastbootFlash -Partition $p -File $wrong
            DrillLog "- [break] 完成。预期：Android 无法正常启动/校验失败。请尝试开机，确认『确实起不来』。"
        }
        'restore' {
            if (-not (Test-FastbootReady)) { throw '恢复步骤需要设备处于 fastboot 模式。' }
            if (-not (Test-Path $backup)) { throw "备份不存在: $backup" }
            if (-not $Execute) { Write-Host "DRY-RUN：将从 $backup 恢复 $p。确认无误后加 -Execute 执行。"; return }
            DrillLog "- [restore] $((Get-Date -Format 'HH:mm:ss')) 从 $backup 恢复 $p"
            Guard-FastbootFlash -Partition $p -File $backup
            DrillLog "- [restore] 完成。请重启进 Android 验证正常。"
        }
        'verify' {
            $gv = if (Test-FastbootReady) { (& $Fb -s $Serial getvar all 2>&1 | Out-String) } else { '(fastboot 未就绪，跳过 getvar)' }
            DrillLog "- [verify] $((Get-Date -Format 'HH:mm:ss')) getvar 摘录:`n``````n$gv`n``````"
            Write-Host '已记录 verify 快照。请人工确认 Android 完全正常、能解锁开 App。'
        }
    }
}

# ---------------------------------------------------------------- dispatch ---
switch ($Action) {
    'status'   { Show-Status }
    'list'     { Do-List }
    'snapshot' { Do-Snapshot }
    'backup'   { Do-Backup }
    'verify'   { Do-Verify }
    'drill'    { Do-Drill }
}
