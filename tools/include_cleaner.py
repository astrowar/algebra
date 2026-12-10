"""Sweep every public header with clang-tidy's misc-include-cleaner.

Run in header mode: each header becomes the main file, so the check reports which of
ITS OWN includes it does not use. That is the class of problem this project keeps
hitting -- public headers dragging subtrees they never reference (elementary_sign.hpp
pulling domain/domain.hpp, simplify.hpp pulling three internals, ...).

clang-tidy is analysis-only here; it never edits anything. Its verdict is a candidate
list, not a truth: in header mode it produced false positives on this tree (it called
<algebra/expr/expr.hpp> unused inside canonicalize.hpp, while UExpr comes from exactly
there), and `--fix` applied to all of them broke 309 translation units. Use it to FIND
candidates; prove each removal with tools/include_prune.py, which compiles the header
and every TU that includes it before accepting the change.

Usage: python tools/include_cleaner.py [--jobs N] [--out FILE] [--only H...] [--fix]
  default      : report only
  --only       : restrict to specific headers (pilot a batch first)
  --fix        : drop the reported includes -- see the warning above; prefer include_prune.py
"""
import argparse
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INC = os.path.join(ROOT, 'include')


def find_clang_tidy():
    """Locate clang-tidy: PATH first, then the LLVM copy Visual Studio ships."""
    exe = shutil.which('clang-tidy')
    if exe:
        return exe
    candidates = []
    for base in (r'C:\Program Files\LLVM\bin',
                 r'C:\Program Files\Microsoft Visual Studio',
                 r'C:\Program Files (x86)\Microsoft Visual Studio'):
        if not os.path.isdir(base):
            continue
        for dp, _, fs in os.walk(base):
            if 'clang-tidy.exe' in fs:
                candidates.append(os.path.join(dp, 'clang-tidy.exe'))
    # prefer an x64 host tool over ARM64 cross bits
    candidates.sort(key=lambda p: ('x64' not in p, p))
    return candidates[0] if candidates else None


def public_headers():
    out = []
    for dp, _, fs in os.walk(os.path.join(INC, 'algebra')):
        for f in sorted(fs):
            if f.endswith('.hpp'):
                out.append(os.path.join(dp, f))
    return out


UNUSED_RE = re.compile(r':(\d+):(\d+): warning: included header (\S+) is not used directly')

# Headers whose JOB is to re-export: clang-tidy correctly reports every one of their
# includes as "not used directly", but removing them would delete the documented entry
# points. Detected structurally (a file with no declarations of its own) rather than by
# name, so a new aggregator is covered automatically.
def is_pure_aggregator(path):
    txt = open(path, encoding='utf-8', errors='ignore').read()
    for line in txt.splitlines():
        s = line.strip()
        if not s or s.startswith(('//', '#', '{', '}', '/*', '*')):
            continue
        if re.search(r'\b(auto|bool|int|double|void|struct|class|enum|using|namespace|'
                     r'template|inline|constexpr|static)\b|->|=|\(', s):
            return False          # declares something -> a real header
    return True


def scan_header(tidy, path):
    cmd = [tidy,
           '--extra-arg=-std=gnu++20',
           '--extra-arg=-I' + INC.replace(os.sep, '/'),
           '--extra-arg=-I' + os.path.join(ROOT, 'src').replace(os.sep, '/'),
           '--extra-arg=-DALGEBRA_NO_INTEGRATION',
           '-checks=-*,misc-include-cleaner',
           path]
    try:
        r = subprocess.run(cmd, capture_output=True, cwd=ROOT, timeout=600)
    except subprocess.TimeoutExpired:
        return path, [], 'timeout'
    text = (r.stdout + r.stderr).decode(errors='ignore')
    unused = UNUSED_RE.findall(text)
    fatal = 'error:' in text and 'compiler error' in text.lower()
    return path, [(int(ln), hdr) for ln, _c, hdr in unused], ('fatal' if fatal else '')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--jobs', type=int, default=10)
    ap.add_argument('--out', default=None)
    ap.add_argument('--fix', action='store_true')
    ap.add_argument('--only', nargs='*', default=None,
                    help='restrict to these headers (paths relative to include/ or '
                         'absolute); use for a pilot batch before touching the tree')
    args = ap.parse_args()

    tidy = find_clang_tidy()
    if not tidy:
        print('clang-tidy nao encontrado. Instale com: winget install --id LLVM.LLVM -e')
        return 1
    print('clang-tidy: %s' % tidy)

    headers = public_headers()
    aggregators = {os.path.relpath(h, ROOT).replace(os.sep, '/')
                   for h in headers if is_pure_aggregator(h)}
    print('headers publicos: %d | agregadores puros (preservados): %d'
          % (len(headers), len(aggregators)))
    for a in sorted(aggregators):
        print('    preserve: %s' % a.replace('include/algebra/', ''))
    targets = [h for h in headers
               if os.path.relpath(h, ROOT).replace(os.sep, '/') not in aggregators]

    if args.only:
        wanted = set()
        for spec in args.only:
            p = spec.replace(os.sep, '/').replace('include/algebra/', '')
            if not p.endswith('.hpp'):
                p += '.hpp'
            wanted.add(p)
        def _key(h):
            rel = os.path.relpath(h, os.path.join(ROOT, 'include')).replace(os.sep, '/')
            return rel[len('algebra/'):] if rel.startswith('algebra/') else rel

        kept = [h for h in targets if _key(h) in wanted]   # rebuild, never empty first
        missing = wanted - {_key(h) for h in kept}
        targets = kept
        if missing:
            print('    aviso: pedido mas nao encontrado: %s' % ', '.join(sorted(missing)))
        print('piloto restrito a %d headers' % len(targets))

    results = {}
    done = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        futs = {ex.submit(scan_header, tidy, h): h for h in targets}
        for fut in concurrent.futures.as_completed(futs):
            path, unused, note = fut.result()
            rel = os.path.relpath(path, ROOT).replace(os.sep, '/')
            results[rel] = {'unused': unused, 'note': note}
            done += 1
            if done % 20 == 0:
                print('  ... %d/%d' % (done, len(targets)))

    offenders = {k: v for k, v in results.items() if v['unused']}
    total = sum(len(v['unused']) for v in offenders.values())
    print('\n### headers com includes nao usados: %d (%d includes no total) ###'
          % (len(offenders), total))
    for rel in sorted(offenders, key=lambda k: -len(offenders[k]['unused'])):
        names = ', '.join(h.split('/')[-1] for _ln, h in offenders[rel]['unused'])
        print('  %-48s %s' % (rel.replace('include/algebra/', ''), names))

    if args.out:
        with open(args.out, 'w', encoding='utf-8') as fh:
            json.dump(results, fh, indent=1)
        print('\nrelatorio JSON: %s' % args.out)

    if args.fix:
        changed = 0
        for rel, info in offenders.items():
            p = os.path.join(ROOT, rel)
            txt = open(p, encoding='utf-8', errors='ignore').read()
            lines = txt.split('\n')
            drop_lines = {ln for ln, _h in info['unused']}
            kept = [l for i, l in enumerate(lines, start=1) if i not in drop_lines]
            if len(kept) != len(lines):
                open(p, 'w', encoding='utf-8', newline='').write('\n'.join(kept))
                changed += 1
        print('--fix aplicado em %d headers -- REBUILDE e rode os testes.' % changed)
    else:
        print('\nSomente relatorio. Para aplicar: --fix (depois rebuild + ctest).')
    return 0


if __name__ == '__main__':
    sys.exit(main())