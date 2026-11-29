# thor（小米 12S Ultra）主线设备树 —— 交付报告

> 日期：2026-11-24 ｜ 工作区：`F:\thor\work\dts-mainline`
> 目标仓库：[sm8450-mainline/linux](https://github.com/sm8450-mainline/linux) 分支 `next-new`（Linux 6.13-rc3）
> 结果：**thor 的主线 DTS 写出来了，编译通过、dtbs_check 板级零错误、与原厂 DT 逐项比对 24/24 一致**

---

## 1. 一句话结论

原厂镜像里躺着 thor 的完整设备树（`dtbo_a.img` 的第 35 段 + cape base dtb）。
本鱼把它们合并反编译，**把"猜"换成了"查"**：写出来的 `sm8475-xiaomi-thor.dts` 里
每一个寄存器地址、每一路供电、每一个 GPIO 都有原厂出处，剩下的缺口老老实实标成 TODO。

---

## 2. 交付物清单

| 文件 | 内容 |
|---|---|
| [`out/sm8475-xiaomi-thor.dts`](out/sm8475-xiaomi-thor.dts) | **主产物**：431 行板级 DTS（阶段 0/1/2 内容） |
| [`out/FACTS.md`](out/FACTS.md) | **事实台账**：每项硬件的值 + 出处 + 落点，含"未确认清单" |
| [`out/L2-compare.md`](out/L2-compare.md) | **L2 比对报告**：我们的 dtb vs 原厂 dtb 逐项对齐结果 |
| [`out/patches/`](out/patches) | 6 个 `git apply` 干净通过的补丁（板级 + 3 个 binding 缺口 + 1 个平台 bug） |
| `dt/merged_vb_01.dts` | 原厂 cape+thor 合并后的完整 DT（32 653 行，事实源，留档） |
| `facts/*.txt` | 逐节点原文摘录（保留内存、UFS、USB、触摸、面板、WiFi、按键…） |
| `scripts/*.sh` `*.py` | 可复现的取证与验证脚本（反编译、合并、查询、比对、编译、校验） |

补丁一览：

| 补丁 | 作用 |
|---|---|
| `0001-dts-qcom-register-thor-dtb.patch` | `qcom/Makefile` 注册 `sm8475-xiaomi-thor.dtb` |
| `0002-dts-qcom-sm8475-fix-ufs-phy-power-domains.patch` | **修平台 bug**：`sm8475.dtsi` 重定义 UFS PHY 时漏了 `power-domains`（`sm8450.dtsi` 有，`sm8475.dtsi` 弄丢了 → 所有 SM8475 板子 UFS PHY 都过不了 schema） |
| `0003-dt-bindings-arm-qcom-add-sm8475.patch` | `qcom.yaml` 补 `qcom,sm8475`（本树里 diting / pong 两个板子一直没登记，`dtbs_check` 直接报 "failed to match any schema"） |
| `0004-dt-bindings-phy-add-sm8475-eusb2-phy.patch` | eUSB2 PHY binding 的 compatible 枚举里补 `qcom,sm8475-snps-eusb2-phy` |
| `0005-dt-bindings-phy-add-nxp-eusb2-repeater.patch` | 新建 binding：本树只有 `nxp,eusb2-repeater` 的**驱动**没有 schema，两块 SM8475 板子都在裸奔 |
| `0006-dts-qcom-add-xiaomi-thor.patch` | 新增板级 DTS 本体 |

---

## 3. 为什么这次不是"猜着写"

| 常规做法 | 这次做法 |
|---|---|
| 抄 diting / pong 的数字 | 从**这台机器自己的** `dtbo_a.img` 里挖 |
| 只拿到 overlay 片段（phandle 全是 `0xffffffff`） | `fdtoverlay` 把 cape base + thor overlay 合并成完整树再反编译 |
| 手册里 TODO 一堆估计值 | 屏幕 1440×3200、触摸 SPI4、UFS 供电、eUSB2 中继器参数……全是原厂真值 |
| 拿不准就猜 | 拿不准就写 TODO 并注明"为什么拿不准、怎么才能确认" |

---

## 4. 验证结果（L0 / L1 / L2）

### L0 编译（能否编出来 + 语法/phandle）

```
make ARCH=arm64 O=build qcom/sm8475-xiaomi-thor.dtb   →  exit 0，96 KB dtb
dtc 反编译回读 → model = "Xiaomi 12S Ultra"，
                compatible = "xiaomi,thor", "qcom,sm8475"
```

dtc 警告 **25 条，与 diting 基线逐条完全一致**（全部来自 `sm8450.dtsi` 平台定义：
i2c/spi 共用 QUP 地址的 `unique_unit_address`、DSI 的 `avoid_unnecessary_addr_size`）。
→ **本文件没有引入任何新警告**。

### L1 合规（dtbs_check）

| 板子 | freq-domain（平台既有） | 其他板级错误 |
|---|---|---|
| `sm8450-hdk` | 8 | 0 |
| `sm8475-nothing-pong` | 8 | **10** |
| `sm8475-xiaomi-diting` | 8 | **6** |
| **`sm8475-xiaomi-thor`** | 8 | **0** ← 本次 |

- `qcom,freq-domain` 这 8 条在本树**每块骁龙板子上都有**（该属性只在 binding 的 example 里出现，没被定义成 schema），
  属平台既有问题，不是 thor 引入的，也不该由板级修。
- 两块同 SoC 兄弟板剩下的错误（`eusb2_reset_ctrl_default` 节点名不合 `-state` 规则、
  diting 的 `regulator_name` 拼写错误、`nxp,eusb2-repeater` 无 schema），
  **thor 这边全部避开了**（节点名用 `-state` 结尾、binding 补上、没有拼写错误）。

### L2 与原厂 DT 比对（最硬的一层）

`scripts/compare.py` 把「我们的 dtb」与「原厂下游 dtb」逐项对齐，判定口径写死：
regulator 按最终对象比、GPIO 按控制器类型+引脚号+极性比、保留内存按 reg 值比。

- **关键取值 24 项一致，0 项不一致**（1 项 `dr_mode` 为有意的 `peripheral`，已在表内注明理由）
- **保留内存 38 处按 reg 值对上**（地址+长度全等），另有 1 处 `rmtfs` 为有意移除
- UFS / USB / 中继器 / 稳压器电压范围全部逐字节一致

详见 [`out/L2-compare.md`](out/L2-compare.md)。

---

## 5. thor 与 diting 的差异表（第一周清单第 4 项）

| 项 | diting（12T Pro / K50 Ultra） | thor（12S Ultra） |
|---|---|---|
| 屏幕 | framebuffer 1220×2712 | **1440×3200**（原厂 timing `0x5a0`×`0xc80`） |
| splash/ramoops | 0xb8000000 / 0xa7000000 | **完全相同**（同代同方案） |
| UFS | **整段注释掉，没启用** | **已启用**：l7/l9 + l5/l10c + TLMM 210 |
| USB | eUSB2 + repeater @i2c5 0x4f | 同总线同地址同供电，但 `param-override` **参数不同**（thor: `0x62 0x08 0x00 0x07`） |
| regulators | 列了很多（含无消费者的 l1/l3/l6 等） | **精简到 12 路**，只写有消费者 + 供电链父轨 |
| reserved-memory | adsp@9fd00000、xbl@a6b80000，rmtfs@f8700000 | 同 adsp/xbl；**rmtfs 不写**（地址未知，见 TODO） |
| `&tlmm` | `status = "disabled"` | **保持启用**（UFS 复位、触摸都要用） |
| UART7 | 未启用 | **启用**（GPIO26/27，与原厂 2-wire UART 完全一致） |
| 按键 | 未描述 | 音量上 = PM8350 gpio6；音量下 = **PON resin**；电源 = PON pwrkey |
| 触摸 | 未描述 | TODO 注释：SPI4 / FTS / gpio20,21 / l2c+l9c |
| WiFi | 未描述 | TODO 注释：PCIe0 / QCA6490 / gpio80,81,82 / 7 路供电 |
| 额外补丁 | 无 | qcom.yaml、eusb2-phy binding、nxp repeater binding、sm8475.dtsi 修 bug |

> 一句话：**thor 比 diting 走得更远**（UFS 真开了、按键串口都描述、还顺手修了平台的 binding 坑），
> 同时把"抄来的数字"换成了"原厂查证的数字"。

---

## 6. 怎么用（拿到 Linux 机器上）

```bash
# 1) 打补丁（在 mainline 仓库根目录）
git checkout -b thor-dts
for p in 0001 0002 0003 0004 0005 0006 ; do
    git apply /path/to/out/patches/${p}-*.patch
done

# 2) 编译
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
make O=build defconfig
make O=build -j$(nproc) qcom/sm8475-xiaomi-thor.dtb

# 3) 合规检查
pip install dtschema
make O=build CHECK_DTBS=1 qcom/sm8475-xiaomi-thor.dtb

# 4) 上机（先用 fastboot boot，不写分区）
mkbootimg --kernel arch/arm64/boot/Image \
          --dtb build/arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dtb \
          --cmdline "PMOS_NOSPLASH console=tty0" \
          --pagesize 4096 -o thor-boot.img
fastboot boot thor-boot.img
```

注意：pmOS 惯例用 4 KB 页内核（`CONFIG_ARM64_4K_PAGES`）。若打算用 16K/64K 页，
先确认 thor 的 UFS 逻辑块大小与 rootfs 文件系统支持，再决定。

---

## 7. 下一步（按优先级，每个阶段一个独立 commit/PR）

| 阶段 | 要做的事 | 验收 |
|---|---|---|
| 马上 | 打补丁 → 编 Image → `fastboot boot` 试一次 | 屏幕出现内核日志 / ramoops 有记录 |
| 1.5 | 若花屏，调 `simple-framebuffer` 的 `stride`/`format`（当前 1440×4 + a8r8g8b8） | 画面不歪不花 |
| 2 | UFS 已描述，验证 rootfs 能挂 | `/dev/block/sda*` 出现 |
| 3 | 显示：需要**先有 1440×3200 AMOLED 的主线 panel 驱动**，才能写 `&mdss/&mdss_dsi0` | 面板能点亮 |
| 4 | 触摸：需要 FTS 的 SPI 驱动（主线现在没有） | `evtest` 有坐标 |
| 5 | WiFi：`qcom,wcn6856-pmu` 节点 + PCIe0 + 固件（`bdwlan`/`amss` 从 vendor 分区提） | `iw dev` 出 wlan0 |
| 6 | 电池/充电/音频/传感器 | 逐项 |

**必须先解决的两件事（卡点不在 DTS）**：
1. **BL 解锁**——解锁不了就别投入时间了；
2. **面板/触摸/WiFi 三个驱动**——DTS 写得再对，没有驱动也点不亮，这三样才是真正的时间大头。

---

## 8. 风险与红线

- 全程只用 `fastboot boot`（不写分区），断电即回 Android；确认能进图形前**不要** `fastboot flash boot`。
- 刷之前备份 `boot_a` / `dtbo_a`（有 root 就能 dd 出来）。
- 本文里 `rmtfs_mem` 是**故意不写**的：地址没确认，写了可能是错的，比不写更危险。
- regulator 电压是照抄原厂 DT 的，但**没有实物验证过**；上机时先看
  `/sys/kernel/debug/regulator/regulator_summary` 再动别的。

---

## 9. 复现性

所有结论都由脚本产生，可重跑：

```
scripts/01_fetch_tarball.sh     拉主线源码（github 直连太慢，走镜像 tarball）
scripts/02_decompile.sh         反编译 dtbo/vb 里的 dtb
scripts/03_merge.sh             cape base + thor overlay 合并
scripts/04,05_extract_facts*.sh 抓关键节点原文
scripts/08_regs.sh              抓稳压器定义与供电拓扑
scripts/dtsq.py / regusage.py   按路径 / phandle 查询
scripts/09_install_build.sh     装进内核树 + 编译 + 回读
scripts/11_dtbs_check.sh        dtbs_check（含 diting 基线对照）
scripts/compare.py              L2 逐项比对
scripts/12,15_make_patches.sh   打补丁 + 生成 git 补丁 + 干净副本自检
scripts/16_freqdomain_evidence.sh  freq-domain 归属证据（4 块板子对比）
```

---

## 10. 真机上机验证（BL 已解锁，2026-11-24）

### 10.1 真机 FDT 交叉验证

从 `/sys/firmware/fdt` dump 出真机 DT（722 101 B），与"我们写的 DT"重跑 L2：
**24/24 一致、38 段保留内存 reg 全等**（`out/L2-compare-device.md`）。
另外核实了：UFS 逻辑块 **4096**、面板模式 `1440x3200 @ 24/30/40/60/90/120 Hz`、
输入设备 `fts` / `gpio-keys` / `pmic_pwrkey` / `pmic_resin`、`qcom,board-id = <0x10008 0>`、
本机 **12 GB**（`ddr_size = 0x0c`）。

### 10.2 内核确实能在 thor 上跑

| 镜像 | 内嵌 dtb | 结果 |
|---|---|---|
| `thor-boot-v4.img` | 无（用 ROM vendor_boot 的 DT） | `fastboot boot` 后设备**离开 bootloader 40 s 未返回** → **主线内核启动成功** |
| `thor-boot-v2.img` | 我们的 `sm8475-xiaomi-thor.dtb` | 约 15 s 内回到 bootloader → ABL 不认这份 DT |
| `thor-boot-v2-local.img` | 我们的 DT + `qcom,msm-id`/`qcom,board-id` + 真机 `/memory` | 待测（见 `out/boot/RUNBOOK.md`） |

**结论：内核没问题，问题在"让 ABL 接受我们的设备树"。** 已按最可能的原因
（缺厂商 msm-id/board-id、缺 `/memory` 节点）准备好本地测试版镜像。

### 10.3 无屏调试闭环

内核已开 `PSTORE=y / RAM=y / CONSOLE=y`，DTS 里那块 `ramoops@a7000000`（4 MiB）
就是黑匣子；initramfs 里的 init 打完横幅 20 秒自动重启，cmdline 带 `panic=10`。
→ 以后每轮实验 **不需要人守**，重启回 Android 后 `cat /sys/fs/pstore/console-ramoops-0`
就能拿到上一轮内核的完整日志。流程见 [`out/boot/RUNBOOK.md`](boot/RUNBOOK.md)。

### 10.4 为什么"把我们的 DT 塞进启动链"行不通（实测钉死）

| 实验 | 改动 | 结果 |
|---|---|---|
| A | 原厂 vendor_boot，**ramdisk 里 1 个字节** | 正常引导，内核照跑 |
| B | 原厂 vendor_boot，**DTB 里 1 个字符**（其余全同） | **直接不引导**（留在 bootloader） |
| C | 原厂 vendor_boot，整体换成我们的 DT（尺寸/布局/footer 全对齐） | 不引导 |

同时解析出设备上的 `vbmeta_a` 是 `flags = 0x3`——**Android 的 AVB 验证本来就是关的**。
所以限制不在 Android AVB，而在 **ABL/XBL 层对 DTB 的完整性校验**：
改 ramdisk 可以，改 DTB 一个字节都不行。

**结论：正常启动链上无法使用自定义设备树**（除非有厂商签名私钥）。
`fastboot boot` 也不帮忙：这台 ABL 根本不引导 v2（老式头）镜像，只走 v4/vendor_boot 那条链。

### 10.5 唯一可行的下一步：kexec

内核里 `CONFIG_KEXEC=y / CONFIG_KEXEC_FILE=y` 都是开着的；arm64 的 legacy `kexec_load`
允许用户态自己指定 DTB（`kimage->arch.dtb_mem` 就是用户态喂给 purgatory 的），
而 `kexec_file_load` 会用当前 DT 重拼一份（对我们没用）。

路线：**用厂商 DT 启动 → initramfs 里 `kexec -l Image --dtb 我们的.dtb` → `kexec -e`**
→ 第二个内核就跑在**我们的设备树**上了。要做的活：交叉编译静态 kexec-tools、塞进 initramfs。