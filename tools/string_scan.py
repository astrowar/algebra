#!/usr/bin/env python3
"""string_scan.py — inventário de std::string no CORE do repositório.

Varre include/ e src/ (o Core), exclui as fronteiras por definição
(parser/ e frontend/) e reporta TODOS os usos de std::string em CÓDIGO
(comentários e std::string_view não contam):

  * por arquivo: contagem + primeiras linhas com o trecho;
  * agrupado por módulo, ordenado pela dívida (maior primeiro);
  * cruza com tests/string_budget_allow.txt e marca novos/stale.

Uso:
  py tools/string_scan.py              # relatório completo
  py tools/string_scan.py --top 15     # só os maiores arquivos
  py tools/string_scan.py --src        # inclui .cpp de src/ (dívida total)
  py tools/string_scan.py --json out.json
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

# Fronteiras por regra: entrada (parser) e apresentação (frontend/report).
EXEMPT_PREFIXES = ('include/algebra/parser/', 'src/frontend/')
BLOCK_ALLOW = 'tests/string_budget_allow.txt'

STRING_RE = re.compile(r'std::string(?!_view|[a-zA-Z_])')
INCLUDE_RE = re.compile(r'#\s*include\s*<string>')


def strip_comments(line: str) -> str:
    # Remove // ...; bloco /* */ não aparece nesta árvore fora de comentários já em //
    return re.sub(r'//.*$', '', line)


def scan_file(path: str):
    hits = []          # (lineno, trecho)
    has_include = False
    with open(path, encoding='utf-8', errors='replace') as f:
        for i, raw in enumerate(f, 1):
            line = strip_comments(raw)
            if INCLUDE_RE.search(line):
                has_include = True
            m = STRING_RE.search(line)
            if m:
                snippet = line.strip()[:90]
                hits.append((i, snippet))
    return hits, has_include


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--top', type=int, default=0)
    ap.add_argument('--src', action='store_true', help='incluir .cpp de src/ também')
    ap.add_argument('--json', default='')
    args = ap.parse_args()

    roots = ['include']
    if args.src:
        roots.append('src')

    rows = {}   # path -> (hits, has_include)
    for root in roots:
        for dirpath, dirs, files in os.walk(root):
            dirs[:] = [d for d in dirs if d not in ('.git',)]
            for f in sorted(files):
                if not f.endswith(('.hpp', '.cpp')):
                    continue
                p = os.path.join(dirpath, f).replace('\\', '/')
                if any(p.startswith(pre) for pre in EXEMPT_PREFIXES):
                    continue
                if args.src is False and f.endswith('.cpp'):
                    continue    # default: só headers públicos/privados
                hits, inc = scan_file(p)
                if hits or inc:
                    rows[p] = (hits, inc)

    # Módulo = primeiro segmento após include/algebra/ ou src/
    def module_of(p: str) -> str:
        parts = p.split('/')
        return parts[2] if parts[0] == 'include' else parts[1]

    by_mod = {}
    for p, (hits, inc) in rows.items():
        by_mod.setdefault(module_of(p), []).append((p, len(hits), inc))

    allow = set()
    if os.path.exists(BLOCK_ALLOW):
        allow = {l.strip().replace('\\', '/') for l in open(BLOCK_ALLOW, encoding='utf-8')
                 if l.strip() and not l.startswith('#')}

    print('%-24s %5s %7s   %s' % ('MODULO', 'ARQ', 'USOS', 'STATUS vs budget'))
    print('-' * 78)
    total_files = total_uses = 0
    for mod in sorted(by_mod, key=lambda m: -sum(u for _, u, _ in by_mod[m])):
        entries = sorted(by_mod[mod], key=lambda e: -e[1])
        n_files = len(entries)
        n_uses = sum(u for _, u, _ in entries)
        statuses = []
        for p, u, _inc in entries:
            st = 'FROZEN' if p in allow else 'NEW!!'
            statuses.append(st)
        flag = '  <-- FORA DO BUDGET' if 'NEW!!' in statuses else ''
        print('%-24s %5d %7d   %s%s' % (mod, n_files, n_uses,
                                        ','.join(sorted(set(statuses))), flag))
        total_files += n_files
        total_uses += n_uses

    print('-' * 78)
    print('TOTAL: %d arquivos, %d usos de código' % (total_files, total_uses))

    stale = allow - set(rows.keys())
    hdr_stale = {s for s in stale if s.startswith('include/')}
    if hdr_stale:
        print('\nSTALE no budget (limpos, remover de %s):' % BLOCK_ALLOW)
        for s in sorted(hdr_stale):
            print('  ', s)

    if args.top:
        print('\n== TOP %d ARQUIVOS ==' % args.top)
        flat = sorted(rows.items(), key=lambda kv: -len(kv[1][0]))[:args.top]
        for p, (hits, inc) in flat:
            print('\n%s  (%d usos%s)' % (p, len(hits), ', +include <string>' if inc else ''))
            for ln, snip in hits[:6]:
                print('   %4d: %s' % (ln, snip))
            if len(hits) > 6:
                print('   ... +%d linhas' % (len(hits) - 6))

    if args.json:
        data = {p: {'uses': len(h), 'include_string': inc,
                    'lines': [ln for ln, _ in h]}
                for p, (h, inc) in rows.items()}
        with open(args.json, 'w', encoding='utf-8') as f:
            json.dump(data, f, indent=1)
        print('\nJSON gravado:', args.json)


if __name__ == '__main__':
    main()