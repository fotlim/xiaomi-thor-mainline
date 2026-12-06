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

## 2. ★数据通路的准确认知（通读 dsi_host.c / dpu_encoder_phys_cmd.c 后修正）

> 说明：先前我一度说"DSI 从 DRAM 取数是本地 hack 的假象"——**该说法不准确，现更正如下。**

* 主线 cmd-mode 的 DSI **本来就用"命令 DMA（command DMA）"把一帧从内存取出、按 MIPI DCS
  长包发给面板**：`dsi_update_dsc_timing()` 配 `COMMAND_COMPRESSION_MODE_CTRL`；
  `dsi_timing_setup()` 配 `CMD_MDP_STREAM0_CTRL/TOTAL`（WC = slice_chunk_size+1，H/V total）；
  `REG_DSI_CMD_DMA_CTRL` 的 `FROM_FRAME_BUFFER` 位表示"数据源是内存里的帧缓冲"。
* 本地补丁 `msm_dsi_host_set_frame_dma()` / `msm_dsi_host_trigger_cmd_frame()`
  （`dsi_host.c:2399/2414`，非上游 API）做的事＝**每帧把命令 DMA 的 base/len 写死成"用户
  framebuffer 的物理地址"（`msm_framebuffer_paddr0`）再 SW 触发**。**方向本身没错**（就是
  "从内存取一帧"），**错在它指向的 buffer 是原始合成帧（RGB 像素），不是 DSC 压缩码流**
  ⇒ 面板按 DSC 解必然花屏/蓝屏（v22/v24 现象）。

⇒ **真正的缺口 = "谁把 DSC 压缩后的帧写进一块 DRAM 缓冲，再把 DSI 命令 DMA 指过去"。**
mainline 里 DPU 的 DSC 输出进的是 ping‑pong 硬件通路，**没有落到 DSI 命令 DMA 读的那块内存**。
这正是要补的一环（CWB / writeback 或等效的"DPU 写 DRAM"路径）——与用户说的 **CWB** 方向一致。
也就是说 `STATUS-2026-12-04` 的原始结论（"DPU 要把压缩帧写进 DRAM、DSI 从该缓冲取"）**本质是对的**，
只是当时把"指针指向原始 fb"当成了"DRAM 路径不可行"。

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

## 7. 实现清单（精确到文件 / 函数 / 寄存器；供逐项执行）

> 构建树 `/var/tmp/kbuild` 现状：dsi+dpu 里共有 **88 处 `thor` 实验标记**，处于重度实验态。
> 动手前建议先把这些实验旋钮理清（很多是用 DT 开关的临时调试），再按下面推进。

### 7.1 现状（已核实）
- `dsi_host.c`：命令 DMA 路径齐全；`dsi_update_dsc_timing()`、`dsi_timing_setup()`（含
  `CMD_MDP_STREAM0_CTRL/TOTAL`）都在；`FROM_FRAME_BUFFER` 默认置位；`REG_DSI_TRIG_CTRL`
  为 `MDP_TRIGGER(NONE) + DMA_TRIGGER(SW)`。本地 hack 函数 `msm_dsi_host_set_frame_dma()/
  trigger_cmd_frame()` 及 `dpu_encoder_phys_cmd_trigger_start()` 里的每帧调用是要点。
- `dpu_encoder_phys_cmd.c`：`trigger_start` 里那段 `set_frame_dma(fb_paddr, w*h)` 指向原始 fb。
- 面板：`dpu_hw_dsc.c/.h`（DPU DSC）、`dpu_hw_cwb.c/.h`（CWB mux，含 `struct dpu_hw_cwb`/
  `config_cwb`）**都在 6.14 树里**；但 `catalog/dpu_8_1_sm8450.h` **只定义了 `pingpong_cwb_0/1`，
  没有 `.cwb` 数组 / `.cwb_count`** ⇒ CWB 未接线。（**补充**：连 `sa8775p` 的 6.14 catalog 也没有
  `.cwb`——完整 CWB 是 6.15 才接线的，且用途是"clone/录屏到 WB 连接器"，**不是**喂 cmd‑DSI 的源，
  所以不能指望"rebase CWB 系列"直接解决本问题。）
- **交付镜像现状（真机实测）**：`/dev/dri` 有 `card1`+`renderD128`；`/sys/class/drm` 有
  **`card1-Writeback-1`（DPU 写回连接器可用）**，但 `/proc/fb` 为空、**无 DSI/面板连接器**。
  ⇒ 交付镜像只开 GPU+写回、未开面板。**做显示实验需另用"面板已启用"的镜像/DTB（见 `out/experiments/`
  的 `thor-panel*.dtb` / `Image-thor-614v*`）**；好消息是可用 Writeback 连接器在"不看屏"的情况下
  验证 DPU→DRAM 写回。

### 7.2 待做（按顺序）
1. **给 `catalog/dpu_8_1_sm8450.h` 接线 CWB**：参照 `catalog/dpu_8_4_sa8775p.h` 的
   `sm8450_cwb[]` + `.cwb = ...` + `.cwb_count = ARRAY_SIZE(...)`；CWB mux 与 `pingpong_cwb_0/1`
   对应（`input = CWB_MODE_INPUT_...`）。核对 DPU 8.1 的 CWB 寄存器偏移（`CWB_...`）。
2. **分配一块 DRAM 输出缓冲（DSC 压缩后大小）**，让 CWB 每帧把（含 DSC 的）帧写进去。
   *关键待确认*：CWB 的 tap 点是否在 DSC 之后（要出"压缩码流"而不是原始像素）；若 CWB 只能
   出原始像素，则改走 "DPU DSC → WB(CDM) → DRAM"，或确认 sm8475 DSI 是否支持**DSI 内部 DSC**。
3. **把 DSI 命令 DMA 指向该缓冲**：改 `dpu_encoder_phys_cmd_trigger_start()` 里的
   `set_frame_dma(缓冲 paddr, 压缩长度)`（替换 `msm_framebuffer_paddr0(fb)`）；长度按
   `slice_chunk_size*slice_per_intf*height` 精确算，勿用 `w*h` 粗略值（会超 24 位截断）。
4. **清理实验旋钮**：把 88 处 `thor` 调试用 DT 开关收敛为默认正确行为（尤其
   `thor,cmdtrig-wc/0x100/0x104`、`thor,no-from-fb`、`thor,framedma-shift` 等），避免互相干扰。
5. **寄存器级验证**：`thor-cmdcfg`/`thor-dsc-timing`/`thor-push` 打印确认
   `S0_CTRL/S0_TOTAL` 非 0、DSC `CCOMP/CCOMP2` 正确、`cmd_dma_done` 心跳在涨、无 DSI ERROR。
6. **真机闭环**：`fbbars` 看 8 条黑白竖条（需用户看屏）。

## 7.3 风险
- 改 CWB/DSC 时序写错→花屏/黑，但不会砖机（`fastboot boot` 内存引导，重启回 Android）。
- CWB 系列在 6.15 才合入完整版；本机 6.14 有 `dpu_hw_cwb.c` 但若需 v6 系列的 `dpu_rm` 重构，
  要评估 backport 工作量（参考 Jessica Zhang v6 14 patch / Jun Nie quad-pipe v1）。

## 8. ★★ 本轮重大进展：显示 bring-up 已修复（2026-12-05，真机验证）

### 8.1 根因：DTB 缺 OF-graph 端口连线 → `dsi_bind` 返回 -19
用 `ZE7` 造的面板 DTB（往 `&mdss_dsi0` 下塞 `panel@0`）虽然面板能 probe，但日志报：
```
msm_dpu ae01000.display-controller: failed to bind ae94000.dsi (ops dsi_ops): -19
msm_dpu ae01000.display-controller: adev bind failed: -19
```
定位：`dsi.c:dsi_bind()` 里 `devm_drm_of_get_bridge(dev, of_node, 1, 0)` 取 **DSI 的输出端口
port@1** 对应的 bridge；如果 DTB 里没有把 panel 连到 DSI 的 `mdss_dsi0_out`（endpoint 无
remote-endpoint），就返回 `-ENODEV(-19)` → 整个 DRM 不初始化（只剩 bootloader 的 simpledrm）。
`sm8450.dtsi` 的 `mdss_dsi0` 已定义 `port@0→dpu_intf1_out`、`port@1(mdss_dsi0_out 空)`；
**只要在 board DTS 里补 `panel@0 { port { panel_in: endpoint { remote-endpoint=<&mdss_dsi0_out>; }; }; };`
和 `&mdss_dsi0_out { remote-endpoint=<&panel_in>; };` 即可**（`scripts/ZR3_panel_dtb.sh` 已实现）。

### 8.2 修复后实测（`Image-thor-r2diag` + `thor-panel.dtb`，真机）
```
panel-xiaomi-l138 ae94000.dsi.0: thor-dsc-cfg: slice=720x25 count=2 bpc=8 bpp=128 pic=1440x3200
msm_dpu ae01000.display-controller: bound ae94000.dsi (ops dsi_ops)     ← dsi_bind 成功
msm_dpu ae01000.display-controller: bound 3d00000.gpu (ops a3xx_ops)
[drm] Initialized msm 1.12.0 ... minor 1
[drm] fb0: msmdrmfb frame buffer device                                 ← 真 DRM 显示起来
panel-xiaomi-l138 ae94000.dsi.0: xiaomi l138 panel probed (1440x3200, DSC 10bpc/8bpp)
thor-dsc-final: slice=720x25 chunk=720 bpc=8 bpp=128 lbd=9 ... ret=0
thor-dsc-timing: cmd=1 hdisplay=1440 slice_per_intf=2 total_bytes=1440 bytes_per_pkt=720 eol=0 pkt_per_line=2
thor-cmdcfg: CTRL=.. DMA_CTRL=.. S0_CTRL=02d10039 S0_TOTAL=0c8000f0 CCOMP=39003941 CCOMP2=000002d0
thor-push: cmd_dma_done=1..4                                           ← 命令 DMA 每帧完成
thor-dpu-dsc: slices_this_frame=2 intf_ip_w=1440 enc_ip_w=1440 initial_lines=2 mode=0x2 slice=720x25
```
`no-from-fb`（清 FROM_FRAME_BUFFER）变体同样 `bound ae94000.dsi` + fb0 msmdrmfb + cmd_dma 心跳。
⇒ **整条 DSI/DPU/面板/DSC 流水线已完整初始化并运行。**

### 8.3 仍待解决 / 待确认
- **屏幕内容是否正确未知（需人看屏）**：默认配置下命令 DMA 读的是 `msm_framebuffer_paddr0(fb)`
  的**原始像素**，而面板要 DSC 码流 → 很可能仍花屏。需用 `fbbars`/`fbmap` + 人眼确认，
  或按 §7 把「DSC 压缩帧落 DRAM」接上。
- **bpc 默认 8，但面板是 10bit**：`thor-dsc-cfg` 显示 `bpc=8`，需用 DT 旋钮改成 10（此前实验用
  `thor,dsc-*` 覆盖）以匹配 vendor。
- `Image-thor-r2diag` 是显示实验镜像（含 BT 配置，体积 51.6MB），**不作为交付镜像**；交付仍用
  `thor-final.img`（= Image-thor-614bn2 + 614final.dtb，GPU/电池/ADSP 正常、无面板）。
- 复现脚本：`scripts/ZR3_panel_dtb.sh`（造带端口图的面板 DTB）、
  `scripts/ZB2_serial.ps1`+手动 fastboot boot，或 `ZFQ_quickshow.ps1 -Image Image-thor-r2diag -Dtb thor-panel.dtb`。

## 9. Round3 进展（2026-12-05 下午）：bpc=10 + 两条数据通路定性

### 9.1 bpc 8→10 已生效（对齐 vendor）
面板驱动支持 `thor,bpc` DT 覆盖；`ZR3_panel_dtb.sh` 里加 `thor,bpc=<10>` 后实测：
```
thor-dsc-cfg:   slice=720x25 count=2 bpc=10 bpp=128 lbd=11 pic=1440x3200
thor-dsc-final: slice=720x25 chunk=720 bpc=10 bpp=128 lbd=11 ... ret=0
```
DSC 编码参数现在和 vendor（10bpc / 8bpp）一致。

### 9.2 把 hack 做成 module_param（`thor_framedma`，默认关）
为区分两条数据通路，把 `dpu_encoder_phys_cmd_trigger_start()` 里那段"每帧把 DSI 命令 DMA
指向原始 fb"的 hack 用 `module_param(thor_framedma, bool)` gate 掉（默认关，见
`patches/dpu_encoder_phys_cmd.c`）。默认关时走主线正统路径。

### 9.3 两条通路的真机定性（决定性）
| 配置 | 每帧命令 DMA | 结果 |
|---|---|---|
| **默认（hack on，FROM_FRAME_BUFFER）** | `cmd_dma_done` **持续涨**（每帧） | DSI 每帧读的是**原始 fb 像素**（无 DSC 码流）→ 面板按 DSC 解必花屏 |
| **nofb + hack off**（主线 DPU 路径） | `cmd_dma_done` **只有 4 次**（全是发 PPS/compression 初始化命令） | **DPU→intf→CMD_MDP_STREAM 并不会每帧喂 DSI** → 无逐帧画面 |

⇒ **两条现成通路都出不了正确 DSC 画面**。缺口最终确认且唯一：
**必须有"DPU 把 DSC 压缩后的帧写进一块 DRAM 缓冲，再把 DSI 命令 DMA 指过去"这一环。**
DPU 的 DSC 输出目前只进 ping-pong；mainline 没有"压缩帧落 DRAM 供 cmd-DSI 读"的实现。

### 9.4 诊断工具（本轮新增，可复用）
- `init_p186.c` 的 `k` 在 4M 日志下会因 dev_printk 每记录带 `DEVICE=/SUBSYSTEM=` 后缀而
  体积巨大、读不到 600ms 之后的显示打印。已加 **`khas()` 过滤**：`k` 扫完整个 ring 但只把含
  `thor-`/`panel-xiaomi`/`msm_dpu`/`msm_dsi`/`underrun` 的 chunk 写串口（`[kmag done total=N]`
  打印总读取量）。这样一次 `k`（WaitSec~40）就能拿到全部显示相关打印，无需长传输。
- 关键数据（nohack+nofb+bpc10，真机）：
  `S0_CTRL=02d10039 S0_TOTAL=0c8000f0 CCOMP=39003941 CCOMP2=000002d0`，
  `ctrl_enable CTRL=000001f1 LANE_STATUS=00001f0f`。

### 9.5 下一步（真正攻坚）
1. 先排查：为何 nofb 时 DPU 不逐帧喂 DSI（CTL/intf/pingpong cmd-mode 配置是否有 bug）——
   若能修好，则无需 DRAM 写回、直接 DPU-DSC→DSI，最省。
2. 否则做"DPU DSC→DRAM→DSI 命令 DMA"：用 writeback/CWB 把（含 DSC 的）帧写 DRAM，
   命令 DMA 指向该缓冲（替换 `msm_framebuffer_paddr0(fb)`），长度按压缩后精确算。
3. 最终仍需**人眼看屏**确认 `fbbars` 8 条竖条。

## 11. Round6 关键新发现：embedded 通路其实是"干净跑起来"的 + 视觉验证瓶颈

### 11.1 nofb(embedded, hack off) 真机状态 —— 比 prior 好得多
真机读 DPU debugfs（`thor-r4/r6.img` = nofb + hack off + bpc10 + [spp2]）：
```
encoder-0: intf:1 wb:-1 vsync:<递增> underrun:0 frame_done_cnt:1 mode:INTF_MODE_CMD
crtc-0:    vblank fps:60 count:<递增> total_framecount:1
thor-dsc-timing: spp=2 pkt_per_line=1
```
⇒ **underrun=0、fps=60、vsync 递增、DSI 使能、DSC(spp2/bpc10) 全对、无任何 DSI 错误。**
这和 prior "video 模式 fps:0 + MDP FIFO underflow" 是**完全不同**的健康状态。
之前 Round4 的"nofb 不喂帧(cmd_mdp_done=0)"可能只是 `CMD_MDP_DONE` 中断没计数/没开，
并不代表 embedded 通路坏了 —— DPU 侧明确 `frame_done_cnt=1`（开机那帧已发）。

### 11.2 视觉验证瓶颈（关键）
`fbmap`/写 /dev/fb0 **不会触发 DRM atomic commit**（实测 frame_done_cnt 仍=1、total_framecount=1），
msm 的 fbdev 不做 deferred-IO 刷新。所以：
- 开机只有**一帧**（内容＝fbcon 初始空白），对静态 cmd 面板足够"点亮"，但看屏只能看到"黑",
  **无法区分"正常黑底"还是"没出图"**。
- 要做有意义的视觉验证，**需要一个能让 DRM 提交彩色内容（page-flip / modeset）的用户态工具**
  （init 目前没有 DRM 客户端，只有裸 syscall + fbmap）。

### 11.3 候选镜像
`thor-r6.img` = `Image-thor-r5sp` + `thor-panel-nofb.dtb`(spp2/bpc10, 正确端口图) + init_p186。
真机：`bound ae94000.dsi / fb0 msmdrmfb / DSC spp=2 bpc=10 / underrun 0 / fps 60`。

### 11.4 下一步（真正的收尾）
1. **做一个最小 DRM 提交工具**（打开 /dev/dri/card1 → GETRESOURCES → 创建 dumb buffer 填纯色/竖条 →
   SETCRTC/page-flip），触发真实帧提交。这样每次提交都能让 DPU 出帧、并把彩色内容送到面板，
   **人眼一看即知成败**（黑底=不通、纯色/竖条=通）。
2. 若彩色内容能正确上屏 → 基本大功告成（embedded 路可走）；若花屏 → 回到 DSC 数据源问题。
3. 这一步是人眼可判定的最小闭环，值得先做。

## 12. Round7 突破：DRM 提交工具打通，DPU 真实出帧（33 帧 / 0 underrun）

写了 `scripts/drmtest.c`（libdrm-free，裸 DRM uapi ioctl）：open card1 → set_master →
GETRESOURCES/GETCONNECTOR/GETENCODER → 建两块 dumb buffer 填 8 色彩条（相位错开）→ ADDFB →
SETCRTC → 30 次 PAGE_FLIP 交替。编译成静态 aarch64，由 E4 打进 initramfs 根 `/drmtest`；
init_p186 新增 `dt` 命令（fork→dup gfd→execve /drmtest）。

真机（`thor-r7b.img` = Image-thor-r5sp + nofb-dtb(spp2,bpc10) + drmtest）：
```
res: crtc=2 conn=1 enc=2 ; conn 33 connected mode=1440x3200 clock=296832
encoder 32 crtc=88 ; fb92/fb93 pitch=5760 ; SETCRTC ok ; 30 flips issued
encoder-0: frame_done_cnt: 34 (起始 1)   underrun: 0   fps:25
crtc-0:    total_framecount: 34
```
⇒ **SETCRTC + 30 次 page-flip 被 DPU 真正消化成 ~33 帧，全程 underrun=0、无 DSI 错误。**
DPU→DSI→面板送帧通路**已经按需工作**（此前只是没有 DRM 客户端去 commit）。
**唯一未定＝屏上内容是否正确（需人眼）**：现在工具会往面板推"8 条相位交错的彩色竖条并移动"，
人眼一看即知——**移动彩条=成功；花屏/黑=还需查 DSC 解码**。

### 结论
- 显示"能送帧"已客观证实（33 帧/0 underrun）。之前所有"打不通"的根因其实是**缺一个能提交 DRM 帧的
  用户态客户端**（msm fbdev 不 refresh，fb 写入不进 commit），而不是 DPU 完全不出帧。
- 下一步就差**人眼确认** + 若花屏再查 DSC 编码/包化（spp/widebus 等已在位）。

### 复现/验收
1. `fastboot boot thor-r7b.img`（nofb+spp2+bpc10+drmtest）
2. 串口发 `dt`
3. 看屏：8 条彩色竖条（随 flip 移动）＝显示打通；否则看 `thor-dsi-err`/underrun。

## 13. Round8 决定性：nofb(嵌入式)彻底不送帧；只余"命令 DMA 读 DRAM"一条路

用 drmtest 有限 60 次彩条 flip（nofb, sh50, 真机）后读计数：
```
encoder-0: frame_done_cnt: 64   underrun: 0     ← DPU 把 60 次提交全消化成帧
thor-mdp (DSI_IRQ_CMD_MDP_DONE) 出现次数: 0        ← 嵌入式 MDP 流 一次都没发
thor-push (DSI_IRQ_CMD_DMA_DONE) 出现次数: 4        ← 仅 init DCS 命令，无逐帧
```
⇒ **结论钉死**：
1. nofb/嵌入式(DPU→intf→CMD_MDP_STREAM) **完全不把帧送给面板**（DPU 出了帧，DSI 不发）。
2. 唯一真正把帧送到面板的是**命令 DMA（FROM_FRAME_BUFFER，从 DRAM 读）**通路（hack 每帧 set_frame_dma+trigger 时 cmd_dma_done 逐帧涨）。
3. 该缓冲当前被 hack 指向"原始 fb"（RGB 像素）→ 面板按 DSC 解 → **纯蓝**（用户实测）。
⇒ **必须让 DPU 把 DSC 压缩后的帧写进一块 DRAM 缓冲，再让 DSI 命令 DMA 指过去。** 这是主线缺失的那一环，也是唯一出路。

### 用户实测记录
- 默认(hack, 原始 fb)+彩条 → **纯蓝、颜色不变**（面板点亮但解不出图）。
- 说明：链路/面板是好的（能点亮成蓝），差的是"压缩码流内容"。

### 工具安全教训
- drmtest 若无限循环会占死 init(wait4)→ 无法远程重启。已给 drmtest 加 `alarm(120)` 硬超时 +
  改有限循环；以后所有 init 子进程都必须有超时自退。

## 14. ★★ Round8 突破：TE 触发让 cmd-mode DSC 真正上屏（半屏）

### 14.1 关键改动：MDP stream 触发源 = TE（不再 NONE）
之前 `dsi_host.c` 把 `DSI_TRIG_CTRL_MDP_TRIGGER(TRIGGER_NONE)`（因 TE 在 TLMM 拿不到而关掉），
只剩命令 DMA 的 SW 触发 → **嵌入式 MDP 流根本没触发**（cmd_mdp_done=0）。
面板的 TE 实际是以 **DSI TE 包**回来的（能收到），所以把 **MDP 触发源改成 TE** 后，
嵌入式 DPU→DSI 通路被 TE 逐帧触发 → **面板真的开始显示彩条动画了（用户实测看到颜色在变）**。
- 实现：`dsi_host.c` 加 DT 旋钮 `thor,mdp-trigger`（0=NONE,2=TE,4=SW,5=SW_SEOF,6=SW_TE），
  `DSI_TRIG_CTRL_MDP_TRIGGER(thor_mdp_trigger)`；`scripts/ZR9_panel_mt.sh` 参数化生成 DTB。

### 14.2 用户实测（mt2 = TE 触发 + nofb + spp2 + bpc10 + slice25）
- **"半屏颜色逐次变化，最后停在全蓝不动"** ⇒ DSC 解码**成功但只解出半个屏幕**；应用退出(drmtest 60 帧跑完)后失信号变蓝。
- 证明：**TE 触发 + 嵌入式 MDP 通路 = 方向正确，DSC 解码真的在工作**。

### 14.3 "半屏"根因：DSC 拓扑被写死 1:1:1（单 DSC 只压半幅 1440 的宽度）
`dpu_encoder.c: dpu_encoder_get_topology()` 里 `if (dsc){ num_dsc=1; num_lm=1; num_intf=1; }`
（代码与注释"2 DSC/2 LM"矛盾，是之前作者改成 1:1:1 的）。1440 宽的 LM 只配 1 个 DSC →
只能压缩一半宽度 → **半屏**。vendor 是 `display-topology=<2 2 1>`（2 LM、2 DSC）。
- 改为 `num_dsc=2, num_lm=2, num_intf=1`（2:2:1）重建，验证是否变全屏。

### 14.4 下一步
1. 2:2:1 重建后真机测试（TE 触发）：看是否**全屏**彩色动画。
2. 若全屏 OK：解决"应用退出后保持画面"（让 demtest 常驻/保持最后一帧，或做成正常 fbcon）。
3. 若仍半屏或花：查 2 DSC 的 slice 分配 / DSC_MULTIPLEX / CMD_MGR 配对（DSC_0/1 与 LM0/1）。

## 15. round8 结果：TE 触发让显示"通"了；2:2:1 铺满整屏但 DSC 双pipe有竖缝+条纹

### 用户实拍（2:2:1 + TE, Image-thor-r10dsc2 + mt2）
照片：**整屏横向黑白条纹，中间有一道淡竖缝（左右两半接缝）**。
- 说明 **2:2:1 已把画面铺满整幅**（不像 1:1:1 只半屏）→ 拓扑方向对；`thor-dpu-dsc enc_ip_w=720 mode=0x13`（双 DSC 各 720）。
- 但**双 DSC 的 slice 交织/解码不正确** → 横向条纹 + 中缝（历史"slice 交织坏"复现）。
- `thor-mdp: cmd_mdp_done` 在 2:2:1 下**开始触发**（嵌入式 MDP 流确实在发）。

### 对比矩阵（都是 TE 触发 + nofb + spp2 + bpc10 + slice25）
| 拓扑 | DPU 覆盖 | cmd_mdp_done | 用户看到 |
|---|---|---|---|
| **1:1:1**（单DSC，2slice multiplex）| enc_ip_w=1440（但只出半幅）| ~0（未计数到）| **半屏彩色正确、动画** |
| **2:2:1**（双DSC，各1 slice）| enc_ip_w=720×2，铺满整幅 | 触发 | **整屏横向条纹+中缝（解码错）** |

### 下一步候选（按优先级，DTB 可调优先于改内核）
1. **2:2:1 但关 DSC_MULTIPLEX**（每 DSC 只编 1 个 slice，不该 multiplex；当前 mode=0x13 含 MULTIPLEX 位可能多余）→ 改 dpu_encoder `if(use_dsc_merge||slice_count>1)` 逻辑。
2. **slice_height=50**（DT `thor,slice-height`）：若面板真实 PPS 其实要 50 而非 25，会正好出现"每 slice 行错位→条纹"。快速 DTB 试。
3. **1:1:1 但双 LM**（num_lm=2, num_dsc=1）：单 DSC 编 2 slice + 2 LM 分左右，可能既全幅又正确。
4. 把 num_dsc/num_lm/multiplex 做成 DT 可调，扫参数矩阵（配合人眼）。

### 结论
**显示前端已通（TE 触发是关键）**，剩余纯粹是 **DSC 多 slice/多 DSC 解码几何** 这一个点。离全屏正确只差最后一两步参数。

## 16. ★★★ 成功！全屏 DSC cmd-mode 显示打通（2026-12-05，真机确认）★★★

用户目视确认：**整屏从顶到底纯色依次轮换（红→绿→蓝→白→黑）、无噪点、正常动画。**

### 16.1 成功配方（缺一不可）
| 项 | 值 | 改动位置 |
|---|---|---|
| **MDP 流触发源 = TE** | `thor,mdp-trigger=2`（TE 以 DSI TE 包回来，能收到）| dsi_host.c（DT 旋钮）|
| **DSC 拓扑 = 2:2:1** | `num_dsc=2, num_lm=2, num_intf=1` | dpu_encoder.c get_topology |
| **slice-per-pkt = 2** | 两 slice 合一包 | dsi_host.c（thor,slice-per-pkt）|
| **slice_height = 50** | **50（不是 25！）** | 面板驱动/DT（thor,slice-height=50）|
| **bpc = 10 / bpp = 8** | | 面板驱动（thor,bpc=10）|
| **嵌入式通路** | `thor,no-from-fb`（FROM_FRAME_BUFFER=0）| dsi_host.c |
| dsc_common_mode | 0x13（SPLIT_PANEL\|MULTIPLEX\|BIT4，2:2:1 默认）| 自动（thor,dsc-mode 可覆盖）|
| 用户态提交 | drmtest（dumb buffer + SETCRTC + page flip）| scripts/drmtest.c |

- **镜像**：`Image-thor-r10dsc2` + DTB `thor-panel-mt2-dm0x13-sh50.dtb` + `init_p186`(dt命令) + `drmtest` → `thor-sh50b.img`。
- 关键教训：**slice_height 必须 50**（之前用 25 只出半屏/2 屏；改 50 后整屏正确）。vendor DT 的 `qcom,mdss-dsc-slice-height=0x32(50)` 才是对的（子代理分析的"PPS=25"在这颗面板上不成立/或生成PPS路径不同）。

### 16.2 现状与下一步（显示已通，需产品化）
- 当前"能显示"依赖 drmtest 这个用户态 DRM 客户端提交帧。真正作为系统显示还需：
  1. **让内核自己出图**：把上面配置固化进交付内核 + 交付 DTB（打开 mdss/dsi0/phy/panel 节点 + 上述参数），
     并处理"常驻出图"（fbcon 能否在 msm cmd-mode 上刷新 / 或做一个自启的显示 demo）。
  2. 应用退出后失信号变蓝 → 需保持显示（常驻客户端或 DRM fbdev 持续刷新）。
- 硬件显示通路**已验证完全正常**：全屏 1440x3200、DSC 10bpc、cmd-mode、TE 同步、2 DSC 分左右。

## 17. 产品化尝试：显示 demo 成功；统一交付的"电池回归"是独立问题（待收尾）

### 17.1 显示产品化 done
- `drmtest` 加 `loop` 常驻模式；init 加 `dloop`（后台常驻彩条，console 可用）。真机确认**整屏彩条持续循环**（持久，不退出）。
- 镜像：`thor-sh50b.img`/`thor-demo.img`（E4 包，显示 demo）；`thor-unified.img`（E5 全固件，GPU+ADSP+显示均工作，但电池 -104）。
- 复现：`fastboot boot thor-demo.img` → 串口 `dloop`。

### 17.2 ★ 已定位：电池 -104 是"当前源码树重编内核"的回归，与显示/固件/init/DTB 均无关
隔离实验（都用 E5 全固件 + 我的 init）：
| 内核 | DTB | 电池 |
|---|---|---|
| `Image-thor-614bn2`（Dec-4 原交付二进制）| 614final | **100 ✅** |
| `Image-thor-614bn2` | 614final（同）| 100 ✅（复测）|
| `Image-thor-r10dsc2`（现树重编）| 614final | **-104 ❌** |
| `Image-thor-r11clean`（现树 make clean 全重编）| panel | -104 ❌ |
⇒ **源/固件/init/DTB/config 关键项都相同，唯独"现树重编的内核"必挂电池**；Dec-4 原二进制正常。
- 已排除：`pdr_interface.c`/`apr.c`/`qcom_battmgr.c` 与 `patches/` 快照**逐字节相同**（补丁都在）；
  全部 battmgr/ADSP 相关 `CONFIG_*=y`；ADSP remoteproc `running`；`power_supply` 有 qcom-battmgr-bat 设备；
  固件 adsp.* 全为 Dec-4 同版本。
- 现象：`qcom-battmgr-bat: failed to report 'status': -104`（battmgr 查询 ADSP 无数据）+ `fastrpc failed to create endpoint -12`（与音频同类的 ADSP 高层服务不应答）。
- **线索**：交付镜像（614bn2）有 `/proc/config.gz` —— 可提取 614bn2 的真实 config 与现树 .config diff，
  找是否有某项在重编时变了（ZC55 的 olddefconfig/--enable 可能漂移）。但 gzip 二进制走串口会被 tty 的
  ONLCR 破坏，需另想导出方式（如加 init 命令无 onlcr 写、或 base64）。
### 17.3 结论与建议
- **显示（原始主目标）已 100% 达成**（全屏 cmd-mode DSC，真机确认）。
- **统一交付**（电池+GPU+ADSP+显示同镜像）卡在"现树重编的电池回归"这一独立问题；建议下一步：
  提取 614bn2 /proc/config.gz 对比、或对 614bn2 的 build 配置状态做 bisect，找回归点后即得最终交付。
- 交付现状：`thor-final.img`（电池/GPU/ADSP/RTC/USB 全好，无显示）= 稳定交付；显示用 `thor-demo.img`。

## 18. 2026-12-06 续：电池合并的尝试与安全停止

### 18.1 关键线索：自 614bn2 构建以来，源码树里改过的非显示文件只有两个
`find drivers include \( -name '*.c' -o -name '*.h' \) -newermt '2026-12-04 20:00'` 结果：
- `drivers/gpu/drm/msm/disp/dpu1/dpu_encoder.c`、`dpu_encoder_phys_cmd.c`、`dsi/dsi_host.c`（我的显示补丁）
- **`drivers/soc/qcom/apr.c`**（thor 音频旁路：无条件注册 APR/GPR 服务）
- **`drivers/soc/qcom/pdr_interface.c`**（仅 pr_info 调试）
⇒ `apr.c` 的音频旁路很可能是"重编内核电池 -104"的元凶（q6apm 注册并向 ADSP 发 GPR 干扰 PMIC-RTR）。**但** 614bn2 的 patches/apr.c 快照是 Dec-4 的，无法确定 614bn2 究竟用的是不是旁路版。

### 18.2 尝试与结果
- 试 `--disable QCOM_APR/FASTRPC` 盲改 config → 触发 config 级联把 `DRM_DSC` 关了 → 链接失败（且我一度用错 ARCH 把 `/var/tmp/kbuild/.config` 弄坏了）。
- 试 `ZR14_build.sh`（还原 pristine apr.c + 从 F: 基础 config 重建）→ 构建成功但**重置的 config 把 USB/gadget 等驱动降成 =m 没加载 → 引导后无串口/无 adb（headless）**，需强启恢复；电池假设**未能验证**。
- 结论：**config 状态被我搞乱，盲改 config 风险高（会卡手机）**。安全起见暂停此类实验。

### 18.3 明确的下一步（做电池+显示合并，务必稳妥）
1. **提取 614bn2 的 `/proc/config.gz`** 与复原后的 `/var/tmp/kbuild/.config` 做 diff（注意 gzip 二进制走串口会被 tty ONLCR 破坏——需给 init 加"关 OPOST 的 raw 写"命令 + 主机侧按原始字节存盘再 gunzip）。
2. 据 diff 把差异项（很可能是 ADSP 音频/客户端类）按 614bn2 的取值设置，**并恢复完整 =y config**（含 USB gadget/dwc3/configfs、DRM_DSC、panel 等必须内建，initramfs 无模块加载）。
3. 仅把**原始 apr.c**（去掉音频旁路）或按 diff 修正后重建；**先核对 config 关键项全 =y、再 pack、再引导**，避免再卡手机。
4. 或对 614bn2 的构建配置做 bisect 找回归点。

### 18.4 当前交付结论
- **显示（原始主目标）已 100% 达成并真机验证**（全屏 cmd-mode DSC；配方固化、DOCUMENTATION/PLAN 更新、GitHub 已推送）。
- **统一单镜像（电池+显示）** 为已知待办，按 §18.3 稳妥推进（不在本会话内继续冒险实验）。

## 19. ★★★ 统一交付镜像成功（2026-12-06）：电池+GPU+ADSP+显示 同一镜像 ★★★

### 19.1 电池 -104 的最终根因（用 extract-ikconfig 直接对两个 Image 做 config diff 得出）
`scripts/extract-ikconfig <Image>` 可直接从内核镜像提取 IKCONFIG，免串口。对
`Image-thor-614bn2`(电池好) 与 `Image-thor-r11clean`(电池坏) 提取 config 后 diff，**差异仅 66 处，全部是 `=m→=y`**：
`QCOM_APR`、`QCOM_FASTRPC`、整条音频栈（`SND_SOC_QDSP6*`/`SND_SOC_QCOM`/`WSA883X`/`SOUNDWIRE`/`LPASS_*_MACRO`）、`BT*`、crypto。
⇒ **614bn2 把音频/BT 全部当"模块(=m，开机不加载→不 probe ADSP→不干扰 PMIC-RTR 电池通道)"；我却编成了内建(=y→开机 probe 失败→干扰→电池 -104)**。元凶就是这个，和显示/固件/DTB 无关。

### 19.2 解法（统一镜像配方）
- 用 **614bn2 的 config**（已存 `patches/config-614bn2-working.txt`，可用 `scripts/extract-ikconfig Image-thor-614bn2` 复现）
  作 `.config` 基础；它里面**显示驱动本职全是内建(=y)**（DRM_MSM/DSI/panel/DISPCC/GPUCC/DISPLAY_HELPER 都 =y），
  音频/BT 保持 =m（不加载）。
- 用**当前树**（带我的显示补丁：mdp-trigger=TE / slice-per-pkt=2 / 2:2:1 / slice_height50 / panel 驱动）重编，
  得到 `Image-thor-r15unified`（49.78MB，与 614bn2 同尺寸）。
- 打包：`Image-thor-r15unified` + `thor-panel-mt2-dm0x13-sh50.dtb` + 全固件 init（E5）→ **`thor-u5.img`**。

### 19.3 真机实测（thor-u5 / thor-full）
- **电池 capacity = 100 ✅**
- ADSP `remoteproc running` ✅ / GPU `card1+renderD128` ✅ / `/proc/fb = msmdrmfb` ✅
- `dloop` → **整屏彩色循环、无噪点（用户目视确认）✅**
⇒ **一个镜像集齐：电池 + GPU + ADSP + RTC + USB + 全屏 cmd-mode DSC 显示。**

### 19.4 交付
- **`out/boot/thor-full.img`** = 统一全功能交付镜像（80.6MB）。
- **`patches/config-614bn2-working.txt`** = 可复现的工作 config。
- 复现：`scripts/extract-ikconfig Image-thor-614bn2 > .config` → 当前树 `make Image` → 加显示补丁 + 面板DTB + 固件打包。

## 10. Round4 决定性验证（2026-12-05 傍晚）：nofb 确实不喂帧 + CDM 才是 vendor 正解

### 10.1 加 `DSI_IRQ_CMD_MDP_DONE` 计数器，真机实测
`DSI` 有两套送帧引擎：**命令 DMA（CMD_DMA，走 DRAM，`DSI_IRQ_CMD_DMA_DONE`）** 与
**命令 MDP 流（CMD_MDP_STREAM，走 DPU intf，`DSI_IRQ_CMD_MDP_DONE`=0x100）**。Round3 只用
`cmd_dma_done` 判断是不够的。在 `dsi_host_irq()` 里加了 `thor-mdp: cmd_mdp_done=N` 计数
（`patches/dsi_host.c`）后，真机（nofb + hack off + bpc10）结果：
```
thor-push: cmd_dma_done=1..4        ← 仅 4 次（都是 init 的 PPS/compression 命令）
（thor-mdp: cmd_mdp_done 完全没有出现）  ← CMD_MDP_DONE 一次都没触发
```
⇒ **nofb（清 FROM_FRAME_BUFFER、走主线 DPU→intf→CMD_MDP_STREAM）根本不给 DSI 送帧。**
主线 DPU 在这颗硬件上不会"持续向 cmd-mode DSI 推帧"。Round3 的"nofb 可能喂帧"疑虑排除。

### 10.2 结论：唯一可行架构 = DPU DSC → DRAM → DSI 命令 DMA
既然：
- 默认(hack on)：DSI 命令 DMA 每帧从**原始 fb** 取数（无 DSC 码流）→ 花屏；
- nofb：DPU 不送帧；
⇒ 要做到正确显示，必须把 **DSC 压缩后的帧放进一块 DRAM 缓冲**，再让 DSI 的**命令 DMA**
（也就是 hack 的那套 `set_frame_dma(base,len)+trigger_cmd_frame()` 触发机制，可复用！）
指向那块缓冲。**触发/送帧的机制是现成的，缺的是"谁来把压缩帧写进 DRAM"。**

### 10.3 谁来写？—— vendor 用的是 CDM（Command DMA Manager）
vendor `dsi_ctrl_hw_kickoff_non_embedded_mode` 每帧写 DMA base/len → **DSI 从 DRAM 取**；
而把帧写进这块 DRAM 的，是 DPU 的 **CDM（Command DMA Manager，sde_hw_cdm）**：
它从 pingpong（已含 DPU DSC 压缩输出）取数据、按 DSC 打包写进内存，DSI 命令 DMA 再读。
主线现状：
- `dpu_hw_cdm.c/.h` **有**（当前用于 WB/HDMI 的 YUV 下采样）；
- 但 `dpu_encoder.c` 里 `needs_cdm` **只对 WB/DP 置位**（注释写"other interfaces cannot handle it"，
  **排除了 DSI**）；`catalog/dpu_8_1_sm8450.h` **没有 `.cdm` 块**。
⇒ **正确工程 = 给 sm8450 catalog 补 `.cdm`，并让 cmd-mode 编码器用 CDM 把 DSC 输出写到 DRAM，
DSI 命令 DMA 指向该缓冲。** 这是 vendor-faithful 的路线，也是本任务真正的攻坚点。

### 10.4 另一条待排除的可能（需人眼）
若 **SM8475 的 DSI 控制器自带 DSC**（能在 DSI 内部把原始帧压成 DSC 码流），那么"默认(hack on)"
配置（DSI 读原始 fb + compression EN）本应就能正确——只是此前没人确认过屏上到底是什么。
**这一点必须人眼看默认配置的屏才能定论。** 若 DSI 内部能压，则几乎大功告成；否则必须走 §10.3 的 CDM。

### 10.5 本轮诊断工具
- `patches/dsi_host.c`：irq handler 新增 `thor-mdp: cmd_mdp_done=N`（判 CMD_MDP 流是否送帧）。
- `patches/dpu_encoder_phys_cmd.c`：hack 由 `module_param(thor_framedma)` 门控（默认关）；
  cmdline 传 `thor_framedma=1` 可开（做"原始帧强推"对照）。

