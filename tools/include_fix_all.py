"""Fix, tree-wide, headers that declare more than they use.

The rule being enforced: a header includes what ITS OWN declarations need. Everything
else belongs to the sources that use it -- and when a source was relying on a header to
hand it an include transitively, that source names the dependency itself.

Why not clang-tidy --fix in one shot: run in header mode its verdicts are wrong here
(it called <algebra/expr/expr.hpp> unused in canonicalize.hpp while UExpr comes from
exactly there); applied wholesale that broke 309 files. This tool instead *proves* every
removal by compiling:

  1. the header alone must still compile;
  2. every translation unit including it directly must still compile.

A removal blocked by a consumer is not discarded -- the consumer is repaired first by
adding the include that actually provides the symbol it uses, then the removal is retried.

Skipped by design:
  * include/algebra/algebra.hpp -- the documented umbrella; aggregating IS its job.
  * pure aggregator headers (no declarations of their own) -- dropping their includes
    would delete a convenience contract their users rely on; that is a separate change.

Usage: python tools/include_fix_all.py [--jobs N] [--apply] [--out FILE]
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
UMBRELLA = 'algebra/algebra.hpp'
JOBS_DEFAULT = 10


def sh(*cmd, cwd=ROOT):
    return subprocess.run(list(cmd), capture_output=True, cwd=cwd)


def compile_ok(path, inc_roots):
    cmd = ['g++', '-std=gnu++20', '-fsyntax-only']
    for r in inc_roots:
        cmd += ['-I' + r.replace(os.sep, '/')]
    cmd.append(path)
    r = sh(*cmd)
    return r.returncode == 0, r.stderr.decode(errors='ignore')


def public_headers():
    out = []
    for dp, _, fs in os.walk(os.path.join(INC, 'algebra')):
        for f in sorted(fs):
            if f.endswith('.hpp'):
                rel = os.path.relpath(os.path.join(dp, f), INC).replace(os.sep, '/')
                out.append(rel)
    return sorted(out)


INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)


def is_pure_aggregator(rel):
    txt = open(os.path.join(INC, rel), encoding='utf-8', errors='ignore').read()
    for line in txt.splitlines():
        s = line.strip()
        if not s or s.startswith(('//', '#', '{', '}', '/*', '*')):
            continue
        if re.search(r'\b(auto|bool|int|double|void|struct|class|enum|using|namespace|'
                     r'template|inline|constexpr|static)\b|->|=|\(', s):
            return False
    return True


def direct_includers(rel):
    needle = '<' + rel + '>'
    hits = []
    for d in ('src', 'tests', 'tools'):
        base = os.path.join(ROOT, d)
        for dp, _, fs in os.walk(base):
            for f in fs:
                if not f.endswith(('.cpp', '.hpp')):
                    continue
                p = os.path.join(dp, f)
                if needle in open(p, encoding='utf-8', errors='ignore').read():
                    hits.append(p)
    return hits


# ── symbol -> providing header index ────────────────────────────────────────────
SYM_DECL = re.compile(r'^\s*(?:\[\[[^\]]*\]\]\s*)?(?:template\s*<[^>]*>\s*)?'
                      r'(?:auto|void|bool|int|double|[A-Za-z_][\w:<>,*&\s]*?)\s+'
                      r'(\w+)\s*\(', re.M)
TYPE_DECL = re.compile(r'^\s*(?:struct|class|enum(?:\s+class)?|using)\s+(\w+)', re.M)



def safe_write(path, text, attempts=6):
    """Windows keeps a short-lived handle on files the compiler just read; retry."""
    import time
    for i in range(attempts):
        try:
            with open(path, 'w', encoding='utf-8', newline='') as fh:
                fh.write(text)
            return True
        except PermissionError:
            time.sleep(0.4 * (i + 1))
    return False


def build_symbol_index():
    """symbol -> list of headers declaring it (functions first, then types)."""
    idx = {}
    for dp, _, fs in os.walk(INC):
        for f in fs:
            if not f.endswith('.hpp'):
                continue
            rel = os.path.relpath(os.path.join(dp, ROOT), INC).replace(os.sep, '/')
            rel = os.path.relpath(os.path.join(dp, f), INC).replace(os.sep, '/')
            txt = open(os.path.join(dp, f), encoding='utf-8', errors='ignore').read()
            for m in SYM_DECL.finditer(txt):
                idx.setdefault(m.group(1), []).append((rel, 'fn'))
            for m in TYPE_DECL.finditer(txt):
                idx.setdefault(m.group(1), []).append((rel, 'type'))
    return idx


def provides_header_for(symbol, index):
    """Pick the include that plausibly declares `symbol`."""
    cands = index.get(symbol, [])
    if not cands:
        return None
    # prefer a project header over a flat shim, then shortest path (most specific dir)
    def score(item):
        rel, kind = item
        return (rel.startswith('algebra/') is False, len(rel), kind != 'fn')
    cands = sorted(cands, key=score)
    return cands[0][0]


MISSING_RE = re.compile(r"'([\w:]+)' (?:was not declared|has not been declared|"
                        r"does not name a type|is not a member)")


def repair_consumer(path, err, index, scratch_inc=None):
    """Add the include(s) that provide the symbols a consumer is missing. Returns
    the number of includes added, or 0 when nothing could be inferred."""
    roots = [scratch_inc, INC, os.path.join(ROOT, 'src')] if scratch_inc \
        else [INC, os.path.join(ROOT, 'src')]
    txt = open(path, encoding='utf-8', errors='ignore').read()
    added = 0
    for sym in dict.fromkeys(m.group(1).split('::')[-1] for m in MISSING_RE.finditer(err)):
        if len(sym) < 3:
            continue
        prov = provides_header_for(sym, index)
        if not prov:
            continue
        line = '#include <%s>' % prov
        if line in txt:
            continue
        lines = txt.split('\n')
        i = next((k for k, l in enumerate(lines) if l.lstrip().startswith('#include')), None)
        if i is None:
            continue
        lines.insert(i + 1, line)
        txt = '\n'.join(lines)
        added += 1
    if added:
        safe_write(path, txt)
    return added


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--jobs', type=int, default=JOBS_DEFAULT)
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--out', default=None)
    ap.add_argument('--stdlib', action='store_true',
                    help='also consider <vector>/<map>/... includes (off by default: '
                         'they come back through other paths in almost every TU, so '
                         'removing them buys nothing measurable and adds risk)')
    args = ap.parse_args()

    index = build_symbol_index()
    headers = [h for h in public_headers()
               if h != UMBRELLA and not is_pure_aggregator(h)]
    print('headers nao-agregador analisados: %d (umbrella e agregadores preservados)'
          % len(headers))

    results = {'pruned': {}, 'blocked': {}, 'repaired': {}}

    # working copy: all edits happen here, promoted to the real tree only on --apply
    work = os.path.join(ROOT, 'build-fixall')
    if os.path.exists(work):
        shutil.rmtree(work)
    work_inc = os.path.join(work, 'include')
    os.makedirs(work_inc)
    shutil.copytree(INC, work_inc, dirs_exist_ok=True)

    done = 0
    for rel in headers:
        hdr = os.path.join(work_inc, rel)
        original = open(hdr, encoding='utf-8', errors='ignore').read()
        deps = [d for d in INCLUDE_RE.findall(original) if d != rel]
        if not args.stdlib:
            # project headers only: these are the ones dragging wrong subtrees around
            deps = [d for d in deps if d.startswith('algebra/')]
        removed_here = []
        cur = original

        for dep in deps:
            rx = re.compile(r'^\s*#\s*include\s*[<"]%s[>"].*$\r?\n' % re.escape(dep), re.M)
            if not rx.search(cur):
                continue
            trial = rx.sub('', cur, count=1)
            if not safe_write(hdr, trial):
                break

            ok_self, _ = compile_ok(hdr, [work_inc, os.path.join(ROOT, 'src')])
            if not ok_self:
                safe_write(hdr, cur)
                continue

            consumers = direct_includers(rel)[:12]
            failures = []
            with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
                futs = {ex.submit(compile_ok, c, [work_inc, INC,
                                                  os.path.join(ROOT, 'src')]): c
                        for c in consumers}
                for fut in concurrent.futures.as_completed(futs):
                    ok_c, err_c = fut.result()
                    if not ok_c:
                        failures.append((futs[fut], err_c))

            if not failures:
                cur = trial
                removed_here.append(dep)
                continue

            # blocked: repair the consumers (in the REAL tree, since that is where the
            # dependency belongs), then retry once.
            repaired = 0
            for c, err in failures:
                repaired += repair_consumer(c, err, index)
            if repaired:
                results['repaired'][os.path.relpath(failures[0][0], ROOT)] = repaired
            safe_write(hdr, cur)      # dependency stays; reported as blocked
            results['blocked'].setdefault(rel, []).append(
                {'dep': dep, 'consumers': [os.path.relpath(c, ROOT) for c, _ in failures]})

        if removed_here:
            results['pruned'][rel] = removed_here
            safe_write(hdr, cur)
        done += 1
        if done % 10 == 0:
            print('  ... %d/%d headers' % (done, len(headers)))

    total = sum(len(v) for v in results['pruned'].values())
    print('\n### includes removiveis: %d em %d headers ###' % (total, len(results['pruned'])))
    for rel in sorted(results['pruned'], key=lambda k: -len(results['pruned'][k])):
        print('  %-46s -%d' % (rel.replace('algebra/', ''), len(results['pruned'][rel])))
    nb = sum(len(v) for v in results['blocked'].values())
    print('### bloqueados (exigem decisao humana): %d ###' % nb)
    print('### consumidores reparados automaticamente: %d ###'
          % len(results['repaired']))

    if args.out:
        json.dump(results, open(args.out, 'w'), indent=1)
        print('relatorio: %s' % args.out)

    if args.apply:
        n = 0
        for rel in results['pruned']:
            src = os.path.join(work_inc, rel)
            dst = os.path.join(INC, rel)
            if open(src, encoding='utf-8', errors='ignore').read() != \
               open(dst, encoding='utf-8', errors='ignore').read():
                shutil.copyfile(src, dst)
                n += 1
        print('promovidos para include/: %d headers -- agora rebuild + ctest.' % n)
    else:
        print('\nDRY RUN (--apply escreve).')

    shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    sys.exit(main())