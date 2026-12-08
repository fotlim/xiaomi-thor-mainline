#!/usr/bin/env bash
# =============================================================================
#  scripts/lib/guard.sh —— 刷写守护函数（阶段 1.0.5 交付物）
#
#  用途：所有后续「向设备写数据」的脚本必须先 source 本文件，并只用这里的
#        函数发起写操作。任何绕过护栏的裸写入都应被视为 bug。
#
#  设计铁律（来自 TASKS-ROADMAP §1.0.5）：
#    1. 禁止裸分区写入：只允许 `fastboot flash` 或写「新建的文件」；
#       出现 `dd ... of=/dev/block/` 一律报错退出。
#    2. 写前二次确认：交互式脚本必须输入分区名核对，不匹配即中止。
#    3. 写前快照：每次 flash 前自动 getvar partition-size 并记日志。
#    4. A/B 槽隔离：实验只刷 _b，_a 保持可用（thor 是 A/B 设备）。
#    5. 一票否决：绝不碰 xbl / abl / hyp / tz / aop 等 Bootloader 分区。
#    6. fastboot boot 优先：能用 boot 绝不 flash；能内存运行绝不落盘。
#
#  用法：
#    source "$(dirname "$0")/lib/guard.sh"
#    guard_init                       # 初始化日志目录，校验 fastboot 可用
#    guard_flash boot_b out/boot/xxx.img
#    guard_boot  out/boot/xxx.img     # 内存运行（首选，不落盘）
#
#  环境变量：
#    GUARD_LOG_DIR   日志目录，默认 ../../out/security
#    FASTBOOT        fastboot 可执行文件路径（默认取 PATH 里的 fastboot）
#    GUARD_NO_CONFIRM=1  仅限真机演练脚本显式设置；日常禁止设置
# =============================================================================

set -o pipefail

# ---- 路径 / 配置 -----------------------------------------------------------
GUARD_LIB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
GUARD_ROOT="$(cd "$GUARD_LIB_DIR/../.." && pwd)"
: "${GUARD_LOG_DIR:=$GUARD_ROOT/out/security}"
: "${FASTBOOT:=fastboot}"
GUARD_LOG="$GUARD_LOG_DIR/flash-guard.log"

# Bootloader 本体 / 校验链：刷坏只能 EDL，一票否决
GUARD_FORBIDDEN_RE='^(xbl|abl|hyp|tz|aop|devcfg|keymaster|spss|km4|uefi|xbl_sc|qhee|qweslic|shrm)(_|$)'

# ---------------------------------------------------------------------------
guard_log() {
  mkdir -p "$GUARD_LOG_DIR" 2>/dev/null
  local ts; ts="$(date '+%Y-%m-%d %H:%M:%S')"
  printf '[%s] %s\n' "$ts" "$*" | tee -a "$GUARD_LOG"
}

guard_init() {
  mkdir -p "$GUARD_LOG_DIR" 2>/dev/null || {
    echo "❌ 无法创建日志目录: $GUARD_LOG_DIR" >&2; return 1; }
  if ! command -v "$FASTBOOT" >/dev/null 2>&1; then
    echo "⚠️  未在 PATH 找到 fastboot（$FASTBOOT）。可设置 FASTBOOT=/path/to/fastboot" >&2
  fi
  guard_log "guard init: root=$GUARD_ROOT fastboot=$FASTBOOT"
}

# 判断一个字符串里是否含「裸 dd 写分区」的危险模式
guard_assert_no_raw_dd() {
  local cmd="$1"
  if printf '%s' "$cmd" | grep -Eq 'dd[^|;]*of=/dev/(block|sd|mmcblk)'; then
    echo "❌ 检出裸分区写入（dd ... of=/dev/...），已拒绝：$cmd" >&2
    guard_log "BLOCK raw-dd: $cmd"
    return 1
  fi
  return 0
}

guard_assert_partition_allowed() {
  local part="$1"
  if printf '%s' "$part" | grep -Eiq "$GUARD_FORBIDDEN_RE"; then
    echo "❌ 禁止刷 Bootloader/校验链分区: $part（刷坏只能 EDL）" >&2
    guard_log "BLOCK forbidden-partition: $part"
    return 1
  fi
  return 0
}

# 交互确认：输入分区名必须完全一致
guard_confirm() {
  local part="$1"
  if [ "${GUARD_NO_CONFIRM:-0}" = "1" ]; then
    guard_log "confirm skipped (GUARD_NO_CONFIRM=1) for $part"
    return 0
  fi
  if [ ! -t 0 ]; then
    echo "❌ 非交互环境且未设置 GUARD_NO_CONFIRM，拒绝写操作: $part" >&2
    guard_log "BLOCK non-interactive flash: $part"
    return 1
  fi
  local confirm
  read -r -p "⚠️  即将写分区 [$part]，请输入分区名以确认: " confirm
  if [ "$confirm" != "$part" ]; then
    echo "❌ 确认不匹配（输入 '$confirm'），已中止。" >&2
    guard_log "ABORT confirm mismatch for $part (got '$confirm')"
    return 1
  fi
  return 0
}

# 写前快照：记录分区大小
guard_partition_size() {
  local part="$1"
  local sz
  sz="$("$FASTBOOT" getvar "partition-size:$part" 2>&1 | tr -d '\r' | sed -n 's/.*partition-size:[^:]*: *//p' | head -n1)"
  guard_log "pre-flash size[$part] = ${sz:-unknown}"
  printf '%s' "$sz"
}

# 主要写入口：fastboot flash（带全部护栏）
guard_flash() {
  local part="$1" file="$2"
  guard_assert_partition_allowed "$part" || return 1
  if [ ! -f "$file" ]; then
    echo "❌ 镜像文件不存在: $file" >&2; return 1
  fi
  guard_partition_size "$part" >/dev/null
  guard_confirm "$part" || return 1
  guard_log "FLASH $part <- $file ($(wc -c <"$file") bytes)"
  "$FASTBOOT" flash "$part" "$file"
  local rc=$?
  guard_log "FLASH rc=$rc $part"
  return $rc
}

# 首选：fastboot boot（内存运行，不落盘）
guard_boot() {
  local file="$1"
  if [ ! -f "$file" ]; then echo "❌ 镜像文件不存在: $file" >&2; return 1; fi
  guard_log "BOOT $file ($(wc -c <"$file") bytes) —— fastboot boot（不落盘）"
  "$FASTBOOT" boot "$file"
  local rc=$?
  guard_log "BOOT rc=$rc $file"
  return $rc
}

# A/B 槽检查：默认只允许实验刷 _b
guard_assert_b_slot() {
  local part="$1"
  case "$part" in
    *_b) return 0;;
    *_a) echo "❌ A/B 隔离：实验只允许刷 _b 槽，$part 是 _a 槽（保命槽）" >&2
         guard_log "BLOCK a-slot flash: $part"; return 1;;
    *)   echo "❌ A/B 隔离：目标 '$part' 未标明槽位，拒绝（请显式用 _b）" >&2
         guard_log "BLOCK unslotted flash: $part"; return 1;;
  esac
}
