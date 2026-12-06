#!/bin/bash
# Build matching BT modules only; keep the audio/ADSP clients unloaded.
set -euo pipefail
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
root=$(cd "$(dirname "$0")/.." && pwd)
cd /var/tmp/kbuild
# Require exactly the config that produced the candidate Image.
for k in BT BT_QCA BT_HCIUART; do [[ $(scripts/config -s "$k") == m ]]; done
out=$(mktemp -d "$root/out/bt-modules.XXXXXX")
mods=(crypto/ecc crypto/ecdh_generic net/bluetooth/bluetooth drivers/bluetooth/btbcm drivers/bluetooth/btqca drivers/bluetooth/hci_uart)
make -j12 "${mods[@]/%/.ko}"
for m in "${mods[@]}"; do
    cp "$m.ko" "$out/"
    aarch64-linux-gnu-strip --strip-debug "$out/${m##*/}.ko"
done
# Verify load-order/dependency closure from modinfo, not just file presence.
python3 - "$out" "${mods[@]}" <<'PY'
import pathlib,sys,subprocess
root=pathlib.Path(sys.argv[1]); loaded=set(); order=[]
for p in sys.argv[2:]:
    name=p.split('/')[-1]; file=root/(name+'.ko')
    deps=set(filter(None,subprocess.check_output(['modinfo','-F','depends',str(file)],text=True).strip().split(',')))
    if deps-loaded: raise SystemExit(f'{name}: missing {deps-loaded}')
    loaded.add(name); order.append(name+'.ko')
(root/'order').write_text('\n'.join(order)+'\n')
PY
mkdir -p "$root/out/validation/r21"
printf '%s\n' "$out" > "$root/out/validation/r21/module-dir"
