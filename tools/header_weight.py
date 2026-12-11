#!/usr/bin/env python3
"""header_weight.py — media o peso REAL de cada header público.

Roda o pré-processador (g++ -E) num TU-minúsculo que apenas inclui um header
de cada vez e mede:

  * expandido : bytes depois da expansão de macros/includes (o custo que todo
                TU que inclui esse header paga);
  * linhas    : linhas do arquivo fonte (métrica crua, para contraste);
  * deps      : quantos arquivos .hpp/.h o pré-processador tocou (--tree com
                -H conta os níveis), incluindo STL.

Uso:
  py tools/header_weight.py            # todos os headers, ordenado por peso
  py tools/header_weight.py --top 15   # só os maiores
  py tools/header_weight.py --filter simplify

Saída: tabela ordenada decrescente pela coluna EXPANDIDO.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INCLUDE = os.path.join(REPO, 'include')


def find_gxx():
    for name in ('g++', 'c++'):
        path = None
        try:
            out = subprocess.run(['where', name], capture_output=True, text=True)
            if out.returncode == 0:
                path = out.stdout.strip().splitlines()[0]
        except OSError:
            pass
        if path:
            return path
    sys.exit('g++ nao encontrado no PATH')


def etl_root():
    root = os.path.abspath(os.path.join(REPO, '..', 'etl'))
    if os.path.exists(os.path.join(root, 'include', 'etl', 'vector.hpp')):
        return [os.path.join(root, 'include')]
    return []


def measure(header, gxx, extra_inc):
    """Retorna (expandido_bytes, linhas_fonte, deps_algebra, deps_total)."""
    rel = os.path.relpath(header, INCLUDE).replace(os.sep, '/')

    with tempfile.NamedTemporaryFile('w', suffix='.cpp', delete=False,
                                     encoding='utf-8') as tu:
        tu.write(f'#include <{rel}>\n')
        tu_path = tu.name
    try:
        proc = subprocess.run([gxx, '-std=gnu++20', '-fsyntax-only', '-x', 'c++',
                               '-I', INCLUDE, *[f'-I{p}' for p in extra_inc], tu_path],
                              capture_output=True, text=True, timeout=60)
        ok = proc.returncode == 0

        # Segunda passada com -E para medir a expansão real.
        proc_e = subprocess.run(
            [gxx, '-std=gnu++20', '-E', '-x', 'c++',
             '-I', INCLUDE, *[f'-I{p}' for p in extra_inc], tu_path],
            capture_output=True, text=True, timeout=60)
        expanded = len(proc_e.stdout.encode('utf-8', 'replace'))

        # Árvore de dependências (-H marca cada include com sua profundidade).
        proc_h = subprocess.run(
            [gxx, '-std=gnu++20', '-fsyntax-only', '-H', '-x', 'c++',
             '-I', INCLUDE, *[f'-I{p}' for p in extra_inc], tu_path],
            capture_output=True, text=True, timeout=60)
    finally:
        os.unlink(tu_path)
    deps_alg, deps_tot = 0, 0
    seen = set()
    for line in proc_h.stderr.splitlines():
        # -H output: ". path", ".. path", ... — one dot per include depth.
        stripped = line.lstrip('.')
        if not stripped or stripped == line:
            continue
        path = stripped.strip()
        if not path or path in seen:
            continue
        seen.add(path)
        deps_tot += 1
        norm = path.replace('\\', '/')
        if '/include/algebra/' in norm or norm.startswith('include/algebra/'):
            deps_alg += 1

    with open(header, 'rb') as f:
        src_lines = f.read().count(b'\n') + 1
    return expanded, src_lines, deps_alg, deps_tot, ok


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--top', type=int, default=25, help='quantos mostrar')
    ap.add_argument('--filter', default='', help='substring do caminho do header')
    ap.add_argument('--workers', type=int, default=8)
    args = ap.parse_args()

    gxx = find_gxx()
    extra = etl_root()
    headers = []
    for root, _dirs, files in os.walk(INCLUDE):
        for f in files:
            if f.endswith('.hpp'):
                p = os.path.join(root, f)
                if args.filter and args.filter not in p:
                    continue
                headers.append(p)

    rows = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
        futs = {ex.submit(measure, h, gxx, extra): h for h in headers}
        done = 0
        for fut in concurrent.futures.as_completed(futs):
            h = futs[fut]
            rel = os.path.relpath(h, INCLUDE).replace(os.sep, '/')
            try:
                exp, lines, d_alg, d_tot, ok = fut.result()
            except Exception as exc:  # noqa: BLE001
                exp, lines, d_alg, d_tot, ok = -1, -1, -1, -1, False
                print(f'ERRO {rel}: {exc}', file=sys.stderr)
            rows.append((rel, exp, lines, d_alg, d_tot, ok))
            done += 1
            if done % 20 == 0:
                print(f'  ... {done}/{len(headers)}', file=sys.stderr)

    rows.sort(key=lambda r: r[1], reverse=True)
    print(f"{'HEADER':52} {'EXPANDIDO':>12} {'LINHAS':>7} {'DEPS alg':>9} {'DEPS tot':>9}")
    print('-' * 92)
    for rel, exp, lines, d_alg, d_tot, ok in rows[:args.top]:
        mark = '' if ok else '  <- FALHA AO COMPILAR'
        print(f'{rel:52} {exp:>12,} {lines:>7} {d_alg:>9} {d_tot:>9}{mark}')


if __name__ == '__main__':
    main()