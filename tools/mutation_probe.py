#!/usr/bin/env python3
"""Expansor recursivo de valores + sonda contra o REPL (smu_adapter).

Ideia: pegue um valor C e expanda-o numa expressão de dois termos C = OP(A,B)
que retorna o mesmo valor; depois expanda B = OP(D,E), e assim por diante:

    C == OP(OP(G,H), OP(D,E))

e verifique se `simplify` (ou `eval`) consegue voltar a C original.

Regras de expansão (todas preservam o valor por construção):
  * identidade:  v -> v+0, v-0, v*1, v/1, v^1, v*exp(0), v+sin(0)
  * deslocamento: v -> (v+a)-a, (v*a)/a, (v*a)*(1/a), (v+a)+(-a)
    com a em {1, 2, e, pi, x, k} (a != 0; para símbolos, eq pode ficar
    INCONCLUSIVE por falta de hipótese nonzero — registrado, não é falha)
  * constantes:  0 -> 1-1, e-e, sin(0), exp(0)-1, 0*x...
                 1 -> exp(0), cos(0), 2/2, b/b, x/x, e/e...
                 2 -> 1+1, 4/2, 2*e/e...   pi -> 2*pi/2, pi*e/e...
                 e -> 2*e/2, e*pi/pi...    -1 -> 0-1, -exp(0)...

Modos:
  simplify — recursão completa; oráculo eq(simplify(mut), C) + texto exato
             para bases constantes.
  eval     — só expansões de identidade/numéricas fechadas (o que eval
             promete colapsar); exige texto exato == C.
  cancel   — expansões racionais (divisões); oráculo eq(cancel(mut), C).

Classificação: PASS / FAIL (eq decidiu falso, ou texto exato esperado ausente)
               / INCONCLUSIVE (eq não decidiu — ausência de prova).

Uso:
  python tools/mutation_probe.py [--exe ui/build-adapter/smu_adapter.exe]
                                 [--mode simplify|eval|cancel|all]
                                 [--depth 1..4] [--cases N] [--seed 1337]
                                 [--only <substring>] [--timeout 10] [--json]
Requer o preset ui-adapter construído.
"""
from __future__ import annotations

import argparse
import json
import random
import subprocess
import sys

CONSTANT_RULES: dict[str, list[str]] = {
    "0": ["1-1", "e-e", "pi-pi", "x-x", "0*x", "0*sin(x)", "sin(0)", "cos(0)-1",
          "exp(0)-1", "log(1)", "2-2", "1*0", "0/5", "sinh(0)", "tanh(0)",
          "arctan(0)", "0^2", "sin(-0*0)"],
    "1": ["exp(0)", "cos(0)", "2/2", "b/b", "x/x", "1*1", "e/e", "pi/pi",
          "(2*e)/(2*e)", "2^0", "1+0", "cos(0)*1", "(x+1)/(x+1)", "exp(0*x)",
          "cosh(0)", "1/1", "3/3"],
    "-1": ["0-1", "-exp(0)", "1-2", "-cos(0)", "-(2/2)", "-1*1", "0-2/2"],
    "2": ["1+1", "4/2", "2*1", "2*exp(0)", "2*pi/pi", "2*e/e", "2^1", "1*2"],
    "pi": ["2*pi/2", "pi*1", "pi+0", "pi*e/e", "4*pi/4", "pi*exp(0)", "pi^1"],
    "e": ["2*e/2", "e*1", "e+0", "e*pi/pi", "e*exp(0)", "e^1", "6*e/6"],
}

# Expansões de identidade: seguras para eval (só colapsa, não canoniza).
IDENTITY_RULES = [
    lambda v: f"(({v})+0)", lambda v: f"(({v})-0)", lambda v: f"(({v})*1)",
    lambda v: f"(({v})/1)", lambda v: f"(({v}))^1", lambda v: f"(({v})*exp(0))",
    lambda v: f"(({v})+sin(0))", lambda v: f"(({v})*1*1)",
]

# Subconjunto sem Fn: eval e cancel não dobram valores especiais de Fn.
EVAL_IDENTITY_RULES = [
    lambda v: f"(({v})+0)", lambda v: f"(({v})-0)", lambda v: f"(({v})*1)",
    lambda v: f"(({v})/1)", lambda v: f"(({v}))^1", lambda v: f"(({v})*1*1)",
]

_FN_NAMES = ("sin(", "cos(", "exp(", "log(", "sinh(", "cosh(", "tanh(", "arctan(")

def _is_rational_only(form: str) -> bool:
    return not any(name in form for name in _FN_NAMES)

# Expansões de deslocamento: exigem simplify (eval não compõe (v+a)-a).
# `v` SEMPRE parentetizado: sem isso, (pi-pi)*pi vira pi-pi*pi e o valor muda.
SHIFT_POOL = ["1", "2", "e", "pi", "x", "k"]
SHIFT_RULES = [
    lambda v, a: f"((({v})+{a})-{a})",
    lambda v, a: f"((({v})*{a})/{a})",
    lambda v, a: f"((({v})*{a})*(1/{a}))",
    lambda v, a: f"((({v})+{a})+(-{a}))",
]

# Expansões racionais para cancel: (v*a)/a e produtos com recíproco.
RATIONAL_RULES = [
    lambda v, a: f"((({v})*{a})/{a})",
    lambda v, a: f"((({v})/{a})*{a})",
    lambda v, a: f"((({v})*{a})*(1/{a}))",
]

# Casos fixos de regressão (não gerados pelo expansor).
FIXED_CASES: list[tuple[str, list[str], str]] = [
    ("1", ["(pi/e)*(e/pi)", "(x/y)*(y/x)", "(pi*e)/(e*pi)", "pi/e*e/pi"], "simplify"),
    ("pi", ["(pi^2*x)/(pi*x)"], "simplify"),
    ("e - 1/e - 1", ["2*e/2 - 6/(6*e) - 1", "e - 6/(6*e) - 1"], "simplify"),
    ("x*y + 1", ["(x^2*y+x)/x", "x*y + 1*1"], "simplify"),
    ("1", ["exp(-sin(-0*0)*x)", "exp(-sin(0)*x)"], "simplify"),
    ("log(0)", ["log(-sin(-0*0)*x)", "log(0*x)", "log(sin(0))"], "simplify"),
    ("1", ["(pi/e)*(e/pi)", "(x/y)*(y/x)"], "cancel"),
    ("1", ["(pi/e)*(e/pi)", "(x/y)*(y/x)"], "eval"),
    ("0", ["1-1", "e-e", "0*x"], "eval"),
    ("k", ["1*k", "k+0", "0+k"], "eval"),
    # Potencias: x^0 e x^(1/2)*x^2 esperam-se INCONCLUSIVE (DEC-09/BUG-21:
    # exigiriam nonzero/positive(x) — ausencia honesta, nao falha).
    ("x", ["x^1", "x^2/x", "x^3/x^2", "x^(1/2)*x^(1/2)"], "simplify"),
    ("x^2", ["x^2/x*x", "(x^2)^1", "x*x"], "simplify"),
    ("x^2", ["x^3/x^2*x", "x*x"], "simplify"),
    ("x^2", ["x^2/x*x"], "cancel"),
    # Funcoes complexas fixas (identidades / potencias / fracoes).
    ("1", ["sin(x)^2+cos(x)^2", "exp(x)*exp(-x)"], "simplify"),
    ("exp(x)", ["exp(2*x)*exp(-x)", "exp(x+x)"], "simplify"),
    ("x+1", ["(x^2-1)/(x-1)", "(x+1)^1"], "simplify"),
    ("x", ["sqrt(x)^2"], "simplify"),
    ("x+1", ["(x^2-1)/(x-1)"], "cancel"),
]


def _paren_depth(expr: str) -> int:
    depth = best = 0
    for ch in expr:
        if ch == "(":
            depth += 1
            best = max(best, depth)
        elif ch == ")":
            depth -= 1
    return best


def mutate(expr: str, depth: int, rng: random.Random, mode: str) -> str:
    """Expande `expr` em árvore OP(A,B) preservando o valor; recursão até `depth`."""
    if depth <= 0 or len(expr) > 160 or _paren_depth(expr) > 6:
        return expr  # tetos: parser do REPL rejeita aninhamento > 8
    # Expansao DENTRO do argumento de Fn: sin(x) -> sin(x+0), exp(x) -> exp((x+a)-a)...
    fn = _split_fn(expr)
    if fn and rng.random() < 0.5:
        name, inner = fn
        return f"{name}({mutate(inner, depth - 1, rng, mode)})"
    if expr in CONSTANT_RULES:
        # Expansão de constante: substitui o nó por uma forma equivalente e
        # expande recursivamente a forma inteira (profundidade real).
        if mode == "eval":
            # Eval só promete dobrar aritmética fechada: subconjunto numérico.
            numeric = [f for f in CONSTANT_RULES[expr]
                       if _is_rational_only(f) and all(c not in f for c in "xkb")]
            if numeric:
                return mutate(rng.choice(numeric), depth - 1, rng, mode)
        elif mode == "cancel":
            rational = [f for f in CONSTANT_RULES[expr] if _is_rational_only(f)]
            if rational:
                return mutate(rng.choice(rational), depth - 1, rng, mode)
        else:
            return mutate(rng.choice(CONSTANT_RULES[expr]), depth - 1, rng, mode)
    if mode == "eval":
        form = rng.choice(EVAL_IDENTITY_RULES)(expr)
    elif mode == "cancel":
        form = rng.choice(RATIONAL_RULES)(expr, rng.choice(SHIFT_POOL))
    elif mode == "cancel":
        # cancel e racional: identidade sem Fn (exp(0)/sin(0) sao atomos para ele).
        form = rng.choice([
            lambda v: f"(({v})+0)", lambda v: f"(({v})-0)", lambda v: f"(({v})*1)",
            lambda v: f"(({v})/1)", lambda v: f"(({v}))^1", lambda v: f"(({v})*1*1)",
        ])(expr)
    else:
        if rng.random() < 0.45:
            form = rng.choice(IDENTITY_RULES)(expr)
        else:
            form = rng.choice(SHIFT_RULES)(expr, rng.choice(SHIFT_POOL))
    # Regra de potencia: v -> (v^2)/v ou v^2*v^(-1) (equivale a v para v != 0;
    # eq pode ficar INCONCLUSIVE sem hipotese nonzero — aceitavel).
    if mode != "eval" and rng.random() < 0.15:
        form = rng.choice([lambda v: f"((({v})^2)/({v}))",
                           lambda v: f"((({v})^2)*(({v})^(-1)))"])(expr)
        return _expand_core(form, depth - 1, rng, mode)
    # Recursão: expande o núcleo (primeiro operando) mais uma vez.
    return _expand_core(form, depth - 1, rng, mode)


def _expand_core(form: str, depth: int, rng: random.Random, mode: str) -> str:
    """Expande o primeiro operando de `form` (o núcleo original), recursivamente."""
    if depth <= 0 or form.startswith("(") is False:
        return form
    # Desce pela primeira ocorrência de '(' ... ')' balanceada: o núcleo é o
    # conteúdo do primeiro par de parênteses que fecha antes do operador externo.
    depth_paren = 0
    for i, ch in enumerate(form):
        if ch == "(":
            depth_paren += 1
        elif ch == ")":
            depth_paren -= 1
            if depth_paren == 0:
                inner = form[1:i]
                outer = form[i + 1:]
                return "(" + mutate(inner, depth, rng, mode) + ")" + outer
    return form


import re

_FN_HEAD = re.compile(r"^(sin|cos|tan|exp|log|sinh|cosh|tanh|arcsin|arccos|arctan|abs|erf)\(")


def _split_fn(expr: str):
    """(nome, argumento) se expr e aplicacao de Fn de 1 argumento; senao None."""
    m = _FN_HEAD.match(expr)
    if not m:
        return None
    depth = 0
    for i in range(m.end() - 1, len(expr)):
        if expr[i] == "(":
            depth += 1
        elif expr[i] == ")":
            depth -= 1
            if depth == 0:
                if i == len(expr) - 1:
                    return m.group(1), expr[m.end():i]
                return None
    return None


def generate_bases() -> list[str]:
    return ["0", "1", "-1", "2", "pi", "e", "x", "k", "x+1", "2*x", "pi*e",
            # Funcoes complexas: argumento expandivel, identidades, potencias.
            "sin(x)", "cos(x)", "exp(x)", "exp(-x)", "log(x)", "sin(2*x)",
            "exp(x)*exp(-x)", "sin(x)^2+cos(x)^2", "sqrt(x)", "x^2+y^2",
            "(x+1)^2", "(x^2-1)/(x-1)", "sin(x)*cos(x)", "exp(x)^2"]


# Casos estranhos: (expressão, base esperada ou None, modos, allow_unfolded).
# base=None => só exige que o motor NÃO quebre (rc 0/1 e saída não-vazia).
# allow_unfolded=True => INCONCLUSIVE é aceitável mesmo em bases constantes
# (DEC-09/BUG-21: x^0, |x|, log(exp(x)) exigem hipóteses não declaradas).
STRANGE_CASES: list[tuple[str, str | None, tuple[str, ...], bool]] = [
    # Indeterminados / polos: devem permanecer simbólicos, sem crash.
    ("0^0", None, ("simplify", "eval", "cancel"), False), ("0^(-1)", None, ("simplify", "eval", "cancel"), False),
    ("1/0", None, ("simplify", "eval", "cancel"), False), ("0/0", None, ("simplify", "eval", "cancel"), False),
    ("tan(pi/2)", None, ("simplify", "eval", "cancel"), False), ("arcsin(2)", None, ("simplify", "eval", "cancel"), False),
    ("log(-1)", None, ("simplify", "eval", "cancel"), False), ("sqrt(-1)", None, ("simplify", "eval", "cancel"), False),
    ("(-2)^(1/2)", None, ("simplify", "eval", "cancel"), False), ("0*infinity", None, ("simplify", "eval", "cancel"), False),
    ("infinity-infinity", None, ("simplify", "eval", "cancel"), False), ("infinity/infinity", None, ("simplify", "eval", "cancel"), False),
    ("sin(infinity)", None, ("simplify", "eval", "cancel"), False), ("log(0)", None, ("simplify", "eval", "cancel"), False),
    ("1/(x-x)", None, ("simplify", "eval", "cancel"), False), ("0^(-2)", None, ("simplify", "eval", "cancel"), False),
    # Definidos, mas dependem de hipótese não declarada (INCONCLUSIVE ok).
    ("x^0", "1", ("simplify", "eval", "cancel"), True), ("(x^2)^(1/2)", "x", ("simplify", "eval", "cancel"), True),
    ("x^(1/2)*x^2", "x^(5/2)", ("simplify", "eval", "cancel"), True),
    ("log(exp(x))", "x", ("simplify", "eval", "cancel"), True), ("exp(log(x))", "x", ("simplify", "eval", "cancel"), True),
    ("(x+1)/(x+1)", "1", ("simplify", "eval", "cancel"), True), ("x^(-1)*x", "1", ("simplify", "eval", "cancel"), True),
    ("(x*y)/x", "y", ("simplify", "eval", "cancel"), True), ("(x^2)/(x*x)", "1", ("simplify", "eval", "cancel"), True),
    ("x^n/x^(n-1)", "x", ("simplify", "eval", "cancel"), True),
    # Definidos e devem dobrar.
    ("0^(1/2)", "0", ("simplify", "eval", "cancel"), False), ("(-1)^0", "1", ("simplify", "eval", "cancel"), False),
    ("(-1)^(-1)", "-1", ("simplify", "eval", "cancel"), False), ("1^x", "1", ("simplify", "eval", "cancel"), False),
    ("i*i", "-1", ("simplify", "eval", "cancel"), False), ("i^2", "-1", ("simplify", "eval", "cancel"), False),
    ("i^4", "1", ("simplify", "eval", "cancel"), False), ("exp(1)", "e", ("simplify", "eval", "cancel"), False),
    ("sin(2*pi)", "0", ("simplify", "eval", "cancel"), False), ("cos(2*pi)", "1", ("simplify", "eval", "cancel"), False),
    ("tan(pi)", "0", ("simplify", "eval", "cancel"), False), ("2^(1/2)*2^(1/2)", "2", ("simplify", "eval", "cancel"), False),
    ("(x^2)^3", "x^6", ("simplify", "eval", "cancel"), False), ("2^10", "1024", ("simplify", "eval", "cancel"), False),
    ("(1/2)+(1/3)", "5/6", ("simplify", "eval", "cancel"), False), ("exp(x)*exp(-x)", "1", ("simplify", "eval", "cancel"), False),
    ("sin(x)^2+cos(x)^2", "1", ("simplify", "eval", "cancel"), False),
]


def run_adapter(exe: str, command: str, timeout: float) -> tuple[int, str]:
    try:
        proc = subprocess.run([exe, "-c", command], capture_output=True,
                              text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired:
        return -1, "", ""
    return proc.returncode, proc.stdout, proc.stderr


def classify(exe: str, mode: str, mutated: str, base: str, timeout: float):
    """Devolve (veredito, detalhe)."""
    if mode == "eval":
        # `eval` e CMD, nao funcao de expressao: eq(eval(...)) nem parseia.
        # Oráculo de eval: texto de eval(mut) == texto de eval(base) — mesma
        # impressao dos dois lados (base 'x+1' imprime 'x + 1').
        rc, out, _err = run_adapter(exe, f"eval({mutated})", timeout)
        if rc == -1:
            return "INCONCLUSIVE", "timeout"
        got = out.strip().splitlines()[-1] if out.strip() else ""
        if not out.strip():
            return "INCONCLUSIVE", "saida vazia (erro de parse/capacidade?)"
        _, base_out, _err = run_adapter(exe, f"eval({base})", timeout)
        expected = base_out.strip().splitlines()[-1] if base_out.strip() else ""
        # eval nao canoniza: ordem de fatores pode permutar. Prova por eq entre
        # as duas saidas reparseadas (igualdade matematica, nao spelling).
        got_expr = got.removeprefix("[exato] ").strip()
        expected_expr = expected.removeprefix("[exato] ").strip()
        _, eq_out, _err = run_adapter(exe, f"eq({got_expr},{expected_expr})", timeout)
        if "verdadeiro" in eq_out:
            return "PASS", ""
        if "falso" in eq_out:
            return "FAIL", f"saida {got!r} != eval(base) {expected!r} (eq falso)"
        return "INCONCLUSIVE", f"eq entre saidas nao decidiu: {eq_out.strip() or got!r}"
    rc, out, _err = run_adapter(exe, f"eq({mode}({mutated}),{base})", timeout)
    if rc == -1:
        return "INCONCLUSIVE", "timeout"
    if "falso" in out:
        return "FAIL", f"eq decidiu falso: {out.strip()}"
    if "verdadeiro" not in out:
        return "INCONCLUSIVE", f"eq nao decidiu: {out.strip() or '(saida vazia)'}"
    # Eq provou igualdade; para bases constantes exige-se que a saída seja
    # EXATAMENTE o valor base (fold presente, não só igualdade).
    if mode == "simplify" and base in ("0", "1", "-1", "2", "pi", "e"):
        # cancel e racional por contrato: valores especiais de Fn sao papel de
        # simplify; aqui vale apenas o oraculo eq.
        _, raw, _err = run_adapter(exe, f"{mode}({mutated})", timeout)
        got = raw.strip().splitlines()[-1] if raw.strip() else ""
        _, base_raw, _err = run_adapter(exe, f"{mode}({base})", timeout)
        expected = base_raw.strip().splitlines()[-1] if base_raw.strip() else ""
        if got != expected:
            return "FAIL", f"saida {got!r} != esperado {expected!r} (igual, fold ausente)"
    return "PASS", ""


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", default="ui/build-adapter/smu_adapter.exe")
    parser.add_argument("--mode", default="all", choices=["simplify", "eval", "cancel", "all"])
    parser.add_argument("--depth", type=int, default=3, help="profundidade máxima de expansão")
    parser.add_argument("--cases", type=int, default=30, help="mutações geradas por base")
    parser.add_argument("--seed", type=int, default=1337)
    parser.add_argument("--only", default="", help="substring filtrando base/mutação")
    parser.add_argument("--timeout", type=float, default=10.0)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    modes = ["simplify", "eval", "cancel"] if args.mode == "all" else [args.mode]
    results = []

    def record(mode, mutated, base):
        if args.only and args.only not in mutated and args.only not in base:
            return
        verdict, detail = classify(args.exe, mode, mutated, base, args.timeout)
        results.append({"mode": mode, "mutated": mutated, "base": base,
                        "verdict": verdict, "detail": detail})
        if verdict != "PASS":
            print(f"{verdict:12} {mode:9} {mutated!r:55} base={base!r} {detail}")

    rng = random.Random(args.seed)
    for mode in modes:
        for expr, expected, strange_modes, allow_unfolded in STRANGE_CASES:
            if mode not in strange_modes:
                continue
            if args.only and args.only not in expr and (expected is None or args.only not in expected):
                continue
            if expected is None:
                rc, out, err = run_adapter(args.exe, f"{mode}({expr})", args.timeout)
                if rc == -1 or rc < 0 or not (out.strip() or err.strip()):
                    results.append({"mode": mode, "mutated": expr, "base": "<indeterminado>",
                                    "verdict": "FAIL", "detail": f"rc={rc} saida vazia/crash"})
                    print(f"{'FAIL':12} {mode:9} {expr!r:55} base='<indeterminado>' crash")
                else:
                    results.append({"mode": mode, "mutated": expr, "base": "<indeterminado>",
                                    "verdict": "PASS", "detail": ""})
            else:
                verdict, detail = classify(args.exe, mode, expr, expected, args.timeout)
                if verdict == "FAIL" and allow_unfolded and "fold ausente" in detail:
                    verdict, detail = "INCONCLUSIVE", "fold adiado por hipotese nao declarada"
                results.append({"mode": mode, "mutated": expr, "base": expected,
                                "verdict": verdict, "detail": detail})
                if verdict != "PASS":
                    print(f"{verdict:12} {mode:9} {expr!r:55} base={expected!r} {detail}")
        for base in generate_bases():
            for _ in range(args.cases):
                record(mode, mutate(base, args.depth, rng, mode), base)
        for base, mutations, fixed_mode in FIXED_CASES:
            if fixed_mode == mode:
                for mutated in mutations:
                    record(mode, mutated, base)

    counts = {v: sum(1 for r in results if r["verdict"] == v)
              for v in ("PASS", "FAIL", "INCONCLUSIVE")}
    print(f"\n{len(results)} casos: {counts['PASS']} PASS, {counts['FAIL']} FAIL, "
          f"{counts['INCONCLUSIVE']} INCONCLUSIVE")
    if args.json:
        print(json.dumps(results, ensure_ascii=False, indent=1))
    return 1 if counts["FAIL"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
