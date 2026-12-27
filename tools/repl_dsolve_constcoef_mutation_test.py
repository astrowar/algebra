#!/usr/bin/env python3
"""Mutação de dsolve constcoef homogêneo (REPL -c) — geração por
polinômio característico, não por strings soltas.

Melhorias sobre a versão anterior (casos fixos, checagem só de
substring):
  * GERAÇÃO: cada caso nasce de coeficientes (grau crescente)
    ou de fatores (r-a), (r^2+pr+q), (r-1)^k, r^k — expansão em
    Python com Fraction. Isso produz situações inusitadas sem
    escrever cada EDO à mão: binômios r^n±c, potências (r±1)^n,
    raízes múltiplas mistas, polinômios esparsos (só alguns
    termos), coeficientes fracionários (7/2, escalas 1/2 e 2).
  * FORMAS: derivada D(dep,var,n) E forma aninhada
    D(D(...(dep),var,1),var,1); equação ==0 E forma com lado
    direito (dep-dependente ou sin/var/exp); disfarce do
    coeficiente da dependência cos(0*var)/exp(0*var); termo
    duplicado dentro de D (D(2*dep,var,2)).
  * VALIDAÇÃO: exige conjunto EXATO de constantes {C1..Cn},
    cada uma exatamente uma vez, classe esperada
    (<constcoef>, <parametric-coefficients> ou <direct>),
    variável renomeada presente e nenhum resource-limit/rootof.
  * PINs de recusa legítima: formas que NÃO são a EDO (f^1,
    f(x) sem declarar, `=` simples, sem relação) e coeficiente
    simbólico não suportado — pinam recusas nomeadas, não gaps.

Casos que eram lacunas e agora são CONTRATO (causa raiz
corrigida em src/solver/{solve,ode_exact,cardano_detail}.cpp):
  r^n+1 (n>=4), r^5-1, r^5-32, Φ5, raiz dupla mista em ordem 5,
  r^2·(r-1)·(r^2+4) e a cúbica r^3-2r^2+r-1 (prova de Cardano).

Uso: python3 tools/repl_dsolve_constcoef_mutation_test.py
         [--exe ...] [--only PREFIX] [--strict]
Exit 0 somente se contrato E pins de recusa baterem.
"""
import argparse
import os
import re
import subprocess
import sys
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")

RENAMES = [("f", "x"), ("g", "t"), ("q", "u"), ("z", "s")]


def run(exe, command, timeout=30.0):
    try:
        proc = subprocess.run([exe, "-c", command], capture_output=True, text=True,
                              timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n") + proc.stderr.replace("\r\n", "\n")


# ---------- geração de equações a partir de coeficientes ----------

def fmt_num(c):
    c = Fraction(c)
    return str(c.numerator) if c.denominator == 1 else f"{c.numerator}/{c.denominator}"


def nested_deriv(dep, var, k):
    expr = dep
    for _ in range(k):
        expr = f"D({expr},{var},1)"
    return expr


def render_term(coeff_abs, k, dep, var, nested=False, disguise=None):
    if k == 0:
        if disguise:
            base = f"{disguise}(0*{var})*{dep}"
            return base if coeff_abs == 1 else f"{fmt_num(coeff_abs)}*{base}"
        return dep if coeff_abs == 1 else f"{fmt_num(coeff_abs)}*{dep}"
    deriv = nested_deriv(dep, var, k) if nested else f"D({dep},{var},{k})"
    return deriv if coeff_abs == 1 else f"{fmt_num(coeff_abs)}*{deriv}"


def render_sum(coeffs, dep, var, nested=False, disguise=None):
    parts = []
    for k, c in enumerate(coeffs):
        if Fraction(c) == 0:
            continue
        parts.append(("+", render_term(abs(Fraction(c)), k, dep, var, nested, disguise))
                     if c > 0 else ("-", render_term(abs(Fraction(c)), k, dep, var, nested, disguise)))
    if not parts:
        return "0"
    out = parts[0][1] if parts[0][0] == "+" else f"-{parts[0][1]}"
    for sign, term in parts[1:]:
        out += f" {sign} {term}"
    return out


def eq_from_coeffs(coeffs, dep, var, *, nested=False, disguise=None, scale=1):
    coeffs = [Fraction(c) * Fraction(scale) for c in coeffs]
    return f"{render_sum(coeffs, dep, var, nested, disguise)}==0"


def eq_sides(lhs_coeffs, rhs_coeffs, dep, var):
    return f"{render_sum(lhs_coeffs, dep, var)}=={render_sum(rhs_coeffs, dep, var)}"


# ---------- expansão de fatores (grau crescente) ----------

def poly_mul(a, b):
    out = [Fraction(0)] * (len(a) + len(b) - 1)
    for i, x in enumerate(a):
        for j, y in enumerate(b):
            out[i + j] += Fraction(x) * Fraction(y)
    return out


def factor_linear(a):            # (r - a)
    return [Fraction(-a), Fraction(1)]


def factor_quadratic(p, q):      # (r^2 + p r + q)
    return [Fraction(q), Fraction(p), Fraction(1)]


def factor_power_r(k):           # r^k
    return [Fraction(0)] * k + [Fraction(1)]


def expand_factors(*factors):
    poly = [Fraction(1)]
    for f in factors:
        poly = poly_mul(poly, f)
    return poly


def binomial(n, c, sign):
    """r^n + sign*c (sign=+1 -> r^n+c; sign=-1 -> r^n-c)."""
    coeffs = [Fraction(0)] * (n + 1)
    coeffs[0] = Fraction(sign * c)
    coeffs[n] = Fraction(1)
    return coeffs


# ---------- verificações ----------

def constants_in(out):
    return [m.group(0) for m in re.finditer(r"(?<![A-Za-z0-9])C\d+(?![0-9])", out)]


def check_exact(problems, label, exe, command, order, var, cls="<constcoef>"):
    rc, out = run(exe, command)
    found = constants_in(out)
    ok = (rc == 0 and "[exato]" in out and cls in out
          and "resource-limit" not in out and "rootof" not in out
          and sorted(found, key=lambda s: int(s[1:])) == [f"C{k}" for k in range(1, order + 1)]
          and var in out)
    print(f"{'PASS' if ok else 'FAIL'} {label}: {command} -> rc={rc} out={out.strip()!r}")
    if not ok:
        problems.append(f"{label}: {command}: esperado [exato] {cls} com C1..C{order} "
                        f"exatamente uma vez em {var}, obtido rc={rc} out={out.strip()!r}")


def check_pin(problems, label, exe, command, kind, strict):
    """kind='gap' (espera resource-limit) ou 'refuse' (espera literal)."""
    rc, out = run(exe, command)
    if kind == "gap":
        ok = rc != 0 and "<resource-limit>" in out
        want = "resource-limit"
    else:
        want = kind  # literal de recusa esperado, ex. <coefficient_unsupported_form>
        ok = rc != 0 and want in out and "[exato]" not in out
    print(f"{'PIN' if ok else 'CHANGED'} {label}: {command} -> rc={rc} out={out.strip()!r}")
    if strict and kind == "gap":
        # --strict só aperta lacunas (gap): recusa pinada continua
        # comportamento correto e NÃO pode virar falha.
        if ok:
            problems.append(f"{label}: {command}: --strict: lacuna ainda presente "
                            f"(esperado {want} por enquanto).")
        else:
            print(f"  (strict: lacuna resolvida/mudou — rc={rc}, esperado {want})")
    elif not ok:
        problems.append(f"{label}: {command}: pin quebrou (esperado {want}, "
                        f"rc={rc} out={out.strip()!r}) — promover ao contrato se resolver.")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="", help="so casos cujo rotulo comeca com PREFIX")
    ap.add_argument("--strict", action="store_true",
                help="reservado: lacunas resolvidas viraram contrato (sem efeito)")
    args = ap.parse_args()
    problems = []

    def wanted(label):
        return not args.only or label.startswith(args.only)

    def exact(label, coeffs, dep="f", var="x", **kw):
        if wanted(label):
            check_exact(problems, label, args.exe,
                        f"dsolve({eq_from_coeffs(coeffs, dep, var, **kw)},{dep},{var})",
                        len(coeffs) - 1, var)

    def gap(label, coeffs, dep="f", var="x", **kw):
        if wanted(label):
            check_pin(problems, label, args.exe,
                      f"dsolve({eq_from_coeffs(coeffs, dep, var, **kw)},{dep},{var})",
                      "gap", args.strict)

    # --- Binômios r^n - c (fecham: raízes em fatores simples) ---
    for n, c in [(2, 1), (3, 1), (4, 1), (4, 4), (6, 1)]:
        exact(f"binomio-menos-{n}-{c}", binomial(n, c, -1))

    # --- Binômios r^n + c (fecham só n<=3) ---
    for n in (2, 3):
        exact(f"binomio-mais-{n}", binomial(n, 1, +1))
    for n in (4, 5, 6):
        exact(f"binomio-mais-{n}", binomial(n, 1, +1))
    exact("binomio-menos-5-1", binomial(5, 1, -1))
    exact("binomio-menos-5-32", binomial(5, 32, -1))

    # --- Potências (r±1)^n ---
    for n in range(2, 6):
        exact(f"potencia-rmenos1-{n}", expand_factors(*[factor_linear(1)] * n))
        exact(f"potencia-rmais1-{n}", expand_factors(*[factor_linear(-1)] * n))

    # --- Fatorados distintos / com pares conjugados ---
    exact("fator-ord5-raizes-racionais",
          expand_factors(factor_linear(1), factor_linear(2), factor_linear(3),
                         factor_linear(-1), factor_linear(4)))
    exact("fator-ord5-pares",
          expand_factors(factor_linear(1), factor_quadratic(0, 1), factor_quadratic(0, 4)))
    exact("fator-ord5-radicais",
          expand_factors(factor_quadratic(0, -3), factor_quadratic(0, -1), factor_linear(2)))
    exact("fator-ord5-tripla-par",
          expand_factors(factor_quadratic(2, 2), *([factor_linear(1)] * 3)))
    exact("fator-ord4-par-dupla", expand_factors(factor_quadratic(0, 1), factor_quadratic(0, 1)))
    exact("fator-ord3-algumas-ones", [1, 1, 1, 1])  # (r+1)(r^2+1)
    # Lacunas fatoradas: raiz dupla mista / r^2·(r-1)·(r^2+4) / Φ5
    exact("fator-ord5-dupla-mista",
          expand_factors(factor_linear(1), factor_linear(1), factor_quadratic(0, 1), factor_linear(3)))
    exact("fator-ord5-r2", expand_factors(factor_power_r(2), factor_linear(1), factor_quadratic(0, 4)))
    exact("phi5-ord4", [1, 1, 1, 1, 1])
    exact("cubica-sem-raiz-racional", [Fraction(-1), Fraction(1), Fraction(-2), Fraction(1)])

    # --- Esparsos (termos faltando) ---
    exact("esparso-ord3-r3-r2", [0, -1, 0, 1])
    exact("esparso-ord3-r3-r", [0, 1, 0, 1])
    exact("esparso-ord3-r3-2r2-r", [0, 1, -2, 1])
    exact("esparso-ord4-r4-2r2-1", [1, 0, 2, 0, 1])
    exact("esparso-ord5-todas-ones", [1, 1, 1, 1, 1, 1])

    # --- Coeficientes fracionários / escalas ---
    exact("fracion-ord2-7/2", [2, Fraction(-7, 2), 1])
    exact("fracion-ord2-7/2-escala-1/2", [2, Fraction(-7, 2), 1], scale=Fraction(1, 2))
    exact("escala-2-ord2", [1, 0, 1], scale=2)

    # --- Renomeações em famílias geradas ---
    for dep, var in RENAMES[1:]:
        exact(f"rename-binomio-ord3-{dep}-{var}", binomial(3, 1, -1), dep, var)
        exact(f"rename-fator-ord5-{dep}-{var}",
              expand_factors(factor_linear(1), factor_linear(2), factor_linear(3),
                             factor_linear(-1), factor_linear(4)), dep, var)

    # --- Formas: aninhada, disfarce, D(2*dep), troca de termos ---
    exact("forma-aninhada-ord2", [1, 0, 1], nested=True)
    exact("forma-aninhada-ord3-tripla", expand_factors(*([factor_linear(1)] * 3)), nested=True)
    exact("forma-disfarce-cos", [1, 0, 1], disguise="cos")
    exact("forma-disfarce-exp", [1, 0, 1], disguise="exp")
    if wanted("forma-D-2dep"):
        check_exact(problems, "forma-D-2dep", args.exe,
                    "dsolve(D(2*f,x,2)+2*f==0,f,x)", 2, "x")
    if wanted("forma-troca-termos"):
        check_exact(problems, "forma-troca-termos", args.exe,
                    "dsolve(f+D(f,x,2)==0,f,x)", 2, "x")

    # --- Lado direito (não-homogêneo e dependência no RHS) ---
    def sides(label, lhs, rhs, order):
        if wanted(label):
            check_exact(problems, label, args.exe,
                        f"dsolve({eq_sides(lhs, rhs, 'f', 'x')},f,x)", order, "x")
    if wanted("rhs-sin"):
        check_exact(problems, "rhs-sin", args.exe, "dsolve(D(f,x,2)+f==sin(x),f,x)", 2, "x")
    if wanted("rhs-x"):
        check_exact(problems, "rhs-x", args.exe, "dsolve(D(f,x,2)+f==x,f,x)", 2, "x")
    if wanted("rhs-exp"):
        check_exact(problems, "rhs-exp", args.exe, "dsolve(D(f,x,2)+2*D(f,x,1)+f==exp(x),f,x)", 2, "x")
    sides("rhs-dependencia", [0, 0, 1], [2, -3, 0], 2)  # D^2 == -3D + 2f

    # --- Classes vizinhas: paramétricas e direta degenerada ---
    if wanted("param-k2"):
        check_exact(problems, "param-k2", args.exe,
                    "dsolve(D(f,x,2)+k^2*f==0,f,x)", 2, "x", cls="<parametric-coefficients>")
    if wanted("param-sqrt2"):
        check_exact(problems, "param-sqrt2", args.exe,
                    "dsolve(D(f,x,2)+sqrt(2)*f==0,f,x)", 2, "x", cls="<parametric-coefficients>")
    if wanted("param-k"):
        check_exact(problems, "param-k", args.exe,
                    "dsolve(D(f,x,2)+k*f==0,f,x)", 2, "x", cls="<parametric-coefficients>")
    if wanted("degenerado-direct"):
        check_exact(problems, "degenerado-direct", args.exe,
                    "dsolve(D(f,x,2)+0*f==0,f,x)", 2, "x", cls="<direct>")

    # --- Recusa pinada: coeficiente simbólico em forma não suportada ---
    if wanted("recusa-coef-simbolico"):
        check_pin(problems, "recusa-coef-simbolico", args.exe,
                  "dsolve(D(f,x,2)+k^2*D(f,x,1)+k*f==0,f,x)",
                  "<coefficient_unsupported_form>", args.strict)

    # --- Parser: a MESMA EDO (D^2+f==0) reescrita em formas diferentes ---
    # Contrato: todas as formas abaixo devem publicar a mesma família
    # (checagem estrutural idêntica: [exato] <constcoef>, C1,C2, var).
    for label, cmd in [
        ("parser-espacos", "dsolve( D( f , x , 2 ) + f == 0 , f , x )"),
        ("parser-coef-1", "dsolve(D(f,x,2)+1*f==0,f,x)"),
        ("parser-coef-1.0", "dsolve(D(f,x,2)+1.0*f==0,f,x)"),
        ("parser-unario", "dsolve(-f-D(f,x,2)==0,f,x)"),
        ("parser-disfarce-x-x-1", "dsolve(D(f,x,2)+(x-x+1)*f==0,f,x)"),
        ("parser-pow-2-1", "dsolve(2^(1)*D(f,x,2)+2^(1)*f==0,f,x)"),
        ("parser-rhs-0.0", "dsolve(D(f,x,2)+f==0.0,f,x)"),
        ("parser-parenteses", "dsolve((D(f,x,2)+f)==0,f,x)"),
    ]:
        if wanted(label):
            check_exact(problems, label, args.exe, cmd, 2, "x")
    if wanted("parser-maiusculas"):
        check_exact(problems, "parser-maiusculas", args.exe,
                    "dsolve(D(F,X,2)+F==0,F,X)", 2, "X")
    if wanted("parser-2-args"):
        check_exact(problems, "parser-2-args", args.exe,
                    "dsolve(D(y,x,2)+y==0,y)", 2, "x")
    # Pins de recusa do parser/classificador (formas que NÃO são a EDO):
    for label, cmd, literal in [
        ("parser-pin-f-1", "dsolve(D(f,x,2)+f^1==0,f,x)", "<nonlinear_dependent_term>"),
        ("parser-pin-f-x-sem-declare", "dsolve(D(f(x),x,2)+f(x)==0,f,x)", "unknown function name"),
        ("parser-pin-igual-simples", "dsolve(D(f,x,2)+f=0,f,x)", "use '==' for equations"),
        ("parser-pin-sem-relacao", "dsolve(D(f,x,2)+f,f,x)", "<dsolve_equation_form_requires_relation>"),
    ]:
        if wanted(label):
            check_pin(problems, label, args.exe, cmd, literal, args.strict)

    if problems:
        print(f"\n{len(problems)} caso(s) FALHOU(aram):")
        for p in problems:
            print(" -", p)
        return 1
    print(f"\nContrato de mutação OK ({'strict' if args.strict else 'pins conferidos'}).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
