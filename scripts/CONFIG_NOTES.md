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
```
