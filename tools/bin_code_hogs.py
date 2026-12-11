#!/usr/bin/env python3
"""bin_code_hogs.py — onde o código da lib REALLY vai parar.

Duas visões complementares do binário LINKADO (pós-dedup de COMDAT):

  1. por FUNÇÃO: nm --print-size --size-sort no exe consumidor; símbolos
     mapeados para módulos via namespaces (algebra::detail::<mod>::...).
  2. por OBJETO do archive (com aviso de duplicatas por-TU).

Uso: py tools/bin_code_hogs.py [exe] [archive]
"""
import collections
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
EXE = sys.argv[1] if len(sys.argv) > 1 else 'build-gcc/algebra_demo.exe'
AR = sys.argv[2] if len(sys.argv) > 2 else 'build-gcc/libalgebra.a'


def demangle(names):
    if not names:
        return []
    p = subprocess.run(['c++filt'], input='\n'.join(names),
                       capture_output=True, text=True)
    return p.stdout.splitlines()


# ── 1) funções do exe linkado ────────────────────────────────────────────────
out = subprocess.run(['nm', '--print-size', '--size-sort', EXE],
                     capture_output=True, text=True).stdout
funcs = []          # (size, mangled, demangled)
for line in out.splitlines():
    m = re.match(r'^([0-9a-f]+)\s+([0-9a-f]+)\s+[TtWw]\s+(\S+)', line)
    if m:
        funcs.append((int(m.group(2), 16), m.group(3)))
funcs.sort(key=lambda f: -f[0])
mangled = [f[1] for f in funcs]
dem = demangle(mangled)

MOD_PAT = [
    (r'algebra::detail::elementary', 'elementary'),
    (r'algebra::detail::simplify', 'simplify'),
    (r'algebra::detail::equality|algebra::check_equality', 'equality'),
    (r'algebra::detail::domain', 'domain'),
    (r'algebra::detail::polynomial|algebra::detail::poly_ops', 'polynomial'),
    (r'algebra::detail::systems', 'systems'),
    (r'algebra::detail::solve', 'solve'),
    (r'algebra::detail::canonicalize|algebra::detail::match', 'matching/canon'),
    (r'algebra::engine', 'integration_engine'),
    (r'algebra::detail::parser', 'parser'),
    (r'algebra::detail::axeval|algebra::Pattern|algebra::Rule|algebra::make_rule|algebra::detail::rewrite', 'rules/rewrite'),
    (r'algebra::detail::rational', 'rational'),
    (r'algebra::detail::eliminate', 'eliminate'),
    (r'algebra::detail::expr|algebra::Expr|algebra::NumValue|algebra::N\b|algebra::Rational\b', 'core/expr/numeric'),
    (r'algebra::detail::text|algebra::intern|algebra::name_of|algebra::Var\b|algebra::SameVar', 'core infra'),
    (r'algebra::(simplify|expand|factor|collect|apart|cancel|together|horner|parts|replace|coefficient|refine|trig_|derivative|integrate|solve_systems|parse)', 'manipulation API'),
]
STL_PAT = r'(std::__cxx11|std::|__gnu_cxx|operator|_ZSt|_ZNK?St|memcpy|memset)'

by_mod = collections.Counter()
top_funcs = []
for (sz, mm), name in zip(funcs, dem):
    top_funcs.append((sz, mm, name))
    if re.search(STL_PAT, mm):
        by_mod['STL/runtime (templates)'] += sz
        continue
    hit = None
    for pat, mod in MOD_PAT:
        if re.search(pat, name):
            hit = mod
            break
    by_mod[hit or 'outros algebra'] += sz

print('== TOP 20 FUNÇÕES (exe linkado %s) ==' % EXE)
for sz, mm, name in top_funcs[:20]:
    short = name if len(name) <= 88 else name[:85] + '...'
    print('%7.1f KB  %s' % (sz / 1024, short))

print('\n== AGREGADO POR MÓDULO (funções do exe) ==')
for mod, sz in by_mod.most_common(14):
    print('%8.1f KB  %5.1f%%  %s' % (sz / 1024, 100.0 * sz / max(1, sum(by_mod.values())), mod))