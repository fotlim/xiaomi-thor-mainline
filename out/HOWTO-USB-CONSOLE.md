# HOWTO · 在 Thor（Xiaomi 12S Ultra）上用 mainline 的 USB 串口 console

> 2026-11-29 打通。之前所有"USB 枚举不出来"的排查都是错的，真因是 DT 里 repeater
> 的 `reset-gpios` 极性：必须 **GPIO_ACTIVE_HIGH**（和 vendor 一致）。
> 详见 `STATUS-2026-11-29.md` 第五节。

---

## 1. 需要什么

| 东西 | 路径 |
|---|---|
| 内核镜像 | `out/boot/Image-thor-614usb2`（6.14 + USB/i2c/PHY/repeater 全内置）|
| DTB | `out/sm8475-xiaomi-thor-614b.dtb` |
| 启动镜像（loader+DTB+initramfs 打包）| `out/boot/thor-cat.img`（p162）或 `thor-diag2.img`（p163）|
| PC 侧工具 | `scripts/ZB2_serial.ps1` |

`thor-cat.img` / `thor-diag2.img` 里跑的 init 就是 console 主体：
它建一个 ACM gadget、绑 UDC、`soft_connect`，然后在 `/dev/ttyGS0` 上做单字符命令循环。

## 2. 启动

```powershell
adb reboot bootloader
fastboot boot F:\thor\work\dts-mainline\out\boot\thor-cat.img
```

大约 6~10 秒后 PC 上出现 **COM 口**（设备名 `USB 串行设备 (COMx)`，
VID/PID = `1D6B:0104`，即 Linux Foundation 的 composite gadget）。

## 3. 说话

```powershell
cd F:\thor\work\dts-mainline
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -List      # 看端口
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd h     # 帮助
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd v     # 内核版本/uptime/cmdline
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd s     # udc state（configured 表示被主机完整枚举）
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd d     # 列 /dev
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd l     # 数 /dev/kmsg 里能读多少条
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd k     # 把 /dev/kmsg 现有内容吐出来
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 -Cmd b     # sysrq-b 重启回 Android
```

### 读任意文件（mini-cat）

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 `
  -Cmd f -Follow /sys/class/thermal/thermal_zone0/temp
```

`-Cmd f` 发出去之后 kernel 会回 `path> `，600 ms 后 `-Follow` 的内容当作路径发过去，
然后把文件内容原样吐回来并以 `[end]` 收尾。**目录列不了**（只支持普通文件）。

### 崩溃现场

- `R`：把 `ramoops`（`0xa7000000`，4 MiB）里含 `Oops` / `BUG:` / `Unable to handle`
  的片段打到串口上（注意：ramoops 是 DRAM 循环缓冲，**下一次启动会被新日志覆盖**，
  要抓就崩溃后立刻重启到 console 镜像里按 `R`）

## 4. 已知限制 / 坑

1. **printk 环缓冲在 ~5 ms 就停**（64 条记录），所以 `k` 只能看到很早的启动日志。
   已排除：devkmsg 限流、pstore console、fbcon/VT console。详见 STATUS 6.2。
   console 本身不依赖 printk，所以不影响交互。
2. `ZB2_serial.ps1` 里**不要写中文注释**（PowerShell 5.1 无 BOM 时按 ANSI 读，会 parse error）。
3. **读 `/sys/devices/system/cpu/cpufreq/policy0/scaling_available_frequencies` 会把机器搞重启**
   （oops 发生在 PID 1 的上下文里 → "Attempted to kill init" → panic → reboot）。
   要试这个属性的话先做好重启的准备。
4. 我们的 init 就是 **PID 1**，所以任何在它上下文里的内核 oops 都会直接 panic 重启。
   想让危险操作不弄死整机，得把操作放到 fork 出来的子进程里（还没做）。

## 5. 换内核/换 DTB

镜像是一次性打包的（loader + DTB + initramfs cpio）。换内核或 DTB 要重新打：

```bash
# scripts/E4_build_logdump.sh <Image> <init.c> <watchdog秒> <dtb> <输出img>
BOOTARGS="loglevel=8 ignore_loglevel panic=10 iomem=relaxed log_buf_len=4M" \
  bash scripts/E4_build_logdump.sh out/boot/Image-thor-614usb2 scripts/init_p164.c 900 \
  out/sm8475-xiaomi-thor-614b.dtb out/boot/thor-console.img
```

（`WD` 是 loader 看门狗：到点自动 `sysrq-b` 回 Android，防止挂死占用机器。）
---

## 6. 行式 console（2026-11-29 晚重写，替代之前的单字符模式）

旧的单字符命令循环有 race：主机分批发 `f` 和路径时，路径里的字符会被当命令执行，
**路径里只要有 `b` 就会 sysrq-b 重启整机**（这就是"读某个 sysfs 就重启"假象的来源）。
现在 `init_p168.c` 改成行式：攒一整行再解析，命令和参数用空格分开。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\ZB2_serial.ps1 `
  -Cmd 'cat /sys/devices/system/cpu/cpufreq/policy0/scaling_available_frequencies'
```

| 命令 | 作用 |
|---|---|
| `h` / `help` | 帮助 |
| `v` | 内核版本 + uptime + cmdline |
| `s` | udc 状态（`configured` = 主机已完整枚举）|
| `d` | 列 `/dev` |
| `l` / `k` | ring 里能读多少条 / 把 `/dev/kmsg` 全吐出来 |
| `p` / `c` | `/proc/sys/kernel/printk` / `/proc/consoles` |
| `cat <path>` | 打文件内容；是目录就列目录 |
| `catf <path>` | 同上，但在 fork 的子进程里读（怕读崩时用）|
| `ramoops` / `ramhead` | 扫 ramoops 里的 Oops/BUG / dump ramoops 开头 |
| `b` | sysrq-b 重启回 Android |

`-Follow` 参数已经不需要了（路径直接写在 `-Cmd` 里）。
对应的镜像：`out/boot/thor-console2.img`（`Image-thor-614tm` + `init_p168.c` + 交付 DTB）。