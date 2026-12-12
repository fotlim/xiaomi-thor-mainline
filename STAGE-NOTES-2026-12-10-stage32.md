# Stage 3.2 轻量起步记录 · 2026-12-10 下午

> 设备 thor/14436a9d，仓库 HEAD `0e1c0d1`。目标：在现有 1.5GiB Arch 上先起轻量 Wayland 合成器 + PipeWire，验证桌面/音频/硬件渲染。

## 一、已完成（持久产物）
- **rootfs 扩容安装**（`F:\thor\work\archimg\thor-rootfs.img`，ext4 1.5GiB）：装入
  `weston 15.0.1`、`pipewire 1.6.12`、`wireplumber 0.5.19`、`alsa-utils 1.2.16`、`seatd 0.9.3`、`libinput`（原有 mesa 26.3.1 + vulkan-freedreno）。占用 860M→1.1G，剩 396M。
- **已部署到设备 cust**：push 到 /data/local/tmp → `dd` 进 `/dev/block/sda27` 的 `thor-rootfs.img`（1,610,612,736B，e2fsck 干净）。可用脚本 `lead-stage1\tmp\{install-wayland,fsck-image}.sh` + push+dd。
- **Arch 正常 boot**：`fastboot boot out/boot/thor-persist-high.img` → 串口 `arch` → mountroot(loop cust/thor-rootfs.img)→chroot /bin/bash。DRM：`/dev/dri/card1`，`card1-DSI-1 = connected`，fb0=`msmdrmfb`。
- **硬件渲染（面板）已验证**：`vkcube --wsi display` 在面板跑满 5s（rc=124=被 timeout 杀），日志 `Selected GPU 0: Turnip Adreno(TM) 730 ... 1.4.363 (26.3.1)`。→ 显示 + Adreno/Turnip 出图 OK。
- **weston 合成器可运行（headless 后端）**：`weston --backend=headless` 正常初始化，`Output 'headless' enabled`，`desktop-shell.so` 启动。→ 合成器本体 OK。

## 二、卡点：weston 上「DRM/面板」后端缺 seat
- weston 15 的 drm 后端强制用 **libseat** 拿 seat；本系统 **没有 logind**（`arch` 是 chroot→bash，非 systemd），且 **Arch 的 libseat 未编译 builtin 后端**，`weston-launch` 在 weston 15 已移除。
- 用 `seatd -g root`：libseat 能连上（"Seat opened with backend 'seatd'", "session control granted"），但随后 **`ERROR: could not open DRM device '/dev/dri/card1'`**；seatd debug 显示 "No clients on seat0 to activate / Closing active VT / Removed client"——VT-bound seat 在这种串口控制台环境下无法正常激活，客户端随即被踢。
- 试 `openvt -f -c 1 -w -- seatd` 想给它一个真 VT：结果**把 PID1 的 bash 挂起**（串口只回显不执行），最后靠重启恢复。**教训：不要从串口 openvt -f 切 VT。**

## 三、下一步方案（待办）
1. **给 libseat 编 builtin 后端**（首选，最小改动）：交叉编译 `libseat.so.1`（`-Dbuiltin=enabled`）替换进 rootfs，`LIBSEAT_BACKEND=builtin weston --backend=drm --drm-device=/dev/dri/card1`。builtin 以 root 直接开 DRM/设 master，不依赖 logind/seatd。
   - 现状：GitLab archive 被代理返回 HTML；git clone 卡住；改从 GitHub `kennylevinson/seatd` 源构建（进行中）。
2. **改为启动 systemd**（更彻底）：让 `arch` 的 switchroot 执行 `/sbin/init`（systemd），由 logind 提供 seat，weston 上电自启。需改 `init_p190.c` 的 arch 命令并重建 boot.img。
3. 备选：仍用 seatd，但由 systemd 服务或正确 VT 会话启动（避免手工 openvt）。

## 四、PipeWire（未上机验证）
- 已装 pipewire/wireplumber/alsa-utils；`/root/atest.sh` 已写入（起 pipewire+wireplumber，`pw-cli ls Node`、`aplay -l`）。
- 注意：mainline 音频受 ADSP/codec 限制，PipeWire 能起但可能无真实声卡节点；需上机看 `aplay -l`。

## 六、尝试修 seat（libseat builtin + shim）——仍上不了 DRM，结论
- 交叉编译 **libseat 0.9.1**（GitHub `kennylevinsen/seatd`，`-Dlibseat-builtin=enabled -Dlibseat-seatd=disabled -Dlibseat-logind=disabled`），替换 rootfs `/usr/lib/libseat.so.1`（136KB aarch64）。
- `LIBSEAT_BACKEND=builtin weston --backend=drm`：能 "Started embedded seatd / session control granted"，但**仍 `ERROR: could not open DRM device '/dev/dri/card1'`**。
- 写 `libseat-shim.so`（LD_PRELOAD，把 `libseat_open_device` 直接 `open(path,O_RDWR)`）：`LD_DEBUG=bindings` 证实已绑定到 shim，但 **weston 根本不调用 `libseat_open_device`**（shim 日志无任何记录），却仍报“打不开 card1”；而同环境下 root 直接 `open("/dev/dri/card1")` = 成功。
- **结论**：weston 15 的 drm 后端在这条路径上**绕过了 libseat**、自己开 DRM 失败（疑似 weston15 与 card1/KMS 或本内核 DRM 交互问题），**不是 seat 层能解决的**。后续应：换回**带 weston-launch 的旧版 weston（≤13.x）**、或用 **cage/sway（同样依赖 libseat，需另解）**、或读 weston15 `drm_device_open` 源码定位。

## 七、今日结论 / 下一步
- 已达成：rootfs 装好 weston+pipewire；Arch 正常 boot；**面板 vkcube 硬件渲染（Turnip 730）通过**；weston 合成器本体（headless）可运行。
- 未达成：**weston 上 DRM/面板**（seat + weston15 drm 后端双重坑）。这是 Stage 3.2 桌面合成为主的卡点。
- 下一步（建议）：① 换 weston 13（有 weston-launch，绕开 libseat）先上 DRM 桌面；② 或深挖 weston15 drm_device_open；③ PipeWire 上机验证（`/root/atest.sh`）；④ 之后才 FEX/Steam。
- 设备状态：已回 Android（adb 在线）。rootfs（含 weston/pipewire/shim）已持久化在 cust。

## 八、突破：cage（wlroots）成功上 DRM 面板 ✅

关键洞察：**wlroots 系合成器（cage/sway）确实调用 `libseat_open_device`**（weston 15 不走这条路），所以我们的 builtin libseat + `libseat-shim.so` 组合对 cage 生效。

- 安装 `cage 0.3.1` + `wlroots0.20`。
- 运行：
  ```
  LD_PRELOAD=/usr/lib/libseat-shim.so LIBSEAT_BACKEND=builtin \
  WLR_BACKENDS=drm WLR_DRM_DEVICES=/dev/dri/card1 WLR_LIBINPUT_NO_DEVICES=1 WLR_RENDERER=gles2 \
  cage -- /usr/bin/weston-simple-egl
  ```
- 结果（真机验证）：
  - shim：`libseat_open_device(/dev/dri/card1) fd=13`（成功打开，绕过 seatd 设备开失败）。
  - DRM：`Initializing DRM backend for /dev/dri/card1 (msm)`，2 CRTC / 8 plane，`DSI-1 connected`，`Modesetting 1440x3200@59.977Hz`。
  - EGL/GL：`EGL driver msm`，`GL renderer FD730`，`GLES 3.2 Mesa 26.3.1`（Turnip/freedreno 硬件渲染）。
  - 进程：cage(235/238)+ weston-simple-egl(252) 存活；**dmesg 中 DPU DSC 帧持续提交：5s=152 帧 ≈ 30fps** → 面板上有活动 Wayland 合成器画面。
- 残留小问题（非阻塞）：`Failed to allocate shm file for format table`（linux-dmabuf 格式表），`Cannot find Xwayland binary /usr/bin/Xwayland`（cage 尝试起 Xwayland，缺 xorg-xwayland）——不影响主画面；后续可装 `xorg-xwayland` 消掉。
- **待固化**：把上述启动写成 `/root/wstart.sh`（含 XDG_RUNTIME_DIR、env、cage -- 客户端），作为以后 autostart 入口。
- **用户目视确认（2026-12-10 14:xx）**：手机屏幕看到**旋转的三角形/面**，cage + weston-simple-egl 出图；同时 dmesg 4s=122 帧 ≈ 30fps。→ **Stage 3.2「Wayland 合成器 + 硬件渲染上屏」目标达成（已目视验证）。**

## 七、今日结论 / 下一步（更新）
- ✅ 已达成：rootfs 装好 weston+pipewire+cage；Arch 正常 boot；**面板 vkcube 硬件渲染**；**cage Wayland 合成器在面板以 ~30fps 硬件渲染运行**（Stage 3.2 核心桌面目标达成，真机待用户目视确认）。
- ⏳ 待办：① 固化 `/root/wstart.sh` 启动脚本（并考虑 autostart）；② 装 `xorg-xwayland` 消 XWayland 报错；③ PipeWire 上机验证（`/root/atest.sh`）；④ 之后 FEX-Emu/Steam（需解决 >1.5GiB 存储）。
- 设备状态：此刻在 mainline/Arch 且 **cage 正在跑**（面板有画面）；adb 不可用（RAM 启动）；需要回 Android 时串口 `reb`。

## 五、复现手柄
- 装/改 rootfs：`sudo bash lead-stage1\tmp\install-wayland.sh`；写脚本 `write-wtest2.sh`；fsck `fsck-image.sh`。
- 部署：`adb root; adb push thor-rootfs.img /data/local/tmp/rootfs-new.img; adb shell 'mount /dev/block/by-name/cust /mnt/leadcust; dd if=/data/local/tmp/rootfs-new.img of=/mnt/leadcust/thor-rootfs.img bs=4M; sync; umount /mnt/leadcust'`。
- 引导+跑：`powershell -File lead-stage1\tmp\boot-and-run.ps1 -RunCmd 'sh /root/wtest2.sh' -RunMs 34000`。
- 恢复：串口 `arch` 后 shell 若挂起，重启设备（本机 22:59 断电或长按电源）即可回 Android（mainline 仅 RAM 运行，不写分区）。

## 九、第二轮进展（14:xx，继续）
- **装 `xorg-xwayland 24.1.15`**：cage 的 `Cannot find Xwayland` 报错消失（Steam/X11 后续要用）。
- **固化启动脚本 `/root/wstart.sh`**：内置 XDG_RUNTIME_DIR、`LIBSEAT_BACKEND=builtin`、`LD_PRELOAD=/usr/lib/libseat-shim.so`、`WLR_BACKENDS=drm`、`WLR_DRM_DEVICES=/dev/dri/card1`、`WLR_LIBINPUT_NO_DEVICES=1`、`WLR_RENDERER=gles2`，最后 `exec cage -- "$CLIENT"`（默认 weston-simple-egl，可传参）。实测启动即 `GL renderer FD730` + `Modesetting 1440x3200`。
- **修 dmabuf 告警**：`/dev/shm` 之前不存在 → `Failed to allocate shm file for format table`。在 wstart.sh 里 `mkdir -p /dev/shm` + `mount -t tmpfs -o mode=1777,size=256M tmpfs /dev/shm`，**dmabuf 报错消失**（对后续零拷贝/视频/Steam 有用）。
- **PipeWire 上机验证**：`/root/atest.sh` → `pw-cli ls Node` 有 `Dummy-Driver`/`Freewheel-Driver`（**pipewire 守护进程能起**），但 `aplay -l` = **no soundcards found** → mainline 下无实际声卡（ADSP/codec 缺失），音频只能起图、无输出。
- **GMU flake 影响 demo**：连续暖重启下，两次验证启动都命中 GMU 抖（`Timeout waiting for GMU OOB set PERFCOUNTER/GPU_SET` → `preemption timed out / hangcheck recover`）：合成器起、DRM modeset 成功，但 GPU 不渲染帧（dsc 计数=0）。→ **demo 需要「GPU 正常」的那次启动**（用户此前已目视看到旋转三角，证明能力 OK）；暖重启会放大抖率。
- **设备卡死自愈**：Arch 的 PID1 bash 偶发被挂起（串口只回显不执行）→ **约 30–60s 硬件看门狗自动重启回 Android**，等待即可，无需手动。
- 现状：设备已回 Android、adb 在线；cust 内 rootfs 含 weston/pipewire/cage/xorg-xwayland/shim/wstart.sh，全部持久化。

## 十、音频恢复进展（2026-12-10 15:xx，按用户纠偏「优先捡回音频」）
- 结论纠偏成立：**不是缺驱动/config**。当前内核音频/ADSP 配置齐全且与统一基线逐项一致；缺的是 Arch rootfs 里的 固件+模块+运行时（已补齐）。
- 已把音频栈补进 Arch rootfs（`archimg/thor-rootfs.img`，已部署）：
  - 固件：`/lib/firmware/qcom/sm8450/adsp.*`、`/lib/firmware/cirrus/cs35l41-*`
  - 运行时：`/usr/bin/adsprpcd`、`/usr/lib/libadsprpc.so`、`libadsp_default_listener.so`、`/usr/lib/rfsa/adsp/*`(42)、`/usr/share/qcom/*.jsn`
  - 内核模块：`/lib/thor-audio/*.ko`（41 个，**符号依赖自动拓扑排序**）+ `/root/audio-up.sh`
  - 机器驱动：`qcom,sm8450-sndcard` 由 **`snd-soc-sc8280xp.ko`** 提供（项目给 sc8280xp.c 加了 sm8450 兼容）。
- 真机结果（`/root/audio-up.sh`）：
  - ✅ **ADSP remoteproc: `adsp state=running`**（固件来自 initramfs）
  - ✅ **两个 CS35L41 扬声器功放 probe 成功**（i2c 0x42/0x43, Rev B2）
  - ✅ 41 个模块**全部 insmod 成功**（无符号错误）
  - ❌ 仍无 sound card：`aplay -l` 空；`/sys/bus/gprbus` 不存在；**`gpr` 平台设备未生成**（DT 里 `glink-edge/gpr/service@1=q6apm`、`service@2=q6prm` 存在但没枚举成设备）→ ASoC 组件只有 cs35l41+dummy，缺 q6apm/q6afe/q6asm/q6prm 与 wcd938x/rxmacro/txmacro → machine 卡注册不了。
  - ⚠️ fastrpc：`no reserved DMA memory for FASTRPC`（DT fastrpc 节点缺 memory-region）；`/sys/bus/soundwire/devices` 空（SoundWire 从设备 wcd938x 等未枚举）。
- **下一步（音频）**：① 让 GPR 总线/驱动起来（apr.ko 的 gpr 支持 / gpr 设备枚举）→ q6apm/q6prm 组件出现；② SoundWire 从设备枚举（wcd938x/rxmacro/txmacro）；③ 组件齐后 machine 卡注册 → PipeWire 接管；④ 再解决 fastrpc reserved-mem 让 adsprpcd/APM 真正出声。

## 十一、存储（方案 C）结论与待执行
- **NBD 是 `=m` 且 Arch 无 modules → 不可直接用；NFSv4 `=y` 内建 → 采用 NFSv4**（用户允许的「次选」）。
- 待执行：PC 侧 F 盘建 32–64GiB 稀疏 ext4 镜像 → WSL 内挂载并导出 NFSv4（经 USB3-NCM 网段）→ 手机 Arch 挂载到数据目录 → 验证读写/符号链接/权限。**尚未开始**（本轮先做音频）。

## 十二、存储方案 C（NFSv4）—— 完成并真机验证 ✅（2026-12-10 15:4x）
- PC：F 盘建 **40GiB 稀疏 ext4 镜像** `F:\thor\work\nfsstore\steam-store.img`，WSL loop 挂到 `/mnt/steamstore`。
- WSL：`networkingMode=mirrored`（.wslconfig 确认）；装 `nfs-kernel-server`，`modprobe nfsd`（WSL 内核自带 nfsd.ko），`/etc/exports` 导出 `/mnt/steamstore 192.168.42.0/24(fsid=0,...rw,no_root_squash)`，nfsd threads=8、tcp 2049 监听。
- Windows：NCM 网卡「以太网 5 (UsbNcm Host Device #2)」= 192.168.42.1/24（已自动获得）；加了防火墙放行 TCP 2049。（ICMP 仍被防火墙拦，ping 不通属正常，TCP 通即可。）
- 手机 Arch：`usb0=192.168.42.2/24`；`mount -t nfs4 -o vers=4.2,addr=192.168.42.1,nolock 192.168.42.1:/ /mnt/store` → **成功，40G**。
- **验证**：顺序写 210MB/7.7s ≈ **27.2 MB/s**；软链接✅ 硬链接(links=2)✅ 权限 751✅ flock 文件锁✅ —— 原生 ext4 语义，Steam/FEX 可用。
- 注意：`mount -t nfs4 192.168.42.1:/ dir` 会报 “didn't pass remote address”，必须带 `-o addr=192.168.42.1`。开机自动挂载待写入启动脚本（`/root/storage-up.sh`）。
- 一键起服脚本：`lead-stage1\tmp\start-nfs.sh`（WSL 内 sudo 跑）。

## 十三、音频差量排查（步骤2，按用户纠偏，不改 DTS）
- 纠正：主线 GPR/APR 共用 **`aprbus`**（drivers/soc/qcom/apr.c 注册），此前查 `/sys/bus/gprbus` 是错的。
- 现状（跑完 audio-up 后）：`/sys/bus/aprbus` **存在但 devices 为空**；`/sys/bus/rpmsg/devices` 有 glink 通道(IPCRTR/adsp_apps/fastrpcglink/…)，ADSP running、cs35l41 probe。**但 `gpr` 平台设备未生成**（同级 `fastrpc` 平台设备已生成并 probe），故 apr 无法从 `glink-edge/gpr/service@1(q6apm)/@2(q6prm)` 实例化子设备 → q6apm/q6prm 组件缺失 → machine(snd-sc8280xp) 卡注册不了 → 无 sound card。
- 下一步（差量法）：① 对照 `thor-unified-release.img`（已证发声）的 DTB 与启动链，比较其 `glink-edge/gpr` 节点与本 DTB 差异（只读比较，不改 DTS）；② 查 gpr 设备为何未实例化（是否需 `qcom_glink_smem`/`pdr_interface`/`qrtr`/`pd-mapper` 或加载时序/`qcom,gpr` 绑定的模块缺失）；③ 逐行比对 unified 的 q6load/aud 脚本与 `/root/audio-up.sh`，补齐缺失守护/拓扑/时序。

## 十四、音频 1 轮收口结论（2026-12-10 17:xx）→ 暂缓，转 FEX/Steam
按用户纠偏做差量定性：
- **gpr 是 rpmsg 驱动**（非平台设备），依赖 ADSP 广播 `adsp_apps` 通道；实测 `/sys/bus/rpmsg/devices` **确有 adsp_apps**（还有 IPCRTR/adsp_apps/fastrpcglink 等）→ 传输层 OK。
- `/sys/bus/aprbus` 存在但**为空**；根因指向 **PDR 保护域未就绪**：apr 需 `pdr_add_lookup` 后等 PD ready 才在 aprbus 建 q6apm/q6prm 子设备，而 PD 就绪依赖用户态 **`qrtr-ns` + `pd-mapper`** 守护 + `adspr.jsn` 映射。Arch rootfs 里 **`adspr.jsn/adspua.jsn` 有，但缺 `qrtr-ns`/`pd-mapper`/`libqrtr`**。
- 包源核查：ArchARM 仓库**无** qrtr/pd-mapper 包（仅 AUR `qrtr-git`，`pd-mapper` 无）→ 补齐需**从源码编译** qrtr-ns+pd-mapper(+libqrtr)，超出「1 轮」范围。
- **判定**：现场属 (3) —— adsp_apps 在、aprbus 缺子设备，原因是缺 PDR 用户态守护（非 DTS、非驱动缺失）。**按止损规则：音频暂缓**（下次可从源码补 qrtr-ns/pd-mapper 收尾）。

## 十五、步骤3可行性（FEX/Steam）—— 关键事实
- ArchARM 仓库**没有** `fex-emu / box64 / box86 / wine / steam / tini / dumb-init`；只有 `gamescope 3.17.1`。
- 含义：FEX-Emu + x86_64 根文件系统 + Steam **不是 apt/pacman 装包能解决**，需要：① FEX-Emu（aarch64）预编译发行包或源码编译 + binfmt；② 一个 x86_64 Linux rootfs（放 /mnt/store）经 FEX 运行；③ Steam x86_64 客户端 + Vulkan thunk。**工作量较大，需明确获取途径（预编译 release vs 源码构建）**。
- PID1 加固：`tini/dumb-init` 均无包；可自编极小静态 reaper 或在 init_p190 `arch` 里 exec 之（需改 init+重建 boot.img）。

## 十七、FEX-Emu 交叉编译 + 真机跑通 x86_64 ✅（2026-12-10 18:5x）
- **预编译渠道全堵**：GitHub FEX release 0 资产；packagecloud 404；PPA 仅源码/路径 404。→ 采用 **WSL 交叉编译**（用户选定）。
- **交叉编译配方（成功）**：
  - 依赖：`clang lld nasm` + `g++-aarch64-linux-gnu`（FEX **只支持 clang，不支持 gcc**）。
  - 源码：`git clone --depth1 --recurse-submodules --shallow-submodules https://github.com/FEX-Emu/FEX.git`（1.6G）。
  - cmake（clang 交叉工具链 aarch64-linux-gnu，`-fuse-ld=lld`）：`-DBUILD_FEXCONFIG=false -DBUILD_THUNKS=false -DENABLE_LTO=false -DENABLE_CCACHE=false`（ccache 会因 ~/.ccache 权限失败；FEXConfig 需 Qt5 故关）。
  - **不要 `ninja` 全建**（会跑 unittests 的 aarch64 测试二进制而失败）；只建目标：`ninja FEX FEXServer FEXBash FEXRootFSFetcher FEXGetConfig libFEXCore.so`。
  - 产物：`Bin/FEX`(4.5M aarch64 PIE)、FEXServer/FEXBash/FEXRootFSFetcher/FEXGetConfig、`FEXCore/Source/libFEXCore.so`(3M)。
- **部署**：`/usr/bin/FEX*` + `/usr/lib/libFEXCore.so` + `/usr/share/fex-emu`(Data) 已装进 Arch rootfs（已 dd 进 cust）。
- **x86_64 rootfs**：Arch x86_64 bootstrap（127,777,964B）解压到 **`/mnt/steamstore/rootfs64`(593M)**，手机经 NFS 见 `/mnt/store/rootfs64`。
- **FEX 配置**：`/root/.fex-emu/Config.json` = `{"Config":{"RootFS":"/mnt/store/rootfs64"}}`。
- **真机验证（Arm 手机跑 x86_64）**：
  - `FEX /mnt/store/rootfs64/bin/uname -a` → `Linux (none) 6.11.0 # SMP ... x86_64 GNU/Linux`（rc=0）
  - `FEX .../bin/sh -c "echo FEX_X86_OK; uname -m"` → `FEX_X86_OK` / `x86_64`（rc=0）
- **待办（Steam）**：① 需要**重编 FEX 带 thunks**（`-DBUILD_THUNKS=true`，Vulkan/图形 thunk，依赖 libdrm/vulkan-headers/xxhash 等 aarch64 交叉库）；② 在 rootfs64 里安装 **Steam x86_64 客户端**（需 guest 网络/离线包）；③ 用 cage/XWayland + Vulkan thunk 拉起，命中 Turnip Adreno 730。④ PID1 加固（tini 无包，自编 reaper 或改 init）。

## 十八、Stage3.2 步骤1（Ubuntu24.04 多架构 + FEX 64/32 + 公网）—— 完成 ✅（2026-12-10 19:1x）
- RootFS：FEX 官方 `https://rootfs.fex-emu.gg/Ubuntu_24_04/2026-08-11/Ubuntu_24_04.sqsh`(525MB) 用 `unsquashfs` 解包为全目录 **`/mnt/steamstore/ubuntu24`(1.9G)**（避开 FUSE）。含 i386+x86_64 双架构（`lib/ld-linux.so.2`→i386、`lib64`、`lib32`、`libx32`、`chroot`、`graphics_provider.json`）。
- 公网：Windows 已有 **`thorUSB` NAT(192.168.42.0/24)**；guest `/etc/resolv.conf` 写 `223.5.5.5 / 8.8.8.8`。
- 真机验证（FEX,RootFS=/mnt/store/ubuntu24）：
  - 64 位：`FEX .../bin/uname -a` → `... x86_64 x86_64 x86_64 GNU/Linux` ✅
  - 32 位：`FEX .../usr/lib/i386-linux-gnu/ld-linux.so.2` → i386 加载器执行（missing program name）✅
  - DNS/公网：`FEX .../bin/bash -c "getent hosts archive.ubuntu.com"` → 返回 IPv6 地址 ✅
- 备注：FEX 运行期配置已改 `RootFS=/mnt/store/ubuntu24`；`/root/store-up.sh` 里默认仍写 rootfs64，**待下次部署时把默认改成 ubuntu24**。

## 十九、Stage3.2 步骤2（FEX Thunks 构建）—— PC 交叉 2 轮止损，转手机本地
- 目标：`-DBUILD_THUNKS=true` 交叉构建 Vulkan/图形 thunks（宿主 aarch64 + 客机 x86_64 双侧库）。
- 轮1：卡 **thunkgen 宿主工具依赖 OpenSSL/FFI/zlib/libxml2**（交叉 `FIND_ROOT_PATH_MODE_LIBRARY ONLY` 找的是 aarch64 sysroot，主机工具找不到）。
- 轮2：装 host dev 库 + 放宽 `FIND_ROOT_PATH_MODE_*=BOTH` 后，OpenSSL 通过，但卡 **宿主 OpenGL 缺失**(`ThunkLibs/HostLibs` 需 OPENGL_opengl/glx LIBRARY)；另外 **FFI/Terminfo/ZLIB 的 aarch64 交叉库也缺**。
- 判定：命中用户预案的「多架构头/库对齐」深水区，**PC 交叉 ≤2 轮止损**达成 → 按预案转**手机本地编译**。
- 手机本地编译**前置/难点**：Arch(aarch64) 需装 `base-devel clang cmake ninja libclang`+aarch64 vulkan/drm/wayland/x11 dev；**客机 x86_64 thunk 库仍需 x86_64 交叉编译器**（Arch 需额外 x86_64 交叉工具链，非默认）——建议在 40G NFS 目录用 FEX 源码本地编，或先在 PC 把 x86_64 交叉工具链补齐再试第3轮（已超止损，需用户另行授权）。
- 结论：**步骤2 暂未完成**（Thunks 未产出），步骤1 已达成；Steam(步骤3/4) 依赖 Thunks，暂不能验 Vulkan 透传。

## 二十、决定：无需 Thunks，客机 Turnip 已直通 A730（2026-12-10 19:2x）✅
- 零编译快测（现有无 thunks FEX + Ubuntu24 rootfs，`FEX .../vulkaninfo`，x86_64）：
  ```
  GPU0: Turnip Adreno (TM) 730 | DRIVER_ID_MESA_TURNIP | turnip Mesa driver | Mesa 26.1.6
  GPU1: llvmpipe (software)
  ```
- 说明：FEX 原生仿真 msm DRM ioctl，客机 Turnip 直接驱动 **Adreno 730 硬件**，**不需要 FEX Thunks**。
- **路线**：按用户分流 A → **跳过 Thunks，直奔 Steam**；Thunks 降级为后续性能优化项。步骤3/4 打通。
- 备注：vulkaninfo 运行时需设 `XDG_RUNTIME_DIR`；dzn/其它 ICD 会尝试并 skip，freedreno 正常枚举。

## 廿一、Steam 运行模型关键发现：FEX 不做路径重映射 → 必须 binfmt+chroot（2026-12-10 19:4x）
- 现象：`FEX /usr/lib/steam/bin_steam.sh` 报 `cd /usr/lib/steam: No such file`；FEX 客机里 `/etc/os-release`=Arch、`uname`=aarch64、`/usr/lib/steam` 不存在 → **FEX 只翻译指令+按 RootFS 加载库，不重映射绝对文件路径**。
- 已备好：Ubuntu24 rootfs 补了 **i386 `libnss3/libnspr4/libxtst6`**（`apt-get download`+`dpkg-deb -x` 绕过 stripped-rootfs 的 dpkg 坑）；`steam` uid1001 非 root 用户 + `/mnt/store/steam-home`(NFS) + FEX 配置；`su steam FEX vulkaninfo`→**Turnip A730** ✅；Steam deb(20MB)已解包进 ubuntu24。
- **正确运行模型（下一步）**：`binfmt_misc + chroot ubuntu24`——① 拷 aarch64 `FEX`+`libFEXCore.so` 进 `ubuntu24/usr/{bin,lib}`；② 注册 `x86_64`/`i386` binfmt → `/usr/bin/FEX`；③ `FEX_ROOTFS=/ chroot /mnt/store/ubuntu24 /bin/bash`；④ root chroot 后 setuid `steam`，`cage`/XWayland 显示；⑤ steam `-cef-disable-gpu -no-cef-sandbox`。
- 未完成：binfmt 注册与 chroot-Steam 拉起尚待实施；Steam 登录/出图未验证。

## 廿二、binfmt 验证暴露两阻塞（2026-12-10 19:4x）
- 实测（boot-and-run 直接跑 sb.sh）：
  1. **`/mnt/store` 未挂**（该 RunCmd 没先跑 store-up）→ ubuntu24 访问不到（易修：先 mount NFS）。
  2. **内核缺 `CONFIG_BINFMT_MISC`**：`mount -t binfmt_misc` → `unknown filesystem type 'binfmt_misc'`。→ **binfmt+chroot 模型无法工作**（chroot 内 x86 子进程无法经 FEX 透明执行）。
- **下一步（必须）**：`CONFIG_BINFMT_MISC=y`（内核 .config）→ 重编 Image + 重打 boot.img → 重启验证 `mount binfmt_misc` 可用；再 chroot ubuntu24（先挂 /mnt/store）+ 注册 x86_64/i386 → FEX，降权 steam 拉起 Steam。
- 现状：设备已回 Android、adb 在线；i386 运行库已补齐；FEX/Turnip(vulkaninfo)=A730 已验证。

## 廿三、chroot 模型不可行 → 正确为「宿主 binfmt + FEX RootFS + bind-mount」 （2026-12-10 19:5x）
- 已开启 `CONFIG_BINFMT_MISC=y` 并重编 Image + boot.img（已可用）。
- 实测：`mount binfmt_misc` OK、注册 `fex-x86_64/fex-i386` OK（reg rc=0）。但 `chroot /mnt/store/ubuntu24 /bin/uname` → **failed to run: No such file**。
- 根因：**FEX 是 aarch64 二进制，ubuntu24 是 x86_64 rootfs**；chroot 内无 aarch64 动态加载器 → FEX 无法在 x86 chroot 内运行；且 aarch64 与 x86_64 的 `libc.so.6` 同名，不能混装。
- **正确模型**：不 chroot。宿主(Arch aarch64) 注册 binfmt x86→`/usr/bin/FEX`（aarch64 原生可跑，宿主库齐全）；`FEX` 配置 `RootFS=/mnt/store/ubuntu24` 供 x86 库；**Steam 的绝对路径（/usr/lib/steam、/usr/bin/steam、/usr/share/steam 等）用 bind-mount 从 ubuntu24 映射到宿主同名路径**；子进程 x86 exec → 宿主 binfmt → FEX（HOME/RootFS 生效）。非 root 用 steam 用户，cage/XWayland 供显示。
- 未完成：bind-mount 映射与 Steam 首次拉起/登录仍待实施。设备回 Android。

## 廿四、收尾断点 + 下轮架构精修（FEXBash Overlay，免多目录 bind-mount）（2026-12-10 20:0x）
- 用户精修（纠正廿三的实现细节）：FEX `RootFS` 是 **Overlay 覆盖模型**，只对**运行在 FEX 内的 x86 进程**生效，并刻意透传宿主 `/etc/os-release` 等；因此之前 os-release=Arch 属**预期**。真正 `FEX <hostpath>` 找不到 `/usr/lib/steam`，是因为 `/usr/bin/steam`、`bin_steam.sh` 是 **shell 脚本**，被宿主 aarch64 `/bin/bash` 执行、没进 FEX Overlay；且脚本内 `uname -m` 会返回 aarch64 触发 Valve 架构异常分支。
- **更干净落地（下轮首选）**：用 **`FEXBash`**（由 FEX 启动客机 x86_64 `/bin/bash`）执行 `bin_steam.sh` → 脚本链整体在 FEX Overlay 内，`/usr/lib/steam` 自动解析到 ubuntu24，`uname -m`=x86_64，零宿主目录污染。仅当自编 FEX 无 FEXBash 时，才退回单目录 `mount --bind ubuntu24/usr/lib/steam /usr/lib/steam` 兜底。
- 下轮前置排雷：① `XDG_CONFIG_HOME` 隔离后 FEX 读 `$XDG_CONFIG_HOME/fex-emu/Config.json`，显式导出 `FEX_ROOTFS=/mnt/store/ubuntu24` 最稳；② 检查 `CONFIG_USER_NS=y`（Proton pressure-vessel 需要）；③ 花屏/黑块加 `TU_DEBUG=sysmem`。
- **本轮断点状态（最理想停靠点）**：设备回 Android、adb 在线；内核已 `CONFIG_BINFMT_MISC=y`（Image+boot.img 已重打）；cust rootfs 含 FEX/thorinit/store-up；`/mnt/store`(40G NFS)=`ubuntu24`(1.9G, i386+amd64, steam.deb 已解包, libnss3/nspr4/xtst6 i386 已补) + `rootfs64`(旧，可弃) + `steam-home`(uid1001)。下轮：FEXBash 零污染起 Steam 首启。
- 归属：内核 binfmt_misc + 下轮 Steam 落地 = 线二；线一/线三冻结（Steam 点亮后再补 qrtr-ns/pd-mapper 音频）。

## 廿五、FEXBash 实测：FEX RootFS 不虚拟化文件/exec 路径（关键）（2026-12-10 20:2x）
- 执行：`sh /root/store-up.sh`（已固化 binfmt）→ 预检结果：
  - ✅ GMU 本次干净；`CONFIG_BINFMT_MISC=y`、`CONFIG_USER_NS=y`；`/proc/sys/fs/binfmt_misc/{fex-x86_64,fex-i386}` 已注册（store-up 幂等固化生效）。
  - ⚠️ `xhost` 装不上：设备系统时钟错（SSL 证书 not yet valid）→ pacman 失败（可 `date -s` 修后重试）。
  - `steam` 用户 uid1001 已建；`/mnt/store/steam-home` 属 1001。
  - ❌ **`su steam -c "FEX_ROOTFS=/mnt/store/ubuntu24 FEXBash -c 'uname -m; ls /usr/lib/steam/bin_steam.sh'"` → 返回 `aarch64` 且 `/usr/lib/steam` 不存在**。
- **结论**：FEX 的 RootFS **只用于库加载，不虚拟化任意文件路径/子进程 exec 路径**；guest bash 里 `uname` 仍解析宿主 `/usr/bin/uname`(aarch64)。「FEXBash over overlay 免 bind」在 aarch64-FEX + x86_64-rootfs 组合下**不成立**。
- **真正可行路径**（下轮决策）：① **proot**（用户态 root，非 root 路径重映射）包住 ubuntu24 + FEX —— 即 DroidDeck 内置 proot 的原因，是跑整台 x86 发行版应用（Steam 绝对路径/子进程）的标准解；② 或把 Steam 所需绝对路径（/usr/lib/steam、/usr/bin/steam、/usr/share/... 及运行时 ~/.steam）**逐个 bind-mount** 到宿主（脆弱、易漏）。②已被证明 over-overlay 不可行，①更彻底。
- 备注：FEXBash 位于 /usr/sbin 与 /usr/bin；FEX/FEXServer/FEXRootFSFetcher 均在。

## 廿六、源码实锤：FEX RootFS = 库/Thunk Overlay，不做全路径虚拟化（2026-12-10 20:5x）
- 5-min 排障结果：Config RootFS=ubuntu24 正确；ubuntu24 的 /bin/bash、/usr/bin/bash、/usr/lib/steam(bin_steam.sh/bootstrap) 都在；校时✅；xorg-xhost 装好✅(`/usr/sbin/xhost`)。
- 直调客机 bash（含 root 与非 root、host/guest 两种 exe 路径）：`uname -m` 恒为 **aarch64**、`/usr/lib/steam` 不存在、os-release=Arch；FEX 日志 `Failed to remap /proc/pid/cmdline (prctl EPERM)`（非 root），但**root 下同样 aarch64**。
- **源码结论**：`FEXCore/…/Context.h` 读 `RootFSPath`；`Source/Tools/LinuxEmulation/LinuxSyscalls/FileManagement.cpp` 中 RootFS 仅用于 **`RootFSFD=LDPath()` 的库/ThunkDB/multiarch 库前缀/PV overlay**；**没有任何针对任意 open/execve 路径的 chroot 式重映射**。
- 因此：**「FEX 原生 RootFS overlay 跑 Steam（绝对路径+子进程）」在本构建不存在**；要跑整台 x86 发行版应用必须有“路径虚拟化层”：① proot（用户态 root，ptrace 重映射；用户以性能/与 FEX 冲突为由否决）② bind-mount 关键路径到宿主（B；用户暂缓）③ 真 chroot（aarch64-FEX 进 x86-rootfs 不可行）。
- 现状：设备回 Android；binfmt_misc/时钟/xhost/i386 库/steam 已解包 均就绪，**仅差“路径虚拟化”这一层**才能拉起 Steam。

## 廿八、方案 A（最小 bind）实机：Steam 引导真跑起来了；卡 userns + i386 libc（2026-12-10 22:0x）
- 做法：`mount --bind /mnt/store/ubuntu24/usr/lib/steam /usr/lib/steam`；`/mnt/store/steam-bin/uname`→客机 x86 uname（PATH 前置，返回 **x86_64**，不动宿主）；`/run/user/1001`；wrapper `unset LD_PRELOAD`；cage+XWayland `:0`；`su steam` 跑 `bin_steam.sh`。
- **结果（关键进展）**：Steam 32 位 bootstrap 与 **steam-runtime 真的执行了**：`Setting up Steam content`、解包 `ubuntu12_32/steam-runtime`、`ubuntu12_32/steam` 生成、`steam.sh[393]` 跑起来 → **证明 A 能把 Steam 客户端进程链在 FEX 下启动**（非“跑不起来”）。
- **两个新拦路（kernel/runtime 级，非路径墙）**：
  1. **`unshare -Ur true` → EPERM**（`CONFIG_USER_NS=y`、`/proc/sys/user/max_user_namespaces=46359`，`unprivileged_userns_clone` 无此 sysctl）→ Steam `steam-runtime-check-requirements`/`bwrap` 报 “No permissions to create a new namespace … Steam now requires user namespaces”，硬闸门。可能是 LSM/AppArmor 限制 unpriv userns 或内核补丁；需内核/安全级排查。
  2. **32 位 `libc.so.6` 检测缺失**：`steam-runtime-check-requirements` 报 `You are missing the following 32-bit libraries: libc.so.6`（i386 libc 在 ubuntu24 有，需查 FEX 对 i386 libc 的识别/该检查工具为何判缺）。
- 另外本次 boot 命中 **GMU OOB 抖动**（`a6xx_gmu_set_oob GPU_SET timeout`），GPU 该次不渲染，Steam UI 即使起来也会受影响，需好 boot。
- 断点：设备回 Android（adb）。下轮方向：① 排查/放通 unpriv userns（内核 Kconfig/LSM/sysctl 或 AppArmor）；② 解决 i386 libc 检测；③ 好 boot + A 启动观察是否出登录窗。仍未引入 proot。

## 廿九、switch_root 解 userns EPERM + ldd shim 解 libc.so.6 误报（2026-12-11 18:xx）
- **闸门1 userns EPERM 根因并解决（用户判断正确）**：内核 `create_user_ns()` 有 `if (current_chrooted()) return -EPERM`；旧 `init_p190` 的 `arch` 用普通 `chroot` → 进程被判 chrooted → `unshare(CLONE_NEWUSER)` EPERM。改 `init_p190.c` 的 `arch` 为 **switch_root 语义**：`chdir("/newroot") → mount(".","/",MS_MOVE) → chroot(".") → chdir("/") → exec /thorinit`（仅重编 init/initramfs，未动内核 Image）。
  - 实机验证：`ROOT_UNSHARE && STEAM_UNSHARE: unshare -Ur id → uid=0(root) rc=0`；`/proc/self/mountinfo` root=`7:0 / / - ext4 /dev/loop0`（fs_root==ns_root）。✅ **EPERM 消除，无需改内核/ DTS。**
- **闸门2 32位 libc.so.6 误报解决**：`steam.sh` line475 `if ! LD_PRELOAD= ldd "$1"`——宿主 aarch64 `ldd` 对 32 位 x86 二进制失败→误判缺 libc.so.6→`Press enter` 卡住。在 steam PATH 前置 `/mnt/store/steam-bin/ldd` shim（`/usr/bin/ldd "$@"; exit 0`）→ 误报消失。
  - 实机验证：`steam.sh: Running Steam on archarm 64-bit`、`STEAM_RUNTIME enabled`、**`Updating Steam runtime environment...`**，`srt-bwrap`/`steam-runtime-check-requirements` 均正常跑（userns 真通）。两个硬闸门全破。
- **新卡点（下一处，极简 init 典型缺口）**：`steam-runtime/setup.sh` 停在 **4%**，报 `setup.sh: line 131: /dev/fd/63: No such file or directory`（bash 进程替换）。根因：`devtmpfs` 不自动建 `/dev/fd`、`/dev/std{in,out,err}` 软链与 `/dev/pts`（通常 systemd/udev 补建；我们极简 thorinit 未做）。
- **看门狗/GPU 纪律**：本次在 GMU OOB 抖动启动上叠跑 Steam 负载导致看门狗重启；下轮起 **GMU 坏启一票否决**（`dmesg` 见 `PREPARE_SLUMBER`/`OOB` 超时即重启重进）。
- 断点（2026-12-11 18:3x）：设备回 Android、adb 在线；`out/boot/thor-persist-high.img` 已含 switch_root（init 改）；`/mnt/store/steam-bin/ldd` shim 在 NFS；`init_p190.c` 已提交仓库。
- **下轮第1步（4 行软链根治）**：`ln -sfn /proc/self/fd /dev/fd; ln -sfn /proc/self/fd/0 /dev/stdin; .../1 /dev/stdout; .../2 /dev/stderr; mkdir -p /dev/pts; mount -t devpts devpts /dev/pts`（固化进 store-up.sh 或 thorinit）；**另加 `/dev/shm`：`mkdir -p /dev/shm && mountpoint -q /dev/shm || mount -t tmpfs -o mode=1777 tmpfs /dev/shm`**（极简 devtmpfs 也不建 /dev/shm，steamwebhelper/CEF 强依赖 POSIX 共享内存，提前补可避免空白窗/闪退）；验证 `su steam -c 'cat <(echo fd_ok)'` 打印 fd_ok。然后干净 GPU 冷启 + 方案 A 冲过 setup.sh 100% → Steam 登录窗。

## 三十、devtmpfs 三项补齐完成并验证；Steam 负载下整机重启（2026-12-11 18:4x）
- **本轮目标（devtmpfs 缺口）已闭环并真机验证**（干净 GMU 启动上）：
  - `ln -sfn /proc/self/fd /dev/fd` 等 + `mkdir /dev/{pts,shm}` + `mount -t devpts` + `mount -t tmpfs -o mode=1777 tmpfs /dev/shm`。
  - `su steam -c 'cat <(echo fd_ok) && unshare -Ur id && touch /dev/shm/.shm_ok'` → **`fd_ok` / `uid=0(root)` / `shm_ok` / `uname=x86_64`** 全绿。`/dev/fd` 进程替换、unpriv userns、POSIX 共享内存都对 steam 可用。
  - 同时确认 `/usr/lib/steam` bind、renderD128 666、`/run/user/1001` 就位。
- **新问题：Steam 负载下整机反复重启回 Android**（本 boot 起 dmesg 无 GMU 但跑 Steam 后 COM5 掉、adb 回 Android；上一轮同现象）。Steam 进程当时：`bin_steam.sh` + `srt-logger(FEX)` 在跑，但 `console-linux.txt`(mtime 10:44 旧) 未更新、`steam-firstboot.log` 0 字节（steam.sh 进 "Log already open" 后输出转 Steam 自身日志）。
- 另：`cage` 的 Xwayland 固定起在 **`:1`**（清 `/tmp/.X11-unix` 亦如此），已把 wrapper `DISPLAY=:1` 修正（之前写死 :0 导致连不到 X）。
- **下轮优先排查重启原因**：读 pstore/ramoops（`/sys/fs/pstore/*console*`）或 `dmesg` 最后行，判断是 GPU/GMU hang、watchdog、还是 OOM；严格 GMU 坏启否决 + 干净冷启再试；必要时 Steam 侧再降负载（已 `-cef-disable-gpu`）。
- 断点：设备 Android、adb 在线；devtmpfs 补丁尚未固化进 `store-up.sh`（本轮为 live 执行，下轮部署时并入镜像）。仓库 HEAD 仍 `1ae1e32`（本轮离线未改仓库）。

## 三十一、pixman 软件合成一枪：死因锁 Adreno 3D；Steam 卡 bwrap（2026-12-11 19:1x）
- 隔离条件：`chmod 600 /dev/dri/renderD128`（steam 摸不到 Adreno）、`WLR_RENDERER=pixman WLR_RENDERER_ALLOW_SOFTWARE=1`（让 wstart 的 `WLR_RENDERER=${WLR_RENDERER:-gles2}` 可覆盖）、`LIBGL_ALWAYS_SOFTWARE=1`、`-srt-logger-opened`。
- 结果：cage pixman 正常（DRM DSI-1 modeset 1440x3200、Xwayland :1、glamor 回退 sw 预期）；`setup.sh: Steam runtime environment up-to-date!`（100% 完成）；心跳 `max_temp 45.5→47.8°C`、`mem_avail 10.3GB`、`load≈0.2`；**全程未重启**（COM5 在、adb 无）。
- **死因定案：Adreno 3D / GLES / Turnip 渲染负载 = 整机重启元凶**；KMS/xwayland、CPU/FEX、OOM、温控（仅 47°C）全部洗清。
- **但黑屏（命中 2）**：Steam 链存活（`bin_steam`+`srt-bwrap --bind / / true`+`steam-runtime-check-requirements` 在跑），**未见 `steamwebhelper`/GUI 窗口** → 卡在 FEX 下 `bwrap`/userns 自检；`steam.sh` 已到 `Log already open` 后转自身日志。
- 插曲：`tee: /mnt/store/steam-home/steam-pixman.log: Permission denied`（文件属 root，steam 1001 无法追加）→ 详细输出落在 `/tmp/cage-pixman.log`；已 `chown steam`（下枪可完整抓）。
- devtmpfs 补丁已**固化写进 `/root/store-up.sh`**（cust，设备持久；F:\ image 尚未含，若下次 redeploy rootfs 需重新固化或先更新镜像）。
- **下轮**：① 查 FEX 下 `srt-bwrap --bind / / true` 为何卡（FEX 对 bwrap/userns/mount 的仿真），决定是绕过 Steam runtime 自检、还是单点修 FEX；② 单独查 Adreno DRM/GMU（原生 GPU 路径）；③ 修 steam 日志归属便于抓 GUI。

## 三十二、起 bwrap：自检卡死根因 + 旁路后卡 FEX 32 位 ELF（2026-12-11 19:1x-20:xx）
- 单测（`renderD128=600` 沙箱）：`unshare -Ur id` → `uid=0(root)` rc=0 ✅；但 **`srt-bwrap --bind / / /bin/true` → `bwrap: open /proc/<pid>/ns/ns failed: No such file or directory` rc=1**；**`steam-runtime-check-requirements --verbose` → timeout 124（挂死）**。
- 结论：**Steam 启动链卡在 FEX 下 `srt-bwrap` 无法正确打开 `/proc/PID/ns/*`（namespace fd）**，自检 hang；userns 本身已通。
- 旁路：把 `.../steam-runtime/amd64/usr/bin/steam-runtime-check-requirements` 备份为 `.orig` 并换成 `exit 0` shim；配合 `chmod 600 renderD128` + `pixman` 拉起 → **`steam.sh: Steam client's requirements are satisfied`** ✅，随后进入下一阶段。
- **新单点**：紧接着报
  `Invalid or Unsupported elf file. This is likely due to a misconfigured x86-64 RootFS` / `Current RootFS path set to '/mnt/store/ubuntu24'`
  → **FEX 加载 32 位 Steam 客户端（`linux32/steam` / `ubuntu12_32/steam` 的 i386 ELF）失败**。温度 45.9–46.3°C、`mem_avail 10.4GB`、**未重启**（本次 `renderD128` 600 封住 Adreno）。
- 断点：设备回 Android；下一枪方向 = 让 FEX 正确加载 i386 Steam 客户端（RootFS 的 32 位 loader/库、或 FEX 32bit 模式/参数、或改用 64 位客户端入口）。bwrap 自检旁路与 `check-requirements.orig` 备份已落盘（在 cust/NFS steam-home）。

## 三十三、32 位 ELF 加载根因=缺 /lib/ld-linux.so.2（usrmerge 断裂）→ 已修通（2026-12-11 21:0x）
- 离线核查（PC/WSL）：`steam` = `ELF 32-bit i386, PT_INTERP=/lib/ld-linux.so.2`；但 `ubuntu24/lib` 是**实体目录**（仅含 udev，非 `usr/lib` 软链），`/lib/ld-linux.so.2` 不存在；32 位 loader 只在 `usr/lib/i386-linux-gnu/ld-linux.so.2`。→ FEX `FEXInterpreter.cpp:503 if(!Loader.ELFWasLoaded())` 报 “Invalid or Unsupported elf file”。
- 修复：`ln -sfn ../usr/lib/i386-linux-gnu/ld-linux.so.2 ubuntu24/lib/ld-linux.so.2`；并补 `lib/i386-linux-gnu → ../usr/lib/i386-linux-gnu`、`lib/x86_64-linux-gnu → ../usr/lib/x86_64-linux-gnu`（后者 64 位走 `/lib64→usr/lib64` 本来已通）。
- 上机验证（`renderD128=600` 沙箱，防 Adreno 重启）：
  - `FEX ubuntu24/usr/lib/i386-linux-gnu/ld-linux.so.2 --version` → **`ld.so (Ubuntu GLIBC 2.39-0ubuntu8.8) stable release version 2.39`** ✅
  - `FEX .../ubuntu12_32/steam --version` → **`Steam Client launched` / `Create window` / `Verifying installation...` / download hosts client-update.steamstatic.com** ✅ —— 32 位客户端启动，ELF 报错消失。
- 注意：该测试设备时钟 1970（脚本未校时）→ 后续 HTTPS 客户端更新会撞证书；完整跑前先 `date -s`。
- 断点：设备回 Android；ubuntu24 镜像已补 `/lib` 兼容链接（F: 镜像持久）。下轮完整跑：`date -s` + `renderD128=600` + `pixman` + check 旁路 → 客户端自更新 → 登录窗。

## 三十四、单枪单次自更新：跑到 2% 因速率止损（2026-12-11 21:1x）
- 条件：`date -s 2026-12-11 21:15`（校时成功）、`renderD128=600`、`panic=0`、check-requirements 旁路在位、`pixman` 软合成、日志属 steam。
- 结果：**32 位 Steam 客户端真的走自更新了**——`Downloading update (3,758 → 9,698 → 12,397 of 504,927 KB)`，HTTPS 拉 `client-update.steamstatic.com` 正常（时钟已对），`Steam` 目录 74M→76M，`package/` 落盘 `resources_*.zip.vz`。
- **速率实测 ~64 KB/s**（21:16:06 3,838KB → 21:17:38 9,698KB ≈ 64KB/s），493MB 全量 ETA **≈2 小时**；按“单枪不深耗”纪律 stop-loss：kill + sync + reboot Android。
- 未到登录窗；但**所有 GUI 前置闸门均通过**（32位 ELF 加载、客户端启动、HTTPS 下载、pixman 稳定零重启）。部分包已在 `Steam/package/`，下轮自更新可续传。
- 下轮：挑长时段让自更新跑完（`diag-mon` 的 `steam_dir` 持续增长判断），再出登录窗；之后转「锁 GPU 最低频 vs GMU」。

## 三十五、PC 原生 chroot 跑自更新 + CDN 限速定性（2026-12-11 21:2x）
- 做法：WSL 里 `chroot --userspec=1001:1001 /mnt/steamstore/ubuntu24`，把 `steam-home` 绑到与手机一致的 `/mnt/store/steam-home`（保证绝对 symlink 通用），原生 x86_64 跑 `/usr/lib/steam/bin_steam.sh`。注意该 FEX rootfs **无系统 `etc/passwd/group`**（精简），需补 `steam:x:1001`。
- 结果：更新确实推进（`package/` 增长，`Steam` 76→88M），但速率仍 **~50–100 KB/s**。
- **定性**：WSL 出网实测 **1.8 MB/s**（Cloudflare 25MB），`client-update.steamstatic.com` 可连（HEAD 403 正常）；而手机/FEX 与 PC 原生同样 ~50KB/s → **瓶颈=Steam CDN/更新器单连接限速**，与 FEX、USB-NCM、WSL 带宽均无关。493MB ETA 1–3h。
- 处置：`setsid chroot ...` 把更新**脱离会话常驻**（日志 `/mnt/steamstore/steam-pc-update.log`；进度看 `Steam/logs/console-linux.txt`），PC 保持开机即可后台跑完；WSL/PC sleep 会暂停、恢复可续传。
- 下轮：确认 `Steam` 目录 ~1GB 且出现更新后客户端；然后手机干净冷启（GMU 否决）+ `date -s` + `renderD128=600` + `panic=0` + pixman → 零下载直冲登录窗；再复核自更新是否覆写 `check-requirements` 旁路。

## 三十六、自更新完成＋128 位客户端就位；新拦路=X 连接（XOpenDisplay failed）（2026-12-11 21:4x）
- PC 原生 chroot 更新完成（Steam 2486M、`ubuntu12_64/steamwebhelper` 12.5M 就位）；手机再跑时又补拉 483MB（这次 ~5MB/s，1–2 分钟完成），最终 **Steam 2984M→3.0G**、64 位客户端就位。自更新把 `steam-runtime-check-requirements` 覆写回 ELF → 已重打 `exit 0` 旁路。
- **新拦路（GUI 只差这一层）**：x86 更新器/64 位客户端起窗时报
  `CBaseLinuxUpdateUI::BaseCreateWindow: XOpenDisplay failed`
  `Error: Unable to open a connection to X` / `Check your DISPLAY environment variable`
  （DISPLAY=:1，cage 的 Xwayland :1 已在、`xhost +local:` 已执行）。
- 推测：FEX guest 内对 `/tmp/.X11-unix/X1` 的可见性/鉴权（可能 RootFS 有 `/tmp` 导致路径视图/竞态），或 Xwayland lazy 重启后 socket 变化 + `XAUTHORITY` 未透传。
- 断点：设备回 Android；Steam 3.0G + 64 位客户端持久在 NFS。下轮修 X 连接：检查 `su steam -c 'ls -l /tmp/.X11-unix; DISPLAY=:1 xdpyinfo'`（若 FEX 下看不到，考虑把 /tmp/.X11-unix 绑进 RootFS 或设 `XAUTHORITY`/`xhost` 后再连），通过后即可出登录窗。

## 三十七、X11 三层排查：鉴权层卡住（Authorization required）（2026-12-11 22:0x）
- PC 侧先删了 `ubuntu24/tmp`（残留目录，已清）。
- 上机三层排查结果（`steam-pixman.log`）：
  - `/tmp` 与 `/tmp/.X11-unix` 均 `1777`；socket `X1` 存在（`srwxr-xr-x`）。
  - `xhost` 列表：`SI:localuser:steam`、`SI:localuser:root`、`LOCAL:` 均已加入 ✅。
  - `steam` 用户能看到 `X1`、`XAUTHORITY=unset` ✅。
  - 但 Steam 起窗仍报 **`Authorization required, but no authorization protocol specified`** → `CBaseLinuxUpdateUI::BaseCreateWindow: XOpenDisplay failed`。
- 结论：**卡在 Xwayland 的 auth cookie 层**——`xhost +SI:localuser:steam` 与 Xwayland 自带的 `-auth` cookie 文件并存时，非 root 连接仍被拒。
- 解法（下轮直接上）：给 cage 的 Xwayland 关访问控制 —— `XWAYLAND_EXTRA_ARGS=-ac`（或 `XWAYLAND_ARGS`，按 cage/wlroots 版本），配合已有 `xhost +local:` 必然放通；备选：生成 world-readable `XAUTHORITY`（`xauth -f /tmp/.Xauthority export`）并导出给 steam。
- 另：`ubuntu24/usr/bin/xdpyinfo` 不存在（rootfs 未装 x11-utils），诊断用它需先补；本轮以 `xhost`/socket 检查替代。
- 断点：设备回 Android；Steam 3.0G 就绪、requirements 通过、更新器能起（`Steam Client launched`）、只差 X 鉴权这一层出窗。

## 三十八、更正：`XWAYLAND_EXTRA_ARGS` 无效，须 `WLR_XWAYLAND` 包装 + `chmod 666` socket（2026-12-11 22:2x）
- **更正一**：wlroots/cage **不认 `XWAYLAND_EXTRA_ARGS`**（会被静默忽略）。真正变量是 **`WLR_XWAYLAND=<可执行路径>`**，用它指向 2 行包装脚本把 `-ac` 转发给 `/usr/bin/Xwayland`。
- **更正二**：`/tmp/.X11-unix/X1` 权限是 `srwxr-xr-x`（0755，wlroots 按 root umask 022 建）；Linux 上非 root `connect()` Unix socket **必须有 `w` 权限** → 必须 `chmod 666 /tmp/.X11-unix/X*`。且 wlroots 默认不带 `-auth` cookie、靠 `SO_PEERCRED` 只放行 root，FEX/命名空间边界下即触发 `Authorization required`。→ 故 `-ac` 与 `chmod 666` 必须**同时**到位（这也解释了前一轮"xhost 已加 SI:localuser:steam 却仍拒绝"）。
- 下轮一枪（三件套）：
  1. `printf '#!/bin/sh\nexec /usr/bin/Xwayland -ac "$@"\n' > /usr/local/bin/xwayland-ac && chmod +x`
  2. 包装脚本内（cage 建出 X1 之后、su steam 之前）：`chmod 1777 /tmp /tmp/.X11-unix; chmod 666 /tmp/.X11-unix/X*; DISPLAY="$D" xhost +`
  3. `WLR_XWAYLAND=/usr/local/bin/xwayland-ac WLR_RENDERER=pixman WLR_RENDERER_ALLOW_SOFTWARE=1 sh /root/wstart.sh /root/steam-pixman.sh`
  - 验证：`ps -ef|grep Xwayland` 含 `-ac`；日志无 `Authorization required`/`XOpenDisplay failed`；socket 变 `srw-rw-rw-`。
- 备忘：出窗后若白屏无 X 报错，先查 `steamwebhelper` 是否缺 `dbus`，外层套 `dbus-run-session --`。

## 四十一、存储方案终定：WiFi 热点 + Windows 原生 NBD（✅ 8 秒打通）（2026-12-12 12:00-15:00）
- **放弃 WSL NFS**（内核 nfsd 卡死、nfs-ganesha 无法注册 NFSv4、USBNCM 网卡反复消失）。
- **最终方案**：PC 移动热点（`192.168.137.1`，SSID `LIBERTYLIN` / WPA2 `12345678`）+ 手机 `wlan0`（`wpa_supplicant`）+ **Windows 原生 Python NBD 服务端**（`win_nbd4.py`，lseek+read/write，端口 10809）+ 手机 `nbd-client` → `/dev/nbd0` → `mount -t ext4`。
- **实测全链路 8 秒**：`wpa COMPLETED(6s)` → `ip=192.168.137.x` → `NBD Negotiation 8192MB → Connected` → `mount_rc=0` → `steam-home 2556M` 可见。
- 关键坑位（均已解决）：
  - `nbd-server`(3.23) 在此 WSL 静默退出 → 自写 Python NBD 服务端。
  - **Windows Python 无 `os.pread/os.pwrite`** → 改 `os.lseek + os.read/write`。
  - `mm.flush()` 刷整个 8G → 改 `os.fsync`（否则 ext4 日志 flush 拖死）。
  - WSL 的 `wsl -e` 每次是新 mount namespace，镜像挂载不跨命令保留 → 编辑必须在单条脚本内完成。
  - tar 把 `wpa_supplicant-2:2.12` 文件名里的 `2:` 当远程主机 → 用 `./` 前缀。
- 注入 rootfs 的组件：`wpa_supplicant`/`wpa_cli`/`wpa_passphrase`/`iw`、`nbd-client`、`sshfs`/`ssh`、`libfuse3.so.4`、`libpcsclite.so.1`、`libssl.so.4`/`libcrypto.so.4`(openssl 4.1.1)、`liburing.so.2`、`libdbus-1.so.3.38.5`(dbus 1.16.6)、`libexpat.so.1.14.0`(expat 2.11)、`dbus-daemon`/`dbus-run-session`/`dbus-launch`、`/etc/machine-id`。
- **内核模块编译并注入**：`fuse.ko`、`nbd.ko` 放到 `/lib/modules/6.14.0/kernel/...`；`modprobe` 因缺 modules.alias 失效，**改用 `insmod <全路径>`**（store-up.sh 已固化）。

## 四十二、Steam 64 位客户端启动链推进（2026-12-12 14:00-15:00）
- **等长 shim 技巧**：Steam 按**文件大小**校验，把 `steam-runtime-check-requirements` 写成 `exit 0` 后**用 `#` 注释填充到原始字节数**（`pressure-vessel/bin/...`=230400、`steamrt3c_platform_3c.0.20261103.../files/bin/...`=242696）→ `Verification complete` 通过，**不再触发重解包**（重解包是之前整机重启的诱因）。
- `wstart.sh` 里 `export WLR_RENDERER=gles2` 硬编码 → 改为 `${WLR_RENDERER:-gles2}`，否则 cage 走 Adreno（FD730）而非 pixman。
- 逐层突破记录：
  1. `SteamRT3 Steam` 启动 ✅
  2. `Verification complete` + 符号链接建立 ✅（无重解包）
  3. `ReexecSteamLinux: re-launching steam in SteamRT runtime`
  4. 缺 session bus → 注入 dbus 后 `dbus-daemon --nofork --session` 运行 ✅
  5. `srt-client-container` + `x86_64-linux-gnu-srt-launcher-service` + **`pressure-vessel-wrap`** 全部起来 ✅
- **仍未达**：`steamwebhelper` 未出现、无窗口；设备在 pressure-vessel 阶段运行 **4–5 分钟后再次重启**（`renderD128=600` 已封，非 Adreno；疑为重 IO/看门狗/长时负载）。
- **下一步**：① 抓重启前 dmesg（需把 dmesg 持续写盘）；② 试 `-cef-disable-sandboxing`/跳过 pressure-vessel（`STEAM_RUNTIME=0` 或 `PRESSURE_VESSEL_*` 环境变量）；③ 给大核限频降低负载峰值。

## 四十三、★根因锁定：`CONFIG_QCOM_WDT=m` 未加载 → 硬件看门狗 ~5 分钟复位（2026-12-12 15:55-16:55）
- **决定性对照实验**：仅挂 NBD、**完全不跑 Steam / 不启 cage / 不碰 /dev/dri**，心跳显示
  `[IDLE 16:37:41] up=293.39s T=45.5C mem=10470MB load=0.05` → 设备在**完全空闲**下仍于 ~293s(4.9min) 复位。
  → **推翻此前所有「Steam/图形栈导致重启」的判断**；重启是**基线缺陷**，与 Steam、pixman、NBD 均无关。
- 佐证：`no /dev/watchdog`、`pstore` 为空、dmesg 复位前无任何报错、温度 45°C、内存 10.4GB、`pdreason=0x2`(PS_HOLD)。
- **根因**：`zcat /proc/config.gz | grep WATCHDOG` →
  `CONFIG_WATCHDOG=y`、`CONFIG_WATCHDOG_HANDLE_BOOT_ENABLED=y`、**`CONFIG_QCOM_WDT=m`**、`CONFIG_QCOM_SCM=y`。
  Qualcomm APSS/TZ 看门狗是**模块**，而 persistent rootfs **不含任何内核模块**（仅手工注入 fuse.ko/nbd.ko）→
  **`qcom-wdt.ko` 从未加载 → 无人喂狗 → TZ 约 5 分钟后强制 PS_HOLD 复位**。
- **修复方案（待执行）**：`make M=drivers/watchdog modules` 编译 `qcom-wdt.ko` → 注入
  `/lib/modules/6.14.0/kernel/drivers/watchdog/` → 启动脚本 `insmod`。因 `HANDLE_BOOT_ENABLED=y`，驱动绑定后内核会自动接管喂狗，无需用户态守护。
- **当前阻塞**：WSL 崩溃（`HCS_E_SERVICE_NOT_AVAILABLE`，`vmcompute`/`LxssManager` 不可用），无法编译模块。需重启 PC 或启动 Hyper-V 服务后继续。
- 备选（若模块路线受阻）：把 `CONFIG_QCOM_WDT=y` 编进内核 Image（需重编内核，属必要修复）。
- **其他已确认可用**：存储(NBD over WiFi 8s)、binfmt 注册、`uname shim -> x86_64`、Steam 哨兵 `.steam-disable-steamrt64-client` 生效跳过 pressure-vessel、dbus 会话总线、大核限频（policy4=998400 / policy7=1171200）。

## 四十四、★复位真因再确认：Gunyah 虚拟看门狗（mainline 6.14 完全无支持）（2026-12-12 17:00-18:00）
- **从 Android 内核日志取证（决定性）**：
  ```
  init: Loading module /lib/modules/qcom_wdt_core.ko
  init: Loading module /lib/modules/gh_virt_wdt.ko
  gh-watchdog hypervisor:qcom,gh-watchdog: QCOM Apps Watchdog Initialized
  modprobe: qcom_soc_wdt.ko
  ```
  Android 的 device-tree 里是 **`/hypervisor/qcom,gh-watchdog`**（Gunyah 虚拟机看门狗，无 `reg`，走 HVC）。
- 我们的内核 `6.14.0`：**根本没有 Gunyah 栈**（无 `drivers/virt/gunyah`、无 `CONFIG_GUNYAH`、无 gh-wdt 驱动）。
  → 无法喂狗 → 约 **290s(≈4.8min)** 后被 hypervisor/TZ 强制 `PS_HOLD` 复位（与空闲/负载无关，已由 idle 对照实测证实）。
- **尝试过的替代路径（均失败）**：
  - `qcom-wdt.ko` 用 `watchdog@17c10000`（SM8250 惯例）→ **synchronous external abort**（地址不存在）。
  - 改用 `watchdog@17410000`（SM8450 timer@17420000 偏移 0x10000 规律）→ **同样 external abort**。
  - `/dev/mem` 直读寄存器被 `CONFIG_STRICT_DEVMEM` 拦截。
- **影响**：Steam 的 pressure-vessel 容器（提供 libpng12 等老库）在 FEX 下初始化 >3 分钟，加上启动开销必然撞上 4.8 分钟墙。

## 四十五、Steam 启动链最新战果（17:00-18:00）
- **USB-NCM 存储路径打通**（不再依赖 WiFi 热点）：`usb0=192.168.42.2` → `nbd-client 192.168.42.1` → `mount_rc=0` → `STORE_OK 2556M`。
- **`setup.sh` 跑到 100%**（`/dev/fd` 补齐后）——此前长期卡 4% 的问题彻底解决。
- 62 秒即到 `ReexecSteamLinux: re-launching steam in SteamRT runtime`（容器/verify 均已在 PC 侧预热）。
- 去掉哨兵走 steamrt64：`srt-client-container` + `pressure-vessel` 起来，但 webhelper 在 4.8 分钟内未完成。
- 直接跑 `steamrt64/steam`（跳过容器）：62s 就报 `dlmopen steamui.so failed: libgtk-x11-2.0.so.0`；
  加 `LD_LIBRARY_PATH`（steamrt3 平台库 + scout 旧库）后 → 改为缺 **`libpng12.so.0`**（老库链，逐个补不现实）。
- **结论**：容器路径是正解，但需要突破 4.8 分钟复位墙。

## 四十六、方案 D 实测：SMCCC 喂 Gunyah 看门狗 —— **PING 成功但复位墙仍在**（2026-12-12 18:20-19:00）
- **反汇编 Android `gh_virt_wdt.ko` 核实调用号（完全匹配主线规格）**：
  ```
  gh_reset_wdt:    w0=0x86000007 (PING)  x1=0            → smc #0
  gh_enable_wdt:   w0=0x86000005         w1=0x3          → smc #0
  gh_disable_wdt:  w0=0x86000005         w1=0x2          → smc #0
  gh_set_wdt_bark: w0=0x86000008         w1=arg w2=0xffff → smc #0
  ```
  通道确认为 **`smc #0`**（非 hvc）。vermagic 匹配 `6.14.0 SMP preempt mod_unload aarch64`。
- **自编树外模块 `gh_wdt_pet.ko`（~90 行，48K）**：`insmod` 成功，实测
  ```
  gh_wdt_pet: STATUS rc=0 a1=0 a2=33494
  gh_wdt_pet: initial PING rc=0
  gh_wdt_pet: petting every 10000 ms
  ```
  **PING 返回 0（成功）**，但设备仍在 **~291s** 复位（心跳日志最后一条 `up=291.07s`）。
- **再测禁用**：`insmod gh_wdt_pet.ko disable_wdt=1` → `STATUS rc=0`、**`DISABLE rc=1`（被拒绝）**。
- **结论**：290s 复位**不是可通过 SMCCC 喂/关的 Gunyah WDT**。结合 Android 侧还有 `qcom_soc_wdt.ko`（无直接 SMC，经 `qcom_scm` API 走 `ARM_SMCCC_OWNER_SIP`），
  更可能是 **Gunyah 对 primary VM 的存活/启动完成策略（RM 协议 `gh_rm`）**，需要整套 Gunyah RM 消息队列栈，非 60 行模块可解。
- **实测提速**：去掉大核限频后，USB-NCM 挂载 105s、Steam 启动 106s，**`starting SteamRT3` 后仍在 ~290-330s 复位**；容器初始化需 ~160-200s，仍然赶不上。
- **断点**：设备在 Android；rootfs 已含 `gh_wdt_pet.ko`（`/root/` 与 `.../watchdog/`），`store-up.sh` 头部已 insmod；仓库 HEAD 见下。

## 三十九、X11 鉴权彻底打通（WLR_XWAYLAND=-ac + chmod 666 socket）✅（2026-12-11 22:2x）
- 实施：`/usr/local/bin/xwayland-ac`（`exec /usr/bin/Xwayland -ac "$@"`）+ 包装脚本内 `chmod 666 /tmp/.X11-unix/X*` + `xhost +`；启动 `WLR_XWAYLAND=/usr/local/bin/xwayland-ac WLR_RENDERER=pixman ...`。
- **验证全绿**：
  - `ps` 见 **`/usr/bin/Xwayland -ac :2 ...`** ✅（证明 `WLR_XWAYLAND` 生效、`XWAYLAND_EXTRA_ARGS` 确实无效）
  - socket `srw-rw-rw-`（X1/X2 均 666）✅
  - `xhost` → **`access control disabled, clients can connect from any host`** ✅
  - **日志不再出现 `Authorization required` / `XOpenDisplay failed`** ✅ —— Steam 顺利走到 `Using update UI: xwin` → `Create window` → `Show window` → `Extracting package...`
- 结论：**X11 这一层彻底通关**（两处更正是对的）。Steam 已用 xwin 更新 UI 建窗成功（`Create window` 全文无错）。
- 新状态：卡在 **`Extracting package...` + `Show window` 阶段**（FEX 下解包 64 位客户端 tar 慢/CPU 累计 ~10s），随后设备重启回 Android（该 boot 非 GMU OOB）。Steam 3006M、`ubuntu12_64/steamwebhelper` 在。
- 下轮：① 给解包留足时间（`Extracting package` 到 `steamwebhelper` 起窗可能数分钟，别误判）；② 若反复在解包后重启，按既定「锁 GPU 最低频 vs GMU」排查（但当前 `renderD128=600` 已封 Adreno，重启更像 CPU/内存压力或偶发）；③ 出窗后若白屏优先试 `dbus-run-session --`。

## 四十、零重启取证：重启前心跳缺失 + package 残留 50 个待解包（2026-12-11 22:3x）
- **Android 复位码**：`pdreason=0x2`（PS_HOLD，SoC 主动复位）、`pureason=0x80001`、`bootreason=bootloader`；电池 **100% / 4.438V / 33.9°C** → 排除过热与低电。与之前每次一致。
- **`diag-mon.log` 只有 21:35/21:36 两行**（`steam_dir=3.0G mem≈10.1G`），22:20 那轮的 5s 心跳**完全没落盘** → 说明心跳进程在 22:20 启动后即未生效（`setsid` 子进程随 cage 会话结束被杀或未起），**重启瞬间的温度/内存数据缺失**。这是取证盲点，下轮心跳要独立于 cage 并用 `nohup ... &` 双重脱离。
- **`Steam/package/` = 1015MB、50 个 `.zip.vz.*_<size>`**（`bins_*/runtime_*/webkit_*/steamui_*` 等），`steam_client_steamrt64` 清单 9.7K、`installed` 仍为 0 → **每次冷启都会重新重型解包**，这正是重启诱因；`check-requirements` 已是 `exit 0` 旁路、`ubuntu24/tmp` 已清。
- **PC 原生解包尝试失败**：chroot 内直接跑 `bin_steam.sh` **静默无输出即退出**（`rc=0`），`ps` 看不到 Steam 进程；`ubuntu24` 与 WSL 均**无 Xvfb**。推测：无可用 X（`DISPLAY` 缺失/连不上）时 `steam.sh` 走 console UI 分支后快速退出，未进入解包。
- 结论：**手机端「解包→出窗」仍是唯一路径，且它就是重启触发点**；PC 侧要解包得先给 chroot 一个可用 X（装 Xvfb 到 ubuntu24 或 WSL），成本不小。
- 下轮二选一：① 给 `ubuntu24` 装 Xvfb，PC 原生把 50 包解完（彻底绕开手机峰值），再手机零解包直冲登录窗；② 手机端解包但**心跳独立+限频+分次**，定位重启阈值。















