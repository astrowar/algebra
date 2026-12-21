#!/usr/bin/env python3
"""Mutação diferencial dos padrões do REPL: muta sujeitos/padrões e confere
REPL (smu_adapter) × Mathematica (MatchQ) — "o que resolve" em cada lado.

Gera pares (sujeito, padrão) de uma gramática pequena, aplica UMA mutação
estrutural por caso (troca de argumento, renomeia binding, muda literal,
tipo, min/max de Repeated, Longest↔Shortest, Except, cabeça...) e compara
`matchq` no REPL com `MatchQ` no wolframscript (um lote só, stdin/arquivo).

Divergências esperadas (contratos documentados, não bugs):
  * FLAT/ORDERLESS — raiz Add/Mul dos dois lados: o motor é estrutural
    (aridade estrita, ordem fixa); o WL achata/reordena. Permitida só
    quando há diferença de aridade ou literal em Add/Mul de um dos lados.
Tudo o mais divergindo (ou erro de sintaxe no REPL) é FALHA: exit 1.

Uso: python tools/pattern_mutation.py [--seed 1337] [--bases 24]
     [--mutations 4] [--exe ui/build-adapter/smu_adapter.exe]
     [--wolframscript "/c/Program Files/Wolfram Research/WolframScript/wolframscript.exe"]
     [--skip-wl] [--json]
"""
from __future__ import annotations

import argparse
import copy
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

# ---------- nós (sujeitos e padrões na mesma árvore de tuplas) ----------

def S(name): return ("sym", name)
def N(v): return ("num", int(v))
def CALL(head, args): return ("call", head, tuple(args))
def ADD(args): return ("add", tuple(args))
def MUL(args): return ("mul", tuple(args))
def POW(b, e): return ("pow", b, e)
def LIST(items): return ("list", tuple(items))

def B(name, typ=None): return ("blank", name, typ)
def SEQ(name, mn, typ=None, longest=True): return ("seq", name, mn, typ, longest)
def HEAD(head, pats): return ("head", head, tuple(pats))
def LIT(node): return ("lit", node)
def ALT(pats): return ("alt", tuple(pats))
def NAMED(name, pat): return ("named", name, pat)
def EXC(exc, inner=None): return ("exc", exc, inner)
def REP(pat, mn, mx): return ("rep", pat, mn, mx)
def LISTP(pats): return ("listp", tuple(pats))
def ADDP(pats): return ("addp", tuple(pats))
def MULP(pats): return ("mulp", tuple(pats))
def POWP(b, e): return ("powp", b, e)

SYMBOLS = ["a", "b", "c", "x", "y", "z"]
HEADS = ["f", "g", "h", "sin", "cos"]
TYPES = ["Integer", "Rational", "Symbol", "List"]

# ---------- renderers ----------

def _wrap(node, text):
    return f"({text})" if node[0] in ("add", "mul") else text

def repl_subject(n):
    k = n[0]
    if k == "sym": return n[1]
    if k == "num": return str(n[1])
    if k == "call": return f"{n[1]}({', '.join(repl_subject(a) for a in n[2])})"
    if k == "add": return " + ".join(repl_subject(a) for a in n[1])
    if k == "mul": return " * ".join(repl_subject(a) for a in n[1])
    if k == "pow": return f"{_wrap(n[1], repl_subject(n[1]))}^{repl_subject(n[2])}"
    if k == "list": return "[" + ", ".join(repl_subject(a) for a in n[1]) + "]"
    raise ValueError(n)

def wl_subject(n):
    k = n[0]
    if k == "sym": return n[1]
    if k == "num": return str(n[1])
    if k == "call":
        head = {"sin": "Sin", "cos": "Cos"}.get(n[1], n[1])
        return f"{head}[{', '.join(wl_subject(a) for a in n[2])}]"
    if k == "add": return " + ".join(wl_subject(a) for a in n[1])
    if k == "mul": return " * ".join(wl_subject(a) for a in n[1])
    if k == "pow": return f"{_wrap(n[1], wl_subject(n[1]))}^{wl_subject(n[2])}"
    if k == "list": return "{" + ", ".join(wl_subject(a) for a in n[1]) + "}"
    raise ValueError(n)

def _blank_text(name, typ, underscores):
    return f"{name or ''}{underscores}{typ or ''}"

def repl_pattern(p):
    k = p[0]
    if k == "blank": return _blank_text(p[1], p[2], "_")
    if k == "seq":
        text = _blank_text(p[1], p[3], "__" if p[2] == 1 else "___")
        return f"Shortest({text})" if not p[4] else text
    if k == "head": return f"{p[1]}({', '.join(repl_pattern(a) for a in p[2])})"
    if k == "addp": return " + ".join(repl_pattern(a) for a in p[1])
    if k == "mulp": return " * ".join(repl_pattern(a) for a in p[1])
    if k == "powp": return f"{repl_pattern(p[1])}^{repl_pattern(p[2])}"
    if k == "lit": return repl_subject(p[1])
    if k == "alt": return " | ".join(repl_pattern(a) for a in p[1])
    if k == "named": return f"{p[1]} : {repl_pattern(p[2])}"
    if k == "exc":
        return f"Except({repl_pattern(p[1])})" if p[2] is None else \
            f"Except({repl_pattern(p[1])}, {repl_pattern(p[2])})"
    if k == "rep":
        return f"Repeated({repl_pattern(p[1])}, {p[2]})" if p[2] == p[3] else \
            f"Repeated({repl_pattern(p[1])}, {p[2]}, {p[3]})"
    if k == "listp": return "[" + ", ".join(repl_pattern(a) for a in p[1]) + "]"
    raise ValueError(p)

def wl_pattern(p):
    k = p[0]
    if k == "blank": return _blank_text(p[1], p[2], "_")
    if k == "seq":
        text = _blank_text(p[1], p[3], "__" if p[2] == 1 else "___")
        return f"Shortest[{text}]" if not p[4] else text
    if k == "head":
        head = {"sin": "Sin", "cos": "Cos"}.get(p[1], p[1])
        return f"{head}[{', '.join(wl_pattern(a) for a in p[2])}]"
    if k == "addp": return " + ".join(wl_pattern(a) for a in p[1])
    if k == "mulp": return " * ".join(wl_pattern(a) for a in p[1])
    if k == "powp": return f"{wl_pattern(p[1])}^{wl_pattern(p[2])}"
    if k == "lit": return wl_subject(p[1])
    if k == "alt": return " | ".join(wl_pattern(a) for a in p[1])
    if k == "named": return f"{p[1]} : {wl_pattern(p[2])}"
    if k == "exc":
        return f"Except[{wl_pattern(p[1])}]" if p[2] is None else \
            f"Except[{wl_pattern(p[1])}, {wl_pattern(p[2])}]"
    if k == "rep":
        if p[2] == p[3]:
            return f"Repeated[{wl_pattern(p[1])}, {{{p[2]}}}]"
        mx = "Infinity" if p[3] == -1 else str(p[3])  # WL não aceita max -1
        return f"Repeated[{wl_pattern(p[1])}, {{{p[2]}, {mx}}}]"
    if k == "listp": return "{" + ", ".join(wl_pattern(a) for a in p[1]) + "}"
    raise ValueError(p)

# ---------- bases (pares que casam, para as mutações virarem flips) ----------

BASES = [
    (CALL("f", [S("a"), S("b")]), HEAD("f", [B("x"), B("y")])),
    (CALL("f", [S("a"), S("a")]), HEAD("f", [B("x"), B("x")])),
    (CALL("f", [S("a"), S("b"), S("c")]), HEAD("f", [SEQ("x", 1), B("y")])),
    (CALL("f", [S("a"), S("b"), S("c")]), HEAD("f", [SEQ("x", 0), B("y")])),
    (CALL("h", [N(4)]), HEAD("h", [B("n", "Integer")])),
    (CALL("h", [N(4)]), HEAD("h", [B("n", "Rational")])),
    (CALL("sin", [S("x")]), HEAD("sin", [B("x")])),
    (POW(S("x"), N(2)), POWP(B("x"), B("n"))),
    (POW(S("x"), N(2)), HEAD("pow", [])),  # placeholder substituído abaixo
    (ADD([S("a"), S("b")]), ADDP([B("x"), B("y")])),
    (ADD([S("a"), S("b")]), HEAD("add", [])),  # placeholder substituído abaixo
    (LIST([N(1), N(2)]), LISTP([B("x", "Integer"), B("y", "Integer")])),
    (CALL("f", [S("a"), S("a"), S("a")]), HEAD("f", [REP(LIT(S("a")), 1, -1)])),
    (CALL("f", [S("a"), S("a")]), HEAD("f", [REP(LIT(S("a")), 2, 2)])),
    (CALL("f", [S("a"), S("b"), S("c"), S("d")]), HEAD("f", [SEQ("x", 1), SEQ("y", 1)])),
    (CALL("f", [HEAD and S("a") or S("a")]), HEAD("f", [B("x")])),
    (CALL("f", [CALL("h", [N(4)]), CALL("h", [N(4)])]),
     HEAD("f", [NAMED("x", HEAD("h", [B(None)])), B("x")])),
    (N(1), EXC(LIT(N(0)), B("n", "Integer"))),
    (N(0), EXC(LIT(N(0)))),
    (CALL("f", [S("a"), S("b")]), HEAD("f", [ALT([LIT(S("a")), LIT(S("b"))]), B("y")])),
    (CALL("g", [S("a")]), HEAD("g", [SEQ("x", 0)])),
    (CALL("g", [S("a"), S("b")]), HEAD("g", [SEQ("x", 1)])),
    (MUL([S("a"), S("b")]), MULP([B("x"), B("y")])),
    (CALL("f", [S("a")]), HEAD("f", [REP(LIT(S("a")), 0, -1)])),
]
# remove placeholders (pow/add como HEAD sem sentido)
BASES = [(s, p) for s, p in BASES if p[0] != "head" or p[1] not in ("pow", "add")]

# ---------- mutações ----------

def _children(node, is_pattern):
    k = node[0]
    if not is_pattern:
        if k in ("call", "add", "mul", "list"): return list(node[2] if k == "call" else node[1])
        if k == "pow": return [node[1], node[2]]
        return []
    if k == "head": return list(node[2])
    if k in ("alt", "listp", "addp", "mulp"): return list(node[1])
    if k == "powp": return [node[1], node[2]]
    if k in ("named", "rep"): return [node[2] if k == "named" else node[1]]
    if k == "exc": return [x for x in (node[1], node[2]) if x is not None]
    if k == "lit": return [node[1]]
    return []

def _mutate_subject(rng, node):
    """Tenta UMA mutação estrutural; devolve (novo, descricao) ou (None, '')."""
    k = node[0]
    ops = []
    if k in ("call", "add", "mul", "list"):
        args = list(node[2] if k == "call" else node[1])
        if len(args) >= 2:
            ops.append("swap")
            ops.append("change_op" if k in ("add", "mul") else "change_head")
        if args: ops += ["drop", "duplicate"]
    if k == "sym": ops.append("rename")
    if k == "num": ops.append("num")
    if k == "pow": ops.append("exp")
    if k != "call":
        ops = [o for o in ops if o != "change_head"]
    ops.append("wrap_pow")
    if not ops: return None, ""
    op = rng.choice(ops)
    if op == "swap":
        i, j = rng.sample(range(len(args)), 2)
        args[i], args[j] = args[j], args[i]
        return (("call", node[1], tuple(args)) if k == "call" else (k, tuple(args))), "swap_args"
    if op == "drop":
        i = rng.randrange(len(args)); del args[i]
        return (("call", node[1], tuple(args)) if k == "call" else (k, tuple(args))), "drop_arg"
    if op == "duplicate":
        i = rng.randrange(len(args)); args.insert(i, copy.deepcopy(args[i]))
        return (("call", node[1], tuple(args)) if k == "call" else (k, tuple(args))), "duplicate_arg"
    if op == "change_head":
        return ("call", rng.choice([h for h in HEADS if h != node[1]]), node[2]), "change_head"
    if op == "change_op":
        return (("mul", node[1]) if k == "add" else ("add", node[1])), "change_op"
    if op == "rename":
        return ("sym", rng.choice([s for s in SYMBOLS if s != node[1]])), "rename_symbol"
    if op == "num":
        return ("num", max(0, node[1] + rng.choice([-1, 1]))), "change_num"
    if op == "exp":
        return ("pow", node[1], ("num", node[2][1] + 1) if node[2][0] == "num" else node[2]), "change_pow_exp"
    return ("pow", node, ("num", 2)), "wrap_pow"

def _mutate_pattern(rng, pat):
    k = pat[0]
    if k == "blank":
        if pat[1] and rng.random() < 0.5:
            return ("blank", rng.choice([s for s in SYMBOLS if s != pat[1]]), pat[2]), "rename_binding"
        if pat[2]:
            return ("blank", pat[1], rng.choice([t for t in TYPES if t != pat[2]])), "change_type"
        return ("blank", pat[1], rng.choice(TYPES)), "blank_to_typed"
    if k == "seq":
        if rng.random() < 0.4:
            return ("seq", pat[1], 1 - pat[2], pat[3], pat[4]), "flip_seq_min"
        if rng.random() < 0.5:
            return ("seq", pat[1], pat[2], pat[3], not pat[4]), "flip_longest"
        if pat[3]:
            return ("seq", pat[1], pat[2], rng.choice([t for t in TYPES if t != pat[3]]), pat[4]), "change_seq_type"
        return ("seq", pat[1], pat[2], rng.choice(TYPES), pat[4]), "seq_to_typed"
    if k == "head":
        if rng.random() < 0.3:
            return ("head", rng.choice([h for h in HEADS if h != pat[1]]), pat[2]), "change_head"
        if pat[2] and rng.random() < 0.5:
            args = list(pat[2]); i = rng.randrange(len(args)); del args[i]
            return ("head", pat[1], tuple(args)), "drop_pattern_arg"
        if pat[2]:
            args = list(pat[2]); i = rng.randrange(len(args)); args.insert(i, copy.deepcopy(args[i]))
            return ("head", pat[1], tuple(args)), "duplicate_pattern_arg"
        return pat, ""
    if k == "lit":
        n = pat[1]
        if n[0] == "num":
            return ("lit", ("num", max(0, n[1] + rng.choice([-1, 1])))), "change_literal_num"
        if n[0] == "sym":
            return ("lit", ("sym", rng.choice([s for s in SYMBOLS if s != n[1]]))), "change_literal_sym"
        return pat, ""
    if k == "alt":
        if len(pat[1]) >= 2:
            args = list(pat[1]); del args[rng.randrange(len(args))]
            return ("alt", tuple(args)), "drop_alternative"
        return pat, ""
    if k == "named":
        return ("named", rng.choice([s for s in SYMBOLS if s != pat[1]]), pat[2]), "rename_named"
    if k == "exc":
        if pat[2] is not None:
            return ("exc", pat[2], pat[1]), "swap_except"
        return pat, ""
    if k == "rep":
        if pat[2] == pat[3]:  # exato: vira faixa
            return ("rep", pat[1], pat[2], pat[2] + 1), "rep_exact_to_range"
        if rng.random() < 0.5 and pat[3] < 10:
            return ("rep", pat[1], pat[2], pat[3] + 1), "rep_max_up"
        if pat[2] > 0:
            return ("rep", pat[1], pat[2] - 1, pat[3]), "rep_min_down"
        return pat, ""
    if k == "listp":
        if pat[1]:
            args = list(pat[1]); del args[rng.randrange(len(args))]
            return ("listp", tuple(args)), "drop_listp_arg"
        return pat, ""
    return pat, ""

def mutate(rng, subject, pattern, side):
    """Aplica UMA mutação em um lado, descendo até achar alvo mutável."""
    is_pat = side == "pattern"
    node = pattern if is_pat else subject
    new, desc = _try_descend(rng, node, is_pat)
    if not desc:
        return None, None, ""
    return (subject, new, desc) if is_pat else (new, pattern, desc)

def _try_descend(rng, node, is_pat):
    new, desc = (_mutate_pattern(rng, node) if is_pat else _mutate_subject(rng, node))
    if desc: return new, desc
    kids = _children(node, is_pat)
    if not kids: return node, ""
    i = rng.randrange(len(kids))
    child_new, child_desc = _try_descend(rng, kids[i], is_pat)
    if not child_desc: return node, ""
    return _rebuild(rng, node, i, child_new, is_pat), child_desc

def _rebuild(rng, node, idx, child_new, is_pat):
    k = node[0]
    if not is_pat:
        if k == "call":
            args = list(node[2]); args[idx] = child_new; return ("call", node[1], tuple(args))
        if k in ("add", "mul", "list"):
            args = list(node[1]); args[idx] = child_new; return (k, tuple(args))
        if k == "pow":
            return ("pow", child_new, node[2]) if idx == 0 else ("pow", node[1], child_new)
    else:
        if k == "head":
            args = list(node[2]); args[idx] = child_new; return ("head", node[1], tuple(args))
        if k in ("alt", "listp", "addp", "mulp"):
            args = list(node[1]); args[idx] = child_new; return (k, tuple(args))
        if k == "powp":
            return ("powp", child_new, node[2]) if idx == 0 else ("powp", node[1], child_new)
        if k == "named": return ("named", node[1], child_new)
        if k == "rep": return ("rep", child_new, node[2], node[3])
        if k == "exc": return ("exc", child_new, node[2]) if idx == 0 else ("exc", node[1], child_new)
        if k == "lit": return ("lit", child_new)
    return node

# ---------- runners ----------

def run_repl(exe, lines):
    proc = subprocess.run([exe], input="\n".join(lines) + "\n",
                          capture_output=True, text=True, timeout=120)
    results = []
    for line in proc.stdout.splitlines():
        if not line.startswith("> ") or not line[2:].strip():
            continue  # prompt final no EOF (sem entrada)
        body = line[2:]
        # remove o eco da entrada
        for src in lines:
            if body.startswith(src):
                body = body[len(src):]
                break
        results.append(body.strip())
    return results, proc

def run_wolframscript(ws_exe, wl_path, lines):
    with open(wl_path, "w", encoding="utf-8") as fh:
        for line in lines:
            fh.write(line + "\n")
    proc = subprocess.run([ws_exe, "-file", wl_path], capture_output=True,
                          text=True, timeout=180)
    return [ln.strip() for ln in proc.stdout.splitlines() if ln.strip() in ("True", "False")], proc

def repl_bool(result):
    if "verdadeiro" in result: return True
    if "falso" in result: return False
    return None

def has_literal_leaf(pat):
    if pat[0] == "lit": return True
    return any(has_literal_leaf(c) for c in _children(pat, True))

def _has_rational_typ(pat):
    if pat[0] == "blank":
        return pat[2] == "Rational"
    if pat[0] == "seq":
        return pat[3] == "Rational"
    return any(_has_rational_typ(c) for c in _children(pat, True))

def _has_num(node):
    return node[0] == "num" or any(_has_num(c) for c in _children(node, False))

def allowed_divergence(subject, pattern):
    """Divergências esperadas (contratos documentados):
      * FLAT/ORDERLESS — raiz Add/Mul dos dois lados + aridade diferente ou
        literal em Add/Mul (WL achata/reordena; o motor é estrutural).
      * RATIONAL-HEAD — padrão com `_Rational`/`x_Rational` e sujeito com
        número inteiro: no WL 4 tem cabeça Integer (MatchQ False); no
        SymMath Rational inclui inteiros (Rational{4,1}) — semântica da casa."""
    if _has_rational_typ(pattern) and _has_num(subject):
        return True
    # AVALIAÇÃO: sujeito numérico fechado (ex.: 0^2) é AVALIADO pelo WL
    # antes do MatchQ; o REPL casa a forma estrutural (0^2 ≠ 0).
    if subject[0] == "pow" and (
            (subject[1][0] == "num" and subject[2][0] == "num") or subject[1][0] == "list"):
        return True  # WL avalia 0^2 -> 0 e {1,2}^2 -> {1,4} antes de casar
    # FLAT: padrão Add/Mul (Times/Plus achatam/reordenam no WL; o motor é
    # estrutural): aridade diferente, literal no padrão, ou sujeito Power
    # sobre Add/Mul (ex.: (a*b)^2 casa x_*y_ no WL).
    if pattern[0] not in ("addp", "mulp"):
        return False
    if subject[0] in ("add", "mul"):
        return len(subject[1]) != len(pattern[1]) or has_literal_leaf(pattern)
    if subject[0] == "pow" and subject[1][0] in ("add", "mul"):
        return True
    return False

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=1337)
    ap.add_argument("--bases", type=int, default=24)
    ap.add_argument("--mutations", type=int, default=4, help="mutações por base")
    ap.add_argument("--exe", default=os.path.join(ROOT, "ui/build-adapter/smu_adapter.exe"))
    ap.add_argument("--wolframscript",
                    default=r"C:\Program Files\Wolfram Research\WolframScript\wolframscript.exe")
    ap.add_argument("--skip-wl", action="store_true")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    import random
    rng = random.Random(args.seed)
    cases = []  # (subject, pattern, origem)
    for i in range(args.bases):
        subject, pattern = BASES[i % len(BASES)]
        cases.append((subject, pattern, "base"))
        for _ in range(args.mutations):
            side = rng.choice(["subject", "pattern"])
            ns, np_, desc = mutate(rng, subject, pattern, side)
            if desc:
                cases.append((ns, np_, desc))

    repl_lines = [f"matchq({repl_subject(s)}, {repl_pattern(p)})" for s, p, _ in cases]
    repl_results, proc = run_repl(args.exe, repl_lines)
    if len(repl_results) != len(cases):
        print(f"erro: REPL devolveu {len(repl_results)} resultados para {len(cases)} casos",
              file=sys.stderr)
        print(proc.stderr[-2000:], file=sys.stderr)
        return 2

    wl_results = None
    if not args.skip_wl:
        wl_lines = [f"Print[MatchQ[{wl_subject(s)}, {wl_pattern(p)}]]" for s, p, _ in cases]
        wl_path = os.path.join(ROOT, "tmp", "pattern_mutation_oracle.wl")
        os.makedirs(os.path.dirname(wl_path), exist_ok=True)
        wl_results, wl_proc = run_wolframscript(args.wolframscript, wl_path, wl_lines)
        if len(wl_results) != len(cases):
            print(f"aviso: WL devolveu {len(wl_results)} True/False para {len(cases)} casos "
                  f"(stderr: {wl_proc.stderr[-500:]})", file=sys.stderr)

    counts = {"AGREE": 0, "DIVERGE-EXPECTED": 0, "DIVERGE-UNEXPECTED": 0,
              "REPL-ERROR": 0, "WL-ERROR": 0}
    bad = []
    for idx, ((subject, pattern, origin), repl_line, repl_res) in enumerate(
            zip(cases, repl_lines, repl_results)):
        rb = repl_bool(repl_res)
        if rb is None:
            counts["REPL-ERROR"] += 1
            bad.append({"case": idx, "origin": origin, "repl": repl_line, "repl_out": repl_res})
            continue
        if wl_results is None or idx >= len(wl_results):
            counts["WL-ERROR"] += 1
            continue
        wb = wl_results[idx] == "True"
        if rb == wb:
            counts["AGREE"] += 1
        elif allowed_divergence(subject, pattern):
            counts["DIVERGE-EXPECTED"] += 1
        else:
            counts["DIVERGE-UNEXPECTED"] += 1
            bad.append({"case": idx, "origin": origin, "repl": repl_line,
                        "repl_out": repl_res, "wl": wl_lines[idx], "wl_out": wl_results[idx]})

    print(f"pattern_mutation: {len(cases)} casos (seed={args.seed}) — " +
          " ".join(f"{k}={v}" for k, v in counts.items()))
    for entry in bad:
        print("  FALHA:", json.dumps(entry, ensure_ascii=False))
    if args.json:
        print(json.dumps({"counts": counts, "failures": bad}, ensure_ascii=False, indent=2))
    return 1 if counts["DIVERGE-UNEXPECTED"] or counts["REPL-ERROR"] else 0

if __name__ == "__main__":
    sys.exit(main())
