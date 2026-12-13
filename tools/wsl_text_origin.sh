#!/usr/bin/env bash
# De onde vem o .text de um binário vinculado: agrupa símbolos por dono (simmath/libstdc++/outros).
set -uo pipefail
cd "$(dirname "$0")/.."
bin=${1:-build-wsl/embedded_min}   # use o NON-stripped
nm --print-size --size-sort -S -C "$bin" 2>/dev/null | grep -v ' U ' | awk -F'\t' '{print}' |
python3 - "$bin" <<'EOF'
import subprocess, sys, re
out = subprocess.run(["nm", "--print-size", "-S", sys.argv[1]],
                     capture_output=True, text=True).stdout.replace("\r", "")
groups = {}
total = 0
for line in out.splitlines():
    parts = line.split()
    if len(parts) < 4 or parts[-2] == "U":
        continue
    try:
        sz = int(parts[1], 16)
    except ValueError:
        continue
    name = " ".join(parts[3:])
    total += sz
    if "_GLOBAL__N_" in name or "symmath" in name or "_ZN7symmath" in name:
        key = "simmath"
    elif re.search(r"std::|_ZNSt|__gnu_cxx|_ZSt|_ZNK?St", name):
        key = "libstdc++(templates/inst)"
    elif name.startswith("_ZN") or name.startswith("_ZNK"):
        key = "outros-C++"
    else:
        key = "C/asm/runtime"
    groups[key] = groups.get(key, 0) + sz
print(f"soma total de simbolos com tamanho: {total}")
for k, v in sorted(groups.items(), key=lambda x: -x[1]):
    print(f"  {v:8d}  {k}")
EOF