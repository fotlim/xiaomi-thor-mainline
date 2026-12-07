#!/bin/bash
# Build and stage the open-source FastRPC userspace (quic/fastrpc) for the
# thor initramfs: adsprpcd + libadsprpc + libadsp_default_listener + glibc
# runtime + the in-tree fastrpc.ko.
#
# Result: out/audio-root, consumed by E5_build_adsp.sh via THOR_AUDIO_ROOT.
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
frsrc=/mnt/f/thor/work/third_party/fastrpc
frbuild=/home/builder/thor-mainline/fastrpc-build
sysroot=/home/builder/thor-mainline/sysroot/usr
root="$repo/out/audio-root"

export PKG_CONFIG_PATH="$sysroot/lib/pkgconfig"

echo "=== ① build quic/fastrpc (aarch64) ==="
cd "$frsrc"
if [[ ! -x src/adsprpcd ]]; then
	./autogen.sh >/tmp/fr-autogen.log 2>&1
	./configure --build=x86_64-linux-gnu --host=aarch64-linux-gnu \
		--prefix=/usr --with-config-base-dir=/etc/qcom \
		>/tmp/fr-conf.log 2>&1
	make -j"$(nproc)" >/tmp/fr-make.log 2>&1
fi
test -x src/adsprpcd
test -f src/.libs/libadsprpc.so.1.0.0
test -f src/.libs/libadsp_default_listener.so.1.0.0

echo "=== ② build fastrpc.ko against the delivery config ==="
cd /var/tmp/kbuild
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
if [[ ! -f drivers/misc/fastrpc.ko || drivers/misc/fastrpc.c -nt drivers/misc/fastrpc.ko ]]; then
	make -j"$(nproc)" drivers/misc/fastrpc.ko >/tmp/fastrpc-mod.log 2>&1
fi
test -f drivers/misc/fastrpc.ko

echo "=== ③ stage out/audio-root ==="
rm -rf "$root"
mkdir -p "$root/usr/bin" "$root/usr/lib" "$root/lib/thor-audio" "$root/etc/qcom" \
	"$root/usr/lib/rfsa/adsp" "$root/usr/share/qcom"
install -m755 "$frsrc/src/adsprpcd" "$root/usr/bin/adsprpcd"
if [[ -x "$frsrc/test/fastrpc-healthcheck" ]]; then
	install -m755 "$frsrc/test/fastrpc-healthcheck" "$root/usr/bin/fastrpc-healthcheck"
fi
if [[ -x "$repo/../third_party/tinyalsa/build-aarch64/tinyplay" ]]; then
	install -m755 "$repo/../third_party/tinyalsa/build-aarch64/tinyplay" "$root/usr/bin/tinyplay"
fi
if [[ -x "$repo/../third_party/tinyalsa/build-aarch64/tinymix" ]]; then
	install -m755 "$repo/../third_party/tinyalsa/build-aarch64/tinymix" "$root/usr/bin/tinymix"
fi
if [[ -x "$repo/out/mixset" ]]; then
	install -m755 "$repo/out/mixset" "$root/usr/bin/mixset"
fi
[[ -f "$repo/out/test-tone.wav" ]] && cp -a "$repo/out/test-tone.wav" "$root/test-tone.wav"

# Vendor audio-PD modules (fastrpc_shell_0 + codec modules) are served to the
# DSP through the apps_std search path; they are pulled from the handset's
# /vendor/dsp/adsp and are intentionally NOT committed to this repository.
if [[ -d "$repo/vendor/dsp/adsp" ]]; then
	cp -a "$repo/vendor/dsp/adsp/." "$root/usr/lib/rfsa/adsp/"
else
	echo "WARN: $repo/vendor/dsp/adsp missing; audio PD dynamic modules unavailable"
fi
for j in adspr.jsn adspua.jsn; do
	[[ -f "$repo/vendor/firmware/$j" ]] && cp -a "$repo/vendor/firmware/$j" "$root/usr/share/qcom/"
done

# CS35L41 speaker-protection firmware + AudioReach topology for the sound card.
mkdir -p "$root/lib/firmware/cirrus" "$root/lib/firmware/qcom/sm8450"
if [[ -d "$repo/vendor/firmware/cirrus" ]]; then
	cp -a "$repo/vendor/firmware/cirrus/cs35l41-dsp1-spk-prot.wmfw" "$root/lib/firmware/cirrus/" 2>/dev/null || true
	cp -a "$repo/vendor/firmware/cirrus/cs35l41-dsp1-spk-cali.wmfw" "$root/lib/firmware/cirrus/" 2>/dev/null || true
	cp -a "$repo/vendor/firmware/cirrus/B-cs35l41-dsp1-spk-prot.bin" "$root/lib/firmware/cirrus/cs35l41-dsp1-spk-prot.bin" 2>/dev/null || true
	cp -a "$repo/vendor/firmware/cirrus/B-cs35l41-dsp1-spk-cali.bin" "$root/lib/firmware/cirrus/cs35l41-dsp1-spk-cali.bin" 2>/dev/null || true
fi
[[ -f "$repo/out/Xiaomi-12S-Ultra-tplg.bin" ]] && \
	cp -a "$repo/out/Xiaomi-12S-Ultra-tplg.bin" "$root/lib/firmware/qcom/sm8450/"

cp -a "$frsrc/src/.libs/libadsprpc.so.1.0.0" "$root/usr/lib/"
ln -sf libadsprpc.so.1.0.0 "$root/usr/lib/libadsprpc.so.1"
ln -sf libadsprpc.so.1.0.0 "$root/usr/lib/libadsprpc.so"
cp -a "$frsrc/src/.libs/libadsp_default_listener.so.1.0.0" "$root/usr/lib/"
ln -sf libadsp_default_listener.so.1.0.0 "$root/usr/lib/libadsp_default_listener.so.1"
ln -sf libadsp_default_listener.so.1.0.0 "$root/usr/lib/libadsp_default_listener.so"
cp -a "$sysroot/lib/libyaml-0.so.2.0.11" "$root/usr/lib/"
ln -sf libyaml-0.so.2.0.11 "$root/usr/lib/libyaml-0.so.2"

for lib in ld-linux-aarch64.so.1 libc.so.6 libm.so.6 libdl.so.2 \
		libpthread.so.0 libresolv.so.2 libgcc_s.so.1; do
	cp -a "/usr/aarch64-linux-gnu/lib/$lib" "$root/lib/$lib"
done
cp -a /var/tmp/kbuild/drivers/misc/fastrpc.ko "$root/lib/thor-audio/fastrpc.ko"

du -sh "$root"
find "$root" -type f -printf '%s %p\n' | sort -n | tail -12
echo "AUDIO_ROOT=$root"
