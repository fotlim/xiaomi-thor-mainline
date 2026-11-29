# 计划：给 Thor 写主线 panel 驱动（下一步）

> 数据已经齐了。这份文档是"明天怎么动手"的清单，不含代码。

## 1. 目标面板

| 项 | 值（来自 live DT）|
|---|---|
| 名字 | `xiaomi 38 0c 0a cmd mode dsc dsi panel` |
| DT 节点 | `/soc/qcom,mdss_mdp@ae00000/qcom,mdss_dsi_l1_38_0c_0a_dsc_cmd` |
| 模式 | `dsi_cmd_mode`（命令模式，要 TE 信号）|
| 分辨率 | 1440x3200 |
| 位深 | `qcom,mdss-dsi-bpp = 10`（DSC 压缩，bpc/bpp = 8/8，slice 360x8）|
| 拓扑 | `qcom,display-topology = <2 2 1>`、`qcom,compression-mode = "dsc"` |
| timing | 8 档（wqhd 1/10/24/30/40/60/90/120 Hz）|
| 亮度 | `bl_ctrl_dcs`（DSI 命令控亮度，`bl-max-level = 0x7ff`）|
| 供电 | vci 3.0 V（tlmm gpio75）、vddio 1.8 V（gpio74）、vddd 1.5 V（gpio64）——**tlmm 被 hypervisor 挡住，只能用 `regulator-boot-on`** |
| 复位 | `qcom,platform-reset-gpio`（tlmm，同样被挡 → 只能假设 ABL 已释放）|

数据文件：`out/panel-l1_38_0c_0a.dts`（168 KB，含全部 timing + on/off/timing-switch 命令 + DSC 参数）。

## 2. 主线那边需要什么

1. **`CONFIG_DRM_MSM=y`** —— 已完成配置修复（见 STATUS 8.2），等 `Image-thor-614drm` 验证。
2. **DTS**：
   - `&mdss` / `&mdss_dsi0` / `&mdss_dsi0_phy` 打开
   - `&mdss_dsi0` 下挂 `panel@0 { compatible = "xiaomi,l1-38-0c-0a"; ... }`
   - 三个 `regulator-fixed`（vci/vddio/vddd，`regulator-boot-on; regulator-always-on;`，不给 GPIO）
3. **面板驱动**（新文件，主线风格）：
   - `drivers/gpu/drm/panel/panel-xiaomi-l138-0c-0a.c`
   - `struct drm_panel_funcs`：`prepare/unprepare/enable/disable/get_modes`
   - 初始化：把 `qcom,mdss-dsi-on-command` 那串按 **6 字节头 + payload** 拆开，逐条用
     `dsi_generic_write(dsi, datatype, payload, len)` 发；头里的 delay 字段用 `usleep_range` 复现
   - 8 档 timing：先只实现 **60 Hz（`timing@wqhd_60hz_index_00`）**一张 mode，跑通再补
   - 亮度：`mipi_dsi_dcs_set_display_brightness()`（`bl_ctrl_dcs`）
   - TE：`qcom,mdss-dsi-te-using-te-pin` + `te-check-enable` → 主线对应
     `dsi->mode_flags |= MIPI_DSI_MODE_VIDEO` 不行（这是 cmd mode），要看 `msm_dsi` 对
     `MIPI_DSI_MODE_CMD`/TE 的支持情况
4. **Kconfig/Makefile**：`CONFIG_DRM_PANEL_XIAOMI_L138` 之类，加进 `drivers/gpu/drm/panel/`

## 3. 风险（按概率从高到低）

1. **DSC**：面板是 DSC 压缩 + cmd mode。主线 msm 的 DPU/DSC 支持在 sm8450 上是否完整，
   需要看 `drivers/gpu/drm/msm/disp/dpu1/dpu_dsc*` 和 sm8450 的 DSC 配置。如果 DSI 侧
   DSC 不通，面板会黑屏（或花屏）。
2. **TE 信号**：cmd mode 面板要 TE，TE 脚也是 tlmm GPIO（被挡）—— 可能需要退化成
   "no TE / 内部 vsync" 模式，或者干脆用 video mode 试（但这颗面板只有 cmd mode 时序）。
3. **供电/复位**：全靠 `regulator-boot-on` 假设 ABL 已经打开；如果 mainline 启动时
   regulator core 把它们关了（没有 `always-on`），面板会掉电。
4. **DSI PHY tuning**：`qcom,mdss-dsi-panel-phy-timings` 的 14 个字节要翻译成主线的
   `dsi_phy_7nm` 参数（主线用 `struct dsi_phy_cfg` + 每块的 timing 表）。

## 4. 落地顺序（建议）

1. 等 `Image-thor-614drm` → 确认 `/sys/bus/platform/drivers/msm` 下能看到
   `ae00000.display-subsystem`，`/sys/class/drm` 里除了 simpledrm 还多出 msm 的 card
2. 写最小 panel 驱动（只有 60 Hz + on-command + 不控亮度）→ 启动看 `card0-DSI-1` 是不是
   `connected`、有没有 1440x3200 mode
3. 通了再补：8 档 timing、亮度、TE、DSC 参数
4. 最后：把 simpledrm 从 DTS 里去掉（让 msm 接管），确认屏幕上有画面