# thor（Xiaomi 12S Ultra / SM8475）Wi-Fi PCIe0 Bring-up 研究报告

- 日期：2026-12-06
- 目标设备：Xiaomi 12S Ultra（thor，SM8475 / cape，Gunyah vmid3 guest）
- Wi-Fi：WCN6855 / QCA6490，vendor DT 确认挂在 **PCIe0**（`/soc/qcom,pcie@1c00000` 的 `pcie0_rp/cnss_pci`）
- 本地内核树：WSL `/var/tmp/kbuild`，`Makefile` 显示 **Linux 6.14.0**
- 说明：本报告只做源码核实与方案建议；除本文件外没有修改仓库其它文件，也没有动内核 `.config`。

---

## 0. 结论摘要（先看这里）

1. **6.14 的 `pcie-qcom` 控制器侧完整支持 SM8450 PCIe0**：`compatible = "qcom,pcie-sm8450-pcie0"` 命中 `cfg_1_9_0` → `ops_1_9_0`，与 `ops_2_7_0` 相比只多了 `config_sid = qcom_pcie_config_sid_1_9_0`（BDF→SID 表），并在 reset 后多等了 1~1.5 ms（源码注释明确写 "required on SM8450"）。**控制器不需要额外补丁。**
2. **但 SM8475 的 PCIe0 QMP PHY 与 SM8450 不是同一套初始化序列。** 6.14 里 `qcom,sm8450-qmp-gen3x1-pcie-phy` 的配置（`pciephy_v5_regs_layout` + SM8450 表）不能直接用于 SM8475。上游 2026-07 的 series 已在 2026-08-07 合入：
   - `f8b4493d5e7e` `phy: qcom: qmp-pcie: Add pcs_lane1 offset to V5 offsets`（`.pcs_lane1 = 0x1400`）
   - `9e953732c3ed` `phy: qcom: qmp-pcie: Add support for SM8475 Gen3x1 PCIe0 port`（108 行，新 serdes/RX/PCS-misc 表 + `pciephy_v6_regs_layout`）
   - `bae047e91213`（DT binding，仅 dtbs_check 需要）
   **6.14 没有这两个驱动提交；要做“真正能 link up + ath11k”的 B 实验，必须把 `f8b4493`、`9e9537` 两个提交 backport 到 6.14，并在 DTS 里用 `qcom,sm8475-qmp-gen3x1-pcie-phy`。**
3. **只 enable `pcie0_phy`（A 实验）在源码层面是安全的**：`qmp_pcie_probe()` 只 ioremap、取 clock/reset/regulator 句柄、注册固定 125 MHz pipe clock 和 PHY provider，**不会读写 0x1c06000 的 PHY 寄存器**；`phy_init`/`phy_power_on` 只有控制器 probe/host_init 才会调用。唯一可能的早期 MMIO 是 DT 的 `assigned-clock-rates` 对 `GCC_PCIE_0_PHY_RCHNG_CLK` 做 100 MHz 设置（写 GCC 的 PCIe RCG 寄存器）。如果 A 仍然复位，先做 **A0：删 `assigned-clocks`/`assigned-clock-rates`**。
4. **`qcom,phy-status-offset` 在 6.14 完全没有解析代码**（全树 grep 无匹配）。vendor 的 `<0x214 0x6>` 正好等于 mainline QMP 的 `pcs(0x200) + QPHY_V5_PCS_PCS_STATUS1(0x014)`、`PHYSTATUS = BIT(6)`；所以不要把它加进 mainline DTS，加了也不会生效，还会让 `dtbs_check` 报 unknown property。
5. **主线 `sm8450.dtsi` 的 pcie0 节点已经包含绝大多数所需属性**：`perst-gpios = <&tlmm 94 GPIO_ACTIVE_LOW>`、`wake-gpios = <&tlmm 96 GPIO_ACTIVE_HIGH>`、`pinctrl-0 = <&pcie0_default_state>`、`power-domains = <&gcc PCIE_0_GDSC>`、`iommu-map`（SID 0x1c00/0x1c01）、`opp-table`、`num-lanes = <1>`、`dma-coherent` 都在。板级 DTS 只需 `status = "okay"`、`max-link-speed = <2>`、PHY 的 `vdda-phy`/`vdda-pll` 走线，以及 WCN6855 PMU/wifi 子节点。
6. **Regulator 映射（thor vendor DT）**：
   - `vreg-0p9` → `pm8350_l5`（0.88 V）→ pcie0 `vdda` / pcie0_phy `vdda-phy`
   - `vreg-1p8` → `pm8350c_l10`（1.2 V）→ pcie0_phy `vdda-pll`
   - `vreg-cx` → `pm8350c_s6_level`（CX ARC，不是普通 LDO）→ 由 `power-domains`/OPP 的 `required-opps` 投票，不写成 supply
   - `vreg-mx` → `pm8450_s6_level`（MX ARC）→ 同上
   - `gdsc-vdd` → `&gcc PCIE_0_GDSC`（genpd），不是 PMIC regulator
   - 当前 thor DTS 已经定义了 `pm8350_l5`（第 232 行）和 `pm8350c_l10`（第 300 行），并且 UFS PHY 已用它们（第 476–477 行），所以 PCIe PHY 复用这两路最稳妥。
7. **固件路径**：ath11k 在 6.14 的路径是硬编码的 `ath11k/WCN6855/hw2.0/{amss.bin,m3.bin,board-2.bin}`（如果 dmesg 报 `wcn6855 hw2.1`，则要 `hw2.1/` 目录）。当前工作区 `firmware/ath11k/WCN6855/hw2.0/` 三个文件都在，`board-2.bin` magic 为 `QCA-ATH11K-BOARD`，有效。
8. **initramfs 模块注意**：`ATH11K=y`、`ATH11K_PCI=y`、`MHI_BUS=y`、`QRTR_MHI=y` 都已内建，不需要 ath11k.ko。但 `CONFIG_POWER_SEQUENCING_QCOM_WCN=m`，如果 B 使用 `qcom,wcn6855-pmu` + `pci17cb,1103` 子节点，必须把 `pwrseq-qcom-wcn.ko` 编出来放进 initramfs 并在 init 里 `insmod`；否则 `pci-pwrctrl-pwrseq` 会永久 `-EPROBE_DEFER`，Wi-Fi 子设备起不来。**不改 .config 的替代方案**见 §6 的 B-min。
9. **最大的两个坑**：
   - **pipe clock 链**：QMP PHY 注册 `pcie_0_pipe_clk` → GCC 的 `gcc_pcie_0_pipe_clk_src`（`clk_regmap_phy_mux`，reg `0x7b060`）以它为 parent；PHY 没 probe 时该 GCC clock 是 orphan，controller 的 pipe clock 无法 enable。强行在 PHY 之前碰 PCIe/GCC 的 PCIe 寄存器，Qualcomm NoC 会把 MMIO 错误转成 TrustZone 异常，最终 SoC crash/EDL（不是普通 oops）。
   - **PCIe1 不是 Wi-Fi**：vendor DT 里 `pcie1_rp/ispv3_pci` 是 ISP；之前用 PCIe1 做实验走错控制器/地址空间，SError 复位是预期结果，不能据此判断 PCIe0 不可用。

---

## 1. 源码核实：6.14 的 `pcie-qcom` 对 SM8450 pcie0 的支持程度

### 1.1 匹配表、cfg 与 ops

本地文件：`/var/tmp/kbuild/drivers/pci/controller/dwc/pcie-qcom.c`

| 位置 | 内容 |
|---|---|
| `:1861` | `{ .compatible = "qcom,pcie-sm8450-pcie0", .data = &cfg_1_9_0 }` |
| `:1862` | `{ .compatible = "qcom,pcie-sm8450-pcie1", .data = &cfg_1_9_0 }` |
| `:1391-1393` | `static const struct qcom_pcie_cfg cfg_1_9_0 = { .ops = &ops_1_9_0 };` |
| `:1358-1366` | `ops_1_9_0`：`get_resources_2_7_0`、`init_2_7_0`、`post_init_2_7_0`、`host_post_init_2_7_0`、`deinit_2_7_0`、`ltssm_enable_2_3_2`、`config_sid_1_9_0` |
| `:906-931` | `qcom_pcie_get_resources_2_7_0()`：reset、`vdda`/`vddpe-3v3` 两路 regulator、`devm_clk_bulk_get_all()` |
| `:933-1005` | `qcom_pcie_init_2_7_0()`：使能 regulator/全部 clock、assert/deassert reset、写 PARF |
| `:1047-1120` | `qcom_pcie_config_sid_1_9_0()`：iommu-map → PARF BDF_TO_SID 表 |
| `:1582-1755` | `qcom_pcie_probe()`：`perst` GPIO（可选）、`pciephy`（可选）、OPP、`phy_init()`、`dw_pcie_host_init()` |
| `:283-294` | `qcom_ep_reset_assert/deassert()`：`gpiod_set_value_cansleep(pcie->reset, 1/0)` |

**`cfg_1_9_0` 与其它 cfg 的差异（6.14 现状）：**

| cfg | ops | 关键差异 |
|---|---|---|
| `cfg_2_7_0` | `ops_2_7_0` | 基础 2.7.0：同 `ops_1_9_0` 的资源/初始化实现，但**没有** `config_sid` |
| **`cfg_1_9_0`（SM8450 pcie0/pcie1）** | `ops_1_9_0` | **= `ops_2_7_0` + `config_sid_1_9_0`**（BDF→SID 表）；没有 `override_no_snoop` |
| `cfg_1_21_0` | `ops_1_21_0` | 同 `ops_1_9_0` 但无 `config_sid` |
| `cfg_1_34_0` | `ops_1_9_0` | 同 `ops_1_9_0` + `override_no_snoop = true` |
| `cfg_2_9_0` | `ops_2_9_0` | 另一套资源模型：只有 clock/reset，无 `vdda`/`vddpe-3v3` regulator |

也就是说，6.14 并没有一个独立的 `sm8450_pcie0_cfg`；SM8450 复用 **1.9.0 IP 的 ops**，差异集中在：

- `qcom_pcie_init_2_7_0()` 在 reset deassert 后有 `usleep_range(1000, 1500);`，源码注释为 `/* Wait for reset to complete, required on SM8450 */`（`:965-966`）；
- `ops_1_9_0` 的 `config_sid` 会在 host init 时把 `iommu-map` 的第一项 `smmu_sid` 当作 base，建立 BDF→SID 翻译表（`PARF_BDF_TO_SID_TABLE_N`，`:1047` 起）；
- 6.14 的 `qcom_pcie_get_resources_2_7_0()` 已经改成 `devm_clk_bulk_get_all()`（commit `652935ba0586`），不再硬编码 14 个 clock 名称；DT 里给的 clock 越多，`clk_bulk_prepare_enable()` 就会全部使能。

**控制器侧结论：**6.14 对 `qcom,pcie-sm8450-pcie0` 的支持是完整的，`pcie-qcom.c` 不需要为 SM8475 控制器打补丁。上游最早的支持来自 `1c5aa0372634655d47b04f82373336645719fc7c`（`PCI: qcom: Add SM8450 PCIe support`，2022-02-23），随后 6.14 还叠加了 OPP/ICC/Link-up IRQ 等改进（见 §8 的 git 链接）。

### 1.2 SM8450 特有的 perst / pipe clock / PHY 要求

1. **PERST#**
   - mainline `pcie0` 节点：`perst-gpios = <&tlmm 94 GPIO_ACTIVE_LOW>`（`sm8450.dtsi:2036`）。
   - 驱动：`devm_gpiod_get_optional(dev, "perst", GPIOD_OUT_HIGH)`（`:1622`），`qcom_ep_reset_assert()` 写 1（逻辑高 → 物理低，拉低 PERST#），`deassert()` 写 0。
   - **不能用 vendor 的 `perst-gpio` 属性名**；mainline 只认 `perst-gpios`，且必须 `GPIO_ACTIVE_LOW`。`wake-gpios` 驱动不消费，但 binding 要求/建议保留。

2. **PIPE clock 链**
   - `pcie0` 的 clocks 包含：
     - `"pipe"` = `&gcc GCC_PCIE_0_PIPE_CLK`
     - `"pipe_mux"` = `&gcc GCC_PCIE_0_PIPE_CLK_SRC`
     - `"phy_pipe"` = `&pcie0_phy`（PHY 的固定 125 MHz 输出）
   - `pcie0_phy` 的 clocks 包含 `aux`, `cfg_ahb`, `ref`, `rchng`, `pipe`；`clock-output-names = "pcie_0_pipe_clk"`。
   - 这个链必须由 PHY 先注册 clock provider，GCC 的 `gcc_pcie_0_pipe_clk_src` 才能把 `pcie_0_pipe_clk` 作为 parent；详见 §2.2。

3. **PHY 要求**
   - `pcie0_phy` 的 compatible 在 6.14 是 `qcom,sm8450-qmp-gen3x1-pcie-phy`，但 **SM8475 硅片应该用 `qcom,sm8475-qmp-gen3x1-pcie-phy`**（见 §1.3）。
   - QMP PHY 的 `phy` reset 是 `GCC_PCIE_0_PHY_BCR`；`rchng` 需要 100 MHz（DT `assigned-clock-rates = <100000000>`）；`vdda-phy`/`vdda-pll` 两路 supply 必须接（否则 dummy regulator 也能 probe，但电源不受控）。
   - PHY 节点本身没有 `power-domains`；实际 GDSC 在 `pcie0` 节点上（`power-domains = <&gcc PCIE_0_GDSC>`），由 controller 的 genpd 在 probe 时上电。

### 1.3 是否需要 `qcom,pcie-sm8450-pcie0` 之外的补丁？

**控制器：不需要。**
**PHY：SM8475 需要。** 这是本报告最重要的发现。

上游 2026-07 的 series（作者 Esteban Urrutia）明确写道：

> “The initialization sequences vary noticeably when compared to the ones used in the SM8450 SoC, hence the need to add support for this PHY.”
> “This gets the port working. Tested with WCN6856 WLAN capabilities.”

已在 2026-08-07 由 Vinod Koul 合入的提交：

| commit | 文件 | 作用 |
|---|---|---|
| [`f8b4493d5e7e`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=f8b4493d5e7e19682abcf538a9faad012b5ef69e) | `drivers/phy/qualcomm/phy-qcom-qmp-pcie.c` | 在 `qmp_pcie_offsets_v5` 增加 `.pcs_lane1 = 0x1400` |
| [`9e953732c3ed`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=9e953732c3ed02b19698bf4af05396a3573681e1) | 同上 | 新增 `sm8475_qmp_gen3x1_pcie_serdes_tbl`、`..._rx_tbl`、`..._pcs_misc_tbl`、`sm8475_qmp_gen3x1_pciephy_cfg`，使用 `pciephy_v6_regs_layout` |
| [`bae047e91213`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=bae047e91213a7b8f86b70f0f48f38374a73d5ea) | `Documentation/devicetree/bindings/phy/qcom,sc8280xp-qmp-pcie-phy.yaml` | 增加 `qcom,sm8475-qmp-gen3x1-pcie-phy` |

关键差异：

- 6.14 的 `sm8450_qmp_gen3x1_pciephy_cfg`（`:3803-3836`）使用 `pciephy_v5_regs_layout`，初始化表是 SM8450 的 serdes/RX/PCS-misc；
- SM8475 的 cfg 使用 **`pciephy_v6_regs_layout`**，并且 TX/PCS 复用 SM8550 表、PCS Lane1 复用 SAR2130P 表；
- 用错表并不会在 `probe` 阶段报错（probe 不写 PHY 寄存器），但 `phy_power_on()` 会用错误偏移/值写 PCS/SERDES，典型结果是 **PHY 初始化超时、link 永不 up**，严重时同样可能触发 NoC。
- 6.14 中 `qmp_pcie_offsets_v5` 没有 `.pcs_lane1`；`f8b4493` 只是加一行，backport 成本极低。

**backport 可行性：** 6.14 已有该补丁依赖的所有符号：
- `sm8550_qmp_gen3x2_pcie_tx_tbl`、`sm8550_qmp_gen3x2_pcie_pcs_tbl`
- `sar2130p_qmp_gen3x2_pcie_pcs_lane1_tbl`
- `QPHY_PCIE_V6_PCS_PCIE_POWER_STATE_CONFIG2` 等 V6 PCS 宏
所以只需把 `f8b4493` + `9e9537` 两个驱动提交按 6.14 上下文重放（`git cherry-pick` 可能因行号偏移冲突，手工合入即可），binding 提交只影响 `dtbs_check`，可最后加。

**DTS 对应写法：**

```dts
&pcie0_phy {
	compatible = "qcom,sm8475-qmp-gen3x1-pcie-phy";
	status = "okay";
};
```

如果只做 A（不 `phy_power_on`），保持 `qcom,sm8450-qmp-gen3x1-pcie-phy` 也能 probe；要做 B，必须换 compatible 并 backport。

---

## 2. 只 enable `pcie0_phy` 是否安全、会做什么

### 2.1 `qmp_pcie_probe()` 的实际动作（6.14）

文件：`/var/tmp/kbuild/drivers/phy/qualcomm/phy-qcom-qmp-pcie.c`

| 阶段 | 代码位置 | 是否访问 PHY 寄存器 |
|---|---|---|
| `devm_platform_ioremap_resource(pdev, 0)` | `qmp_pcie_probe()` `:4787` 起 → `qmp_pcie_parse_dt()` `:4732` | **只 ioremap 0x1c06000–0x1c07fff，不读不写** |
| `qmp_pcie_clk_init()` `:4469-4477` | 取 `aux/cfg_ahb/ref/refgen/rchng/phy_aux` 句柄，`devm_clk_bulk_get_optional()` | 只 get，不 enable |
| `qmp_pcie_reset_init()` `:4440-4467` | 取 `"phy"` reset（`GCC_PCIE_0_PHY_BCR`），无 nocsr | 只 get，不 assert |
| `qmp_pcie_vreg_init()` `:4423-4438` | 取 `vdda-phy`/`vdda-pll`，缺失则 dummy | 只 get，不 enable |
| `qmp_pcie_register_clocks()` `:4589-4624` | `phy_pipe_clk_register()` 创建固定 125 MHz `pcie_0_pipe_clk`；`of_clk_add_hw_provider()` | **不碰 PHY 寄存器**；只影响 clock 拓扑 |
| `devm_phy_create()` / provider 注册 | `:4787` 尾段 | 不碰硬件 |

`phy_init()`（`qmp_pcie_init()` `:4235-4294`）和 `phy_power_on()`（`:4295-4355`）只在 **pcie0 控制器** probe/host_init 时被调用：
- `qmp_pcie_init()`：使能 `vdda-phy/vdda-pll`，assert/deassert `GCC_PCIE_0_PHY_BCR`，enable `aux`/`cfg_ahb`/`ref`/`rchng`；**仍不写 PHY 数据寄存器**。
- `qmp_pcie_power_on()`：写 `PCS_POWER_DOWN_CONTROL`，按 `qmp_pcie_offsets_v5` 写 SERDES/TX/RX/PCS/PCS_MISC，enable `pipe` clock，清 `SW_RESET`，启动 SerDes/PCS，最后轮询 `pcs + 0x14` 的 `PHYSTATUS = BIT(6)`（绝对地址 0x1c06214）。**这才是碰 PHY 寄存器的阶段，也是风险最高的阶段。**

各时钟/复位在 probe 与后续阶段的关系（GCC 寄存器来自 `gcc-sm8450.c`）：

| 名称 | GCC 对象 / 寄存器 | A（仅 probe） | controller probe 的 `phy_init` | `phy_power_on` |
|---|---|---|---|---|
| `GCC_PCIE_0_AUX_CLK` | `gcc_pcie_0_aux_clk`，enable_reg `0x62008` bit3，halt `0x7b034` | 只 get | **enable** | 保持 |
| `GCC_PCIE_0_CFG_AHB_CLK` | `gcc_pcie_0_cfg_ahb_clk`，enable_reg `0x62008` bit2，halt `0x7b030` | 只 get | **enable** | 保持 |
| `GCC_PCIE_0_CLKREF_EN` | `gcc_pcie_0_clkref_en`，enable_reg `0x9c004` bit0 | 只 get | **enable** | 保持 |
| `GCC_PCIE_0_PHY_RCHNG_CLK` | `gcc_pcie_0_phy_rchng_clk`，enable_reg `0x62000` bit22，halt `0x7b044`；源 RCG `0x7b048` | **assigned-clock 会在 probe 前写 RCG 频率**（A0 删掉） | **enable** | 保持 |
| `GCC_PCIE_0_PIPE_CLK` | `gcc_pcie_0_pipe_clk`，enable_reg `0x62008` bit4，halt `0x7b03c`；parent 为 `gcc_pcie_0_pipe_clk_src` | 只 get | 不 enable | **enable** |
| `GCC_PCIE_0_PHY_BCR` | reset，`gcc_sm8450_resets` `0x7c01c` | 只 get | **assert→deassert** | 保持 deassert |
| 0x1c06000 PHY 数据寄存器 | QMP PCS/SERDES/TX/RX | **不访问** | **不访问** | **大量读写** |

> 结论：A 只产生一次 GCC 侧的 `assigned-clock` 写（`0x7b048/0x7b044`）；如果 GDSC/时钟域未就绪，这是唯一可能提前触发 NoC 的点，A0 删掉即可。`0x1c06000` 的 PHY 数据寄存器只有 `phy_power_on` 才会碰。

### 2.2 `pcie_0_pipe_clk_src` 如何注册

1. `pcie0_phy` DT：
   - `clock-output-names = "pcie_0_pipe_clk";`
   - `#clock-cells = <0>;`
2. QMP probe 调 `phy_pipe_clk_register()`（`:4508-4541`）：
   - 读取 `clock-output-names` 的第一项作为 clock 名；
   - 注册一个 `clk_fixed_rate`，频率默认 **125 MHz**（`qmp_pcie_phy_cfg` 没设置 `pipe_clock_rate` 时）；
   - `of_clk_add_hw_provider(np, of_clk_hw_simple_get, ...)` 把这个 fixed clock 挂到 PHY 节点。
3. `gcc-sm8450.c`（`:310-330`）：
   ```c
   static struct clk_regmap_phy_mux gcc_pcie_0_pipe_clk_src = {
       .reg = 0x7b060,
       .clkr = { .hw.init = &(struct clk_init_data){
           .name = "gcc_pcie_0_pipe_clk_src",
           .parent_data = &(const struct clk_parent_data){ .fw_name = "pcie_0_pipe_clk" },
           .num_parents = 1,
           .ops = &clk_regmap_phy_mux_ops,
       }},
   };
   ```
   它注册时 `pcie_0_pipe_clk` 还不存在 → 该 clock 处于 orphan；PHY probe 注册 fixed clock 后，clock 框架通过 `clk_reparent()` 把它接到 `pcie_0_pipe_clk`。
4. `clk-regmap-phy-mux.c` 的 ops：
   - `.enable`：把 `0x7b060[1:0]` 写成 `0`（PHY source）
   - `.disable`：写成 `2`（REF/TCXO source）
   - `.is_enabled`：读 `0x7b060`，判断当前是不是 PHY source
   这正是“PHY 关闭前把 pipe mux 停到安全参考时钟、PHY 上电后再切回 PHY”的机制。
5. `gcc_pcie_0_pipe_clk`（`gcc-sm8450.c:1701-1717`）是 `gcc_pcie_0_pipe_clk_src` 的子 branch，`enable_reg = 0x62008 BIT(4)`，`halt_reg = 0x7b03c`。`pcie0` 的 `"pipe"` clock 就是它。

### 2.3 从 `/sys/kernel/debug/clk/clk_summary` 验证

前置：内核 `CONFIG_DEBUG_FS=y`（当前 `.config` 已满足），启动后：

```bash
mount -t debugfs none /sys/kernel/debug 2>/dev/null || true
cat /sys/kernel/debug/clk/clk_summary | grep -E 'pcie_0_pipe|gcc_pcie_0'
```

**A 实验成功时**应看到（缩进/列顺序以实际内核为准）：

```text
pcie_0_pipe_clk                0  0  0  125000000 ...
   gcc_pcie_0_pipe_clk_src     0  0  0  125000000 ...
      gcc_pcie_0_pipe_clk      0  0  0  125000000 ...
```

同时：

```bash
ls -l /sys/bus/platform/drivers/qcom-qmp-pcie-phy/
# 期望有 1c06000.phy
cat /sys/kernel/debug/regulator/regulator_summary | grep -E 'vdda-phy|vdda-pll' || true
```

如果 `gcc_pcie_0_pipe_clk_src` 仍显示为 orphan（在 `clk_summary` 的 orphan 段、没有 parent），说明 PHY 的 clock provider 没注册成功，检查：
- `pcie0_phy` 是否 `status = "okay"`；
- `clock-output-names` 是否拼写为 `pcie_0_pipe_clk`；
- QMP 驱动是否 probe（`dmesg | grep -i qmp`，`/sys/bus/platform/drivers/qcom-qmp-pcie-phy/`）。

**注意：** 只要 PHY 没 probe，controller 就不应该被 enable；否则 `gcc_pcie_0_pipe_clk` 的 parent 是 orphan，clock enable 会失败/延迟，强行访问 PARF 还可能触发 NoC。

### 2.4 只开 PHY 的风险与最小化

**源码层面 A 不会写 0x1c06000**，所以不会因为 PHY 数据寄存器未映射而 SError。但有两个“非 PHY 数据寄存器”的早期访问需要留意：

1. **`assigned-clock-rates`**：`pcie0_phy` 节点有
   ```dts
   assigned-clocks = <&gcc GCC_PCIE_0_PHY_RCHNG_CLK>;
   assigned-clock-rates = <100000000>;
   ```
   `of_clk_set_defaults()` 会在 platform probe 前调用 `clk_set_rate()`，写 GCC 的 `gcc_pcie_0_phy_rchng_clk_src` RCG（`cmd_rcgr = 0x7b048`）和 branch（`0x7b044`）。这些寄存器在 GCC 块内，通常可访问，但如果 PCIe0 GDSC 没上电、GCC 的 PCIe 时钟域属于该 GDSC，就可能触发 NoC。
   **A0 最小化写法：**
   ```dts
   &pcie0_phy {
       status = "okay";
       /delete-property/ assigned-clocks;
       /delete-property/ assigned-clock-rates;
   };
   ```
   这样 A0 只剩 ioremap + clock/reset/regulator 句柄 + fixed clock 注册，完全没有 MMIO 写（clock get 不写硬件）。代价是 `rchng` 不会设成 100 MHz；A 只验证注册，不需要它。
2. **`qcom,phy-status-offset` 是无效的**：6.14 的 `pcie-qcom.c`/`phy-qcom-qmp-pcie.c` 全树 grep 都找不到这个属性。vendor 的 `<0x214 0x6>` 正好等于 mainline 自己算的 `pcs(0x200)+0x14`、`BIT(6)`；如果真想读，只能在 `phy_power_on()` 里读，但 A 不调用它。**不要**加这个 DT 属性，也不要手工 `devmem` 读 0x1c06214：在 GDSC/refclk 未就绪时读 PHY 寄存器就是典型 NoC 触发方式。

**建议顺序：A0（删 assigned clocks）→ A（原样）→ 如果 A 都复位，说明连 GCC PCIe 时钟寄存器都碰不得，直接停在这里，不要进 B。**
本地旧记录 `DOCUMENTATION.md §5.3` 也提到“PHY 单独 OK、控制器单独 OK、两者同时 SError”，虽然那次是 PCIe1，但至少说明 PHY probe 本身在这台机器上曾经可以存活；本报告把这个结论限定到 PCIe0 并补上了 A0 的隔离手段。

---

## 3. DTS：完整片段、regulator 映射、与 vendor DT 的差异

### 3.1 主线 `sm8450.dtsi` 的 pcie0 已经有什么

文件：`/var/tmp/kbuild/arch/arm64/boot/dts/qcom/sm8450.dtsi`

| 属性 | 位置 | 说明 |
|---|---|---|
| `compatible = "qcom,pcie-sm8450-pcie0"` | `:1948` | 匹配 `cfg_1_9_0` |
| `reg` / `reg-names` | `:1949-1954` | `parf`, `dbi`, `elbi`, `atu`, `config`（无 `phy`，PHY 单独节点） |
| `num-lanes = <1>` | `:1958` | WCN6855 x1 |
| `ranges` | `:1963-1964` | 0x60200000/0x60300000 |
| `msi-map` / `msi-map-mask` | `:1966-1968` | GIC-ITS 0x5980/0x5981 |
| `interrupts` / `interrupt-names` | `:1969-1985` | msi0..7 + global |
| `interrupt-map` | `:1988-1991` | int_a..d |
| `interconnects` | `:1994-1998` | pcie-mem / cpu-pcie |
| `clocks` / `clock-names` | `:2000-2023` | 12 路，含 pipe/pipe_mux/phy_pipe |
| `iommu-map` | `:2025-2026` | SID 0x1c00/0x1c01 |
| `resets = <&gcc GCC_PCIE_0_BCR>` | `:2028-2029` | controller reset |
| `power-domains = <&gcc PCIE_0_GDSC>` | `:2031` | PCIe0 GDSC |
| `phys = <&pcie0_phy>` | `:2033-2034` | PHY 依赖 |
| `perst-gpios` / `wake-gpios` | `:2036-2037` | TLMM 94 / 96 |
| `pinctrl-0 = <&pcie0_default_state>` | `:2039-2040` | 94/95/96 |
| `operating-points-v2` | `:2042` | OPP 表 |
| `pcieport0: pcie@0` | `:2071` | Wi-Fi 子节点挂这里 |
| `pcie0_phy` 节点 | `:2082-2108` | QMP gen3x1，`clock-output-names = "pcie_0_pipe_clk"` |
| `pcie0_default_state` | `:3823-3845` | perst/clkreq/wake |

**结论：**不要从 vendor DT 整段复制 pcie0；主线平台 dtsi 已经把这些都写好了。板级 DTS 只做“打开 + 补 PHY supply + 补 WCN 子节点”。

### 3.2 vendor pcie0 与 mainline 的差异

vendor 原文见 `facts/downstream-pcie0.txt` / `dt/merged_vb_00.dts:20781`。

| 项目 | vendor | mainline 6.14 | 处理 |
|---|---|---|---|
| compatible | `"qcom,pci-msm"` | `"qcom,pcie-sm8450-pcie0"` | 用 mainline |
| `reg` | 6 段，含 `phy` 0x1c06000 0x2000 | 5 段，无 `phy` | PHY 独立节点已覆盖 |
| `perst` | `perst-gpio = <&tlmm 94 0>` | `perst-gpios = <&tlmm 94 GPIO_ACTIVE_LOW>` | 用 mainline 属性名/极性 |
| `wake` | `wake-gpio = <&tlmm 96 0>` | `wake-gpios = <&tlmm 96 GPIO_ACTIVE_HIGH>` | 用 mainline |
| `pinctrl` | `default` + `sleep`（3 个 state） | `default`（`pcie0_default_state`） | 板级无需改；sleep 未用 |
| GDSC | `gdsc-vdd-supply = <&gcc_pcie_0_gdsc>`（regulator） | `power-domains = <&gcc PCIE_0_GDSC>` | mainline 用 genpd |
| `vreg-1p8` | `pm8350c_l10`（1.2V，phandle 0x234） | 无 supply | B 里给 `pcie0_phy vdda-pll` |
| `vreg-0p9` | `pm8350_l5`（0.88V，phandle 0x233） | 无 supply | B 里给 `vdda`/`vdda-phy` |
| `vreg-cx` | `pm8350c_s6_level`（0x1e） | 无 | 由 OPP/`required-opps` 投票，不写 supply |
| `vreg-mx` | `pm8450_s6_level`（0x1f） | 无 | 同上 |
| `resets` | `pcie_0_core_reset` + `pcie_0_phy_reset` | controller `GCC_PCIE_0_BCR` + PHY `GCC_PCIE_0_PHY_BCR` | mainline 分开 |
| `clocks` | 14 个（含 `pcie_0_ldo`、`pcie_0_ref_clk_src`、`pcie_pipe_clk_ext_src` 等） | 12 个（`pipe`, `pipe_mux`, `phy_pipe`, `ref`, `aux`, `cfg`, `bus_master`, `bus_slave`, `slave_q2a`, `ddrss_sf_tbu`, `aggre0`, `aggre1`） | mainline driver 用 `devm_clk_bulk_get_all`，DT 已匹配 binding |
| `qcom,smmu-sid-base` | `<0x1c00>` | 无 | mainline `config_sid_1_9_0` 从 `iommu-map` 第一项取 base |
| `qcom,phy-sequence` | 大段 magic | 无 | mainline QMP 用静态表，忽略 |
| `qcom,phy-status-offset` | `<0x214 0x6>` | 无 | mainline 内部固定 PCS+0x14/bit6，忽略 |
| `qcom,drv-supported` / `no-l0s-supported` / `l1-2-th-*` / `slv-addr-space-size` / `ep-latency` / `num-parf-testbus-sel` / `config-recovery` / `pcie-phy-ver` | 有 | 无 | mainline 不支持，别复制（`unevaluatedProperties: false` 会报错） |
| `interrupts` | 5 个（int_global/a/b/c/d） | 9 个（msi0..7 + global） | mainline 用 GIC-ITS + 8 MSI |
| `dma-coherent` | 有 | 有 | 保留 |

### 3.3 thor 的 regulator 映射与建议

vendor 的 `pcie0` 供电引用（`facts/downstream-pcie0.txt:23-26`）：

| vendor 属性 | phandle | 实际 regulator | 电压 | mainline 用法建议 |
|---|---|---|---|---|
| `vreg-0p9-supply` | `0x233` | `pm8350_l5`（LDO5B） | 0.88 V | `pcie0: vdda-supply`；`pcie0_phy: vdda-phy-supply` |
| `vreg-1p8-supply` | `0x234` | `pm8350c_l10`（LDO10C） | 1.2 V | `pcie0_phy: vdda-pll-supply` |
| `vreg-cx-supply` | `0x1e` | `pm8350c_s6_level`（CX ARC） | level | 不写成 regulator；由 `power-domains`/OPP 的 `rpmhpd_opp_*` 投票 |
| `vreg-mx-supply` | `0x1f` | `pm8450_s6_level`（MX ARC） | level | 同上 |
| `gdsc-vdd-supply` | `0x23d` | `gcc_pcie_0_gdsc` | — | 用 `power-domains = <&gcc PCIE_0_GDSC>` |

补充：

- **注意 vendor 命名与实际电压不一致**：`vreg-1p8` 的 `qcom,vreg-1p8-voltage-level = <0x124f80>` 是 **1.2 V**（不是 1.8 V）；`vreg-0p9` 的 `<0xd6d80>` 是 **0.88 V**。以电压值为准，不要被属性名误导。
- 当前 `out/sm8475-xiaomi-thor.dts` 已经定义 `pm8350_l5`（第 232 行）和 `pm8350c_l10`（第 300 行），并且 UFS PHY 已经使用它们（第 476–477 行）。**PCIe0 PHY 复用这两路不会引入新电源树，是最稳的做法。**
- **哪些是固定 always-on**：vendor DT 里只有 `vph_pwr`（固定 3.7 V）和 `pm8350c_l11`（3.0 V）显式带 `regulator-always-on; regulator-boot-on;`（`dt/merged_vb_00.dts:7101-7111`）。`pm8350_l5/l10`、`pm8350_s10/s11/s12`、`pm8350c_s1`、`pmr735a_s2/s3/l7` **不是** DT 层面的 always-on；它们要么由 consumer（UFS/PCIe PHY/WCN PMU）enable，要么由 bootloader 先开着。实验时不要为了“省事”把 CX/MX 或全部 WCN 轨改成 `regulator-fixed`，否则会绕过 RPMH 投票。
- 如果确实需要一个 `vddpe-3v3`，可以把 `pm8350c_l11` label 出来，但它是 **3.0 V**，不是严格 3.3 V；先按 dummy 处理更安全。
- 不建议把 `vreg-cx/mx` 做成 `regulator-fixed`。它们是 RPMH ARC level，必须通过 `required-opps`/RPMHPD 投票；固定成 always-on 会绕过 DVFS。

**vendor WCN PMU 轨 → mainline `qcom,wcn6855-pmu` 属性（若使用 PMU 节点）：**

| WCN 功能 | vendor `cnss-qca6490` 属性 | 实际 regulator | mainline `wcn6855-pmu` 属性 |
|---|---|---|---|
| IO | `vdd-wlan-io-supply` | `pm8350_s10`（1.8 V） | `vddio-supply` |
| AON | `vdd-wlan-aon-supply` | `pmr735a_s2`（0.5–1.04 V） | `vddaon-supply` |
| DIG/PMU | `vdd-wlan-dig-supply` | `pm8350_s11`（0.38–1.17 V） | `vddpmu-supply`、`vddrfa0p95-supply` |
| RFA1 | `vdd-wlan-rfa1-supply` | `pm8350c_s1`（1.8–2.02 V） | `vddrfa1p9-supply`、`vddpcie1p9-supply` |
| RFA2 | `vdd-wlan-rfa2-supply` | `pm8350_s12`（1.224–2.04 V） | `vddrfa1p3-supply`、`vddpcie1p3-supply` |
| ANT switch | `wlan-ant-switch-supply` | `pmr735a_l7`（2.8 V） | mainline pwrseq 不消费，可留空 |
| IPA | `vdd-wlan-ipa-supply` | `pmr735a_s3` | PCIe/ath11k 不需要，留空即可 |

thor 当前 DTS 没有 `pmr735a_s2/s3/l7` 的 label；如果 B 要用 `wcn6855-pmu`，需要从 cupid 的 `regulators-3`（`ref/sm8450-xiaomi-cupid.dts:526-599`）补一段 PMR735A RPMH regulator。也可以用 B-min 跳过 PMU 节点（见 §6）。

### 3.4 完整板级 DTS 片段（B 的“正确模型”）

> 平台 `sm8450.dtsi` 已有 `ranges`、`msi-map`、`interrupt-map`、`opp-table`、`pcieport0` 等；下面只写板级需要覆盖/新增的部分。`pcie0` 里重复写一遍关键属性是为了“看见即证据”，实际可省略继承值。

```dts
/* ---------- PCIe0 controller：板级只需打开 + Gen2 ---------- */
&pcie0 {
	status = "okay";
	max-link-speed = <2>;		/* WCN6855 是 PCIe Gen2 x1，显式限速更稳 */
	/* 以下属性 sm8450.dtsi 已有，列出来便于核对： */
	/* num-lanes = <1>; */
	/* perst-gpios = <&tlmm 94 GPIO_ACTIVE_LOW>; */
	/* wake-gpios = <&tlmm 96 GPIO_ACTIVE_HIGH>; */
	/* pinctrl-names = "default"; pinctrl-0 = <&pcie0_default_state>; */
	/* power-domains = <&gcc PCIE_0_GDSC>; */
	/* iommu-map = <0x0 &apps_smmu 0x1c00 0x1>, <0x100 &apps_smmu 0x1c01 0x1>; */
	/* operating-points-v2 = <&pcie0_opp_table>; */

	vdda-supply = <&pm8350_l5>;	/* vendor vreg-0p9：0.88V */
	/* vddpe-3v3-supply：没有合适 3.3V 时可省略，driver 用 dummy */
};

/* ---------- PCIe0 PHY：SM8475 专用 compatible + 两路 supply ---------- */
&pcie0_phy {
	status = "okay";
	compatible = "qcom,sm8475-qmp-gen3x1-pcie-phy"; /* 需先 backport f8b4493/9e9537 */
	vdda-phy-supply = <&pm8350_l5>;		/* vendor vreg-0p9：0.88V */
	vdda-pll-supply = <&pm8350c_l10>;	/* vendor vreg-1p8：1.2V */
};

/* ---------- WCN6855 PMU（可选；用了它就必须有 pwrseq-qcom-wcn.ko） ---------- */
/ {
	wcn6855-pmu {
		compatible = "qcom,wcn6855-pmu";

		pinctrl-names = "default";
		pinctrl-0 = <&wlan_en_state>;

		wlan-enable-gpios = <&tlmm 80 GPIO_ACTIVE_HIGH>;
		bt-enable-gpios = <&tlmm 81 GPIO_ACTIVE_HIGH>;

		vddio-supply = <&pm8350_s10>;		/* vendor vdd-wlan-io */
		vddaon-supply = <&pmr735a_s2>;		/* vendor vdd-wlan-aon */
		vddpmu-supply = <&pm8350_s11>;		/* vendor vdd-wlan-dig */
		vddpmumx-supply = <&pmr735a_s2>;	/* 可选，按 cupid 的近似映射 */
		vddpmucx-supply = <&pm8350_s11>;	/* 可选 */
		vddrfa0p95-supply = <&pm8350_s11>;
		vddrfa1p3-supply = <&pm8350_s12>;
		vddrfa1p9-supply = <&pm8350c_s1>;
		vddpcie1p3-supply = <&pm8350_s12>;
		vddpcie1p9-supply = <&pm8350c_s1>;

		regulators {
			vreg_pmu_rfa_cmn_0p8: ldo0 { regulator-name = "vreg_pmu_rfa_cmn_0p8"; };
			vreg_pmu_aon_0p8:    ldo1 { regulator-name = "vreg_pmu_aon_0p8"; };
			vreg_pmu_wlcx_0p8:   ldo2 { regulator-name = "vreg_pmu_wlcx_0p8"; };
			vreg_pmu_wlmx_0p8:   ldo3 { regulator-name = "vreg_pmu_wlmx_0p8"; };
			vreg_pmu_btcmx_0p8:  ldo4 { regulator-name = "vreg_pmu_btcmx_0p8"; };
			vreg_pmu_pcie_1p8:   ldo5 { regulator-name = "vreg_pmu_pcie_1p8"; };
			vreg_pmu_pcie_0p9:   ldo6 { regulator-name = "vreg_pmu_pcie_0p9"; };
			vreg_pmu_rfa_0p8:    ldo7 { regulator-name = "vreg_pmu_rfa_0p8"; };
			vreg_pmu_rfa_1p2:    ldo8 { regulator-name = "vreg_pmu_rfa_1p2"; };
			vreg_pmu_rfa_1p7:    ldo9 { regulator-name = "vreg_pmu_rfa_1p7"; };
		};
	};
};

/* ---------- WCN6855 Wi-Fi 子节点（ath11k / pci-pwrctrl-pwrseq） ---------- */
&pcieport0 {
	wifi@0 {
		compatible = "pci17cb,1103";
		reg = <0x10000 0x0 0x0 0x0 0x0>;

		/* 这 9 个是 ath11k-pci binding 对 pci17cb,1103 的 required supplies；
		 * 它们指向 PMU 内部 LDO 输出，实际电源由上面的 pwrseq 完成。
		 */
		vddrfacmn-supply = <&vreg_pmu_rfa_cmn_0p8>;
		vddaon-supply = <&vreg_pmu_aon_0p8>;
		vddwlcx-supply = <&vreg_pmu_wlcx_0p8>;
		vddwlmx-supply = <&vreg_pmu_wlmx_0p8>;
		vddpcie1p8-supply = <&vreg_pmu_pcie_1p8>;
		vddpcie0p9-supply = <&vreg_pmu_pcie_0p9>;
		vddrfa0p8-supply = <&vreg_pmu_rfa_0p8>;
		vddrfa1p2-supply = <&vreg_pmu_rfa_1p2>;
		vddrfa1p8-supply = <&vreg_pmu_rfa_1p7>;
	};
};
```

还需要（如果 `&tlmm` 仍 disabled）：

```dts
&tlmm {
	compatible = "qcom,sm8450-tlmm";
	gpio-reserved-ranges = <0 4>, <28 4>, <36 4>;
	status = "okay";
};
```

> 说明：`out/sm8475-xiaomi-thor.dts` 目前第 544–546 行把 `&tlmm` 设为 disabled；这会让 `pcie0` 的 `pinctrl-0`/`perst-gpios` 永久 `-EPROBE_DEFER`。要么按 `DOCUMENTATION.md §5.4` 的已验证配方打开 TLMM，要么用 §6 的 B-min 删掉这些属性。`wlan_en_state` 需要新增：
>
> ```dts
> &tlmm {
> 	wlan_en_state: wlan-en-state {
> 		pins = "gpio80";
> 		function = "gpio";
> 		drive-strength = <16>;
> 		output-high;
> 		bias-pull-up;
> 	};
> };
> ```
>
> `pcie0_default_state`（GPIO94/95/96）在 `sm8450.dtsi` 已定义，不需要重复。

### 3.5 与 vendor DT 的“为什么不能照抄”总结

- vendor 的 `qcom,phy-sequence` 是**下游 PCIe 驱动**专用；mainline 的 QMP 驱动自己有静态序列表，照抄只会让 `dtbs_check` 报 unknown property。
- vendor 的 `qcom,phy-status-offset`/`phy-power-down-offset`/`phy-debug-reg` 也是下游驱动专用；mainline 不解析。
- vendor 把 PHY 放在 pcie 节点的第二段 `reg`；mainline 把 PHY 作为独立 platform device，必须保留 `pcie0_phy` 节点和 `phys` phandle。
- vendor 的 `qcom,smmu-sid-base` 在 mainline 变成 `iommu-map` 第一项的 SID；mainline driver 的 `config_sid_1_9_0` 会自己算 base。
- vendor 的 `gdsc-vdd-supply` 是 regulator 写法；mainline 用 `power-domains` genpd。不要同时写，避免 `dtbs_check` 的 `unevaluatedProperties` 报错。

---

## 4. WCN6855 / ath11k：固件、MHI 与 dmesg

### 4.1 固件路径和文件

6.14 的 ath11k 固件路径是硬编码（`core.h:1296-1302`）：

```c
snprintf(buf, buf_len, "%s/%s/%s", ATH11K_FW_DIR, ab->hw_params.fw.dir, filename);
```

`ATH11K_FW_DIR = "ath11k"`（`hw.h:74`）；WCN6855 hw2.0 的 `fw.dir = "WCN6855/hw2.0"`（`core.c:388-391`），hw2.1 是 `"WCN6855/hw2.1"`（`core.c:479-481`）。

需要：

```text
/lib/firmware/ath11k/WCN6855/hw2.0/amss.bin
/lib/firmware/ath11k/WCN6855/hw2.0/m3.bin
/lib/firmware/ath11k/WCN6855/hw2.0/board-2.bin
```

- 文件名常量在 `drivers/net/wireless/ath/ath11k/hw.h:77-82`：`board-2.bin`、`board.bin`、`amss.bin`、`m3.bin`、`regdb.bin`。
- WCN6855 的 `m3_fw_support = true`（`core.c:456`），所以会请求 `m3.bin`。
- `hw2.1` 的路径/board-2 与 `hw2.0` 不同；如果 dmesg 打印 `wcn6855 hw2.1`，把三个文件同样放到 `WCN6855/hw2.1/`（`amss.bin`/`m3.bin` 可共享，`board-2.bin` 建议用对应版本）。
- 当前工作区 `firmware/ath11k/WCN6855/hw2.0/`：
  - `amss.bin` 4,988,928 B，SHA256 `E12B23DD...FCDFD`
  - `m3.bin` 266,684 B，SHA256 `3A92DE58...F4A7`
  - `board-2.bin` 7,479,440 B，SHA256 `0C590881...713F`
  - `board-2.bin` 头部 magic 为 `QCA-ATH11K-BOARD`，内部有大量 `bus=pci,vendor=17cb,device=1103,...` 条目，格式正确。

不要用 vendor `/vendor/firmware_mnt/image/qca6490/amss.bin` 直接喂 ath11k：那是 cnss/qca6490 的固件布局，ath11k 需要 `ath11k/WCN6855/hw2.0/amss.bin` 这种带 MHI 固件头的版本。工作区里的 `amss.bin` 来自 linux-firmware，是对的。

### 4.2 ath11k_pci 的 MHI 初始化对 DTS 的要求

- ath11k_pci 没有 `mhi` DT 节点；它在 `ath11k_mhi_register()` 里自己 `mhi_register_controller()`，MHI 配置是 `ath11k_mhi_config_qca6390`（128 channels，2 s timeout），不需要 DT 描述。
- 它需要 PCI 设备先被枚举：
  - `pcie0` 必须 link up；
  - `msi-map` 必须给 32 个 MSI 向量（`ath11k_pcic_init_msi_config` + `ath11k_pci_alloc_msi`，dmesg 会打印 `MSI vectors: 32`）；
  - `iommu-map` 必须给 SID 0x1c00/0x1c01；否则 `qcom_pcie_config_sid_1_9_0` 不建立 BDF→SID 表，SMMU 可能报 `Unhandled context fault: ... cbfrsynra=0x1c00`（2022 年 Xperia 1 IV 的 GIC-ITS 问题就是这一类）；
  - `dma-coherent` 已有；WCN6855 的 MHI DMA 需要一致内存。
- `memory-region` 是**可选**：WCN6855 `fixed_mem_region = false`，ath11k 自己分配 MHI 内存；不要为了“像 vendor”而硬塞 `cnss_wlan_region`。只有 `fixed_mem_region = true` 的平台才需要。
- `wifi@0` 子节点不是 MHI 必需，但它是 `pci-pwrctrl-pwrseq` 的匹配点：`pci17cb,1103` + `vddaon-supply` 触发电源序列；没有它，ath11k 仍可对已上电的 PCI 设备 bind，但 WLAN_EN/PMU 不受控（见 §4.4、§6 B-min）。
- `firmware-name` 属性在 6.14 **不存在**（2025-06 才在更新的内核里加入 usecase-specific 覆盖）；6.14 只能靠固定路径。

### 4.3 典型 dmesg 关键字

**成功链路（PCIe + ath11k）：**

```text
qcom-pcie 1c00000.pcie: PCIe Gen.2 x1 link up
ath11k_pci 0000:01:00.0: BAR 0: assigned [mem 0x60400000-0x605fffff 64bit]
ath11k_pci 0000:01:00.0: MSI vectors: 32
ath11k_pci 0000:01:00.0: wcn6855 hw2.0
mhi mhi0: Requested to power ON
mhi mhi0: Power on setup success
ath11k_pci 0000:01:00.0: chip_id 0x12 chip_family 0xb board_id 0xff soc_id 0x400c1211
ath11k_pci 0000:01:00.0: fw_version 0x... fw_build_timestamp ... fw_build_id ...
ieee80211 phy0: ...
```

说明：
- `PCIe Gen.2 x1 link up` 来自 `drivers/pci/controller/dwc/pcie-designware.c:662`（`dev_info(pci->dev, "PCIe Gen.%u x%u link up\n", ...)`）；6.14 的字符串不是老内核的 `qcom-pcie ...: link up`，grep 时要按 `PCIe Gen` 找。
- `chip_id`/`fw_version` 来自 `ath11k/qmi.c:2272-2277`。
- 成功后再 `iw dev`/`ip link` 应出现 `wlan0`（或 `wlp1s0` 之类的 predictable name）。

**典型失败：**

| 日志 | 可能原因 |
|---|---|
| `qcom-pcie 1c00000.pcie: Phy link never came up` | PHY 初始化失败/PHY 序列不对/PERST 未释放/refclk 未到 |
| `qcom-qmp-pcie-phy ...: phy initialization timed-out` | PHY 表/偏移不对（SM8475 用了 SM8450 表） |
| `ath11k_pci ...: Unsupported WCN6855 SOC hardware version: 18 17` | 实际是 hw2.1，固件目录用了 hw2.0 |
| `ath11k_pci ...: failed to start mhi: -...` | MHI/PCIe BAR/电源/固件 |
| `ath11k_pci ...: failed to register mhi` | MHI 控制器注册失败（多半是资源/MSI） |
| `ath11k ...: failed to fetch board data for bus=pci,...` | `board-2.bin` 缺对应条目/路径错/hw2.0 vs hw2.1 |
| `arm-smmu ...: Unhandled context fault: ... cbfrsynra=0x1c00` | `iommu-map`/BDF→SID 配置问题 |
| `ath11k_pci: probe of ... failed with error -95` | WCN6855 硬件版本不支持（hw2.1 用 hw2.0 固件） |

### 4.4 initramfs 中需要什么

当前 `.config`（只读核对，未修改）：

```text
CONFIG_ATH11K=y
CONFIG_ATH11K_AHB=y
CONFIG_ATH11K_PCI=y
CONFIG_MHI_BUS=y
CONFIG_QRTR=y
CONFIG_QRTR_MHI=y
CONFIG_QCOM_QMI_HELPERS=y
CONFIG_PHY_QCOM_QMP_PCIE=y
CONFIG_PCIE_QCOM=y
CONFIG_PCIE_QCOM_COMMON=y
CONFIG_CFG80211=y
CONFIG_MAC80211=y
CONFIG_POWER_SEQUENCING=y
CONFIG_PCI_PWRCTL=y
CONFIG_PCI_PWRCTL_PWRSEQ=y
CONFIG_POWER_SEQUENCING_QCOM_WCN=m
```

因此：

- **不需要** ath11k.ko / ath11k_pci.ko / mhi.ko / qrtr.ko（全部内建）。
- **需要** initramfs 里的固件文件（§4.1）。
- **如果 B 使用 `wcn6855-pmu` + `wifi@0`**：需要 `pwrseq-qcom-wcn.ko`。当前 `CONFIG_POWER_SEQUENCING_QCOM_WCN=m`，但 `/var/tmp/kbuild` 里没有生成该 `.ko`（只看到 `core.o`，没有 `pwrseq-qcom-wcn.o`），所以要么 `make modules` 后把 `drivers/power/sequencing/pwrseq-qcom-wcn.ko` 放进 initramfs 并 `insmod`，要么改用 §6 的 B-min。
- 若 dmesg 报 `wcn6855 hw2.1`，补 `ath11k/WCN6855/hw2.1/{amss.bin,m3.bin,board-2.bin}`。
- 可选：`ath11k/WCN6855/hw2.0/regdb.bin`（没有也能启动，默认 regdb 可能不够全）。

---

## 5. 已知坑与其他设备案例

### 5.1 `pipe_clk_src` 未注册 → GCC 访问 PCIe 寄存器 → NoC 错误

这是 Qualcomm 平台的一个真实模式，不是 thor 独有：

- 2021-12 的 `PCI: qcom: pipe_clk_src fixes for pcie-qcom driver` series 解释了：PCIe pipe clock（以及一些其他 clock）在 GDSC 关闭/打开时必须先 park 到安全源（`bi_tcxo`），再切回 PHY 的 pipe clock；上游后来用 `clk_regmap_phy_mux` 在 clock enable/disable 里实现。
- 6.14 的 `clk-regmap-phy-mux.c` 注释（文件头）明确写到：PHY 在关 GDSC 前 disable pipe clock，GCC 的 pipe_clk_src 就 park 到 REF source；GDSC 开后再 enable 回 PHY source。**如果 PHY 没 probe、`pcie_0_pipe_clk` provider 不存在，`gcc_pcie_0_pipe_clk_src` 就是 orphan，controller 的 pipe clock 无法正常 enable。**
- 更严重的是“在资源未使能时做 MMIO”。Manivannan Sadhasivam 在 `PCI: qcom-ep: Enable controller resources like PHY only after refclk is available` 的讨论中给出 Qualcomm 的官方解释：

  > “Atleast on Qcom SoCs, doing a MMIO read without enabling the resources would result in a NoC (Network On Chip) error, which then end up as an exception to the Trustzone and Trustzone will finally convert it to a SoC crash ...”
  > “On Qcom SoCs, this will also lead the SoC to boot into EDL (Emergency Download) mode so that the users can collect dumps.”

  链接：[patchew v2 讨论](https://patchew.org/linux/20240828140108.5562-1-manivannan.sadhasivam@linaro.org/)。
- 映射到 thor：**不要在 PHY/controller 资源没就绪时 `devmem` 读 0x1c00000（PARF）或 0x1c06000（PHY）**。`DOCUMENTATION.md §5.3` 记录的 `peek 0x1c00000` 瞬时复位，正是这种 NoC→TrustZone 路径；它不能证明“PCIe0 永远不可用”，只能证明“裸读未上电/未映射的 PCIe 寄存器会挂”。
- 因此推荐顺序：**A0/A 先只让 PHY probe（不碰 0x1c06000）→ 确认 `pcie_0_pipe_clk_src` 已在 clk_summary → 再考虑 B**。B 的 controller probe 会在 `qcom_pcie_init_2_7_0()` 里写 PARF（`:968-985`），这是第一次真正碰 PCIe0 寄存器；如果 0x1c00000 对 vmid3 没有 stage-2 映射，B 一定 SError，和 PHY 无关。

### 5.2 GIC-ITS / msi-map / iommu-map 历史坑

- 2022-12 的 `arm64: dts: qcom: sm8450: Use GIC-ITS for PCIe0 and PCIe1` 曾导致 Xperia 1 IV 的 ath11k 出现：
  ```text
  arm-smmu 15000000.iommu: Unhandled context fault: fsr=0x402, iova=0x91517088, fsynr=0x640001, cbfrsynra=0x1c00, cb=5
  ```
  链接：[Konrad 的回复](https://lkml.rescloud.iu.edu/2212.2/02674.html#1)。
- 根因不是 GIC-ITS 本身，而是当时 `pcie-qcom` 的 BDF→SID 翻译顺序/`msi-map` 条目写反；后续：
  - `bf79e33cdd89` `PCI: qcom: Enable BDF to SID translation properly`
  - `e64c8111fe94` `arm64: dts: qcom: sm8450: Fix the msi-map entries`
  6.14 已包含这些修复（本地 `sm8450.dtsi` 的 `msi-map` 为 `<0x0 0x5980>, <0x100 0x5981>`）。
- 2026-07 还有一个 `iommu-map` 2-cell 格式修正（`#iommu-cells = <2>` 需要 SID mask），在 6.14 的旧 OF 解析器下不影响启动；如果以后把 6.14 的 OF core 更新到很新，注意这个修正。当前不要手动改 `iommu-map` 的 cell 数，除非同步改驱动/OF。

### 5.3 其他设备的 DTS/补丁参考

1. **sm8450-hdk（最接近的主线参考）**
   - `arch/arm64/boot/dts/qcom/sm8450-hdk.dts:748-769`：
     ```dts
     &pcie0 { status = "okay"; max-link-speed = <2>; };
     &pcie0_phy {
         status = "okay";
         vdda-phy-supply = <&vreg_l5b_0p88>;
         vdda-pll-supply = <&vreg_l6b_1p2>;
     };
     &pcieport0 {
         wifi@0 {
             compatible = "pci17cb,1103";
             reg = <0x10000 0x0 0x0 0x0 0x0>;
             /* 9 路 PMU supply */
         };
     };
     ```
   - WCN6855 PMU 节点在主 dts 的 `:251-320`，是 `qcom,wcn6855-pmu` 的黄金模板；upstream series 见 [lkml 2410.2/04487](https://lkml.rescloud.iu.edu/2410.2/04487.html#1)。

2. **Xiaomi cupid（SM8450，Xiaomi 12）**
   - `ref/sm8450-xiaomi-cupid.dts:176-235` 是 `wcn6855-pmu` 节点；`:791-816` 是 `&pcie0`/`&pcieport0`/`&pcie0_phy`。
   - 它的 `pcie0_phy` 用 `vdda-phy = pm8350_l5`、`vdda-pll = pm8350_l6`；thor 的 vendor 1.2V 是 `pm8350c_l10`，所以 thor 用 L10，不要照抄 cupid 的 L6。
   - cupid 是 SM8450，PHY 用 SM8450 序列是正常的；它只能作为“板级连线/PMU 映射”参考，不能证明 SM8475 PHY 可用。

3. **Nothing Phone (2) / pong（SM8475 + WCN6855）**
   - `ref/sm8475-nothing-pong.dts:156-215` 有 `wcn6855-pmu`，`:720-745` 有 `&pcie0`/`&pcieport0`/`&pcie0_phy`。
   - 它的 `pcie0_phy` 仍用 `qcom,sm8450-qmp-gen3x1-pcie-phy`，没有 2026-07 的 SM8475 PHY 修复；这份 DTS 是很好的板级连线模板，但**不能作为“SM8450 PHY 在 SM8475 工作”的证据**（很可能该 Wi-Fi 路径并未在 mainline 验证过）。

4. **postmarketOS / Nura**
   - Nura wiki 的 Xiaomi 12S Ultra 页面状态是 **not booting / not mainlined yet**（最后编辑 2025-05-29）：[wiki.nura.eco](https://wiki.nura.eco/wiki/Xiaomi_12S_Ultra_(xiaomi-thor)）。
   - 目前没有公开的 thor mainline Wi-Fi 成功记录；不要假设有现成 DTS 可抄。

### 5.4 compatible / num-lanes / max-link-speed

- **不要发明 `qcom,pcie0-1.9.0`**：`1.9.0` 是 `pcie-qcom` 内部的 ops revision，不是 DT compatible。正确 compatible 只有 `qcom,pcie-sm8450-pcie0`（或 `qcom,pcie-sm8450-pcie1` 给 PCIe1）。
- **`num-lanes = <1>`**：`sm8450.dtsi` 的 pcie0 已经写了；不需要在板级重复。WCN6855 是 x1，写 2 会训练失败。
- **`max-link-speed = <2>`**：强烈建议。`sm8450-hdk.dts` 和 `qcom,pcie-sm8450.yaml` 示例都写 `<2>`；WCN6855 是 PCIe Gen2 x1。不写时 DWC 会从 capability 读，可能尝试 Gen3，增加 link training 不确定性。
- **`qcom,pcie-sm8450-pcie0` 的 `msi-map` 条目**：6.14 本地是 `<0x0 &gic_its 0x5980 0x1>, <0x100 &gic_its 0x5981 0x1>`；不要改成 vendor 的 `interrupts`/`interrupt-names` 五中断写法。
- **`iommu-map` SID**：`0x1c00`/`0x1c01` 与 vendor 的 `qcom,smmu-sid-base = <0x1c00>` 一致；不要改成 PCIe1 的 `0x1c80/0x1c81`。

### 5.5 为什么之前 PCIe1 实验会 SError（提醒）

vendor thor 的 PCIe1 是 `pcie1_rp/ispv3_pci`（相机 ISP），不是 WCN6855。PCIe1 的 PARF 基址是 `0x1c08000`，PHY 基址 `0x1c0e000`，和 PCIe0 的 `0x1c00000/0x1c06000` 不同；对 PCIe1 做使能并不能验证 PCIe0 的映射，且会踩到未分配给本 VM 的 ISP 地址。**不要把 `&pcie1`/`&pcie1_phy` 再当作 Wi-Fi 实验对象。** 当前 `out/sm8475-xiaomi-thor.dts:907-917` 的 pcie1 disabled 块可以保留不动。

---

## 6. 两个实验 DTB 的精确 diff 建议

以下 diff 以当前 `out/sm8475-xiaomi-thor.dts` 为 base（第 915–917 行是 `&pcie1_phy { status = "disabled"; };` 的结尾）。只改板级 DTS，不改 `sm8450.dtsi`/`sm8475.dtsi`/`.config`。

### 6.1 实验 A：只开 `pcie0_phy`

```diff
--- a/out/sm8475-xiaomi-thor.dts
+++ b/out/sm8475-xiaomi-thor-A.dts
@@ -915,3 +915,8 @@
 &pcie1_phy {
 	status = "disabled";
 };
+
+/* 实验 A：只开 PCIe0 PHY；pcie0 控制器保持 disabled */
+&pcie0_phy {
+	status = "okay";
+};
```

**A 的预期：**
- 能正常启动超过 5 分钟，无 SError/自动重启；
- `ls /sys/bus/platform/drivers/qcom-qmp-pcie-phy/` 出现 `1c06000.phy`；
- `clk_summary` 中 `pcie_0_pipe_clk`/`gcc_pcie_0_pipe_clk_src` 已建立父子关系；
- `dmesg` 不应出现 `qcom-pcie 1c00000.pcie`（controller 仍 disabled）。

### 6.2 A0：A 仍然复位时的最小化变体

```diff
--- a/out/sm8475-xiaomi-thor.dts
+++ b/out/sm8475-xiaomi-thor-A0.dts
@@ -915,3 +915,10 @@
 &pcie1_phy {
 	status = "disabled";
 };
+
+/* A0：去掉 assigned-clock 写 GCC PCIe RCHNG 寄存器的路径 */
+&pcie0_phy {
+	status = "okay";
+	/delete-property/ assigned-clocks;
+	/delete-property/ assigned-clock-rates;
+};
```

如果 A0 还复位，说明问题不在 PHY 数据寄存器，而在更深层的 GCC PCIe 时钟域或 Gunyah stage-2；此时不要进 B，先解决映射/电源域。

### 6.3 实验 B：PCIe0 controller + PHY + WCN6855

> **前置：** 先把 `f8b4493d5e7e` + `9e953732c3ed` 两个 PHY 补丁 backport 到 6.14（`bae047e91213` binding 可选），否则 B 的 `phy_power_on` 会用错 SM8450 表，link 不会 up。

```diff
--- a/out/sm8475-xiaomi-thor.dts
+++ b/out/sm8475-xiaomi-thor-B.dts
@@ -915,3 +915,21 @@
 &pcie1_phy {
 	status = "disabled";
 };
+
+/* 实验 B：PCIe0 controller + PHY */
+&pcie0 {
+	status = "okay";
+	max-link-speed = <2>;
+	vdda-supply = <&pm8350_l5>;	/* vendor vreg-0p9, 0.88V */
+};
+
+&pcie0_phy {
+	status = "okay";
+	compatible = "qcom,sm8475-qmp-gen3x1-pcie-phy"; /* 需 f8b4493/9e9537 */
+	vdda-phy-supply = <&pm8350_l5>;		/* 0.88V */
+	vdda-pll-supply = <&pm8350c_l10>;	/* 1.2V */
+};
+
+/* 如果 TLMM 已按 DOCUMENTATION.md §5.4 打开，perst/wake/pinctrl 保持继承即可；
+ * 如果 TLMM 仍 disabled，见下面的 B-min。
+ */
```

**B 的 WCN 电源/子节点（可选但推荐，使用 `qcom,wcn6855-pmu`）：**

```diff
@@ -900,6 +927,70 @@
 / {
 	wifi_3v3: regulator-wifi-3v3 {
 		...
 	};
+
+	wcn6855-pmu {
+		compatible = "qcom,wcn6855-pmu";
+		pinctrl-names = "default";
+		pinctrl-0 = <&wlan_en_state>;
+
+		wlan-enable-gpios = <&tlmm 80 GPIO_ACTIVE_HIGH>;
+		bt-enable-gpios = <&tlmm 81 GPIO_ACTIVE_HIGH>;
+
+		vddio-supply = <&pm8350_s10>;
+		vddaon-supply = <&pmr735a_s2>;
+		vddpmu-supply = <&pm8350_s11>;
+		vddpmumx-supply = <&pmr735a_s2>;
+		vddpmucx-supply = <&pm8350_s11>;
+		vddrfa0p95-supply = <&pm8350_s11>;
+		vddrfa1p3-supply = <&pm8350_s12>;
+		vddrfa1p9-supply = <&pm8350c_s1>;
+		vddpcie1p3-supply = <&pm8350_s12>;
+		vddpcie1p9-supply = <&pm8350c_s1>;
+
+		regulators {
+			vreg_pmu_rfa_cmn_0p8: ldo0 { regulator-name = "vreg_pmu_rfa_cmn_0p8"; };
+			vreg_pmu_aon_0p8:    ldo1 { regulator-name = "vreg_pmu_aon_0p8"; };
+			vreg_pmu_wlcx_0p8:   ldo2 { regulator-name = "vreg_pmu_wlcx_0p8"; };
+			vreg_pmu_wlmx_0p8:   ldo3 { regulator-name = "vreg_pmu_wlmx_0p8"; };
+			vreg_pmu_btcmx_0p8:  ldo4 { regulator-name = "vreg_pmu_btcmx_0p8"; };
+			vreg_pmu_pcie_1p8:   ldo5 { regulator-name = "vreg_pmu_pcie_1p8"; };
+			vreg_pmu_pcie_0p9:   ldo6 { regulator-name = "vreg_pmu_pcie_0p9"; };
+			vreg_pmu_rfa_0p8:    ldo7 { regulator-name = "vreg_pmu_rfa_0p8"; };
+			vreg_pmu_rfa_1p2:    ldo8 { regulator-name = "vreg_pmu_rfa_1p2"; };
+			vreg_pmu_rfa_1p7:    ldo9 { regulator-name = "vreg_pmu_rfa_1p7"; };
+		};
+	};
 };
 
+&pcieport0 {
+	wifi@0 {
+		compatible = "pci17cb,1103";
+		reg = <0x10000 0x0 0x0 0x0 0x0>;
+
+		vddrfacmn-supply = <&vreg_pmu_rfa_cmn_0p8>;
+		vddaon-supply = <&vreg_pmu_aon_0p8>;
+		vddwlcx-supply = <&vreg_pmu_wlcx_0p8>;
+		vddwlmx-supply = <&vreg_pmu_wlmx_0p8>;
+		vddpcie1p8-supply = <&vreg_pmu_pcie_1p8>;
+		vddpcie0p9-supply = <&vreg_pmu_pcie_0p9>;
+		vddrfa0p8-supply = <&vreg_pmu_rfa_0p8>;
+		vddrfa1p2-supply = <&vreg_pmu_rfa_1p2>;
+		vddrfa1p8-supply = <&vreg_pmu_rfa_1p7>;
+	};
+};
```

还需要在 `&apps_rsc` 的 `regulators-1` 之后补 PMR735A 的 label（thor 当前没有 `pmr735a_s2/s3/l7`）：

```dts
&apps_rsc {
	regulators-2 {
		compatible = "qcom,pmr735a-rpmh-regulators";
		qcom,pmic-id = "e";
		vdd-s1-supply = <&vph_pwr>;
		vdd-s2-supply = <&vph_pwr>;
		vdd-s3-supply = <&vph_pwr>;
		vdd-l1-l2-supply = <&pmr735a_s2>;
		vdd-l7-bob-supply = <&vreg_bob>;

		pmr735a_s2: smps2 {
			regulator-name = "pmr735a_s2";
			regulator-min-microvolt = <500000>;
			regulator-max-microvolt = <1040000>;
		};
		pmr735a_s3: smps3 {
			regulator-name = "pmr735a_s3";
			regulator-min-microvolt = <435000>;
			regulator-max-microvolt = <2352000>;
		};
		pmr735a_l7: ldo7 {
			regulator-name = "pmr735a_l7";
			regulator-min-microvolt = <2800000>;
			regulator-max-microvolt = <2800000>;
		};
	};
};
```

**B 的前提/注意：**
- 如果 `&tlmm` 仍 disabled，`pcie0` 会因 `pinctrl-0`/`perst-gpios` defer；用 B-min 或打开 TLMM。
- `wcn6855-pmu` 依赖 `pwrseq-qcom-wcn.ko`（`CONFIG_POWER_SEQUENCING_QCOM_WCN=m`，当前未生成）；不入 initramfs 就会永久 defer。
- 如果不想引入 PMU 模块，用 B-min：

```diff
+/* B-min：不建模 WCN PMU，只验证 PCIe0 + ath11k 是否能枚举 */
+&pcie0 {
+	status = "okay";
+	max-link-speed = <2>;
+	/delete-property/ perst-gpios;
+	/delete-property/ wake-gpios;
+	/delete-property/ pinctrl-0;
+	/delete-property/ pinctrl-names;
+};
+&pcie0_phy {
+	status = "okay";
+	compatible = "qcom,sm8475-qmp-gen3x1-pcie-phy";
+	vdda-phy-supply = <&pm8350_l5>;
+	vdda-pll-supply = <&pm8350c_l10>;
+};
+/* 不写 &pcieport0/wifi@0；ath11k 仍会按 PCI ID 17cb:1103 bind */
```

B-min 的代价：没有 PERST 控制、没有 WLAN_EN 控制；如果 ABL 没给 WCN 上电，link 不会 up。它适合先验证“controller 是否能在不碰 TLMM 的情况下活下来”。

### 6.4 编译与启动（示例）

```bash
# 在 WSL 内核树中，假设已把 A/B 片段合入板级 DTS
export ARCH=arm64
export CROSS_COMPILE=aarch64-linux-gnu-
make O=/var/tmp/kbuild -j$(nproc) qcom/sm8475-xiaomi-thor.dtb

# 回读确认节点（可选）
dtc -I dtb -O dts /var/tmp/kbuild/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb | \
  grep -A30 -E 'pcie@1c00000|phy@1c06000'
```

上机仍按项目惯例：`fastboot boot` 只内存引导，不改分区；A/B 实验前保留原 `boot_a`。若 A 复位，换 A0；若 B 复位，换 B-min；**不要在 B 复位后立刻重试**，先通过 ramlog/最后一次串口确认是 PHY init 还是 PARF 访问阶段。

---

## 7. 验收清单（按顺序）

### A / A0
- [ ] 启动 > 5 min，`uptime` 单调增长，无自动重启/SError。
- [ ] `ls /sys/bus/platform/drivers/qcom-qmp-pcie-phy/` 有 `1c06000.phy`。
- [ ] `cat /sys/kernel/debug/clk/clk_summary | grep -E 'pcie_0_pipe|gcc_pcie_0'` 看到 `pcie_0_pipe_clk` 与 `gcc_pcie_0_pipe_clk_src` 的父子关系。
- [ ] `dmesg | grep -iE '1c06000|qmp|SError|watchdog|NoC'` 无异常。
- [ ] `dmesg | grep 'qcom-pcie 1c00000.pcie'` 为空（controller 仍 disabled）。

### B / B-min
- [ ] `dmesg | grep 'qcom-pcie 1c00000.pcie'` 出现 `PCIe Gen.2 x1 link up`（或至少没有 `Phy link never came up`）。
- [ ] `ls /sys/bus/pci/devices/ | grep 0000:01:00.0` 存在。
- [ ] `cat /sys/bus/pci/devices/0000:01:00.0/vendor` = `0x17cb`，`device` = `0x1103`。
- [ ] `dmesg | grep -E 'ath11k_pci|mhi mhi0|wcn6855|chip_id|fw_version'` 出现 §4.3 成功行。
- [ ] `iw dev`/`ip link` 出现 `wlan0`（名字可能 predictable）。
- [ ] 失败时记录：`Phy link never came up` / `phy initialization timed-out` / `failed to fetch board data` / `Unsupported WCN6855 SOC hardware version` / SMMU context fault。

---

## 8. 来源链接

### 本地源码（WSL `/var/tmp/kbuild`，Linux 6.14.0）
- `drivers/pci/controller/dwc/pcie-qcom.c`（`cfg_1_9_0`:1391；`ops_1_9_0`:1358；`get_resources_2_7_0`:906；`init_2_7_0`:933；`config_sid_1_9_0`:1047；`probe`:1582；match:1861）
- `drivers/phy/qualcomm/phy-qcom-qmp-pcie.c`（`sm8450_qmp_gen3x1_pciephy_cfg`:3803；`qmp_pcie_init`:4235；`qmp_pcie_power_on`:4295；`qmp_pcie_vreg_init`:4423；`qmp_pcie_reset_init`:4440；`qmp_pcie_clk_init`:4469；`phy_pipe_clk_register`:4508；`qmp_pcie_register_clocks`:4589；`qmp_pcie_probe`:4787；match:4934）
- `drivers/clk/qcom/gcc-sm8450.c`（`gcc_pcie_0_pipe_clk_src`:310；`gcc_pcie_0_aux_clk`:1624；`gcc_pcie_0_cfg_ahb_clk`:1642；`gcc_pcie_0_clkref_en`:1657；`gcc_pcie_0_phy_rchng_clk`:1683；`gcc_pcie_0_pipe_clk`:1701；clock map:3185）
- `drivers/clk/qcom/clk-regmap-phy-mux.c`（整个文件）
- `arch/arm64/boot/dts/qcom/sm8450.dtsi`（pcie0:1947-2080；pcie0_phy:2082-2109；pcie0_default_state:3823-3845）
- `arch/arm64/boot/dts/qcom/sm8475.dtsi`（`#include "sm8450.dtsi"`；gcc override:57）
- `arch/arm64/boot/dts/qcom/sm8450-hdk.dts`（pcie0/phy:748-769；wcn6855-pmu:251-320）
- `Documentation/devicetree/bindings/pci/qcom,pcie-sm8450.yaml`
- `Documentation/devicetree/bindings/phy/qcom,sc8280xp-qmp-pcie-phy.yaml`
- `Documentation/devicetree/bindings/net/wireless/qcom,ath11k-pci.yaml`
- `drivers/net/wireless/ath/ath11k/{pci.c,mhi.c,qmi.c,core.c,hw.h}`
- `drivers/power/sequencing/pwrseq-qcom-wcn.c`
- `drivers/pci/pwrctrl/pci-pwrctrl-pwrseq.c`
- `drivers/pci/controller/dwc/pcie-designware.c:662`（`PCIe Gen.%u x%u link up`）

工作区事实：
- `facts/downstream-pcie0.txt`、`facts/downstream-wifi-cnss.txt`、`facts/downstream-cnss-pins.txt`、`facts/downstream-regulators.txt`
- `dt/merged_vb_00.dts:20781`（vendor pcie0）、`:1639-1667`（GDSC）、`:6611-6729`（pm8350 LDO）、`:7040-7112`（pm8350c LDO）
- `ref/sm8450-xiaomi-cupid.dts:176-235, 526-599, 791-816`
- `ref/sm8475-nothing-pong.dts:156-215, 720-745`
- `out/sm8475-xiaomi-thor.dts`（当前板级 DTS；第 232、300、476-477、544-546、907-917 行）
- `out/STATUS-2026-12-04.md §5`（之前 PCIe1 实验记录）

### 上游邮件/提交
- [PATCH v5 0/5] qcom: add support for PCIe on SM8450 platform — https://lore-kernel.gnuweeb.org/linux-pci/YcJksCyV11ssaRIF@robh.at.kernel.org/T/#u
- `PCI: qcom: Add SM8450 PCIe support` — https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=1c5aa0372634655d47b04f82373336645719fc7c
- `PCI: qcom: Enable BDF to SID translation properly` — https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=bf79e33cdd89db498e00a6131e937259de5f2705
- `arm64: dts: qcom: sm8450: Fix the msi-map entries` — https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=e64c8111fe9480be73034828df1826c8e4c678c
- `phy: qcom: qmp-pcie: Add pcs_lane1 offset to V5 offsets` — https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=f8b4493d5e7e19682abcf538a9faad012b5ef69e
- `phy: qcom: qmp-pcie: Add support for SM8475 Gen3x1 PCIe0 port` — https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=9e953732c3ed02b19698bf4af05396a3573681e1
- `dt-bindings: phy: qcom,sc8280xp-qmp-pcie-phy: Add SM8475 QMP PHY` — https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=bae047e91213a7b8f86b70f0f48f38374a73d5ea
- [PATCH v2 3/3] SM8475 Gen3x1 PCIe0 port（含完整 diff）— https://patchew.org/linux/20260715-sm8475-bup-pcie-v2-0-48bd91a19abf@proton.me/20260715-sm8475-bup-pcie-v2-3-48bd91a19abf@proton.me/
- [PATCH v6 6/6] sm8450-hdk: model the PMU of the on-board wcn6855 — https://lkml.rescloud.iu.edu/2410.2/04487.html#1
- GIC-ITS 导致 Xperia 1 IV ath11k SMMU fault 的讨论 — https://lkml.rescloud.iu.edu/2212.2/02674.html#1
- `PCI: qcom-ep: Enable controller resources like PHY only after refclk is available`（Qualcomm NoC→TrustZone 解释）— https://patchew.org/linux/20240828140108.5562-1-manivannan.sadhasivam@linaro.org/
- [PATCH] `clk: qcom: gcc-sm8250: Do not turn off PCIe GDSCs during gdsc_disable()`（PWRSTS_RET_ON 背景）— https://patchew.org/linux/20240719134238.312191-1-manivannan.sadhasivam@linaro.org/
- WCN6856 hw2.1 固件差异 — https://bugs.launchpad.net/ubuntu/jammy/+source/linux-firmware/+bug/1954938
- WCN6856 hw2.0 成功 dmesg 样例 — https://launchpad.net/ubuntu/+source/linux-oem-5.14/+bug/1954938/comments/10
- Nura（原 postmarketOS）Xiaomi 12S Ultra 页面 — https://wiki.nura.eco/wiki/Xiaomi_12S_Ultra_(xiaomi-thor)

---

## 9. 一句话建议

**先做 A0/A（只开 PHY，删掉 assigned-clock 写 GCC 的路径），确认 `pcie_0_pipe_clk_src` 注册且不复位；然后 backport `f8b4493d5e7e` + `9e953732c3ed`，把 `pcie0_phy` 换成 `qcom,sm8475-qmp-gen3x1-pcie-phy`，再做 B。B 的第一次 PARF 访问是真正的分水岭：如果 0x1c00000 对 vmid3 没有 stage-2 映射，B 会 SError，这与 PHY/ATH11K 无关；此时应停手，先解决 Gunyah 映射/电源域，而不是继续改 Wi-Fi DTS。**
