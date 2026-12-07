# Xiaomi 12S Ultra (thor / SM8475) —— Linux mainline 移植说明

本仓库记录把 **小米 12S Ultra（代号 thor，SoC SM8475 = 骁龙 8+ Gen1，平台代号 "cape"）**
跑起上游 Linux 6.14 的过程、可用的设备树（DTS）、以及各外设的可移植性结论。

> 目标不是替换出厂 Android，而是**尽可能多地用上游 Linux 驱动把硬件跑起来**，并如实记录
> 哪些能跑、哪些被平台固件/虚拟化挡住、为什么。

---

## 1. 平台关键事实（先读这段）

* **SM8475 这台机器的 Android 内核运行在 Qualcomm Gunyah 虚拟机里**，我们的 Linux 是
  **3 号 guest VM**（Android live-DT 的 `/hypervisor/qcom,gunyah-vm` 里 `qcom,vmid = 3`）。
  注意：`fastboot boot` 下 XBL **不会**把 `hypervisor` 节点注入我们自己编译的 DTB，所以我们
  内核的 `/proc/device-tree` 里看不到它，但确实跑在同一颗 hypervisor 的 vmid3 上。
* Gunyah 是 Type‑1 hypervisor。关键资源（**TLMM 引脚控制器、PCIe 控制器/PHY、ADSP 内部
  服务**）不是"分给某个 VM 就完事"，而是由 hypervisor + 资源管理器（RM）做 **stage‑2 访问
  控制**：只映射"被明确允许"的页 / GPIO。
* 因此对**未被映射**的寄存器 / GPIO 做访问 → **stage‑2 翻译失败 → SError → 整机复位**
  （不是普通 kernel panic，`panic=0` 也拦不住）。**这是绝大多数"打不通"的根因。**
* 但这**不等于"整块硬件都不可用"**——Android 自己能用 TLMM/PCIe，是因为它走了 Qualcomm 的
  **受控通道**（`tlmm-vm-mem-access` + 白名单，见 §5.5）。主线缺的正是这套通道，而不是硬件被物理拆掉。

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
| 显示（面板点亮） | ✅ | **cmd-mode+DSC 全屏正常显示**（TE 触发 + 2:2:1 + slice_height=50），真机目视确认整屏纯色轮换无噪点；详见 §5.1 |
| 音频（扬声器/耳机） | ⛔ | ADSP 音频 PD 由厂商用户态 `audioadsprpcd` 经 FastRPC 拉起，主线没有 |
| Wi‑Fi（WCN6855，PCIe） | ⛔ | PCIe 寄存器区对本 VM 无 stage‑2 映射，一使能即 SError 复位（§5.3） |
| 蓝牙（WCN6855，UART） | ⛔ | geni_serial 无 serdev + BT 脚在 TLMM 白名单外（§5.4/§5.5） |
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

### 5.1 显示面板（★ 2026-12-05 已完全打通，真机全屏验证）
* 面板 `xiaomi,l1-38-0c-0a`：**cmd‑mode**，1440×3200，10bit，DSC（slice 720×50、slice-per-pkt=2、bpc=10/bpp=8）。
* **状态：✅ 全屏正常显示**（用户目视确认：整屏纯色依次轮换、持续循环、无噪点）。**这是整个移植最难的一块，已攻克。**
* **成功配方（缺一不可）**：
  1. **MDP 流触发源 = TE**（`thor,mdp-trigger=2`）：之前误以为面板 TE 在 TLMM 拿不到便设了 `TRIGGER_NONE`，
     导致嵌入式 DPU→DSI 流**根本不触发**（这是"一直蓝屏"的主因）。其实 TE 是以 DSI TE 包回来的、能收到。
  2. **DSC 拓扑 = 2:2:1**（`num_dsc=2 / num_lm=2`，`dpu_encoder.c get_topology`）：单 DSC 只能压半幅 1440。
  3. **slice_height = 50**（不是 25）：最后一块拼图；用 25 只出半屏/2 屏。
  4. slice-per-pkt=2、bpc=10/bpp=8、DSC_MODE=0x13、`thor,no-from-fb`（嵌入式通路）。
  5. 用户态最小 DRM 客户端 `scripts/drmtest.c`（dumb buffer+SETCRTC+page-flip）提交帧；init 的 `dloop` 可后台常驻。
* 曾因面板 DTB 缺 OF‑graph 端口连线导致 `dsi_bind -19`（`scripts/ZR3_panel_dtb.sh` 修复）。
* **产物**：`thor-sh50b.img`/`thor-demo.img`（E4 包，显示 demo）、`thor-unified.img`（E5 带全固件，GPU+ADSP+显示均工作）。
  配方：`Image-thor-r10dsc2`(2:2:1 内核) + `thor-panel-mt2-dm0x13-sh50.dtb` + drmtest。
* **统一交付：✅ 已解决（2026-12-06）**。电池 -104 的根因是——我重编时把音频/BT（QCOM_APR/QCOM_FASTRPC/SND_SOC_QDSP6*/WSA883X/SoundWire 等）错编成**内建(=y)**，
  开机 probe 失败干扰 ADSP 的 PMIC-RTR 电池通道；614bn2 原镜像里它们是**模块(=m，不加载→不干扰)**。
  解法：用 `scripts/extract-ikconfig Image-thor-614bn2` 提取 614bn2 的 config（`patches/config-614bn2-working.txt`）
  作基础（其显示驱动本就内建），音频/BT 保持 =m，再用当前树（带显示补丁）重编 → `Image-thor-r15unified`。
  实测 **`thor-full.img`：电池 100 + GPU + ADSP + RTC + USB + 全屏 cmd-mode DSC 显示，真机全部正常**。
  详细见 `out/PLAN-taskA-display.md` §19。

**★★ 统一交付：`out/boot/thor-full-bt-touch.img`（2026-12-06 晚，真机验证）★★**
- 配方 = `patches/config-614bn2-working.txt`（保留显示/ADSP/USB 已验证配置）+ `QCOM_GPI_DMA=y` + `TOUCHSCREEN_FTS5=y`，
  并把 `BT/BT_HCIUART/BT_QCA` 改为内建 `=y`（实测**不影响电池**，仍 100）。
- 内核：`out/boot/Image-thor-r22-btin`；DTB：`scripts/ZR20_final.sh` 生成（BT + FTM5 + 已验证面板 `mt2/dm0x13/sh50`）。
- 真机同镜像一次启动内全部通过：
  `Bluetooth: hci0: QCA setup on UART is completed` → `hci0 LE passive scan ... scan result=found reports=272`；
  `fts5 spi0.0: HW ID read 1/2/3 ... 36 40` → `Thor HW ID 36 40 and scan echo verified, IRQ 195`；
  电池 100（启动后复测仍 100）、`card1-DSI-1` 显示在。
- 用 `scripts/build_delivery.sh` 一键复现；产物即 `out/boot/thor-full-bt-touch.img`
  （SHA-256 `a40855b4e6aa5009bb334e9dff32a8fefc82f2d3c96bfb2984eb6b810090e422`，已用 `verify_delivery.ps1` 六项全 PASS）。
- 最初那份人工验证过的二进制另存为 `out/boot/thor-full-bt-touch-verified.img`
  （SHA-256 `71B39E55BD1A25CDFB73D78DB674BA1E629C8B8BC0338BCDCAB96E91BD419D3F`）作为对照。
- 回退镜像：`out/boot/thor-full.img`（仅显示/ADSP，无触摸/蓝牙），SHA-256 `E3C3A1DBDBACD0895A344B1540B7BB4B1D1742084A12BB3D15767A67B06CDC58`，保持不动。
- **稳定性**：`scripts/soak_delivery.ps1` 空载 8 分钟，`uptime` 单调增长 8.6 s → 463 s（无重启），
  每次采样电池均 100，结束再跑一次蓝牙扫描仍 `found`。

### 5.1b 持久化冷启动（A/B 槽位，2026-12-06 晚，真机验证）
目标：不再需要每次开机连电脑 `fastboot boot`。

做法：
1. 用 `scripts/repack_boot_v4.py` 把交付镜像重新封装成**与原厂 boot.img 完全一致的头部参数**：
   `header_version=4`、`header_size=1584`、`os_version=0x200001a9`（Android 16.0.0 / patch 2026-09）、page 4096。
   （`scripts/bootimg_pack.py` 同时支持 `--header-size`。）
   内核段仍是自带 DTB/initramfs 的 stage0 loader（偏移 56 处有合法 `ARMd` 魔数）。
2. 备份原厂 `boot_b` / `dtbo_b`（`backup2/`，各 192 MB / 24 MB），只把镜像刷进**闲置槽 `boot_b`**，
   `boot_a` 原厂系统保持不动；`fastboot set_active b` 后**拔线冷启动**。

真机结果（2026-12-06 20:05）：
```
fastboot flash boot_b out/boot/thor-coldboot.img   OKAY
fastboot set_active b                              OKAY  (current-slot: b)
fastboot reboot                                    -> COM5 出现
Linux version 6.14.0 ... #76                      <- 冷启动进主线，无需电脑
电池 100 / card1-DSI-1 / fts5 "Thor HW ID 36 40" / "QCA setup on UART is completed"
再次 sysrq-b 重启 -> 仍是 6.14（持久生效）
```
回退原厂：关机后 **音量下 + 电源** 进 fastboot，执行 `fastboot set_active a` + `fastboot reboot`；
必要时 `fastboot flash boot_b backup2/boot_b.img` 还原备份。

**第 3 步（userdata 内 rootfs.ext4）未实施，原因**：Android userdata 是 FBE/元数据加密的，
initramfs 里没有 TEE 解密钥，裸挂载只能看到密文；而且当前槽位已是主线，无法再从 Android 侧写入镜像文件。
可选替代：① 在 boot_b 分区镜像之后的空闲空间放一个小 ext4 持久区；② 先在 Android 槽 a 下预置
`/data/linux/rootfs.ext4`，再切回主线并接入 keyctl/fscrypt（需要厂商 keymaster 支持），
③ 保持 rootfs 在 initramfs（当前方案，重启即恢复初始状态）。

### 5.2 音频
* **2026-12-06 晚：FastRPC/audio PD 已打通（决定性突破）**
  - 用 `quic/fastrpc` 交叉编译的开源 `adsprpcd`（`scripts/build_fastrpc_root.sh`）替代厂商 `audioadsprpcd`；
    `fastrpc.ko` 延迟加载后 `/dev/fastrpc-adsp` 正常出现，`adsprpcd audiopd adsp` 常驻。
  - 需要给 fastrpc 节点加 `qcom,vmids = <0x16 0x25>`（LPASS/ADSP_HEAP），否则 audio PD 的 3MB remote heap
    不会交给 DSP；见 `scripts/ZR32_audio.sh`。
  - 实测：`q6apm`/`q6prm` 不再打印 `CMD timeout`，`q6prm` 的
    `...gpr:service@2:clock-controller` 已绑定 ⇒ **ADSP 的 `msm/adsp/audio_pd` 真的起来了**。
* **声卡已实例化**：`&sound { compatible="qcom,sm8450-sndcard"; model="Xiaomi-12S-Ultra"; }` +
  WCD9385（SoundWire）+ 2×CS35L41（I2C/TDM）+ 自写 AudioReach topology
  `qcom/sm8450/Xiaomi-12S-Ultra-tplg.bin`；`/proc/asound/cards` 显示
  `0 [Xiaomi12SUltra]: sm8450 - Xiaomi-12S-Ultra`，PCM `MultiMedia1..4` 均出现。
* **剩余问题**：`tinyplay` 已能越过 `PREPARE`（打开 `TERTIARY_TDM_RX_0 Audio Mixer MultiMedia1/2`、
  `RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia1/2` 后），但播放 15360 字节后
  `cannot read/write stream data: Input/output error`；日志显示
  `cs35l41 0-0042: Enable(1) failed: -110`、`PRE_PMU: SpkrRight Main AMP event failed: -110`。
  q6apm-dai `graph_prepare ret=0`，但 `q6apm-lpass-dais` 只准备了 `RX_CODEC_DMA_RX_0`，
  没有 `TERTIARY_TDM_RX_0` ⇒ speaker TDM BE 尚未进入 DPCM 路径，CS35L41 在 TDM bit clock
  起来前做 DAPM power-up 导致 PUP_DONE 超时。详见 `out/STATUS-2026-12-07.md`。
* 旧结论“ADSP 音频服务全程 CMD timeout，需要厂商 audioadsprpcd”已被推翻：开源 `adsprpcd audiopd`
  + `qcom,vmids` 即可拉起 audio PD，q6apm/q6prm 不再超时。

### 5.3 Wi‑Fi（PCIe）
* **2026-12-06 晚重新定性：Wi‑Fi 芯片 WCN6855 挂在 PCIe0，不是 PCIe1。**
  vendor DT 的 `qcom,pcie@1c00000/pcie0_rp/cnss_pci` 才是 WCN6855；`pcie1_rp/ispv3_pci` 是相机 ISP。
  此前用 `pcie1` 做的“PHY+控制器同时 → SError”实验**不能**用来判断 PCIe0；PCIe0 A0/B 真机结果见本节末尾。
* 6.14 的 `pcie-qcom` 完整支持 `qcom,pcie-sm8450-pcie0`（`cfg_1_9_0`，含 BDF→SID 表、SM8450 reset delay），
  控制器无需补丁。DTS 继承主线 `pcie0` 的 `perst-gpios=<&tlmm 94>`、`wake-gpios=<&tlmm 96>`、
  `iommu-map` SID `0x1c00/0x1c01`、`power-domains=<&gcc PCIE_0_GDSC>`。
* **SM8475 的 PCIe0 QMP PHY 与 SM8450 初始化序列不同**：6.14 缺上游
  `f8b4493d5e7e`（V5 offsets 增加 `pcs_lane1=0x1400`）和 `9e953732c3ed`
  （新增 `sm8475_qmp_gen3x1_pciephy_cfg` / `pciephy_v6_regs_layout`）。
  补丁已下载到 `patches/phy-qmp-pcie-sm8475-01-pcs-lane1.patch`、`-02-support.patch`，
  本地 dry-run 通过；B 实验内核 `out/boot/Image-thor-wifi-b` 已用这两个补丁编好。
* 供电映射：`pcie0_phy vdda-phy-supply=<&pm8350_l5>`（0.88V）、
  `vdda-pll-supply=<&pm8350c_l10>`（1.2V）；`pcie0 vdda-supply=<&pm8350_l5>`。
* 实验顺序（脚本 `scripts/ZR31_wifi.sh`）：
  - **A0**：只开 `pcie0_phy`，删除 `assigned-clocks`/`assigned-clock-rates`（避免 GCC PCIe RCHNG 寄存器）；
  - **A**：只开 `pcie0_phy`；
  - **B**：PHY + 控制器 + SM8475 PHY 补丁；
  - **B-min**：B 去掉 perst/pinctrl（TLMM 不可用时）。
  镜像：`out/boot/thor-wifi-a0.img` / `thor-wifi-a.img` / `thor-wifi-b.img` / `thor-wifi-bmin.img`。
* **2026-12-06 晚真机结果（重要）**：
  - **A0 通过**：`1c06000.phy` 绑定 `qcom-qmp-pcie-phy`；`clk_summary` 显示
    `pcie_0_pipe_clk`(125MHz) → `gcc_pcie_0_pipe_clk_src` → `gcc_pcie_0_pipe_clk` 完整父子链，
    uptime 从 10s 到 331s 单调无复位。⇒ **PCIe0 PHY 的 MMIO/GCC 路径对 vmid3 可用**。
  - **B 控制器也通过**：`1c00000.pcie` 绑定 `qcom-pcie`，打印 host bridge/ranges/iATU/root port
    `0000:00:00.0`，整机无 SError。⇒ 之前“PCIe 寄存器被 Gunyah 保护”是 **PCIe1 错误实验导致的误判**。
  - 但 **WCN6855 endpoint 未出现**（`/sys/bus/pci/devices` 只有 `0000:00:00.0`，无 `0000:01:00.0`），
    说明 PCIe link 未训练成功；下一步需要先给 WCN6855 PMU/rail 上电（`qcom,wcn6855-pmu`
    + pmr735a s2/l7 + `pwrseq-qcom-wcn.ko`），或检查 `perst`/`wlan_en` 时序。

### 5.4 蓝牙 / 触摸（2026-12-06 ★TLMM 已打通，"不可实现"结论已推翻★）
资源（vendor live-DT）：
* **BT（WCN6856 / QCA6490）**：`qcom,qca6490`；**BT UART = `uart20: serial@894000`**（geni serial，主线已有该节点，pinctrl `qup_uart20_default`）；bt-en=TLMM **GPIO81**(output-low 默认关)、wl-reset=80、sw-ctrl=82、xo-clk=204；多条 PMIC 稳压器(bt-vdd-aon/dig/io/rfa*)。WiFi 走 **PCIe0**（另论）。引入 BT 路径（GPIO 已可通过 TLMM 控制）：使能 uart20(tty)+ 其 pinctrl(TLMM mux TX/RX) + 上 BT LDO + 拉高 GPIO81(BT_EN)/配置 82/204 + 载固件 + 走 `hci_uart` tty 行规程(`btattach -P qca`)或 serdev+`hci_qca`（注：`qcom_geni_serial` 无 serdev，需走 tty 行规程或给驱动加 serdev）。
  - **2026-12-06 实测**：加 `aliases{serial1=&uart20}` 后 **`/dev/ttyHS1` 起来了**；GPIO76-79=func1(qup20 mux)、GPIO80/81=out high(hog)。但 tty 行规程附着 `HCIUARTSETPROTO`(H4 与 QCA) 均 "Protocol not supported"，且 `hci_qca` 是 **serdev-only**（QCA 无 tty proto）。⇒ **BT 必须 serdev**；`qcom_geni_serial`(1883行/重DMA) 需加 serdev host 支持（内核驱动开发级），再加 serdev qca 子节点 + pmr735a(aon) 供电 + 固件。
  - **阶段状态**：BT UART/引脚/GPIO 使能就绪；剩余 serdev 补丁 + pmr735a 供电 + 固件。触摸剩余 ST-FTS SPI 驱动+固件。二者均属"内核驱动开发"。
* **触摸（STMicro FingerTipS，SPI4）**：`spi@990000/fts@0`（geni-SPI）；SPI 线=GPIO16/17/18/19（function "qup4"）、irq=GPIO21、reset=GPIO20；vdd=pm8350c_l2(1.8V)、avdd=pm8350c_l9(3.3V)。

**★ 2026-12-06 实测突破（推翻此前"受 TLMM 白名单限制不可实现"的结论）：**
- TLMM 基址 **0xf100000**（size 0x300000），**stage-2 已映射、可读写**（`peek 0xf114000`(GPIO20)/`0xf115000`(GPIO21)/`0xf110000`(GPIO16) 均 val=1 不崩）。`/proc/iomem` 无 TLMM ≠ 不可访问。
- 之前标准 tlmm probe 崩 = ①compatible 用了 `qcom,sm8475-tlmm` 而主线只有 `qcom,sm8450-tlmm` 驱动（不 bind）；②缺 `gpio-reserved-ranges`（枚举误触 TZ/指纹锁定脚）。
- 修法（`scripts/ZR17_touch_tlmm.sh`）：tlmm `compatible="qcom,sm8450-tlmm"` + `gpio-reserved-ranges=<0 4>,<28 4>,<36 4>`；保留 spi4 `pinctrl-0`（qup_spi4_data_clk/cs → 把 GPIO16-19 mux 成 qup4）；pm8350c_l2/l9 `regulator-boot-on;always-on`。
- 实测（`Image-thor-r17dma`+`thor-touch-tlmm.dtb`）：**`sm8450-tlmm` 绑定 `f100000.pinctrl` ✓、`spi0.0` 枚举 ✓、gpiochip 注册 ✓、触摸 LDO 上电 ✓、SPI 传输 RX 不再恒 0（总线活了）✓**。
- ⇒ **TLMM/引脚/供电/SPI 总线全部打通，触摸不再是架构阻断**；余下是"复位 GPIO20 时序 + ST-FTS SPI 协议/驱动"常规驱动工作。BT 同理（GPIO80/81/82/204 现可控 + serdev + LDO）。
- 完整推导见 `out/PLAN-bt-touch.md §6`。

**2026-12-06：BT 完整打通（固件下载 + hci0 UP + LE 扫描 found）。**
- 芯片 ROM `0x201`，旧 patch 的头为 `0x200`。实测旧文件下载 `-104`，换匹配文件后下载通过。没有抓到失败段号或原始 HCI status，不能从 errno 单独反推 `0x13`；启动早期的 `-84` 也可出现在最终成功的日志中。
- 正确做法（上游 WCN6855 命名，`linux-firmware`）：
  * `qca/hpbtfw21.tlv`（rom_build=0x201，patch 0x3a98）
  * `qca/hpnv21g.bin`（soc_id 带 GlobalFoundries 位时驱动自动选 `g` 变体；普通版为 `hpnv21.bin`）
  放到 initramfs `/lib/firmware/qca/`；省略 `firmware-name` 后驱动按 ROM 和 SoC 选名。

**★ 2026-12-06 晚：BT 真机扫描通过（LE 被动扫描 5 s → 290 条广播报告）★**
- **`max-speed` 必须给 3000000**。实测 `max-speed=<115200>` 时：`Bluetooth: hci0: command 0xfc00 tx timeout`
  → `QCA Failed to send TLV segment (-110)`，ROM 不 ack 第一个 EDL 段。
- `thor-r21-gpi3.img` 真机日志（614bn2 config，BT=m + 模块按序 `btload` 加载）：
  `QCA Downloading qca/hpbtfw21.tlv` → `hpnv21g.bin` → `QCA setup on UART is completed`
  → `hci0 LE passive scan: mode=extended window_ms=5000` → **`scan result=found reports=290`** → `hcitest result=found`。
  同一镜像 `fts5` 也验证通过（见下）、电池 100、`card1-DSI-1` 在。
- 扫描工具 `scripts/hcitest.c`（新版）：先 5 s LE 被动扫描，LE 不受支持或 0 报告时再跑 5.12 s 标准 BR/EDR inquiry；
  `--le-only` / `--inquiry` 可指定。只输出模式/报告数量，不记录地址或设备名；退出码 0 发现 / 2 空 / 3 超时 / 1 错误，并有硬超时防止卡死控制台。
- 加载器 `scripts/load_bt_modules.c` + `scripts/prepare_bt_modules.sh`：按 build-time 依赖顺序加载，保证 614bn2 的“音频/BT 全 =m、开机不 probe ADSP”不被破坏。
- DT 另需 `local-bd-address`（本机无 persist BT MAC）；否则 hci0 带 `HCI_UNCONFIGURED`，`HCIDEVUP` 直接 `-EOPNOTSUPP`。
- 真机实测（`thor-btser16.img`，脚本 `ZR19_bt_serdev.sh` + `hcitest.c`）：
  `QCA Downloading qca/hpbtfw21.tlv` → `qca/hpnv21g.bin` → **`QCA setup on UART is completed`**；
  自写 `hcitest`：`hci0 up`、`name=hci0 bdaddr=01:00:00:00:00:02 flags=0x5`（含 HCI_UP；不代表扫描成功）。
  ⇒ **蓝牙控制器固件下载、NVM、HCI 初始化全部成功，hci0 可正常打开**。
- 慢速和高速需要分别验收。固件加载成功、控制器 UP、真实扫描收到报告是三个不同的里程碑。

**★ 触摸（FTM5）2026-12-06：真机探测通过（HW ID 36 40 + 扫描回显，input0/IRQ 已注册）★**
- 驱动：`patches/fts5.c`（Kconfig `TOUCHSCREEN_FTS5`）。协议依据 MiCode `Xiaomi_Kernel_OpenSource@fa4513e` 的 `fts_spi`（`fts.c`、`fts_lib/ftsHardware.h`、`ftsCore.c`），thor 原厂 FTB `st_fts_l1.ftb` 的 target 字节即 **`36 40`**（FW 0x31/SVN 0x5165）。
- 读 ID 用 **`FB 20 00 00 00 00 00 00`**（8 字节单次全双工，数据在 RX[6:8]）；`0x87` 在该固件上是 **FIFO 读**，只作诊断，不能当 ID 寄存器。
- 上电：reset 逻辑高（`GPIO_ACTIVE_LOW`，物理低）→ vdd 1.8 V → 2 ms → avdd 3.3 V → 10 ms → 释放复位 → 40 ms 后读 ID；连续三次一致才继续，再硬复位等 `0x03` ready、发 `A0 00 01` 并等 `43 01 A0 00 01` 回显，全部通过才注册 input/IRQ。失败即 `-ENODEV`，不会注册出假设备。
- DT（`scripts/ZR20_final.sh`）：`spi4` 用原生 CS0（`qup_spi4_data_clk` 已把 GPIO16–19 全 mux 到 QUP4，**不能再加 `cs-gpios`**）、Mode 0、1 MHz、保留继承的 GPI `tx/rx`；`reset-gpios=<&tlmm 20 GPIO_ACTIVE_LOW>`、`interrupt-parent=<&tlmm>`、`interrupts=<21 IRQ_TYPE_LEVEL_LOW>`；`vdd=<&pm8350c_l2>`、`avdd=<&pm8350c_l9>`。
- **★ 关键内核 bug（已修，`patches/geni-spi-gpi-message-status.patch`）**：6.14 `spi_gsi_callback_result()` 在 DMA 成功时把 `msg->status` 置 0。而 `spi_transfer_one_message()` 用 `msg->status != -EINPROGRESS` 判断消息是否提前结束——于是每条消息在第一个 transfer 后就被判定结束，`actual_length` 停留在 0，驱动看到 `-EIO`，尽管 SPI 统计 `transfers=5, errors=0, bytes_rx=40`（数据其实传了）。改成成功时**保持 `-EINPROGRESS`**、仅在 DMA 错误/残字节时置 `-EIO`。
- **真机实测（`thor-r21-gpi.img`）**：
  `HW ID read 1/2/3 (fb@20000000): 36 40`（三次一致）→ `87@0` 诊断仅回 FIFO 残字节 → `input: ST FTM5 Thor touchscreen as .../input/input0` → `Thor HW ID 36 40 and scan echo verified, IRQ 195`。
  `/proc/interrupts`：`195: ... msmgpio 21 Level spi0.0`；SPI 统计 `transfers=11 errors=0 bytes_rx=93`；同镜像 `card1-DSI-1` 显示在、电池 100。
- **★ 报点闭环（人工点按，真机）★**：`/proc/interrupts` 的 `195:` 由 0 涨到 1060+；`/dev/input/event0` 实测：
  ```
  ABS code=47 value=0        (ABS_MT_SLOT)
  ABS code=57 value=13       (ABS_MT_TRACKING_ID)
  ABS code=53 value=736      (ABS_MT_POSITION_X)
  ABS code=54 value=2233     (ABS_MT_POSITION_Y)
  BTN_TOUCH value=1
  ABS code=0 value=736 / ABS code=1 value=2233   (单点兼容轴)
  ABS code=57 value=-1       (抬起)
  summary: syn_frames=2 mt_pos=2 tracking_ids=2
  ```
  划动时连续多次 `SYN_REPORT`（`summary: syn_frames=5 mt_pos=7`），坐标随手指连续变化。
  原始 SPI 事件帧（驱动内部）：
  `evt 13 01 cd 19 43 49 00 00` → 按下 slot0 x=660 y=1875；
  `evt 13 11 63 29 9b 4b 00 01` → 第二指 slot1 x=1059 y=1935；`evt 23 ..` 为移动。
- ⇒ **触摸从复位/供电、SPI 读、固件校验、扫描回显到 Type-B 多点报点，全链路真机验证通过**。

**触摸（FTM5）2026-12-06 傍晚历史状态（已被上面的结论取代）**
- 曾误以为读 ID 是 `0x87`+32bit 地址；实际该固件 `0x87` 是 FIFO 读。真正 ID 命令是 `FB 20 00 00 00 00 00 00`。
- 曾以为是 geni SPI FIFO/DMA 模式问题；真正的根因是 `spi_gsi_callback_result()` 破坏 `msg->status`（见上）。
- 构建前提：`CONFIG_QCOM_GPI_DMA=y`，且 `DRM_DISPLAY_HELPER/DSC_HELPER=y`（panel Kconfig 已 `select`，否则内建 panel 链接 `drm_dsc_pps_payload_pack` 未定义）。


### 5.5 Gunyah 资源模型 —— guest 能否"申请设备 MMIO"（C/D 结论，2026-12-05 通读源码与真机验证）

**A. 上游代码现状**
* Linus 主线（torvalds/linux）master 与 v6.14 **没有** `drivers/virt/gunyah/`（HTTP 404）。
* Android Common Kernel（`kernel/common`，实测 commit `4db95aa` / android15‑6.6）**有完整实现**：
  `drivers/virt/gunyah/{rsc_mgr,rsc_mgr_rpc,gunyah_qcom,vm_mgr,gunyah_vcpu}.c`。已通读其 RPC 层。
* 本机 6.14 的 `qcom_scm.c` 不含 gunyah watchdog（需 backport）。

**B. guest 能向 RM 发什么请求（已通读 `rsc_mgr_rpc.c` 的全部消息 ID）**
RM RPC 只有三类：
* 内存：`MEM_LEND / MEM_SHARE / MEM_RECLAIM / MEM_APPEND`（把 RAM 借给别的 VM / 收回）；
* VM 生命周期：`VM_ALLOC_VMID / DEALLOC_VMID / START / STOP / RESET / CONFIG_IMAGE / INIT /
  SET_BOOT_CONTEXT / SET_FIRMWARE_MEM / SET_DEMAND_PAGING / SET_ADDRESS_LAYOUT`；
* 枚举：`VM_GET_HYP_RESOURCES`（返回某 vmid **已经获得**的资源列表，每项含 type/capid/virq/base/size）、`GET_VMID`。

⇒ **没有任何"申请一段设备 MMIO（TLMM/PCIe）"的 RPC。** RM 只做内存出借 + 管理"它自己启动的
VM"；设备寄存器区的可见性由 hypervisor 的 **stage‑2 静态配置**决定，客机无法在运行时"要到"。

**C. 那 Android 怎么用 TLMM？—— `tlmm-vm-mem-access` 受控通道（关键）**
Android live‑DT 里有 `tlmm-vm-mem-access` + `vm-tlmm-irq` + 一个**专用 pinctrl 驱动**（compatible
形如 `qcom,<soc>-vm-tlmm` / `qcom,<soc>-vm-pinctrl`）。参考 kera-vm.dtsi：
```
vm_tlmm_irq: vm-tlmm-irq@0 { compatible = "qcom,tlmm-vm-irq"; interrupt-controller; };
tlmm: pinctrl@f000000 { compatible = "qcom,kera-vm-tlmm"; reg = <0x0F000000 0x1000000>;
                        interrupts-extended = <&vm_tlmm_irq 1 ...>; gpios = <...白名单...>; };
tlmm-vm-mem-access { compatible = "qcom,tlmm-vm-mem-access"; tlmm-vm-gpio-list = <...>; };
```
即：**Gunyah VM 里访问 TLMM 必须走这套"按需映射 + GPIO 白名单"的专用驱动**；裸区间被 stage‑2
保护，用标准 `pinctrl-msm`（`qcom,sm8450/8475-tlmm`）去 probe 会踩到受保护页 → SError。
**thor 的白名单（读数自 vendor live‑DT）只有 14 个 GPIO：**
`0x16d 0x16e 0x16f 0x170 0x12d 0x131 0x183 0x184 0x13d 0x13e 0x13f 0x140 0x141 0x142`
（= 365,366,367,368,301,305,387,388,317,318,319,320,321,322）。BT 的 80/81/82/204、面板 64/74/75、
触摸 20/21 **都不在其中** ⇒ 这些脚不归本客机直接管。

**D. 本次真机交叉验证**
* `fastboot boot` 后 `/proc/device-tree` 根节点**没有 `hypervisor` 节点**（XBL 未给我们的 DTB 注入
  overlay），但内核确实跑在 vmid3；`/hypervisor` 只在 Android 的 live‑DT 里。
* `/dev/mem` `peek` 0x0f000000 / 0x0f001000 / 0x0f100000 / 0x0f140000 **均可读**（说明有零星页被映射），
  但历史上"把标准 tlmm 打开"的 3 次实验都 **~34s SError 复位** —— 与"只映射白名单页、其余受保护"一致。
* 直接 `peek 0x1c00000`（PCIe0 PARF）→ **瞬时复位**。

**E. 结论 / 出路**
1. 设备 MMIO **不能靠 RM RPC 运行时申请**；TLMM 这类资源需走 Qualcomm 的 `tlmm-vm-mem-access`
   通道 ⇒ 需要**移植该驱动（`*-vm-tlmm` + `vm-tlmm-irq`）并配白名单**。上游目前**没有**此驱动；
   主线 `pinctrl-sm8475`（Esteban Urrutia 2026‑07/08 series）只是普通 SM8475 pinctrl，解决不了 stage‑2。
2. PCIe 需先补齐电源域（GDSC/clk/regulator）并确认映射，当前一碰即挂。
3. **显示（Task A）与 Gunyah 无关**：DPU/DSI 是已分配给本 VM 的块（DSI 测试图案正常），卡点是主线缺
   "cmd‑mode 下 DSC 压缩帧落 DRAM、DSI 再从该缓冲取"的软件路径（CWB/writeback），见 §5.1。

### 5.6 实测资源可用性表（经验白名单）

| 资源 | 我们的 mainline 上 | 现象 |
|---|---|---|
| UFS（ufshc/phy） | ✅ 可用 | 正常 |
| USB（dwc3/qmp phy/eUSB2 repeater） | ✅ 可用 | 正常 |
| 显示控制器 DPU / DSI / GPU / GPUCC / Adreno SMMU | ✅ 可用 | DPU rev 0x80050000、GPU 绑定、DSI 测试图案正常 |
| PMIC（SPMI arb / RPMH / regulators / ADC / RTC） | ✅ 可用 | 正常 |
| tsens / 互连 NoC / cpufreq EPSS / IPCC | ✅ 可用 | 正常 |
| ADSP 根固件（PAS 加载） | ✅ 可用 | `adsp is now up` |
| **TLMM（`pinctrl@f100000` / `@f000000`）** | ❌（裸访问） | 标准 pinctrl probe → ~34s **SError 复位**；需 `tlmm-vm-mem-access` 受控通道（§5.5），本 VM 白名单仅 14 个 GPIO |
| **PCIe1 控制器 + PHY** | ❌ | 同时使能即 **SError**；直接 `peek 0x1c00000` 即**瞬时复位** |
| ADSP 的 APM/FastRPC/servreg 等高层服务 | ❌ | GPR/APM 命令 timeout（ADSP 侧服务未运行，需厂商用户态 PD 启动器） |

> 结论：可用的是"已被 stage‑2 映射给本 VM"的块；不可用分两类：① **寄存器区没有 stage‑2 映射**
> （TLMM 裸区间 / PCIe，需受控通道或补齐电源域）；② **依赖 ADSP 内部 PD 的软件服务**（需厂商用户态）。
> 二者机制不同，不要混为一谈。显示属第 ③ 类：硬件块本身可用，缺的是主线软件路径（DPU DSC→DRAM）。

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

1. **TLMM（pinctrl@f100000）其实是可用的**（§5.4 已推翻旧结论）。早期 “一 probe 就 SError” 的真因是
   ① compatible 写成 `qcom,sm8475-tlmm`（主线只有 `qcom,sm8450-tlmm`）；② 没给 `gpio-reserved-ranges`，
   枚举到 TZ/指纹锁定的脚就炸。正确写法：`compatible="qcom,sm8450-tlmm"` +
   `gpio-reserved-ranges = <0 4>, <28 4>, <36 4>`。
2. **在保留内存上 `ioremap` 失败**，要用 `memremap`（ramcon 已处理）。
3. **`drm.debug` + ramcon 会弄死系统**（init 卡死、adb/fastboot 掉线），不要一起用。
4. **同名面板驱动会 `already registered`**，每个变体必须唯一 `.name` + 唯一 compatible，Makefile 只留需要的。
5. **geni UART 需要 `serialN` alias** 才能取到 line 号（否则 `Invalid line -19`）。
6. **GPU 是 msm DRM 的 component，主设备是 mdss**：只开 gpu/gmu 会永久 defer，必须同时开
   `&mdss &mdss_mdp &dispcc`（不需要 DSI/面板）。GPU 固件要放在**扁平** `/lib/firmware/qcom/`。
7. **`fastboot boot` 支持 70~80 MB 镜像**（固件打进 initramfs 可行）。
8. **电池读数为 `-104/-11`**：多半是 ADSP glink 端点还没就绪或 `service_up` 为假；本移植已绕过，
   若换了内核版本记得确认补丁还在。
9. **必须 `export ARCH=arm64` 后再跑 `make olddefconfig`**：否则会按宿主 x86 裁掉 ARM 选项，
   内核从 50 MB 缩到 25 MB 且完全起不来（本轮踩过一次，表现为 `fastboot boot` 后既无串口也无 adb）。
10. **geni-spi 的 GPI DMA 完成回调不能把 `msg->status` 置 0**：SPI 核心把它当“消息提前结束”，
    `actual_length` 恒 0。用 `patches/geni-spi-gpi-message-status.patch`。
11. **WCN6855 蓝牙**：ROM 0x201 必须配 `qca/hpbtfw21.tlv` + `qca/hpnv21g.bin`，且 `max-speed`
    必须是 3000000；115200 会在第一个 EDL 段 `0xfc00 tx timeout`。
12. **触摸 ID**：`FB 20 00 00 00 00 00 00`，返回 `36 40`；`0x87` 是 FIFO 读，不要拿它当 ID 寄存器。

---

## 9. 复现最短路径

```bash
# 0) 前提：/var/tmp/kbuild 是带显示补丁的 v6.14 树；固件已拉到 firmware/ 下
# 1) 一键复现「显示 + 电池 + GPU + ADSP + 蓝牙 + 触摸」交付镜像
bash scripts/build_delivery.sh
#    -> out/boot/Image-thor-delivery, out/thor-delivery.dtb, out/boot/thor-full-bt-touch.img

# 2) 自动验收（会临时 RAM 引导一次，不动任何分区）
pwsh -NoProfile -File scripts/verify_delivery.ps1 -Image out/boot/thor-full-bt-touch.img
#    检查：Linux 6.14 / 电池 100 / card1-DSI-1 / "Thor HW ID 36 40" /
#          "QCA setup on UART is completed" / "scan result=found"

# 3) 手工引导（同样只走内存，不写分区）
adb -s REDACTED reboot bootloader
fastboot -s REDACTED boot out/boot/thor-full-bt-touch.img
```

旧显示专用交付仍可用：`scripts/ZGK_mkdeliv.sh` + `E5_build_adsp.sh`（产物 `thor-full.img`）。

---

## 10. 免责与风险

* 所有操作通过 `fastboot boot` 仅在内存中运行，**不改写任何分区**，重启即恢复 Android。
* 但**使能 PCIe/TLMM 等被 Gunyah 保护的资源会导致整机复位**（属预期内的失败，不会砖机，
  因为不动分区）。仍建议了解风险后再操作。
* 本项目为个人逆向/移植研究记录，与小米、Qualcomm 无关。

---

*最后更新：2026-12-05。详细推导见 `out/STATUS-2026-*.md`。*
