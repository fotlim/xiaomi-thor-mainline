# Xiaomi 12S Ultra (thor / SM8475) —— Linux mainline 移植说明

本仓库记录把 **小米 12S Ultra（代号 thor，SoC SM8475 = 骁龙 8+ Gen1，平台代号 "cape"）**
跑起上游 Linux 6.14 的过程、可用的设备树（DTS）、以及各外设的可移植性结论。

> 目标不是替换出厂 Android，而是**尽可能多地用上游 Linux 驱动把硬件跑起来**，并如实记录
> 哪些能跑、哪些被平台固件/虚拟化挡住、为什么。

---

## 1. 平台关键事实（先读这段）

* **SM8475 这台机器的 Android 内核运行在 Qualcomm Gunyah 虚拟机里**，我们的 Linux 是
  **3 号 guest VM**（`/hypervisor/qcom,gunyah-vm` 的 `qcom,vmid = 3`）。
* Gunyah 是 Type‑1 hypervisor，很多硬件资源（**TLMM GPIO 控制器、PCIe 控制器/PHY、
  ADSP 的高层服务**）由 **资源管理器（RM）虚拟机** 静态分配，**没有分配给我们的 VM**。
* 因此对这些资源做寄存器访问会触发 **stage‑2 地址翻译失败 → SError → 整机复位**
  （不是普通 kernel panic，`panic=0` 也拦不住）。**这是本移植绝大多数"打不通"的根本原因。**

---

## 2. 当前状态总览

| 功能 | 状态 | 说明 |
|---|---|---|
| 基线启动（DTB 解析、时钟/电源/互连、initramfs） | ✅ | 73 秒内到用户态 |
| UFS 存储 | ✅ | |
| USB 3.0（dwc3 + eUSB2 repeater） | ✅ | |
| **USB 网络（NCM gadget，ncm.usb0）** | ✅ | 与主机点对点以太网，双向 ping 通（1ms）；不依赖被锁的 PCIe WiFi |
| 串口控制台（USB CDC‑ACM gadget） | ✅ | 无需 tlmm，自带 `init` 提供命令 |
| CPU 调频（EPSS） | ✅ | 300 MHz ~ 2.0 GHz |
| 热管理 | ✅ | 43 个 thermal zone + hwmon |
| PMIC ADC / 电压电流温度 | ✅ | |
| RTC（PMK8350） | ✅ | `/dev/rtc0` |
| **ADSP remoteproc** | ✅ | 加载 `adsp.mdt`，`remote processor adsp is now up` |
| **电池 / 充电**（`qcom_battmgr`） | ✅ | capacity / voltage / status / health / temp / cycle_count / charge_full / charge_counter / technology |
| **GPU（Adreno 730 + GMU）** | ✅ | `Loaded GMU firmware v4.0.7`，`/dev/dri/card1` + `renderD128` |
| 显示（面板点亮） | ⛔ | 面板是 cmd‑mode + DSC，需 DPU 把压缩帧写进 DRAM，主线无此路径 |
| 音频（扬声器/耳机） | ⛔ | ADSP 音频 PD 由厂商用户态 `audioadsprpcd` 经 FastRPC 拉起，主线没有 |
| Wi‑Fi（WCN6855，PCIe） | ⛔ | PCIe 寄存器被 Gunyah 保护，一使能即 SError 复位 |
| 蓝牙（WCN6855，UART） | ⛔ | geni_serial 无 serdev + BT 复位/使能脚在 TLMM |
| 触摸（FTS，SPI） | ⛔ | 中断/复位在 TLMM + 主线无 SPI 版 FTS 驱动 |
| 看门狗 | ⛔ | 归 Gunyah 管理 |

> "✅" 均在本机真机上实测验证过（见第 4 节）。

---

## 3. 交付件（Deliverables）

| 文件 | 说明 |
|---|---|
| `out/sm8475-xiaomi-thor.dts` | 设备树源码（干净版，含全部已验证节点） |
| `out/sm8475-xiaomi-thor-614final.dtb` | 编译好的 DTB |
| `out/boot/thor-final.img` | 可直接 `fastboot boot` 的完整镜像（内核 + DTB + 固件全在 initramfs 里） |
| `out/boot/Image-thor-614bn2` | 对应的内核 Image（已验证电池/GPU 正常的那版） |
| `firmware/` | 用到的固件（ADSP、GPU、ath11k），由 `scripts/pull_*.sh` 从手机拉取 |
| `patches/` | 关键内核补丁快照（见第 7 节） |
| `out/STATUS-2026-*.md` | 逐日详细调试记录（含结论推导） |
| `out/experiments/` | 各种失败/中间实验的产物（保留备查） |

---

## 4. 已实现功能与验证方法

启动后通过 USB 串口控制台（`/dev/ttyACM*`，Windows 上是 COM5，115200）即可验证：

```text
# 电池
cat /sys/class/power_supply/qcom-battmgr-bat/capacity      # 100
cat /sys/class/power_supply/qcom-battmgr-bat/voltage_now   # 4457000 (µV)
cat /sys/class/power_supply/qcom-battmgr-bat/status        # Full / Charging
cat /sys/class/power_supply/qcom-battmgr-bat/cycle_count   # 516
cat /sys/class/power_supply/qcom-battmgr-bat/charge_full   # 4800000 (µAh)

# RTC
cat /sys/class/rtc/rtc0/time

# GPU
ls /dev/dri                        # card1  renderD128
cat /sys/class/devfreq/3d00000.gpu/cur_freq

# ADSP
dmesg | grep "adsp is now up"

# CPU 调频 / 热区 / ADC
cat /sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq
cat /sys/class/thermal/thermal_zone0/temp
```

实测样例（thor-final.img）：
```
uptime 25s  battery=100 voltage=4457000 status=Full cycle=516 charge_full=4800000
rtc 05:32:17  /dev/dri: card1 renderD128  adsp up=1 gmu loaded=1 deferred=0
usb0: up（USB 网卡，见 4.1）
```

### 4.1 USB 网络（NCM gadget）

init 通过 configfs 在 gadget 上同时暴露 `acm.GS0`（串口控制台）和 `ncm.usb0`（USB 网卡）。
设备把 `usb0` 配成静态 **192.168.42.2/24，网关 192.168.42.1**（避开 Windows Wi‑Fi Direct 占用的
192.168.137.0/24）。**注意：Windows 11 已移除内置 RNDIS 驱动（RNDIS 弃用），所以用 NCM；
Windows 10/11 自带 `UsbNcm Host Device` 驱动，无需装驱动。**

主机端配置（Windows，管理员 PowerShell）：
```powershell
# 找到 USB 网卡（形如 “以太网 5  UsbNcm Host Device”）
$n = (Get-NetAdapter | ? { $_.InterfaceDescription -match 'Ncm' -and $_.Status -eq 'Up' }).Name
New-NetIPAddress -InterfaceAlias $n -IPAddress 192.168.42.1 -PrefixLength 24
# 若要设备上外网：在主机做 NAT（WinNAT），前提是主机上行允许直连
New-NetNat -Name thorUSB -InternalIPInterfaceAddressPrefix 192.168.42.0/24
# 验证：ping 192.168.42.2 应通
```
设备侧验证：`cat /sys/class/net/usb0/operstate`（up）、`cat /proc/net/route`、控制台命令 `net`
（重新应用 IP/路由）、`netcheck`（TCP connect 1.1.1.1:80 测试外网）。

> 外网是否真正可达取决于**主机上行策略**：本机通过本地代理上网、直连 TCP 被策略拦截，
> 因此 `netcheck` 到 1.1.1.1 会超时——这是主机网络策略，不是 USB 链路问题（链路 ping 1ms 正常）。

---

## 5. 未打通功能 —— 根因说明（重点）

### 5.1 显示面板
* 面板 `xiaomi,l1-38-0c-0a`：**cmd‑mode**，1440×3200，10bit，DSC（slice 720×25 ×2）。
* 已证明 **DSI→面板 链路正常**（用 DSI 内部测试图案，能看到正确的 2‑slice 几何分界）。
* 卡点：cmd‑mode 下 DSC 压缩帧需要 **DPU 写进 DRAM、DSI 再从该缓冲取**，而主线**没有这条
  "压缩帧落内存"的路径**，也没有任何 cmd‑mode + DSC 的参考实现（主线只有 video‑mode DSC，
  如 sc8280xp 笔记本）。video‑mode 试过：面板是纯 cmd‑mode，会 MDP FIFO underflow，不通。

### 5.2 音频
* 已把驱动（q6apm/q6prm、LPASS 宏、SoundWire、WSA883x）全部编入，`apr.c` 还打了"PD 未 UP 也注册"的旁路补丁。
* 卡点：ADSP 的音频服务（APM）**全程 CMD timeout**。根因是 **ADSP 音频保护域 `msm/adsp/audio_pd`
  没有真正运行**——它由厂商用户态 `audioadsprpcd` 通过 FastRPC 拉起，主线没有这个 daemon。
* FastRPC 本身也已编入，但 ADSP 连 fastrpc 通道都不应答（`failed to create endpoint`）。

### 5.3 Wi‑Fi（PCIe）
* 做了严格三组对照：PHY 单独 OK、控制器单独 OK（等 PHY 未碰寄存器）、**两者同时 → SError 复位**。
* ⇒ PCIe 控制器/PHY 寄存器被 Gunyah 保护，mainline 无法使用 PCIe。

### 5.4 蓝牙
* 固件齐全（`hpbtfw20.tlv` + `hpnv20.bin`），uart20 也能起来（补 `serial1` alias 后成 `ttyHS1`）。
* 两个硬障碍：① 主线 `qcom_geni_serial` **不支持 serdev**，而 `hci_qca` 是 serdev 专用驱动；
  ② BT 的复位/使能/时钟脚（GPIO 80/81/82/204）都在 TLMM（Gunyah 保护）。

### 5.5 Gunyah 现状（已核实，修正此前说法）

**核实结果（2026-12-05 复核）**：
* **Linus 主线（torvalds/linux）master 与 v6.14：确实没有** `drivers/virt/gunyah/`（HTTP 404）。
* **Android Common Kernel（`kernel/common`）里已有完整实现**：commit `4db95aa` 的
  `drivers/virt/gunyah/` 含 `rsc_mgr.c`、`rsc_mgr_rpc.c`、`gunyah_qcom.c`、`vm_mgr.c`、
  `gunyah_vcpu.c` 等（实测可拉取内容）。ACK 基于 mainline，backport 难度远低于厂商 msm-5.10 下游。
* 本机 6.14 的 `drivers/firmware/qcom/qcom_scm.c` **不含** gunyah watchdog（需 backport，不是现成开关）。

**关于"读 hyp 注入的 DT overlay 拿资源白名单"**：实测本机 `fastboot boot` 的 mainline 内核，
`/sys/firmware/devicetree/base` 根节点**只有我们自己 DTB 的节点**（`psci`、`reserved-memory`、
`soc@0`…），**没有 `hypervisor` 节点** ⇒ **该启动方式下 Gunyah 不注入 overlay**，此方法不适用。
但同 VM 的 Android live-DT（已 dump 到 `out/experiments/` 前的 `/tmp/livedt`）可作为资源参考。

**结论（修正版）**：不应说"上游完全没有"，而应说"**Linus 主线未合入、ACK 已有可 backport 的实现**"。
但即便移植 ACK 的 RM 客户端，RM 对 guest 通常只借内存/msgq，**设备 MMIO（TLMM/PCIe）是否可借仍未知**，
需要用最小实验验证，而不是预设结论。

### 5.6 实测资源可用性表（经验白名单）

| 资源 | 我们的 mainline 上 | 现象 |
|---|---|---|
| UFS（ufshc/phy） | ✅ 可用 | 正常 |
| USB（dwc3/qmp phy/eUSB2 repeater） | ✅ 可用 | 正常 |
| 显示控制器 DPU / DSI / GPU / GPUCC / Adreno SMMU | ✅ 可用 | DPU rev 0x80050000、GPU 绑定、DSI 测试图案正常 |
| PMIC（SPMI arb / RPMH / regulators / ADC / RTC） | ✅ 可用 | 正常 |
| tsens / 互连 NoC / cpufreq EPSS / IPCC | ✅ 可用 | 正常 |
| ADSP 根固件（PAS 加载） | ✅ 可用 | `adsp is now up` |
| **TLMM（pinctrl@f100000）** | ❌ | probe 即 **SError 复位** |
| **PCIe1 控制器 + PHY** | ❌ | 同时使能即 **SError 复位**（PHY 单开/控制器单开都 OK） |
| ADSP 的 APM/FastRPC/servreg 等高层服务 | ❌ | GPR/APM 命令 timeout（ADSP 侧服务未运行，需厂商用户态 PD 启动器） |

> 结论：可用的都是"静态分配给本 VM 的硬件块"；不可用的要么是**未分配给本 VM 的寄存器块（TLMM/PCIe）**，
> 要么是**依赖 ADSP 内部 PD 的软件服务**。这两类是不同问题，不要混为一谈。

---

## 6. 构建与启动

### 6.1 构建
内核树：`F:\thor\work\kernels\linux-6.14`（v6.14）。关键脚本（`scripts/`）：

```bash
# 一键把本机所需 Kconfig 全部设为内建（ADSP/电池/快充/音频/WiFi/PCIe 等）
bash scripts/fix_adsp_cfg2.sh

# 快速构建（只同步改动目录，约 3~5 分钟；产物 out/boot/Image-thor-XXXX）
bash scripts/ZC55_buildfast.sh Image-thor-614bn2
```

> 注意：`ZC55_buildfast.sh` 会在同步后强制 `touch` 所有 `*.[ch]`，因为 `cp -au` 保留 mtime，
> 若"改完立刻编译"会因同秒而让 make 跳过重编（曾经造成"改了没效果"的幽灵 bug）。

### 6.2 编译 DTB
```bash
bash scripts/ZGK_mkdeliv.sh sm8475-xiaomi-thor-614final.dtb
```

### 6.3 打包启动镜像（内核 + DTB + 固件都塞进 initramfs）
```bash
# 先把固件拉到本地（需 adb root）
bash scripts/pull_adsp_fw.sh          # ADSP 固件
bash scripts/pull_gpu_fw.sh           # GPU 固件（a730_zap/sqe + gmu_gen70000.bin）
bash scripts/fetch_wcn6855.sh         # ath11k WiFi 固件（可选）

# 打包
bash scripts/E5_build_adsp.sh \
  out/boot/Image-thor-614bn2 \
  scripts/init_p181.c 7200 \
  out/sm8475-xiaomi-thor-614final.dtb \
  out/boot/thor-final.img
```

### 6.4 启动（不影响 Android，仅内存引导）
```powershell
adb -s REDACTED reboot bootloader
fastboot -s REDACTED boot out\boot\thor-final.img
# 然后插 USB 到电脑，出现 COM5（115200）即进入控制台
```
`fastboot boot` 只是把镜像加载进内存运行，**不改动分区**，断电/重启即回 Android。

### 6.5 控制台（init 自带命令）
`h` 帮助 / `v` 系统信息 / `s` 状态 / `d` 设备 / `l` 日志 / `b` 重启到 Android /
`cat <path>` / `catf <path>` / `write <path> <text>` / `ls <dir>` / `fbmap <RRGGBB>` /
`ramlog [off]` / `ramtext` / `peek/poke` / `fbtest`（黑白竖条）等。

---

## 7. 关键内核改动（补丁见 `patches/`）

1. **`drivers/char/ramcon.c`（新增）**：把 console 同时镜像到保留 DRAM（`0xa7400000`，256 KiB），
   提供 `ramlog` 读回 —— 这是在没有可用串口/看门狗时唯一可靠的启动日志手段。
2. **`drivers/power/supply/qcom_battmgr.c`**：
   * PDR 在 Gunyah 下从不 UP ⇒ 绕过 `service_up` 检查，直接向 ADSP 请求；
   * 固件属性索引与上游不同（12 号多一个属性，13 起整体 +1）⇒ 用 `BATT_FW_*` 常量映射，
     回调里归一化回上游语义；`charge_full` 按 mAh→µAh 换算。
3. **`drivers/soc/qcom/apr.c`**：`of_register_apr_devices()` 对带 `qcom,protection-domain`
   的服务改为 probe 阶段无条件注册（否则 q6apm/q6prm 永不注册）。
4. **`drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c` / `dpu_hw_dsc_1_2.c`**：修复 DSC
   `num_active_slice_per_enc`（单 DSC 时应用 `slice_count` 而非 `/2`）、`MULTIPLEX` 置位逻辑
   （这些是显示攻关的产物，保留备用）。
5. **`drivers/gpu/drm/msm/dsi/dsi_host.c`**：若干 DSC/DSI 调试打印与实验性开关
   （`thor,test-pattern`、`thor,dsc-mode`、cmd‑DMA 寄存器开关等），用于显示定位，默认无副作用。
6. **`drivers/gpu/drm/panel/panel-xiaomi-l138-*.c`**：面板驱动（cmd 版 + 若干实验变体）。

---

## 8. 已知坑（避免重复踩）

1. **TLMM（pinctrl@f100000）不可用**：一 probe 即 SError 复位。任何 `&tlmm` 引用都会让设备永久
   `-EPROBE_DEFER`；用 `/delete-property/` 删掉。
2. **在保留内存上 `ioremap` 失败**，要用 `memremap`（ramcon 已处理）。
3. **`drm.debug` + ramcon 会弄死系统**（init 卡死、adb/fastboot 掉线），不要一起用。
4. **同名面板驱动会 `already registered`**，每个变体必须唯一 `.name` + 唯一 compatible，Makefile 只留需要的。
5. **geni UART 需要 `serialN` alias** 才能取到 line 号（否则 `Invalid line -19`）。
6. **GPU 是 msm DRM 的 component，主设备是 mdss**：只开 gpu/gmu 会永久 defer，必须同时开
   `&mdss &mdss_mdp &dispcc`（不需要 DSI/面板）。GPU 固件要放在**扁平** `/lib/firmware/qcom/`。
7. **`fastboot boot` 支持 70~80 MB 镜像**（固件打进 initramfs 可行）。
8. **电池读数为 `-104/-11`**：多半是 ADSP glink 端点还没就绪或 `service_up` 为假；本移植已绕过，
   若换了内核版本记得确认补丁还在。

---

## 9. 复现最短路径

```bash
# 1) 准备内核（v6.14）与工具链（aarch64-linux-gnu-）
# 2) 配 Kconfig
bash scripts/fix_adsp_cfg2.sh
# 3) 编内核
bash scripts/ZC55_buildfast.sh Image-thor-614bn2
# 4) 编 DTB
bash scripts/ZGK_mkdeliv.sh sm8475-xiaomi-thor-614final.dtb
# 5) 拉固件（adb root）
bash scripts/pull_adsp_fw.sh && bash scripts/pull_gpu_fw.sh
# 6) 打包
bash scripts/E5_build_adsp.sh out/boot/Image-thor-614bn2 scripts/init_p181.c 7200 \
     out/sm8475-xiaomi-thor-614final.dtb out/boot/thor-final.img
# 7) 引导
adb -s REDACTED reboot bootloader && fastboot -s REDACTED boot out/boot/thor-final.img
```

---

## 10. 免责与风险

* 所有操作通过 `fastboot boot` 仅在内存中运行，**不改写任何分区**，重启即恢复 Android。
* 但**使能 PCIe/TLMM 等被 Gunyah 保护的资源会导致整机复位**（属预期内的失败，不会砖机，
  因为不动分区）。仍建议了解风险后再操作。
* 本项目为个人逆向/移植研究记录，与小米、Qualcomm 无关。

---

*最后更新：2026-12-05。详细推导见 `out/STATUS-2026-*.md`。*
