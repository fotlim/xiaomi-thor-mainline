# 阶段 1.0 · 安全底座 执行手册（防砖保险）

> 本文件是阶段 1.0 的**操作说明书 + 验收清单**。配套工具：`scripts/security/sec.ps1`、`scripts/lib/guard.ps1` / `guard.sh`。
> 铁律：**1.0 门禁未全部 ✅ 之前，不执行任何会写入设备存储的任务。** 永不 `dd` 写裸分区、永不刷 `xbl/abl/hyp`。

---

## 0. 前置条件

| 项 | 要求 | 本机现状 |
|---|---|---|
| 手机 | 小米 12S Ultra（thor），BL 解锁，USB 调试可开 | 期望 serial `REDACTED` |
| 工具 | `adb` / `fastboot`（platform-tools） | `C:\Users\user\android-toolchain\sdk\platform-tools`（adb 1.0.41 / fastboot 37.0.1） |
| 宿主机磁盘 | `F:` 至少留出「所有备份分区之和 + 20%」 | F: 430 GB 可用 ✅ |
| 备份目录 | `F:\thor\backup\partition\`（主）、`F:\thor\backup2\partition\`（第二副本） | 已创建 ✅ |

用 `status` 自查：`pwsh scripts/security/sec.ps1 status`

---

## 1.0.1 设备状态快照（写代码前先拍照）

**Android 态**（手机正常开机、USB 调试已授权）：

```powershell
pwsh scripts/security/sec.ps1 status
pwsh scripts/security/sec.ps1 snapshot          # -> out/security/device-snapshot-YYYYMMDD.txt
pwsh scripts/security/sec.ps1 list              # by-name 分区 + 容量
```

**Fastboot 态**（采集 `fastboot getvar all`，含 serialno/slot/unlocked）：

```powershell
# 方式A（自动重启进 bootloader 后采集，会重启手机）：
pwsh scripts/security/sec.ps1 snapshot -RebootToFastboot

# 方式B（手动）：adb reboot bootloader，等进入 fastboot 后：
pwsh scripts/security/sec.ps1 snapshot -Mode fastboot
```

**必须人工确认**（写进快照/记录）：
- `unlocked = yes` —— **若为 no，整个项目立即停止**（未解锁无法刷任何东西，也救不回来）。
- `current-slot`（thor 是 A/B，天然安全网）。
- `product`、`slot-count`、`serialno` 与预期一致。

> ⚠️ 快照含 serialno，`out/security/device-snapshot-*.txt` 已在 `.gitignore` 排除，**不要提交公开仓库**。

---

## 1.0.2 分区级全量备份（最重要）

```powershell
# 手机需在 Android 态且已 root（adb root 或 su 可用）
pwsh scripts/security/sec.ps1 backup
# 只备部分分区：
pwsh scripts/security/sec.ps1 backup -Partitions persist,vbmeta_a,dtbo_a,boot_a
```

默认备份列表（存在才备）：`persist, persistbak, vbmeta_a/b, dtbo_a/b, boot_a/b, metadata, modem_a/b, bluetooth`。
每个分区：`dd` 到 `/data/local/tmp/<name>.bin` → `adb pull` → `sha256` → 复制第二副本 → 删除手机临时文件 → 写入 `out/security/manifest.sha256`。

**userdata 特殊处理**：thor userdata ≈ **485 GB**，整分区 `dd` 不现实（F: 仅 430 GB）。
按既定方案：阶段 1 只在 userdata 内**新建一个可删除的镜像文件**（`/data/local/tmp/thor-rootfs.img`，稀疏，见 ROADMAP 1.1.4），**绝不 dd 裸分区**。出问题直接 `rm` 该文件即可。

校验：`pwsh scripts/security/sec.ps1 verify`（两副本都会核对 sha256）。

---

## 1.0.3 可救回的刷写通道（至少 2 条可用）

- [ ] **通道① fastboot** —— `fastboot devices` 能识别（已确认工具存在）。这是最基础、最常用的一条。
- [ ] **通道② 小米官方线刷包** —— 提前下载 **thor（小米 12S Ultra）官方 fastboot 包**并解压，存 `F:\thor\backup\official-fastboot-thor\`，记下版本号。
      - 来源：小米官 ROM 站 / XiaomiFirmwareUpdater / xda 归档，文件名形如 `thor_images_<版本>_<日期>_<分支>-fastboot-*.tgz`（务必认准 **thor**，不是 thor 以外的机型）。
      - 内含 `flash_all.bat` / `flash_all.sh`、`images/`，是 EDL/线刷兜底的关键。**出事可能连不上网，必须提前备好。**
- [ ] **通道③ EDL（应急测试点）** —— thor 通常「关机后按住音量上+下再插 USB」进 9008（Qualcomm HS-USB QDLoader）。**只确认方案存在、知道路径，不要真按进去试。** 需要官方线刷包 + 高通 9008 驱动。

> 判定：至少 **fastboot + 官方包** 两条可用，才算过关。

---

## 1.0.4 恢复演练（本阶段唯一硬验收）

> 不演练的备份等于没有备份。挑 **`dtbo_a`**（24 MiB，可回刷、不影响用户数据）做演练对象。

分步（每步单独确认设备状态）：

```powershell
# 1) 备份就绪 + hash 与 manifest 对齐（只读，安全）
pwsh scripts/security/sec.ps1 drill -DrillPartition dtbo_a -DrillPhase backup

# 2) 制造真破坏：进入 fastboot 后，向 dtbo_a 刷 1MiB 全零错误镜像
#    先 dry-run 看命令，确认后加 -Execute（会要求输入分区名 dtbo_a）
pwsh scripts/security/sec.ps1 drill -DrillPartition dtbo_a -DrillPhase break
pwsh scripts/security/sec.ps1 drill -DrillPartition dtbo_a -DrillPhase break -Execute
#    然后尝试开机 —— 必须「确实起不来」（证明是真破坏）

# 3) 恢复：回到 fastboot，从备份刷回
pwsh scripts/security/sec.ps1 drill -DrillPartition dtbo_a -DrillPhase restore -Execute
#    重启进 Android，验证完全正常

# 4) 记录：抓取 getvar 快照，人工确认无异常变化
pwsh scripts/security/sec.ps1 drill -DrillPartition dtbo_a -DrillPhase verify
```

演练记录自动写入 `out/security/recovery-drill-YYYYMMDD.md`；演练完成后补齐命令、耗时、结果三要素。

**验收三连**：
- [ ] 破坏后 Android **确实起不来**
- [ ] 恢复后 Android **完全正常**（能解锁、能开 App）
- [ ] `fastboot getvar all` 与初始快照对比**无异常变化**

> 出事自救（冷静三步）：① 别乱刷；② `fastboot devices` 能识别 → 从 `F:\thor\backup\` 刷回对应分区；③ 进不了 fastboot 才考虑 EDL（官方包 + 专用线，按官方文档走）。

---

## 1.0.5 刷写守护规则（写进脚本，不是写进脑子）

后续任何写设备的脚本必须 `source scripts/lib/guard.sh`（Linux）或 `. scripts\lib\guard.ps1`（Windows），只用护栏函数：

| 规则 | guard 实现 |
|---|---|
| 禁止裸分区写入 | `guard_assert_no_raw_dd` 拦截 `dd ... of=/dev/block/...`；只允许 `fastboot flash` 或写新建文件 |
| 写前二次确认 | `guard_confirm` / `Guard-Confirm`：输入分区名不匹配即中止 |
| 写前快照 | `guard_partition_size` / `Guard-PartitionSize`：flash 前记 `getvar partition-size` |
| A/B 槽隔离 | `guard_assert_b_slot` / `Guard-AssertBSlot`：实验只许 `_b` |
| 一票否决 | 分区黑名单 `^(xbl|abl|hyp|tz|aop|devcfg|keymaster|spss|...)$` |
| fastboot boot 优先 | `guard_boot` / `Guard-FastbootBoot`：能 boot 绝不 flash |

日志统一写 `out/security/flash-guard.log`。

---

## 1.0.6 变砖分级与对策（速查）

| 症状 | 原因 | 救法 | 能否救回 |
|---|---|---|---|
| 卡 fastboot、刷不进去 | 分区内容错误 | 重刷对应分区 | ✅ 一定 |
| 开机无限重启 | boot/dtbo 写错 | `fastboot flash boot_a` 原备份 | ✅ 一定 |
| 卡小米 Logo | vbmeta 校验失败 | 刷回 `vbmeta_a` 备份 | ✅ 一定 |
| 完全没反应、进不了 fastboot | Bootloader 区被写坏 | **只能 EDL 线刷** | ⚠️ 需官方包 + 特殊线 |
| 进了 EDL 但工具不识别 | 驱动/签名问题 | 小米官方工具 + 换 USB 口/线 | ⚠️ 较高风险 |

> 只要**不碰 Bootloader 分区**，前三种都在 fastboot 能力内，一定能救。真正致命的只有写了 `xbl/abl/hyp`。

---

## 1.0.7 备份存放策略

- [ ] **本地三份**：`F:\thor\backup\partition\`（主）、`F:\thor\backup2\partition\`（备，脚本自动复制）、外置盘或 NAS（第三份，人工）。
- [ ] **校验和**：`out/security/manifest.sha256`（脚本生成），备份目录内也放一份。
- [ ] **不进 git**：备份目录与快照已写进 `.gitignore`。
- [ ] **定期重验**：每次阶段开始前 `pwsh scripts/security/sec.ps1 verify`。

---

## 门禁检查表（全部 ✅ 才放行阶段 1）

- [ ] 设备指纹已存档（1.0.1）
- [ ] `unlocked = yes` 已确认
- [ ] 关键分区（persist/vbmeta/dtbo/boot）已备份且**校验和匹配**（1.0.2 / verify）
- [ ] 官方 fastboot 线刷包已下载备用（1.0.3 通道②）
- [ ] **恢复演练已真实做过一次，成功**（1.0.4）
- [ ] 护栏脚本已就位，后续脚本引用它（1.0.5）
- [ ] 官方线刷包与备份均存在**第二份副本**（1.0.7）
