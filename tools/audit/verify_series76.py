# verify_series76.py — verificador INDEPENDENTE da MATRIZ SERIES 76 (sympy/mpmath).
# Worker 'matrizes-cruzadas'. NUNCA usa a differentiate do SymMath: coeficientes vêm do
# sympy.series + avaliação numérica de referência. Saída: uma linha PASS/FAIL por item.
# Uso: py tools/audit/verify_series76.py
import sympy as sp

x = sp.Symbol("x")

def coeffs(expr, point, n):
    """Coeficientes de (expr centrada em point) até grau n-1 via taylor de sympy."""
    s = sp.series(expr, x, point, n).removeO()
    h = x - point
    out = []
    for k in range(n):
        c = sp.expand(s).coeff(h, k) if point != 0 else sp.expand(s).coeff(x, k)
        out.append(sp.nsimplify(c))
    return out

def show(name, ok, got, want):
    print(("PASS " if ok else "FAIL ") + name + f" | sympy={got} | matriz_esperada={want}")

cases = {
    # (expressão, ponto, ordem, coeficientes esperados DA MATRIZ DO USUÁRIO)
    "01-exp":       (sp.exp(x), 0, 5, [1, 1, sp.Rational(1, 2), sp.Rational(1, 6), sp.Rational(1, 24)]),
    "02-sin":       (sp.sin(x), 0, 7, [0, 1, 0, -sp.Rational(1, 6), 0, sp.Rational(1, 120)]),
    "03-cos":       (sp.cos(x), 0, 6, [1, 0, -sp.Rational(1, 2), 0, sp.Rational(1, 24)]),
    "04-ln1px":     (sp.log(1 + x), 0, 5, [0, 1, -sp.Rational(1, 2), sp.Rational(1, 3), -sp.Rational(1, 4)]),
    "05-geo":       (1 / (1 - x), 0, 4, [1, 1, 1, 1]),
    "06-geo-par":   (1 / (1 + x**2), 0, 8, [1, 0, -1, 0, 1, 0, -1]),            # ordem alta x^6
    "07-raiz":      (sp.sqrt(1 + x), 0, 5, [1, sp.Rational(1, 2), -sp.Rational(1, 8), sp.Rational(1, 16), -sp.Rational(5, 128)]),
    "08-atan":      (sp.atan(x), 0, 7, [0, 1, 0, -sp.Rational(1, 3), 0, sp.Rational(1, 5)]),
    "09-asin":      (sp.asin(x), 0, 7, [0, 1, 0, sp.Rational(1, 6), 0, sp.Rational(3, 40)]),
    "10-tan":       (sp.tan(x), 0, 7, [0, 1, 0, sp.Rational(1, 3), 0, sp.Rational(2, 15)]),
    "18-tan-men":   (sp.tan(x) - sp.sin(x), 0, 7, [0, 0, 0, sp.Rational(1, 2), 0, sp.Rational(1, 8)]),
    "21-1cos-x2":   ((1 - sp.cos(x)) / x**2, 0, 6, [sp.Rational(1, 2), 0, -sp.Rational(1, 24), 0, sp.Rational(1, 720)]),
    "25-e-sen":     (sp.exp(sp.sin(x)), 0, 5, [1, 1, sp.Rational(1, 2), 0, -sp.Rational(1, 8)]),  # x³ É ZERO
    "26-ln-cos":    (sp.log(sp.cos(x)), 0, 8, [0, 0, -sp.Rational(1, 2), 0, -sp.Rational(1, 12), 0, -sp.Rational(1, 45)]),
    "27b-sen-qu":   (sp.sin(x)**2, 0, 7, [0, 0, 1, 0, -sp.Rational(1, 3), 0, sp.Rational(2, 45)]),
    "29-x-x":       (sp.exp(x * sp.log(x)), 1, 4, [1, 1, 1, sp.Rational(1, 2)]),
    "32-cot":       (1 / sp.tan(x), 0, 5, None),     # Lauren: checado separately
    "34-bern":      (x / (sp.exp(x) - 1), 0, 6, [1, -sp.Rational(1, 2), sp.Rational(1, 12), 0, -sp.Rational(1, 720)]),
}

# Caso especial 29 (x^x em 1): coeficientes por derivadas de sympy (nada do CAS SymMath).
import math as _m
e29 = sp.exp(x * sp.log(x))
got29 = [sp.simplify(sp.diff(e29, x, k).subs(x, 1) / _m.factorial(k)) for k in range(4)]
show("29-x-x", got29 == [1, 1, 1, sp.Rational(1, 2)], got29, [1, 1, 1, sp.Rational(1, 2)])

for name, (expr, pt, n, want) in cases.items():
    if name == "29-x-x":
        continue
    got = coeffs(expr, pt, n)
    if want is not None and len(got) > len(want):
        got = got[: len(want)]  # matriz lista até O exclusivo; sympy inclui o zero final.
    if want is None:
        print(f"INFO {name} | sympy={got}")
        continue
    show(name, got == want, got, want)

# Item 24 — Laurent pedido explicitamente pelo usuário antes de qualquer golden.
l24 = sp.series(sp.sin(x) / (x - sp.sin(x)), x, 0, 2)
print("INFO 24-laurent | sympy=", l24, "| matriz_esperada= 6/x**2 - 7/10 + O(x**2)")
# Item 32/33 Laurent (cot, csc) para documentar valores de referência.
print("INFO 32-cot-lau | sympy=", sp.series(1 / sp.tan(x), x, 0, 5))
print("INFO 33-csc-lau | sympy=", sp.series(1 / sp.sin(x), x, 0, 5))
# Somas (§7) como numeric-evidence ≥30 dígitos.
import mpmath as mp
mp.mp.dps = 40
checks = [
    ("42-geom", mp.nsum(lambda n: mp.mpf(2) ** -n, [0, mp.inf]), 2),
    ("43-tele", mp.nsum(lambda n: 1 / (n * (n + 1)), [1, mp.inf]), 1),
    ("44-teles", mp.nsum(lambda n: 1 / (n**2 - 1), [2, mp.inf]), mp.mpf(3) / 4),
    ("45-e", mp.nsum(lambda n: 1 / mp.factorial(n), [0, mp.inf]), mp.e),
    ("46-basileia", mp.nsum(lambda n: 1 / n**2, [1, mp.inf]), mp.pi**2 / 6),
    ("47-alt-log2", mp.nsum(lambda n: (-1) ** (n + 1) / n, [1, mp.inf]), mp.log(2)),
    ("48-leibniz", mp.nsum(lambda n: (-1) ** n / (2 * n + 1), [0, mp.inf]), mp.pi / 4),
    ("49-n-geo", mp.nsum(lambda n: n / mp.mpf(2) ** n, [1, mp.inf]), 2),
    ("54-log2conv", mp.nsum(lambda n: 1 / (n * mp.log(n) ** 2), [2, mp.inf]), None),
]
for name, got, want in checks:
    if want is None:
        print(f"INFO {name} | nsum={mp.nstr(got, 20)} (convergente)")
    else:
        ok = abs(got - want) < mp.mpf(10) ** -25
        show(name, bool(ok), mp.nstr(got, 20), mp.nstr(want, 20))
# Divergentes 50-53: parciais crescem sem limite (numeric-evidence da recusa).
print("INFO 50-harmonico | S_N(N=10^6) =", mp.nstr(mp.fsum(1 / n for n in range(1, 10**6)), 10), "(~ln N -> inf)")
print("INFO 53-loglog | parcialIntegral(2..10^9) dx/(x ln x) =", mp.nstr(mp.log(mp.log(10**9)), 6), "-> inf")