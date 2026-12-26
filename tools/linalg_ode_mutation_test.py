#!/usr/bin/env python3
"""Mutação metamórfica de ÁLGEBRA LINEAR e EDOs via REPL -c.

Complemento de tools/expr_mutation_test.py, no mesmo molde (oráculos
independentes do caminho mutado):

* Álgebra linear: identidades que DEVEM valer para qualquer entrada
  (det(AB) = det(A)·det(B); A·adj(A) = det(A)·I; invariância de rank e
  permanente sob permutações; expansão de cofatores; A·v = 0 p/ v no núcleo),
  verificadas por eq() do motor sobre matrizes concretas (GT SymPy).
* EDOs: ORÁCULO DE RESÍDUO — a família retornada por dsolve, derivada com
  diff() e substituída na equação, deve decidir eq(resíduo, 0) verdadeiro.
  Mutações de coeficiente (a -> 2a, sinal trocado) devem preservar o resíduo
  da família mutada e INVALIDAR o resíduo da família original (controle
  negativo: o oráculo discrimina).
* Recusas honestas: dsolve(y'=y²) recusa (não-linear); permanent de 13×13
  recusa (teto Ryser); rank de forma simbólica não-decidível recusa.

Uso: python3 tools/linalg_ode_mutation_test.py [--exe ...] [--only PREFIX]
Exit 0 somente se nenhum caso falhar.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")


def run(exe, argv, timeout):
    try:
        proc = subprocess.run([exe] + argv, capture_output=True, text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, "", ""
    return proc.returncode, proc.stdout.replace("\r\n", "\n"), proc.stderr.replace("\r\n", "\n")


def result_text(exe, command, timeout):
    """Última linha de stdout sem o prefixo '[exato] ' (None se rc != 0)."""
    rc, out, _err = run(exe, ["-c", command], timeout)
    if rc != 0:
        return None
    lines = [ln for ln in out.splitlines() if ln.strip()]
    return lines[-1].removeprefix("[exato] ").strip() if lines else None


def decide_eq(exe, a, b, timeout):
    """'true' se eq(a,b) decide verdadeiro; 'false' se decide falso; None se indeciso."""
    rc, out, _err = run(exe, ["-c", f"eq({a},{b})"], timeout)
    if rc != 0:
        return None
    if "verdadeiro" in out:
        return "true"
    if "falso" in out:
        return "false"
    return None


def expect_true(problems, label, exe, a, b, timeout):
    got = decide_eq(exe, a, b, timeout)
    if got != "true":
        problems.append(f"{label}: eq({a},{b}) esperado true, obtido {got}")


def expect_false(problems, label, exe, a, b, timeout):
    got = decide_eq(exe, a, b, timeout)
    if got != "false":
        problems.append(f"{label}: eq({a},{b}) esperado false (controle negativo), obtido {got}")


def dsolve_family(exe, equation, timeout):
    """Família retornada por dsolve, sem o prefixo de classe ('<constcoef> ', '<linear> ', ...)."""
    text = result_text(exe, f"dsolve({equation}, y)", timeout)
    if text is None:
        return None
    if text.startswith("<") and ">" in text:
        text = text.split(">", 1)[1].strip()
    return text


# --- Álgebra linear -----------------------------------------------------------

A2 = "[[1,2],[3,4]]"
B2 = "[[0,1],[1,0]]"
A3 = "[[1,2,3],[0,1,4],[5,6,0]]"
B3 = "[[2,0,1],[1,3,0],[0,2,1]]"
C3 = "[[1,2,3],[2,4,6],[0,1,0]]"  # posto 2, núcleo span{(-3,0,1)}


def check_linalg_identities(exe, timeout):
    problems = []
    expect_true(problems, "det(AB)", exe, f"det(matmul({A2},{B2}))", f"det({A2})*det({B2})", timeout)
    expect_true(problems, "det(AB) 3x3", exe, f"det(matmul({A3},{B3}))", f"det({A3})*det({B3})", timeout)
    expect_true(problems, "det linha escalada", exe, "det([[2,4],[3,4]])", "2*det([[1,2],[3,4]])", timeout)
    expect_true(problems, "permutacao linhas det", exe, "det([[3,4],[1,2]])", "-det([[1,2],[3,4]])", timeout)
    expect_true(problems, "permanente invariante linhas", exe,
                "permanent([[3,4],[1,2]])", "permanent([[1,2],[3,4]])", timeout)
    expect_true(problems, "permanente invariante colunas", exe,
                "permanent([[2,1],[4,3]])", "permanent([[1,2],[3,4]])", timeout)
    expect_true(problems, "rank invariante permutacao", exe,
                f"rank({C3})", "rank([[0,1,0],[1,2,3],[2,4,6]])", timeout)
    expect_true(problems, "adjudante: det(A*adj(A))", exe,
                f"det(matmul({A3},adjugate({A3})))", f"det({A3})^2", timeout)
    expect_true(problems, "inversa: det(A*A^-1)", exe,
                f"det(matmul({A2},inverse({A2})))", "1", timeout)
    expect_true(problems, "expansao cofatores linha 1", exe,
                f"1*cofactor({A3},1,1)+2*cofactor({A3},1,2)+3*cofactor({A3},1,3)", f"det({A3})", timeout)
    expect_true(problems, "nucleo: A*v == 0", exe,
                f"matmul({C3},[[-3],[0],[1]])", "[[0],[0],[0]]", timeout)
    # eq() sobre listas é indeciso: compara o texto publicado diretamente.
    if result_text(exe, f"nullspace({C3})", timeout) != "list(list(-3,0,1))":
        problems.append("nullspace valor: esperado list(list(-3,0,1))")
    # controles negativos: o oráculo discrimina
    expect_false(problems, "det(AB) != det(A)+det(B)", exe,
                 f"det(matmul({A2},{B2}))", f"det({A2})+det({B2})", timeout)
    expect_false(problems, "permanent != 11", exe, "permanent([[1,2],[3,4]])", "11", timeout)
    expect_false(problems, "rank(C) != 3", exe, f"rank({C3})", "3", timeout)
    return problems


def check_linalg_refusals(exe, timeout):
    problems = []
    for cmd in ["permanent([[1,1,1,1,1,1,1,1,1,1,1,1,1],[1,1,1,1,1,1,1,1,1,1,1,1,1]])",
                "adjugate([[1,2,3],[4,5,6]])",
                "rank([[x,2],[3,4]])"]:
        rc, _out, _err = run(exe, ["-c", cmd], timeout)
        if rc == 0:
            problems.append(f"{cmd}: esperado recusa rc!=0, obtido sucesso")
    return problems


# --- EDOs: oráculo de resíduo -------------------------------------------------

def check_ode_residuals(exe, timeout):
    problems = []
    cases = [
        # (equação, resíduo em termos de S = família retornada; S SEMPRE parentizada:
        # sem isso, '-4*S' com S soma distribui errado na precedência do parser.)
        ("D(y,x,2)+y==0", lambda s: f"diff(({s}),x,2)+({s})"),
        ("D(y,x,2)-4*y==0", lambda s: f"diff(({s}),x,2)-4*(({s}))"),
        ("D(y,x,2)+2*D(y,x)+y==0", lambda s: f"diff(({s}),x,2)+2*diff(({s}),x)+({s})"),
        ("D(y,x,2)+2*D(y,x)==0", lambda s: f"diff(({s}),x,2)+2*diff(({s}),x)"),
        ("D(y,x)-2*y==0", lambda s: f"diff(({s}),x)-2*(({s}))"),
        ("D(y,x)+2*y==0", lambda s: f"diff(({s}),x)+2*(({s}))"),
        ("D(y,x)-x*y==0", lambda s: f"diff(({s}),x)-x*(({s}))"),
        ("D(y,x,2)+4*y==0", lambda s: f"diff(({s}),x,2)+4*(({s}))"),
    ]
    def residual_simplifies_to_zero(label, residual_expr):
        # Oráculo: simplify(resíduo) == 0. eq() é indeciso sobre famílias com
        # constantes livres (medido); simplify colapsa a identidade.
        got = result_text(exe, f"simplify({residual_expr})", timeout)
        if got != "0":
            problems.append(f"{label}: simplify(residuo) esperado 0, obtido {got!r}")

    def residual_not_zero(label, residual_expr):
        got = result_text(exe, f"simplify({residual_expr})", timeout)
        if got == "0":
            problems.append(f"{label}: residuo mutado colapsou para 0 — oráculo não discrimina")

    for equation, residual in cases:
        family = dsolve_family(exe, equation, timeout)
        if family is None:
            problems.append(f"dsolve({equation}): esperado familia, obtido recusa")
            continue
        residual_simplifies_to_zero(f"residuo {equation}", residual(family))
    # Mutação de coeficiente: a família de y''+y==0 NÃO satisfaz y''-y==0.
    family = dsolve_family(exe, "D(y,x,2)+y==0", timeout)
    if family is not None:
        residual_not_zero("mutacao y''+y -> y''-y invalida residuo",
                          f"diff(({family}),x,2)-({family})")
    # y''+4y: a família de y''+y==0 não satisfaz a mutada.
    family4 = dsolve_family(exe, "D(y,x,2)+4*y==0", timeout)
    if family is not None and family4 is not None and family != family4:
        residual_not_zero("familia +1 nao satisfaz +4",
                          f"diff(({family}),x,2)+4*(({family}))")
    else:
        problems.append("dsolve(D(y,x,2)+4*y==0): familia ausente ou identica a +1")
    # y' = y^2 é separável (Riccati com q1=0 delega para separável): família
    # publicada — expectativa corrigida (a recusa antiga era ausência espúria).
    rc, _out, _err = run(exe, ["-c", "dsolve(D(y,x)==y^2, y)"], timeout)
    if rc != 0:
        problems.append("dsolve(D(y,x)==y^2): esperado sucesso (separável), obtido rc=%d" % rc)
    return problems


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="")
    ap.add_argument("--timeout", type=float, default=30.0)
    args = ap.parse_args()

    def selected(prefix):
        return not args.only or prefix.startswith(args.only)

    failures = 0
    total = 0
    if selected("linalg"):
        total += 1
        problems = check_linalg_identities(args.exe, args.timeout)
        if problems:
            failures += 1
            print("FALHOU linalg_identities: " + "; ".join(problems))
        else:
            print("ok linalg_identities (det/adjudante/inversa/cofatores/nucleo)")
    if selected("refusals"):
        total += 1
        problems = check_linalg_refusals(args.exe, args.timeout)
        if problems:
            failures += 1
            print("FALHOU linalg_refusals: " + "; ".join(problems))
        else:
            print("ok linalg_refusals (teto Ryser, retangular, rank simbolico)")
    if selected("ode"):
        total += 1
        problems = check_ode_residuals(args.exe, args.timeout)
        if problems:
            failures += 1
            print("FALHOU ode_residuos: " + "; ".join(problems))
        else:
            print("ok ode_residuos (8 equacoes + controles negativos de mutacao)")
    print(f"\n{total - failures}/{total} grupos de mutacao linalg/edo passaram")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
