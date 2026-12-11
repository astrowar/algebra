#!/usr/bin/env python3
"""member_scan.py — quantos MÉTODOS cada classe pública ainda tem.

Serve a política "Dados != Função" (2026-12-11): antes de remover método de alguma classe,
mede-se o raio de impacto. Conta declarações de membro em headers públicos (parser fora) e
classifica o que é LEGÍTIMO ficar: construtor/destrutor trivial, accessor de campo e
constexpr (Rational precisa avaliar em expressão constante).

Uso: py tools/member_scan.py [--top N] [--class NAME]
"""
import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
BS = chr(92)

CLS = re.compile(r'^\s*(?:class|struct)\s+([A-Z][A-Za-z0-9_]*)')
METH = re.compile(
    r'^\s{4}(?:\[\[[^\]]*\]\]\s*)?(?:static\s+|constexpr\s+|virtual\s+|inline\s+|explicit\s+)*'
    r'[A-Za-z_~][A-Za-z0-9_:<>,&*\s\[\]]*?\b(~?[A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*'
    r'(?:const\s*)?(?:noexcept\s*)?(?:->[^;{]*)?[;{]')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--root', default='include/algebra')
    ap.add_argument('--top', type=int, default=18)
    ap.add_argument('--class', dest='cls')
    args = ap.parse_args()

    per_class = collections.Counter()
    per_class_file = {}
    constexpr = collections.Counter()
    total = 0
    for dp, _d, fs in os.walk(args.root):
        if '/parser' in dp.replace(BS, '/'):
            continue
        for f in fs:
            if not f.endswith('.hpp'):
                continue
            path = os.path.join(dp, f).replace(BS, '/')
            rel = path.replace('include/algebra/', '')
            cur = None
            for line in open(path, encoding='utf-8').read().split('\n'):
                m = CLS.match(line)
                if m:
                    cur = m.group(1)
                    continue
                if line.strip() in ('};', '}'):
                    cur = None
                if not cur or 'friend' in line or '=' in line.split('(')[0]:
                    continue
                if METH.match(line):
                    per_class[(rel, cur)] += 1
                    per_class_file[cur] = rel
                    if 'constexpr' in line:
                        constexpr[cur] += 1
                    total += 1

    print(f'{total} métodos declarados em {len(per_class)} classes '
          f'({sum(constexpr.values())} constexpr)')
    rows = [(k, v) for k, v in per_class.most_common(args.top)
            if not args.cls or k[1] == args.cls]
    print('\nCLASSE                 métodos  constexpr   header')
    for (rel, cls), n in rows:
        print(f'  {cls:<20} {n:5d} {constexpr[cls]:8d}   {rel}')
    return 0


if __name__ == '__main__':
    sys.exit(main())