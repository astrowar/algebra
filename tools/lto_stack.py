#!/usr/bin/env python3
# Compara frames estaticos (-fstack-usage) entre dois builds do lab LTO.
#   python3 tools/lto_stack.py <cfg-base> <cfg-lto>
import glob, os, re, sys

def frames(cfg):
    d = {}
    pat = os.path.expanduser(f"~/lto-lab/build-{cfg}/**/*.su")
    for f in glob.glob(pat, recursive=True):
        for line in open(f, errors="ignore"):
            parts = line.rstrip("\n").split("\t")
            if len(parts) < 3:
                continue
            loc, sz, kind = parts[0], int(parts[1]), parts[2]
            if "static" not in kind:
                continue
            m = re.match(r"^(.*?):(\d+):(\d+):(.*)$", loc)
            sig = m.group(4).strip() if m else loc
            ids = re.findall(r"(\w+)\s*\(", sig)
            name = ids[-1] if ids else sig.split("::")[-1]
            d[name] = max(d.get(name, 0), sz)
    return d

base_cfg, lto_cfg = sys.argv[1], sys.argv[2]
base, lto = frames(base_cfg), frames(lto_cfg)
keys = set(base) | set(lto)
watch = ["integrate_node", "diff_core", "canon_polynomial", "fold_operands",
         "row_sqrt_quadratic", "basis_self_rule", "rat_of_pow"]
print("== funcoes observadas (max static frame B) ==")
print(f'{"funcao":56s} {"base":>7s} {"lto":>7s} {"delta":>7s}')
for k in sorted(keys):
    if any(w in k for w in watch):
        b, l = base.get(k, 0), lto.get(k, 0)
        print(f"{k[:56]:56s} {b:7d} {l:7d} {l-b:+7d}")
tb, tl = sum(base.values()), sum(lto.values())
print(f"\nsoma de todos os frames estaticos: base={tb} lto={tl} delta={tl-tb:+d}")
print("maior frame base:", max(base.items(), key=lambda x: x[1]))
print("maior frame lto :", max(lto.items(), key=lambda x: x[1]))
newer = [(k, v) for k, v in lto.items() if k not in base and v > 200]
print(f"frames novos sob LTO (>200B): {len(newer)}")
for k, v in sorted(newer, key=lambda x: -x[1])[:10]:
    print(f"  +{v:6d}  {k[:80]}")