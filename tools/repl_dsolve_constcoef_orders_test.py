#!/usr/bin/env python3
"""Regressao de ordem em dsolve constcoef homogêneo (REPL -c).

Classe de lacuna que esta suite caça: `dsolve(D(f,x,n)+f==0,f,x)` fecha
para n=1..3 (raízes racionais/Cardano), mas devolve
`parcial: ... <resource-limit>` para n>=4 — mesmo quando a caracteristica
é binômio/ciclotômico com solução fechada em radicais/trig (ex.: r^5+1).
A causa não é recurso: `solve()` devolve as raízes como `rootof(...)` e o
constcoef só publica base de raízes explícitas com resíduo provado.

Por que as suites existentes não pegaram:
  * tests/comb_integration_test.cpp — TODOS os casos constcoef têm
    `spec.order = 2` (reais/trig/dupla; nenhum n>=3).
  * ui/tests/repl_corpus — nenhum `D(...,n)` com n>=3 explícito
    (o máximo é a tripla aninhada D(D(D(...)))).
  * edo009_2_ordem4_distintas é NÃO-homogêneo e fatorável
    (r^4-5r^2+4) — não exercita quártica/quíntica homogênea irredutível.

Contrato: para cada caso, exigir rc==0, `[exato] <constcoef>`, exatamente
n constantes C1..Cn e nenhum `resource-limit`/`rootof` na saída.
Exit 0 somente se nenhum caso falhar — ou seja, ESTA suite fica VERMELHA
enquanto a lacuna de ordem >=4 existir (é o ponto: ela pega o erro).

Uso: python3 tools/repl_dsolve_constcoef_orders_test.py [--exe ...] [--only PREFIX]
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_EXE = os.path.join(ROOT, "ui/build-adapter/smu_adapter")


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


def check_constcoef_order(problems, label, exe, command, order):
    rc, out = run(exe, command)
    ok = (
        rc == 0
        and "[exato]" in out
        and "<constcoef>" in out
        and "resource-limit" not in out
        and "rootof" not in out
        and all(f"C{k}" in out for k in range(1, order + 1))
    )
    print(f"{'PASS' if ok else 'FAIL'} {label}: {command} -> rc={rc} out={out.strip()!r}")
    if not ok:
        problems.append(f"{label}: {command}: esperado [exato] <constcoef> com "
                        f"C1..C{order}, obtido rc={rc} out={out.strip()!r}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--only", default="", help="so casos cujo rotulo comeca com PREFIX")
    args = ap.parse_args()

    # (rotulo, comando, ordem esperada)
    cases = [
        (f"constcoef-ordem-{n}", f"dsolve(D(f,x,{n})+f==0,f,x)", n)
        for n in range(1, 7)
    ] + [
        # Controle positivo: ordem 4 fatorável (raízes racionais) — deve fechar.
        ("constcoef-ordem-4-fatoravel",
         "dsolve(D(f,x,4)-5*D(f,x,2)+4*f==0,f,x)", 4),
        # Controle positivo: ordem 4 com par conjugado explícito.
        ("constcoef-ordem-4-par",
         "dsolve(D(f,x,4)+4*f==0,f,x)", 4),
    ]

    problems = []
    for label, command, order in cases:
        if args.only and not label.startswith(args.only):
            continue
        check_constcoef_order(problems, label, args.exe, command, order)

    if problems:
        print(f"\n{len(problems)} caso(s) FALHOU(aram) — lacuna de ordem em constcoef:")
        for p in problems:
            print(" -", p)
        return 1
    print("\nTodos os casos de constcoef por ordem passaram.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
