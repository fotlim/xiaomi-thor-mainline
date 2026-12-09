# 构建配置说明（Baseline vs Debug）

内核树：`/var/tmp/kbuild`（WSL ext4，非 git，持久）。配置文件：`/var/tmp/kbuild/.config`。

## 可复现一键构建
```
bash scripts/BUILD_unified.sh release          # 日常/基线镜像 → out/boot/thor-unified-release.img
bash scripts/BUILD_unified.sh debug            # Suspend 摸底镜像 → out/boot/thor-unified-debug.img
```
内部流程：设 kernel config → `make Image` → `ZR33_audio_card.sh`(拼 DTB: base+wifi+usb_otg+audio) →
`E5_build_adsp.sh`(initramfs + boot.img)。日志 `out/build-<mode>.log`。

## 两套 config 的差异（仅这些，其余共用）
| 选项 | release(基线) | debug(Suspend 摸底) |
|---|---|---|
| CONFIG_DEBUG_KERNEL | 保持 | =y |
| CONFIG_PM_DEBUG | 关 | =y |
| CONFIG_PM_SLEEP_DEBUG | 关 | =y |
| CONFIG_DPM_WATCHDOG (+TIMEOUT=20) | 关 | =y |
| CONFIG_EXPERT | 关 | =y |
| CONFIG_PSTORE / PSTORE_RAM / PSTORE_CONSOLE / PSTORE_PMSG | =y（两套都开，用于 ramoops 取证） | =y |

> 注意：`DPM_WATCHDOG` 在 daily 镜像里**关掉**——否则一旦某个驱动 suspend 卡死会 20s 自动 panic（对日常不利）。只在调试 Suspend 时开。

## ramoops / pstore（免串口取证，已就位）
- DTB 已有 `ramoops@a7000000`(4MiB, record/console 各 2MiB) + `logmem@a7400000`(256KiB RAM console，无 no-map)；`CONFIG_PSTORE_RAM=y`。
- 卡死/panic 后，日志落入 0xa7000000；下次引导用 init 命令 `ramtext`(dump pstore 文本) / `ramoops`(扫 Oops/BUG) / `ramcon`(0xa7400000 RAM console) 读取。
- 自测：`echo c > /proc/sysrq-trigger` 触发 panic → 重启 mainline 镜像 → `ramtext` 应能看到上次 panic 栈。

## 基线 config 的恢复（2026-12-09 追加）

- **事故**：一次 `make olddefconfig` 漏了 `ARCH=arm64`，把 `/var/tmp/kbuild/.config` 带成 x86 再回填 arm64，config 被削（231KB vs 基线 ~304KB）。
- **精确基线 config** 可从任一「已构建 boot 镜像」的 kernel 里提取（内核开了 `CONFIG_IKCONFIG=y`）：
  ```bash
  bash /var/tmp/kbuild/scripts/extract-ikconfig out/boot/Image-thor-unified > /home/builder/ik.config
  ```
  本次提取结果：11 279 行；`CONFIG_BLK_DEV_LOOP=y`、`CONFIG_EXT4_FS=y`、`CONFIG_OVERLAY_FS=m`、`CONFIG_DRM_MSM=y`、`CONFIG_ARM_SMMU=y`、`CONFIG_IKCONFIG=y`。
- **恢复**：`cp /home/builder/ik.config /var/tmp/kbuild/.config`（污染版已备份为 `.config.polluted-20261209`）→ `make olddefconfig` → `make Image`。
- **现状**：内核树已按基线 config 恢复；`OVERLAY_FS` 仍为 `=m`，阶段 2 需要 overlay 时再改 `=y` 重编。

## 阶段 1.5/2 追加（2026-12-09）

- 已开启：`CONFIG_OVERLAY_FS=y`（阶段 2 铺路）、`CONFIG_PANIC_TIMEOUT=10`；基线原有 `PSTORE*`、`BLK_DEV_LOOP=y`、`EXT4_FS=y`。重编后 `Image = 50,514,432 B`。
- boot cmdline 追加：`panic=10 reboot=warm`。
- ramoops 高地址 DTB：`scripts/ramoops_high.py <in.dtb> <out.dtb>` → 节点 `ramoops@0x900000000`（8 MiB，record/console/pmsg 各 2 MiB，`no-map`，`mem-type=1` 非缓存）。
- 结论：高地址 + `reboot=warm` + 绕过 Android 后，复位仍清 DRAM → pstore 取证在 fastboot-boot 下不可用（平台限制）；崩溃取证走 USB 串口。
```
