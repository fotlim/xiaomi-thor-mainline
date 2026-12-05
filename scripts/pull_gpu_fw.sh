#!/bin/bash
# pull_gpu_fw.sh: 从手机拉取 Adreno 730 GPU 固件到 firmware/qcom/sm8450/
set -e
ADB="${ADB:-adb}"
T="${1:-REDACTED}"
DST="$(cd "$(dirname "$0")/.." && pwd)/firmware/qcom/sm8450"
mkdir -p "$DST"
$ADB -s "$T" root >/dev/null 2>&1 || true
sleep 2
for n in a730_zap.mdt a730_zap.b00 a730_zap.b01 a730_zap.b02 a730_sqe.fw gmu_gen70000.bin; do
	$ADB -s "$T" pull "/vendor/firmware/$n" "$DST/$n" >/dev/null
done
echo "GPU 固件拉取完成: $(ls "$DST" | grep -cE 'a730|gmu') 个文件"
