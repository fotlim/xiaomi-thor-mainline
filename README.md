# 小米 12S Ultra（SM8475 Thor）主线 Linux 移植

![Powered by DeepSeek](https://img.shields.io/badge/Powered%20by-DeepSeek-4D6BFE?logo=deepseek&logoColor=white)
![Powered by Gemini](https://img.shields.io/badge/Powered%20by-Gemini-8E75B2?logo=googlegemini&logoColor=white)

小米 12S Ultra（SoC：高通 **SM8475**，平台代号 thor / cape）运行**主线 Linux** 的设备树与 bring-up 工程，
作为 **Gunyah Type-1 虚拟机监控器下的 vmid3 guest** 启动。

> 调试全程使用 `fastboot boot`（RAM 内存运行），**从不刷写任何 Android 分区**。所有结论均来自真机 `fastboot boot` 验证。

---

## 一、内容说明（这个仓库是什么）

这是一份**工程化、可复现**的手机主线移植工作区，不是单个 DTS 文件。它包含：

1. **设备树工程**：基线 `sm8475-xiaomi-thor.dts` + `sm8475.dtsi`/`sm8450.dtsi`，由 `scripts/ZR33_audio_card.sh` 按子系统拼装（base + 音频内联 + `wifi_nodes.dtsi` / `usb_otg.dtsi` / `modem.dtsi`），输出可直接塞 `mkbootimg` 的 DTB。
2. **内核补丁**：`patches/`（面板、`freq-domain`、ath11k SM8475 PHY、AudioReach TDM/q6apm 等），`git apply`/`git am` 干净通过。
3. **可复现构建**：`scripts/BUILD_unified.sh [release|debug]` 一键出镜像；`scripts/CONFIG_NOTES.md` 记录基线与调试 config 差异。
4. **真机取证**：`out/` 下的逐日 `STATUS-*.md`、`research/` 专题、`experiments/` 原始日志；`facts/` 逐节点硬件事实台账。
5. **调试工具**：`scripts/init_p186.c`（调试 init）、`wifiscan.c`（裸 nl80211 扫描/关联）、串口脚本等。

### 当前状态（里程碑）

| 子系统 | 状态 | 要点 |
|---|---|---|
| 基线 / USB3 / NCM / console / 调频 / thermal / ADC / RTC | ✅ | 历史已验证 |
| ADSP remoteproc / GPU(Adreno 730) / 电池充电 | ✅ | 历史已验证 |
| 显示（DSI cmd-mode + DSC 全屏） | ✅ | 整屏纯色轮播无噪点 |
| 触摸（FocalTech FTS5 / SPI4） | ✅ | 中断/复位走 TLMM |
| 音频（CS35L41 双扬声器，TERTIARY TDM） | ✅ | 连续纯音、双响（`bf75e27`） |
| Wi-Fi（WCN6855 双频数据面） | ✅ | 2.4G 零丢；5G 关联+ping |
| 蓝牙（WCN6855，uart20 serdev） | ✅ | `hci0` + LE 408 |
| Modem / MPSS | 🔶 | MPSS 冷启动成功（`remote processor modem is now up`），固件 init 停滞（DOG），待下一专项 |
| USB OTG / Type-C（UCSI） | 🔶 WIP | ADSP `pmic-glink` UCSI 非标，受阻 |
| Suspend / Resume | 🔶 WIP | 电池态 devices 级仍有驱动阻塞，需专取证 |
| ramoops 免串口取证 | 🔶 WIP | `fastboot boot`-RAM 下区域被踩踏，需持久引导 + 高地址重定位 |

> 详细任务分解见 [`out/Thor-DTS任务报告.md`](out/Thor-DTS任务报告.md)。

---

## 二、先看这几份

| 文件 | 看它干嘛 |
|---|---|
| [`out/Thor-DTS任务报告.md`](out/Thor-DTS任务报告.md) | **DTS 任务总报告**：逐子系统任务明细、里程碑、WIP、构建复现、风险技术债 |
| [`out/REPORT.md`](out/REPORT.md) | 早期交付报告：做了什么、怎么验证、与 diting 差异 |
| [`out/FACTS.md`](out/FACTS.md) | 硬件事实台账（每个数字的出处 + 未确认清单） |
| [`DOCUMENTATION.md`](DOCUMENTATION.md) | 长文：各子系统 bring-up 全过程与踩坑记录 |

## 三、目录结构

```
dts-mainline/
├── README.md
├── DOCUMENTATION.md            长文 bring-up 记录
├── patches/                    内核补丁（面板 / freq-domain / ath11k PHY / AudioReach TDM 等）
├── ref/                        参考上游设备树（diting / pong / cupid、sm8475.dtsi 等）
├── scripts/                    DTB 拼装、构建、调试工具
│   ├── ZR33_audio_card.sh      DTB 拼装主脚本
│   ├── ZR20_final.sh           base 生成（触摸 / BT / PCIe / wl-en-hog）
│   ├── wifi_nodes.dtsi / usb_otg.dtsi / modem.dtsi   各子系统 DT 片段
│   ├── BUILD_unified.sh        release/debug 一键构建
│   └── CONFIG_NOTES.md         基线 vs 调试 config 差异
├── facts/                      逐节点原文摘录（保留内存 / UFS / USB / 触摸 / 面板 / WiFi / 按键 / UART）
├── dt/                         原厂 dtb 反编译与合并结果（事实源，留档）
└── out/                        报告、逐日 STATUS、research 专题、experiments 原始日志
```

## 四、构建与验收

```bash
# 一键构建（在准备了工具链/内核树的环境里）
bash scripts/BUILD_unified.sh release   # -> out/boot/thor-unified-release.img
bash scripts/BUILD_unified.sh debug     # 带 PM_DEBUG/DPM_WATCHDOG 的调试版
```

- 验收：`thor-unified-release.img` 五项回归 PASS —— 显示 / 触摸 / CS35L41 双扬声器 / Wi-Fi / 蓝牙 共存。
- **上机优先 `fastboot boot`**，确认能出图形再谈其它。

## 五、致谢

本移植能走到今天，站在许多开源成果之上，特此致谢：

- **Linux 内核社区与 Qualcomm SoC 维护者**：`sm8450.dtsi` / `sm8475.dtsi`、`ath11k`、`q6apm`/AudioReach、`pwrseq-qcom-wcn`、`pmic-glink`/UCSI、`qcom_q6v5_pas` 等主线实现是本工程的地基。
- **[linux-firmware](https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git) 与 [ath11k-bdencoder](https://github.com/qca/qca-swiss-army-knife)**：无线固件与 BDF 重打包工具链。
- **同期 SM8475/SM8450 主线设备树**（作为对照与参考，见 `ref/`）：Xiaomi 12（diting）、Nothing Phone 2（pong）、Xiaomi 12（cupid）等社区/上游 bring-up 成果。
- **postmarketOS / Mobian 社区**：AudioReach tplg 与 q6apm 路线的经验文档。
- **AI 助手 DeepSeek 与 Gemini**：本工程的 bring-up 记录、排障与文档整理，在 AI 助手 DeepSeek 与 Gemini 的协作下完成。
- 以及 `dtc`、`fastboot`、WSL、`python-docx` 等工具的作者。

## 六、红线

1. **不动分区**，先 `fastboot boot`；确认能出图形再谈刷写。
2. `rmtfs_mem` 是**故意没写的**（地址未确认），别凭感觉补。
3. 触摸 / 面板 / WiFi 三块**缺的是驱动，不全是 DTS**，别指望写完 DTS 就点亮。
4. `wl-en-hog`(gpio80 常高) 是 bring-up 权宜，做休眠/唤醒/SSR 前须交还 `pwrseq`（详见任务报告「风险/技术债」）。
