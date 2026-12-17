#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Gera lotes WL do oraculo para o corpus de fronteira: gt_fronteira_N.wl (chunks de N casos).
# Formato PROVA-REAL neste WolframScript 1.6.0/Engine 12.3 do host: linhas diretas por caso
# (NAO usar Table-over-keys com associacao de strings — lookup cases[id] quebra neste ambiente,
# medido em tmp/fuzzint/t5.wl/t6.wl). Cada linha: {id, Quiet@Check[resultados, fallback]} COM Virgula.
import sys

N = int(sys.argv[1]) if len(sys.argv) > 1 else 100
cases = []
with open("tmp/fuzzint/frontier.psv", encoding="utf-8") as fh:
    for linha in fh:
        parts = linha.rstrip("\n").split("|")
        if len(parts) >= 4:
            cases.append((parts[0], parts[3]))

HEAD = "res = {\n"
TAIL = ("\n};\nDo[Print[r[[1]], \"|\", r[[2]]], {r, res}];\n")

for i in range(0, len(cases), N):
    chunk = cases[i:i + N]
    body = ",\n".join(
        '  {"' + cid + '", Quiet@Check[ToString[Integrate[' + wl + ', x], InputForm], "REFUSADO-WOLFRAM"]}'
        for cid, wl in chunk)
    name = "tmp/fuzzint/gt_fronteira_%d.wl" % (i // N)
    with open(name, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(HEAD + body + TAIL)
    print(name, len(chunk))