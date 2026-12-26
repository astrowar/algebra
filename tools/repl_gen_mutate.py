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

Diversidade/estranheza (--vars, --weird): folhas e wrappers em x, u, y, t, z, v
(nao so x); derivadas/integrais/limites/taylor/solve parametrizados pela
variavel (diff(E,u), intg(E,u,0,1), lim(E,t,0,-1), D(E,x,2), substitute(E,x,u)
...) e wrappers aninhados (diff(intg(E,x),x)); folhas estranhas (0, 1/x, x^0,
3!, -x, (x^2-1), constantes pi/e/I, decimais, produtos cruzados x*y) e
transformacoes estranhas (reciproco 1/n, potencia de no, menos de no, fn de
binario, renomeacao de variavel x<->u<->t).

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
ALL_FUNCS = FUNCS + ["log", "tanh", "arcsin", "arccos", "gamma", "erf", "erfi", "floor", "sign"]

# Variaveis de trabalho: x e a padrao historica; u/t/z/v exercitam a
# derivacao/integracao fora de x (ex.: diff(intg(sin(u),u,0,x),x)).
VARS = ["x", "u", "y", "t", "z", "v"]
DEFAULT_VARS = ["x", "u", "y", "t"]
CONSTANTS = ["0", "1", "2", "3", "-1", "1/2", "3/2", "1.5", "0.5", "pi", "e", "I", "A", "a", "b", "k", "n"]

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
    # --- wrappers por variavel (u/y/t/z/v): derivada/integral/limite fora de x ---
    "diff_u": lambda e: f"diff({e},u)",
    "diff_t": lambda e: f"diff({e},t)",
    "diff_z": lambda e: f"diff({e},z)",
    "diff_v": lambda e: f"diff({e},v)",
    "intg_u": lambda e: f"intg({e},u)",
    "intg_t": lambda e: f"intg({e},t)",
    "intg_z": lambda e: f"intg({e},z)",
    "intg_y": lambda e: f"intg({e},y)",
    "lim_u": lambda e: f"lim({e},u,0)",
    "lim_t": lambda e: f"lim({e},t,0)",
    "lim_z": lambda e: f"lim({e},z,0)",
    "lim_x_m1": lambda e: f"lim({e},x,0,-1)",
    "lim_x_p1": lambda e: f"lim({e},x,0,1)",
    "lim_u_m1": lambda e: f"lim({e},u,0,-1)",
    "taylor_u": lambda e: f"taylor({e},u,0,3)",
    "taylor_t": lambda e: f"taylor({e},t,0,3)",
    "taylor_z": lambda e: f"taylor({e},z,0,3)",
    "solve_u": lambda e: f"solve({e}==0,u)",
    "solve_t": lambda e: f"solve({e}==0,t)",
    "solve_z": lambda e: f"solve({e}==0,z)",
    "solve_v": lambda e: f"solve({e}==0,v)",
    "diff_x3": lambda e: f"diff({e},x,3)",
    "diff_u2": lambda e: f"diff({e},u,2)",
    "diff_t2": lambda e: f"diff({e},t,2)",
    "intg_u_01": lambda e: f"intg({e},u,0,1)",
    "intg_t_01": lambda e: f"intg({e},t,0,1)",
    "intg_u_0x": lambda e: f"intg({e},u,0,x)",
    # --- integrais DEFINIDAS com x/u/t como LIMITE (um dos extremos = parametro) ---
    "intg_x_0u": lambda e: f"intg({e},x,0,u)",
    "intg_u_x_1": lambda e: f"intg({e},u,x,1)",
    "intg_x_a_b": lambda e: f"intg({e},x,a,b)",
    "intg_x_0_x2": lambda e: f"intg({e},x,0,x^2)",
    "intg_u_0_x2": lambda e: f"intg({e},u,0,x^2)",
    "intg_x_neg1_x": lambda e: f"intg({e},x,-1,x)",
    "intg_x_0_sinx": lambda e: f"intg({e},x,0,sin(x))",
    "intg_t_0_y": lambda e: f"intg({e},t,0,y)",
    "intg_u_x_0": lambda e: f"intg({e},u,x,0)",  # limites invertidos (x -> 0)
    "intg_x_0_pi": lambda e: f"intg({e},x,0,pi)",
    # --- integral com limite-variavel COMO ENTRADA de outras operacoes (Leibniz) ---
    "diff_intg_bound": lambda e: f"diff(intg({e},u,0,x),x)",
    "diff_intg_bound_x2": lambda e: f"diff(intg({e},u,0,x^2),x)",
    "diff_intg_bound_ux": lambda e: f"diff(intg({e},x,0,u),u)",
    "intg_intg_bound": lambda e: f"intg(intg({e},u,0,x),x)",
    "lim_intg_bound_0": lambda e: f"lim(intg({e},u,0,x),x,0)",
    "lim_intg_bound_inf": lambda e: f"lim(intg({e},u,0,x),x,oo)",
    "taylor_intg_bound": lambda e: f"taylor(intg({e},u,0,x),x,0,3)",
    "solve_intg_bound": lambda e: f"solve(intg({e},u,0,x)==1,x)",
    "simplify_intg_bound": lambda e: f"simplify(intg({e},u,0,x))",
    "numv_intg_bound": lambda e: f"numv(intg({e},u,0,x))",
    "eval_intg_bound": lambda e: f"eval(intg({e},u,0,x))",
    "diff_intg_bound_u": lambda e: f"diff(intg({e},x,0,u),x)",
    # --- substitute / D / aninhados: exercita regra da cadeia e renomeacao ---
    "sub_x_u": lambda e: f"substitute({e},x,u)",
    "sub_u_x": lambda e: f"substitute({e},u,x)",
    "sub_x_2x": lambda e: f"substitute({e},x,2*x)",
    "sub_u_x2": lambda e: f"substitute({e},u,x^2)",
    "sub_x_1": lambda e: f"substitute({e},x,1)",
    "D_x": lambda e: f"D({e},x)",
    "D_u": lambda e: f"D({e},u)",
    "D_t": lambda e: f"D({e},t)",
    "D_x2": lambda e: f"D({e},x,2)",
    "diff_intg": lambda e: f"diff(intg({e},x),x)",
    "intg_diff": lambda e: f"intg(diff({e},x),x)",
    "diff_intg_u": lambda e: f"diff(intg({e},u),u)",
    "intg_diff_u": lambda e: f"intg(diff({e},u),u)",
    "simplify_diff": lambda e: f"simplify(diff({e},x))",
    "diff_simplify": lambda e: f"diff(simplify({e}),x)",
    "numv20": lambda e: f"numv({e},20)",
    "apart": lambda e: f"apart({e})",
    "apart_x": lambda e: f"apart({e},x)",
    "full_simplify": lambda e: f"full_simplify({e})",
    "power_expand": lambda e: f"power_expand({e})",
    "complex_expand": lambda e: f"complex_expand({e})",
    "trig_factor": lambda e: f"trig_factor({e})",
    "function_expand": lambda e: f"function_expand({e})",
    "refine": lambda e: f"refine({e})",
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


def lst(*items):
    """No lista (vetor): renderiza [a,b,c] — usado por grad/jac/hess/…"""
    return ("list", tuple(items))


def render(node):
    kind = node[0]
    if kind == "atom":
        return node[1]
    if kind == "fn":
        return f"{node[1]}({','.join(render(a) for a in node[2])})"
    if kind == "list":
        return "[" + ",".join(render(a) for a in node[1]) + "]"
    return f"({render(node[2])}{node[1]}{render(node[3])})"


def size(node):
    if node[0] == "atom":
        return 1
    if node[0] == "fn":
        return 1 + sum(size(a) for a in node[2])
    if node[0] == "list":
        return 1 + sum(size(a) for a in node[1])
    return 1 + size(node[2]) + size(node[3])

# Folhas como NOS (nao strings): render parentetiza, preservando a precedencia.
def make_leaves(var):
    """Folhas afinadas/estranhas para UMA variavel: atomicas, afinadas,
    potencias (incl. fraccionarias/negativas/zero), reciproca, polinomios
    pequenos e produtos cruzados com outra variavel."""
    v = atom(var)
    other = next((o for o in VARS if o != var), "x")
    return [v,
            binop("*", atom("A"), v), binop("*", atom("a"), v),
            binop("*", atom("b"), v), atom("c"),
            binop("+", binop("*", atom("a"), v), atom("b")),
            binop("+", binop("*", atom("a"), v), binop("*", atom("b"), atom(other))),
            binop("/", v, atom("3")),
            binop("+", binop("*", atom("2"), v), atom("1")),
            binop("*", atom("pi"), v), binop("^", v, atom("2")),
            binop("-", v, atom("1")), binop("^", v, atom("3")),
            binop("^", v, atom("-1")), binop("/", atom("1"), v),
            binop("^", v, atom("1/2")), binop("^", v, atom("0")),
            binop("-", atom("1"), v), binop("*", v, atom(other)),
            binop("+", v, atom("1")), binop("-", atom("0"), v),
            binop("+", binop("^", v, atom("2")), atom("1")),
            binop("-", binop("^", v, atom("2")), atom("1"))]

# LEAVES historicas (x) + u/y/t/z/v + constantes estranhas.
LEAVES = list(dict.fromkeys(make_leaves("x") + make_leaves("u") + make_leaves("y")
                            + make_leaves("t") + make_leaves("z") + make_leaves("v")
                            + [atom(c) for c in CONSTANTS[:9]]
                            + [atom("3!"), binop("*", atom("I"), atom("2")),
                               binop("/", atom("x"), binop("+", atom("x"), atom("1")))] ))
# deduplicar por render (make_leaves repete produtos cruzados entre vars)
LEAVES = list(dict.fromkeys((render(leaf), leaf) for leaf in LEAVES))
LEAVES = [leaf for _, leaf in LEAVES]
WEIRD_LEAVES = [atom("0"), atom("1"), binop("^", atom("x"), atom("0")),
                binop("/", atom("1"), binop("+", atom("x"), atom("1"))),
                binop("*", atom("x"), atom("0")), binop("+", atom("x"), atom("0"))]
RANDOM_LEAVES = LEAVES + WEIRD_LEAVES
RANDOM_OPS = ["+", "-", "*", "/", "^"]
EXPONENTS = ["2", "3", "-1", "-2", "1/2", "0", "1/3", "4"]
LEAF_TEXTS = [render(leaf) for leaf in LEAVES]


# ---------------------------------------------------------------------------
# Modo gen: niveis por combinatoria.
# ---------------------------------------------------------------------------
def leaves_for_vars(vars):
    """Folhas deduplicadas (por render) de todas as variaveis pedidas."""
    seen = {}
    for var in vars:
        for leaf in make_leaves(var):
            seen.setdefault(render(leaf), leaf)
    return list(seen.values())


def gen_levels(depth, funcs, rng=None, binom_cap=1500, level_cap=4000, leaves=None):
    """Niveis 0..depth: folhas, fn(folha), fn(fn(folha)), ... e binarios
    entre dois nos do nivel anterior (mesma/diferente funcao). Sem tetos,
    o produto binario explode em profundidade 3 (|prev|^2); amostragem por
    stride deterministica o mantem viavel sem perder a cobertura do nivel."""
    levels = [list(leaves) if leaves is not None else list(LEAVES)]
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


def gen_cases(depth, funcs, max_cases, rng, vars=None):
    levels = gen_levels(depth, funcs, rng, leaves=leaves_for_vars(vars) if vars else None)
    cases = []
    for level in levels:
        for node in level:
            if size(node) <= 12 and len(render(node)) <= 120:
                cases.append(render(node))
    if len(cases) > max_cases:
        cases = sorted(set(cases))
        cases = rng.sample(cases, max_cases)
    return sorted(set(cases))


def random_tree(rng, funcs, depth, var="x", vars=None, weird=True):
    """Arvore aleatoria deterministica por seed, centrada em `var`:
    fn 45%, binario 30%, folha 15% (folha tambem surge com depth esgotado).
    Com `weird`: 10% de transformacao estranha sobre um subno ja gerado
    (reciproco 1/n, potencia de no, -n, n+constante, n*constante) e folhas
    de outra variavel (contaminacao cruzada, ex.: diff(...,u) de expr em x)."""
    if depth <= 0 or rng.random() < 0.15:
        pool = make_leaves(var)
        if weird and rng.random() < 0.25:
            pool = pool + (make_leaves(rng.choice([v for v in VARS if v != var]))
                           if vars is None or len(vars) > 1 else [])
        return rng.choice(pool)
    node = None
    roll = rng.random()
    if roll < 0.45:
        node = fn(rng.choice(funcs), random_tree(rng, funcs, depth - 1, var, vars, weird))
    elif roll < 0.75:
        node = binop(rng.choice(RANDOM_OPS),
                     random_tree(rng, funcs, depth - 1, var, vars, weird),
                     random_tree(rng, funcs, depth - 1, var, vars, weird))
    else:
        return rng.choice(make_leaves(var))
    if weird and depth > 1 and rng.random() < 0.15:
        kind = rng.choice(["reciprocal", "power", "neg", "plus_const", "times_const"])
        if kind == "reciprocal":
            return binop("/", atom("1"), node)
        if kind == "power":
            return binop("^", node, atom(rng.choice(EXPONENTS)))
        if kind == "neg":
            return binop("-", atom("0"), node)
        if kind == "plus_const":
            return binop("+", node, atom(rng.choice(CONSTANTS)))
        return binop("*", node, atom(rng.choice(CONSTANTS)))
    return node


def random_cases(depth, funcs, count, rng, vars=None, weird=True):
    vars = vars or DEFAULT_VARS
    cases = set()
    guard = 0
    while len(cases) < count and guard < count * 20:
        guard += 1
        rendered = render(random_tree(rng, funcs, depth,
                                      var=rng.choice(vars), vars=vars, weird=weird))
        if len(rendered) <= 160:
            cases.add(rendered)
    return sorted(cases)


# ---------------------------------------------------------------------------
# Modo expand: expansao recursiva de nos a partir de seeds.
# ---------------------------------------------------------------------------
def children(node):
    if node[0] in ("fn", "list"):
        return list(node[2] if node[0] == "fn" else node[1])
    if node[0] == "bin":
        return [node[2], node[3]]
    return []


def node_at(node, path):
    for idx in path:
        if node[0] in ("fn", "list"):
            node = (node[2] if node[0] == "fn" else node[1])[idx]
        else:
            node = node[2] if idx == 0 else node[3]
    return node


def replace_at(node, path, replacement):
    if not path:
        return replacement
    idx, rest = path[0], path[1:]
    if node[0] == "list":
        items = list(node[1])
        items[idx] = replace_at(items[idx], rest, replacement)
        return ("list", tuple(items))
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
        # Estranheza: reciproco, potencia e menos do subno (qualquer nivel).
        variants.add(replace_at(node, path, binop("/", atom("1"), sub)))
        variants.add(replace_at(node, path, binop("^", sub, atom("2"))))
        variants.add(replace_at(node, path, binop("-", atom("0"), sub)))
        # Renomear atomos-variavel (x<->u<->y<->t...) e afinar qualquer var.
        if sub[0] == "atom" and sub[1] in VARS:
            for other in VARS:
                if other != sub[1]:
                    variants.add(replace_at(node, path, atom(other)))
            for alt in (binop("*", atom("A"), sub), binop("/", sub, atom("3")),
                        binop("+", sub, atom("1")), binop("^", sub, atom("2")),
                        binop("-" , sub, atom("1")), binop("^", sub, atom("-1"))):
                variants.add(replace_at(node, path, alt))
    for variant in variants:
        if render(variant) not in out:
            out.add(render(variant))
            if len(out) > budget:
                return
            if depth > 1:
                expand_variants(variant, depth - 1, funcs, out, budget)


class _SeedParser:
    """Parser recursivo-descendente para seeds de --seed-expr: atomos, Fn(...)
    (1+ args), parens, binops + - * / ^ ( ^ associativa a direita, "!" postfix
    vira atom '<n>!' ), menos unario. Suporta seeds binarias como
    'arccos(x)^2*cosh(x)' — o parser antigo so aceitava cadeias Fn(Fn(x))."""

    def __init__(self, text):
        self.text, self.i = text.strip(), 0

    def peek(self):
        return self.text[self.i] if self.i < len(self.text) else ""

    def skip(self):
        while self.i < len(self.text) and self.text[self.i].isspace():
            self.i += 1

    def parse(self):
        node = self.parse_add()
        self.skip()
        assert self.i == len(self.text), f"seed malformada: {self.text!r}"
        return node

    def parse_add(self):
        node = self.parse_mul()
        while True:
            self.skip()
            if self.peek() in "+-" and self.i < len(self.text):
                op = self.text[self.i]; self.i += 1
                node = binop(op, node, self.parse_mul())
            else:
                return node

    def parse_mul(self):
        node = self.parse_unary()
        while True:
            self.skip()
            if self.peek() in "*/" and self.i < len(self.text):
                op = self.text[self.i]; self.i += 1
                node = binop(op, node, self.parse_unary())
            else:
                return node

    def parse_unary(self):
        self.skip()
        if self.peek() == "-":
            self.i += 1
            return binop("-", atom("0"), self.parse_unary())
        return self.parse_pow()

    def parse_pow(self):
        node = self.parse_primary()
        self.skip()
        if self.peek() == "^":
            self.i += 1
            node = binop("^", node, self.parse_unary())  # direita + expoente sinalizado
        return node

    def parse_primary(self):
        self.skip()
        if self.peek() == "(":
            self.i += 1
            node = self.parse_add()
            self.skip()
            assert self.peek() == ")", f"seed malformada: {self.text!r}"
            self.i += 1
            return node
        start = self.i
        while self.i < len(self.text) and (self.text[self.i].isalnum() or self.text[self.i] in "._"):
            self.i += 1
        name = self.text[start:self.i]
        assert name, f"seed malformada: {self.text!r}"
        self.skip()
        if self.peek() == "(":  # chamada Fn(args)
            self.i += 1
            args = [self.parse_add()]
            while True:
                self.skip()
                if self.peek() == ",":
                    self.i += 1; args.append(self.parse_add())
                else:
                    break
            self.skip()
            assert self.peek() == ")", f"seed malformada: {self.text!r}"
            self.i += 1
            node = fn(name, *args)
        else:
            node = atom(name)
        while self.peek() == "!":  # fatorial postfix: '3!' e 'x!' -> atom '<expr>!'
            self.i += 1
            node = atom(render(node) + "!")
        return node


def parse_seed(text):
    """Parseia seed textual para no (ver _SeedParser)."""
    return _SeedParser(text).parse()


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


# ---------------------------------------------------------------------------
# Modo ode: equacoes diferenciais (dsolve por equacao e por classe, ndsolve,
# ode_series). As combinacoes anteriores (gen/random/expand) geram so
# expressoes em x/u/...; EDOs exigem D(dep, indep, n) e forma == 0, logo tem
# gerador proprio. Cobertura: ordens 1-3, coeficientes constantes/x/sin/exp,
# RHS transcendental, termos nao-lineares (D(y)^2, y*D(y), y^2, exp(y)) e
# formas de classe (constcoef/linear/separable/exact/bernoulli/homog/direct).
# ---------------------------------------------------------------------------
ODE_DEPS = ["y", "u", "z"]
ODE_INDEPS = ["x", "t"]
ODE_COEFFS = ["1", "2", "-1", "3", "1/2", "-2", "A", "a", "b", "c", "x", "x^2", "sin(x)", "exp(x)", "cos(x)"]
# Parametros SEM bind (simbolos livres, nunca instanciados): a,b,c,d.
PARAMS = ["a", "b", "c", "d"]
ODE_RHS = ["0", "1", "x", "x^2", "sin(x)", "cos(x)", "exp(x)", "log(x)", "1/x", "sin(x)*exp(x)", "tan(x)", "erf(x)", "erfi(x)"]
ODE_CLASS_FUNCS = ["x", "y", "x^2", "y^2", "sin(x)", "exp(x)", "1", "x*y", "sin(y)"]


def _dterm(dep, indep, order, coeff=None):
    base = f"D({dep},{indep})" if order == 1 else f"D({dep},{indep},{order})"
    return base if coeff in (None, "1") else f"({coeff})*{base}"


def ode_equation(rng):
    """Equacao diferencial aleatoria (string) a resolver por dsolve."""
    dep, indep = rng.choice(ODE_DEPS), rng.choice(ODE_INDEPS)
    order = rng.choice([1, 1, 2, 2, 2, 3])
    terms = [_dterm(dep, indep, order, rng.choice(ODE_COEFFS))]
    if order > 1 and rng.random() < 0.6:
        terms.append(_dterm(dep, indep, order - 1, rng.choice(ODE_COEFFS)))
    roll = rng.random()
    if roll < 0.35:  # linear em dep
        terms.append(f"({rng.choice(ODE_COEFFS)})*{dep}")
    elif roll < 0.45:  # nao-linear: potencia/Produto de derivada
        terms.append(f"({_dterm(dep, indep, 1)})^2" if rng.random() < 0.5
                     else f"({dep})*({_dterm(dep, indep, 1)})")
    elif roll < 0.55:  # nao-linear em dep
        terms.append(f"{dep}^2" if rng.random() < 0.5 else f"exp({dep})")
    lhs = "+".join(terms) if len(terms) == 1 else terms[0] + "" + "".join(
        f"+({t})" if not t.startswith("-") else f"-({t[1:]})" for t in terms[1:])
    rhs = rng.choice(ODE_RHS)
    return f"{lhs}=={rhs}", dep, indep


def ode_commands(rng, max_cases, weird=True):
    """Comandos completos de EDO (dsolve/ndsolve/ode_series), deduplicados."""
    cmds = {}
    def add(kind, command):
        cmds.setdefault(command, kind)
    guard = 0
    while len(cmds) < max_cases and guard < max_cases * 10:
        guard += 1
        kind = rng.choices(["dsolve_eq", "dsolve_class", "ndsolve", "ode_series"],
                           weights=[55, 25, 12, 8])[0]
        if kind == "dsolve_eq":
            eq, dep, indep = ode_equation(rng)
            add("dsolve_eq", f"dsolve({eq},{dep})")
            if weird and rng.random() < 0.3:  # eval da equacao: nao deve explodir
                add("eval_eq", f"eval({eq})")
        elif kind == "dsolve_class":
            cls = rng.choice(["constcoef", "linear", "separable", "exact",
                              "bernoulli", "homog", "direct"])
            if cls == "constcoef":
                coeffs = ",".join(rng.choice(["0", "1", "2", "-1", "4", "1/2", "A"]) for _ in range(3))
                add("dsolve_class", f"dsolve(constcoef,[{coeffs}],{rng.choice(['0', '1'])})")
            elif cls == "linear":
                add("dsolve_class", f"dsolve(linear,{rng.choice(ODE_CLASS_FUNCS)},{rng.choice(ODE_RHS)})")
            elif cls == "separable":
                add("dsolve_class", f"dsolve(separable,{rng.choice(ODE_CLASS_FUNCS)},{rng.choice(ODE_CLASS_FUNCS)})")
            elif cls == "exact":
                add("dsolve_class", f"dsolve(exact,{rng.choice(ODE_CLASS_FUNCS)},{rng.choice(ODE_CLASS_FUNCS)})")
            elif cls == "bernoulli":
                add("dsolve_class", f"dsolve(bernoulli,{rng.choice(ODE_CLASS_FUNCS)},{rng.choice(ODE_RHS)},{rng.choice(['2', '3'])})")
            elif cls == "homog":
                add("dsolve_class", f"dsolve(homog,{rng.choice(['1+v', 'v', '1-v', 'v^2'])})")
            else:
                add("dsolve_class", f"dsolve(direct,{rng.choice(ODE_RHS)},{rng.choice(['1', '2'])})")
        elif kind == "ndsolve":
            dep = rng.choice(ODE_DEPS)
            rhs = rng.choice([dep, "x*y", "sin(x)*y", "exp(x)*y", "y^2", "x+y", "y/(1+x)", "sin(x)"])
            add("ndsolve", f"ndsolve({rhs},{dep},x,{rng.choice(['0', '1'])},{rng.choice(['1', '2'])},{rng.choice(['5', '10'])})")
        else:
            coeffs = ",".join(rng.choice(["0", "1", "-1", "2", "1/2"]) for _ in range(rng.choice([2, 3, 4])))
            add("ode_series", f"ode_series([{coeffs}],[A,B])")
    return [{"kind": kind, "command": cmd} for cmd, kind in sorted(cmds.items())]


# ---------------------------------------------------------------------------
# Modo vector: gradientes/jacobianas/hessianas/divergencia/curl e vetores de
# parametros SEM bind (a,b,c,d — simbolos livres, nunca instanciados).
# Comandos completos (listas [..] como vetores), gerados a partir de nos
# aleatorios em x/y/z com coeficientes a,b,c.
# ---------------------------------------------------------------------------
VECTOR_VAR_SETS = [["x", "y"], ["x", "y", "z"]]


def _vec_expr(rng, vars):
    """Expressao aleatoria curta em `vars` com parametros a,b,c (sem bind)."""
    return render(random_tree(rng, FUNCS, rng.choice([1, 2, 3]),
                              var=rng.choice(vars), vars=vars, weird=True))


def vector_commands(rng, max_cases):
    """Comandos vetoriais completos, deduplicados."""
    cmds = {}
    def add(kind, command):
        cmds.setdefault(command, kind)
    guard = 0
    while len(cmds) < max_cases and guard < max_cases * 10:
        guard += 1
        vs = rng.choice(VECTOR_VAR_SETS)
        dim = len(vs)
        kind = rng.choices(["grad", "jac", "hess", "divergence", "curl",
                            "scalar_curl", "classify", "roots_system", "list_map"],
                           weights=[15, 15, 12, 12, 12, 10, 10, 8, 6])[0]
        if kind == "grad":
            add("grad", f"grad({_vec_expr(rng, vs)},{render(lst(*[atom(v) for v in vs]))})")
        elif kind == "jac":
            comps = ",".join(_vec_expr(rng, vs) for _ in range(dim))
            add("jac", f"jac([{comps}],{render(lst(*[atom(v) for v in vs]))})")
        elif kind == "hess":
            add("hess", f"hess({_vec_expr(rng, vs)},{render(lst(*[atom(v) for v in vs]))})")
        elif kind in ("divergence", "curl") and dim == 3:
            comps = ",".join(_vec_expr(rng, vs) for _ in range(3))
            add(kind, f"{kind}([{comps}],{render(lst(*[atom(v) for v in vs]))})")
        elif kind == "scalar_curl":
            add("scalar_curl", f"scalar_curl({_vec_expr(rng, ['x', 'y'])},{_vec_expr(rng, ['x', 'y'])},x,y)")
        elif kind == "classify":
            add("classify", f"classify_critical_point({_vec_expr(rng, vs)},[0,0],{render(lst(*[atom(v) for v in vs]))})")
        elif kind == "roots_system":
            comps = ",".join(_vec_expr(rng, vs) for _ in range(dim))
            add("roots_system", f"roots_system([{comps}],{render(lst(*[atom(v) for v in vs]))})")
        else:  # list_map: list([...]) + map(fn, [...]) com parametros a,b,c
            comps = ",".join(f"{rng.choice(PARAMS)}*{rng.choice(vs)}" for _ in range(rng.choice([2, 3])))
            add("list", f"list({comps})")
            add("map", f"map({rng.choice(FUNCS)},[{comps}])")
    return [{"kind": kind, "command": cmd} for cmd, kind in sorted(cmds.items())]


# ---------------------------------------------------------------------------
# Modo bound: integrais DEFINIDAS complicadas — o objetivo e' achar bugs, nao
# cobrir o trivial. Core = intg(E, v, lo, hi) com hi = parametro simbólico
# (x, x^2, sin(x), exp(x), a, b, 1/x, tan(x)...) e E com a/b/c; depois empilha
# 1-3 camadas: potencia, reciproco, exp/log/sin, soma/produto com OUTRA
# integral, integral DE integral — e so entao diff/lim/taylor/solve/simplify.
# ---------------------------------------------------------------------------
BOUND_HIS = ["x", "x^2", "sin(x)", "exp(x)", "a", "b", "1/x", "x+1", "pi*x", "tan(x)", "x^3", "log(x)"]
BOUND_LOS = ["0", "-1", "a", "x", "-x", "1"]
BOUND_OUTERS = ["eval", "diff", "diff2", "lim0", "lim_inf", "taylor", "solve", "simplify", "numv"]


# Integrandos de custo alto conhecidos (familia intg arcsin/arccos x exp/cosh
# da docs/repl_gen_hunt_2026-12-26.md): semeados em ~30% dos nucleos, o
# random_tree puro raramente gera o produto exato.
BOUND_SEED_INTEGRANDS = ["arcsin(x)*cosh(x)", "arccos(x)*cosh(x)", "arcsin(x)*exp(x)",
                         "arccos(x)*exp(x)", "arcsin(x)^2*cosh(x)", "arcsin(x)*cos(x)",
                         "log(x)*exp(x)", "gamma(x)*sin(x)", "erf(x)*exp(x)", "erfi(x)*exp(x)",
                         "arcsin(u)*cosh(u)", "arccos(t)*sinh(t)", "sin(x)/x"]


def _bound_core(rng, funcs):
    dep = rng.choice(["u", "x", "t"])
    if rng.random() < 0.3:
        # seed conhecido, com variavel trocada para dep (u/t) quando aplicavel
        seed = rng.choice(BOUND_SEED_INTEGRANDS)
        expr = seed.replace("x", dep) if dep != "x" and seed.count("x") <= 2 else seed
    else:
        expr = render(random_tree(rng, funcs, rng.choice([2, 3]), var=dep,
                                  vars=["x", "u", "y", "t"], weird=True))
    # ~40% limites NUMERICOS (0/1, -1/1, pi): o motor entra na integracao e
    # e' onde a familia arcsin/arccos x exp/cosh trava; o resto, limite =
    # parametro simbolico (x, x^2, sin(x), a, b...), que recusa mais cedo.
    hi = rng.choice(["1", "-1", "2", "pi"]) if rng.random() < 0.4 else rng.choice(BOUND_HIS)
    lo = rng.choice(["0", "-1"]) if rng.random() < 0.4 else rng.choice(BOUND_LOS)
    return f"intg({expr},{dep},{lo},{hi})"


def _complicate(rng, core, funcs):
    """Empilha 1-3 camadas estranhas sobre o core (integral definida)."""
    for _ in range(rng.choice([1, 1, 2, 2, 3])):
        kind = rng.choices(["power", "reciprocal", "fn", "combine", "nested"],
                           weights=[20, 15, 25, 20, 20])[0]
        if kind == "power":
            core = f"({core})^{rng.choice(['2', '-1', '1/2', '3', '-2'])}"
        elif kind == "reciprocal":
            core = f"(1/({core}))"
        elif kind == "fn":
            core = f"{rng.choice(['exp', 'log', 'sin', 'cos', 'abs', 'tanh', 'gamma', 'erf', 'erfi'])}({core})"
        elif kind == "combine":
            other = _bound_core(rng, funcs)
            core = f"(({core}){rng.choice(['+', '*', '-'])}({other}))"
        else:  # integral DE integral
            core = f"intg({core},{rng.choice(['x', 'u'])},{rng.choice(['0', '-1'])},{rng.choice(BOUND_HIS)})"
    return core


def bound_commands(rng, max_cases, weird=True, funcs=None):
    funcs = funcs or FUNCS
    cmds = {}
    guard = 0
    while len(cmds) < max_cases and guard < max_cases * 10:
        guard += 1
        core = _complicate(rng, _bound_core(rng, funcs), funcs) if weird else _bound_core(rng, funcs)
        outer = rng.choice(BOUND_OUTERS)
        if outer == "eval":
            command = f"eval({core})"
        elif outer == "diff":
            command = f"diff({core},{rng.choice(['x', 'u'])})"
        elif outer == "diff2":
            command = f"diff({core},{rng.choice(['x', 'u'])},2)"
        elif outer == "lim0":
            command = f"lim({core},x,0)"
        elif outer == "lim_inf":
            command = f"lim({core},x,oo)"
        elif outer == "taylor":
            command = f"taylor({core},x,0,3)"
        elif outer == "solve":
            command = f"solve({core}==1,x)"
        elif outer == "simplify":
            command = f"simplify({core})"
        else:
            command = f"numv({core})"
        cmds.setdefault(command, "bound")
    return [{"kind": "bound", "command": cmd} for cmd in sorted(cmds)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=DEFAULT_EXE)
    ap.add_argument("--mode", choices=["gen", "expand", "random", "ode", "vector", "bound"], default="gen")
    ap.add_argument("--depth", type=int, default=2, help="1..3 (gen) / 1..2 (expand)")
    ap.add_argument("--max-cases", type=int, default=200)
    ap.add_argument("--seed", type=int, default=1337)
    ap.add_argument("--funcs", default=None, help="lista separada por virgula (subset de " + ",".join(ALL_FUNCS) + ")")
    ap.add_argument("--vars", default=",".join(DEFAULT_VARS),
                    help="variaveis centrais (padrao " + ",".join(DEFAULT_VARS) + "; subset de " + ",".join(VARS) + ")")
    ap.add_argument("--weird", dest="weird", action="store_true", default=True,
                    help="folhas/transformacoes estranhas (padrao: ativo)")
    ap.add_argument("--no-weird", dest="weird", action="store_false",
                    help="desliga a estranheza (folhas estritas em x)")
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
    vars = [v for v in args.vars.split(",") if v in VARS]
    if not vars:
        print("ERRO: nenhuma variavel valida em --vars", file=sys.stderr)
        return 2
    if args.funcs:
        funcs = [f for f in args.funcs.split(",") if f in ALL_FUNCS]
        if not funcs:
            print("ERRO: nenhuma funcao valida em --funcs", file=sys.stderr)
            return 2
    else:
        funcs = FUNCS
    if args.mode == "bound":
        # Integrais definidas complicadas: --wrappers/--depth nao se aplicam.
        bound_cmds = bound_commands(rng, args.max_cases, weird=args.weird, funcs=funcs)
        if args.only:
            bound_cmds = [c for c in bound_cmds if args.only in c["command"]]
        jobs = [(c["command"], c["kind"], c["command"]) for c in bound_cmds]
        if args.dry_run:
            for _, _, command in jobs:
                print(command)
            print(f"\n== dry-run: {len(jobs)} comandos bound")
            return 0
        exprs, wrappers = [c["command"] for c in bound_cmds], ["bound"]
    elif args.mode == "vector":
        # Comandos completos vetoriais: --wrappers/--depth nao se aplicam.
        vec_cmds = vector_commands(rng, args.max_cases)
        if args.only:
            vec_cmds = [c for c in vec_cmds if args.only in c["command"]]
        jobs = [(c["command"], c["kind"], c["command"]) for c in vec_cmds]
        if args.dry_run:
            for _, _, command in jobs:
                print(command)
            print(f"\n== dry-run: {len(jobs)} comandos vetoriais")
            return 0
        exprs, wrappers = [c["command"] for c in vec_cmds], sorted({c["kind"] for c in vec_cmds})
    elif args.mode == "ode":
        # Comandos completos de EDO: --wrappers/--depth nao se aplicam.
        ode_cmds = ode_commands(rng, args.max_cases, weird=args.weird)
        if args.only:
            ode_cmds = [c for c in ode_cmds if args.only in c["command"]]
        jobs = [(c["command"], c["kind"], c["command"]) for c in ode_cmds]
        if args.dry_run:
            for _, _, command in jobs:
                print(command)
            print(f"\n== dry-run: {len(jobs)} comandos de EDO")
            return 0
        exprs, wrappers = [c["command"] for c in ode_cmds], sorted({c["kind"] for c in ode_cmds})
        # execucao comum (classify/do_one) reutilizada abaixo
    elif args.mode == "gen":
        exprs = gen_cases(max(1, min(3, args.depth)), funcs, args.max_cases, rng, vars=vars)
    elif args.mode == "random":
        exprs = random_cases(max(1, min(4, args.depth)), funcs, args.max_cases, rng,
                             vars=vars, weird=args.weird)
    else:
        seeds = args.seed_expr or ["sin(x)", "cos(x)", "exp(x)", "sin(u)", "cos(u)", "exp(t)"]
        exprs = set()
        for seed in seeds:
            expand_variants(parse_seed(seed), max(1, min(2, args.depth)), funcs, exprs)
        exprs = sorted(exprs)
        if len(exprs) > args.max_cases:
            exprs = rng.sample(exprs, args.max_cases)
    if args.mode not in ("ode", "vector", "bound"):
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
               "funcs": funcs, "vars": vars, "weird": args.weird,
               "expressions": len(exprs), "wrappers": wrappers,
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
