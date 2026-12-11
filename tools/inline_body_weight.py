#!/usr/bin/env python3
"""inline_body_weight.py — QUANTO pesa cada corpo definido em header público.

`hygiene.header_bodies` congela ARQUIVOS; esta medição responde a pergunta que aquele gate
não faz: quanto desse volume é corpo GRANDE (o que gera cópia por TU e custa bytes) e
quanto é acessor de uma linha / constexpr / template (que não custa nada e PRECISA estar
no header). Sem isso, a regra "nada em header" vira dogma em vez de decisão.

Classifica por tamanho do corpo (linhas do '{' à chave de fechamento):
  trivial (<=3)  accessor/construtor de uma linha — inlinar é o certo
  pequeno (4-10) limítrofe: depende do corpo, não do local
  médio  (11-30) candidato a sair para uma TU
  grande (>30)   sai sem discussão (foi daqui que vieram os 513 KB)

Uso: py tools/inline_body_weight.py [--top N] [--file PATH]
"""
import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
BS = chr(92)

SIG = re.compile(
    r'^\s*((?:\[\[nodiscard\]\]\s*)?(?:constexpr\s+|inline\s+|static\s+|auto|void|int|'
    r'[A-Za-z_][A-Za-z0-9_:<>,&*\s]*?)\b[A-Za-z_~][A-Za-z0-9_]*\s*\([^;]*\))\s*'
    r'(?:const\s*)?(?:noexcept\s*)?\{\s*$')
CONTROL = re.compile(r'\b(if|for|while|switch|else|catch)\s*\(')


def scan(path):
    out = []
    lines = open(path, encoding='utf-8').read().split('\n')
    i = 0
    while i < len(lines):
        line = lines[i]
        if SIG.match(line) and not CONTROL.search(line) \
                and not line.strip().startswith('//'):
            depth = line.count('{') - line.count('}')
            j = i
            while depth > 0 and j + 1 < len(lines):
                j += 1
                depth += lines[j].count('{') - lines[j].count('}')
            out.append((j - i + 1, path.replace(BS, '/'), i + 1, line.strip()[:64]))
            i = j
        i += 1
    return out


def bucket(n):
    if n <= 3:
        return 'trivial (<=3)'
    if n <= 10:
        return 'pequeno (4-10)'
    if n <= 30:
        return 'médio (11-30)'
    return 'grande (>30)'


BUCKET_ORDER = ['trivial (<=3)', 'pequeno (4-10)', 'médio (11-30)', 'grande (>30)']


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--root', default='include/algebra')
    ap.add_argument('--top', type=int, default=10)
    ap.add_argument('--file')
    args = ap.parse_args()

    rows = []
    for dp, _d, fs in os.walk(args.root):
        if '/parser' in dp.replace(BS, '/'):
            continue                      # parser é fronteira por definição
        for f in fs:
            if f.endswith('.hpp'):
                rows += scan(os.path.join(dp, f))

    total_lines = sum(r[0] for r in rows) or 1
    per_bucket = collections.Counter()
    per_bucket_lines = collections.Counter()
    per_file = collections.Counter()
    per_file_defs = collections.Counter()
    for n, p, ln, sig in rows:
        b = bucket(n)
        per_bucket[b] += 1
        per_bucket_lines[b] += n
        key = p.replace('include/algebra/', '')
        per_file[key] += n
        per_file_defs[key] += 1

    print(f'{len(rows)} definições inline em {len(per_file)} headers públicos; '
          f'{total_lines} linhas de corpo')
    print('\nPOR TAMANHO DE CORPO:')
    for b in BUCKET_ORDER:
        share = 100.0 * per_bucket_lines[b] / total_lines
        print(f'  {b:>16}: {per_bucket[b]:3d} defs, '
              f'{per_bucket_lines[b]:5d} linhas ({share:4.1f}% do volume)')
    print('\nTOP ARQUIVOS POR VOLUME DE CORPO:')
    for p, n in per_file.most_common(args.top):
        print(f'  {n:5d} linhas em {per_file_defs[p]:3d} defs   {p}')
    if args.file:
        print(f'\nCORPOS EM {args.file}:')
        for n, p, ln, sig in sorted([r for r in rows if args.file in r[1]],
                                    key=lambda r: -r[0]):
            print(f'  {n:4d} linhas  :{ln:<4d} [{bucket(n):16s}] {sig}')
    return 0


if __name__ == '__main__':
    sys.exit(main())