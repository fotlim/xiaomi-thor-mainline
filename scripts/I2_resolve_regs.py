import re

D = "/mnt/f/thor/work/dts-mainline/dt/merged_vb_01.dts"
txt = open(D, encoding="utf-8", errors="replace").read()

def resolve(ph, ctx=None):
    """找出 phandle = <ph> 的节点名（支持 0x 前缀写法）"""
    for m in re.finditer(r"([A-Za-z0-9_@\-,\.]+)\s*\{([^{}]*(?:\{[^{}]*\}[^{}]*)*)\}", txt):
        name, body = m.group(1), m.group(2)
        pm = re.search(r"phandle\s*=\s*<(0x[0-9a-fA-F]+|\d+)>", body)
        if not pm:
            continue
        val = int(pm.group(1), 0)
        if val == ph:
            rn = re.search(r'regulator-name\s*=\s*"([^"]+)"', body)
            sub = re.search(r'qcom,resource-name\s*=\s*"([^"]+)"', body)
            return name, (rn.group(1) if rn else None), (sub.group(1) if sub else None)
    return None, None, None

targets = {
    0x2fc: "UFS vcc",
    0x2fd: "UFS vccq / vddp-ref-clk",
    0x2e:  "UFS vdd-hba",
    0x233: "UFS PHY vdda-phy",
    0x234: "UFS PHY vdda-pll",
}

print("=== 原厂 DT 里这些 phandle 指向哪个稳压器 ===")
for ph, desc in targets.items():
    name, rn, sub = resolve(ph)
    print(f"  ph=0x{ph:x}  {desc}")
    print(f"     节点: {name}")
    if rn:
        print(f"     regulator-name: {rn}")
    if sub:
        print(f"     resource-name : {sub}")
    print()

# 再打印所有包含 pm8350_lX 名字的 regulator 节点，便于对照
print("=== 原厂 DT 中 resource-name 含 l5/l7/l9/l10 的稳压器 ===")
for m in re.finditer(r"([A-Za-z0-9_@\-,\.]+)\s*\{([^{}]*)\}", txt):
    name, body = m.group(1), m.group(2)
    s = re.search(r'qcom,resource-name\s*=\s*"([^"]+)"', body)
    if not s:
        continue
    res = s.group(1)
    if any(k in res for k in ("l5", "l7", "l9", "l10", "l11", "l8")):
        pm = re.search(r"phandle\s*=\s*<(0x[0-9a-fA-F]+|\d+)>", body)
        ph = int(pm.group(1), 0) if pm else 0
        print(f"  {name}  resource={res}  phandle=0x{ph:x}")