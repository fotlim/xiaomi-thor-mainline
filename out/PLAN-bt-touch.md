# PLAN：BT / 触摸（2026-12-06 可行性复核与结论）

## 0. 一句话结论
两者都卡在 **Gunyah TLMM 白名单硬约束**：
- **BT 不可实现**（bt-en=TLMM GPIO81 等控制脚不在白名单，客机无法拉高/复位/供时钟；WiFi 的 PCIe 也无 stage-2 映射）。
- **触摸标准驱动不可行**（reset=GPIO20、irq=GPIO21 不在白名单）；仅存一条"SPI 轮询、不依赖 reset/irq"的理论窄路，未证实、成功率低。

## 1. 白名单（vendor live-DT `tlmm-vm-mem-access`，out/vendor-live-dt.dts:30250）
`tlmm-vm-gpio-list = <0x16d 0x16e 0x16f 0x170 0x12d 0x131 0x183 0x184 0x13d 0x13e 0x13f 0x140 0x141 0x142>`
= GPIO **365,366,367,368,301,305,387,388,317,318,319,320,321,322**（共 14 个）。
其中 **不含** 触摸(BT)所需的 20/21/80/81/82/204。（stage-2 只映射这些页；标准 pinctrl 打开整块 TLMM 会踩保护页→SError，历史 3 次约 34s 复位。）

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

## 4. 下一步选项（需用户定夺）
- (A) 花力气赌触摸 SPI 轮询窄路：先做 0x990000 可达性实测（可能触发一次整机复位），再决定是否写驱动。收益不确定、工作量大。
- (B) 接受"BT/触摸受架构限制不可实现"的结论，把它作为已知限制记录，转做别的（如音频需厂商用户态、或收尾整体交付）。
- 说明：真要让 BT/触摸工作，需要**被授予相应 TLMM 引脚的"特权 VM"**（hypervisor 侧扩展白名单）——不是本客机内核能改变的。

## 5. 相关资产
- vendor live-DT：`out/vendor-live-dt.dts`（BT 2403、cnss 12765、tlmm 30250、触摸在 dt/device/thor-fdt.dts:13239）。
- 前人 notes：`out/experiments/sm8475-xiaomi-thor-bt.dts`（540~570 行注释）。
- 主线驱动：`spi-geni-qcom.c`、`stmfts.c`(I2C)。
