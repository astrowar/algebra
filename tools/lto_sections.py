#!/usr/bin/env python3
# Seccoes text/data/bss dos builds do lab LTO (missao DEDICADA).
import glob, os, re, subprocess, sys

root = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/lto-lab")
for p in sorted(glob.glob(os.path.join(root, "build-*", "embedded_min.stripped"))):
    cfg = os.path.basename(os.path.dirname(p))[len("build-"):]
    out = subprocess.run(["readelf", "-S", "-W", p], capture_output=True, text=True).stdout
    tot = {"text": 0, "data": 0, "bss": 0}
    for line in out.splitlines():
        m = re.match(r"\s*\[\s*\d+\]\s+(\.\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", line)
        if not m:
            continue
        name, size = m.group(1), int(m.group(2), 16)
        if name.startswith(".text") or name in (".init", ".fini"):
            tot["text"] += size
        elif name.startswith(".data") or name.startswith(".rodata"):
            tot["data"] += size
        elif name == ".bss":
            tot["bss"] += size
    print("%-8s total=%7d text=%7d data=%6d bss=%4d" %
          (cfg, os.path.getsize(p), tot["text"], tot["data"], tot["bss"]))