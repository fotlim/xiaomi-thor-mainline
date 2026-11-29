# -*- coding: utf-8 -*-
"""
regusage.py —— 找出每个 phandle 被谁引用（用来确认 regulator 的真实消费者）
用法: python regusage.py FILE [节点路径关键字...]
不带关键字时，列出所有 rpmh-regulator 节点的引用情况。
"""
import re
import sys

NODE_OPEN = re.compile(r"^\s*([^\s{}]+)\s*\{\s*$")
NODE_CLOSE = re.compile(r"^\s*\};")
PROP = re.compile(r"^\s*([A-Za-z0-9,._+\-#@]+)\s*=")


def parse(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        lines = f.read().split("\n")
    nodes = []                      # (path, start, end, props)
    stack = [("", 0)]
    cur_props = []
    for i, line in enumerate(lines):
        m = NODE_OPEN.match(line)
        if m and not line.lstrip().startswith("&"):
            name = m.group(1)
            p = stack[-1][0].rstrip("/") + "/" + name
            nodes.append([p, i, i, []])
            stack.append((p, len(nodes) - 1))
            continue
        if NODE_CLOSE.match(line):
            if len(stack) > 1:
                cpath, idx = stack.pop()
                nodes[idx][2] = i
            continue
        pm = PROP.match(line)
        if pm:
            stack[-1] and None
            # 属性归当前栈顶节点
            if len(stack) > 1:
                nodes[stack[-1][1]][3].append((pm.group(1), line.strip(), i))
    return nodes, lines


def main():
    f = sys.argv[1]
    keys = sys.argv[2:]
    nodes, lines = parse(f)
    # phandle -> path
    ph = {}
    for p, s, e, props in nodes:
        for name, raw, ln in props:
            if name == "phandle":
                v = re.sub(r"[^0-9a-fx]", "", raw.split("=")[1]).lower()
                ph[v.replace("0x", "").lstrip("0") or "0"] = p

    # 只统计 regulator / gpio 控制器的引用
    targets = {}
    for p in ph.values():
        if "rpmh-regulator" in p and keys:
            if any(k.lower() in p.lower() for k in keys):
                targets[p] = True
        elif "rpmh-regulator" in p and not keys:
            targets[p] = True

    for p in sorted(targets):
        # 找该节点的 phandle
        phv = None
        for q, s, e, props in nodes:
            if q == p:
                for name, raw, ln in props:
                    if name == "phandle":
                        phv = re.sub(r"[^0-9a-fx]", "", raw.split("=")[1]).lower()
        if not phv:
            continue
        want = phv.replace("0x", "").lstrip("0") or "0"
        refs = []
        for q, s, e, props in nodes:
            if q == p:
                continue
            for name, raw, ln in props:
                if name == "phandle" or name == "linux,phandle":
                    continue
                vals = re.findall(r"<([^>]*)>", raw)
                for v in vals:
                    for tok in v.replace(",", " ").split():
                        t = tok.lower()
                        if t.startswith("0x") and (t[2:].lstrip("0") or "0") == want:
                            refs.append((q, name, ln + 1))
        print("== %s" % p)
        if not refs:
            print("   (无任何引用)")
        for q, name, ln in refs:
            print("   <- %-56s %s (line %d)" % (q, name, ln))


if __name__ == "__main__":
    sys.exit(main())