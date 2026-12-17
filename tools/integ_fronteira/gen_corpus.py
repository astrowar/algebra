#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# Gera tmp/fuzzint/frontier.psv (id|familia|dsl|wl) — corpus SYSTEMÁTICO de ~475 formas
# ALÉM da tabela campanha-int (~304 medidas em docs/reference/tabela_integracao_campanha.md):
# cada forma clássica × escalas × composições lineares afins u=a*x+b × sinais.
# Convenções: números SEMPRE racionais EXATOS na DSL (a casa não tem floats no corpus);
# WL é tradução mecânica com parênteses explícitos (ambiguidade de precedência eliminada).
import itertools, math
from fractions import Fraction

out = []
def emit(fam, dsl, wl):
    out.append((fam, dsl, wl))

# ---- tradução mecânica controlada --------------------------------------
# templates montam os DOIS lados explicitamente; nada de regex sobre string toda.

def lin(a, b):
    """u = a*x+b como (dsl, wl); a != 0."""
    fa, fb = Fraction(a), Fraction(b)
    ds_a = num_dsl(fa); ds_b = num_dsl(fb)
    op = "+" if fb >= 0 else "-"
    dsl = f"({ds_a}*x{op}{num_abs(fb)})"
    wl  = f"({wl_num(fa)}*x{op}{wl_num(abs(fb))})"
    return dsl, wl

def num_dsl(q: Fraction) -> str:
    return str(q.numerator) if q.denominator == 1 else f"{q.numerator}/{q.denominator}"
def num_abs(q: Fraction) -> str:
    q = abs(q)
    return str(q.numerator) if q.denominator == 1 else f"{q.numerator}/{q.denominator}"
def wl_num(q: Fraction) -> str:
    return num_dsl(q)  # idêntico: inteiros/racionais exatos sem ambiguidade entre parênteses

def coef(k) -> str:
    q = Fraction(k)
    s = num_dsl(q)
    return s if q >= 0 else f"({s})"

def mul_c(k, rest_dsl, rest_wl):
    """k * resto, com k≠0."""
    q = Fraction(k)
    if q == 1: return rest_dsl, rest_wl
    pre_d = coef(q) + "*" if q > 0 else coef(q) + "*"
    return pre_d + rest_dsl, pre_d + rest_wl

FN = {"sin": ("sin", "Sin"), "cos": ("cos", "Cos"), "tan": ("tan", "Tan"),
      "sinh": ("sinh", "Sinh"), "cosh": ("cosh", "Cosh"), "tanh": ("tanh", "Tanh")}

# ================= ra: racionais lineares elevados =================
n = 0
for a in [2, 3, 5, -2, Fraction(1,2), Fraction(2,3), Fraction(-3,2), 4]:
    for b in [-3, -1, 1, 2]:
        for p in [1, 2, 3, 4]:
            n += 1
            u, uw = lin(a, b)
            emit("ra", f"{coef((-1)**p * 1)}/({u}^{p})", f"{coef((-1)**p)}/({uw}^{p})")
n = 0
for a, b, c, d in [(2,1,3,-2),(3,-1,2,5),(1,2,-2,3),(5,2,2,-1)]:
    u, uw = lin(a, b); v, vw = lin(c, d)
    n += 1; emit("ra2", f"({u})/({v})", f"({uw})/({vw})")
    n += 1; emit("ra2", f"x/({u}^2)", f"x/({uw}^2)")
    n += 1; emit("ra2", f"x^2/({v}^2)", f"x^2/({vw}^2)")

def fct_wl(r):
    if r < 0: return f"(x+{wl_num(abs(Fraction(r)))})"
    return f"(x-{wl_num(Fraction(r))})" if r != 0 else "x"

# ================= qd: quadráticos (irredutíveis × redutíveis) ==========
qs = [(2,3),(3,2),(4,5),(5,4),(6,7),(3,5),(2,7),(5,2),(7,4)]
for a, b in qs:
    u = f"({a}*x^2+{b})"; w = f"({wl_num(Fraction(a))}*x^2+{wl_num(Fraction(b))})"
    emit("qd1", f"1/{u}", f"1/{w}")                       # 1/(ax²+b) — arctan escalar
    emit("qd1", f"-3/{u}", f"-3/{w}")
    emit("qd1", f"x/{u}", f"x/{w}")                        # substituição log
for a, b, c in [(1,2,5),(2,4,5),(3,2,3),(2,-2,5),(1,4,6),(3,-6,5)]:
    d = b*b - 4*a*c
    u = f"({a}*x^2" + ("+" if b >= 0 else "-") + f"{abs(b)}*x" + ("+" if c >= 0 else "-") + f"{abs(c)})"
    w = f"({wl_num(Fraction(a))}*x^2" + ("+" if b >= 0 else "-") + f"{abs(b)}*x" + ("+" if c >= 0 else "-") + f"{abs(c)})"
    kind = "irr" if d < 0 else ("red" if _is_square(abs(d)* (1 if d>0 else 1)) and d > 0 else "irr") if False else ("irr" if d < 0 else "red")
    emit("qd2-"+kind, f"1/{u}", f"1/{w}")
    emit("qd2-"+kind, f"(2*x+1)/{u}", f"(2*x+1)/{w}")
for a, r1, r2 in [(2,-1,3),(3,2,-2),(1,-3,4),(2,1,Fraction(1,2))]:
    def fct(r):
        if r < 0: return f"(x+{abs(r)})"
        if isinstance(r, Fraction) and r.denominator != 1: return f"(x-{num_dsl(r)})"
        return f"(x-{r})" if r != 0 else "x"
    u = f"({a}*{fct(r1)}*{fct(r2)})"; w = f"({wl_num(Fraction(a))}{fct_wl(r1)}{fct_wl(r2)})"
    emit("qd3-red", f"1/{u}", f"1/{w}")
    emit("qd3-red", f"(x+1)/{u}", f"(x+1)/{w}")

# ================= fc: cúbicos/quarticos fatorados ======================
for r in [1, 2, -1, -2, 3]:
    emit("fc1", f"1/(x^2*(x-{r}))" if r != 0 else "1/x^3", f"1/(x^2*(x-{r}))" if r != 0 else "1/x^3")
    emit("fc1", f"1/(x*(x^2-{r*r}))" if r*r != 1 else "1/(x*(x^2-1))", f"1/(x*(x^2-{r*r}))")
for m in [4, 9, 16]:
    emit("fc2", f"1/(x^4-{m}^2)" if False else f"1/(x^4-{m*m})", f"1/(x^4-{m*m})")   # (x²-m)(x²+m)
    emit("fc2", f"x/(x^4-{m*m})", f"x/(x^4-{m*m})")
for a in [2, 3, 5]:
    emit("fc3", f"1/(x^3+{a}*x)", f"1/(x^3+{a}*x)")       # parciais x(x²+a) irreducível
    emit("fc3", f"1/(x^3-{a}*x^2)", f"1/(x^3-{a}*x^2)")   # x²(x-a)
emit("fc3", "(x^2+4)/(x+2)", "(x^2+4)/(x+2)")
emit("fc3", "(x^3-8)/(x-2)", "(x^3-8)/(x-2)")

# ================= rl: radicais lineares ================================
for a, b in [(2,1),(3,-2),(1,3),(2,-5),(Fraction(1,2),1),(4,1),(5,-3)]:
    u, uw = lin(a, b)
    emit("rl1", f"sqrt{u}", f"Sqrt[{uw}]")
    emit("rl1", f"x*sqrt{u}", f"x*Sqrt[{uw}]")
    emit("rl1", f"x^2*sqrt{u}", f"x^2*Sqrt[{uw}]")
    emit("rl1", f"1/sqrt{u}", f"1/Sqrt[{uw}]")
    emit("rl1", f"({u})^(3/2)", f"({uw})^(3/2)")
for a in [2, 3]:
    u, uw = lin(a, 1)
    emit("rl2", f"sqrt{u}/x", f"Sqrt[{uw}]/x")
    emit("rl2", f"x/sqrt{u}^3", f"x/Sqrt[{uw}]^3")

# ================= cr: radicais circulares (escalas + composição) =======
circ_pairs = [(9,4),(16,9),(25,16),(36,25),(4,9),(9,16)]   # (a², b²) distintos
for a2, b2 in circ_pairs:
    u = f"({a2}-{b2}*x^2)"
    emit("cr1", f"1/sqrt{u}", f"1/Sqrt[{a2}-{b2}*x^2]")
    emit("cr1", f"x/sqrt{u}", f"x/Sqrt[{a2}-{b2}*x^2]")
    emit("cr1", f"sqrt{u}", f"Sqrt[{a2}-{b2}*x^2]")
for a2, b2 in [(4,9),(9,4),(25,4)]:
    u = f"({b2}*x^2-{a2})"
    emit("cr2", f"1/sqrt{u}", f"1/Sqrt[{b2}*x^2-{a2}]")
    emit("cr2", f"x/sqrt{u}", f"x/Sqrt[{b2}*x^2-{a2}]")
for b2, a2 in [(4,9),(9,4),(1,4)]:
    u = f"({b2}*x^2+{a2})"
    emit("cr3", f"1/sqrt{u}", f"1/Sqrt[{b2}*x^2+{a2}]")
    emit("cr3", f"x/sqrt{u}", f"x/Sqrt[{b2}*x^2+{a2}]")
# COMPOSIÇÃO afim DENTRO do circular: c²−(a x+b)²  (fronteira artanh/arcsin deslocada)
for c2, a, b in [(9,2,1),(16,3,-2),(25,2,3),(4,1,2),(9,1,-1),(36,5,2)]:
    u, uw = lin(a, b)
    emit("cr4", f"1/sqrt({c2}-{u}^2)", f"1/Sqrt[{c2}-{uw}^2]")
    emit("cr4", f"1/({c2}-{u}^2)", f"1/({c2}-{uw}^2)")          # artanh deslocado (sem radical)
    emit("cr4", f"({u})/sqrt({c2}-{u}^2)", f"({uw})/Sqrt[{c2}-{uw}^2]")
    emit("cr4", f"1/sqrt({c2}+{u}^2)", f"1/Sqrt[{c2}+{uw}^2]")  # arcsinh deslocado

# ================= ex: exponenciais =====================================
for a, b in [(2,1),(3,-1),(1,2),(-2,1),(Fraction(1,2),-3),(5,2),(-1,-2)]:
    u, uw = lin(a, b)
    emit("ex1", f"exp{u}", f"E^{uw}")
    emit("ex1", f"3*exp{u}", f"3*E^{uw}")
for a in [2, 3, -2, Fraction(3,2)]:
    u, uw = lin(a, 1)
    emit("ex2", f"x*exp{u}", f"x*E^{uw}")
    emit("ex2", f"x^2*exp{u}", f"x^2*E^{uw}")
for base in [2, 3, 5, 10]:
    emit("ex3", f"({base})^(x)", f"{base}^x")                      # regra a^x (grupo 2 do irmão)
    emit("ex3", f"({base})^(2*x+1)", f"({base})^(2*x+1)")
    emit("ex3", f"({base})^(-x)", f"({base})^(-x)")
emit("ex4", "exp(2*x)+exp(3*x)", "E^(2*x)+E^(3*x)")
emit("ex4", "exp(x)*exp(3*x)", "E^x*E^(3*x)")                    # fold de soma de expoentes
emit("ex4", "exp(-x/2)*exp(x/2)", "E^(-x/2)*E^(x/2)")
emit("ex4", "exp(x)^2", "E^x^2" .replace("^2","") + "")  # placeholder corrigido abaixo
out.pop()  # remove o placeholder malformado
emit("ex4", "exp(x)^2", "(E^x)^2")
emit("ex4", "(exp(2*x))^2", "(E^(2*x))^2")

# ================= tg: trigonométricas compostas ========================
for fn in ["sin", "cos"]:
    d, w = FN[fn]
    for a, b in [(2,1),(3,-1),(4,1),(Fraction(1,2),1),(Fraction(2,3),-2),(5,2)]:
        u, uw = lin(a, b)
        emit("tg1", f"{d}{u}", f"{w}[{uw}]")
        emit("tg1", f"{d}{u}^2", f"{w}[{uw}]^2")                  # ângulo-dobro antes de integrar
for a, b in [(2,1),(3,-1),(Fraction(1,2),2)]:
    u, uw = lin(a, b)
    emit("tg2", f"tan{u}", f"Tan[{uw}]")
    emit("tg2", f"tan{u}^2", f"Tan[{uw}]^2")
    emit("tg2", f"tan{u}^3", f"Tan[{uw}]^3")
    emit("tg2", f"1/cos{u}", f"Sec[{uw}]")                        # sec-c composto (BUG-INT g3 analog)
    emit("tg2", f"1/sin{u}", f"Csc[{uw}]")
    emit("tg2", f"1/cos{u}^2", f"Sec[{uw}]^2")
    emit("tg2", f"1/sin{u}^2", f"Csc[{uw}]^2")
    emit("tg2", f"(cos{u}/sin{u})^2", f"Cot[{uw}]^2")
    emit("tg2", f"sin{u}/cos{u}^2", f"Tan[{uw}]*Sec[{uw}]")
    emit("tg2", f"sin{u}/(1+cos{u})", f"Sin[{uw}]/(1+Cos[{uw}])")
    emit("tg2", f"sin{u}/(1-cos{u})", f"Sin[{uw}]/(1-Cos[{uw}])")
# produtos de frequências DISTINTAS (identidade produto→soma prévia)
mixes = [("sin","cos",2,1,3,2),("cos","cos",2,0,5,1),("sin","sin",3,-1,2,1),
         ("sin","sin",2,1,4,-1),("cos","sin",5,2,3,-2),("sin","cos",1,0,3,1)]
for f1,f2,a1,b1,a2,b2 in mixes:
    d1,w1 = FN[f1]; d2,w2 = FN[f2]
    u1,uw1 = lin(a1,b1); u2,uw2 = lin(a2,b2)
    emit("tg3", f"{d1}{u1}*{d2}{u2}", f"{w1}[{uw1}]*{w2}[{uw2}]")
# potências mistas com afins distintos
for f1,f2,a,b,p in [("sin","cos",2,1,2),("cos","sin",3,-2,2),("sin","sin",2,1,3)]:
    d1,w1 = FN[f1]; d2,w2 = FN[f2]
    u,uw = lin(a,b)
    v,vw = lin(a+1 if f1==f2 else a, b-1) if f1==f2 else lin(b,a)   # frequências distintas p/ produto misto
    emit("tg4", f"{d1}{u}^{p}*{d2}{v}", f"{w1}[{uw}]^{p}*{w2}[{vw}]")
for a,b in [(2,1),(3,-1)]:
    u,uw = lin(a,b); v,vw = lin(a+1,b+2)
    d1,w1 = FN["sin"]; d2,w2 = FN["cos"]
    emit("tg4", f"{d1}{u}^2*{d2}{v}", f"{w1}[{uw}]^2*{w2}[{vw}]")

# ================= hy: hiperbólicas compostas ===========================
for fn in ["sinh", "cosh"]:
    d, w = FN[fn]
    for a, b in [(2,1),(3,-1),(Fraction(1,2),1)]:
        u, uw = lin(a, b)
        emit("hy1", f"{d}{u}", f"{w}[{uw}]")
        emit("hy1", f"{d}{u}^2", f"{w}[{uw}]^2")
d,w = FN["tanh"]
for a, b in [(2,1),(1,-1)]:
    u, uw = lin(a, b)
    emit("hy1", f"{d}{u}", f"Tanh[{uw}]")
    emit("hy1", f"{d}{u}^2", f"Tanh[{uw}]^2")
    emit("hy1", f"{d}{u}^3", f"Tanh[{uw}]^3")
for a, b in [(2,1),(1,0)]:
    u, uw = lin(a, b)
    emit("hy2", f"1/cosh{u}", f"Sech[{uw}]")
    emit("hy2", f"1/cosh{u}^2", f"Sech[{uw}]^2")
    emit("hy2", f"1/tanh{u}", f"Coth[{uw}]")
    emit("hy2", f"cosh{u}/sinh{u}", f"Coth[{uw}]")
    emit("hy2", f"tanh{u}/cosh{u}", f"(Tanh[{uw}])/Cosh[{uw}]")
    emit("hy2", f"sinh{u}*cosh{u}", f"Sinh[{uw}]*Cosh[{uw}]")
u,uw = lin(2,1); v,vw = lin(3,-1)
emit("hy3", "sinh(2*x+1)*cosh(3*x-1)", "Sinh[2*x+1]*Cosh[3*x-1]")
emit("hy3", "sinh(x)*cosh(2*x+1)^2", "Sinh[x]*Cosh[2*x+1]^2")

# ================= at: famílias artanh/arctan escaladas =================
for c2, a, b in [(4,2,1),(9,3,1),(16,2,-1),(25,5,2),(9,-2,1),(36,3,-2)]:
    u, uw = lin(a, b)
    emit("at1", f"1/({c2}-{u}^2)", f"1/({c2}-{uw}^2)")           # artanh com escala (fila correção)
    emit("at1", f"1/({u}^2-{c2})", f"1/({uw}^2-{c2})")
    emit("at1", f"({u})/({c2}-{u}^2)", f"({uw})/({c2}-{uw}^2)")
for c2, a, b in [(4,2,1),(9,1,2),(25,3,-1),(4,1,-2)]:
    u, uw = lin(a, b)
    emit("at2", f"1/({c2}+{u}^2)", f"1/({c2}+{uw}^2)")           # arctan deslocado/escalar
    emit("at2", f"2/({c2}+{u}^2)", f"2/({c2}+{uw}^2)")
for a, b in [(3,1),(2,-1),(5,2)]:
    u, uw = lin(a, b)
    emit("at3", f"1/(1+{u}^2)", f"1/(1+{uw}^2)")
    emit("at3", f"x/(1+{u}^2)", f"x/(1+{uw}^2)")

# ================= lg: logaritmos =======================================
for a, b in [(2,1),(3,-2),(1,4),(Fraction(1,2),-1)]:
    u, uw = lin(a, b)
    emit("lg1", f"log{u}", f"Log[{uw}]")
    emit("lg1", f"x*log{u}", f"x*Log[{uw}]")
    emit("lg1", f"log{u}^2", f"Log[{uw}]^2")
for a in [2, 3]:
    emit("lg2", f"log(({a}*x))/x", f"Log[{a}*x]/x")               # partes → elementos
    emit("lg2", f"log(2*x+1)/x^2", f"Log[2*x+1]/x^2" if a == 2 else "Log[3*x-1]/x^2")
emit("lg3", "log(sqrt(2*x+1))", "Log[Sqrt[2*x+1]]")
emit("lg3", "log(3*x+2)-log(x+1)", "Log[3*x+2]-Log[x+1]")
emit("lg3", "x*log(x)^2", "x*Log[x]^2")

# ================= bn: potências fracionárias (isca elementar/non-elementar) =====
for a, b, p, q in [(2,1,3,2),(3,-1,1,3),(1,2,5,2),(2,-3,2,5),(1,1,-1,3),(4,2,4,3),(2,1,1,2)]:
    u, uw = lin(a, b)
    emit("bn1", f"({u})^({num_dsl(Fraction(p,q))})", f"({uw})^({Fraction(p,q)})")
for p, q in [(1,2),(3,2)]:
    emit("bn2", f"x^({num_dsl(Fraction(p,q))})*(2*x+1)", f"x^({Fraction(p,q)})*(2*x+1)")
emit("bn2", "(x^2+1)^(3/2)", "(x^2+1)^(3/2)")                     # base quadrática: dura
emit("bn2", "x*(x^2+4)^(1/2)", "x*(x^2+4)^(1/2)")                 # substituição direta?

# ================= mx: exp×trig com escalas =============================
for a, b, c in [(2,3,1),(1,2,-1),(3,1,2),(1,1,1),(-2,3,-1),(Fraction(1,2),2,0)]:
    le, ew = lin(a, 0)
    lt, tw = lin(b, c)
    f = "sin" if (a+b) % 2 == 0 else "cos"
    d,w = FN[f]
    emit("mx1", f"exp{le}*{d}{lt}", f"E^{ew}*{w}[{tw}]")
emit("mx2", "x*exp(x)*sin(x)", "x*E^x*Sin[x]")
emit("mx2", "exp(-2*x)*sin(3*x+1)", "E^(-2*x)*Sin[3*x+1]")

# ---------------- dedupe contra a tabela campanha -----------------------
# textos da campanha vivem em tmp/campaign/gt_batch.wl (sintaxe WL); normalizamos
# AMBOS os lados WL (sem espacios) — heuristica textural estrutural documentada no doc.
import re as _re
camp_wl = {}
with open("tmp/campaign/gt_batch.wl", encoding="utf-8") as fh:
    txt = fh.read()
for m in _re.finditer(r'"([a-z]+[0-9]+)"\s*->\s*"([^"]*)"', txt):
    camp_wl[m.group(1)] = m.group(2)

def norm_wl(s: str) -> str:
    return "".join(s.split())

camp_norm = {norm_wl(v) for v in camp_wl.values()}
print(f"campanha gt_batch.wl: {len(camp_wl)} formas normalizadas para dedupe")

seen = {}
final = []
dup_local = dup_camp = 0
prefix_map = {}
for fam, dsl, wl in out:
    key = norm_wl(dsl)
    nkey = norm_wl(wl)
    if key in seen or nkey in seen or nkey in camp_norm:
        dup_camp += 1
        continue
    seen[key] = True
    seen[nkey] = True
    prefix_map.setdefault(fam, 0)
    prefix_map[fam] += 1
    nid = f"{fam}{prefix_map[fam]:03d}"
    final.append((nid, fam, dsl, wl))

with open("tmp/fuzzint/frontier.psv", "w", encoding="utf-8") as fh:
    for nid, fam, dsl, wl in final:
        fh.write(f"{nid}|{fam}|{dsl}|{wl}\n")

print(f"total gerado={len(out)} unicxs={len(final)} dup-local={dup_local}")
for fam in sorted(prefix_map): print(f"  {fam}: {prefix_map[fam]}")