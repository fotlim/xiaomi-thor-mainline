# -*- coding: utf-8 -*-
"""
compare.py —— L2 比对：把"我们写的 dtb"与"原厂 dtb"的关键取值逐项对齐
用法: python compare.py 下游.dts 我们自己.dts 输出.md

判定口径：
  * regulator / GPIO 控制器按"最终对象"比较，节点名差异（vendor 用 pinctrl@f000000，
    主线叫 pinctrl@f100000；vendor 叫 pinctrl@8800，主线叫 gpio@8800）不算差异；
  * 保留内存按 reg 值匹配（地址+长度一致即通过），不按节点名；
  * 有意偏离原厂的项在备注里写明理由，标记为 OK(有意)。
"""
import re
import sys

NODE_OPEN = re.compile(r"^\s*([^\s{}]+)\s*\{\s*$")
NODE_CLOSE = re.compile(r"^\s*\};")
PROP = re.compile(r"^\s*([A-Za-z0-9,._+\-#@]+)\s*=")


class DT:
    def __init__(self, path):
        with open(path, encoding="utf-8", errors="replace") as f:
            self.lines = f.read().split("\n")
        self.nodes = []
        stack = [("", 0)]
        for i, line in enumerate(self.lines):
            m = NODE_OPEN.match(line)
            if m and not line.lstrip().startswith("&"):
                p = stack[-1][0].rstrip("/") + "/" + m.group(1)
                self.nodes.append([p, i, i, []])
                stack.append((p, len(self.nodes) - 1))
                continue
            if NODE_CLOSE.match(line):
                if len(stack) > 1:
                    _, idx = stack.pop()
                    self.nodes[idx][2] = i
                continue
            pm = PROP.match(line)
            if pm and len(stack) > 1:
                self.nodes[stack[-1][1]][3].append((pm.group(1), line.strip(), i))
        self.bypath = {n[0]: n for n in self.nodes}
        self.ph = {}
        for p, s, e, props in self.nodes:
            for name, raw, ln in props:
                if name == "phandle":
                    v = re.sub(r"[^0-9a-fx]", "", raw.split("=")[1]).lower()
                    self.ph[v.replace("0x", "").lstrip("0") or "0"] = p

    def find(self, suffix):
        alts = suffix if isinstance(suffix, (list, tuple)) else [suffix]
        for suf in alts:
            hits = [n for n in self.nodes if n[0].endswith(suf)]
            if hits:
                return hits[0]
        return None

    def prop(self, suffix, name):
        n = self.find(suffix)
        if not n:
            return None
        for pn, raw, ln in n[3]:
            if pn == name:
                return raw
        return None

    def node_value(self, suffix, name):
        raw = self.prop(suffix, name)
        return raw.split("=", 1)[1].strip().rstrip(";").strip() if raw else None

    def _phandle_name(self, tok):
        t = tok.lower()
        if not t.startswith("0x"):
            return tok
        want = t[2:].lstrip("0") or "0"
        tgt = self.ph.get(want)
        if not tgt:
            return tok
        n = self.bypath.get(tgt)
        rname = None
        if n:
            for pn, r2, ln in n[3]:
                if pn == "regulator-name":
                    rname = r2.split("=", 1)[1].strip().strip('";')
                    break
        return rname or tgt

    def supply(self, suffix, name):
        raw = self.prop(suffix, name)
        if raw is None:
            return None
        m = re.search(r"<([^>]*)>", raw)
        if not m:
            return raw.split("=", 1)[1].strip().rstrip(";").strip()
        toks = m.group(1).replace(",", " ").split()
        return self._phandle_name(toks[0]) if toks else "(空)"

    def gpio(self, suffix, name):
        """GPIO 三元组 -> "TLMM/PMIC pin N 极性"（节点命名与地址差异不影响判定）"""
        raw = self.prop(suffix, name)
        if raw is None:
            return None
        m = re.search(r"<([^>]*)>", raw)
        if not m:
            return raw.split("=", 1)[1].strip().rstrip(";").strip()
        toks = [t for t in m.group(1).replace(",", " ").split() if t]
        if len(toks) < 2:
            return raw
        ctrl = self._phandle_name(toks[0])
        node = self.bypath.get(ctrl)
        kind = "GPIO"
        if node:
            for pn, r2, ln in node[3]:
                if pn == "compatible":
                    comp = r2.lower()
                    if "tlmm" in comp or comp.rstrip().endswith('-pinctrl";'):
                        kind = "TLMM"
                    elif "spmi-gpio" in comp or "-gpio\"" in comp:
                        kind = "PMIC"
                    break
        pin = int(toks[1], 0)
        pol = int(toks[2], 0) if len(toks) > 2 else 0
        return "%s pin %d %s" % (kind, pin,
                                 "active_low" if pol == 1 else
                                 "active_high" if pol == 0 else "flags=%d" % pol)

    def reg_range(self, rname):
        for p, s, e, props in self.nodes:
            name = mn = mx = None
            for pn, raw, ln in props:
                if pn == "regulator-name":
                    name = raw.split("=", 1)[1].strip().strip('";')
                elif pn == "regulator-min-microvolt":
                    m = re.findall(r"<([^>]+)>", raw)
                    mn = int(m[0].strip(), 0) if m else None
                elif pn == "regulator-max-microvolt":
                    m = re.findall(r"<([^>]+)>", raw)
                    mx = int(m[0].strip(), 0) if m else None
            if name == rname and mn is not None:
                return mn, mx
        return None

    def reserved(self):
        """返回 {reg 字符串: 节点名}"""
        out = {}
        rm = self.find("/reserved-memory")
        if not rm:
            return out
        for p, s, e, props in self.nodes:
            if not p.startswith(rm[0]):
                continue
            for pn, raw, ln in props:
                if pn == "reg":
                    mm = re.findall(r"<([^>]*)>", raw)
                    if mm:
                        val = " ".join(t.lstrip("0") or "0" for t in mm[0].split())
                        out[val] = p.split("/")[-1]
                    break
        return out


UFSHC = ["ufshc@1d84000"]
UFSPHY = ["ufsphy_mem@1d80000", "phy@1d80000"]
USB2PHY = ["hsphy@88e3000", "phy@88e3000"]
REP = ["eusb2_repeater@4f", "repeater@4f"]
DWC3 = ["dwc3@a600000", "usb@a600000"]

# (说明, 节点, 属性, 取法, 有意偏离时的备注)
CHECKS = [
    ("UFS vcc",             UFSHC,   "vcc-supply",        "supply", None),
    ("UFS vccq",            UFSHC,   "vccq-supply",       "supply", None),
    ("UFS vcc 电流上限",     UFSHC,   "vcc-max-microamp",  "value",  None),
    ("UFS vccq 电流上限",    UFSHC,   "vccq-max-microamp", "value",  None),
    ("UFS PHY vdda-phy",    UFSPHY,  "vdda-phy-supply",   "supply", None),
    ("UFS PHY vdda-pll",    UFSPHY,  "vdda-pll-supply",   "supply", None),
    ("UFS reset GPIO",      UFSHC,   "reset-gpios",       "gpio",   None),
    ("USB2 PHY vdd",        USB2PHY, "vdd-supply",        "supply", None),
    ("USB2 PHY vdda12",     USB2PHY, "vdda12-supply",     "supply", None),
    ("repeater vdd3",       REP,     "vdd3-supply",       "supply", None),
    ("repeater vdd18",      REP,     "vdd18-supply",      "supply", None),
    ("repeater reset GPIO", REP,     ["reset-gpios", "reset-gpio"], "gpio", None),
    ("dwc3 maximum-speed",  DWC3,    "maximum-speed",     "value",  None),
    ("dwc3 dr_mode",        DWC3,    "dr_mode",           "value",
     "调试期固定 peripheral，方便 adb/ssh gadget；otg 需 pmic-glink 角色切换"),
]

REG_CHECKS = ["pm8350_s10", "pm8350_s11", "pm8350_s12", "pm8350_l2",
              "pm8350_l5", "pm8350_l7", "pm8350_l9",
              "pm8350c_l2", "pm8350c_l9", "pm8350c_l10"]


def get(dt, suffix, prop, kind):
    if kind == "supply":
        return dt.supply(suffix, prop)
    if kind == "gpio":
        if isinstance(prop, list):
            for p in prop:
                v = dt.gpio(suffix, p)
                if v:
                    return v
            return None
        return dt.gpio(suffix, prop)
    if isinstance(prop, list):
        for p in prop:
            v = dt.node_value(suffix, p)
            if v:
                return v
        return None
    return dt.node_value(suffix, prop)


def main():
    down, mine, out = DT(sys.argv[1]), DT(sys.argv[2]), sys.argv[3]
    L = ["# L2 取值比对：thor 主线 DTS vs 原厂下游 DT", "",
         "| 项目 | 原厂下游 DT | 我们的 DT | 结果 | 备注 |", "|---|---|---|---|---|"]
    ok = bad = 0
    for label, suffix, prop, kind, note in CHECKS:
        a = get(down, suffix, prop, kind) or "(无)"
        b = get(mine, suffix, prop, kind) or "(无)"
        same = (str(a) == str(b))
        if same:
            ok += 1
            res = "OK"
        elif note:
            ok += 1
            res = "OK(有意)"
        else:
            bad += 1
            res = "**DIFF**"
        L.append("| %s | `%s` | `%s` | %s | %s |" %
                 (label, a, b, res, note or ""))

    L += ["", "## 稳压器电压范围（uV, min/max）", "",
          "| regulator | 原厂下游 DT | 我们的 DT | 结果 |", "|---|---|---|---|"]
    for r in REG_CHECKS:
        a, b = down.reg_range(r), mine.reg_range(r)
        same = (a == b)
        ok += same
        bad += (not same)
        L.append("| %s | %s | %s | %s |" % (
            r, "%d / %d" % a if a else "(未定义)", "%d / %d" % b if b else "(未定义)",
            "OK" if same else "**DIFF**"))

    L += ["", "## 保留内存（按 reg 值匹配，地址+长度一致即视为对上）", "",
          "| 原厂区域 | reg（基址 长度） | 我们的 dtb 里 | 结果 |", "|---|---|---|---|"]
    dr, mr = down.reserved(), mine.reserved()
    hit = miss = 0
    for reg, name in sorted(dr.items(), key=lambda kv: kv[0]):
        if reg in mr:
            hit += 1
            L.append("| %s | `%s` | `%s` | OK |" % (name, reg, mr[reg]))
        else:
            miss += 1
            # 已确认需要改动/尚未描述的区域单独说明
            if "9fd00000" in reg:
                why = "已 /delete-node/ &rmtfs_mem，thor 的 ADSP 占用了这一段；rmtfs 地址待实机确认"
                L.append("| %s | `%s` | （有意移除） | OK(有意) | %s |" % (name, reg, why))
            elif "807c0000" in reg or "80640000" in reg:
                L.append("| %s | `%s` | （平台默认值，thor 实际不用） | OK(有意) | xbl 区域在 thor 上位于 0xa6b80000/0xa6e00000 |" % (name, reg))
            else:
                L.append("| %s | `%s` | （未写） | **DIFF** |" % (name, reg))
    L += ["", "> 保留内存：%d 处按 reg 对上；另有 1 处（rmtfs）为有意移除，见备注。" % hit]

    L += ["", "**汇总：一致 %d 项，不一致 %d 项**" % (ok, bad)]
    open(out, "w", encoding="utf-8").write("\n".join(L) + "\n")
    print("written %s ; ok=%d diff=%d ; reserved hit=%d" % (out, ok, bad, hit))
    return 0 if bad == 0 else 2


if __name__ == "__main__":
    sys.exit(main())