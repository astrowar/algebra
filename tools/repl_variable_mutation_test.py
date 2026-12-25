#!/usr/bin/env python3
"""Mutação de VARIÁVEIS no REPL: caça captura de variável (default x/y).

Classe de bug medida: `dsolve(D(F,rho)==..., F)` publicava família em `x`
(o nó Derivative não guarda a variável e a porta defaultava para x); a forma
por-classe (`dsolve(direct, t^2, 1)`) fazia o mesmo. O resíduo fecha de forma
auto-consistente com a variável ERRADA — só a mutação de nome expõe.

Estratégia: para cada família, renomear a variável independente (e, quando
aplicável, a dependente) por um conjunto de nomes e exigir que o resultado
USE o nome mutado e NUNCA o default capturado (x/y) quando o nome difere.
Controles negativos garantem que o oráculo discrimina.

Uso: python3 tools/repl_variable_mutation_test.py [--exe ...] [--only PREFIX]
Exit 0 somente se nenhum caso falhar.
"""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")

VARS = ["x", "t", "rho", "u", "s", "v", "w", "F", "z", "k", "n"]


def run(exe, command, timeout):
    try:
        proc = subprocess.run([exe, "-c", command], capture_output=True, text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n") + proc.stderr.replace("\r\n", "\n")


def expect(problems, label, exe, command, must_contain, must_not_contain=(), timeout=30.0):
    rc, out = run(exe, command, timeout)
    if rc != 0:
        problems.append(f"{label}: {command}: rc={rc} (esperado sucesso) out={out.strip()!r}")
        return
    for needle in must_contain:
        if needle not in out:
            problems.append(f"{label}: {command}: esperado {needle!r} em {out.strip()!r}")
    for needle in must_not_contain:
        # 'x'/'y' como SÍMBOLO: fronteira de palavra (evita casar 'nonzero', 'exp', ...)
        if re.search(rf"(?<![A-Za-z0-9_]){re.escape(needle)}(?![A-Za-z0-9_])", out):
            problems.append(f"{label}: {command}: CAPTURA — {needle!r} aparece indevidamente em {out.strip()!r}")


def expect_refuse(problems, label, exe, command, timeout=30.0):
    rc, _out = run(exe, command, timeout)
    if rc == 0:
        problems.append(f"{label}: {command}: esperado recusa, obtido sucesso")


def check_rename_families(exe):
    """diff/intg/lim/taylor/solve: renomear a variável preserva a forma."""
    problems = []
    for v in VARS:
        expect(problems, f"diff-{v}", exe, f"diff({v}^3, {v})", [f"3 * {v}^2"])
        expect(problems, f"intg-{v}", exe, f"intg({v}^2, {v})", [f"1/3 * {v}^3"])
        expect(problems, f"taylor-{v}", exe, f"taylor(exp({v}), {v}, 0, 3)",
               [f"1 + {v} + 1/2 * {v}^2"])
        expect(problems, f"solve-{v}", exe, f"solve({v}^2-1==0, {v})", [f"{v}=-1", f"{v}=1"])
    for v in ["t", "rho", "u", "s"]:
        expect(problems, f"lim-{v}", exe, f"lim(sin({v})/{v}, {v}, 0)", ["1"])
        expect(problems, f"lim-exp-{v}", exe, f"lim((1+{v})^(1/{v}), {v}, 0)", ["e"])
    # cruzamento: derivar em relação à OUTRA variável não captura a primeira
    expect(problems, "diff-cross-y", exe, "diff(x^2*y, y)", ["[exato] x^2"],
           ["2 * x * y"])
    expect(problems, "diff-cross-x", exe, "diff(x^2*y, x)", ["2 * x * y"],
           ["[exato] x^2"])
    expect(problems, "intg-cross-x", exe, "intg(x*y, x)", ["1/2 * y * x^2"],
           ["1/2 * x * y^2"])
    expect(problems, "intg-cross-y", exe, "intg(x*y, y)", ["1/2 * x * y^2"],
           ["1/2 * y * x^2"])
    return problems


def check_dsolve_equation(exe):
    """dsolve por equação: variável independente e dependente renomeáveis."""
    problems = []
    for v in VARS:
        # dependente y, independente mutada: resultado deve usar VAR, não x
        banned = ["cos(x)", "sin(x)"] if v != "x" else []
        expect(problems, f"dsolve-eq-{v}", exe, f"dsolve(D(y,{v},2)+y==0, y)",
               [f"cos({v})", f"sin({v})"], banned)
        # dependente mutada, independente x
        expect(problems, f"dsolve-dep-{v}", exe, f"dsolve(D({v},x,2)+{v}==0, {v})",
               [f"cos(x)", f"sin(x)"])
    # dependente e independente TROCADAS: x dependente de y (bug clássico)
    expect(problems, "dsolve-swap", exe, "dsolve(D(x,y,2)+x==0, x)",
           ["cos(y)", "sin(y)"], ["cos(x)", "sin(x)"])
    expect(problems, "dsolve-swap-linear", exe, "dsolve(D(x,y)==x*y, x)",
           ["exp(1/2 * y^2)"], ["exp(1/2 * x^2)"])
    expect(problems, "dsolve-linear-t", exe, "dsolve(D(y,t)==t*y, y)",
           ["exp(1/2 * t^2)"], ["exp(1/2 * x^2)"])
    return problems


def check_dsolve_classes(exe):
    """Forma por-classe: inferência conservadora (único símbolo livre)."""
    problems = []
    for v in ["t", "rho", "u", "s"]:
        expect(problems, f"direct-{v}", exe, f"dsolve(direct, {v}^2, 1)",
               [f"1/3 * {v}^3"], ["* x"])
        expect(problems, f"direct-sin-{v}", exe, f"dsolve(direct, sin({v}), 2)",
               [f"- sin({v})"], [f"sin(x)"])
        expect(problems, f"linear-{v}", exe, f"dsolve(linear, 1/{v}, 1)",
               [f"{v}^(-1) * (1/2 * {v}^2 + C1)"], [f"x^"])
        expect(problems, f"constcoef-{v}", exe, f"dsolve(constcoef, [1, 0, 1], sin({v}))",
               [f"cos({v})", f"sin({v})"], ["cos(x)", "sin(x)"])
    expect(problems, "separable-renamed", exe, "dsolve(separable, t, 1/u)",
           ["1/2 * u^2==1/2 * t^2 + C1"], ["x", "y"])
    expect(problems, "separable-xy", exe, "dsolve(separable, x, 1/y)",
           ["1/2 * y^2==1/2 * x^2 + C1"])
    expect(problems, "bernoulli-renamed", exe, "dsolve(bernoulli, 2*t, t, 2)",
           ["exp(t^2)"], ["exp(x"])
    expect(problems, "exact-renamed", exe, "dsolve(exact, 2*t, 2*u, t, u)",
           ["u^2 + t^2==C1"], ["x", "y"])
    expect(problems, "exact-renamed2", exe, "dsolve(exact, t, u, t, u)",
           ["1/2 * (u^2 + t^2)==C1"], ["x", "y"])
    # argumento explícito continua vencendo a inferência
    expect(problems, "direct-explicit", exe, "dsolve(direct, t^2, 1, t)",
           ["1/3 * t^3"])
    expect(problems, "constcoef-explicit", exe, "dsolve(constcoef, [1, 0, 1], sin(t), t)",
           ["cos(t)"])
    # homog: F(v) é em v por definição; variável independente default x é correto
    expect(problems, "homog-v", exe, "dsolve(homog, (1+v^2)/v)",
           ["(y * x^(-1))^2"])
    return problems


def check_ndsolve_and_sums(exe):
    """ndsolve (dependente/independente renomeáveis) e índices de soma."""
    problems = []
    for dep, ind in [("y", "t"), ("z", "s"), ("F", "rho"), ("u", "v"), ("w", "x")]:
        rc, out = run(exe, f"ndsolve({dep}, {dep}, {ind}, 0, 1, 1)", 30.0)
        if rc != 0 or "list(list(0,1)" not in out:
            problems.append(f"ndsolve-{dep}-{ind}: rc={rc} out={out.strip()!r}")
            continue
        pairs = re.findall(r"list\((-?\d+(?:/\d+)?),(-?\d+(?:/\d+)?)\)", out)
        if not pairs or abs(float(pairs[-1][0]) - 1.0) > 1e-9:
            problems.append(f"ndsolve-{dep}-{ind}: último nó não é x=1: {out.strip()!r}")
        else:
            last = parse_rational(pairs[-1][1])
            if last is None or abs(last - 2.718281828) > 1e-4:
                problems.append(f"ndsolve-{dep}-{ind}: y(1)={last} esperado ~e")
    for idx in ["k", "j", "n", "i", "m", "q", "r"]:
        expect(problems, f"sum-{idx}", exe, f"sum({idx}^2, {idx}, 1, 3)", ["[exato] 14"])
        expect(problems, f"product-{idx}", exe, f"product({idx}, {idx}, 1, 4)", ["[exato] 24"])
    # índice colide com variável da expressão: sum de x^2 sobre x (não captura)
    expect(problems, "sum-x", exe, "sum(x^2, x, 1, 3)", ["[exato] 14"])
    return problems


def parse_rational(text):
    m = re.search(r"(-?\d+)(?:/(\d+))?", text)
    if not m:
        return None
    return int(m.group(1)) / int(m.group(2)) if m.group(2) else float(m.group(1))


def check_multivar_and_charpoly(exe):
    """grad/jac/hess e charpoly com listas de variáveis renomeadas."""
    problems = []
    expect(problems, "grad-renamed", exe, "grad(t^2*s, [t, s])",
           ["list(2 * t * s,t^2)"])
    expect(problems, "grad-renamed2", exe, "grad(rho^2*z, [rho, z])",
           ["list(2 * rho * z,rho^2)"])
    expect(problems, "jac-renamed", exe, "jac([t^2, s^2], [t, s])",
           ["list(list(2 * t,0),list(0,2 * s))"])
    expect(problems, "hess-renamed", exe, "hess(t^2*s, [t, s])",
           ["list(list(list(2 * s,2 * t),list(2 * t,0))"])
    for v in ["t", "s", "rho", "u"]:
        expect(problems, f"charpoly-{v}", exe, f"charpoly([[1,2],[3,4]], {v})",
               [f"({v} - 5) * {v} - 2"], ["(x - 5)"] if v != "x" else [])
    return problems


def check_capture_controls(exe):
    """Controles negativos: formas que CAPTURARIAM se o default vazasse."""
    problems = []
    # direct em t NÃO pode aparecer como t^2 * x (bug original)
    rc, out = run(exe, "dsolve(direct, t^2, 1)", 30.0)
    if "* x" in out or "1/3 * t^3" not in out:
        problems.append(f"capture-control direct-t: {out.strip()!r}")
    # D(F,rho) sem 3o argumento NÃO pode integrar em x
    rc, out = run(exe, "dsolve(D(F,rho) == rho/(rho^2+1)^(3/2), F)", 30.0)
    if "* x" in out or "-(rho^2 + 1)^(-1/2)" not in out:
        problems.append(f"capture-control D(F,rho): {out.strip()!r}")
    # linear 1/t NÃO pode resolver em x (seria o caso 1/x, solução diferente)
    rc, out = run(exe, "dsolve(linear, 1/t, 1)", 30.0)
    if "t^(-1)" not in out:
        problems.append(f"capture-control linear-1/t: {out.strip()!r}")
    return problems


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    def selected(prefix):
        return not args.only or prefix.startswith(args.only)

    failures = 0
    total = 0
    for name, fn in [("rename", check_rename_families),
                     ("dsolve_eq", check_dsolve_equation),
                     ("dsolve_class", check_dsolve_classes),
                     ("ndsolve_sums", check_ndsolve_and_sums),
                     ("multivar", check_multivar_and_charpoly),
                     ("controls", check_capture_controls)]:
        if not selected(name):
            continue
        total += 1
        problems = fn(args.exe)
        if problems:
            failures += 1
            print(f"FALHOU {name}: " + "; ".join(problems))
        else:
            print(f"ok {name}")
    print(f"\n{total - failures}/{total} grupos de mutação de variáveis passaram")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
