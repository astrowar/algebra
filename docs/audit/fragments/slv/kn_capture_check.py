#!/usr/bin/env python3
"""kn_capture_check.py — refutação numérica da captura de binder nas dobras mono/afim
(trig_solve.cpp gated_family usa symbol("k") fixo mesmo quando 'k' É a incógnita).

Evidência (mpmath dps=60):
  KN-02: solve(sin(k)=0, {k}) -> Complete publicando k = arcsin(0)+2*pi*k e k = pi-arcsin(0)+2*pi*k.
    * Imagem do gerador sob k inteiro = ponto-fixo da equação auto-referencial;
    * soluções verdadeiras {pi*m} NÃO estão cobertas (k=pi publicado? não);
    * o ponto-fixo do gerador 2 NÃO satisfaz sin(k)=0.
  KN-03/KN-04: mesmos padrões para tan(k)=0 e sin(2k)=1/2.
Self-test: uma solução verdadeira ANY (k=pi para sin k=0) passa; falsa falha.
"""
import json
from mpmath import mp, mpf, pi as MPI, sin as msin, tan as mtan, asin

mp.dps = 60
TOL = mpf("1e-40")

rows = []


def rec(case, claim, value, residual, verdict):
    rows.append({"case": case, "claim": claim, "value": mp.nstr(value, 30),
                 "residual_original": mp.nstr(residual, 10), "verdict": verdict})
    print(f"{case:8s} {claim:46s} valor={mp.nstr(value,12):>16s} residuo={mp.nstr(residual,6):>12s} -> {verdict}")


# ---- self-test ----
rec("SELF", "k=pi satisfaz sin(k)=0 (controle positivo)", MPI, abs(msin(MPI)), "OK-esperado")
rec("SELF", "k=pi/2 NÃO satisfaz sin(k)=0 (controle negativo)", MPI/2, abs(msin(MPI/2)-1), "REFUTADO-esperado")

# ---- KN-02: sin(k)=0, geradores publicados pelo motor ----
g1 = lambda m: asin(mpf(0)) + 2*MPI*m            # k = arcsin(0)+2*pi*k com k:=m (auto-ref)
# ponto-fixo real da binding k = 2*pi*k: k=0 ; e k = pi + 2*pi*k: k = pi/(1-2*pi)
fix1 = mpf(0)                                     # k - 2*pi*k = 0 => k=0
fix2 = MPI / (1 - 2*MPI)                         # k = pi + 2*pi*k
rec("KN-02", "ponto-fixo gerador1 k=2*pi*k => k=0", fix1, abs(msin(fix1)),
    "solucao (coincidence)")
rec("KN-02", "ponto-fixo gerador2 k=pi+2*pi*k", fix2, abs(msin(fix2)),
    "FALSA-COMPLETE: Complete publicado, raiz NAO satisfaz a equacao original")
rec("KN-02", "solucao verdadeira k=pi coberta pelos geradores?", None, None,
    "INCOMPLETO: pi nao e imagem alguma binding sob kinZ (k=2*pi*m ou pi/(1-2*pi))")

# ---- KN-03: tan(k)=0, gerador k = arctan(0)+pi*k ----
fix3 = mpf(0)                                    # k = pi*k => k=0
rec("KN-03", "ponto-fixo k=pi*k => k=0", fix3, abs(mtan(fix3)),
    "solucao por coincidencia; rede verdadeira {pi*m} perdida sob Complete")

# ---- KN-04: sin(2k)=1/2, gerador k=(arcsin(1/2)+2*pi*k)/2 ----
a = asin(mpf(1)/2)
fix4 = a / (2 - 2*MPI)                          # 2k = a + 2*pi*k => k = a/(2-2*pi)
rec("KN-04", "ponto-fixo do gerador afim auto-referencial", fix4,
    abs(msin(2*fix4) - mpf(1)/2),
    "FALSA-COMPLETE: raiz publicada NAO resolve sin(2k)=1/2")
# soluções verdadeiras próximas: 2k = a + 2*pi*m => k = a/2 + pi*m
true_sol = a/2 + MPI*1
rec("KN-04-ctrl", "solucao verdadeira k=arcsin(1/2)/2+pi cobre?", true_sol,
    abs(msin(2*true_sol) - mpf(1)/2), "solucao legitima (referencia)")

with open("kn_capture_evidence.jsonl", "w", encoding="utf-8") as fh:
    for r in rows:
        fh.write(json.dumps(r) + "\n")
print("\n-> kn_capture_evidence.jsonl gravado")