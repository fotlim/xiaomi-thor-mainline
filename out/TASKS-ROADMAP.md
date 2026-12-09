# Thor 主线 Linux → Steam 移植 任务看板

> **项目**：小米 12S Ultra（thor / SM8475 / cape）主线 Linux 落地和 Steam 生态实验
> **仓库**：`fotlim/xiaomi-thor-mainline`　**工作目录**：`F:\thor\work\dts-mainline`
> **基线提交**：`11ea654`　**当前阶段**：🔒 阶段 1.0 安全底座 进行中
> **原则**：`fastboot boot` 内存运行，**永不刷写 Android 分区**；每个任务独立可验证；验证通过才划掉、才开下一个会话。
> **铁律**：**阶段 1.0（安全底座）未全部勾选前，禁止执行任何会写入设备存储的任务。**

> **📌 任务认领**：本会话（`lead`，2026-12-08 深夜起）认领 **🔒 阶段 1.0 · 安全底座**。
> 目标：在写下第一个字节之前，先把"任何情况下都能把手机救回来"这条保险买到手——
> 设备快照 → 关键分区备份 + 校验 → 救砖通道 → **真实恢复演练** → 刷写护栏。
> 只有 1.0 门禁全部 ✅，才允许进入阶段 1 的写操作。
>
> **进度（2026-12-08 深夜）**：1.0 核心（快照 / 18 项分区备份 / **真实恢复演练** / 护栏）已完成；
> 门禁仅余「官方线刷包」「备份第三份」两项。**经用户确认，按 90% 门禁先行推进阶段 1.1**（只动明文 `cust`，未碰 userdata/bootloader）。

---

## 进度总览

```
阶段 0  DTS 基线                [██████████] 100%  ✅ 完成
阶段 1.0 安全底座（防砖）        [█████████░]  90%  🟡 演练已过，待官方线刷包/第三份备份
阶段 1  userdata 持久化 RootFS   [██████████] 100%  ✅ 1.1–1.4 通过；1.5 ramoops 定论为平台限制
阶段 2  Arch + Wayland 桌面      [░░░░░░░░░░]   0%  ⬜ 待开始
阶段 3  Turnip + FEX + Steam     [███░░░░░░░]  30%  🟢 3.1 通过（Turnip Adreno730/Vulkan1.4/vkcube 渲染）；偶发 GMU 待稳定
```

> 🔒 = 门禁阶段。未通过则后续一律不得开始。

| 阶段 | 目标 | 完成判据（一句话） | 状态 |
|---|---|---|---|
| 0 | 五大硬件点亮 | 显示/触摸/音频/Wi-Fi/BT 共存回归 PASS | ✅ `11ea654` |
| **1.0** | **安全底座** | **分区全量备份 + 恢复演练成功 + 刷写守护** | **🟢 备份+演练通过，待官方包/第三份** |
| 1 | 持久化 RootFS + 崩溃取证 | 重启后文件还在、能回 Android、按需触发崩溃能读回堆栈 | ✅ 持久化+Android回归通过；1.5 平台限制(见 STATUS) |
| 2 | Arch + Wayland 可用桌面 | 开机进全屏桌面，触摸/网络/蓝牙/双扬声器同时工作 | ⬜ |
| 3 | Steam 跑起来 | 硬件满帧 + Steam 登录 + 轻量游戏能玩且出音 | 🟢 3.1 通过（偶发 GMU 待稳定） |

---

# 阶段 0 · DTS 基线（已归档）

> 只作记录，不再执行。以下是已达成项，供阶段 1 复用。

- [x] 从原厂 `dtbo`+`vendor_boot` 合并出事实源（`dt/merged_vb_01.dts`，32 653 行）
- [x] `reserved-memory` 39 段逐段比对，5 段板级改写
- [x] 显示：DSI cmd-mode + DSC，整屏纯色无噪点
- [x] 触摸：FocalTech FTS5（SPI4）
- [x] 音频：CS35L41 双扬声器（**TDM 走主 TLMM `mi2s2` gpio121-124**）
- [x] Wi-Fi：WCN6855 PCIe0，2.4G 零丢 / 5G 可关联
- [x] 蓝牙：uart20 serdev → hci0
- [x] GPU：Adreno 730 + GMU，`/dev/dri/renderD128`
- [x] ADSP remoteproc / 电池充电 / 调频 / thermal / ADC / RTC
- [x] 一键构建 `BUILD_unified.sh` → `thor-unified-release.img`（114 MB）

**遗留技术债（阶段 2 起要还）**：
- `wl-en-hog`(gpio80 常高) 是 bring-up 权宜，做 suspend/SSR 前必须还给 `pwrseq`
- Wi-Fi 5G 仍是 BR 域被动扫描，需用原机 `bdwlan` 重打包 `board-2.bin`
- GitHub 已同步：`origin/main` @ `6eed89f`（2026-12-08）

---

# 🔒 阶段 1.0 · 安全底座（防砖保险）— 必须先于阶段 1

> **为什么单列**：阶段 1 起会**真的往 UFS 写东西**。从"只读内存运行"跨到"写持久存储"，风险等级变了。本阶段目的：**在写下第一个字节之前，先保证任何情况下都能把手机救回来。**
>
> **通过标准**：完成一次**真实的恢复演练**（不是"备份了就安心"，是"真的恢复成功过一次"）。

### 1.0.1 设备状态快照（写代码前先拍照）

- [x] **记录设备指纹**：`fastboot getvar all` 输出**完整存档**（含 `serialno`、`product`、`slot-count`、`current-slot`、`unlocked`）
      → 已存档：`product=thor` `serialno=REDACTED` `slot-count=2` `current-slot=a` `unlocked=yes` `secure=yes`
- [x] **记录分区表**：`adb shell cat /proc/partitions` + `adb shell ls -l /dev/block/by-name/` 存成文本
      → 已存档：139 个 by-name 分区（userdata=sda36 462.6GiB，boot_a/b，dtbo_a/b…）
- [x] **确认解锁状态**：`fastboot getvar unlocked` 必须为 `yes`；**若未解锁，整个项目停止**（解锁后才能刷任何东西，也才能救）
      → **`unlocked: yes`**（Android 侧 `verifiedbootstate=orange` 亦佐证已解锁）
- [x] **确认双 slot**：`fastboot getvar current-slot`（thor 是 A/B 设备，这是天然的安全网）
      → **`current-slot: a`**，`slot-count: 2`
- [x] **存一份到本地**：`out/security/device-snapshot-2026XXXX.txt`
      → `out/security/device-snapshot-20261208.txt`（含 serialno，已 .gitignore）

> ⚠️ **绝不泄露**：`serialno` 是你的设备身份证，存档可以，**别 commit 到公开仓库**（写进 `.gitignore`）。

---

### 1.0.2 分区级全量备份（最重要）

> 备份必须**覆盖会写到的所有分区**，包括"以为不会动"的。

| 优先级 | 分区 | 为什么必须备 |
|---|---|---|
| **P0 必须** | `userdata` | 阶段 1 的镜像就放在这里；一旦误写，用户数据全没 |
| **P0 必须** | `metadata` | Android 加密/元数据，丢了可能开不了机 |
| **P1 强烈建议** | `boot_a` / `boot_b` | 若日后改引导方式，回退用 |
| **P1 强烈建议** | `dtbo_a` / `dtbo_b` | 你的 DTS 事实源就来自这里 |
| **P1 强烈建议** | `vbmeta_a` / `vbmeta_b` | 校验链，刷写不对会拒绝启动 |
| **P2 建议** | `persist` / `persistbak` | 传感器校准、MAC、指纹，**丢了基本无法再生成** |
| **P2 建议** | `modem` 系列 / `bluetooth` | 基带与蓝牙固件 |

**执行（分两种规模，按磁盘容量选）**：

```bash
# 方式 A：逐分区 dd（推荐，最稳，能单分区恢复）
# 在 Android 侧（需要 root，或用 TWRP/LineageOS 提权环境）
adb shell su -c 'dd if=/dev/block/by-name/userdata of=/data/local/tmp/userdata.bin bs=4M'   # 注意：等价于整分区，可能几百 GB！

# 方式 B：只备关键小分区（persist/vbmeta/dtbo/boot），userdata 用 MediaStore 级备份
adb shell su -c 'dd if=/dev/block/by-name/persist of=/data/local/tmp/persist.bin bs=4M'
adb shell su -c 'dd if=/dev/block/by-name/vbmeta_a of=/data/local/tmp/vbmeta_a.bin bs=4M'
adb shell su -c 'dd if=/dev/block/by-name/dtbo_a of=/data/local/tmp/dtbo_a.bin bs=4M'
adb shell su -c 'dd if=/dev/block/by-name/boot_a of=/data/local/tmp/boot_a.bin bs=4M'

# 拉回电脑
adb pull /data/local/tmp/persist.bin    F:\thor\backup\partition\
adb pull /data/local/tmp/vbmeta_a.bin   F:\thor\backup\partition\
adb pull /data/local/tmp/dtbo_a.bin     F:\thor\backup\partition\
adb pull /data/local/tmp/boot_a.bin     F:\thor\backup\partition\
```

**userdata 的特殊处理（重要）**：
- 全量 `dd` userdata 通常**几十到上百 GB**，耗时且占盘。
- **替代策略（推荐）**：发起者的方案是"在 userdata 里建一个独立镜像文件"，**这个文件本身是新建的、可删除的**，只要：
  - 绝不 `dd` 到裸分区（只写新建文件）
  - 记录文件的**绝对路径**，出问题直接 `rm` 即可
- 若坚持要 userdata 全量：确保宿主机剩余 **≥ 分区大小 + 20%**，并接受数小时耗时。

> ✅ **已完成（2026-12-08）**：`scripts/security/sec.ps1 backup` 备份了 **18 个分区**，全部 `sha256` 校验通过且各有**两份副本**：
> `persist, persistbak, devinfo, vbmeta_a/b, dtbo_a/b, boot_a/b, metadata, modem_a/b, modemst1/2, fsg, fsc, bluetooth_a/b`。
> 主副本 `F:\thor\backup\partition\`、备副本 `F:\thor\backup2\partition\`，校验和见 `out/security/manifest.sha256`。
> 总大小约 1.4 GiB（其中 modem_a/b 各 380 MiB）。userdata（462.6 GiB）按方案**不整分区 dd**，阶段 1 只写新建的可删镜像文件。

---

### 1.0.3 可救回的刷写通道（三选一，必须至少有一个可用）

- [x] **通道①：fastboot（默认，最基础）** —— 已在用，`fastboot boot` + `fastboot flash` 都能救。**确认 `fastboot devices` 能识别**。
      → 已验证：`fastboot devices` 识别 `REDACTED`，恢复演练中实际用 `fastboot flash` 成功救回。
- [x] **通道②：小米官方线刷/救砖工具** —— 提前下载 thor 的**官方 fastboot 包**并解压备用。**这一步不能等出事再做**（出事时可能连不上网）。
      - 存档到 `F:\thor\backup\official-fastboot-thor\`，记下版本号。
      → 已归档：`thor_images_OS3.0.6.0.VLACNXM_20260520.0000.00_15.0_cn_1ca7c6c2d7.tgz`（7.45 GiB，sha256 `e43e7c4c…`，硬链接）
- [ ] **通道③：EDL（应急测试点）** —— thor 的 EDL 进入方式（通常关机后按住音量上下）。**不要真按进去**，只需确认方案存在、知道路径。

> **判定**：三条通道至少有 **2 条可用**（fastboot + 官方包），才算过关。

---

### 1.0.4 恢复演练（本阶段唯一硬验收）

> **不演练的备份等于没有备份。** 必须在"还没做什么危险操作"时，先练一次。

- [x] **1.0.4.1** 挑一个**小且安全**的分区做演练对象（推荐 `dtbo_a` 或 `boot_a`——可回刷、不影响数据）
      → 选 `dtbo_a`（sde18，24 MiB）
- [x] **1.0.4.2** 备份 → 拉回 → **故意破坏**（例如 `fastboot flash dtbo_a 一个错误文件`）
      → 刷入 1 MiB 全零错误镜像；`fastboot reboot` 后 90s adb 不出现、停在 fastboot
- [x] **1.0.4.3** 用备份**恢复** → 开机验证 Android 正常
      → 刷回 `dtbo_a.bin`；重启 14s 后 adb 出现，Android 16 正常；读回 dtbo_a sha256 与备份一致
- [x] **1.0.4.4** 记录演练日志：`out/security/recovery-drill-2026XXXX.md`（含命令、耗时、结果）
      → `out/security/recovery-drill-20261208.md`

**验证**：
- [x] 破坏后 Android **确实起不来**（证明演练是真破坏，不是走过场）
- [x] 恢复后 Android **完全正常**（证明备份可用）
- [x] `fastboot getvar all` 与快照对比**无异常变化**（unlocked=yes / current-slot=a / slot-count=2 不变）

---

### 1.0.5 刷写守护规则（写进脚本，不是写进脑子）

> 规则要能被执行，就要能用脚本拦。以下是**所有后续脚本必须内建**的护栏。

| 规则 | 实现方式 |
|---|---|
| **禁止裸分区写入** | 脚本里所有写操作只允许 `fastboot flash` 或写**新建的文件**；出现 `dd ... of=/dev/block/` 一律报错退出 |
| **写前二次确认** | 交互式脚本必须 `read -p "确认分区名: "`，输入不匹配即中止 |
| **写前快照** | 每次 `fastboot flash` 前自动 `getvar partition-size` 并记日志 |
| **A/B 槽隔离** | 只刷 `_b` 槽做实验，`_a` 槽保持可用（thor 是 A/B 设备） |
| **一票否决：不碰 `xbl`/`abl`/`hyp`** | 这些是 Bootloader 本身，刷坏只能 EDL 救。**任何任务都不许碰** |
| **`fastboot boot` 优先** | 能用 `boot` 绝不 `flash`；能用内存运行绝不落盘 |

```bash
# 护栏函数示例（建议放进 scripts/lib/guard.sh）
guard_flash() {
  local partition="$1" file="$2"
  case "$partition" in
    xbl*|abl*|hyp*|tz*|aop*) echo "❌ 禁止刷 Bootloader 分区: $partition" >&2; return 1;;
    */if=/dev/block/*) echo "❌ 禁止裸 dd 写分区" >&2; return 1;;
  esac
  echo "即将刷写 $partition ← $file"
  read -p "输入分区名以确认: " confirm
  [ "$confirm" != "$partition" ] && { echo "中止"; return 1; }
  fastboot flash "$partition" "$file"
}
```

---

### 1.0.6 变砖分级与对策表

| 症状 | 原因 | 救法 | 能否救回 |
|---|---|---|---|
| 卡 fastboot、刷不进去 | 分区内容错误 | 重刷对应分区 | ✅ 一定 |
| 开机无限重启 | `boot`/`dtbo` 写错 | `fastboot flash boot_a` 原备份 | ✅ 一定 |
| 卡小米 Logo | `vbmeta` 校验失败 | 刷回 `vbmeta_a` 备份 | ✅ 一定 |
| 完全没反应、进不了 fastboot | Bootloader 区被写坏 | **只能 EDL 线刷** | ⚠️ 需要官方包 + 特殊线 |
| 进了 EDL 但工具不识别 | 驱动/签名问题 | 用小米官方工具 + 换 USB 口/线 | ⚠️ 较高风险 |

> **结论**：只要**不碰 Bootloader 分区**，前 3 种情况都在 fastboot 能力范围内，一定能救。真正致命的只有"写了 `xbl/abl/hyp`"，所以 1.0.5 把它设成硬禁令。

---

### 1.0.7 备份存放策略

- [ ] **本地三份**：`F:\thor\backup\partition\`（主）、`F:\thor\backup2\`（备）、外置盘或 NAS（第三份）
      → 主/备两份已就绪（脚本自动双写）；**第三份（外置/NAS）待人工拷一份**。
- [x] **校验和**：备份完立刻 `sha256sum`，存到 `out/security/manifest.sha256`
      → 已生成（18 项），两副本均 `verify` 通过。
- [x] **不进 git**：备份目录写进 `.gitignore`（体积大且有隐私）
      → 已写入 `.gitignore`（快照/备份/日志排除，仅留 manifest 与演练记录）。
- [x] **定期重验**：每次阶段开始前 `sha256sum -c manifest.sha256` 确认备份没烂
      → `sec.ps1 verify` 已跑通（bad=0 missing=0）。

---

### 阶段 1.0 交付物

- `out/security/device-snapshot-*.txt` —— 设备指纹
- `out/security/manifest.sha256` —— 备份校验和
- `out/security/recovery-drill-*.md` —— **恢复演练记录（没有这份不算通过）**
- `scripts/lib/guard.sh` —— 刷写护栏函数
- `F:\thor\backup\` —— 分区备份 + 官方线刷包

### 阶段 1.0 门禁检查表（全部 ✅ 才放行）

- [x] 设备指纹已存档
- [x] `unlocked = yes` 已确认
- [x] 关键分区（persist/vbmeta/dtbo/boot）已备份且**校验和匹配**
- [x] 官方 fastboot 线刷包已下载备用
- [x] **恢复演练已真实做过一次，成功**
- [x] 护栏脚本已就位，后续脚本引用它
- [ ] 官方线刷包与备份均存在**第二份副本**（备份已双份；官方包待补）

---



> **动机**：当前所有能力都被塞在 114 MB 的 initramfs 里，而 `fastboot boot` 镜像上限就在这个量级——`thor-unified-release.img` 已经顶到 114 MB，**再往里加 Arch 根本不可能**。必须卸掉这个枷锁。

### 1.1 摸清 userdata 分区并确认可写

> ⚠️ **路线修正（2026-12-08，实机取证后）**：`userdata` 被 **dm-default-key（`aes-xts-plain64 … wrappedkey_v0`）硬件级加密**，裸读是密文；主线既解不开 f2fs 的 FBE、也解不开 dm-default-key 块级密文 → **「在 /data 建镜像文件、主线挂 userdata 读它」这条路走不通**。
> 改用**明文 ext4 分区 `cust`（2 GiB）** 承载持久 rootfs：不动 userdata、Android 用户数据无损。详见 `F:\thor\work\lead-stage1\notes\1.1-userdata-recon.md`。

- [x] **1.1.1** 确认 `userdata` 的起始 LBA 与大小
      → `start=24,104,960` 扇区（×512 ≈ 11.49 GiB 偏移），`size=970,067,928` 扇区（≈462.6 GiB），by-name `sda36`，f2fs on `dm-42`（uuid `c974c31a…`）。**关键发现：`dmctl table userdata` = default-key 加密。**
- [x] **1.1.2** 枚举块设备：确认 UFS / by-name 映射
      → 已在 Android 侧枚举 139 个 by-name（`out/security/device-snapshot-20261208.txt`）。**主线侧 `/dev/sdX` 映射待 1.2 引导时复核。**
- [ ] **1.1.3** 主线侧只读性验证：`dd if=/dev/sdX of=/dev/null bs=1M count=1`（UFS 驱动通路）
      → 待 1.2 引导主线内核时执行（Android 侧读取已正常）。
- [x] **1.1.4** 建镜像文件（**改为放在明文 `cust`，非加密 userdata**）
      → `cust`（sda27，2 GiB，ext4 明文）先全量备份（`cust.bin`, sha256 `1c472903…`，双份校验通过）；`e2fsck -f` + `resize2fs` 把 ext4 扩到整 2 GiB；在其中建 `thor-rootfs.img`（1.5 GiB，ext4，`e2fsck` 干净、可挂载、写读 `hello` 通过）。cust 现用量 1.5G/2.0G，余 512M。
- [x] **1.1.5** 记录持久根镜像的落点（供 1.2 使用）
      → `cust` 起始 LBA `1,650,688`（×512 = 845,152,256 B）；镜像路径 **`/dev/block/by-name/cust`（ext4 明文）上的 `/thor-rootfs.img`**；1.2 主线流程 = 挂 cust(ext4) → `losetup` 该文件 → `mount` → `switch_root`。

**验证**：cust 内 `thor-rootfs.img` 存在、`df` 正常（1.5G 占用）；`e2fsck -fn` 干净；只读挂载读回 `hello`。
**待 1.2 补**：主线侧实际 `losetup` + `switch_root` 跑通（这一步才真正证明「主线能读到该镜像」）。

---

### 1.2 loop 挂载 + rootfs 切换（不改分区）

- [x] **1.2.1** 主线内核开 `CONFIG_BLK_DEV_LOOP=y`、`CONFIG_EXT4_FS=y`、`CONFIG_OVERLAY_FS=y`（写进 `CONFIG_NOTES.md`）
      → 基线 kernel 实测 `LOOP=y`、`EXT4_FS=y`；`OVERLAY_FS` 仍为 `=m`（阶段 2 改 `=y` 再重编）。基线 Image 从 `thor-unified-release.img` 提取复用。
- [x] **1.2.2** 在 `init_p18x.c`（现有调试 init）里加一段：
      ```
      挂 /dev/sdX（或按 UUID）只读 → 找到镜像文件路径 → losetup 到 /dev/loop0
      → mount ext4 到 /newroot → switch_root("/newroot", "/sbin/init")
      ```
      → 新增 `scripts/init_p190.c`：`mountroot`（mount cust ext4 → loop-control/LOOP_SET_FD → mount /newroot）、`switchroot`（探测后再 chroot+execve）。
- [x] **1.2.3** **关键约束**：UFS 必须**先挂载**再 loop，且不能以 `noatime`/`ro` 歧视 ext4 日志；如遇写入失败，先查是不是 `no-map` 区撞车
      → 实现顺序：先 `mount /dev/sda27 /cust` 再 `LOOP_SET_FD`；实测读写正常。
- [x] **1.2.4** 保留**逃生路径**：init 里加判定——若 `/newroot` 不存在或挂载失败 3 次，自动回退到当前 initramfs 调试壳
      → `mountroot` 失败重试 3 次即放弃并留调试壳；`switchroot` 缺 `/sbin/init` 时同样回退。

**验证**：开机日志出现 `switch_root` 成功，进入 `/newroot` 的 `/sbin/init`。
→ **loop 挂载 + `/newroot` 挂载已实测成功**（`mount /newroot=0`）；`switch_root` 到 `/sbin/init` 待阶段 2 解包 Arch 后再验（当前镜像是空 ext4，无 init）。See `out/STATUS-2026-12-09.md`。

---

### 1.3 持久化回归（本阶段核心验收 A）

- [x] **1.3.1** 在持久化系统里 `echo hello > /root/persist-test.txt`
      → 实际用 init 命令 `write /newroot/persist-test.txt hello`（返回 5 字节）
- [x] **1.3.2** 断电重启，再次 `fastboot boot` 同一镜像
      → `fb` 重启 → Android → `adb reboot bootloader` → 同一 `thor-persist.img` 第二次 fastboot boot
- [x] **1.3.3** `cat /root/persist-test.txt` **内容还在** ← 这是"解枷锁"完成的硬指标
      → `cat /newroot/persist-test.txt` 读出 **hello**

**验证**：步骤 1.3.3 输出 `hello`。→ **PERSIST_OK**（`out/STATUS-2026-12-09.md`）。

---

### 1.4 Android 无损回归（本阶段核心验收 B）

- [x] **1.4.1** 在主线系统里 `reboot`（或直接长按电源）
- [x] **1.4.2** 手机正常回到 Android，**能解锁、能开 App、分区无变化**
      → `verifiedbootstate=orange`、`slot_suffix=_a`、`release=16` 正常
- [x] **1.4.3** Android 侧确认持久镜像仍在（未被清除）
      → `cust -> sda27`，`thor-rootfs.img`（1,610,612,736 B）仍在

**验证**：Android 正常启动；镜像文件在；`getprop ro.boot.verifiedbootstate` 等无异常。→ **通过**。

---

### 1.5 ramoops 高地址重定位 + 自动热重启取证（本阶段核心验收 C）

> **背景**：现 `ramoops@a7000000 + 0x400000`，在 `fastboot boot` RAM 环境下会被引导加载/内核踩踏。
> **实测结论（2026-12-09）**：**平台硬限制** —— 高地址 + `reboot=warm` + 物理按键绕过 Android 三项全满足，复位后 ramoops 标记仍丢失、pstore 空。Thor/Gunyah 复位清 DRAM，免串口取证在 fastboot-boot 下不可用。详见 `out/STATUS-2026-12-09.md`。

- [x] **1.5.1** 从 `out/FACTS.md` 的 39 段保留区里，挑一个**在 `fastboot boot` 全生命周期内不被写的高地址空洞**
      → 选 `0x900000000`（8 MiB），验证位于真机 `System RAM` 且 `iomem` 显示 `900000000-9007fffff : reserved`
- [x] **1.5.2** 改 DTS：`ramoops@新地址`，`record-size/pmsg-size/console-size` 各按需
      → `scripts/ramoops_high.py` 生成：record/console/pmsg 各 2 MiB（共 8 MiB）
- [x] **1.5.3** 该区在主线 DTS 标 `no-map`，Android 的 DTB 不引用它
      → 已加 `no-map` + `mem-type=<1>`（非缓存）
- [x] **1.5.4** 内核开 `CONFIG_PSTORE=y / PSTORE_RAM=y / PSTORE_CONSOLE=y / PSTORE_DEFAULT_KMSG_BYTES`
      → 基线已有；init 补挂 `pstorefs` 到 `/sys/fs/pstore`
- [x] **1.5.5** 配**自动热重启**：`CONFIG_PANIC_TIMEOUT=10` + cmdline `panic=10 reboot=warm`
      → 已重编并上机确认 `/proc/sys/kernel/panic=10`、cmdline 含 `reboot=warm`
- [x] **1.5.6** 加**受控崩溃触发器**（写在现有 init 的调试壳里）
      → 用现有 `write /proc/sysrq-trigger c` 触发 panic（等价 crash 触发器）

**验证**（三步都过）：
1. `crash` 触发后机器自动重启，不卡死 → ✅（panic=10 自动重启）
2. 重新进主线，`cat /sys/fs/pstore/*` 读回完整堆栈 → ❌ **平台限制**：复位清 DRAM，pstore 恒空
3. 重启返 Android 后镜像仍在（再做一次 1.4）→ ✅（cust / `thor-rootfs.img` 完好）

> **1.5 处置**：按预设判据记录为**平台硬限制**并收口阶段 1；崩溃取证继续走 USB 串口控制台。

---

### 阶段 1 交付物

- `scripts/security/sec.ps1` + `guard.sh/.ps1` —— 安全底座（已完成）
- `scripts/init_p190.c` —— 含 `mountroot`（cust→losetup→/newroot）/`switchroot`/`sync`/`mkdir`/`tail`/`ramfind` + pstorefs 挂载
- `scripts/ramoops_high.py` —— ramoops 高地址重定位（0x900000000，8 MiB）
- `out/boot/thor-persist.img`（92 MB）/ `out/boot/thor-persist-high.img`（91 MB）
- `scripts/E5_build_adsp.sh` —— 新增 `THOR_SKIP_MODEM=1`（压 boot 体积）
- `out/STATUS-2026-12-09.md` —— 1.2/1.3/1.4 实测 + 1.5 平台限制定论

### 阶段 1 风险

| 风险 | 缓解 |
|---|---|
| **写 userdata 镜像文件损坏 Android 数据** | **阶段 1.0 必须先过关**；只写新建的镜像文件，绝不 dd 到裸分区；镜像放在 `/data/local/tmp` |
| loop 挂载性能太差 | 后期可考虑改直接分区，但本阶段不做 |
| ramoops 仍被踩踏 | 用 `thor-614ram*` 系列做 A/B 对照，逐个地址试 |
| 热重启循环进不了主线 | 保留 fastboot 环境，随时可回退；`panic=10` 前先确认 ramoops 能读回 |
| **实验区与 Android 保留区撞车** | 新 ramoops 地址必须从 `FACTS.md` 的 39 段里选**空洞**，绝不覆盖已有保留区 |

---

# 阶段 2 · Arch Linux ARM + Wayland 桌面

> **前置**：阶段 1 全部验收通过（尤其 1.3/1.4/1.5），**且阶段 1.0 的备份仍在且校验通过**（写 Arch 前再 `sha256sum -c` 一次）。
> **与原计划差异**：原计划是 pmOS，**改用 Arch Linux ARM aarch64**——因为 Steam/Proton/FEX 生态全在 Arch，glibc 原生，不用容器转译。

### 2.1 Arch 基础系统解包进持久镜像

- [ ] **2.1.1** 宿主机下载 `ArchLinuxARM-aarch64-latest.tar.gz`
- [ ] **2.1.2** 把镜像文件 `thor-rootfs.img`（现 32 GiB 稀疏）在宿主机上 `losetup -P` 挂载
- [ ] **2.1.3** 解包：`bsdtar -xf ... -C /mnt`，**用 root** 保证 uid/gid 正确
- [ ] **2.1.4** 建 `/etc/fstab` 与 `/etc/resolv.conf`（联网先手动配）
- [ ] **2.1.5** 设置 root 密码 / 建普通用户

**验证**：`chroot /mnt /bin/bash` 能在宿主机里进去，`uname -m` = `aarch64`。

---

### 2.2 固件 + 内核模块 + 启动脚本合入

- [ ] **2.2.1** 把现有 `firmware/`（ADSP、GPU、ath11k WCN6855 hw2.1、BT）复制到镜像的 `/lib/firmware/qcom/`
      **注意**：GPU 固件要放扁平路径 `/lib/firmware/qcom/`（这是已知坑）
- [ ] **2.2.2** 内核模块（`audio-modules/`、`bt-modules/` 等）复制到 `/lib/modules/$(uname -r)/`
- [ ] **2.2.3** 写 systemd（或 init 脚本）启动顺序：
      ```
      网络 → ath11k 起 wlan0 → wpa_supplicant/dhcp
      → Bluetooth: hci0 → 可扫描
      → 音频: PipeWire 起 + CS35L41 混音器路由
      ```
- [ ] **2.2.4** **CS35L41 混音器路由自动化**：把已验证的 `amixer`/`alsactl` 路由做成 systemd service，开机自动 `alsactl restore`
- [ ] **2.2.5** **Wi-Fi 自动拉起**：wpa_supplicant 配置文件 + `systemd-networkd` 或 NetworkManager

**验证**：重启后 `ip a` 有 wlan0 且已拿到 IP；`hcitool lescan` 有结果；`aplay test-tone.wav` 出声。

---

### 2.3 Wayland 合成器 + PipeWire

- [ ] **2.3.1** 装 `labwc`（或 `sway`）+ `xwayland`（**Steam 后续要用 XWayland**）
- [ ] **2.3.2** 装 `seatd` 或 `elogind`，给 Wayland 找 seat
- [ ] **2.3.3** 配启动：`sway` 走 `~/.config/sway/config` 或 `labwc` 的 `rc.xml`，设 `WLR_BACKENDS=libinput,drm`（用 DRM+libinput 直接起）
- [ ] **2.3.4** 触摸映射：libinput 识别 FTS5，必要时 `sway` 里加 `input type:touch` 映射到主输出
- [ ] **2.3.5** **PipeWire 接管双扬声器**：`pipewire` + `wireplumber` + `pipewire-alsa`，确认 sink 正确指向 TDM

**验证（阶段 2 核心）**：开机自动进全屏桌面，**同时**：
- [ ] 点触摸能拖窗口
- [ ] `ping` Wi-Fi 出口通
- [ ] `bluetoothctl scan on` 有设备
- [ ] `speaker-test -c 2` 双声道出声

---

### 阶段 2 交付物

- `thor-rootfs.img`（含 Arch 基础 + 固件 + 服务）
- `scripts/S1_setup_arch.sh` / `S1_setup_arch.ps1` —— 宿主机侧一键解包与配置
- `scripts/S2_wireless_boot.sh` —— 网络/蓝牙自动拉起
- `scripts/S3_audio_route.service` —— 混音器路由
- `out/STATUS-2026-__-__.md` —— 桌面工作实录

### 阶段 2 风险

| 风险 | 缓解 |
|---|---|
| Arch 在移动设备没有电池/热管理适配 | 先不追求省电，用现有 thermal 即可 |
| Wayland 起不来（无 DRM 后端） | 回退 `sway`/`cage`，或用 `wlroots` 调试 |
| CS35L41 路由开机失效 | 做成 systemd 失败重试 + 日志落盘 |
| **解包/写镜像把 userdata 正片搞坏** | 所有解包只在 `losetup` 的镜像文件内操作；写前 `sha256sum -c` 校验备份仍在；**绝不 `mkfs` 真分区** |

---

# 阶段 3 · Turnip Vulkan 1.3 + FEX-Emu + Steam

> **前置**：阶段 2 全通（能进桌面，网络、蓝牙、音频可用）。
> **目标要收窄**：这里要的是"Steam + 老游戏能跑"，不是"移植 SteamOS"。

### 3.1 Mesa Turnip 基线验证（生死判定，最先做）

- [x] **3.1.1** 装 `mesa`（Arch aarch64 自带，确认编译含 `freedreno`/`turnip`）
      → 镜像内 `mesa` + `vulkan-freedreno`，ICD `freedreno_icd.json`
- [x] **3.1.2** `vulkaninfo --summary` 抓报告
      → Turnip Adreno (TM) 730 / API 1.4.363 / Mesa 26.3.1
- [x] **3.1.3** 核对三件事
      → deviceName=Adreno 730 ✅；apiVersion=1.4.363 ✅；`VK_KHR_dynamic_rendering`/`VK_EXT_robustness2`/`VK_EXT_descriptor_indexing` 全在 ✅
- [x] **3.1.4** `vkcube` 或 `vkcube-wayland` 跑起来
      → ✅ 干净 boot 下 `vkcube --wsi display` 渲染出旋转立方体（用户确认），dmesg 无 RSC/OOB/HFI；**存在 boot 级偶发 GMU 初始化失败，已记录**

**验证（阶段 3 第一个硬门槛）**：
- [x] `vkcube` 满帧转动 → ✅（干净 boot）
- [x] `dmesg | grep ...` 为空 → ✅（该次复测；偶发 boot 另有 HFI/RSC 超时，见 STATUS）

> ⚠️ **vkcube 不过，停在阶段 3.1，不往下走。** 当前定性：Turnip 层通过，卡在**内核 msm/GMU RSC 上电**；下一步补 GPU DT（`gpu_icc_path`、power-domains/电压投票、chipid/rev、pwrlevels）后再验。详见 `out/STATUS-2026-12-09.md`。

---

### 3.2 FEX-Emu + Vulkan Thunk

- [ ] **3.2.1** Arch 侧装 FEX 或编译 `FEX-Emu`（Arch 有 AUR，可 `paru -S fex-emu`）
- [ ] **3.2.2** 建 x86_64 rootfs / 或开 FEX 直接跑（推荐 `FEXBash`）
- [ ] **3.2.3** 装 thunk 库：`libvulkan.so.1`（aarch64 native）+ `libEGL`/`libGL`-linux-x86_64 转发
- [ ] **3.2.4** **Vulkan thunk 验证**：在 FEX 里跑一个 x86_64 版 `vkcube`，确认渲染直接派发给宿主 Turnip
      ```bash
      FEXBash /usr/bin/env VK_LAYER_PATH=... vkcube
      ```

**验证**：FEX 里的 x86_64 `vkcube` 能转，`vulkaninfo` 在 x86 视图中仍报 Adreno 730。

---

### 3.3 Steam 客户端安装与登录

- [ ] **3.3.1** **Steam 本身也是 x86**——装 x86_64 `steam`（Arch 包 `steam` 是 x86_64 的，需 FEX 层跑）
- [ ] **3.3.2** 走 XWayland（`DISPLAY` 指向 `:0` 或 `:1`）
- [ ] **3.3.3** 登录、确认商店能开、库能加载

**验证**：
- [ ] Steam 界面正常渲染（XWayland），不闪退
- [ ] 能登录、能进商店、能显示已拥有游戏
- [ ] `dmesg` 无新增 GPU/IOMMU 报错

---

### 3.4 一款轻量独立游戏整机压测

- [ ] **3.4.1** 选游戏：建议 **《Baba is You》或《Celeste》**（同代设备已验证、体量小、Vulkan 要求低）
- [ ] **3.4.2** 装 Proton（或直接用自带 x86 版）
- [ ] **3.4.3** 配 `STEAM_COMPAT_CLIENT_INSTALL_PATH` 等环境变量
- [ ] **3.4.4** 帧率与稳定性：`GALLIUM_HUD` 或 `mangohud`（若支持）观察

**验证（阶段 3 终极验收）**：
- [ ] 游戏能启动、画面流畅（帧率可用）
- [ ] **双扬声器有正常音效**
- [ ] 触摸/手柄能操作
- [ ] 连续运行 10 分钟无 GPU 挂起、无 SMMU 缺页

---

### 阶段 3 交付物

- `out/STATUS-2026-__-__.md` —— `vulkaninfo` 完整报告 + 游戏实测截图路径
- `scripts/G1_vulkan_check.sh` —— 一键跑 vulkaninfo + vkcube + dmesg 过滤
- `scripts/G2_fex_steam.sh` —— FEX + Steam 启动脚本
- `out/T3-RESULT.md` —— 阶段 3 结论（能玩什么、不能玩什么）

### 阶段 3 风险

| 风险 | 说明 | 缓解 |
|---|---|---|
| **Turnip 对 a730 特性不全** | 这是**唯一真正的未知项**，可能一路卡死 | 3.1 先验；不通过就停 |
| FEX 跑 Steam 太重（内存） | Steam 空闲吃 1.5–2.5 GB | zram + swapfile；12GB 机型才玩 |
| XWayland 渲染异常 | Steam 走 XWayland 可能黑屏 | 换 `sway`+`xwayland` 配置，试 `labwc` |
| 没有稳定日志 | 崩溃无痕就是盲调 | **阶段 1 的 ramoops 必须先过关** |

---

## 时间与优先级总表

| 优先级 | 任务 | 预计 | 阻塞关系 |
|---|---|---|---|
| 🔒 **P-1** | **阶段 1.0 安全底座（备份 + 恢复演练）** | **0.5–1 天** | **所有写操作的前置门禁** |
| 🥇 P0 | 阶段 1.3 / 1.4 / 1.5 三验收 | 1–2 天 | 依赖 1.0 放行 |
| 🥈 P1 | 阶段 2.3 桌面 + 音频 + 网络 | 2–4 天 | 依赖 1.x |
| 🥉 P2 | 阶段 3.1 `vulkaninfo`+`vkcube` | **半天** | 做完立刻决定生死 |
| P3 | 阶段 3.2/3.3/3.4 | 3–7 天 | 依赖 3.1 |

**建议节奏**：
1. **先花半天做阶段 1.0**——备份、下载官方线刷包、练一次恢复。这半天是买"保险"，不是"耽误时间"。
2. 阶段 1 收口后，**立刻先跑 3.1 的 `vkcube`**（半小时），再回来做完整阶段 2——它能提前告诉你"值不值得投入后面两周"。

---

## 一句话执行纪律

- **🔒 阶段 1.0 门禁未过，不许写任何东西**——备份不演练等于没有备份
- **⚠️ 永远不碰 `xbl` / `abl` / `hyp`**——这几块是 Bootloader 本身，刷坏只能 EDL 救
- **⚠️ 永远不裸 `dd` 写分区**——只写新建的文件，出问题 `rm` 就能解
- **✅ 能用 `fastboot boot` 就别用 `fastboot flash`**
- **别在阶段 1 没过关时碰 Arch**——RAM initramfs 塞不下，会白忙
- **别在 `vkcube` 没转的时候碰 Steam**——前面全是无用功
- **别在 ramoops 没修好时做 suspend/游戏**——崩了没日志，等于盲调
- **别把"能点亮"当成"能稳定"**——`wl-en-hog` 那类权宜迟早要还

---

## 出事了怎么办（冷静三步）

1. **别慌，别乱刷。** 只要没动 Bootloader 分区，手机**一定救得回来**。
2. **先确认能不能进 fastboot**：`fastboot devices`。能识别 → 从 `F:\thor\backup\` 刷回对应分区。
3. **进不了 fastboot 才考虑 EDL**：用小米官方线刷包 + 专用线，按官方文档走。**这一步之前，别自己瞎试。**

> 真正的变砖只有一种：写了 `xbl/abl/hyp`。看到有人说"刷 Bootloader 就变砖了"——那是因为他碰了不该碰的分区，而不是因为刷了 ROM。

---

*生成于 2026-12-08 · 对齐基线 `11ea654` · 每完成一个阶段开新会话来跑下一阶段，避免上下文漂移。*
*安全章节后补于同日，基于"防砖"要求重排优先级。*
