# PLAN：BT / 触摸（2026-12-06 可行性复核与结论）

## 0. 一句话结论
两者都卡在 **Gunyah TLMM 白名单硬约束**：
- **BT 不可实现**（bt-en=TLMM GPIO81 等控制脚不在白名单，客机无法拉高/复位/供时钟；WiFi 的 PCIe 也无 stage-2 映射）。
- **触摸标准驱动不可行**（reset=GPIO20、irq=GPIO21 不在白名单）；仅存一条"SPI 轮询、不依赖 reset/irq"的理论窄路，未证实、成功率低。

## 1. 白名单（vendor live-DT `tlmm-vm-mem-access`，out/vendor-live-dt.dts:30250）
`tlmm-vm-gpio-list = <0x16d 0x16e 0x16f 0x170 0x12d 0x131 0x183 0x184 0x13d 0x13e 0x13f 0x140 0x141 0x142>`
= GPIO **365,366,367,368,301,305,387,388,317,318,319,320,321,322**（共 14 个）。
其中 **不含** 触摸(BT)所需的 20/21/80/81/82/204。（stage-2 只映射这些页；标准 pinctrl 打开整块 TLMM 会踩保护页→SError，历史 3 次约 34s 复位。）

### 1.1 通道机制（2026-12-06 联网核对 Android VM DT + Gunyah 源码所得）
`tlmm-vm-mem-access` 不是普通 pinctrl，而是 **Gunyah 的 iomem 转发 vdevice**（参考 waipio/niobe VM DT）：
```
gpiomem0 { vdevice-type="iomem"; patch="/soc/tlmm-vm-mem-access";
           push-compatible="qcom,tlmm-vm-mem-access"; memory { qcom,label=<0x8>; qcom,mem-info-tag=<0x3>; allocate-base; }; };
vm_tlmm_irq: vm-tlmm-irq@0 { compatible="qcom,tlmm-vm-irq"; interrupt-controller; };
tlmm: pinctrl@f000000 { compatible="qcom,<soc>-vm-pinctrl"; reg=<0xF000000 0x1000000>;
                        interrupts-extended=<&vm_tlmm_irq 1 ...>; gpio-controller; gpios=/bits/16 <有效引脚…>; };
```
- **`gpiomem0` iomem vdevice 由 PVM(主 VM) 的 vm-config 创建**，向本客机转发一个 TLMM 寄存器窗口（label 0x8，地址 allocate-base 由 hypervisor 分配、运行时 "patch" 到 pinctrl 的 reg）。
- pinctrl 的 `gpios=/bits/16 <…>`（= `tlmm-vm-gpio-list`）= **窗口里被授予、可访问的引脚**；这些引脚之外的 TLMM 页 **没有转发/映射** ⇒ 访问即 SError（这正是"标准 pinctrl 打开整块 TLMM 必复位"的原因）。
- ⇒ **14 个引脚 = 本客机(vmid3) 被 PVM 授予的 GPIO**；触摸(16-21)、BT(80/81/82/204) 属于主 VM/其它 VM，**不授予本客机**。
- **这是 PVM/XBL 侧 Gunyah vm-config 决定的**，客机内核无法改变（不是"移植驱动就能扩白名单"）。移植该驱动最多只能操作那 14 个脚，对触摸/BT 无用。
- 结论不变且更确凿：**在本客机内 BT/触摸不可实现**。

## 2. BT（WCN6856 / QCA6490）
vendor 节点（out/vendor-live-dt.dts:2403 `bt_qca6490`）：
- `qcom,bt-reset-gpio = <&tlmm 81>`、`qcom,bt-sw-ctrl-gpio = <&tlmm 82>`、`qcom,wl-reset-gpio = <&tlmm 80>`、`qcom,xo-clk-gpio = <&tlmm 204>`。
- 稳压器：vdd-aon/asd/dig/io/rfa-0p8/rfa1/rfa2/rfacmn/ipa（PMIC，可访问）。
- 主线障碍叠加：`qcom_geni_serial` serdev 支持 + hci_qca（serdev）。
- **判定**：bt-en(GPIO81)/reset(81)/sw-ctrl(82)/xo-clk(204) 皆不可控 ⇒ 芯片无法上电/使能 ⇒ **BT 不可实现**。
  （即使把这些 GPIO 当"默认有效"赌一把，sw-ctrl/xo-clk 也需主动配置，几乎必败。）

## 3. 触摸（STMicro FingerTipS over SPI4）
vendor 节点（dt/device/thor-fdt.dts:13239 `fts@0`，父 `spi@990000` = `qcom,spi-geni`，status ok，qcom,rt）：
- `compatible="st,spi"`（实为 ST FingerTipS，固件 `st_fts_l1.ftb`）；`reg=<0>`；spi-max-frequency 12MHz。
- `interrupt-parent=<&tlmm>; interrupts=<21 0x2008>`；`fts,irq-gpio=<&tlmm 21>`；`fts,reset-gpio=<&tlmm 20>`。
- `vdd-supply=pm8350c_l2(1.8V)`、`avdd-supply=pm8350c_l9(3.3V)`（PMIC，可访问）。
- 主线：`spi-geni-qcom.c` 有；`stmfts.c` **仅 I2C**（本机是 SPI）；无 ST FTS SPI 驱动、无 vendor 源码参考。

**可行性分解（2026-12-06 实测更新）**：
| 要素 | 状态 |
|---|---|
| 供电 avdd/vdd（PMIC 稳压器）| ✅ 可通过 regulator 框架控制 |
| geni-SPI 控制器内存(0x990000) | ✅ **实测可读**：`peek 990000`→val=9、`+0x10`→0x72、`+0x100`→0（未复位）|
| **SPI 信号引脚** | ❌ **GPIO16/17/18/19**（`qupv3_se4_spi_active`, mux "qup4"）—— TLMM **非白名单** |
| reset GPIO20 | ❌ 不在白名单，不可控 |
| irq GPIO21 | ❌ 不在白名单，收不到中断 |
| 驱动 | ❌ 主线只有 I2C 版；SPI 版需从零写 |

⇒ **新的硬阻断：pinmux**。geni-SPI 控制器内存虽可访问，但要真正在线上发 SPI，必须把 GPIO16-19 mux 成 "qup4" —— 这步走 pinctrl-msm→TLMM，而这些脚不在白名单 ⇒ **无法 mux**（尝试访问其 TLMM 页会复位）。
唯一残余可能：**bootloader 是否已把这 4 脚预 mux 成 SPI4**（无法廉价验证：读其 TLMM 页会复位）。若已预 mux + 触摸 IC 冷启动已工作，则"控制器可达(已验证) + 预 mux 引脚 + 无 pinctrl 的 spidev 轮询"或可一试——但概率很低，且需较重的 geni-spi 上电(qupv3_id_0 GDSC/clk)+spidev 构建。

**唯一理论路径（低成功率）**：
1. 先安全验证 `spi@990000` 是否可访问（例：只读一个已知寄存器，失败即复位——需能接受一次复位）。
2. 若可达：写一个**轮询式** SPI 驱动，上电(regulator)→按 ST FTS SPI 协议读触摸数据寄存器（不复位、不用 irq）。
   前提：IC 冷启动能自行从内部 flash 载入固件且处于工作态（未证实）。
3. 若 IC 需 driver 主动下固件/复位才有响应 → 因 reset 不可控，此路彻底断。

## 3.5 A2 实测结果（2026-12-06，赌"预 mux"）
结论：**SPI 传输栈能起来，但触摸芯片无响应**。
- 建了 r16/r17 内核（`SPI_SPIDEV=y`、`SPI_QCOM_GENI=y`）+ 触摸 DTB（开 `spi4`、去 pinctrl、`spidev@0`、`pm8350c_l2/l9` always-on）。
- **geni-SPI 控制器 probe 成功**：`/dev/spidev0.0`、`/sys/bus/spi/devices/spi0.0` 出现。
- 用 `spitest` 做传输：
  - 无 DMA(PIO) 时 `xfer=-1 Connection timed out`（PIO 不通）；
  - **加 `QCOM_GPI_DMA=y` + 保留 dmas（DMA 模式）后 `xfer=32 ok` —— SPI 传输成功！**
  - **但 RX 恒为 `00`**（发 00/FF 都一样）→ **MISO 无数据，触摸 IC 不应答**。
- 解释：SPI 控制器/时钟/DMA/传输都 OK；但触摸要初始化需 **reset(GPIO20) 时序 + GPIO16-19 mux 成 qup4** —— 都在 TLMM 非白名单，客机做不到 ⇒ IC 无法上电初始化，MISO 恒低。
- ⇒ **触摸仍不可实现**（卡在 reset/pinmux 的 TLMM 白名单）。
- 副产品：主线在 Gunyah 客机上把 **geni-SPI(spi@990000)+spidev+DMA 跑通**了（不含 TLMM 引脚），可复用。

## 4. 结论与后续
**A2 已充分验证：SPI 栈虽通，但触摸/BT 都因关键引脚(reset/enable/irq/SPI-mux)在 TLMM 白名单外而不可实现。** 属架构性限制——需 hypervisor 侧给特权 VM 授权引脚，非客机内核可解。
- 建议接受此结论（B），把上述证据归档，转做别的（音频需厂商用户态 `audioadsprpcd`；或收尾整体交付）。
- 附：`spitest.c` + `ZR16*_dtb.sh`(触摸DTB) + `Image-thor-r17dma` 保留，供将来若获得授权引脚时复用。

## 6. ★★★ 突破（2026-12-06 下午）：TLMM 打通，"blocked"结论推翻 ★★★
用户纠正 + 3 步实操验证成功：
1. **TLMM 可访问**：真机 `peek 0xf114000`(GPIO20 CTL)/`0xf115000`(GPIO21)/`0xf110000`(GPIO16)/`0xf113000`(GPIO19) → 全部 val=1 可读、不崩。TLMM 基址是 **0xf100000（size 0x300000）**（之前误用 0xf000000 才崩/误判）。`/proc/iomem` 无 TLMM ≠ 不可访问（它只是没被驱动 claim）。
2. **根因是驱动 compatible 不匹配**：我们板子 tlmm compatible=`qcom,sm8475-tlmm`，但主线只有 `qcom,sm8450-tlmm` 驱动（SM8475 是 SM8450 衍生、同 TLMM IP）→ 不 bind。**修法：DT 里把 tlmm compatible 覆盖为 `qcom,sm8450-tlmm`**。
3. **必须加 `gpio-reserved-ranges`**：否则枚举误触 TZ/指纹锁定脚会崩。用 `<0 4>,<28 4>,<36 4>`（同族 Xiaomi SM8450 参考值）。加了后 **tlmm probe 不再崩**。
4. **保留 spi4 的 pinctrl-0**（`qup_spi4_data_clk`=gpio16/17/18、`qup_spi4_cs`=gpio19，function "qup4"）。tlmm bind 后这些 pin-state 才能供给，spi4 才不 defer。
5. **触摸供电**：`pm8350c_l2`(1.8V vdd)、`pm8350c_l9`(3.3V avdd) 设 `regulator-boot-on; regulator-always-on;`（实测已 use=1 正常）。

### 实测结果（`Image-thor-r17dma` + `thor-touch-tlmm.dtb`）
- `sm8450-tlmm` 驱动**绑定 `f100000.pinctrl`** ✓；`/sys/bus/spi/devices/spi0.0` ✓；gpiochip 注册 ✓；LDO 已上电 ✓。
- SPI 传输：**RX 不再恒 0**（TX=0xFF→RX=`00 ff ff…`）→ 引脚已 mux、总线活了。
- **⇒ TLMM/引脚/供电/SPI 总线全部打通；触摸不再是架构阻断。** 剩余是"复位 GPIO20 时序 + ST-FTS SPI 命令/驱动"这类常规驱动工作。

### 下一步（真正触摸输入）
1. 复位触摸 IC（GPIO20 拉低→延时→拉高）—— 现 TLMM 可控，可用 gpiod/寄存器。
2. 按 ST FingerTipS(FTS) SPI 协议读芯片 ID/状态验证应答；再写/移植 FTS SPI 驱动上报 input 事件。
3. BT 同理：TLMM 打通后 GPIO80/81/82/204 可控制，配 serdev(UART)+LDO 后可试 hci_qca。

### 关键资产
- 脚本 `ZR17_touch_tlmm.sh`（tlmm eligible + reserved-ranges + spi4 pinctrl + LDO + spidev）；内核 `Image-thor-r17dma`（SPI_SPIDEV=y/QCOM_GPI_DMA=y/PINCTRL_SM8450=y）；`spitest.c`；镜像 `thor-tlmm2.img`。

## 7. 触摸 IC 复位/IRQ 探测（2026-12-06 续）
`spitest.c`(v4) 经 /dev/mem 直接控 TLMM：GPIO20 复位(GPIO reg: CTL@0xf114000 位见 pinctrl-msm: mux_bit2/pull_bit0/drv_bit6/oe_bit9/in_bit0/out_bit1; IO@0xf114004)、读 GPIO21 输入。
- 默认 GPIO20 = func0+pull-down+OE0 → **reset 被下拉(复位使能)**。
- 驱动 GPIO20 输出：拉低(assert)→GPIO21(IRQ) in=1；释放(高)→GPIO21 in=0。**IRQ 线随复位翻转 → 触摸 IC 有电源、响应复位、是"活"的。**
- 但 SPI 读(命令0x80/地址0x00/0xA0，模式0/3) MISO 仍只是 TX 回波 → **IC 尚未在 SPI 上驱动 MISO**。
- ⇒ 结论：TLMM/引脚/供电/复位/IRQ/SPI 总线全部就绪；触摸 IC 只差**正规 ST-FingerTipS SPI 驱动初始化**（电源+复位时序 + 固件 `st_fts_l1.ftb` + 事件读取），裸命令探测不够。这是常规驱动移植工作量，无架构障碍。

### 下一步（触摸真正出坐标）
1. 移植/写 ST-FTS SPI 驱动：probe 时按 vendor 时序上电(pm8350c_l2/l9)→复位(GPIO20)→(必要)下固件→使能 IRQ(GPIO21, active-low)→读事件(0x86/0x87)。参考 `drivers/input/touchscreen/stmfts.c`(I2C 版) + vendor `st,spi` 行为。
2. 或先做最小验证：确认 MISO 引脚(gpio16/17/18 中哪个)连接正常、IC 是否需固件才有 SPI 应答。

## 8. 触摸 IC SPI 深探（2026-12-06 续2）：所有裸协议都不应答，缺"驱动+固件"
- **供电已核实无误**：vendor fts 节点 avdd=phandle0x309=`pm8350c_l9`(3.3V)、vdd=phandle0x302=`pm8350c_l2`(1.8V)，两路均已在 DT 设 `always-on` 且实测 use=1、1800/3304mV。无 iovdd。
- **SPI 引脚正确**：主线 `qup_spi4_data_clk`(gpio16/17/18)/`qup_spi4_cs`(gpio19) function "qup4"，与 vendor `qupv3_se4_spi_active` 一致。
- 裸 SPI 探测（`spitest` v3~v5）覆盖：FTS4 命令 0x80/0x84/0x86、FTM5 命令 0xFA+addr 0x20000000(大端/小端)、0xA0 扫描，SPI 模式 0/1/2/3 —— **RX 全部只是 TX 的逐字节回波**（MISO 未被 IC 驱动），且复位极性两种都试过。
- 结论：该 ST-FingerTipS（疑 FTM5 代，需 `st_fts_l1.ftb` 固件）**必须有正规 SPI 驱动做上电/复位/固件下载/事件解析**，裸寄存器探测无法唤醒其 SPI 从机。器件厂商驱动为 `kernel/msm-modules/fts_touch`；上游近年有 FTM5 补丁(stmfts5)。
- **剩余工作量 = 移植桥接 FTS SPI 驱动 + 固件**（大，但无架构障碍；TLMM/供电/引脚/复位/SPI 总线均已就绪）。

## 9. BT 打开进展（2026-12-06 续3）：BT UART 成了！
- 关键修复：`qcom_geni_serial 894000.serial: Invalid line -19` = 缺 `serialN` alias。DT 加 `aliases { serial1 = &uart20; }` 后 → **`/dev/ttyHS1` 出现**（BT UART 起来了）。
- 同时验证（`/sys/kernel/debug/gpio`，gpiochip6=f100000.pinctrl）：
  - **GPIO76/77/78/79 = func1**（`qup_uart20_default` 把 BT UART TX/RX/CTS/RTS mux 成 qup20）✓
  - **GPIO80(wl-reset)/GPIO81(BT_EN) = out high**（gpio-hog 生效）✓
  - BT rails 已上电：pm8350_s10(io)/s11(dig)/s12(rfa2)/pm8350c_s1(rfa1) `regulator-always-on` ✓（缺 pmr735a_s2/aon、pmr735a_s3/ipa、pmr735a_l7/ant —— 交付 DTS 无 pmr735a 节点，需补）。
- 脚本 `ZR18_bt.sh`（tlmm sm8450 兼容+reserved + uart20+alias + BT rails + gpio-hog 80/81）；内核 `Image-thor-r17dma`；镜像 `thor-bt3.img`。

### BT 剩余步骤
1. 补 pmr735a 供电节点(aon/ipa/ant) + GPIO82(sw-ctrl)/GPIO204(xo-clk) 时序。
2. 内核把 `BT_HCIUART=y`/`BT_QCA=y` 编成内建（现 =m 未加载，tty 行规程 N_HCI 需要 hci_uart）。
3. initramfs 放 `btattach`(或自写 TIOCSETD N_HCI + HCIUARTSETPROTO=QCA) 附着 ttyHS1 + 载固件(hpbtfw20.tlv/hpnv20.bin，E5 已含) → 出 hci0，再 `hciconfig`/扫描验证。

### 9.1 tty 行规程(btattach) 实测：QCA 走不通（serdev-only）
- 内核 r18bt（`BT=y/BT_HCIUART=y/BT_QCA=y/BT_HCIUART_QCA=y`）+ `attach.c`（TIOCSETD N_HCI + HCIUARTSETPROTO=8）实测：
  `N_HCI ldisc set` 成功，但 **`HCIUARTSETPROTO(QCA) failed: Protocol not supported`**。
- 原因：`hci_qca.c` 是 **serdev 驱动**（用 `hu->serdev`，不注册 tty ldisc proto）；`CONFIG_BT_HCIUART_QCA` `depends on BT_HCIUART_SERDEV`。**QCA BT 只能走 serdev，无 tty 行规程路**。
- 而 `qcom_geni_serial` 无 serdev 支持 ⇒ **BT 的真正卡点 = 给 qcom_geni_serial 增加 serdev host 支持**（+ DT 里 uart20 下挂 serdev 子节点 compatible "qcom,qca6490"/"qcom,bluetooth" + BT 供电 pmr735a + 固件）。这是内核补丁级工作。

## 10. ★★★ BT 打通（2026-12-06）：serdev + hci_qca 成功，芯片正常通信 ★★★
按用户指引（不走 tty 行规程，改走 serial_core 原生 serdev）：
- **关键**：uart20 用 `compatible="qcom,geni-uart"` + **删 dmas/dma-names 走 FIFO(PIO)**；在 uart20 下挂 serdev 子节点 `bluetooth { compatible="qcom,wcn6855-bt"; enable-gpios=<&tlmm 81>; swctrl-gpios=<&tlmm 82>; firmware-name="qcom/qca6490/hpbtfw20.tlv","…/hpnv20.bin"; 6 路 vdd*-supply; }`。hci_qca 经 serdev 自动 attach（无需任何 tty ioctl/新驱动）。
- 脚本 `ZR19_bt_serdev.sh`；内核 `Image-thor-r18bt`（BT=y/BT_HCIUART=y/BT_QCA=y/BT_HCIUART_QCA=y）；E5 打包含固件；镜像 `thor-btser3.img`。
- **真机实测结果**：
  - `894000.serial: ttyHS1 ... is a MSM`；`Bluetooth: hci0: setting up wcn6855`；`/sys/class/bluetooth/hci0` 出现。
  - **芯片正常回应**：`QCA Product ID 0x13, SOC Version 0x400c1211, ROM 0x201, Patch 0x38e6, controller version 0x12110201`。
  - **仅最后一步 fw 补丁下载失败**：`QCA Downloading qca/qcom/qca6490/hpbtfw20.tlv` → `Failed to send TLV segment (-104)` + 过程伴随 `Frame reassembly failed (-84 EILSEQ)` / `unexpected event opcode 0xfc48` → 属 geni **PIO 模式下 fw 下载突发时 UART 丢帧/失步**（非通信不通）。
- ⇒ **BT 已从"不通"推进到"芯片在通信、读得到版本"，只差 fw 下载稳定性**。下一步解决 fw 突发丢帧：尝试硬件流控(RFR/`qcom,manual-rfr`)、更低/固定波特率、或分段/RX 缓冲调整。
- **2026-12-06 续**：已试 ① `max-speed=115200`、② 给 uart20 加 dmas 走 **DMA 模式** —— **两者结果完全相同**（仍 `Failed to send TLV segment -104` + `unexpected event 0xfc48` + `Frame reassembly EILSEQ`）。⇒ 排除单纯 PIO/DMA 传输速度因素；疑为 **geni UART 在该波特率下的位错/失步**（SE 时钟/波特率精度，或 uart20 缺 opp/时钟频率不对）或 **fw 文件/协议与芯片 ROM(0x201/Patch 0x38e6) 不匹配**。下一步：核对 geni SE 时钟/波特率、或换匹配的 hpbtfw20/hpnv20 固件、或查 `unexpected event 0xfc48` 协议细节。

## 11. 触摸 FTM5 进展（2026-12-06）：★IC 硬件通路确认活着★，SPI 读事务待敲定
- **★关键判定（用户自检法）**：GPIO20 复位拉低→拉高后，**GPIO21(IRQ) 由 1→0** ⇒ 按 vendor 判据，**FTM5 供电/接线/启动 100% 正常、硬件通路已活**。用户确认：供电仅 2 路(vdd 1.8V=pm8350c_l2, avdd 3.0-3.3V=pm8350c_l9，无 iovdd)；reset=GPIO20 物理低有效(高=运行)。
- **正确 FTM5 读协议**（Xiaomi fts_spi）：命令 **`0x87`(FTS_CMD_HW_REG_R)** + 4字节32位地址 + 1字节 dummy，同一 CS 内连续 8 字节；chip id 在寄存器 `0x00000000`（应回 `0x36 0x5x`），数据在第 6/7 字节。SPI Mode 0，1MHz。
- **实测困境**：单次 spidev 传输各模式仅零星真数据(0x03/0x0E)后归零；改 two-transfer(write-then-read, CS 保持) 竟返回 `45 46 49 20 50 41 52 54`("EFI PART" GPT 头) = **geni-spi 的 DMA 取到陈旧/错误缓冲**。⇒ 原始 spidev 大/分次传输在该 geni SE 上有坑，**必须用真正 fts_spi 驱动的 `spi_message`(write_then_read) 方式**读，spidev 裸测不可靠。
- 拿到 FTM5 驱动协议（linux 上 stmfts5 / Xiaomi fts_spi）：：**Chip ID 读 = 发 `0xFA` + 32位大端地址(+pad)，数据在 [5:]；chip id 寄存器 `0x20000000`；SYSTEM_RESET 写 `0x20000024=0x81`；扫描 `0xA0 mode settings`；事件 `0x86`（8字节/条）**。且 probe 顺序是**先读 chip id 再软复位** → 芯片上电+复位释放后就该应答 0xFA 读。
- 实测（`thor-tlmm7.img`：TLMM + spi4 pinctrl mux GPIO16-19 + spi0.0 + pm8350c_l2/l9 always-on + **GPIO20(reset) gpio-hog 拉高** + spitest 精确 FTM5 0xFA 读）：**RX 仍逐字节回波（=MISO 浮空，IC 未驱动）**，模式0/3、复位前后都一样。
- ⇒ SPI 总线/mux/供电/复位按现有配置都"就绪"，但触摸 IC 硬件层未真正上电应答。剩余疑点：① 是否存在第三路供电(VDDI/IOVDD)未上；② Reset 极性/时序(GPIO20 是否真解复位、是否需低→高脉冲)；③ MISO 引脚是否接对（board pinmux 与 SoC SE 默认是否一致）。需对照原厂 fts_spi 的 regulator/reset-gpio/引脚定义。

## 5. 相关资产
- vendor live-DT：`out/vendor-live-dt.dts`（BT 2403、cnss 12765、tlmm 30250、触摸在 dt/device/thor-fdt.dts:13239）。
- 前人 notes：`out/experiments/sm8475-xiaomi-thor-bt.dts`（540~570 行注释）。
- 主线驱动：`spi-geni-qcom.c`、`stmfts.c`(I2C)。

## 12. ★★★ BT 打通（2026-12-06 傍晚）：真机 hci0 up ★★★
- 根因：固件代次不匹配。芯片 ROM 0x201，之前用 hpbtfw20.tlv(rom_build 0x200) → 第一段 TLV 即被拒，-104（HCI status 0x13→ECONNRESET）。
- 正解：linux-firmware 的 qca/hpbtfw21.tlv (rom_build 0x201) + qca/hpnv21g.bin；DT 不写 firmware-name/max-speed；加 local-bd-address 避免 HCI_UNCONFIGURED。
- 实测 thor-btser16.img：QCA Downloading hpbtfw21.tlv → hpnv21g.bin → "QCA setup on UART is completed"；hcitest: hci0 up / bdaddr 01:00:00:00:00:02 / flags 0x5 (UP|INIT)。
- 脚本：ZR19_bt_serdev.sh（DT）、hcitest.c（HCI bring-up 验证）、E5_build_adsp.sh（固件打包）。

## 14. ★★★ 触摸 FTM5 真机打通（2026-12-06 晚）★★★
根因不是驱动写错，而是 6.14 `spi-geni-qcom` 的 **GPI DMA 消息完成状态 bug**：

* `spi_gsi_callback_result()` 在 DMA 成功时把 `msg->status` 置 0；而
  `spi_transfer_one_message()` 用 `msg->status != -EINPROGRESS` 判断消息提前结束
  → 每条 message 在第一个 transfer 后就被判结束，`actual_length` 恒为 0，
  `spi_write_then_read` 的调用方拿到 `-EIO`。
  证据：同一次探测 `/sys/bus/spi/devices/spi0.0/statistics` 显示
  `transfers=5 errors=0 bytes_rx=40`（数据实际已经传了），而驱动三次 `HW ID read` 全是 `-5`。
* 修复 `patches/geni-spi-gpi-message-status.patch`：成功时**保持 `-EINPROGRESS`**，
  仅在 DMA 报错/残字节时置 `-EIO`。

真机结果（`thor-r21-gpi.img`，614bn2 config + QCOM_GPI_DMA=y + TOUCHSCREEN_FTS5=y）：

```
fts5 spi0.0: HW ID read 1 (fb@20000000): 36 40
fts5 spi0.0: HW ID read 2 (fb@20000000): 36 40
fts5 spi0.0: HW ID read 3 (fb@20000000): 36 40
fts5 spi0.0: 87@0 diagnostic 1 RX=00 87 03 00 00 00 00 00 tail=0000
input: ST FTM5 Thor touchscreen as .../spi0.0/input/input0
fts5 spi0.0: Thor HW ID 36 40 and scan echo verified, IRQ 195
```
`/proc/interrupts`: `195: ... msmgpio 21 Level spi0.0`；SPI `transfers=11 errors=0 bytes_rx=93`；
同镜像 `card1-DSI-1` 显示正常、电池 100。

* ID 协议：`FB 20 00 00 00 00 00 00`（8 字节单次全双工，RX[6:8]），与 thor 原厂 `st_fts_l1.ftb`
  的 target 字节 `36 40` 一致；`0x87` 在本固件是 **FIFO 读**，只能作诊断，不能当 ID 寄存器，
  更不能因为它回 `36 52/50` 就放行。
* 上电/复位：`reset-gpios=<&tlmm 20 GPIO_ACTIVE_LOW>`（逻辑 1=物理低，先断言再释放），
  vdd 1.8V → 2 ms → avdd 3.3V → 10 ms → 释放 → 40 ms；三次 ID 一致后硬复位等 `0x03` ready、
  发 `A0 00 01` 并核对 `43 01 A0 00 01` 回显，全部通过才注册 input/IRQ。
* SPI：原生 CS0（`qup_spi4_data_clk` 已把 GPIO16–19 全 mux 到 QUP4，**不能再加 `cs-gpios`**），
  Mode 0，1 MHz，保留继承的 GPI `tx/rx`；buffer 用 `devm_kmalloc` 独立对象。
* 中断：`interrupt-parent=<&tlmm>` + `interrupts=<21 IRQ_TYPE_LEVEL_LOW>`，
  驱动 `IRQF_TRIGGER_LOW | IRQF_ONESHOT`，FIFO 故障/卡低时自屏蔽并释放所有槽位。
* 待人工确认：手指实际按下的报点（无人触屏时 IRQ 计数为 0 属正常）。

## 15. BT 实测补充（2026-12-06 晚）：3.0 Mbps 是必需，不是可选优化
* 模块化（614bn2 的 `BT=m`）加载顺序 `ecc → ecdh_generic → bluetooth → btbcm → btqca → hci_uart`
  在真机成功（`btload` 打印 loaded 全部）。
* **`max-speed = <115200>` 失败**：日志 `Bluetooth: hci0: command 0xfc00 tx timeout` →
  `QCA Failed to send TLV segment (-110)`，即 ROM 根本不 ack 第一个 EDL 段。
* `max-speed = <3000000>` 才能过（48/96 MHz 分频精确）。因此 ZR20 固定 3 Mbps。
* 早前 `thor-btser16.img`（BT 内建、未写 max-speed，即 proto 默认 3000000）成功，
  与这里一致；`QCA setup on UART is completed` 只代表固件/NVM 下载完成。
* 真机扫描仍需 `hcitest` 输出 `scan result=found` 才算蓝牙验收通过。

## 16. ★★★ 统一交付 `thor-full-bt-touch.img`（2026-12-06 晚，一次启动全通过）★★★
配方：`patches/config-614bn2-working.txt` + `QCOM_GPI_DMA=y` + `TOUCHSCREEN_FTS5=y`
+ `BT/BT_HCIUART/BT_QCA` 改内建 `=y`（实测电池仍 100，说明之前的 -104 是音频客户端不是 BT）。

* 内核 `out/boot/Image-thor-r22-btin`（`scripts/build_btin.sh` 可复现），DTB `scripts/ZR20_final.sh`。
* 同一次启动的实测证据（`thor-r22-btin.img` → 交付名 `thor-full-bt-touch.img`）：
```
Bluetooth: hci0: QCA Downloading qca/hpbtfw21.tlv
Bluetooth: hci0: QCA Downloading qca/hpnv21g.bin
Bluetooth: hci0: QCA setup on UART is completed
hci0 LE passive scan: mode=extended window_ms=5000
scan result=found reports=272
hcitest result=found
fts5 spi0.0: HW ID read 1/2/3 (fb@20000000): 36 40
fts5 spi0.0: Thor HW ID 36 40 and scan echo verified, IRQ 195
power_supply qcom-battmgr-bat capacity: 100 (status Full)
/sys/class/drm: card1-DSI-1
```
* SHA-256 `71B39E55BD1A25CDFB73D78DB674BA1E629C8B8BC0338BCDCAB96E91BD419D3F`；
  回退镜像 `thor-full.img`（SHA-256 `E3C3A1…DC58`）未改动。
* **报点已人工闭环**：IRQ 195 计数 0 → 1060+；`event0` 读到
  `ABS_MT_SLOT/TRACKING_ID/POSITION_X/POSITION_Y` + `BTN_TOUCH` + 抬起 `TRACKING_ID=-1`，
  划动时 `syn_frames=5 mt_pos=7` 连续上报；坐标落在 0–1439 × 0–3199。
  驱动内部原始帧 `evt 13 01 cd 19 43 49 00 00`（slot0 x=660 y=1875）、
  `evt 13 11 63 29 9b 4b 00 01`（slot1 x=1059 y=1935）。
* 注意：构建 `Image` 前必须已 `export ARCH=arm64`，否则 `make olddefconfig` 会按宿主架构裁掉 ARM 选项，
  内核缩到 25 MB 且无法启动（本轮踩过一次）。

## 13. 触摸 FTM5：驱动已写、SPI 模式待 DMA（历史）
- 新增 drivers/input/touchscreen/fts5.c（TOUCHSCREEN_FTS5），DT 在 scripts/ZR20_final.sh（BT+touch 合一）。
- fts5 驱动注册成功、spi0.0 枚举成功；但 spi4 FIFO 模式 spi_write_then_read 超时(-110)。
- 下一步：CONFIG_QCOM_GPI_DMA=y 内建（并保证 DRM_DISPLAY_HELPER/DSC_HELPER=y）重编内核后复测 Chip ID。
