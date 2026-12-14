#!/usr/bin/env python3
# Ranking de consumidores de KB do perfil embarcado (missao libsize; docs/size_ledger.md secao 9).
# Mede OBJETOS de <build-dir> (rebuild LIMPO obrigatorio antes — regra HY-03): bytes code/data por TU,
# totais por modulo do tools/modules.manifest e top simbolos via secoes .text$<mangled> (COFF).
# uso: python tools/size_symbols.py [build-dir]   # padrao build-embed
import os
import subprocess
import sys

BUILD = sys.argv[1] if len(sys.argv) > 1 else "build-embed"

mod_of = {}
for line in open(os.path.join("tools", "modules.manifest"), encoding="utf-8"):
    line = line.strip()
    if not line or line.startswith("#"):
        continue
    parts = line.split("|")
    mod_of[parts[0]] = parts[1:]


def module_for(rel):
    rel = rel.replace("\\", "/")
    stem = os.path.splitext(rel)[0]
    stem = os.path.splitext(stem)[0]  # drop .obj
    for name, pats in mod_of.items():
        for pattern in pats:
            base = pattern[:-4] if pattern.endswith(".cpp") else pattern
            bstem = os.path.splitext(base)[0]
            if rel == pattern or stem == base or stem == bstem:
                return name
    return "UNMAPPED:" + rel


objs = []
for root, _, files in os.walk(BUILD):
    if "symmath.dir" in root.replace("\\", "/"):
        objs += [os.path.join(root, f) for f in files if f.endswith(".obj")]
prefix = os.path.join(BUILD, "CMakeFiles", "symmath.dir") + os.sep
syms = []  # (size, mangled, objrel)
tu_tot = {}
mod_tot = {}
for obj in objs:
    out = subprocess.run(["size", "-A", obj], capture_output=True, text=True).stdout.replace("\r", "")
    rel = obj[len(prefix):] if obj.startswith(prefix) else obj
    code = data = 0
    for line in out.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        sec, sz = parts[0], parts[1]
        try:
            sz = int(sz)
        except ValueError:
            continue
        if sec.startswith(".text") and not sec.startswith((".xdata", ".pdata")):
            code += sz
            if sec.startswith(".text$_"):
                syms.append((sz, sec[len(".text$_"):], rel))
        elif sec.startswith((".data", ".rdata", ".rodata", ".bss")):
            data += sz
    tu_tot[rel] = (code, data)
    module = module_for(rel)
    prev_code, prev_data = mod_tot.get(module, (0, 0))
    mod_tot[module] = (prev_code + code, prev_data + data)

print("%8s %8s  %-45s [%s]" % ("code_B", "data_B", "TU", "modulo"))
for rel, (code, data) in sorted(tu_tot.items(), key=lambda item: -item[1][0])[:20]:
    print("%8d %8d  %-45s [%s]" % (code, data, rel, module_for(rel)))
total_code = sum(code for code, _ in tu_tot.values())
total_data = sum(data for _, data in tu_tot.values())
print("TOTAL code=%d (%.1f KiB) data=%d" % (total_code, total_code / 1024, total_data))
print()
print("=== modulo: code KiB ===")
for module, (code, data) in sorted(mod_tot.items(), key=lambda item: -item[1][0]):
    print("%6.1f KiB  %s" % (code / 1024, module))

syms.sort(key=lambda entry: -entry[0])
top = syms[:40]
proc = subprocess.run(
    ["c++filt"], input="\n".join(entry[1] for entry in top), capture_output=True, text=True
)
names = proc.stdout.splitlines()
print()
print("=== TOP 40 symbols (demangled; int = anonimo/interno-de-TU) ===")
for (size, mangled, rel), name in zip(top, names):
    visibility = "int" if "_GLOBAL__N_" in mangled else "pub"
    print("%7d %-4s %-24s %s" % (size, visibility, rel.split("\\")[-1].replace(".obj", ""), name[:110]))