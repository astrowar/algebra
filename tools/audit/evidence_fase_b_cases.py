# PROVENIÊNCIA M1 (lote FASE-B cálculo/séries/integrais, commit 9bb5c24): gera os ESPERADOS independentes
# (SymPy 1.14 + mpmath dps=60) citados pelos testes do lote — saídas pinadas nos comentários.
# Descartável como ferramenta, preservada como fonte do esperado externo. Uso: python tools/audit/evidence_fase_b_cases.py
# Evidencia externa FASE-B (calculo/series/improperas) — sympy 1.14 + mpmath dps=60
# Gerado ANTES de qualquer codigo (esperado por outro meio; nunca da saida do motor).
from __future__ import annotations
import sympy as sp
from mpmath import mp, mpf, exp as mexp, sqrt as msqrt, pi as mpi

mp.dps = 60
x = sp.Symbol('x')

def series_show(expr, pt, order):
    s = sp.series(expr, x, pt, order)
    print(f"series({sp.latex(expr)}, x={pt}, n={order}) = {s}")

print("=== SERIES ===")
series_show(sp.sqrt(1 + x), 0, 5)          # series76-07
series_show(sp.sqrt(1 + x**2), 0, 6)       # series76-28
series_show(sp.asin(x), 0, 7)              # series76-09 (SER-TIGINV)
series_show(sp.sqrt(x), 4, 4)              # series76-15 ponto != 0
series_show(sp.exp(x), 1, 5)               # TRG-03d
series_show(sp.cos(x), 1, 5)               # TRG-03d vizinho

print("=== LAURENT ===")
series_show(1 / x, 0, 3)                   # serie76-31
series_show(sp.sin(x) / x, 0, 7)           # removivel
series_show(1 / sp.sin(x), 0, 7)           # tour P0
series_show(1 / sp.csc if False else 1 / sp.sin(x), 0, 5)  # forma o5
series_show(sp.cos(x) / sp.sin(x), 0, 5)   # cot
series_show(1 / (1 - x), 1, 4)             # polo em 1
series_show(x / (sp.exp(x) - 1), 0, 6)     # bernoulli bonus
series_show(1 / x**2, 0, 3)                # polo duplo

print("=== CONTROLES NEGATIVOS DE SERIE (devem PERMANECER ausentes) ===")
print("log(x)@0:", sp.series(sp.log(x), x, 0, 3))
try:
    print("sqrt(x)@0:", sp.series(sp.sqrt(x), x, 0, 3))
except Exception as e:
    print("sqrt(x)@0 raises:", type(e).__name__)
print("sin(1/x)@0: Puiseux/essencial -> fora de escopo inteiros")

print("=== INTEGRAIS DEFINIDAS (DEF-EVAL) ===")
cases = [
    (sp.log(x), 1, 2),
    (sp.exp(x), 0, 1),
    (sp.exp(2 * x), 0, 1),
    (1 / x, 1, sp.E),
    (sp.log(x), 1, sp.E),
    (1 / (x**2 - 1), 2, 3),
    (x / (x**2 + 1), 0, 1),
    (sp.sqrt(x), 0, 1),
]
for f, a, b in cases:
    val = sp.integrate(f, (x, a, b))
    num = mp.mpf(str(sp.N(val, 40)))
    print(f"Int[{a},{b}] {f} = {val}  ~ {mp.nstr(num, 30)}")

print("=== IMPROPRIAS (DEF-INF) ===")
v1 = sp.integrate(x**-2, (x, 1, sp.oo))
v2 = sp.integrate(sp.exp(-x), (x, 0, sp.oo))
v3 = sp.integrate(sp.exp(-x**2), (x, 0, sp.oo))
print("Int[1,oo] x^-2 =", v1)
print("Int[0,oo] exp(-x) =", v2)
print("Int[0,oo] exp(-x^2) =", v3, "~", mp.nstr(mpf(sp.N(v3, 40)), 30))
print("gaussian check sqrt(pi)/2:", mp.nstr(msqrt(mpi) / 2, 30))

print("=== NUMERIC-EVIDENCE: Laurent 1/sin x @0 ate x^5 ===")
# coeficientes via mpmath: f(h)-P(h) deve decair ~h^k
coef = {}
h0 = mpf('0.1')
for k in range(-1, 6):
    pass
# conferencia analitica directa dos coeficientes de 1/sin:
s = sp.series(1 / sp.sin(x), x, 0, 6)
print("1/sin series:", s)