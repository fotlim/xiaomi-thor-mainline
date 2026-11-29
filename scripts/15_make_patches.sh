#!/bin/bash
# 生成可以直接 git apply 的补丁（相对内核树根）
set -o pipefail
K=/home/builder/thor-mainline/linux
D=/mnt/f/thor/work/dts-mainline/out/patches
mkdir -p "$D"
cd "$K" || exit 1

# 原始 Makefile 从 tarball 里取（没被改过的那份）
tar -xzf /home/builder/thor-mainline/linux.tar.gz -O \
    linux-next-new/arch/arm64/boot/dts/qcom/Makefile > "$D/Makefile.orig" 2>/dev/null

mk() {  # $1=相对路径 $2=输出补丁名
  local rel="$1"
  local out="$D/$2"
  local orig="$D/$(basename "$rel").orig"
  local cur="$rel"
  if ! diff -q "$orig" "$cur" >/dev/null 2>&1; then
    diff -u --label "a/$rel" --label "b/$rel" "$orig" "$cur" > "$out" 2>/dev/null
    echo "[patch] $2  ($(grep -c '^[+-]' "$out") 行改动)"
  else
    echo "[skip ] $2  （无变化）"
  fi
}

mk arch/arm64/boot/dts/qcom/Makefile                          0001-dts-qcom-register-thor-dtb.patch
mk arch/arm64/boot/dts/qcom/sm8475.dtsi                       0002-dts-qcom-sm8475-fix-ufs-phy-power-domains.patch
mk Documentation/devicetree/bindings/arm/qcom.yaml             0003-dt-bindings-arm-qcom-add-sm8475.patch
mk Documentation/devicetree/bindings/phy/qcom,snps-eusb2-phy.yaml 0004-dt-bindings-phy-add-sm8475-eusb2-phy.patch

# 新文件补丁（nxp repeater binding）
NEW=Documentation/devicetree/bindings/phy/nxp,eusb2-repeater.yaml
if [ -f "$NEW" ]; then
  {
    echo "diff --git a/$NEW b/$NEW"
    echo "new file mode 100644"
    echo "--- /dev/null"
    echo "+++ b/$NEW"
    sed 's/^/+/' "$NEW" | sed '1i @@ -0,0 +1 @@'
  } > "$D/0005-dt-bindings-phy-add-nxp-eusb2-repeater.patch"
  # 用 git 风格但行数不精确时 git apply 仍可用：改用真实 unified diff 头
  LINES=$(wc -l < "$NEW")
  {
    echo "diff --git a/$NEW b/$NEW"
    echo "new file mode 100644"
    echo "--- /dev/null"
    echo "+++ b/$NEW"
    echo "@@ -0,0 +1,$LINES @@"
    sed 's/^/+/' "$NEW"
  } > "$D/0005-dt-bindings-phy-add-nxp-eusb2-repeater.patch"
  echo "[patch] 0005-dt-bindings-phy-add-nxp-eusb2-repeater.patch  ($LINES 行新文件)"
fi

# 新板级 dts 补丁
NEW=arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts
LINES=$(wc -l < "$NEW")
{
  echo "diff --git a/$NEW b/$NEW"
  echo "new file mode 100644"
  echo "--- /dev/null"
  echo "+++ b/$NEW"
  echo "@@ -0,0 +1,$LINES @@"
  sed 's/^/+/' "$NEW"
} > "$D/0006-dts-qcom-add-xiaomi-thor.patch"
echo "[patch] 0006-dts-qcom-add-xiaomi-thor.patch  ($LINES 行新文件)"

echo
echo "=== 补丁清单 ==="
ls -la "$D"/*.patch
echo
echo "=== 自检：在干净副本上 git apply --check ==="
rm -rf /tmp/clean-check && mkdir -p /tmp/clean-check
cp -a "$K" /tmp/clean-check/linux 2>/dev/null
cd /tmp/clean-check/linux || exit 1
# 还原成未打补丁的原始状态
cp "$D/Makefile.orig" arch/arm64/boot/dts/qcom/Makefile
for f in qcom.yaml qcom,snps-eusb2-phy.yaml sm8475.dtsi ; do
  cp "$D/$f.orig" "$(find . -name "$f" | head -1)"
done
rm -f arch/arm64/boot/dts/qcom/sm8475-xiaomi-thor.dts
rm -f Documentation/devicetree/bindings/phy/nxp,eusb2-repeater.yaml
git init -q . 2>/dev/null
for p in "$D"/*.patch; do
  printf "%-58s " "$(basename "$p")"
  git apply --check "$p" 2>&1 && echo OK
done