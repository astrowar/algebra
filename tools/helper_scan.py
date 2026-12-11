"""Helpers definidos em .cpp por modulo; nomes repetidos entre modulos = duplicacao."""
import os, re, collections

ROOT = r'C:/dev/algebra'
IDENT = re.compile(r'([A-Za-z_][A-Za-z0-9_]*)\s*(?:\([^)]*$|$)')

per_file = {}
for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
    for f in sorted(fs):
        if not f.endswith('.cpp'):
            continue
        rel = os.path.relpath(dp + '/' + f, ROOT).replace(os.sep, '/')
        # src/<camada>/<modulo>/arquivo.cpp -> o MODULO (a camada nao é módulo)
        parts = rel.split('/')
        module = parts[2] if len(parts) > 3 and parts[1] in ('core', 'frontend') else rel
        names = set()
        try:
            src = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read()
        except OSError:
            continue
        for line in src.splitlines():
            if not line or line[0].isspace() or line.lstrip().startswith(('//', '#', '*')):
                continue
            head = line.split('//')[0]
            if '(' not in head:
                continue
            left = head.split('(')[0]
            if '=' in left or 'return' in left or left.count('<') != left.count('>'):
                continue
            ms = IDENT.findall(left + ' ')
            if ms:
                n = ms[-1]
                if n not in ('if', 'for', 'while', 'switch', 'catch', 'sizeof'):
                    names.add(n)
        per_file[(module, f)] = names

name2 = collections.defaultdict(list)
for (mod, f), ns in per_file.items():
    for n in ns:
        name2[n].append((mod, f))

shared = [(n, v) for n, v in name2.items() if len(set(m for m, _ in v)) > 1]
shared.sort(key=lambda x: (-len(set(m for m, _ in x[1])), x[0]))
print('=== helpers com MESMO nome em modulos diferentes ===')
for n, v in shared:
    mods = sorted(set(m for m, _ in v))
    print('%-24s %s' % (n, ', '.join(mods)))
print('\nnomes compartilhados entre modulos:', len(shared))
print('total de helpers locais definidos:', sum(len(v) for v in per_file.values()))