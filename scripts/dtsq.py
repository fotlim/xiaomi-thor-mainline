# -*- coding: utf-8 -*-
"""
dtsq.py —— 反编译出来的 .dts 查询小工具（本鱼自用）
用法:
  python dtsq.py FILE phandle 0x2fc              # 查 phandle 属于哪个节点
  python dtsq.py FILE subtree /soc/ufshc@1d84000 # 打印某节点整段
  python dtsq.py FILE find ufs                   # 路径里含关键字的节点
  python dtsq.py FILE grep "vcc-supply"          # 属性名/值里含关键字的节点
  python dtsq.py FILE outline [depth]            # 结构树
"""
import re
import sys

NODE_OPEN = re.compile(r"^\s*([^\s{}]+)\s*\{\s*$")
NODE_CLOSE = re.compile(r"^\s*\};")
PROP = re.compile(r"^\s*([A-Za-z0-9,._+\-#@]+)\s*(=|;)")


class Node:
    __slots__ = ("name", "path", "start", "end", "props", "children", "parent")

    def __init__(self, name, path, start, parent):
        self.name = name
        self.path = path
        self.start = start
        self.end = start
        self.props = []          # [(propname, rawline, lineno)]
        self.children = []
        self.parent = parent


def parse(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        lines = f.read().split("\n")
    root = Node("/", "/", 0, None)
    stack = [root]
    for i, line in enumerate(lines):
        cur = stack[-1]
        m = NODE_OPEN.match(line)
        if m and not line.lstrip().startswith("&"):
            name = m.group(1)
            if name in ("/", "/dts-v1/"):
                continue
            p = (cur.path.rstrip("/") + "/" + name)
            n = Node(name, p, i, cur)
            cur.children.append(n)
            stack.append(n)
            continue
        if NODE_CLOSE.match(line):
            if len(stack) > 1:
                n = stack.pop()
                n.end = i
            continue
        pm = PROP.match(line)
        if pm:
            cur.props.append((pm.group(1), line.strip(), i))
    root.end = len(lines) - 1
    return root, lines


def walk(n):
    yield n
    for c in n.children:
        yield from walk(c)


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    f, cmd = sys.argv[1], sys.argv[2]
    root, lines = parse(f)
    nodes = list(walk(root))

    if cmd == "phandle":
        want = sys.argv[3].lower().replace("0x", "").lstrip("0") or "0"
        for n in nodes:
            for pname, raw, ln in n.props:
                if pname == "phandle":
                    val = re.sub(r"[^0-9a-fx]", "", raw.split("=")[1]).lower()
                    v = val.replace("0x", "").lstrip("0") or "0"
                    if v == want:
                        print("%-58s  (line %d)" % (n.path, n.start + 1))
                        for pn, pr, pl in n.props:
                            if pn in ("reg", "reg-names", "compatible", "phandle", "status"):
                                print("      %s" % pr)
                        return 0
        print("phandle 未找到")
        return 1

    if cmd == "subtree":
        pat = sys.argv[3]
        hits = [n for n in nodes if n.path == pat] or [n for n in nodes if n.path.endswith(pat)]
        for n in hits[:1]:
            print("\n".join(lines[n.start:n.end + 1]))
        if not hits:
            print("节点未找到:", pat)
            return 1
        return 0

    if cmd == "find":
        pat = sys.argv[3].lower()
        for n in nodes:
            if pat in n.path.lower():
                print("%-70s line %d" % (n.path, n.start + 1))
        return 0

    if cmd == "grep":
        pat = sys.argv[3].lower()
        seen = set()
        for n in nodes:
            for pname, raw, ln in n.props:
                if pat in raw.lower():
                    if n.path in seen:
                        continue
                    seen.add(n.path)
                    print("%-58s  line %d :: %s" % (n.path, ln + 1, raw[:110]))
        return 0

    if cmd == "outline":
        depth = int(sys.argv[3]) if len(sys.argv) > 3 else 2
        for n in nodes:
            d = n.path.count("/") - 1
            if d <= depth:
                print("%s%s  [%d props, %d children]" %
                      ("  " * d, n.name, len(n.props), len(n.children)))
        return 0

    print(__doc__)
    return 1


if __name__ == "__main__":
    sys.exit(main())