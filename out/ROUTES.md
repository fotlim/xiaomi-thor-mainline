# thor 跑主线 Linux：路线全图与底层证据

> 2026-11-24 ｜ 目的：回答"除了现在这条，还有没有别的路"
> 结论先说：**有，而且我们挖到了"为什么这么难"的底层证据**。

---

## 0. 底层证据：DTB 是被"签进 XBL"的

从原厂镜像里直接挖到的字符串（`thor-woa/raw`，都是本机自己的镜像）：

**`xbl_a.img`**
```
boot_pre_ddr_dtb_init
boot_platform_dtb_init
/pre_ddr-soc.dtb
/platform.dtb
DTB: looking for default S_DTB_NAME
DTB: published DEFAULT_BLOB_ID
DTB: looking for default D_DTB_NAME
Best match DTB found for HW chipinfo:[%llx] and platforminfo:[%llx]
```
**`uefi_a.img`**
```
SecDtb.c
SecFdtInitRootHandle: DTBBlob NULL!
SecFdtGetNodeHandle: DTBBlob NULL!
Load Error            ← 和我们刷 vendor_boot 时看到的报错一字不差
```
**`xbl_config_a.img`** 里直接躺着 `/platform.dtb`。

⇒ 说明：
- XBL **自带**（签好名的）平台 DTB（`S_DTB` = secure/signed DTB），并按 chipinfo/platforminfo 选最匹配的那份；
- ABL/UEFI 侧有 `SecDtb` 模块，会校验"你给我的 DTB"和 XBL 里那份的关系；
- 所以把 vendor_boot 里的 DTB 改一个字符都会被拒（实测），**和 Android 的 AVB 无关**（设备 `vbmeta_a` 本来就是 `flags=0x3`）。

这也合乎 Qualcomm 的信任链：PBL→XBL→ABL 逐级签名，密钥烧在硅里，改不了。

**打磨结论**：想在**原厂启动链**里塞自定义 DTB —— 不可能（除非有 Qualcomm 私钥）。

---

## 1. 四条候选路线

| # | 路线 | 原理 | 难点 | 我们现在的位置 | 评价 |
|---|---|---|---|---|---|
| **R1** | **瘦内核 stage1 + 裸机 kexec** | 先跑一个"几乎不 bind 任何设备"的主线内核，再由它 kexec 到完整内核 + 我们的 DT | 瘦内核能不能在 vendor DT 上稳定活下去 | 加载器已写好并在 QEMU 验证（`kexec_load` → `machine_kexec` → `Bye!`）；缺"稳定的 stage1" | ⭐ **性价比最高**，全部零件在手 |
| **R2** | **UEFI（Mu-Silicium）** | 把 UEFI 伪装成内核由 ABL 加载，UEFI 自己带 DT 启动 Linux/Windows | Mu 的 **Linux Boot 在 SM8475 系列基本是 ❌**（Status 页）；要写 thorPkg、排 APRIORI、写 ACPI/DT 直通 | 已有 `uefiplat.cfg`、Mu 骨架（`thor-woa/out/mu-addon`） | ⭐⭐ 最"正规"，但工作量大、Linux 支持弱 |
| **R3** | **重建官方 5.10 内核并开 KEXEC** | stage1 用厂商内核（对 vendor DT 天生友好），自己 kexec | 需要厂商内核源码 + 30–50 GB 编译环境；容器里的 `/root/avium` 已被清掉，要重新拉 | 你那台机器上原本有完整编译环境（`build_kernel.sh` 编出过可启动 Image） | ⭐⭐ 稳，但先要把源码环境搭回来 |
| **R4** | **焊测试点接串口** | 有了控制台，一切可调试 | 需要拆机/焊接 | 无 | ⭐⭐⭐ 不是"实现路线"，但是**加速器**：没有它，R1/R3 全靠二元信号盲调 |

> 补充：原厂内核对 kexec 的态度——`# CONFIG_KEXEC is not set`（实测 `zcat /proc/config.gz`），
> 所以"直接在 Android 里 kexec"是走不通的，必须自己出一个开了 KEXEC 的 stage1。

---

## 2. 为什么现在卡在 R1 的 stage1

最完整的对照实验（详见 `out/boot/RUNBOOK.md`）：

| initramfs | 结果 |
|---|---|
| 800 字节（只有一个 5 KB 的死循环 init） | **~27 s 回 Android** |
| 47 MB（带 Image） | ~27 s |
| 压缩版（47 MB → 15 MB） | ~27 s |
| kexec 加载器（含 `kexec_load`） | ~27 s |
| 加载器但 NO_JUMP（不跳转） | ~27 s |

⇒ **内核用 vendor DT 启动后约 15 秒必死，和 initramfs 完全无关**。
最可能原因：vendor DT 里大量 `qcom,msh-*`/厂商私有节点被 mainline 驱动 bind，
在某个 probe/定时器/中断路径上炸了。**瘦内核把"可 bind 的东西"砍到最少**，正是对症下药。

### 瘦内核 stage1 的配置思路

```text
基础：tinyconfig + ARM64 必需项（PSCI / GICv3 / arch timer / SMCCC）
必须：CONFIG_BLK_DEV_INITRD=y、CONFIG_DEVTMPFS=y、CONFIG_PROC_FS=y
必须：CONFIG_KEXEC=y、CONFIG_KEXEC_CORE=y
不要：SCSI_UFS / USB / PCIe / DRM / 任何 QCOM 设备驱动 / remoteproc / i2c / spi
可选：CONFIG_SERIAL_QCOM_GENI=y（万一以后能接串口）
```
判断标准很简单：**刷上去 60 秒后设备仍在"非 Android、非 fastboot"状态**就是成功。

---

## 3. 建议的推进顺序

1. **先做 R1 的瘦内核**（今天能做）：编一个 1–3 MB 的 stage1，验证"能不能活过 60 秒"。
   活了 → 接上已验证的裸机 kexec 加载器 → 第二个内核跑我们的 DT。
2. 若瘦内核也活不下来 → 说明是更底层的问题（PSCI/watchdog），这时候 **R4（串口）** 从"加速器"升级为"必需"。
3. 长期正经方案是 **R2（UEFI）**：它绕开一切厂商校验，也是社区（pong / rmx3551 / zizhan）实际在走的路；但 Linux 侧要自己补。

---

## 4. 参考

- Mu-Silicium（UEFI 移植框架）：https://github.com/Project-Silicium/Mu-Silicium
- 支持状态（含 SM8475 设备的 Linux Boot 一栏）：https://raw.githubusercontent.com/Project-Silicium/Mu-Silicium/main/Status.md
- UniXNU-rmx3551（同为 SM8475/cape 的板级事实与 UEFI 实测记录）：https://github.com/Axiang-dev/UniXNU-rmx3551
- Android boot/vendor_boot 头格式（v0–v4 差异）：https://github.com/morluto/rea/blob/master/docs/android-boot-image.md
- kexec_load(2) 语义：https://manpages.debian.org/unstable/manpages-dev/kexec_load.2.en.html
- 本机证据：`thor-woa/raw/{xbl,uefi,xbl_config}_a.img` 的字符串（见本文 §0）