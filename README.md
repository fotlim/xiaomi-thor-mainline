# thor 主线 DTS 工作区

小米 12S Ultra（thor / SM8475 "cape"）的主线 Linux 设备树工程。
任务来源：[thor-mainline-dts-guide.md](../../../C:/Users/user/Documents/deepseek-harness/安卓开发/thor-mainline-dts-guide.md)

## 先看这三份

| 文件 | 看它干嘛 |
|---|---|
| [`out/REPORT.md`](out/REPORT.md) | **交付报告**：做了什么、怎么验证的、和 diting 差在哪、下一步 |
| [`out/sm8475-xiaomi-thor.dts`](out/sm8475-xiaomi-thor.dts) | **主产物**：431 行板级 DTS |
| [`out/FACTS.md`](out/FACTS.md) | **事实台账**：每个数字的出处 + 未确认清单 |

## 目录

```
dts-mainline/
├── out/
│   ├── REPORT.md                 交付报告
│   ├── FACTS.md                  硬件事实台账（含出处）
│   ├── L2-compare.md             与原厂 DT 逐项比对结果
│   ├── sm8475-xiaomi-thor.dts    板级 DTS（主产物）
│   ├── sm8475-xiaomi-thor.dtb    编译产物（可直接塞 mkbootimg）
│   ├── thor-mine.dts             产物反编译回读（核对用）
│   ├── dtbs_check-thor-final.log dtbs_check 原始日志
│   ├── freqdomain-evidence.log   4 块板子的 dtbs_check 对照（证明 freq-domain 是平台问题）
│   ├── diting-baseline.dtb       diting 基线 dtb（警告/报错对照）
│   └── patches/                  6 个 git apply 干净通过的补丁
├── dt/                           原厂 dtb 反编译与合并结果（事实源，留档）
├── facts/                        逐节点原文摘录（保留内存/UFS/USB/触摸/面板/WiFi/按键/UART）
└── scripts/                      可重跑的取证与验证脚本
```

## 验证结论（一句话版）

- **L0 编译**：`make qcom/sm8475-xiaomi-thor.dtb` 通过，`model`/`compatible` 回读正确；
  dtc 警告 25 条与 diting 基线**逐条一致**（全部来自平台 dtsi，本文件没引入新警告）。
- **L1 合规**：`dtbs_check` 板级 **0 错误**；只剩 `qcom,freq-domain` 8 条，那是**每块骁龙板子都有**的平台既有问题。
- **L2 比对**：与原厂下游 DT 关键值 **24/24 一致**，保留内存 **38 段 reg 值全等**。

## 怎么用

```bash
cd <linux 源码根>
git checkout -b thor-dts
for p in out/patches/0*.patch ; do git apply "$p" ; done   # 或直接 git am
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
make O=build defconfig
make O=build -j$(nproc) qcom/sm8475-xiaomi-thor.dtb
```

上机时**优先 `fastboot boot`**，不要先刷分区。

## 红线

1. 不动分区，先 `fastboot boot`；确认能出图形再谈刷写。
2. `rmtfs_mem` 是故意没写的（地址未确认），别凭感觉补。
3. 触摸/面板/WiFi 三块**缺的是驱动不是 DTS**，别指望写完 DTS 就点亮。