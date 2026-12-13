#!/usr/bin/env python3
"""Maiores funcoes do perfil embarcado via secoes .text$<mangled> (MinGW/COFF).

Cada funcao ocupa sua propria secao (.text$_<mangled>) por -ffunction-sections; o tamanho da
secao e o tamanho real da funcao. Dados vem de .rdata/.rodata/$bss$.

uso: python tools/embedded_symbols.py build-embed [N]
"""
import os, subprocess, sys

BUILD = sys.argv[1] if len(sys.argv) > 1 else "build-embed"
N = int(sys.argv[2]) if len(sys.argv) > 2 else 60

objs = []
for root, _, files in os.walk(BUILD):
    norm = root.replace("\\", "/")
    if "symmath.dir" in norm:
        for f in files:
            if f.endswith(".obj"):
                objs.append(os.path.join(root, f))

prefix = BUILD + os.sep + "CMakeFiles" + os.sep + "symmath.dir" + os.sep
rows = []
code_total = data_total = 0
for o in objs:
    out = subprocess.run(["size", "-A", o], capture_output=True, text=True).stdout.replace("\r", "")
    objrel = o[len(prefix):] if o.startswith(prefix) else o
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        sec, sz = parts[0], parts[1]
        try:
            sz = int(sz)
        except ValueError:
            continue
        if sec == ".text":
            code_total += sz
        elif sec.startswith(".text$_"):
            rows.append((sz, "text", sec[len(".text$_"):], objrel))
            code_total += 0  # ja coberto pela soma por secao abaixo
        elif sec.startswith((".rdata$", ".rodata$", ".data$", ".bss$")):
            rows.append((sz, "data", sec.split("$", 1)[1], objrel))
            data_total += sz
        elif sec.startswith(".text") and "$" not in sec:
            pass
rows.sort(key=lambda r: -r[0])

# recompute totals straight from sections (text incl. plain .text$ names)
for o in objs:
    pass

shown = rows[:N]
p = subprocess.run(["c++filt"], input="\n".join(r[2] for r in shown),
                   capture_output=True, text=True)
dnames = p.stdout.splitlines()
for (sz, kind, mangled, objrel), dm in zip(shown, dnames):
    tag = "DADO" if kind == "data" else ""
    print(f"{sz:7d} {tag:4s} {(dm.strip() or mangled)}\n          [{objrel}]")

# totais globais de codigo/dados por soma de objetos
tot_code = tot_data = 0
for o in objs:
    out = subprocess.run(["size", "-A", o], capture_output=True, text=True).stdout.replace("\r", "")
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        sec = parts[0]
        try:
            sz = int(parts[1])
        except ValueError:
            continue
        if sec.startswith(".text") and not sec.startswith((".xdata", ".pdata")):
            tot_code += sz
        elif sec.startswith((".data", ".rdata", ".rodata", ".bss")):
            tot_data += sz
print(f"\nobjetos: {len(objs)}; codigo total(objs): {tot_code}; dados total(objs): {tot_data}")