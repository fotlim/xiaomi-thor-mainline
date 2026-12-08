# 恢复演练记录 · dtbo_a（阶段 1.0.4 硬验收）

> 日期：2026-12-08 22:03–22:10　设备：Xiaomi 12S Ultra（thor，serial REDACTED）
> 演练对象：`dtbo_a`（sde18，24 MiB，非 bootloader 分区，可回刷、不动用户数据）
> 结论：**✅ 演练成功 —— 破坏后确实起不来，用备份恢复后 Android 完全正常，恢复内容与备份逐字节一致。**

## 一、演练前：备份就绪（只读校验）

- 备份文件：`F:\thor\backup\partition\dtbo_a.bin`（24 MiB）
- sha256：`258418d6ed3cbde3280f379300dfe1b056a106af8b158a9c1c7c5421b2052d2f`
- 与 `out/security/manifest.sha256` 一致 = **True**
- 第二副本：`F:\thor\backup2\partition\dtbo_a.bin`（同 hash 已 verify 通过）

## 二、时间线

| 时刻 | 步骤 | 动作 / 结果 |
|---|---|---|
| 22:07:16 | 破坏 | 进入 fastboot，向 `dtbo_a` 刷入 1 MiB 全零错误镜像 `out\security\drill-wrong-1m.bin`；`Sending/Writing OKAY` |
| 22:07:20 | 试启动 | `fastboot reboot`，轮询 90 s |
| 22:07:20–22:08:50 | **观察** | **adb 全程未出现；设备一直停在 fastboot（bootloader），Android 未启动** → 证明「真破坏，不是走过场」 |
| 22:09:06 | 恢复 | 仍在 fastboot；从 `F:\thor\backup\partition\dtbo_a.bin` 刷回 `dtbo_a`（24 576 KB）；`OKAY` |
| 22:09:07 | 重启 | `fastboot reboot` |
| ~22:09:21 | 验证 | **adb 14 s 后出现，Android 正常启动**；`slot=_a`，`ro.build.version.release=16` |
| ~22:10 | 读回校验 | `dd` 读回设备上的 `dtbo_a` → sha256 `258418d6…` **与备份逐字节吻合** |

## 三、失败态证明（破坏是否真实）

- 破坏后 `fastboot reboot`：90 秒内 `adb devices` 始终为空，`fastboot devices` 一直有设备（回落 bootloader）。
- 即 **Android 确实起不来**（停在 bootloader），符合 dtbo 被写坏后的预期行为；不是「刷了但没影响」。

## 四、恢复结果证明（备份是否可用）

- `fastboot flash dtbo_a dtbo_a.bin` → `OKAY`。
- 重启后 Android 16 正常启动，可进系统；`verifiedbootstate=orange`、`current-slot=a` 与演练前快照一致。
- 读回 `dtbo_a` 原始字节 sha256 = `258418d6ed3cbde3280f379300dfe1b056a106af8b158a9c1c7c5421b2052d2f`，与备份/manifest **完全一致**。

## 五、比对快照

- `fastboot getvar`（演练前后）：`unlocked=yes`、`current-slot=a`、`slot-count=2`、`product=thor` —— **无异常变化**。
- Android `ro.boot.slot_suffix=_a`、`ro.boot.verifiedbootstate=orange` —— 与演练前一致。

## 六、使用命令（可复现）

```powershell
$pt='C:\Users\user\android-toolchain\sdk\platform-tools'
& "$pt\adb.exe" -s REDACTED reboot bootloader
# 等待 fastboot
$env:GUARD_NO_CONFIRM='1'
pwsh scripts\security\sec.ps1 drill -DrillPartition dtbo_a -DrillPhase break   -Execute
# 观察：fastboot reboot 后 Android 起不来（回落 fastboot）
pwsh scripts\security\sec.ps1 drill -DrillPartition dtbo_a -DrillPhase restore -Execute
& "$pt\fastboot.exe" -s REDACTED reboot
# 验证：adb 正常、读回 dtbo_a 与备份 hash 一致
```

## 七、结论与门禁

- ✅ 破坏后 Android 确实起不来
- ✅ 恢复后 Android 完全正常
- ✅ `getvar` / `getprop` 与快照对比无异常
- ✅ 恢复内容与备份逐字节一致（额外强校验）
- ⇒ **阶段 1.0.4 恢复演练通过；备份确认为「可用」，不再是「备份了但没验过」。**
- 备注：本次演练只动 `dtbo_a`，未触碰任何 Bootloader 分区（xbl/abl/hyp/tz/aop 全程未动）。
