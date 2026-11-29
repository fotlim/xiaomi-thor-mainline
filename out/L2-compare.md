# L2 取值比对：thor 主线 DTS vs 原厂下游 DT

| 项目 | 原厂下游 DT | 我们的 DT | 结果 | 备注 |
|---|---|---|---|---|
| UFS vcc | `pm8350_l7` | `pm8350_l7` | OK |  |
| UFS vccq | `pm8350_l9` | `pm8350_l9` | OK |  |
| UFS vcc 电流上限 | `<0x10c8e0>` | `<0x10c8e0>` | OK |  |
| UFS vccq 电流上限 | `<0x124f80>` | `<0x124f80>` | OK |  |
| UFS PHY vdda-phy | `pm8350_l5` | `pm8350_l5` | OK |  |
| UFS PHY vdda-pll | `pm8350c_l10` | `pm8350c_l10` | OK |  |
| UFS reset GPIO | `TLMM pin 210 active_low` | `TLMM pin 210 active_low` | OK |  |
| USB2 PHY vdd | `pm8350_l5` | `pm8350_l5` | OK |  |
| USB2 PHY vdda12 | `pm8350c_l10` | `pm8350c_l10` | OK |  |
| repeater vdd3 | `pm8350_l2` | `pm8350_l2` | OK |  |
| repeater vdd18 | `pm8350_s10` | `pm8350_s10` | OK |  |
| repeater reset GPIO | `PMIC pin 7 active_high` | `PMIC pin 7 active_high` | OK |  |
| dwc3 maximum-speed | `"high-speed"` | `"high-speed"` | OK |  |
| dwc3 dr_mode | `"otg"` | `"peripheral"` | OK(有意) | 调试期固定 peripheral，方便 adb/ssh gadget；otg 需 pmic-glink 角色切换 |

## 稳压器电压范围（uV, min/max）

| regulator | 原厂下游 DT | 我们的 DT | 结果 |
|---|---|---|---|
| pm8350_s10 | 1800000 / 1800000 | 1800000 / 1800000 | OK |
| pm8350_s11 | 382000 / 1170000 | 382000 / 1170000 | OK |
| pm8350_s12 | 1224000 / 2040000 | 1224000 / 2040000 | OK |
| pm8350_l2 | 2700000 / 3300000 | 2700000 / 3300000 | OK |
| pm8350_l5 | 720000 / 958000 | 720000 / 958000 | OK |
| pm8350_l7 | 2400000 / 3544000 | 2400000 / 3544000 | OK |
| pm8350_l9 | 1200000 / 1304000 | 1200000 / 1304000 | OK |
| pm8350c_l2 | 1800000 / 1980000 | 1800000 / 1980000 | OK |
| pm8350c_l9 | 3300000 / 3300000 | 3300000 / 3300000 | OK |
| pm8350c_l10 | 1200000 / 1304000 | 1200000 / 1304000 | OK |

## 保留内存（按 reg 值匹配，地址+长度一致即视为对上）

| 原厂区域 | reg（基址 长度） | 我们的 dtb 里 | 结果 |
|---|---|---|---|
| hyp_region@80000000 | `x00 x80000000 x00 x600000` | `memory@80000000` | OK |
| xbl_dtlog_region@80600000 | `x00 x80600000 x00 x40000` | `memory@80600000` | OK |
| aop_image_region@80800000 | `x00 x80800000 x00 x60000` | `memory@80800000` | OK |
| aop_cmd_db_region@80860000 | `x00 x80860000 x00 x20000` | `memory@80860000` | OK |
| aop_config_region@80880000 | `x00 x80880000 x00 x20000` | `memory@80880000` | OK |
| tme_crash_dump_region@808a0000 | `x00 x808a0000 x00 x40000` | `memory@808a0000` | OK |
| tme_log_region@808e0000 | `x00 x808e0000 x00 x4000` | `memory@808e0000` | OK |
| uefi_log_region@808e4000 | `x00 x808e4000 x00 x10000` | `memory@808e4000` | OK |
| smem_region@80900000 | `x00 x80900000 x00 x200000` | `memory@80900000` | OK |
| cpucp_fw_region@80b00000 | `x00 x80b00000 x00 x100000` | `memory@80b00000` | OK |
| cdsp_secure_heap_region@80c00000 | `x00 x80c00000 x00 x4600000` | `memory@80c00000` | OK |
| video_region@85700000 | `x00 x85700000 x00 x700000` | `memory@85700000` | OK |
| slpi_region@88000000 | `x00 x88000000 x00 x1900000` | `memory@88000000` | OK |
| cdsp_region@89900000 | `x00 x89900000 x00 x2000000` | `memory@89900000` | OK |
| ipa_fw_region@8b900000 | `x00 x8b900000 x00 x10000` | `memory@8b900000` | OK |
| ipa_gsi_region@8b910000 | `x00 x8b910000 x00 xa000` | `memory@8b910000` | OK |
| gpu_microcode_region@8b91a000 | `x00 x8b91a000 x00 x2000` | `memory@8b91a000` | OK |
| spss_region_region@8ba00000 | `x00 x8ba00000 x00 x180000` | `memory@8ba00000` | OK |
| spu_tz_shared_mem@8bb80000 | `x00 x8bb80000 x00 x60000` | `memory@8bb80000` | OK |
| spu_modem_shared_mem@8bbe0000 | `x00 x8bbe0000 x00 x20000` | `memory@8bbe0000` | OK |
| mpss_region@8bc00000 | `x00 x8bc00000 x00 x13200000` | `memory@8bc00000` | OK |
| cvp_region@9ee00000 | `x00 x9ee00000 x00 x700000` | `memory@9ee00000` | OK |
| camera_region@9f500000 | `x00 x9f500000 x00 x800000` | `memory@9f500000` | OK |
| adsp_region@9fd00000 | `x00 x9fd00000 x00 x3100000` | `memory@9fd00000` | OK |
| xbl_ramdump_region@a6b80000 | `x00 xa6b80000 x00 x280000` | `memory@a6b80000` | OK |
| xbl_sc_region@a6e00000 | `x00 xa6e00000 x00 x40000` | `memory@a6e00000` | OK |
| global_sync_region@a6f00000 | `x00 xa6f00000 x00 x100000` | `memory@a6f00000` | OK |
| ramoops@0xa7000000 | `x00 xa7000000 x00 x400000` | `ramoops@a7000000` | OK |
| splash_region | `x00 xb8000000 x00 x2b00000` | `splash_region@b8000000` | OK |
| qheebsp_reserved_region@e0000000 | `x00 xe0000000 x00 x600000` | `memory@e0000000` | OK |
| cpusys_vm_region@e0600000 | `x00 xe0600000 x00 x400000` | `memory@e0600000` | OK |
| hyp_reserved_region@e0a00000 | `x00 xe0a00000 x00 x100000` | `memory@e0a00000` | OK |
| trust_ui_vm_qrtr@e55f3000 | `x00 xe55f3000 x00 x9000` | `memory@e55f3000` | OK |
| trust_ui_vm_vblk0_ring@e55fc000 | `x00 xe55fc000 x00 x4000` | `memory@e55fc000` | OK |
| trust_ui_vm_swiotlb@e5600000 | `x00 xe5600000 x00 x100000` | `memory@e5600000` | OK |
| tz_stat_region@e8800000 | `x00 xe8800000 x00 x100000` | `memory@e8800000` | OK |
| tags_region@e8900000 | `x00 xe8900000 x00 x1200000` | `memory@e8900000` | OK |
| qtee_region@e9b00000 | `x00 xe9b00000 x00 x500000` | `memory@e9b00000` | OK |

> 保留内存：38 处按 reg 对上；另有 1 处（rmtfs）为有意移除，见备注。

**汇总：一致 24 项，不一致 0 项**
