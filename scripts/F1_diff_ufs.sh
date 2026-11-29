#!/bin/bash
K=/home/builder/thor-mainline/linux
T=/mnt/f/thor/work/dts-mainline/out/sm8475-xiaomi-thor.dts
D="$K/arch/arm64/boot/dts/qcom/sm8475-xiaomi-diting.dts"

show() {
  local f=$1 tag=$2
  echo "########## $tag ##########"
  for node in ufs_mem_hc ufs_mem_phy usb_1 usb_1_hsphy usb_1_qmpphy; do
    echo "--- &$node ---"
    awk -v n="&$node" '
      index($0, n) == 1 { p = 1 }
      p { print }
      p && /^};/ { p = 0; print "" }
    ' "$f"
  done
}

show "$T" "thor (ours)"
show "$D" "diting (known good)"