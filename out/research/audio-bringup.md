# SM8450/SM8475 主线音频 Bring-up 方案

- 目标平台：Xiaomi 12S Ultra（`thor`，SM8475，Gunyah vmid3 guest）、Xiaomi 12（`cupid`，SM8450）
- 内核：Linux 6.14.0（本地源码树 `/var/tmp/kbuild`）
- 用户态：`quic/fastrpc`，分支 `development`，commit `cee3789`（2026-12-03）
- 结论日期：2026-12-06

> 本文把“能编译、能加载、能启动 audio PD、能出声”分成四层。**先不要从 q6apm 开始查**：q6apm 只是 AudioReach 的 APM 客户端，它要等 `msm/adsp/audio_pd` 的 PDR 通知；audio PD 又由 FastRPC 的 static-PD 机制在用户态拉起。FastRPC 的设备节点/传输层不成立时，后面全是连锁超时。

---

## 0. 结论摘要（先看这 8 条）

1. **`quic/fastrpc` 可以交叉编译成 aarch64 glibc 程序**，但当前 `development` 的 `configure.ac` **没有 `--disable-yaml`**；`libyaml` 是硬依赖。`libbsd` 也是硬依赖，除非使用本地已有的 `strl_compat.c` 补丁（`/mnt/f/thor/work/third_party/fastrpc` 已这样做），或者自己交叉编译 libbsd。
2. 可配置项只有 `--with-config-base-dir=DIR`（默认 `/usr/share/qcom/`）。`DEFAULT_DSP_SEARCH_PATHS` 是 `src/Makefile.am` 里的编译期宏，**没有 configure 开关**；Linux 默认 `;/usr/lib/rfsa/adsp;/usr/lib/dsp;`，Android 默认 `;/vendor/lib/rfsa/adsp;/vendor/dsp;`。
3. 内核 6.14 的 `drivers/misc/fastrpc.c` **在代码层面完整实现** `FASTRPC_IOCTL_INIT_CREATE_STATIC`（ioctl 9）：分配 remote heap（`init.memlen`，audio PD 固定 3 MB）、可选 `qcom,vmids` 的 SCM 内存归属转移、向 ADSP 发送 `FASTRPC_RMID_INIT_CREATE_STATIC` 和 PD 名字（`audiopd`）。
4. 但本机已有实测（`out/experiments/btlog.txt:252-253`）显示：`qcom,fastrpc ... failed to create endpoint` → `probe with driver qcom,fastrpc failed with error -12`。这是 **rpmsg/glink 端点在 5 秒内没有收到 ADSP 的 open-ack**，发生在 ioctl 之前。因此“`/dev/fastrpc-adsp` 出现”本身不是想当然的，必须先解决 ADSP 侧 fastrpc glink 服务不应答的问题（见 §5、§6）。
5. 本机 `out/experiments/pdrlog.txt:264-266` 的 q6apm 日志是：
   - `0.774952` `Adding APR/GPR dev: gprsvc:service:2:1`
   - `5.857869` `qcom-apm gprsvc:service:2:1: CMD timeout for [1001021] opcode`
   这正好是 `q6apm` 在 `apm_probe()` 里一次性发送 `APM_CMD_GET_SPF_STATE` 后等 5 秒超时；6.14 不会重试（2026-11 上游补丁“q6apm: Wait for SPF to be ready before registering”才修）。即便 audio PD 已起，冷启动/ADSP 重启后的这个竞态也会造成同样日志。
6. SM8450 的声卡机器驱动不是单独的 `sm8450.c`，而是 **`sound/soc/qcom/sc8280xp.c`** 里的 `{.compatible = "qcom,sm8450-sndcard", "sm8450"}`；DAI 链路用 `q6apm` + `q6apm-dai` + `q6apm-lpass-dais` + `q6prm`，`q6afe/q6adm/q6asm` 是旧 AFE/ADM 路线，**不是 SM8450 AudioReach 卡所必需**（但 `SND_SOC_QDSP6` 会把它们一起选出来）。
7. topology 文件名规则是 `qcom/<card->driver_name>/<card->name>-tplg.bin`。SM8450 的 driver_name 是 `sm8450`；`card->name` 来自 DTS `sound { model = "..."; }`。linux-firmware 目前只有 `qcom/sm8450/SM8450-HDK-tplg.bin`，**没有 Xiaomi 12/12S Ultra 的公开 tplg**；linux-msm/audioreach-topology 也只有 `sm8450/SM8450-HDK.m4`。Xiaomi 的 TERTIARY_TDM + CS35L41 扬声器路线必须自己写 `.m4`（见 §3）。
8. 本机 `out/STATUS-2026-12-05.md` §5 已确认：手机 `/vendor/firmware_mnt/image/` 只有一套 `adsp.b00..b25 + adsp.mdt`，**没有独立的 `adspua`/audio PD 镜像**；audio PD 是运行期由用户态 `audioadsprpcd` 通过 FastRPC 在 `adsp.mdt` 内拉起。这与本文对 `fastrpc_init_create_static_process` 的分析一致。

---

## 1. `quic/fastrpc` 交叉编译（aarch64 Linux）

### 1.1 仓库与构建系统事实

本地仓库：`/home/builder/thor-mainline/fastrpc`（`git remote -v` = `https://github.com/quic/fastrpc.git`，分支 `development`）。

关键文件：

- `configure.ac`
  - `AC_INIT([fastrpc], [0.0.1])`
  - 非 Android 目标强制检查 `yaml-0.1`：
    ```m4
    PKG_CHECK_MODULES([YAML], [yaml-0.1], [],
      [AC_MSG_ERROR([libyaml (yaml-0.1) is required but not found.])])
    ```
  - 非 Android 目标强制检查 `libbsd-overlay`：
    ```m4
    PKG_CHECK_MODULES([BSD], [libbsd-overlay], [],
      [AC_MSG_ERROR([libbsd (libbsd-overlay) is required but not found.])])
    ```
  - `--with-config-base-dir=PATH` → `-DCONFIG_BASE_DIR="PATH"`，默认 `/usr/share/qcom/`。
  - **没有 `--disable-yaml`、`--without-yaml`、`--disable-bsd` 选项。** 在复制出的构建目录里实测 `./configure --host=aarch64-linux-gnu --disable-yaml` 仍然报 `libyaml (yaml-0.1) is required but not found.`，说明 `--disable-yaml` 不是被识别的开关（autoconf 只是忽略未知选项）。
- `src/Makefile.am`
  - `LIBDSPRPC_CFLAGS` 中硬编码：
    ```make
    if ANDROID_CC
    LIBDSPRPC_CFLAGS += -DDEFAULT_DSP_SEARCH_PATHS='";/vendor/lib/rfsa/adsp;/vendor/dsp;"'
    else
    LIBDSPRPC_CFLAGS += -DPARSE_YAML @YAML_CFLAGS@ @BSD_CFLAGS@ \
        -DDEFAULT_DSP_SEARCH_PATHS='";/usr/lib/rfsa/adsp;/usr/lib/dsp;"'
    endif
    ```
    因此 `DEFAULT_DSP_SEARCH_PATHS` **没有 configure 开关**，只能改 `src/Makefile.am`、在 make 命令行覆盖 `LIBDSPRPC_CFLAGS`，或通过 YAML 配置追加路径。
  - 库目标：`libadsprpc.la`、`libadsp_default_listener.la`、`libcdsprpc.la`、`libcdsp_default_listener.la`、`libsdsprpc.la`、`libsdsp_default_listener.la`。
  - 程序目标：`adsprpcd`、`cdsprpcd`、`sdsprpcd`、`gdsprpcd`（`sbin_PROGRAMS`）。
  - `libadsp_default_listener_la_LDFLAGS = libadsprpc.la -shared -module ...`，说明 listener 必须作为 `.so` 模块被 `adsprpcd` `dlopen()`，**不能做成纯静态 daemon**。
- `files/`
  - `adsprpcd.service`：`ExecStart=<sbindir>/adsprpcd`（root PD）
  - `adsprpcd_audiopd.service`：`ExecStart=<sbindir>/adsprpcd audiopd`（audio PD）
  - `60-fastrpc.rules`：`/dev/fastrpc-adsp` 设备节点 root:fastrpc 0640，并 `SYSTEMD_WANTS=adsprpcd.service adsprpcd_audiopd.service`
  - `fastrpc.conf`：这是 **sysusers.d 的组定义**（创建 `fastrpc` 组），不是 `/etc/fastrpc.conf` 的运行时配置文件。

### 1.2 libyaml / libbsd 的“缺省/禁用”办法

**结论：官方没有 disable 开关。**

- **libyaml**：非 Android 必须。可行的办法：
  1. 交叉编译 libyaml 到 sysroot（推荐）；
  2. 或者用 Android 目标 `--host=aarch64-linux-android`，`configure.ac` 会走 `compile_for_android=yes`，跳过 YAML 和 BSD；但生成的二进制链接 bionic（`/system/bin/linker64`），不能直接跑在 glibc rootfs 上；
  3. 或者自己改 `configure.ac`/`src/Makefile.am` 去掉 `PARSE_YAML` 和 `fastrpc_config_parser.c`，属于本地私有补丁，不推荐。
- **libbsd**：上游同样强制。只有两个函数实际需要：`strlcpy()`、`strlcat()`。本地 `/mnt/f/thor/work/third_party/fastrpc` 已经有一个**私有补丁**：
  - 新增 `src/strl_compat.c`、`inc/strl_compat.h`
  - `configure.ac` 删除 `PKG_CHECK_MODULES([BSD], ...)`
  - `src/Makefile.am` 删除 `@BSD_CFLAGS@`/`@BSD_LIBS@`，改为 `-include $(top_srcdir)/inc/strl_compat.h` 并编译 `strl_compat.c`
  这是当前本机实际在用的方式，构建出的 `libadsprpc.so` **只依赖 libyaml、libm、libc**（`readelf -d` 验证；没有 `libbsd.so`）。如果你不想维护这个补丁，就按 README 交叉编译 libmd + libbsd。
- **完全静态**：`configure.ac` 的 `LT_INIT(disable-static)` 默认只出 shared；`--enable-static --disable-shared` 实测只生成 `src/.libs/libadsprpc.a`、`libcdsprpc.a`、`libsdsprpc.a`，**不会生成 `libadsp_default_listener.so`**，而 `adsprpcd` 需要 `dlopen()` 它。因此：
  - 客户端可以链接 `libadsprpc.a`（可选）；
  - **部署 daemon 必须用 shared 库**。

### 1.3 已验证的 aarch64 构建方式

本机已有一次成功的 aarch64 构建（`/mnt/f/thor/work/third_party/fastrpc/config.status`）：

```text
--build=x86_64-linux-gnu
--host=aarch64-linux-gnu
--prefix=/home/builder/thor-mainline/sysroot/usr
--with-config-base-dir=/etc/qcom
PKG_CONFIG_PATH=/home/builder/thor-mainline/sysroot/usr/lib/pkgconfig
```

建议在可复现的 sysroot 中这样写（`SYSROOT` 换成你的 aarch64 sysroot）：

```bash
# 0) 工具链与 autotools
sudo apt install g++-aarch64-linux-gnu binutils-aarch64-linux-gnu \
                 autoconf automake libtool pkg-config make git

# 1) 交叉编译 libyaml（libyaml 是硬依赖）
git clone https://github.com/yaml/libyaml.git /tmp/libyaml
cd /tmp/libyaml
./bootstrap
./configure --host=aarch64-linux-gnu --prefix="$SYSROOT/usr"
make -j"$(nproc)"
make install

# 2) 如果你没有 strl_compat 补丁，再交叉编译 libmd + libbsd
#    （README 的顺序：libmd -> libbsd -> fastrpc）
#    git clone https://git.hadrons.org/git/libmd.git ...
#    git clone https://gitlab.freedesktop.org/libbsd/libbsd.git ...

# 3) 交叉编译 fastrpc
export SYSROOT=/opt/aarch64-sysroot
export PKG_CONFIG_PATH="$SYSROOT/usr/lib/pkgconfig"
export PKG_CONFIG_LIBDIR="$SYSROOT/usr/lib/pkgconfig"
export CC=aarch64-linux-gnu-gcc
export CXX=aarch64-linux-gnu-g++
export AS=aarch64-linux-gnu-as
export LD=aarch64-linux-gnu-ld
export RANLIB=aarch64-linux-gnu-ranlib
export STRIP=aarch64-linux-gnu-strip

cd /path/to/fastrpc
bash autogen.sh          # 本仓库 autogen.sh 可能没有可执行位；用 bash 调用
./configure \
  --build=x86_64-linux-gnu \
  --host=aarch64-linux-gnu \
  --prefix=/usr \
  --with-config-base-dir=/usr/share/qcom \
  --with-systemdsystemunitdir=/lib/systemd/system \
  --with-udevrulesdir=/lib/udev/rules.d \
  --with-sysusersdir=/usr/lib/sysusers.d
make -j"$(nproc)"
make install DESTDIR="$ROOTFS"
```

也可以用仓库自带脚本：

```bash
./gitcompile --host=aarch64-linux-gnu
```

但 `gitcompile` 只是 `autoreconf -is && ./configure "$@" && make`，上面的显式参数更可控。

> 注：`configure` 会先找 `aarch64-linux-gnu-pkg-config`；没有时用 `/usr/bin/pkg-config` + `PKG_CONFIG_PATH`。一定要把 `PKG_CONFIG_LIBDIR` 指到目标 sysroot，否则可能误用 host 的 `.pc`，链接出 x86_64 库。

### 1.4 产物与 install 路径（实测）

以 `--prefix=/usr`、默认 shared 构建为例，`make install DESTDIR=...` 会安装：

| 类别 | 文件 |
|---|---|
| 核心库 | `/usr/lib/libadsprpc.so.1.0.0`、`libadsprpc.so.1`、`libadsprpc.so`（SONAME `libadsprpc.so.1`） |
| listener 模块 | `/usr/lib/libadsp_default_listener.so.1.0.0`、`.so.1`、`.so`（SONAME `libadsp_default_listener.so.1`） |
| 其他 DSP | `libcdsprpc.so*`、`libcdsp_default_listener.so*`、`libsdsprpc.so*`、`libsdsp_default_listener.so*` |
| daemon | `/usr/sbin/adsprpcd`、`cdsprpcd`、`sdsprpcd`、`gdsprpcd` |
| systemd | `/lib/systemd/system/adsprpcd.service`、`adsprpcd_audiopd.service`、模板 `adsprpcd@.service`、`adsprpcd_audiopd@.service` 等 |
| udev | `/lib/udev/rules.d/60-fastrpc.rules` |
| sysusers | `/usr/lib/sysusers.d/fastrpc.conf` |
| 测试/诊断 | `/usr/bin/fastrpc_test`、`/usr/bin/fastrpc-healthcheck` |
| 头文件 | `/usr/include/fastrpc/*.h` |

本机 `out/audio-root` 就是按类似方式 staging 的，包含：

```text
out/audio-root/usr/bin/adsprpcd
out/audio-root/usr/bin/fastrpc-healthcheck
out/audio-root/usr/lib/libadsprpc.so.1.0.0
out/audio-root/usr/lib/libadsp_default_listener.so.1.0.0
out/audio-root/usr/lib/libyaml-0.so.2.0.11
out/audio-root/lib/thor-audio/fastrpc.ko
```

它的实际依赖（`readelf -d`）：

- `libadsprpc.so.1.0.0`：`NEEDED libm.so.6`、`libyaml-0.so.2`、`libc.so.6`、`ld-linux-aarch64.so.1`（因为本地用了 strl_compat，**没有 libbsd**）
- `libadsp_default_listener.so.1.0.0`：`NEEDED libadsprpc.so.1`、`libc.so.6`
- `adsprpcd`：`NEEDED libc.so.6`（只负责 dlopen listener）

### 1.5 运行时配置：没有 `/etc/fastrpc.conf`

当前仓库的运行时配置不是 `/etc/fastrpc.conf`，而是 **YAML 目录**：

- 目录：`$CONFIG_BASE_DIR/conf.d/`，默认 `/usr/share/qcom/conf.d/`
- 机器名：必须精确匹配 `/sys/firmware/devicetree/base/model`（例如 `Xiaomi 12S Ultra`、`Xiaomi 12`）
- 示例：

```yaml
machines:
  Xiaomi 12S Ultra:
    DSP_LIBRARY_PATH: sm8450/thor/dsp
```

`DSP_LIBRARY_PATH` 是相对 `CONFIG_BASE_DIR` 的路径；代码会先试 `<dir>/adsp/<文件名>`，再试 `<dir>/<文件名>`，最后再落到 `DEFAULT_DSP_SEARCH_PATHS`（`/usr/lib/rfsa/adsp;/usr/lib/dsp`）。因此：

- 最省事：把vendor `dsp/adsp/*` 全部放到 `/usr/lib/rfsa/adsp/`；本机 `out/audio-root` 就是这么做。
- 更规范：放 `/usr/share/qcom/sm8450/thor/dsp/adsp/`，并写上面的 YAML。
- 也可临时用环境变量：`ADSP_LIBRARY_PATH=/usr/lib/rfsa/adsp`（用户态库会把它排在 YAML 路径之前）。

> `files/fastrpc.conf` 只是 sysusers 的组定义；真正的 daemon 配置由 YAML + 环境变量完成。

---

## 2. `adsprpcd audiopd adsp` 到底怎么触发 audio PD

### 2.1 用户态调用链（本地源码核实）

`src/dsprpcd.c`：

1. `main()` 解析参数；`adsprpcd audiopd adsp` 时 `argc=3`。
2. `dlopen("libadsp_default_listener.so.1")`（失败回退 `.so`），`dlsym("adsp_default_listener_start")`。
3. 把原始 `argc/argv` 传给 `adsp_default_listener_start()`。

`src/adsp_default_listener.c`：

1. `#define CREATE_STATICPD "createstaticpd:"`、`#define ROOTPD_NAME "rootpd"`。
2. 两参数时 `argv[2]="adsp"` → `get_domain_from_name()` → `domain_id=0`，`build_domain_uri_suffix()` → `&_dom=adsp`（`FASTRPC_DOMAIN_URI` = `&_dom=`）。
3. 拼出 URI：`ITRANSPORT_PREFIX "createstaticpd:audiopd" "&_dom=adsp"`（`ITRANSPORT_PREFIX` = `"'":;./\\"`）。
4. `remote_handle64_open(name, &fd)`（`src/fastrpc_apps_user.c:1848` 起识别 `createstaticpd:` 前缀；`audiopd` → `AUDIOPD_HANDLE`、`AUDIO_STATICPD`）。
5. 进入 `domain_init()`：`pd_type == AUDIO_STATICPD` 时：
   ```c
   file = rpcmem_alloc_internal(0, RPCMEM_HEAP_DEFAULT, strlen("audiopd")+1);
   strlcpy(file, "audiopd", ...);
   filelen = strlen("audiopd") + 1;
   memlen = 3 * 1024 * 1024;       // 仅 Audio PD 有 3MB remote heap
   ioctl_init(dev, FASTRPC_INIT_CREATE_STATIC, 0, file, filelen,
              -1, 0, memlen, 0, 0);
   ```
   见 `src/fastrpc_apps_user.c:4261-4278`、`src/fastrpc_ioctl.c:19-29`。
6. 内核 ioctl 成功后，继续 `adsp_default_listener1_open/register()`，把 daemon 注册成 audio PD 的默认 listener，之后轮询 DSP 事件（apps_std/apps_mem/adspmsgd）。

**关键点**：`adsprpcd` 自己不做任何 DSP 侧协议；它只是 `libadsprpc` 的薄壳。audio PD 的创建完全在 `libadsprpc` + 内核 `fastrpc` 驱动 + ADSP 固件里完成。

### 2.2 内核侧：6.14 `drivers/misc/fastrpc.c` 完整支持 static PD

UAPI（`include/uapi/misc/fastrpc.h`）：

```c
#define FASTRPC_IOCTL_INIT_CREATE_STATIC _IOWR('R', 9, struct fastrpc_init_create_static)

struct fastrpc_init_create_static {
    __u32 namelen;  /* length of pd process name */
    __u32 memlen;
    __u64 name;     /* pd process name */
};
```

内核实现（`drivers/misc/fastrpc.c:1237` `fastrpc_init_create_static_process()`）：

1. `copy_from_user()` 得到 `namelen/memlen/name`，把 `name`（如 `audiopd`）复制到内核缓冲。
2. 若 `fl->cctx->remote_heap` 为空：
   - `fastrpc_remote_heap_alloc(fl, dev, init.memlen, ...)` → `dma_alloc_coherent()`，约 3 MB；
   - 若 DT 有 `qcom,vmids`：`qcom_scm_assign_mem(remote_heap->phys, size, BIT(QCOM_SCM_VMID_HLOS), vmperms, vmcount)`，把内存归属转给 `QCOM_SCM_VMID_LPASS` + `QCOM_SCM_VMID_ADSP_HEAP`；同时 `inbuf.pageslen = 1`，把这块 heap 的物理地址页表传给 DSP。
   - 若没有 `qcom,vmids`：`pageslen = 0`，DSP 收不到 remote heap 页表，audio PD 的 dynamic loading/remote heap 不完整（audio PD 可能“起来”，但后续 `apps_mem`/动态加载会失败）。
3. `args[0]` = `inbuf{client_id, namelen, pageslen}`，`args[1]` = `name`（`audiopd`），`args[2]` = `pages[1]`（heap 物理地址/大小）。
4. `sc = FASTRPC_SCALARS(FASTRPC_RMID_INIT_CREATE_STATIC, 3, 0)`，`fastrpc_internal_invoke(fl, true, FASTRPC_INIT_HANDLE, sc, args)`，通过 glink 把 `FASTRPC_RMID_INIT_CREATE_STATIC` 发给 ADSP 的 FastRPC DSP 驱动；ADSP 在 `adsp.mdt` 内部创建名为 `audiopd` 的静态 PD。
5. 成功返回后，`fl->pd = USER_PD`，后续 listener 的 `adsp_default_listener1_register` 在该 PD 内运行。

对应 2022 年上游 audiopd 补丁系列：`misc: fastrpc: Add support for audiopd`（见文末来源）。

### 2.3 内核配置与 DT 属性（最低要求）

#### 必选 kernel config

| 配置 | 6.14 本机值 | 作用 |
|---|---|---|
| `CONFIG_QCOM_FASTRPC` | `m` | FastRPC 驱动本体（`/dev/fastrpc-*`、static PD ioctl） |
| `CONFIG_QCOM_SCM` | `y` | `qcom_scm_assign_mem()`，audio PD heap 的 VMID 归属 |
| `CONFIG_RPMSG` | `y` | rpmsg 核心 |
| `CONFIG_RPMSG_QCOM_GLINK_SMEM` | `y` | GLINK SMEM 传输（`fastrpcglink-apps-dsp` 通道） |
| `CONFIG_QCOM_Q6V5_PAS` | `y` | ADSP remoteproc/PAS 加载 `adsp.mdt` |
| `CONFIG_QCOM_SMEM` / `CONFIG_QCOM_SMEM_STATE` | `y` | SMEM/状态 |
| `CONFIG_QCOM_PD_MAPPER` | `m` | `msm/adsp/audio_pd` ↔ `avs/audio` 的 PDR 映射；必须早于 ADSP 启动加载 |
| `CONFIG_QRTR` / `CONFIG_QRTR_SMD` | `y` | QMI/QRTR，pd-mapper 与 servreg 的传输 |
| `CONFIG_QCOM_APR` | `m` | GPR/APR 总线，`qcom,gpr` 和 q6apm/q6prm 的父总线 |
| `CONFIG_DMABUF_HEAPS` + `CONFIG_DMABUF_HEAPS_SYSTEM` | 本机未开 | 用户态 `libadsprpc` 的 `/dev/dma_heap/system` 分配；不开也有 `FASTRPC_IOCTL_ALLOC_DMA_BUFF` 回退，但建议开 |
| `CONFIG_DEBUG_FS` | `y` | dynamic debug / remoteproc debugfs（fastrpc 本身无 debugfs） |

> 本机 `.config` 里 `CONFIG_DMABUF_HEAPS is not set`，所以 `out/audio-root` 的 `/dev/dma_heap/system` 不存在；`libadsprpc` 会走 `FASTRPC_IOCTL_ALLOC_DMA_BUFF` 回退（`src/rpcmem_linux.c` 的 `if (dmafd != -1) ... else ioctl(rpcfd, FASTRPC_IOCTL_ALLOC_DMA_BUFF)`）。做最小里程碑时建议开启 heaps，减少变量。

#### DTS：`fastrpc` 节点

SM8450 `sm8450.dtsi` 已有完整的 `remoteproc_adsp` → `glink-edge` → `fastrpc` 节点（`arch/arm64/boot/dts/qcom/sm8450.dtsi:2713-2787`）：

```dts
remoteproc_adsp: remoteproc@3000000 {
    compatible = "qcom,sm8450-adsp-pas";
    ...
    status = "disabled";
    remoteproc_adsp_glink: glink-edge {
        interrupts-extended = <&ipcc IPCC_CLIENT_LPASS
                                     IPCC_MPROC_SIGNAL_GLINK_QMP
                                     IRQ_TYPE_EDGE_RISING>;
        mboxes = <&ipcc IPCC_CLIENT_LPASS
                        IPCC_MPROC_SIGNAL_GLINK_QMP>;
        label = "lpass";
        qcom,remote-pid = <2>;

        gpr {
            compatible = "qcom,gpr";
            qcom,glink-channels = "adsp_apps";
            qcom,domain = <GPR_DOMAIN_ID_ADSP>;
            qcom,intents = <512 20>;
            q6apm: service@1 { ... };
            q6prm: service@2 { ... };
        };

        fastrpc {
            compatible = "qcom,fastrpc";
            qcom,glink-channels = "fastrpcglink-apps-dsp";
            label = "adsp";
            qcom,non-secure-domain;
            #address-cells = <1>;
            #size-cells = <0>;

            compute-cb@3 {
                compatible = "qcom,fastrpc-compute-cb";
                reg = <3>;
                iommus = <&apps_smmu 0x1803 0x0>;
            };
            compute-cb@4 { reg = <4>; iommus = <&apps_smmu 0x1804 0x0>; };
            compute-cb@5 { reg = <5>; iommus = <&apps_smmu 0x1805 0x0>; };
        };
    };
};
```

必须保证：

- `remoteproc_adsp.status = "okay"`，并且 `firmware-name` 指向真实 ADSP 固件（Thor 交付 DTS 用 `qcom/sm8450/adsp.mdt`；Cupid ref 用 `qcom/sm8450/cupid/adsp.mbn`，两种都可以，取决于你把哪些文件放进 `/lib/firmware`）。
- `fastrpc` 节点必须在 `remoteproc_adsp` 的 `glink-edge` 下；`label="adsp"`；`qcom,non-secure-domain` 才会创建 `/dev/fastrpc-adsp`（非 secure；若省略只会有 `/dev/fastrpc-adsp-secure`）。
- `compute-cb@3/4/5` 的 `reg` 和 `iommus` 必须与 ADSP SMMU 流 ID 匹配；不要照抄 CDSP 的 `0x216x`。
- **audio PD 还需要 `qcom,vmids`**：

```dts
#include <dt-bindings/firmware/qcom,scm.h>

/* 给 fastrpc 节点加 label 后在板级 DTS 覆盖，例如： */
&fastrpc_adsp {
    qcom,vmids = <QCOM_SCM_VMID_LPASS
                  QCOM_SCM_VMID_ADSP_HEAP>;
    /* 可选：给 3MB remote heap 预留 CMA，6.14 用 dma_alloc_coherent；
       加 memory-region 可避免与系统 CMA 争抢。 */
    memory-region = <&adsp_rpc_remote_heap_mem>;
};
```

`QCOM_SCM_VMID_LPASS = 0x16`、`QCOM_SCM_VMID_ADSP_HEAP = 0x25`（`include/dt-bindings/firmware/qcom,scm.h`）。这是 2022 audiopd 补丁系列和后续 SM8350/SC7280/SM8450 类 DTS 的通用做法。没有 `qcom,vmids` 时，`fastrpc_init_create_static_process()` 的 `pageslen=0`，audio PD 的 remote heap 不会交给 DSP。

`memory-region` 的 6.14 语义：`fastrpc_rpmsg_probe()` 里 `of_reserved_mem_device_init_by_idx()` 会绑定 reserved memory；`dma_alloc_coherent()` 会从该 pool 分配。可以这样写（地址必须按你的 `/proc/iomem` 验证，不能和 `adsp_mem` 等重叠）：

```dts
reserved-memory {
    adsp_rpc_remote_heap_mem: adsp-rpc-remote-heap {
        compatible = "shared-dma-pool";
        size = <0x0 0x800000>;
        alignment = <0x0 0x400000>;
        alloc-ranges = <0x0 0x80000000 0x0 0x40000000>;
        no-map;
    };
};
```

> 如果只想先验证 audio PD，不想动 reserved-memory，可以只加 `qcom,vmids`，让 `dma_alloc_coherent()` 用系统 CMA（本机 `CONFIG_CMA_SIZE_MBYTES=32`）。如果出现 `Failed to assign memory ...` 或 `dma_alloc_coherent` 失败，再加 8 MB reserved pool。

#### DTS：q6apm / q6prm 的服务节点

`q6apm` 和 `q6prm` 都带：

```dts
qcom,protection-domain = "avs/audio", "msm/adsp/audio_pd";
```

`drivers/soc/qcom/apr.c` 的 `of_register_apr_devices(dev, NULL)` 明确只注册**没有** `qcom,protection-domain` 的服务；带 PD 的服务要等 PDR 通知（`avs/audio` 服务 UP）后才注册。因此：

- **audio PD 没起来 → q6apm 设备根本不会出现**（这是正常的上游行为，不是 bug）。
- 本机为了调试曾在 `patches/apr.c` 里加“PD 未 UP 也继续”的旁路，才让 q6apm 出现并打印 `CMD timeout`；这只是诊断手段，**不要作为最终方案**，否则会把“audio PD 未起”伪装成“APM 不应答”。
- `qcom_pd_mapper` 对 `qcom,sm8450` 使用 `sm8350_domains`，其中包含 `adsp_audio_pd`（`msm/adsp/audio_pd` + `avs/audio`）和 `adsp_root_pd` 等（`drivers/soc/qcom/qcom_pd_mapper.c:499-508,561`）。`CONFIG_QCOM_PD_MAPPER=m` 时务必在 ADSP 启动前 `modprobe qcom_pd_mapper`（或改 `=y`），否则 ADSP 的 servreg 请求无人应答，PDR 永远不会报 audio_pd UP。

### 2.4 传输层前置：`/dev/fastrpc-adsp` 不是“配置了 DT 就一定有”

本机 `out/experiments/btlog.txt:252-253`（ADSP 已经 up 10 秒后手动 `insmod fastrpc.ko` 仍出现）：

```text
qcom,fastrpc 3000000.remoteproc:glink-edge.fastrpcglink-apps-dsp.-1.-1: failed to create endpoint
qcom,fastrpc 3000000.remoteproc:glink-edge.fastrpcglink-apps-dsp.-1.-1: probe with driver qcom,fastrpc failed with error -12
```

原因链：

1. `rpmsg_core.c:551-557` 在调用 `rpdrv->probe()` 之前先 `rpmsg_create_ept()`；失败就返回 `-ENOMEM`（`-12`），**fastrpc 的 probe 根本没执行到**。
2. `qcom_glink_native.c:1288-1317` 的 `qcom_glink_create_remote()`：
   - 先 `qcom_glink_send_open_ack()`；
   - 再 `qcom_glink_send_open_req()`；
   - 然后 `wait_for_completion_timeout(&channel->open_ack, 5 * HZ)`；
   - 超时返回 `-ETIMEDOUT`，上层 `rpmsg_core` 统一显示 `failed to create endpoint` / `-12`。
3. 也就是说：**GLINK 通道已经存在，但 ADSP 侧没有在 5 秒内对 open 请求回 ACK**。这不是 `qcom,vmids`、`memory-region` 能修的，也不是 `adsprpcd` 用户态能修的；必须先让 ADSP 的 FastRPC glink 服务运行/应答。

需要排查的方向（按可能性排序）：

- **时序**：本机 `remoteproc_adsp` 在 0.56 s 就 power up、0.76 s “now up”，而 ADSP 内部服务可能还没初始化完。虽然 5 秒超时通常够，但如果 ADSP 启动异常快/服务初始化晚，仍会失败。先把 fastrpc 做成 `=m`，在 `remoteproc state=running` 后再等 1–2 秒 `insmod`，重试几次；不要用 `=y` 让它在 0.7 s 就 probe（本机已有失败实证）。
- **ADSP 固件变体**：确认 `adsp.mdt`/`adsp.b*` 来自这台手机当前 Android 版本，且与 `adsp` PAS 的 `pas_id`/签名匹配。Android dmesg 里 `fastrpc_rpmsg_probe: opened rpmsg channel for lpass` 出现在 ADSP up 后约 12 ms（`out/experiments/android-dmesg.txt:6943`），说明 Android 侧同一固件是能打开 fastrpc 通道的；如果主线始终不行，优先对比 Android 与主线的 glink/ADSP 启动顺序。
- **Gunyah 暴露的通道**：本机是 Gunyah vmid3 guest。PMIC_RTR_ADSP_APPS 能通（battmgr 有 ACK），不代表 `fastrpcglink-apps-dsp` 通道被暴露/允许。检查 `/sys/bus/rpmsg/devices`、`dmesg | grep -i glink`、`/sys/kernel/debug/remoteproc/remoteproc0/state`；如果 ADSP 侧根本不发 `GLINK_CMD_OPEN`，`qcom_glink_rx_open` 不会创建 fastrpc rpmsg 设备，也就没有可 probe 的 channel。
- **ADSP 服务未初始化**：如果 ADSP 只完成了 PAS 启动，但 `servreg`、`fastrpc`、`APM` 这些高层服务都没起来，则 fastrpc endpoint、q6apm、PDR 会一起失败。本机 `out/experiments/pdrlog.txt` 里完全没有 `audio_pd` PDR 打印，符合这一判断。下一步不是继续改 fastrpc，而是查 ADSP 固件/启动日志（Android 侧 `audioadsprpcd` 启动时序）。

> 结论：**“主线 fastrpc 驱动是否支持 static-PD” 的答案是代码层面支持；但本机当前卡在更前面的 rpmsg endpoint 创建，`/dev/fastrpc-adsp` 尚未出现。报告第 5 节的里程碑必须先过这一关。**

---

## 3. 其他主线设备上 SM8450/SM8475/SM8550 音频是怎么跑通的

### 3.1 SM8450 HDK：上游的“参考实现”

- 机器驱动：`sound/soc/qcom/sc8280xp.c` 的 `snd_sc8280xp_dt_match[]` 中有：
  ```c
  {.compatible = "qcom,sm8450-sndcard", "sm8450"},
  ```
  这是 2023-12 commit `fdcaecfc71e2` “ASoC: qcom: sc8280xp: Add support for SM8450 and SM8550” 加入的。SM8450 没有独立 `sm8450.c`；`sm8250.c` 只匹配 `qcom,sm8250-sndcard`，不要拿它当 SM8450 模板。
- DTS：`arch/arm64/boot/dts/qcom/sm8450-hdk.dts` 的 `&sound`：
  ```dts
  &sound {
      compatible = "qcom,sm8450-sndcard";
      model = "SM8450-HDK";
      ...
      wcd-playback-dai-link {
          link-name = "WCD Playback";
          cpu { sound-dai = <&q6apmbedai RX_CODEC_DMA_RX_0>; };
          codec { sound-dai = <&wcd938x 0>, <&swr1 0>, <&rxmacro 0>; };
          platform { sound-dai = <&q6apm>; };
      };
      ...
  };
  ```
  `sm8450.dtsi` 末尾有空的 `sound: sound { };` 占位，板级 DTS 填 `&sound`。
- topology：`sound/soc/qcom/qdsp6/topology.c:1287-1317`：
  ```c
  char *tplg_fw_name = kasprintf(GFP_KERNEL, "qcom/%s/%s-tplg.bin",
                                 card->driver_name, card->name);
  request_firmware(&fw, tplg_fw_name, dev);
  ```
  `card->driver_name` 来自 machine match data = `sm8450`；`card->name` 来自 DTS `model`。HDK 的 `model = "SM8450-HDK"` → `qcom/sm8450/SM8450-HDK-tplg.bin`。
- linux-firmware 当前 `qcom/sm8450/` 目录只有：
  - `SM8450-HDK-tplg.bin`
  - `a730_zap.mbn`
  没有 Xiaomi 的 tplg。

### 3.2 SM8550/SM8650/SM8750 的同类路线

- `linux-msm/audioreach-topology` 的 `CMakeLists.txt` 里有：
  - `sm8450/SM8450-HDK` → `qcom/sm8450/SM8450-HDK-tplg.bin`
  - `sm8550/SM8550-HDK` → `qcom/sm8550/SM8550-HDK-tplg.bin`，并复用到 SM8650/SM8750 多个板子。
- 这些平台都走 `q6apm` + `q6prm` + `q6apm-dai` + `q6apm-lpass-dais`；`q6afe/q6adm/q6asm` 是旧 `q6dsp` 路线，不是 AudioReach 卡必需。
- Debian T14s（X1E/GLYMUR）文档给出的实际安装方法可作模板：
  ```bash
  sudo apt install cmake m4 alsa-utils
  git clone https://github.com/linux-msm/audioreach-topology
  m4 -I audioreach-topology audioreach-topology/glymur/MAHUA-LENOVO-ThinkPad-T14s-Gen7.m4 > t14s.conf
  alsatplg -c t14s.conf -o Lenovo-ThinkPad-T14s-Gen-7-tplg.bin
  sudo install -Dm644 Lenovo-ThinkPad-T14s-Gen-7-tplg.bin \
      /lib/firmware/updates/qcom/glymur/Lenovo-ThinkPad-T14s-Gen-7-tplg.bin
  ```
  说明：**topology 不是内核自带，必须按板子生成/放入 `/lib/firmware/qcom/<soc>/`。**

### 3.3 Xiaomi 12 / 12S Ultra 的公开状态

- Nura（原 postmarketOS）Xiaomi 12（cupid）wiki（2026-04-07 版本）明确将 **Audio 标为 Broken**。
- linux-msm 邮件列表 2024-08 Jens Reidel（就是 `ref/sm8475-xiaomi-diting.dts` 的作者）报告：
  ```text
  qcom-apm gprsvc:service:2:1: Direct firmware load for qcom/sm8450/Xiaomi 12-tplg.bin failed with error -2
  qcom-apm ... tplg firmware loading qcom/sm8450/Xiaomi 12-tplg.bin failed -2
  qcom-apm ... ASoC: error at snd_soc_component_probe on gprsvc:service:2:1: -2
  ```
  他确认 Xiaomi 这一代扬声器是 I2C 的 CS35L41/CS35L43/Awinic，不是 HDK 的 WSA SoundWire，因此 **HDK topology 不能直接复用**。Krzysztof 也回复“没有公开文档，我是拿现有代码当模板摸索的”。
- 结论：**公开资料中没有 Xiaomi 12/12S Ultra 可用的 AudioReach tplg**；你需要自己写 `sm8450/Xiaomi-12.m4`（或 `Xiaomi-12S-Ultra.m4`）。
- Mobian / Ubuntu Touch：截至 2026-12 也没有看到公开的 SM8450/SM8475 音频可用方案；如果它们的内核走 q6apm，同样需要板级 tplg（Android 的 ACDB/mixer XML 不能直接替代），可参考 postmarketOS 的上述结论。

### 3.4 本地 ref DTS 的音频资产

`ref/sm8450-xiaomi-cupid.dts`（1283 行）已经有完整的板级音频：

- `wcd938x: audio-codec`（`qcom,wcd9385-codec`，含 micbias、`qcom,rx-device=<&wcd_rx>`、`qcom,tx-device=<&wcd_tx>`、reset GPIO）
- `cs35l41_b: speaker-amp@40` / `cs35l41_t: speaker-amp@42`（I2C，`sound-name-prefix` = SpkrRight/SpkrLeft）
- `&sound`：
  ```dts
  compatible = "qcom,sm8450-sndcard";
  model = "Xiaomi-12";
  ...
  wcd-playback-dai-link  { cpu=<&q6apmbedai RX_CODEC_DMA_RX_0>; codec=<&wcd938x 0>,<&swr1 0>,<&rxmacro 0>; platform=<&q6apm>; };
  wcd-capture-dai-link   { cpu=<&q6apmbedai TX_CODEC_DMA_TX_3>; codec=<&wcd938x 1>,<&swr2 0>,<&txmacro 0>; platform=<&q6apm>; };
  speaker-playback-dai-link { link-name="Primary Spkr Playback"; cpu=<&q6apmbedai TERTIARY_TDM_RX_0>; codec=<&cs35l41_t 0>,<&cs35l41_b 0>; platform=<&q6apm>; };
  va-dai-link            { cpu=<&q6apmbedai TX_CODEC_DMA_TX_3>; codec=<&vamacro 0>; platform=<&q6apm>; };
  ```
- `&swr1`/`&swr2` 的 WCD9380 SoundWire 子节点、`&vamacro`/`&wsamacro`/`&wsa2macro` 状态。
- `&remoteproc_adsp { status="okay"; firmware-name="qcom/sm8450/cupid/adsp.mbn"; }` 等（`ref/sm8450-xiaomi-cupid.dts:842-855`）。

**这个 DTS 是 SM8450 cupid 的完整参考，不是 Thor 的。** 当前 `out/sm8475-xiaomi-thor.dts` 只有 ADSP/GPU/PMIC 等，音频段明确写着“已调研但未打通，默认全部 disabled”。所以 Thor 要做音频，第一步是把 cupid 的 `wcd938x/cs35l41/&sound/&swr1/&swr2/&vamacro` 等节点按 Thor 的 I2C/GPIO/TDM 引脚移植过来。

### 3.5 Xiaomi topology 的具体写法（最小方案）

在 `linux-msm/audioreach-topology/sm8450/` 下新增 `Xiaomi-12.m4`（或 `Xiaomi-12S-Ultra.m4`），以 `SM8450-HDK.m4` 为骨架，改动：

1. 保留 `STREAM_SG_PCM_ADD(... FRONTEND_DAI_MULTIMEDIA1/2 ...)` 和 `FRONTEND_DAI_MULTIMEDIA3/4` 的 capture 流。
2. 保留 `WSA_CODEC_DMA_RX_0` 那套 device subgraph 不是给 Xiaomi 用的，**改为 TERTIARY_TDM_RX_0**：
   - 可复制 `audioreach/subgraph-device-i2s-playback.m4` 为 `subgraph-device-tdm-playback.m4`；
   - 把 `AR_MODULE_I2S_RX` 的 `hw-if-type` 用 `LPAIF_INTF_TYPE_LPAIF`，`hw-if-idx` 用 `TERTIARY_TDM_RX_0`（56），`sd-line-idx` 用 `SD_LINE_IDX_I2S_SD0`；
   - `stream_name` 改成 `"Tertiary TDM0 Playback"`（必须与 `q6dsp-lpass-ports.c` 的 `Q6AFE_TDM_PB_DAI("Tertiary", 0, TERTIARY_TDM_RX_0)` 生成的 DAI 名称一致）；
   - 前端 mixer/route 写 `TERTIARY_TDM_RX_0 Audio Mixer`，路由到 `MultiMedia1/2`。
3. 增加 `TERTIARY_TDM_RX_0` 的 `STREAM_DEVICE_PLAYBACK_MIXER/ROUTE`。
4. 可选：WCD938x 的 `RX_CODEC_DMA_RX_0`、`TX_CODEC_DMA_TX_3`、VA `VA_CODEC_DMA_TX_0` 直接沿用 HDK 的 device subgraph。
5. 生成：
   ```bash
   m4 -I . sm8450/Xiaomi-12.m4 > Xiaomi-12.conf
   alsatplg -c Xiaomi-12.conf -o Xiaomi-12-tplg.bin
   install -Dm644 Xiaomi-12-tplg.bin /lib/firmware/qcom/sm8450/Xiaomi-12-tplg.bin
   ```
6. 在 `CMakeLists.txt` 的 `TPLGS` 中加：
   ```cmake
   "sm8450/Xiaomi-12\;Xiaomi-12\;qcom/sm8450\;"
   ```
7. 让 DTS `&sound { model = "Xiaomi-12"; }` 与文件名严格一致；如果改 `model`，tplg 文件名也要改。

**快速 smoke test（不解决扬声器）**：把 linux-firmware 的 `SM8450-HDK-tplg.bin` 临时复制成 `Xiaomi-12-tplg.bin`，并把 DTS `model` 临时改成 `SM8450-HDK`，可以先验证 WCD938x 耳机/录音路径和 q6apm 卡是否实例化；TERTIARY_TDM 扬声器链路仍然不会工作，因为 HDK topology 没有 TDM device subgraph。这个 hack 只用于定位“卡是否 probe”。

### 3.6 需要的内核模块/节点清单（SM8450 AudioReach 卡）

| 组件 | Kconfig | 作用 |
|---|---|---|
| q6apm | `CONFIG_SND_SOC_QDSP6_APM=m` | APM GPR 服务，`q6apm` DAI platform |
| q6apm-dai | `CONFIG_SND_SOC_QDSP6_APM_DAI=m` | FE PCM（MultiMedia1..） |
| q6apm-lpass-dais | `CONFIG_SND_SOC_QDSP6_APM_LPASS_DAI=m` | BE DAI（WCD RX/TX、TDM、VA…） |
| q6prm | `CONFIG_SND_SOC_QDSP6_PRM=m` | LPASS clock/resource 代理 |
| q6prm-clocks | `CONFIG_SND_SOC_QDSP6_PRM_LPASS_CLOCKS=m` | `q6prmcc` clock controller |
| q6core / q6dsp-common | `CONFIG_SND_SOC_QDSP6_CORE/COMMON=m` | GPR/APR 公共 |
| machine | `CONFIG_SND_SOC_SC8280XP=m` | `qcom,sm8450-sndcard` |
| qcom common/SDW | `CONFIG_SND_SOC_QCOM_COMMON=m`、`SND_SOC_QCOM_SDW=m`、`SOUNDWIRE_QCOM=m` | SoundWire/WCD |
| codecs | `SND_SOC_WCD938X=m`、`SND_SOC_WCD938X_SDW=m`、`SND_SOC_CS35L41=m`、`SND_SOC_CS35L41_I2C=m`、`SND_SOC_LPASS_RX_MACRO=m`、`SND_SOC_LPASS_TX_MACRO=m`、`SND_SOC_LPASS_VA_MACRO=m`、`SND_SOC_LPASS_WSA_MACRO=m` | codec/macro |

`q6afe`、`q6adm`、`q6asm`、`q6routing`：`SND_SOC_QDSP6` 会 select，但 SM8450 AudioReach 卡不需要单独配置；不要用它们去解释 q6apm 的失败。

---

## 4. Vendor 侧文件：Android 的 `audioadsprpcd`/`adsprpcd` 与目录布局

### 4.1 `audioadsprpcd` vs `adsprpcd`

- Android 的 `audioadsprpcd` 是 **audio PD daemon**：
  - 源码 `hardware/qcom/audio/adsprpcd/adsprpcd.c`；
  - `Android.bp` 生成 `audioadsprpcd`；
  - init rc：
    ```text
    service vendor.audioadsprpcd_audiopd /vendor/bin/audioadsprpcd audiopd
        class main
        user media
        group media
    ```
  - 它 `dlopen("libadsp_default_listener.so")` → `adsp_default_listener_start(argc, argv)`，成功后在 audio PD 上做 apps_std/apps_mem/adspmsgd 的反向 RPC。
- Android 的 `adsprpcd` 是 **root PD daemon**（`vendor.adsprpcd /vendor/bin/adsprpcd`），负责 root PD 的异常日志、远程文件系统等。
- 两者代码几乎相同，差别只在编译目标/服务名和启动参数；在 Linux 的 `quic/fastrpc` 里，**同一个 `adsprpcd` 二进制**可以：
  - `adsprpcd` → rootpd
  - `adsprpcd audiopd` → audio PD（默认 domain ADSP）
  - `adsprpcd audiopd adsp` → audio PD 显式指定 ADSP domain
- 本机 vendor 二进制确认：`vendor/bin/audioadsprpcd`、`vendor/bin/adsprpcd` 都存在，strings 都包含 `adsp_default_listener_start` / `libadsp_default_listener.so`，**没有额外的私有 PD 协议**。

### 4.2 `/vendor/dsp/adsp` 典型内容

本机从 Thor 手机拉取的 `vendor/dsp/adsp` 实际内容（`F:\thor\work\dts-mainline\vendor\dsp\adsp`，41 个文件）包括：

| 类型 | 典型文件名 |
|---|---|
| FastRPC shell | `fastrpc_shell_0`（aDSP 动态 user PD 的 shell） |
| 音频解码/编码模块 | `aac_dec_module.so.1`、`aac_enc_etsi_module.so.1`、`alac_dec_module.so.1`、`amrwbplus_dec_module.so.1`、`ape_dec_module.so.1`、`aptx_adaptive_enc_module.so.1`、`aptx_classic_enc_module.so.1`、`aptx_hd_enc_module.so.1`、`celt_enc_module.so.1`、`flac_dec_module.so.1`、`lc3_dec_module.so.1`、`lc3_enc_module.so.1`、`ldac_enc_module.so.1`、`sbc_dec_module.so.1`、`sbc_enc_module.so.1`、`vorbis_dec_module.so.1`、`wmapro_dec_module.so.1`、`wmastd_dec_module.so.1` |
| 语音/音效模块 | `ans_module.so.1`、`AudioSphereModule.so.1`、`CFCM.so.1`、`ffecns_module_fvxi.so.1`、`fluence_*.so.1`、`mm_fluence_sb_module_fvxi.so.1`、`sm_fluence_sb_module_fvxi.so.1`、`smecns_v2_module_fvxi.so.1`、`SAPlusCmnModule.so.1`、`sdd_module.so.1` |
| skel | `libstabilitydomain_skel.so`、`libsysmon_skel.so`、`libsysmondomain_skel.so`、`libsysmonquery_skel.so` |
| 清单 | `map_SHARED_LIBS_waipio.adsp.prodQ.txt` |

`/vendor/lib64` 里还有 HLOS 侧：
- `libadsprpc.so`、`libadsp_default_listener.so`
- `libcdsprpc.so`、`libcdsp_default_listener.so`
- `libsdsprpc.so`、`libsdsp_default_listener.so`
（本机 `vendor/lib64` 只有前两个，但完整 vendor 镜像通常有全套。）

### 4.3 `/vendor/firmware_mnt/image`（或 `firmware` 分区）

本机 `/vendor/firmware_mnt/image/` 只有一套 ADSP 拆分固件：

- `adsp.mdt`（5404 字节，ELF 头/段表）
- `adsp.b00` … `adsp.b25`（本机共 26 个文件，约 21.9 MB；其中 `adsp.b18` 约 11.4 MB，包含 `avs/audio`、`audio_pd`、`fastrpc` 等字符串）
- 没有 `adspua.mdt` / `adspua.b*` / 独立 audio PD 镜像

这与 `out/STATUS-2026-12-05.md` §5 的结论一致：**audio PD 不是独立固件文件，而是 `adsp.mdt` 内部由 FastRPC static PD 创建的**。因此必须解决 `adsprpcd audiopd adsp` 的 FastRPC 路径，不能指望“多加载一个 adspua 文件”。

### 4.4 Android 音频配置（mainline 不直接使用）

- `/vendor/etc/acdbdata/`：Android AudioReach/AGM 的 ACDB 校准数据库，例如本机 Cupid vendor mk 里的：
  - `vendor/etc/acdbdata/waipio_mtp/Forte_elus_acdb_cal.acdb`
  - `vendor/etc/acdbdata/waipio_mtp/Forte_elus_workspaceFileXml.qwsp`
  - 以及 `nn_ns_models/*.pmd`
- `/vendor/etc/audio/sku_cape/`：Android HAL 的 `audio_policy_configuration.xml`、`mixer_paths_waipio_mtp.xml`、`resourcemanager_waipio_mtp.xml`；这些是 Android PAL/AGM 的配置，**mainline q6apm 不读取**。
- `/vendor/etc/audioreach/`（或 `/vendor/etc/audio/` 下的 audioreach-conf）：AudioReach 组件的 `kvh2xml.h`/ACDB/board 配置；不同 Android 版本路径略有差异，但核心是 ACDB/XML，不是 mainline 的 `.tplg`。
- **mainline 的 AudioReach 只读 `qcom/<soc>/<card>-tplg.bin`**，不读 vendor 的 ACDB/mixer XML。因此不要一开始把 `/vendor/etc/acdbdata` 搬过去；先把 tplg 和 DSP 模块搞对。

### 4.5 从手机 vendor 分区到主线 rootfs 的映射

| 手机来源 | 主线目标 | 说明 |
|---|---|---|
| `/vendor/firmware_mnt/image/adsp.mdt` + `adsp.b00..b25` | `/lib/firmware/qcom/sm8450/`（Thor 也可用 `qcom/sm8475/thor/`） | `&remoteproc_adsp.firmware-name` 指向同一路径；本机交付 DTS 用 `qcom/sm8450/adsp.mdt` |
| `/vendor/dsp/adsp/*` | `/usr/lib/rfsa/adsp/` 或 `/usr/share/qcom/sm8450/<board>/dsp/adsp/` | `fastrpc` 默认搜索 `/usr/lib/rfsa/adsp`；后者需配 YAML `DSP_LIBRARY_PATH` |
| `/vendor/lib64/libadsprpc.so`、`libadsp_default_listener.so` | **不要直接用** | Android bionic 链接 `/system/bin/linker64`，glibc rootfs 不能运行；用 `quic/fastrpc` 自己编译 |
| `/vendor/bin/audioadsprpcd`、`adsprpcd` | 不需要 | 用 `quic/fastrpc` 的 `adsprpcd`（glibc） |
| `/vendor/etc/acdbdata/...` | `/usr/share/qcom/...`（仅当你以后接入 Android AudioReach 用户态） | mainline q6apm 暂时不需要 |
| `/vendor/etc/audio/sku_cape/*.xml` | 仅作 DAI/路由参考 | mainline 不解析 |
| `/vendor/firmware/cs35l41-dsp1-spk-*.wmfw` + `B-/T-cs35l41-dsp1-spk-*.bin` | `/lib/firmware/cirrus/` | CS35L41 主line 驱动按 `cirrus/cs35l41-dsp1-spk-prot.wmfw` + `.bin` 查找；vendor 的 `B-/T-` 前缀需要 remap/软链（见下） |
| `/vendor/firmware/B-handfree.txt`、`T-handset.txt` 等 | `/lib/firmware/cirrus/`（可选） | CS35L41 的 tuning/保护文件，视驱动版本 |
| `/vendor/etc/init/vendor.qti.adsprpc-guestos-service.rc`、`vendor.qti.cdsprpc-service.rc` | 仅参考 | Android init；Linux 用 systemd/udev 或手工命令 |

**CS35L41 固件细节**：mainline `sound/soc/codecs/cs35l41.c` 走 `wm_adsp` 的 `spk-prot`/`spk-cali` 路径，默认请求：

- `cirrus/cs35l41-dsp1-spk-prot.wmfw`
- `cirrus/cs35l41-dsp1-spk-prot.bin`
- （校准）`cirrus/cs35l41-dsp1-spk-cali.wmfw` / `.bin`

手机 vendor 里是 `cs35l41-dsp1-spk-prot.wmfw` + `B-cs35l41-dsp1-spk-prot.bin` / `T-cs35l41-dsp1-spk-prot.bin`。最简做法：

```bash
mkdir -p /lib/firmware/cirrus
cp cs35l41-dsp1-spk-prot.wmfw /lib/firmware/cirrus/
cp B-cs35l41-dsp1-spk-prot.bin /lib/firmware/cirrus/cs35l41-dsp1-spk-prot.bin
# 若需要校准：
cp cs35l41-dsp1-spk-cali.wmfw /lib/firmware/cirrus/
cp B-cs35l41-dsp1-spk-cali.bin /lib/firmware/cirrus/cs35l41-dsp1-spk-cali.bin
```

注意：mainline 6.14 的 CS35L41 没有 DT 属性给左右声道分别指定 `B-`/`T-` 固件；如果左右扬声器保护参数不同，可能需要后续内核补丁/`cirrus,subsystem-id` 机制，或先把两边都当同一只喇叭做功能验证（音量要低）。

### 4.6 公开的 SM8450 DSP 二进制

- `linux-msm/hexagon-dsp-binaries` 目前（2026-12）只有 sm8250、sm8750、glymur、qcs6490 等目录，**没有 sm8450 目录**。Debian 的 `hexagon-dsp-binaries` 包也没有 sm8450 子包，因此 SM8450 手机只能从自己的 vendor 分区提取。
- Debian 包的文件布局可作参考：`/usr/share/hexagon-dsp/<soc>/<vendor>/<board>/dsp/adsp/fastrpc_shell_0`，`fastrpc-shell` 与模块都在 `dsp/adsp/` 下；对应 YAML 在 `/usr/share/hexagon-dsp/conf.d/*.yaml`。这与 `quic/fastrpc` 的 YAML 搜索模型一致。

---

## 5. 最小可验证里程碑：`/dev/fastrpc-adsp` + `adsprpcd audiopd adsp`

### 5.1 前置：先确认 ADSP remoteproc 真的在跑

```bash
# 主机串口/ADB shell
for d in /sys/class/remoteproc/*; do
  echo "$d: $(cat $d/name) $(cat $d/state)"
done
# 期望看到 adsp running
dmesg | grep -iE 'remoteproc.*adsp|qcom_q6v5_pas.*adsp'
```

本机 pdrlog 实测 ADSP：
```text
[0.569891] remoteproc remoteproc0: adsp is available
[0.570020] remoteproc remoteproc0: powering up adsp
[0.570038] remoteproc remoteproc0: Booting fw image qcom/sm8450/adsp.mdt, size 5404
[0.761305] remoteproc remoteproc0: remote processor adsp is now up
```

### 5.2 内核 config 建议（按 bring-up 阶段）

**方案 A（推荐）：`QCOM_FASTRPC=m` + initramfs 延迟加载**

```text
CONFIG_QCOM_FASTRPC=m
CONFIG_QCOM_SCM=y
CONFIG_RPMSG=y
CONFIG_RPMSG_QCOM_GLINK_SMEM=y
CONFIG_QCOM_Q6V5_PAS=y
CONFIG_QCOM_SMEM=y
CONFIG_QCOM_SMEM_STATE=y
CONFIG_QCOM_PD_MAPPER=y          # 最小阶段最好内建，避免 module 加载时序
CONFIG_QRTR=y
CONFIG_QRTR_SMD=y
CONFIG_QCOM_APR=m                # q6apm/q6prm 父总线，音频阶段需要
CONFIG_DMABUF_HEAPS=y
CONFIG_DMABUF_HEAPS_SYSTEM=y
CONFIG_DEBUG_FS=y
```

理由：`fastrpc` 的 `rpmsg` probe 发生在 rpmsg channel 设备出现时；如果 `=y`，它会在启动早期（本机 0.7 s）就 probe，而 ADSP 的 fastrpc 服务可能还没准备好；如果 `=m`，可以等 `remoteproc state=running` 后再 `insmod`，把 probe 推迟到 ADSP 稳定之后。本机 `out/experiments/btlog.txt` 的 `-12` 失败在 16.09 s，说明即使晚加载也还需要排查 ADSP 侧服务；但 `=m` 至少消除“内核太早 probe”的变量。

**方案 B：`QCOM_FASTRPC=y`**

优点是 initramfs 不需要模块；缺点是不能控制 probe 时间。若坚持 `=y`，需要给 `fastrpc_rpmsg_probe()` 增加 `-EPROBE_DEFER`/重试逻辑（或者让 rpmsg core 在 endpoint 创建失败时 defer），否则本机早期 probe 失败后没有第二次机会。**第一阶段不建议。**

### 5.3 DTS 最小改动清单

1. `&remoteproc_adsp { status = "okay"; firmware-name = "qcom/sm8450/adsp.mdt"; };`
2. `&fastrpc_adsp { qcom,vmids = <QCOM_SCM_VMID_LPASS QCOM_SCM_VMID_ADSP_HEAP>; };`
   - 需要给 `sm8450.dtsi` 的 `fastrpc` 节点加 label，或用路径覆盖：
     ```dts
     &{/remoteproc@3000000/glink-edge/fastrpc} { ... };
     ```
3. 可选：`memory-region = <&adsp_rpc_remote_heap_mem>;` + 8 MB `shared-dma-pool`（见 §2.3）。
4. 确认 `fastrpc` 节点保留 `qcom,non-secure-domain`、`label="adsp"`、`qcom,glink-channels="fastrpcglink-apps-dsp"`、`compute-cb@3/4/5`。
5. 确认 `remoteproc_adsp` 的 `memory-region = <&adsp_mem>` 是 Thor 的 `0x9fd00000 + 0x3100000`，不是 SM8450 默认的 `0x85e00000`。

### 5.4 initramfs 需要什么

最小 rootfs（只到 fastrpc/adsprpcd）：

```text
/init
/lib/ld-linux-aarch64.so.1
/lib/libc.so.6
/lib/libm.so.6
/lib/libdl.so.2
/lib/libpthread.so.0
/lib/libgcc_s.so.1
/usr/lib/libadsprpc.so.1.0.0
/usr/lib/libadsprpc.so.1 -> libadsprpc.so.1.0.0
/usr/lib/libadsprpc.so   -> libadsprpc.so.1.0.0
/usr/lib/libadsp_default_listener.so.1.0.0
/usr/lib/libadsp_default_listener.so.1 -> ...
/usr/lib/libyaml-0.so.2.0.11
/usr/lib/libyaml-0.so.2 -> ...
/usr/sbin/adsprpcd
/lib/thor-audio/fastrpc.ko        # 仅当 CONFIG_QCOM_FASTRPC=m
```

- `/dev`：`devtmpfs` 挂载（或静态创建 `/dev/fastrpc-adsp`）；`/dev/dma_heap/system` 需 `CONFIG_DMABUF_HEAPS_SYSTEM=y`；没有 heaps 时 `libadsprpc` 会走 `FASTRPC_IOCTL_ALLOC_DMA_BUFF` 回退。
- `/etc/qcom/conf.d/*.yaml` 或 `/usr/lib/rfsa/adsp/`：放 vendor DSP 模块（`fastrpc_shell_0` 等）。最小 audio PD 创建本身不依赖 `fastrpc_shell_0`，但 `adsprpcd` 后续 `apps_std/apps_mem` 会用到；把 `vendor/dsp/adsp/*` 全放进去最稳。
- `/lib/firmware/qcom/sm8450/adsp.mdt` + `adsp.b00..b25`：ADSP 固件。
- `LD_LIBRARY_PATH=/usr/lib`（如果库不在默认路径）；`ldconfig` 或 `/etc/ld.so.conf.d/fastrpc.conf`。
- 用户/组：`fastrpc` 组；手动测试用 root 运行 `adsprpcd` 最简单。

### 5.5 逐步命令与预期日志

**Step 1：确认 ADSP 和 `/dev`**

```bash
cat /sys/class/remoteproc/remoteproc0/name   # adsp
cat /sys/class/remoteproc/remoteproc0/state  # running
ls -l /dev/fastrpc*
```

预期：至少出现
```text
/dev/fastrpc-adsp
```
若没有，先看 Step 2 的 dmesg。

**Step 2：加载 fastrpc（仅 =m）**

```bash
# 等 ADSP 稳定（建议 1–2 秒）
while [ "$(cat /sys/class/remoteproc/remoteproc0/state)" != "running" ]; do
    sleep 0.1
done
sleep 2
insmod /lib/thor-audio/fastrpc.ko
dmesg | tail -50
```

预期：
```text
qcom,fastrpc ...: no reserved DMA memory for FASTRPC   # 若未加 memory-region，信息性提示
# 或什么都不打印；关键是 /dev/fastrpc-adsp 出现
```
失败：
```text
qcom,fastrpc ...: failed to create endpoint
qcom,fastrpc ...: probe with driver qcom,fastrpc failed with error -12
```
→ 见 §6.2。

**Step 3：运行 audio PD daemon（前台）**

```bash
# 先起 root PD daemon（adspmsgd / 文件访问）
/usr/sbin/adsprpcd &

# 再起 audio PD daemon；先手动前台看日志
/usr/sbin/adsprpcd audiopd adsp
```

或者按 systemd 服务：
```bash
systemctl start adsprpcd.service
systemctl start adsprpcd_audiopd.service
journalctl -u adsprpcd -u adsprpcd_audiopd -f
```

预期（`VERIFY_EPRINTF` 会输出到 stderr/stdout）：
```text
ADSP daemon starting
adsp_default_listener_start called
adsp_default_listener_start started with arguments audiopd and adsp
creating static pd on domain: 0
Successfully opened handle 0x... for '":;./\createstaticpd:audiopd&_dom=adsp' on domain 0
```
如果看到：
```text
Error 0x...: adsp_default_listener_start exiting
```
或 `AEE_EUNSUPPORTED` / `AEE_ECONNREFUSED`，见 §6。

**Step 4：确认 audio PD 真的 UP（PDR）**

```bash
dmesg | grep -iE 'audio_pd|avs/audio|PDR|servreg|pd-mapper'
cat /sys/class/remoteproc/remoteproc0/state
```

期望：
```text
PDR: Indication ... msm/adsp/audio_pd ... state: ... 
# 或 qcom_pd_mapper / pdr_interface 的相关打印
```
如果完全没有 `audio_pd` 相关行，说明 PDR/servreg 未工作；即使 `adsprpcd` 返回成功，audio PD 也没有向 HLOS 宣告 UP。

**Step 5：确认 q6apm/q6prm 设备**

```bash
ls /sys/bus/apr/devices/ 2>/dev/null | grep gprsvc
ls /sys/bus/platform/devices/ | grep -E 'gpr:service@(1|2)'
dmesg | grep -iE 'qcom-apm|q6apm|q6prm|APM|GPR'
```

期望：
```text
gprsvc:service:2:1
gprsvc:service:2:2
...:gpr:service@1:dais
...:gpr:service@2:clock-controller
```
且 **没有** `CMD timeout for [1001021] opcode`。

### 5.6 最小里程碑判定表

| 观察到 | 判定 |
|---|---|
| `remoteproc0 state=running` | ADSP PAS 成功 |
| `/dev/fastrpc-adsp` 存在 | fastrpc rpmsg probe + misc 注册成功 |
| `adsprpcd audiopd adsp` 无错误退出 | `FASTRPC_IOCTL_INIT_CREATE_STATIC` 成功，audio PD 已在 ADSP 内创建 |
| `dmesg` 有 `msm/adsp/audio_pd` PDR UP | audio PD 向 HLOS 宣告，q6apm 可被 PDR 解锁 |
| q6apm 设备出现且无 `CMD timeout` | APM/SPF 真的应答，音频传输层成立 |
| `/proc/asound/cards` 有 `sm8450` 卡 | tplg 加载 + machine driver 成功（进入下一阶段） |

---

## 6. 如果 q6apm 仍超时：如何判断 audio PD 是否真的启动

### 6.1 先分清三种失败形态

| 形态 | 现象 | 含义 |
|---|---|---|
| A. q6apm 设备不存在 | `/sys/bus/apr/devices` 无 `gprsvc:service:2:1`；dmesg 无 q6apm 行 | PDR `msm/adsp/audio_pd` 未 UP，或 `qcom,protection-domain` 未被满足。先查 audio PD/PDR/pd-mapper，不要查 q6apm。 |
| B. q6apm 存在但 `CMD timeout` | `qcom-apm gprsvc:service:2:1: CMD timeout for [1001021] opcode`，5 秒一次 | APM 服务没有应答：audio PD 没起来，或 SPF 尚未 ready（6.14 无重试），或 GPR 传输异常。 |
| C. q6apm 存在、无 timeout，但无卡 | `dmesg` 有 `tplg firmware loading ... failed -2` 或 `ASoC: failed to instantiate card` | 进入 topology 阶段：tplg 缺失/文件名不匹配/DAI 链路不一致。 |

### 6.2 `/dev/fastrpc-adsp` 不出现 / fastrpc probe `-12`

1. `dmesg | grep -iE 'fastrpc|glink|rpmsg'`：
   - `failed to create endpoint` + `-12`：GLINK open 无 ACK，见 §2.4。
   - `FastRPC Domain not specified in DT`：`label` 缺失。
   - `FastRPC Invalid Domain ID`：`label` 不是 `adsp`。
   - `no reserved DMA memory for FASTRPC`：只是提示，不是 probe 失败原因。
2. 确认 `/sys/class/remoteproc/remoteproc0/state=running` 且 ADSP 已稳定 1–2 秒。
3. 用 `=m` 延迟 `insmod`，重试 `rmmod fastrpc; sleep 1; insmod fastrpc.ko` 2–3 次。
4. `cat /sys/bus/rpmsg/devices/*/name 2>/dev/null` 看有没有 `fastrpcglink-apps-dsp` 设备；`ls /sys/bus/rpmsg/devices`。
5. 如果始终没有 endpoint：
   - 对比 Android dmesg 的 `fastrpc_rpmsg_probe: opened rpmsg channel for lpass`（本机 `out/experiments/android-dmesg.txt:6943`，ADSP up 后约 12 ms）；
   - 检查 ADSP 固件是否与当前 Android 版本一致（`adsp.mdt` + `adsp.b*` 全套）；
   - 检查 Gunyah 是否把 `fastrpcglink-apps-dsp` 通道暴露给 vmid3；PMIC_RTR 通道正常不代表 fastrpc 通道正常；
   - 若 ADSP 一直不应答，考虑用下游/vendor 的 `adsprpcd` 或 Android 启动日志做对比，确认 ADSP 侧 FastRPC 服务是否真正启动。
6. 不要用“改 `qcom,vmids`”来修 `-12`：这个错误发生在 `fastrpc_rpmsg_probe()` 之前，`qcom,vmids` 只在 probe 成功、static PD ioctl 时才用到。

### 6.3 `adsprpcd audiopd adsp` 报错

| 错误 | 可能原因 | 处理 |
|---|---|---|
| `AEE_ECONNREFUSED` / “fastRPC device is not accessible” | `/dev/fastrpc-adsp` 不存在或权限不对 | 先解决 §6.2；检查 udev 规则/`chmod 660`/`chgrp fastrpc` |
| `AEE_ENOMEMORY` | `rpcmem_alloc_internal()` 分配 `audiopd` 名字失败；`/dev/dma_heap/system` 不存在且 `rpcfd` 无效 | 开 `DMABUF_HEAPS`，或确认 `libadsprpc` 的 `rpcfd` 已打开；检查 CMA |
| `AEE_EUNSUPPORTED` | `fastrpc_domain_is_audio()` 认为该 domain 是 COMPUTE/COMPUTE_LITE | 用 `FASTRPC_IOCTL_GET_DSP_INFO` 查 image config；确认 ADSP 是 audio 固件；检查 `fastrpc_domain_is_audio` 的 `fastrpc_get_cached_image_config()` |
| `Failed to assign memory ...` in dmesg | `qcom,vmids` 配置/SCM 不可用；或 `qcom,vmids` 在 Gunyah guest 下不合法 | 确认 `QCOM_SCM=y`、`qcom_scm_is_available()`；本机是 Gunyah vmid3，SCM assign 应该可用；先用 `qcom,vmids` + 3MB CMA；不行则去掉 vmids 先看 PD 是否能建（但不完整） |
| `Error 0x...: adsp_default_listener1_register failed` | audio PD 创建了但 listener 注册失败；常见于 remote heap 没传给 DSP（缺 `qcom,vmids`） | 加 `qcom,vmids`；检查 3MB heap/`pageslen`；看 `apps_mem`/`apps_std` 日志 |

### 6.4 `q6apm_is_adsp_ready` 的真实路径

- `sound/soc/qcom/qdsp6/q6apm.c:149-171`：
  ```c
  static int q6apm_get_apm_state(struct q6apm *apm) {
      pkt = audioreach_alloc_apm_cmd_pkt(0, APM_CMD_GET_SPF_STATE, 0);
      q6apm_send_cmd_sync(apm, pkt, APM_CMD_RSP_GET_SPF_STATE);
      return apm->state;
  }
  bool q6apm_is_adsp_ready(void) {
      if (g_apm) return q6apm_get_apm_state(g_apm);
      return false;
  }
  ```
- `q6apm_send_cmd_sync()` 最终在 `audioreach.c:576-583` 等 5 秒；超时打印 `CMD timeout for [1001021] opcode`。
- `q6prm.c:224-233` 的 `prm_probe()`：
  ```c
  if (!q6apm_is_adsp_ready())
      return -EPROBE_DEFER;
  return devm_of_platform_populate(dev);
  ```
  所以只要 q6apm 的 `APM_CMD_GET_SPF_STATE` 超时，`q6prm` 永远不绑定 → LPASS macro 拿不到 `macro clock` → SoundWire/CS35L41 全部 deferred。
- 6.14 的 `apm_probe()` 在 `q6apm_get_apm_state()` 后**忽略返回值**，继续 `snd_soc_register_component`；所以设备会出现、但状态是“未 ready”，q6prm 仍 defer。这是 6.14 与 2026 年上游 “Wait for SPF to be ready before registering” 补丁的差别。

**判定方法**：
- `dmesg` 中 q6apm 每 5 秒重复 `CMD timeout` → `q6apm_is_adsp_ready()` 为 false。
- 若 q6apm 设备存在但 q6prm clock-controller 不存在（`/sys/bus/platform/devices/*:service@2:clock-controller` 缺失）→ 同上。
- 若 q6apm 能在没有 timeout 的情况下 probe，且 `q6prm` clock-controller 出现 → ready。

### 6.5 调试接口（哪些存在、哪些不存在）

- **fastrpc 在 6.14 没有 `/sys/kernel/debug/fastrpc`**。`drivers/misc/fastrpc.c` 没有 debugfs 代码；Android vendor 的 `adsprpc` 才有 `fastrpc_device_init: failed to create debugfs root dir` 之类的日志。不要按 `/sys/kernel/debug/fastrpc` 找；可以自己给驱动加，但不是主线现状。
- **remoteproc debugfs**（`CONFIG_DEBUG_FS=y`）：
  ```bash
  ls /sys/kernel/debug/remoteproc/
  cat /sys/kernel/debug/remoteproc/remoteproc0/name
  cat /sys/kernel/debug/remoteproc/remoteproc0/state
  ```
- **dynamic debug**：
  ```bash
  echo 'file drivers/misc/fastrpc.c +p' > /sys/kernel/debug/dynamic_debug/control
  echo 'file drivers/rpmsg/qcom_glink_native.c +p' > /sys/kernel/debug/dynamic_debug/control
  echo 'file drivers/soc/qcom/pdr_interface.c +p' > /sys/kernel/debug/dynamic_debug/control
  dmesg -w
  ```
  （需要 `CONFIG_DYNAMIC_DEBUG=y`；没有就重新编译带 `#define DEBUG` 的版本。）
- **sysfs**：
  ```bash
  ls /sys/class/remoteproc/
  ls /sys/bus/apr/devices/
  ls /sys/bus/platform/devices/ | grep -E 'gpr|q6'
  ls /sys/bus/rpmsg/devices/
  ```
- **adspmsgd 日志**：只有 root PD 的 `adsprpcd` 在跑时，DSP 的 FARF 日志才会被转发到 syslog/dmesg；`adspmsgd` 的配置文件名是 `adsprpcd.farf` / `adsprpcd.debugconfig`（README 的 Logging 章节）。先 `adsprpcd &`，再 `dmesg -w` 观察 DSP 异常/日志。
- **`fastrpc-healthcheck`**：
  ```bash
  fastrpc-healthcheck -l adsp:/usr/lib/rfsa/adsp
  ```
  它会检查 `/sys/class/remoteproc` 的 name/state、固件 build ID、DSP shell、`/usr/lib` 的 libadsprpc、`/dev/dma_heap/system`，输出 DSP Summary 表。适合在 `adsprpcd` 前先跑。
- **`fastrpc_test`**（动态 PD，不是 audio static PD）：
  ```bash
  fastrpc_test -d 0 -U 1 -t linux -a v68
  ```
  `-d 0` 选 ADSP，`-U 1` unsigned PD，`-a v68`/`v75` 选 skel 架构。它需要把 `test/v68` 的 `libcalculator_skel.so` 等放到 DSP 搜索路径；它验证的是 fastrpc 基础传输/动态 PD，不是 `adsprpcd audiopd` 的 static PD。如果连它都失败，先解决 fastrpc endpoint。
- **strace**：
  ```bash
  strace -f -e trace=ioctl,openat,read,write /usr/sbin/adsprpcd audiopd adsp 2>&1 | tee /tmp/adsprpcd.strace
  ```
  观察是否走到 `FASTRPC_IOCTL_INIT_CREATE_STATIC`（`_IOWR('R',9,...)`，在 strace 里显示为 `0x40085209` 或类似）以及失败 errno。

### 6.6 q6apm 超时的处理顺序

1. **先看 q6apm 设备是否存在**（§6.1 A/B/C）。
2. 若 A：查 audio PD/PDR：
   - `dmesg | grep -i 'audio_pd\|PDR\|servreg'`
   - `modprobe qcom_pd_mapper`（或 `=y`）
   - 确认 ADSP 启动前 `pd-mapper` 已加载；`/sys/bus/auxiliary/devices/qcom_common.pd-mapper` 是否存在。
   - 检查 ADSP 固件是否包含 `avs/audio` 字符串（本机 `adsp.b18` 有），以及 `adsp.mdt` 全套是否完整。
3. 若 B：
   - 若 audio PD 已 UP，但 q6apm 在 ADSP up 后立刻 probe：这是 6.14 的 SPF ready 竞态。可：
     - 在 ADSP up 之后 reload `snd-q6apm`（`rmmod snd-q6apm; modprobe snd-q6apm`）；
     - 或应用 2026-11 “q6apm: Wait for SPF to be ready before registering” 补丁（它把 `q6apm_get_apm_state()` 放到 PDR/SPF ready 之后，并重试）；
     - 或临时 unbind/rebind `gprsvc:service:2:1` 对应的 platform device（需小心）。
   - 若 audio PD 未 UP，则按 A 处理；q6apm timeout 只是症状。
4. 若 C：检查 tplg：
   ```bash
   dmesg | grep -i tplg
   ls -l /lib/firmware/qcom/sm8450/*.bin
   cat /proc/asound/cards
   ```
   `tplg firmware loading ... failed -2` → 文件名/路径不对；`ASoC: failed to instantiate card -2` → tplg 解析/DAI 链接不匹配。

---

## 7. 建议的推进顺序（按依赖关系）

1. **（必做）fastrpc 传输层**：先解决 `/dev/fastrpc-adsp` 不出现/-12。用 `=m` 延迟加载，抓 `dmesg`，与 Android 的 `fastrpc_rpmsg_probe: opened rpmsg channel for lpass` 对比；必要时查 Gunyah 对 `fastrpcglink-apps-dsp` 的暴露。
2. **（必做）audio PD 创建**：`adsprpcd audiopd adsp`，加 `qcom,vmids`；观察 PDR `msm/adsp/audio_pd`。
3. **（必做）pd-mapper/QRTR**：`CONFIG_QCOM_PD_MAPPER` 在 ADSP 前加载；否则 audio_pd 不会通知 q6apm。
4. **（音频驱动）q6apm/q6prm**：确认 `q6apm` 设备出现、APM state ready；如遇 6.14 SPF 竞态，reload/补丁。
5. **（板级）DTS + tplg**：移植 cupid 的 `wcd938x/cs35l41/&sound` 到 Thor；写 `Xiaomi-12.m4`（TERTIARY_TDM + WCD938x + VA）并生成 `Xiaomi-12-tplg.bin`。
6. **（codec）CS35L41 固件/保护**：`cirrus/cs35l41-dsp1-spk-prot.wmfw` + `.bin`；先低音量验证，再补 speaker protection。
7. **（可选）Android ACDB/mixer XML**：只有当你要跑 Android AudioReach 用户态（PAL/AGM）时才需要；mainline q6apm 只用 `.tplg`。

---

## 8. 本地证据与已有产出（供复核）

- `out/audio-root/`：已 staging 的 aarch64 FastRPC 运行时（`adsprpcd`、`libadsprpc.so.1.0.0`、`libadsp_default_listener.so.1.0.0`、`libyaml-0.so.2.0.11`、`fastrpc.ko`），以及 `usr/lib/rfsa/adsp/` 下从手机拉取的 41 个 DSP 模块；`build_fastrpc_root.sh` 是复现脚本。
- `out/audio-modules/`：q6apm/q6prm/q6apm-dai/q6apm-lpass-dais/q6core/apr 等模块及 `order` 加载顺序。
- `out/STATUS-2026-12-04.md` §10.3、§13–§17：fastrpc probe `-12`、q6apm `CMD timeout`、PDR 无 `audio_pd` 的实测与结论。
- `out/STATUS-2026-12-05.md` §5：ADSP 固件只有一套 `adsp.b00..b25`，无独立 audio PD 镜像；audio PD 由用户态 daemon 拉起。
- `out/experiments/pdrlog.txt:264-266`：本机 q6apm 5 秒超时的原始时间线。
- `out/experiments/btlog.txt:252-253` / `btlog2.txt:255-256`：`failed to create endpoint` / `-12` 原始日志。
- `out/sm8475-xiaomi-thor.dts`：当前交付 DTS 已启用 ADSP/GPU，但音频段明确保持 disabled；`ref/sm8450-xiaomi-cupid.dts` 是完整 cupid 音频参考。

---

## 9. 来源链接

### FastRPC 用户态

- [quic/fastrpc README（构建/交叉编译/测试）](https://github.com/quic/fastrpc/blob/development/README.md)
- [quic/fastrpc configure.ac（YAML/libbsd/config-base）](https://github.com/quic/fastrpc/blob/development/configure.ac)
- [quic/fastrpc src/Makefile.am（DEFAULT_DSP_SEARCH_PATHS、库/daemon 目标）](https://github.com/quic/fastrpc/blob/development/src/Makefile.am)
- [quic/fastrpc Docs/daemons.md（rootpd/audiopd 角色）](https://github.com/quic/fastrpc/blob/development/Docs/daemons.md)
- [quic/fastrpc Docs/conf_guideline.md（YAML 配置格式）](https://github.com/quic/fastrpc/blob/development/Docs/conf_guideline.md)
- [quic/fastrpc test/README.md（fastrpc_test 用法）](https://github.com/quic/fastrpc/blob/development/test/README.md)

### 内核源码（6.14）

- [drivers/misc/fastrpc.c](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/misc/fastrpc.c?h=v6.14)
- [include/uapi/misc/fastrpc.h（ioctl 9）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/include/uapi/misc/fastrpc.h?h=v6.14)
- [drivers/remoteproc/qcom_q6v5_pas.c（sm8450-adsp-pas）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/remoteproc/qcom_q6v5_pas.c?h=v6.14)
- [drivers/soc/qcom/qcom_pd_mapper.c（sm8450 → sm8350_domains）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/soc/qcom/qcom_pd_mapper.c?h=v6.14)
- [drivers/soc/qcom/apr.c（qcom,protection-domain / PDR 门控）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/soc/qcom/apr.c?h=v6.14)
- [sound/soc/qcom/sc8280xp.c（sm8450-sndcard）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/sound/soc/qcom/sc8280xp.c?h=v6.14)
- [sound/soc/qcom/qdsp6/topology.c（qcom/<driver>/<card>-tplg.bin）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/sound/soc/qcom/qdsp6/topology.c?h=v6.14)
- [sound/soc/qcom/qdsp6/q6apm.c（APM_CMD_GET_SPF_STATE）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/sound/soc/qcom/qdsp6/q6apm.c?h=v6.14)
- [sound/soc/qcom/qdsp6/q6prm.c（q6apm_is_adsp_ready 门控）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/sound/soc/qcom/qdsp6/q6prm.c?h=v6.14)
- [arch/arm64/boot/dts/qcom/sm8450.dtsi（fastrpc/gpr/q6apm/q6prm）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/arch/arm64/boot/dts/qcom/sm8450.dtsi?h=v6.14)
- [arch/arm64/boot/dts/qcom/sm8450-hdk.dts（&sound / SM8450-HDK）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/arch/arm64/boot/dts/qcom/sm8450-hdk.dts?h=v6.14)

### AudioReach / topology / firmware

- [linux-msm/audioreach-topology（tpkg 源与 CMake）](https://github.com/linux-msm/audioreach-topology)
- [SM8450-HDK.m4](https://github.com/linux-msm/audioreach-topology/blob/main/sm8450/SM8450-HDK.m4)
- [linux-firmware qcom/sm8450 目录（只有 SM8450-HDK-tplg.bin）](https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/tree/qcom/sm8450)
- [Debian T14s 文档：topology 安装示例](https://wiki.debian.org/InstallingDebianOn/Thinkpad/T14s_Gen7_Snapdragon)
- [AudioReach/audioreach-conf（ACDB/board 配置仓库）](https://github.com/AudioReach/audioreach-conf)
- [ASoC: qcom: sc8280xp: Add support for SM8450 and SM8550（commit fdcaecfc71e2）](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/commit/?id=fdcaecfc71e2f4ab70ce9469f14dd64c23bf401a)
- [q6apm: Wait for SPF to be ready before registering（2026-11 补丁，CMD timeout 竞态）](https://lkml.iu.edu/hypermail/linux/kernel/2611.1/22951.html)
- [Jens Reidel：Missing documentation for Audioreach topology files（Xiaomi SM8450/8475 实测 tplg 缺失）](https://lore-kernel.gnuweeb.org/linux-sound/4618258.LvFx2qVVIh@ceres/T/#u)
- [Nura（postmarketOS）Xiaomi 12 (cupid) wiki（Audio: Broken）](https://wiki.nura.eco/wiki/Xiaomi_12_(xiaomi-cupid))

### Vendor / Android / DSP 二进制

- [Android audioadsprpcd Android.bp（audio PD daemon）](https://git.keksla.wtf/dereference/android_hardware_qcom_audio/src/commit/a810bdac75cb85a291bb0d36b4ea68196b635fdc/adsprpcd/Android.bp)
- [vendor.qti.audio-adsprpc-service.rc（audioadsprpcd audiopd）](https://git.keksla.wtf/dereference/android_hardware_qcom_audio/src/commit/a810bdac75cb85a291bb0d36b4ea68196b635fdc/adsprpcd/vendor.qti.audio-adsprpc-service.rc)
- [linux-msm/hexagon-dsp-binaries（DSP shell/模块仓库，暂无 sm8450）](https://github.com/linux-msm/hexagon-dsp-binaries)
- [Debian hexagon-dsp-binaries 文件布局示例（dsp/adsp/fastrpc_shell_0）](https://packages.debian.org/sid/all/hexagon-dsp-binaries-qualcomm-sa8775p-ride/filelist)
- [misc: fastrpc: Add support for audiopd（2022 补丁系列）](https://lkml.org/lkml/2022/9/2/837)
- [ARM64 DTS: sc7280 audio PD memory region + qcom,vmids（2025）](https://lkml.org/lkml/2025/5/14/177)
- [fastrpc Audio PD reserved memory + qcom,vmids（2026-06 补丁系列）](https://patchew.org/linux/20260602071750.526-1-jianping.li@oss.qualcomm.com/mbox)

---

## 10. 一句话结论（给决策者）

**FastRPC 驱动和用户态代码本身支持 `adsprpcd audiopd adsp`；本机真正的第一阻塞是 `/dev/fastrpc-adsp` 的 rpmsg/glink endpoint 创建失败（-12），而不是 q6apm。先把 ADSP 侧 fastrpc glink 服务/通道打通，再谈 audio PD；audio PD 起来后 q6apm/q6prm 才会由 PDR 解锁。Xiaomi 的扬声器还需要自写 TERTIARY_TDM + CS35L41 的 AudioReach tplg，公开仓库没有现成文件。**
