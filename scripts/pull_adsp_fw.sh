#!/bin/bash
# pull_adsp_fw.sh: 从手机（需 adb root）拉取 ADSP 固件到 firmware/qcom/sm8450/
set -e
ADB="${ADB:-adb}"
T="${1:-REDACTED}"
DST="$(cd "$(dirname "$0")/.." && pwd)/firmware/qcom/sm8450"
mkdir -p "$DST"
$ADB -s "$T" root >/dev/null 2>&1 || true
sleep 2
for n in $($ADB -s "$T" shell 'ls /vendor/firmware_mnt/image/ | grep -i adsp' | tr -d '\r'); do
	$ADB -s "$T" pull "/vendor/firmware_mnt/image/$n" "$DST/$n" >/dev/null
done
echo "拉取完成: $(ls "$DST" | wc -l) 个文件, $(du -sh "$DST" | cut -f1)"