#!/usr/bin/env python3
"""archive_text.py — soma REAL de .text dos objetos de um alvo (proxy de ROM).

`bin_size.py` reportava o mesmo número para builds com flags diferentes; isto lê as seções
de cada .obj (objdump -h) e soma `.text*`, por módulo e no total. É a medida que importa
quando o alvo é flash: código que não cabe não roda — lento é aceitável, não caber não.

Uso: py tools/archive_text.py <build-dir> [--module MOD] [--top N]
"""
import argparse
import collections
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
BS = chr(92)
SEC = re.compile(r'^\s*\d+\s+(\.text\S*)\s+([0-9a-f]{8,})')
LIB_DIRS = ('algebra_core.dir', 'algebra_frontend.dir', 'algebra_numeric.dir')


def text_bytes(obj):
    p = subprocess.run(['objdump', '-h', obj], capture_output=True, text=True)
    return sum(int(m.group(2), 16) for line in p.stdout.splitlines()
               if (m := SEC.match(line)))


def module_of(path):
    n = path.replace(BS, '/')
    m = re.search(r'/(core|frontend)/([^/]+)/[^/]+[.]cpp[.]obj$', n)
    if m:
        return m.group(2)
    m = re.search(r'/src/([^/]+)/[^/]+[.]cpp[.]obj$', n)
    return m.group(1) if m else '?'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('build_dir')
    ap.add_argument('--module')
    ap.add_argument('--top', type=int, default=12)
    args = ap.parse_args()

    total = 0
    per_mod = collections.Counter()
    for dp, _d, fs in os.walk(os.path.join(args.build_dir, 'CMakeFiles')):
        d = dp.replace(BS, '/')
        if not any(k in d for k in LIB_DIRS):
            continue
        for f in fs:
            if not f.endswith('.obj'):
                continue
            p = os.path.join(dp, f)
            b = text_bytes(p)
            total += b
            per_mod[module_of(p)] += b

    print(f'{args.build_dir}: .text core+frontend+numeric = {total / 1024:.1f} KB')
    if args.module:
        print(f'  módulo {args.module}: {per_mod[args.module] / 1024:.1f} KB')
    else:
        for m, b in per_mod.most_common(args.top):
            print(f'   {b / 1024:8.1f} KB  {m}')
    return 0


if __name__ == '__main__':
    sys.exit(main())