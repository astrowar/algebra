"""Rank functions by sampled CPU weight from an xperf `-a profile -detail` report.

Usage: python tools/profile_rank.py <hotspots.txt> <process.exe> [topN]

Lines look like:
    algebra_tests.exe (17172),      1000,       0.00,   module!Function Name
Only rows whose process matches are kept; own-code rows (module == process)
are ranked individually, everything else is bucketed per module (heap/RT/kernel).
"""
import collections
import re
import sys

LINE = re.compile(r'^\s*(.+?\(\s*\d+\)),\s*(\d+),\s*([\d.]+),\s*(.*)$')


def main() -> int:
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    path, proc, top_n = sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 15
    proc_l = proc.lower()

    total = 0
    own: collections.Counter = collections.Counter()
    ext: collections.Counter = collections.Counter()
    with open(path, encoding='utf-8', errors='replace') as fh:
        for line in fh:
            m = LINE.match(line)
            if not m:
                continue
            name, weight, rest = m.group(1), int(m.group(2)), m.group(4).strip()
            if not name.lower().startswith(proc_l):
                continue
            mod, _, fn = rest.rpartition('!')
            total += weight
            if mod.strip().lower() == proc_l:
                own[fn.strip()] += weight
            else:
                ext[(mod.strip() or '"?"')] += weight

    if total == 0:
        print(f'Nenhuma amostra encontrada para {proc} em {path}')
        return 1

    own_sum = sum(own.values())
    print(f'amostras do processo: {total:,}  |  codigo proprio: {own_sum:,}'
          f' ({100 * own_sum / total:.1f}%)  |  externo: {total - own_sum:,}'
          f' ({100 * (total - own_sum) / total:.1f}%)')
    print(f'\n{"%proc":>6}  {"funcao (self CPU)":<90}')
    for fn, w in own.most_common(top_n):
        print(f'{100 * w / total:6.2f}  {fn[:90]}')
    print('\n  modulos externos (heap/RT/SO):')
    for mod, w in ext.most_common(5):
        print(f'  {100 * w / total:6.2f}  [{mod}]')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())