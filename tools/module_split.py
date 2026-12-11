"""Split one archive into per-module .a files and draw the module dependency graph.

Why: `libalgebra.a` is a single artifact, so the organisation of the code is only
visible by reading CMakeLists. This tool answers three questions with the REAL
artifact instead of an estimate:

  1. which object belongs to which module (by source path under src/<module>/);
  2. what each module costs (.text) and how big each one is;
  3. which module calls which — edges come from undefined `algebra::` symbols
     resolved against the definitions of the other modules, so the graph is the
     call graph at link granularity, not a guess from #include lines.

Output: build-modlibs/modules/libalgebra_<module>.a  +  a report on stdout.

    python tools/module_split.py <path/to/libalgebra.a> [out-dir]

Caveats it handles or reports honestly:
  * two sources may share a basename (`replace.cpp` lives in manipulation AND
    rewrite) — members are matched by content signature when the name is ambiguous;
  * references to libstdc++/CRT are NOT edges: they resolve in the executable;
  * a module archive has unresolved externals by design — it is a slice, not a product.
"""
import collections
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']


def run(cmd, cwd=None):
    return subprocess.run(cmd, capture_output=True, text=True, cwd=cwd).stdout


AR = sys.argv[1]
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'build-modlibs', 'modules')

# ── module -> its sources, straight from the tree ────────────────────────────────
src_by_basename = collections.defaultdict(list)
for dirpath, _, files in os.walk(os.path.join(ROOT, 'src')):
    for f in files:
        if f.endswith('.cpp'):
            rel = os.path.relpath(os.path.join(dirpath, f), ROOT).replace(os.sep, '/')
            src_by_basename[f].append(rel)

ex = tempfile.mkdtemp()
run(['ar', 'x', AR], cwd=ex)
members = sorted(f for f in os.listdir(ex) if f.endswith('.obj'))

# A member's module: unique basename match wins; otherwise disambiguate by the
# symbols the object defines (that is what actually tells the two replace.cpp apart).
defined = {}
for m in members:
    syms = set()
    for line in run(['nm', '--defined-only', m], cwd=ex).splitlines():
        parts = line.split()
        if len(parts) >= 2 and parts[-2] in ('T', 't', 'W', 'w', 'i'):
            syms.add(parts[-1].removeprefix('.text$'))
    defined[m] = syms


def module_of(member):
    base = member[:-4] if member.endswith('.obj') else member
    cands = src_by_basename.get(base, [])
    if len(cands) == 1:
        return os.path.basename(os.path.dirname(cands[0])), cands[0]
    if not cands:
        return '?', '?'
    best, best_hit = None, -1
    for src in cands:
        stem = os.path.splitext(os.path.basename(src))[0]
        hit = sum(1 for s in defined[member] if ('7' + stem) in s or stem in s)
        if hit > best_hit:
            best, best_hit = src, hit
    return os.path.basename(os.path.dirname(best)), best


mod_of_member = {m: module_of(m) for m in members}
ambiguous = [m for m in members if len(src_by_basename.get(m[:-4], [])) > 1]

# ── sizes ────────────────────────────────────────────────────────────────────────
size_of = {}
for m in members:
    out = run(['size', m], cwd=ex).splitlines()
    size_of[m] = int(out[1].split()[0]) if len(out) > 1 else 0

per_mod_text = collections.Counter()
per_mod_count = collections.Counter()
for m, (mod, _src) in mod_of_member.items():
    per_mod_text[mod] += size_of[m]
    per_mod_count[mod] += 1

# ── dependency edges: undefined algebra symbol -> defining module ────────────────
symbol_owner = {}
for m in members:
    for s in defined[m]:
        symbol_owner.setdefault(s, mod_of_member[m][0])

edges = collections.Counter()          # (from, to) -> number of distinct symbols
ext_refs = collections.Counter()       # non-algebra external refs (runtime/STL)
for m in members:
    frm = mod_of_member[m][0]
    seen = set()
    for line in run(['nm', '-u', m], cwd=ex).splitlines():
        parts = line.split()
        if len(parts) < 2 or parts[-2] != 'U':
            continue
        sym = parts[-1]
        if not sym.startswith('_ZN7algebra'):
            ext_refs[sym.split('(')[0][:40]] += 1
            continue
        to = symbol_owner.get(sym)
        if to and to != frm:
            seen.add((frm, to))
    for e in seen:
        edges[e] += 1

# ── write one archive per module ─────────────────────────────────────────────────
os.makedirs(OUT, exist_ok=True)
written = []
mods = sorted(per_mod_text, key=lambda k: -per_mod_text[k])
for mod in mods:
    dst = tempfile.mkdtemp()
    objs = [m for m in members if mod_of_member[m][0] == mod]
    for o in objs:
        shutil.copy(os.path.join(ex, o), dst)
    path = os.path.join(OUT, f'libalgebra_{mod}.a')
    run(['ar', 'rc', path] + sorted(os.listdir(dst)), cwd=dst)
    written.append(path)

# ── report ───────────────────────────────────────────────────────────────────────
total = sum(size_of.values())
print(f'archive: {os.path.basename(AR)}   objects: {len(members)}   .text total: {total} B')
if ambiguous:
    print(f'basenames ambiguos resolvidos por simbolo definido: {", ".join(sorted(set(m[:-4] for m in ambiguous)))}')
print(f'\n{"modulo":20} {"cpp":>4} {".text":>9} {"%":>5}  depende de')
for mod in mods:
    deps = sorted({to for (frm, to) in edges if frm == mod})
    dep_s = ', '.join(deps) if deps else '(folha)'
    print(f'{mod:20} {per_mod_count[mod]:>4} {per_mod_text[mod]:>9} '
          f'{100*per_mod_text[mod]/total:>4.1f}%  {dep_s}')

print('\narestas (modulo -> modulo, simbolos distintos):')
for (frm, to), n in edges.most_common():
    print(f'  {frm:>18} -> {to:<18} {n}')

# ciclos: acoplamento que impede corte
adj = collections.defaultdict(set)
for (frm, to) in edges:
    adj[frm].add(to)


def find_cycles(nodes):
    found, stack, state = [], [], {}

    def dfs(u):
        state[u] = 1
        stack.append(u)
        for v in sorted(adj[u]):
            if state.get(v, 0) == 1:
                i = stack.index(v)
                found.append(stack[i:] + [v])
            elif state.get(v, 0) == 0:
                dfs(v)
        state[u] = 2
        stack.pop()

    for n in nodes:
        if state.get(n, 0) == 0:
            dfs(n)
    return found


cycles = find_cycles(sorted(adj))
print(f'\nciclos de dependencia: {len(cycles)}')
for c in cycles[:12]:
    print('  ' + ' -> '.join(c))
leaves = [m for m in mods if not any(frm == m for (frm, _) in edges)]
roots = [m for m in mods if not any(to == m for (_, to) in edges)]
print(f'\nfolhas (na sao chamadas por ninguém): {", ".join(leaves) or "-"}')
print(f'raizes (chamam ninguém / são a API): {", ".join(roots) or "-"}')
print(f'\n{len(written)} arquivos gravados em {OUT}')