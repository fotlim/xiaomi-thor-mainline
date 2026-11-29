# thor（小米 12S Ultra）主线 DTS —— 硬件事实台账

> 生成时间：2026-11-24
> 目标文件：`arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts`
> 取证来源：**原厂镜像里的设备树**（不是猜的、不是抄别家机器的数字）
> 核对方式见 `REPORT.md` 的 L0/L1/L2 三层

## 0. 取证方法与证据链

| 步骤 | 做了什么 | 产物 |
|---|---|---|
| 1 | 从官方线刷包切出 `dtbo_a.img`，逐段扫 DTB magic，得到 92 份 overlay | `dtbo_35.dtb` = thor 板级 overlay |
| 2 | `vendor_boot_a.img` 里切出 14 份 base dtb，按 model 认出 cape 家族 | `vb_01.dtb` = `qcom,cape`（SM8475） |
| 3 | `fdtoverlay` 把 base + thor overlay 合并，`dtc` 反编译 | `dt/merged_vb_01.dts`（32 653 行，**事实源**） |
| 4 | 写 `dtsq.py` 按节点路径/phandle 查询，逐项取值 | `facts/*.txt` 逐节点原文 |
| 5 | 落到主线 binding，编译 + `dtbs_check` + 与原厂 DT 逐项 diff | 见 REPORT |

> `dtbo_35` 里只有 overlay 片段，单看它没有 phandle 指向；**必须合并**才是完整视角。
> 反编译后的原始文本全部保留在 `dt/`，任何一项都可以回去查原文。

---

## 1. 设备标识

| 项 | 值 | 出处 | 落点 |
|---|---|---|---|
| 机型 | Xiaomi 12S Ultra | 官方机型资料 + overlay 里 `xiaomi,thor` 字样 | `model` |
| compatible | `"xiaomi,thor", "qcom,sm8475"` | SM8475 = cape；board id 来自 overlay | 根节点 |
| chassis | `handset` | 手机形态 | `chassis-type` |

## 2. 内存布局（保留区）

原厂 DT 的 `reserved-memory` 共 39 段。与主线 `sm8450.dtsi` 默认值逐段比对后，**只有 5 段需要板级改写**，其余 38 段 reg 值完全一致（L2 比对已验证）。

| 区域 | 原厂 reg（基址 + 长度） | 主线平台默认 | 处理 | 原因 |
|---|---|---|---|---|
| `splash_region` | `0xb8000000 + 0x2b00000` | 无此节点 | 新增（`no-map`） | 承载开机 splash framebuffer，供 `simple-framebuffer` 使用 |
| `ramoops@a7000000` | `0xa7000000 + 0x400000` | 无此节点 | 新增 | 原厂同时挂 `mtdoops_pmsg`；record/pmsg/console 各 2 MiB。无串口时靠它取 dmesg |
| `adsp_region` | `0x9fd00000 + 0x3100000` | `adsp_mem@85e00000` | `/delete-node/` 后重写 | thor 的 ADSP 镜像不在 waipio 的 0x85e00000 |
| `xbl_ramdump_region` | `0xa6b80000 + 0x280000` | `xbl_ramdump_mem@80640000` | 同上 | 原厂把 xbl 崩溃区放在 0xa6 段 |
| `xbl_sc_region` | `0xa6e00000 + 0x40000` | `xbl_sc_mem@807c0000` | `/delete-node/ &xbl_sc_mem`，**不新增** | 平台已有 `xbl_sc_mem2@a6e00000`，地址长度完全一致，再加会重复 |
| `rmtfs_mem` | 原厂只有 `qcom,sharedmem-uio`（offset 0） | `rmtfs_mem@9fd00000` | `/delete-node/`，暂不新增 | 它和 thor 的 ADSP 区重叠，必须先删；真实地址待 modem bring-up 时确认（**TODO**） |
| `global_sync_region` | `0xa6f00000 + 0x100000` | 一致 | 不动 | — |

## 3. PMIC 组合（SPMI 实测）

| SID | PMIC | 主线 dtsi | 说明 |
|---|---|---|---|
| 0 | pmk8350 | `pmk8350.dtsi` | PON（电源/音量下）、RTC、ADC |
| 1 | pm8350 | `pm8350.dtsi` | 主 PMIC，含 gpio6 → 音量上 |
| 2 | pm8350c | `pm8350c.dtsi` | 含 gpio7 → eUSB2 repeater 复位 |
| 3 | pm8350b | `pm8350b.dtsi` | 充电/触觉 |
| 4 | pmr735a | `pmr735a.dtsi` | WiFi PMU 低压轨 |
| 5 | pmr735b | —— | 主线无该 PMIC 支持，暂不描述 |
| 7 | pm8450 | `pm8450.dtsi` | 大电流 SMPS |
| 8/9 | pm8010 ×2 | —— | 相机用 LDO，主线无驱动，暂不描述 |

## 4. 稳压器（只写有消费者的 + 供电链上的父轨）

值全部来自原厂 `rpmh-vrm-regulator` 节点，与主线 binding 一一对应。

| regulator | 范围 (uV) | 谁在用 | 备注 |
|---|---|---|---|
| `pm8350_s10` | 1800000 / 1800000 | eUSB2 repeater `vdd18` | 固定 1.8 V |
| `pm8350_s11` | 382000 / 1170000 | （父轨）l3/l5 输入 | 声明为供电拓扑 |
| `pm8350_s12` | 1224000 / 2040000 | （父轨）l6/l9/l10 输入 | 同上 |
| `pm8350_l2` | 2700000 / 3300000 | repeater `vdd3` | 父轨是 `vreg_bob` |
| `pm8350_l5` | 720000 / 958000 | UFS PHY `vdda-phy`、USB2 PHY `vdd` | 0.88 V 档 |
| `pm8350_l7` | 2400000 / 3544000 | UFS `vcc` | 2.5 V 档 |
| `pm8350_l9` | 1200000 / 1304000 | UFS `vccq`（原厂还把它给 `vddp-ref-clk`） | |
| `pm8350c_s1` | 1800000 / 2024000 | （父轨）l2/l8 输入 | WiFi rfa1 也用它（阶段 5） |
| `vreg_bob` | 3008000 / 3960000 | （父轨）l2/l7 等 | 模式 AUTO |
| `pm8350c_l2` | 1800000 / 1980000 | 触摸 `vdd`（阶段 4） | |
| `pm8350c_l9` | 3300000 / 3300000 | 触摸 `avdd`（阶段 4） | **注意：与 diting 的 2.7–3.544 V 不同** |
| `pm8350c_l10` | 1200000 / 1304000 | UFS PHY `vdda-pll`、USB2 PHY `vdda12` | |

> 原厂还定义了 pm8450（s3/l2/l3/l4）与 pmr735a（s2/s3/l1–l7）等轨，本阶段没有消费者，**先不描述**；
> WiFi 阶段需要的 `pmr735a_s2/s3/l7`、`pm8350_s11`、`pm8350c_s1`、`pm8350_s12` 已在 WiFi TODO 注释里列明。

## 5. UFS

| 项 | 值 | 出处 |
|---|---|---|
| 控制器 | `ufshc@1d84000`（继承 `sm8450-ufshc`） | 平台 dtsi |
| vcc | `pm8350_l7`，上限 1 100 000 µA | 原厂 `ufshc` 节点 |
| vccq | `pm8350_l9`，上限 1 200 000 µA | 同上 |
| vddp-ref-clk | 原厂=`pm8350_l9` + 100 µA | 主线驱动无此属性，未描述 |
| PHY | `phy@1d80000`，`qcom,sm8475-qmp-ufs-phy` | `sm8475.dtsi` |
| PHY 供电 | `vdda-phy`=`pm8350_l5`、`vdda-pll`=`pm8350c_l10` | 原厂 `ufsphy_mem` |
| 复位 | TLMM **GPIO 210**，低有效 | 原厂 `reset-gpios = <&tlmm 0xd2 0x01>` |
| 频率表 | 75–850 MHz | `sm8475.dtsi` 覆盖 |

## 6. USB（USB 2.0 only）

| 项 | 值 | 出处 |
|---|---|---|
| 控制器 | `usb_1` / `usb_1_dwc3`，`maximum-speed = "high-speed"` | 原厂 `dwc3` 也是 high-speed |
| PHY | eUSB2 `phy@88e3000`（`qcom,sm8475-snps-eusb2-phy`） | `sm8475.dtsi` |
| PHY 供电 | `vdd`=`pm8350_l5`、`vdda12`=`pm8350c_l10`（原厂阈值 0.88 V 档） | 原厂 `hsphy` |
| 中继器 | NXP eUSB2 repeater @ **i2c5 地址 0x4f** | 原厂 `/soc/i2c@994000/eusb2_repeater@4f` |
| 中继器供电 | `vdd3`=`pm8350_l2`、`vdd18`=`pm8350_s10` | 同上 |
| 中继器复位 | PM8350C **gpio7**，原厂高有效 | 同上 |
| 参数微调 | `seq = <0x62 0x08 0x00 0x07>`，`host = <0x63 0x08 0x22 0x07>` | 原厂 `qcom,param-override-*` |
| USB3 | **不存在** —— 全树无 `qmp phy` 节点，原厂 `qcom,use-eusb2-phy` | 说明 12S Ultra 只有 USB 2.0 有线连接 |
| 角色 | 调试期固定 `peripheral`（原厂为 `otg`，需 pmic-glink 角色切换） | 有意偏离，见 REPORT |

## 7. 调试串口

| 项 | 值 | 出处 |
|---|---|---|
| 节点 | `uart7 @0x99c000`（原厂 `qcom,qup_uart@99c000`，aliases.serial0） | 原厂 aliases |
| 引脚 | gpio **26/27**，功能 `qup7` | 原厂 `qupv3_se7_2uart_active`，与主线 `qup_uart7_tx/rx` 完全一致 |
| 波特率 | 115200 8n1（原厂 bootargs `console=ttyMSM0,115200n8`） | 原厂 chosen |

> 手机没有外露 UART 焊盘，日常还是靠 `simple-framebuffer` + `ramoops`。

## 8. 按键

| 按键 | 接线 | 关键属性 | 出处 |
|---|---|---|---|
| 音量上 | PM8350 **gpio6**，低有效 | `debounce-interval = <32>`、`wakeup-source` | 原厂 `gpio_keys/vol_up` |
| 音量下 | PMK8350 PON **resin** | `linux,code = <KEY_VOLUMEDOWN>` | 原厂 `resin { linux,code = <0x72> }` |
| 电源 | PMK8350 PON **pwrkey** | 走 `&pon_pwrkey` 默认 KEY_POWER | 原厂 `pwrkey` |

> 这点和"音量下接 PM8350 gpio"的常见说法不同：thor 上游是 **resin 当音量下**。

## 9. 显示（阶段 3，本版仅 simple-framebuffer）

| 项 | 值 | 出处 |
|---|---|---|
| 面板 | `qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd`，"xiaomi 38 0c 0a cmd mode dsc dsi panel" | 原厂 panel 节点 |
| 分辨率 | **1440 × 3200**（`0x5a0` × `0xc80`） | 原厂 timing 节点 |
| 接口 | 4 lane DSI（lane-0..3 state），cmd mode，DSC，**30 bpp（10 bit）** | 同上 |
| 刷新率 | 最高 120 Hz（`0x78`）；另有 1/10/24/30/40/60/90 Hz 档 | 同上 |
| 供电 | `vci` 3.0 V ↔ TLMM gpio**75**；`vddio` 1.8 V ↔ gpio**74**；`vddd` 1.5 V ↔ gpio**64**，均 `regulator-boot-on` | 原厂 `display_panel_vci/vddio/vddd` |
| framebuffer | `0xb8000000`，1440×3200，stride `1440*4`，`a8r8g8b8` | splash 区 + 面板分辨率 |

## 10. 触摸（阶段 4）

| 项 | 值 | 出处 |
|---|---|---|
| 总线 | **SPI4**（原厂 `/soc/spi@990000/fts@0`，CS 0） | 原厂节点 |
| 型号 | FTS 系列（原厂 `compatible = "st,spi"`，固件 `st_fts_l1.ftb"`；命名混着 FocalTech 的 `fts` 与 `st,` 前缀，**具体 IC 型号待实物确认**） | 同上 |
| SPI 频率 | 12 MHz（`0xb71b00`） | 同上 |
| 中断 | TLMM **gpio21**，`IRQ_TYPE_EDGE_FALLING` + oneshot（`0x2008`） | 同上 |
| 复位 | TLMM **gpio20**，低有效 | 同上 |
| 供电 | `vdd`=`pm8350c_l2`（1.8 V）、`avdd`=`pm8350c_l9`（3.3 V） | 同上 |
| 坐标 | x-max 14400 / y-max 32000（0.1 mm）→ 与 1440×3200 吻合 | 同上 |

> 主线没有该触控驱动，DTS 里以 TODO 注释形式记录，不写无法 probe 的节点。

## 11. WiFi / BT（阶段 5）

| 项 | 值 | 出处 |
|---|---|---|
| 芯片 | WCN6856 / QCA6490，挂在 **PCIe0**（`cnss_pci`） | 原厂 `/soc/qcom,cnss-qca6490@b0000000` + `pcie@1c00000` |
| 使能脚 | WLAN_EN = TLMM gpio**80**；BT_EN = gpio**81**；SW_CTRL = gpio**82** | 原厂节点 |
| 时钟 | XO 参考 = TLMM gpio**204** | `qcom,xo-clk-gpio = <&tlmm 0xcc 0>` |
| PMU 供电 | `aon`=`pmr735a_s2`、`dig`=`pm8350_s11`、`io`=`pm8350_s10`、`rfa1`=`pm8350c_s1`、`rfa2`=`pm8350_s12`、`ipa`=`pmr735a_s3`、天线开关=`pmr735a_l7` | 原厂 `vdd-wlan-*` |
| 保留内存 | WLAN 共享内存 32 MiB（`cnss_wlan_region`，平台 dtsi 已含） | 平台/原厂一致 |
| PCIe1 | 接 ISP（相机），本阶段不关心 | 原厂 `pcie1_rp/ispv3_pci` |

## 12. 未确认 / 需实机复核（诚实清单）

| 项 | 现状 | 怎么确认 |
|---|---|---|
| `rmtfs-mem` 真实地址 | 只删未补 | 实机 dump `/proc/device-tree` 或问 QA 内存映射 |
| framebuffer stride / 像素格式 | 按 `1440*4 + a8r8g8b8` 推 | 开机后画面是否花屏；若花屏改 `stride`/`format` |
| 触摸 IC 具体型号 | 原厂 compatible 为 `st,spi`、固件名 `st_fts_l1` | 拆机丝印或 `/vendor/firmware` 里固件名 |
| 电池/充电曲线 | 未做 | 阶段 6 |
| 音频 | 有 `cs35l41@42/43` 功放、WCD9385 codec | 阶段 6 |
| 相机 | `pm8010` LDO + 多路 CSI | 长期/不做 |

---

## 13. 真机复核（2026-11-24，BL 已解锁，adb root 可用）

真机 FDT 直接从 `/sys/firmware/fdt` dump 出来（722 101 B，`dt/device/thor-fdt.dtb`），
反编译后与"我们的 DT"重跑 L2 比对：**24/24 一致，38 段保留内存 reg 全等**（`out/L2-compare-device.md`）。
手工合并版自此有了实机背书。

| 项 | 真机实测 | 对我们的影响 |
|---|---|---|
| 根 `model` | `thor based on Qualcomm Technologies, Inc SM8475` | 我们用自己的 `Xiaomi 12S Ultra`，正确（那串是 ROM 的 DT 文案） |
| 根 `compatible` | `qcom,cape-mtp`, `qcom,cape`, `qcom,mtp` | ROM 的 DT 没登记设备级 compatible，靠 board-id 认机 |
| **`qcom,board-id`** | **`<0x10008 0x00>`** | thor 的板级 ID，将来自己做 ABL/DTB 匹配要用 |
| `qcom,msm-id` | `<0x213 0x10000 0x21c 0x10000 0x212 0x10000>` | 同一份 DT 兼顾 cape / cape-v2 多种 SKU |
| 这个 `model` 来自哪 | **官方 fastboot 包的 92 份 dtbo + 14 份 vb 里都没有** | 现在是 AviumUI 的 dtbo 在生效；我们的事实源（官方 dtbo_35）已被真机 FDT 交叉验证，不受影响 |
| UFS 逻辑/物理块 | **4096 / 4096** | 内核用 4 KB 页最稳（`CONFIG_ARM64_4K_PAGES=y`） |
| 面板模式 | `/sys/class/drm/card0-DSI-1/modes` = `1440x3200x{24,30,40,60,90,120}cmd` | 分辨率 1440×3200、最高 120 Hz **完全核实** |
| 面板节点名 | cmdline `msm_drm.dsi_display0=qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd` | 与 DT 节点一致 |
| 输入设备 | `fts`、`gpio-keys`、`pmic_pwrkey`、`pmic_resin` | 触摸是 fts；**音量下确实走 PON resin** |
| UFS 分区 | `/dev/block/by-name` 完整（boot_a/b、dtbo、super、userdata…） | 备份/回滚有依据 |

> ⚠️ **取证来源说明（2026-11-24 追加）**
> - 本文件里的硬件事实（屏幕/触摸/UFS/USB/PMIC/regulator/WiFi…）全部取自
>   **官方 fastboot 线刷包**（`dtbo_35.dtb` + `vb_01.dtb` 合并反编译），是**出厂原始状态**。
> - 而 `dt/device/thor-fdt.dtb`（从 `/sys/firmware/fdt` dump 的那份）反映的是**设备当时的状态**
>   （ROM 曾有相机相关的设备树改动）。它只用作**交叉验证**（关键值 24/24 一致），
>   **不作为事实来源**；后续对照实验也已经改用官方包那份 DT。

> 真机 FDT 的 `chosen.bootargs` 里还有 `msm_geni_serial.con_enabled=0`、
> `block2mtd.block2mtd=/dev/block/sda15`、`hwid.project=6` 等 ROM 私有参数，主线不需要。