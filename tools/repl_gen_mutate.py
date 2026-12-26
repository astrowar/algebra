#!/usr/bin/env python3
"""Gerador combinatorio de strings para o REPL (smu_adapter -c).

Diferenca dos demais scripts de mutacao:
  * repl_input_mutate.py: edicoes textuais de 1a ocorrencia sobre seeds fixos
    (sin <-> cos, + <-> -, bump de constante). Nunca insere um no.
  * expr_mutation_test.py: x -> a*x+b e identidades de literais.
  * mutation_probe.py: expansao recursiva PRESERVANDO o valor (OP(A,B)).
  * mutation/mutate.py, mutation/repl_mutate.py: mutacao de CODIGO-FONTE.

Este script gera strings por COMBINATORIA E PERMUTACAO de nos, expandindo
nos de forma estrutural (sem preservar valor — a ideia e' exercitar o
motor em formas novas, nao provar identidades):

  F(x)      -> F(G(x))                 aninhamento (permutacoes de F,G,...)
  F(x)      -> F(x) + G(x) / F(x)*G(x) expansao binaria heterogenea
  F(x)      -> F(G(x) + H(x))          soma dentro do argumento
  x         -> A*x, x/3, 2*x+1, x^2    folhas afinadas/permutadas
  a + b     -> b + a                   permutacao de operandos
  F+G       -> G+F

Modos:
  --mode gen    gera por niveis (folhas -> fn -> fn(fn) -> fn(fn(fn)) + binarios
                de dois niveis) com itertools.product/permutations. Profundidade
                3 fica viavel por amostragem deterministica (stride) dos pares
                binarios e teto por nivel (--binom-cap/--level-cap).
  --mode expand parte de seeds (--seed-expr) e aplica expansoes recursivas
                de nos ate --depth, em TODOS os subnos (aninhar, permutar,
                expandir binario heterogeneo, afinacao de folha), com deduplicacao.

Envolve cada expressao gerada em wrappers (eval/diff/intg/simplify/expand/
numv/cancel/factor/together/solve/lim/taylor) e classifica a saida:
  * CRASH (rc < 0), TIMEOUT (sem resposta em --timeout) e NONDET (duas
    execucoes divergem) sao achados. TIMEOUT nao e' confundido com CRASH:
    run_once devolve rc=None em TimeoutExpired (o sentinela -1 colidia com
    sinal real) e preserva a saida parcial do processo morto.
  * recusa honesta ("recusado", rc 1) e resposta normal sao OK: este script
    caza robustez, nao completude de familia (isso e' pin C++ no ctest).
  Estatisticas por desfecho e por wrapper vao para o JSON de resultados.

Uso:
  python3 tools/repl_gen_mutate.py [--exe ui/build-adapter/smu_adapter]
      [--mode gen|expand] [--depth 1..3] [--max-cases N] [--seed 1337]
      [--funcs sin,cos,tan,exp,log,...] [--wrappers eval,diff,...]
      [--jobs 10] [--twice] [--only SUBSTRING] [--dry-run]
      [--results tools/mutation/gen_mutation_results.json]
Exit 0 iff nenhum achado (crash/nondet).
"""
from __future__ import annotations

import argparse
import itertools
import json
import random
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

HERE = __file__.rsplit("/", 1)[0]
ROOT = HERE.rsplit("/", 1)[0] if "/" in HERE else "."
DEFAULT_EXE = "ui/build-adapter/smu_adapter"

# Catalogo fechado do REPL (ui/docs/grammar.md): padrao sem transcendentes
# de dominio restrito demais; --funcs amplia para log/tanh/arcsin/arccos.
FUNCS = ["sin", "cos", "tan", "exp", "sinh", "cosh", "arctan", "abs"]
ALL_FUNCS = FUNCS + ["log", "tanh", "arcsin", "arccos", "gamma", "erf", "floor", "sign"]

WRAPPERS = {
    "eval": lambda e: f"eval({e})",
    "diff": lambda e: f"diff({e},x)",
    "intg": lambda e: f"intg({e},x)",
    "simplify": lambda e: f"simplify({e})",
    "expand": lambda e: f"expand({e})",
    "solve0": lambda e: f"solve({e}==0,x)",
    "solve1": lambda e: f"solve({e}==1,x)",
    "lim0": lambda e: f"lim({e},x,0)",
    "taylor": lambda e: f"taylor({e},x,0,3)",
    "numv": lambda e: f"numv({e})",
    "intg01": lambda e: f"intg({e},x,0,1)",
    "intg_m11": lambda e: f"intg({e},x,-1,1)",
    "diff2": lambda e: f"diff({e},x,2)",
    "lim1": lambda e: f"lim({e},x,1)",
    "lim_inf": lambda e: f"lim({e},x,oo)",
    "numv1": lambda e: f"numv(substitute({e},x,1))",
    "taylor1": lambda e: f"taylor({e},x,1,3)",
    "diff_y": lambda e: f"diff({e},y)",
    "solve_y": lambda e: f"solve({e}==0,y)",
    "cancel": lambda e: f"cancel({e})",
    "expand_all": lambda e: f"expand_all({e})",
    "factor": lambda e: f"factor({e})",
    "together": lambda e: f"together({e})",
}


# ---------------------------------------------------------------------------
# Renderizacao: nos como tuplas, sempre totalmente parentetizados.
#   ("atom", texto) | ("fn", nome, (args...)) | ("bin", op, esq, dir)
# ---------------------------------------------------------------------------
def atom(text):
    return ("atom", text)


def fn(name, *args):
    return ("fn", name, tuple(args))


def binop(op, left, right):
    return ("bin", op, left, right)


def render(node):
    kind = node[0]
    if kind == "atom":
        return node[1]
    if kind == "fn":
        return f"{node[1]}({','.join(render(a) for a in node[2])})"
    return f"({render(node[2])}{node[1]}{render(node[3])})"


def size(node):
    if node[0] == "atom":
        return 1
    if node[0] == "fn":
        return 1 + sum(size(a) for a in node[2])
    return 1 + size(node[2]) + size(node[3])

# Folhas como NOS (nao strings): render parentetiza, preservando a precedencia.
LEAVES = [atom("x"), binop("*", atom("A"), atom("x")), binop("/", atom("x"), atom("3")),
          binop("+", binop("*", atom("2"), atom("x")), atom("1")),
          binop("*", atom("pi"), atom("x")), binop("^", atom("x"), atom("2")),
          atom("I"), atom("e"), binop("-", atom("x"), atom("1")),
          binop("^", atom("x"), atom("3")), binop("^", atom("x"), atom("-1")),
          atom("1"), atom("2"), atom("y"), binop("*", atom("x"), atom("y")),
          binop("-", atom("1"), atom("x"))]

RANDOM_LEAVES = LEAVES + [binop("/", atom("1"), atom("x")),
                          binop("^", atom("x"), atom("1/2"))]
RANDOM_OPS = ["+", "-", "*", "/", "^"]
LEAF_TEXTS = [render(leaf) for leaf in LEAVES]


# ---------------------------------------------------------------------------
# Modo gen: niveis por combinatoria.
# ---------------------------------------------------------------------------
def gen_levels(depth, funcs, rng=None, binom_cap=1500, level_cap=4000):
    """Niveis 0..depth: folhas, fn(folha), fn(fn(folha)), ... e binarios
    entre dois nos do nivel anterior (mesma/diferente funcao). Sem tetos,
    o produto binario explode em profundidade 3 (|prev|^2); amostragem por
    stride deterministica o mantem viavel sem perder a cobertura do nivel."""
    levels = [list(LEAVES)]
    for _ in range(depth):
        prev = levels[-1]
        if len(prev) > level_cap and rng is not None:
            prev = rng.sample(prev, level_cap)
        cur = [fn(name, child) for name in funcs for child in prev]
        n = len(prev)
        if n:
            step = max(1, (n * n + binom_cap - 1) // binom_cap)
            for idx in range(0, n * n, step):
                for op in ("+", "*"):
                    cur.append(binop(op, prev[idx // n], prev[idx % n]))
        levels.append(cur)
    return levels


def gen_cases(depth, funcs, max_cases, rng):
    levels = gen_levels(depth, funcs, rng)
    cases = []
    for level in levels:
        for node in level:
            if size(node) <= 12 and len(render(node)) <= 120:
                cases.append(render(node))
    if len(cases) > max_cases:
        cases = sorted(set(cases))
        cases = rng.sample(cases, max_cases)
    return sorted(set(cases))


def random_tree(rng, funcs, depth):
    """Arvore aleatoria deterministica por seed: Fn 50%, binario 30%,
    folha 20% (folha tambem pode surgir por depth esgotado)."""
    if depth <= 0 or rng.random() < 0.2:
        return rng.choice(RANDOM_LEAVES)
    if rng.random() < 0.55:
        return fn(rng.choice(funcs), random_tree(rng, funcs, depth - 1))
    return binop(rng.choice(RANDOM_OPS), random_tree(rng, funcs, depth - 1),
                 random_tree(rng, funcs, depth - 1))


def random_cases(depth, funcs, count, rng):
    cases = set()
    guard = 0
    while len(cases) < count and guard < count * 20:
        guard += 1
        rendered = render(random_tree(rng, funcs, depth))
        if len(rendered) <= 160:
            cases.add(rendered)
    return sorted(cases)


# ---------------------------------------------------------------------------
# Modo expand: expansao recursiva de nos a partir de seeds.
# ---------------------------------------------------------------------------
def children(node):
    if node[0] == "fn":
        return list(node[2])
    if node[0] == "bin":
        return [node[2], node[3]]
    return []


def node_at(node, path):
    for idx in path:
        node = node[2][idx] if node[0] == "fn" else (node[2] if idx == 0 else node[3])
    return node


def replace_at(node, path, replacement):
    if not path:
        return replacement
    idx, rest = path[0], path[1:]
    if node[0] == "fn":
        args = list(node[2])
        args[idx] = replace_at(args[idx], rest, replacement)
        return ("fn", node[1], tuple(args))
    return ("bin", node[1],
            replace_at(node[2], rest, replacement) if idx == 0 else node[3],
            replace_at(node[3], rest, replacement) if idx == 1 else node[2])


def all_paths(node, prefix=()):
    yield prefix
    for i, child in enumerate(children(node)):
        yield from all_paths(child, prefix + (i,))


def expand_variants(node, depth, funcs, out, budget=20000):
    """Acumula em `out` (strings) as variantes de `node` expandidas ate `depth`.

    Expande em TODOS os subnos, nao so no topo:
      * Fn em qualquer profundidade: F(v) -> F(G(v)) para todo G;
      * binario: permuta operandos (a op b -> b op a);
      * qualquer no: n -> n + G(leaf) / n * G(leaf) (heterogeneo);
      * folha x -> A*x, x/3, x+1, x^2 (afinacao).
    Recursao sobre as variantes geradas ate `depth`, com tetos de tamanho."""
    out.add(render(node))
    if depth <= 0 or len(out) > budget or size(node) >= 14 or len(render(node)) >= 140:
        return
    variants = set()
    for path in all_paths(node):
        sub = node_at(node, path)
        if sub[0] == "fn":
            for name in funcs:
                variants.add(replace_at(node, path, fn(name, sub)))
        if sub[0] == "bin":
            variants.add(replace_at(node, path, binop(sub[1], sub[3], sub[2])))
        for name in funcs:
            for leaf in LEAVES[:3]:
                variants.add(replace_at(node, path, binop("+", sub, fn(name, leaf))))
                variants.add(replace_at(node, path, binop("*", sub, fn(name, leaf))))
        if sub == atom("x"):
            for alt in (binop("*", atom("A"), atom("x")), binop("/", atom("x"), atom("3")),
                        binop("+", atom("x"), atom("1")), binop("^", atom("x"), atom("2"))):
                variants.add(replace_at(node, path, alt))
    for variant in variants:
        if render(variant) not in out:
            out.add(render(variant))
            if len(out) > budget:
                return
            if depth > 1:
                expand_variants(variant, depth - 1, funcs, out, budget)


def parse_seed(text):
    """Seed textual simples: so atomos e chamadas Fn(nome) com um argumento
    que seja atom ou chamada aninhada (cobre sin(x), cos(A*x), sin(cos(x)))."""
    text = text.strip()
    if "(" not in text:
        return atom(text)
    name, rest = text.split("(", 1)
    assert rest.endswith(")"), f"seed malformada: {text}"
    return fn(name.strip(), parse_seed(rest[:-1]))


# ---------------------------------------------------------------------------
# Execucao / classificacao
# ---------------------------------------------------------------------------
def _partial_text(value):
    """Saida parcial de TimeoutExpired: str, bytes ou None."""
    if value is None:
        return ""
    if isinstance(value, bytes):
        return value.decode(errors="replace")
    return value


def run_once(exe, command, timeout):
    """Devolve (rc, stdout, stderr); rc=None iff timeout (TimeoutExpired),
    nunca -1: um sinal real (rc < 0) nao pode ser confundido com timeout."""
    try:
        proc = subprocess.run([exe, "-c", command], capture_output=True,
                              text=True, timeout=timeout)
    except FileNotFoundError:
        print(f"ERRO: executavel nao encontrado: {exe}", file=sys.stderr)
        sys.exit(2)
    except subprocess.TimeoutExpired as exc:
        return None, _partial_text(exc.stdout), _partial_text(exc.stderr)
    return proc.returncode, proc.stdout, proc.stderr


def classify(exe, command, timeout, twice):
    rc, out, err = run_once(exe, command, timeout)
    if rc is None:
        detail = f"sem resposta em {timeout}s"
        if out or err:
            detail += f" | parcial: {(out or err).strip()[:120]!r}"
        return "TIMEOUT", detail
    if rc < 0 or "Segmentation fault" in err or "Abort" in err:
        return "CRASH", f"rc={rc} stderr={err[:200]}"
    if twice:
        rc2, out2, _ = run_once(exe, command, timeout)
        if rc2 is None:
            return "TIMEOUT", f"sem resposta em {timeout}s na 2a execucao (--twice)"
        if rc2 != rc or out2 != out:
            return "NONDET", f"duas execucoes divergiram (rc {rc}/{rc2})"
    # Com -c, recusas vao para STDERR (medido: solve(gamma(x)==0,x) rc=1, stdout vazio).
    if "recusado" in out or "recusado" in err:
        text = out.strip() or err.strip()
        return "REFUSAL", text.splitlines()[-1] if text else ""
    return "OK", out.strip().splitlines()[-1] if out.strip() else ""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--mode", choices=["gen", "expand", "random"], default="gen")
    ap.add_argument("--depth", type=int, default=2, help="1..3 (gen) / 1..2 (expand)")
    ap.add_argument("--max-cases", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1337)
    ap.add_argument("--funcs", default=None, help="lista separada por virgula (subset de " + ",".join(ALL_FUNCS) + ")")
    ap.add_argument("--wrappers", default="eval,diff,simplify,solve0")
    ap.add_argument("--seed-expr", action="append", default=[],
                    help="modo expand: seed textual (repetivel); padrao sin(x), cos(x)")
    ap.add_argument("--jobs", type=int, default=1, help="execucoes paralelas (padrao 1 = sequencial)")
    ap.add_argument("--twice", action="store_true", help="roda cada caso 2x (nondet)")
    ap.add_argument("--only", default=None, help="filtra expressoes por substring")
    ap.add_argument("--dry-run", action="store_true", help="so imprime os comandos gerados")
    ap.add_argument("--timeout", type=float, default=10.0)
    ap.add_argument("--results", default="tools/mutation/gen_mutation_results.json")
    args = ap.parse_args()

    rng = random.Random(args.seed)
    if args.funcs:
        funcs = [f for f in args.funcs.split(",") if f in ALL_FUNCS]
        if not funcs:
            print("ERRO: nenhuma funcao valida em --funcs", file=sys.stderr)
            return 2
    else:
        funcs = FUNCS
    if args.mode == "gen":
        exprs = gen_cases(max(1, min(3, args.depth)), funcs, args.max_cases, rng)
    elif args.mode == "random":
        exprs = random_cases(max(1, min(4, args.depth)), funcs, args.max_cases, rng)
    else:
        seeds = args.seed_expr or ["sin(x)", "cos(x)", "exp(x)"]
        exprs = set()
        for seed in seeds:
            expand_variants(parse_seed(seed), max(1, min(2, args.depth)), funcs, exprs)
        exprs = sorted(exprs)
        if len(exprs) > args.max_cases:
            exprs = rng.sample(exprs, args.max_cases)
    if args.only:
        exprs = [e for e in exprs if args.only in e]

    wrappers = [w for w in args.wrappers.split(",") if w in WRAPPERS]
    if not wrappers:
        print("ERRO: nenhum wrapper valido", file=sys.stderr)
        return 2

    jobs = [(expr, name, WRAPPERS[name](expr)) for expr in exprs for name in wrappers]
    if args.dry_run:
        for _, _, command in jobs:
            print(command)
        print(f"\n== dry-run: {len(jobs)} comandos ({len(exprs)} expressoes x {len(wrappers)} wrappers)")
        return 0

    def do_one(job):
        expr, name, command = job
        status, detail = classify(args.exe, command, args.timeout, args.twice)
        return expr, name, command, status, detail

    if args.jobs > 1:
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            results = list(pool.map(do_one, jobs))
    else:
        results = [do_one(job) for job in jobs]

    findings, by_status, by_wrapper = [], Counter(), Counter()
    for expr, name, command, status, detail in results:
        by_status[status] += 1
        by_wrapper.setdefault(name, Counter())[status] += 1
        if status in ("CRASH", "TIMEOUT", "NONDET"):
            findings.append({"expr": expr, "wrapper": name, "command": command,
                             "status": status, "detail": detail})
            print(f"ACHADO {status}: {command}  [{detail[:140]}]")
    payload = {"mode": args.mode, "depth": args.depth, "seed": args.seed,
               "funcs": funcs, "expressions": len(exprs), "wrappers": wrappers,
               "variants_tested": len(results), "by_status": dict(by_status),
               "by_wrapper": {k: dict(v) for k, v in by_wrapper.items()},
               "findings": findings}
    with open(args.results, "w") as fh:
        json.dump(payload, fh, indent=2)
    print(f"\n== {len(results)} variantes testadas ({len(exprs)} expressoes x {len(wrappers)} wrappers), "
          f"{len(findings)} achados ({args.results})")
    print(f"   por desfecho: {dict(by_status)}")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
