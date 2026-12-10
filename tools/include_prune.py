"""Prune an include from a header, proven by compiling instead of by guessing.

clang-tidy's misc-include-cleaner runs in header mode produce false verdicts on this
tree -- it flagged <algebra/expr/expr.hpp> as unused in canonicalize.hpp while that
header genuinely needs it for UExpr. A bulk --fix on those verdicts broke 309 files.

So this tool only acts on includes you name explicitly, and it accepts a removal when
BOTH hold:

  1. the header still compiles standalone;
  2. every translation unit that includes it directly still compiles.

That covers in-tree consumers. It cannot speak for out-of-tree code that relied on the
transitive include -- that part stays a documented, deliberate decision.

Usage:
  python tools/include_prune.py --dry \
      include/algebra/manipulation/full_simplify.hpp:algebra/trig/trig.hpp,...
  python tools/include_prune.py --apply ...same...
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INC = os.path.join(ROOT, 'include')


def compile_ok(path, inc_roots):
    """Compile-check `path` with the project's REAL flags when we know them.

    A bare -fsyntax-only probe lied once: cutting solve_detail.hpp from eliminate.hpp passed
    the probe and broke the actual build, which defines ALGEBRA_NO_INTEGRATION and resolves
    UCond through a different path. So consult compile_commands.json first and reuse the
    exact command CMake produced, downgraded to a syntax check.
    """
    import json as _json
    db = None
    for cand in ('build-stage3', 'build', 'build-gcc'):
        p = os.path.join(ROOT, cand, 'compile_commands.json')
        if os.path.exists(p):
            db = p
            break
    cmd = None
    if db:
        norm = path.replace(os.sep, '/').lower()
        base = os.path.basename(norm)
        try:
            entries = _json.load(open(db))
        except Exception:
            entries = []
        for e in entries:
            f = e.get('file', '').replace(os.sep, '/').lower()
            # headers are not in the database; match on basename for those
            if f == norm or (not f.endswith('.hpp') and os.path.basename(f) == base):
                raw = e.get('command') or ' '.join(e.get('arguments', []))
                args = [a for a in raw.replace(chr(92), '/').split(' ') if a]
                out, i = [], 0
                while i < len(args):
                    a = args[i]
                    if a in ('-o', '-MF', '-MT'):
                        i += 2
                        continue
                    if a.endswith(('.obj', '.o')) or 'ccache' in a.lower():
                        i += 1
                        continue
                    out.append(a)
                    i += 1
                compiler = next((a for a in out if a.lower().endswith('.exe')
                                 or 'g++' in a or 'clang' in a), 'g++')
                cmd = [compiler, '-fsyntax-only'] + [a for a in out if a != compiler]
                break
    if cmd is None:
        cmd = ['g++', '-std=gnu++20', '-fsyntax-only']
        for r in inc_roots:
            cmd += ['-I' + r.replace(os.sep, '/')]
        cmd += [path]
    r = subprocess.run(cmd, capture_output=True, cwd=ROOT)
    return r.returncode == 0, r.stderr.decode(errors='ignore')


def direct_includers(header_rel):
    """Files whose include line names this header (comment mentions do not count)."""
    rx = re.compile(r'^\s*#\s*include\s*[<"]%s[>"]' % re.escape(header_rel), re.M)
    hits = []
    needle = '<' + header_rel + '>'
    for d in ('src', 'tests', 'tools'):
        base = os.path.join(ROOT, d)
        for dp, _, fs in os.walk(base):
            for f in fs:
                if not f.endswith(('.cpp', '.hpp')):
                    continue
                p = os.path.join(dp, f)
                txt = open(p, encoding='utf-8', errors='ignore').read()
                if rx.search(txt) or needle in txt:
                    hits.append(p)
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('spec', help='<header>:<inc1>,<inc2>  (header relative to include/)')
    ap.add_argument('--apply', action='store_true')
    args = ap.parse_args()

    header_rel, drops = args.spec.split(':', 1)
    header_rel = header_rel.replace(os.sep, '/').lstrip('/')
    if header_rel.startswith('include/'):
        header_rel = header_rel[len('include/'):]
    drops = [d.strip() for d in drops.split(',') if d.strip()]
    header_path = os.path.join(INC, header_rel)
    if not os.path.exists(header_path):
        print('header nao encontrado: %s' % header_rel)
        return 1

    original = open(header_path, encoding='utf-8', errors='ignore').read()
    trial = original
    missing = []
    for dep in drops:
        rx = re.compile(r'^\s*#\s*include\s*[<"]%s[>"].*$\r?\n' % re.escape(dep), re.M)
        if not rx.search(trial):
            missing.append(dep)
            continue
        trial = rx.sub('', trial, count=1)
    if missing:
        print('ja ausente (nada a fazer): %s' % ', '.join(missing))
    if trial == original:
        return 0

    consumers = direct_includers(header_rel)
    print('%s: cortando %d include(s); %d consumidor(es) direto(s)'
          % (header_rel, len(drops), len(consumers)))

    # compile the pruned header alone, in a scratch tree so nothing is touched yet
    scratch = os.path.join(ROOT, 'build-prune', 'include')
    if os.path.exists(os.path.join(ROOT, 'build-prune')):
        shutil.rmtree(os.path.join(ROOT, 'build-prune'))
    os.makedirs(scratch)
    shutil.copytree(INC, scratch, dirs_exist_ok=True)
    target = os.path.join(scratch, header_rel)
    open(target, 'w', encoding='utf-8', newline='').write(trial)

    ok, err = compile_ok(target, [scratch, os.path.join(ROOT, 'src')])
    print('  header sozinho: %s' % ('OK' if ok else 'FALHOU'))
    if not ok:
        print('\n'.join(err.strip().splitlines()[:6]))
        return 1

    failures = []
    for c in consumers:
        ok_c, err_c = compile_ok(c, [scratch, INC, os.path.join(ROOT, 'src')])
        if not ok_c:
            failures.append((c, err_c))
    print('  consumidores: %d/%d OK' % (len(consumers) - len(failures), len(consumers)))
    for c, err in failures:
        print('    FALHOU %s' % os.path.relpath(c, ROOT).replace(os.sep, '/'))
        print('      ' + '\n      '.join(err.strip().splitlines()[:3]))

    if failures:
        print('\nREMOCASE RECUSADA -- ha consumidor que depende dela.')
        shutil.rmtree(os.path.join(ROOT, 'build-prune'), ignore_errors=True)
        return 1

    if args.apply:
        open(header_path, 'w', encoding='utf-8', newline='').write(trial)
        print('\naplicado em %s -- rebuild e ctest para confirmar.' % header_rel)
    else:
        print('\nDRY RUN (--apply para escrever).')
    shutil.rmtree(os.path.join(ROOT, 'build-prune'), ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())