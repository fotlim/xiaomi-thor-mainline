# Task A（显示）—— 计划与关键认知修正（2026-12-05）

> 目标：让这块 **cmd-mode + DSC** 面板真正出图（不是只有 DSI 内部测试图案）。

## 1. 已确认的事实（来自多天实验，可信）

1. **DSI→面板 物理链路正常**：用 DSI 内部测试图案（`thor,test-pattern`）能在屏上看到
   **正确的 2‑slice 几何分界（x=720）**。说明 DSI PHY / lane(0123) / 面板初始化命令 / DSC 使能
   这些"链路层"是通的。
2. **DSC 参数与 vendor 逐项一致**：`dsi_populate_dsc_params()`（bpc=10、slice 720×25 ×2）与
   vendor PPS 的 17 个字段完全相同（见 `STATUS-2026-12-02`）。
3. **面板是纯 cmd-mode**：vendor 8 个 timing 全为 cmd；video-mode 会 MDP FIFO underflow，不通。
4. 之前"蓝屏/紫屏固定不变"时期，`paint` 之后屏幕无变化——曾误判。

## 2. ★关键认知修正（本次通读代码得出，推翻此前"死结"结论）

此前 `STATUS-2026-12-04` 的结论是：**"DSI 在 cmd-mode 下从 DRAM 取数，取到的是原始像素，
所以面板解不对，需要 DPU 把 DSC 压缩帧写进 DRAM"**。**这个结论其实是"本地 hack 造成的假象"**：

* **`dpu_encoder_phys_cmd_trigger_start()` 里被塞了一段 `thor 本地补丁`**（构建树
  `dpu_encoder_phys_cmd.c` 中段），它每帧调用
  `msm_dsi_host_set_frame_dma(host, msm_framebuffer_paddr0(fb), fb->width*fb->height)`
  并 `msm_dsi_host_trigger_cmd_frame()`。
* **`msm_dsi_host_set_frame_dma` / `msm_dsi_host_trigger_cmd_frame` 是本地新增函数**
  （`dsi_host.c:2399/2414`），**不在上游 mainline 6.14 里**。它们做的事情就是
  "把 DSI 的帧 DMA 基址设成用户 framebuffer 的物理地址"。
* 而 `msm_framebuffer_paddr0(fb)` 指向的是**原始合成帧缓冲（RGB 像素）**，里面**没有 DSC 码流**。
  于是 DSI 读到原始像素 → 面板按 DSC 解 → 必然花屏/蓝屏。**这正是 v22/v24 实验看到的现象。**

⇒ **主线"正常"的 cmd-mode + DSC 路径并不是"DSI 从 DRAM 取原始帧"，而是
DPU 的 DSC 编码器（`dpu_hw_dsc`）压缩后经 ping‑pong → DSI 接口发出去。**
`Pixel 3 的 sw43408 面板`（同样 cmd-mode + DSC，`panel-lg-sw43408.c` 上游已有）就是这样跑的，
证明主线**存在** cmd-mode+DSC 的可用路径。我们之前被本地 hack 带偏了。

## 3. 主线相关积木盘点（6.14 现状）

| 组件 | 主线状态 | 对 thor 的意义 |
|---|---|---|
| `dpu_hw_dsc.c`（DPU DSC 编码器） | ✅ 有 | 压缩在 DPU 侧做 |
| `dpu_encoder_phys_cmd.c` | ✅ 有（但被本地 hack 改过） | cmd-mode 帧触发点 |
| `dpu_hw_cdm.c`（Command DMA） | ✅ 有 | **但 `needs_cdm` 只对 WB/DP(YUV) 置位，注释明写"DSI 等其它接口不支持 CDM"** ⇒ 对 DSI 无用 |
| `dpu_hw_cwb.c`（Concurrent Writeback） | ✅ 有 | 可把帧写 DRAM；**但 sm8450 catalog 只定义了 `pingpong_cwb_0/1`，没设 `.cwb`/`cwb_count`** ⇒ 当前未接线 |
| `dpu_8_1_sm8450.h`（本机 DPU 8.1 catalog） | ✅ | 定义了 `pingpong_cwb_0/1`，但无 `.cdm`、无 `.cwb` 数组 |
| 上游 CWB 系列（Jessica Zhang v6，14 patch） | 2025‑03 已入 **6.15** | 本机 6.14 尚未含；如需 CWB 可 backport |
| Jun Nie `cwb-upstream-v1`（8 patch，2026‑11） | 新，quad‑pipe 多 CWB 对 | 参考/跟踪 |
| Zhang Jiaxi `RFC drm/msm: correct DSC RGB and command-mode vblank handling`（2026‑10） | RFC | 与 cmd-mode+DSC 正确性强相关，跟踪 |

## 4. 建议路线（按顺序）

**第 0 步（先做，最关键）——回到主线正统路径**
1. **移除本地 hack**：删掉 `dpu_encoder_phys_cmd_trigger_start()` 里的
   `msm_dsi_host_set_frame_dma(...)`/`trigger_cmd_frame(...)` 段（以及 `dsi_host.c` 里那两个本地函数，
   或至少不再调用）。
2. 让 cmd-mode 编码器走"标准 DPU DSC → ping‑pong → DSI intf"路径。

**第 1 步——确认 DPU DSC 真的被编进流水线**
* 校验 `dpu_encoder_get_topology()`：`num_dsc / num_lm / num_intf` 是否为面板实际拓扑
  （此前已定 1:1:1 单 DSC、2 slice，并修 `DSC_MODE_MULTIPLEX` 在 `slice_count>1` 时默认置位，
  见 `STATUS-2026-12-03`）。
* 校验 CTL 配置：`dpu_hw_ctl` 的 `setup_intf_cfg_v1()` 是否把 **DSC 块 + cmd intf** 都写进
  `CTL_DSC_ACTIVE`/`CTL_..._ACTIVE` 位图（多 slice/多 DSC 时要 OR，不是覆盖）。
* 校验 ping‑pong 与 intf/DSC 的绑定（`dpu_rm` 分配）。

**第 2 步——加寄存器级调试，定位"数据在哪断"**
* 在 `dpu_hw_dsc_config` 后 dump `DSC_CMN_MAIN_CNF/ENC_DF_CTRL/...` 实际写入值，对比
  vendor `sde_hw_dsc_config.5290`（反汇编已知，见 STATUS‑12‑02）。
* dump `CTL` 的 ACTIVE 位图、PP 的 `PP_..._CONFIG`、DSI 的 `DSI_..._TIMING`/`PPS`。
* 目标：确认 DSC 编码器在跑、压缩输出确实进了 ping‑pong、DSI 从 intf 而非 frame_dma 取数。

**第 3 步——真机闭环（需要用户看屏）**
* 开机 → `fbbars`/`fbmap` 填色 → 用户确认是"8 条黑白竖条 / 纯色"而不是花屏/蓝屏。
* 这一步无法离线判定，必须有人在屏前看。

**第 4 步（仅当主线 PP→DSI 路径在 DPU 8.1 上确实不可用时的后备）**
* 方案 X：**CWB 写 DRAM** —— 给 `dpu_8_1_sm8450.h` 补 `.cwb` 数组 + `.cwb_count`（参照
  `dpu_8_4_sa8775p.h` 的写法），让 DPU 把（DSC 压缩后的）帧写到一块 DRAM 缓冲，再让 DSI 的
  cmd-dma 从**那块缓冲**取（此时"DSI 从 DRAM 取"才有意义——因为缓冲里是压缩码流）。
* 方案 Y：确认 sm8475 DSI 是否支持**DSI 内部 DSC**（转 `dsi_host.c` 的 DSC 硬件配置），
  若支持则 DSI 可自行压缩原始帧。

## 5. 风险与备注
* 修改 DSC/CTL 时序若写错，面板可能花屏/黑，但**不会砖机**（`fastboot boot` 内存引导，重启回 Android）。
* CWB 系列若 backport，注意 6.14→6.15 跨度，`dpu_rm` 的 CRTC 重构是前置（v4/v6 系列有此重构）。
* `needs_cdm` 的 DSI 限制是硬编码的（`dpu_encoder.c` 注释），不要指望 CDM 解决 DSI 的 cmd-DSC。

## 6. 交付验收
屏上能稳定显示 `fbbars` 的 8 条黑白竖条（60fps、无花屏、无 underflow），即视为 cmd-mode+DSC 打通。
