"""Coverage gate for one module: does the suite actually reach its code?

Answers two questions with instrumented artifacts rather than reading:
  1. which functions in this module NEVER execute under its own suite (dead-code
     candidates — the module claims to be exercised by tests that pass, yet part of it
     is never entered);
  2. how much of each source file's lines are covered.

Everything here is measured: the binary is run, `gcov --json-format` reads the counters,
and the result is compared against an allow-list (`tests/coverage_allow.txt`) in the same
spirit as the ownership and line-limit gates — an exception is a recorded decision, and a
new unreached function fails the gate instead of quietly shrinking it.

    python tools/coverage_gate.py --binary <exe> --gcov-dir <dir> [--allow <file>]

Exit 0 when nothing new is unreached; non-zero otherwise, printing the offenders.
"""
import argparse
import gzip
import json
import os
import subprocess
import sys


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('--binary', required=True)
    ap.add_argument('--gcov-dir', required=True, help='where gcov writes its JSON')
    ap.add_argument('--build-dir', required=True,
                    help='the coverage build tree: every instrumented object under it is '
                         'merged, because header-inline code is counted in the TU that '
                         'instantiated it, not only in the module archive')
    ap.add_argument('--src-root', default=os.path.abspath('.'))
    ap.add_argument('--allow', default=None)
    ap.add_argument('--label', default='module')
    args = ap.parse_args()

    env = dict(os.environ)
    mingw = r'C:/dev/mingw64/bin'
    if os.path.isdir(mingw):
        env['PATH'] = mingw + os.pathsep + env.get('PATH', '')

    # 1) run the instrumented binary so the counters exist
    run = subprocess.run([args.binary], capture_output=True, text=True)
    if run.returncode != 0:
        print(f'FAIL: {args.binary} exited {run.returncode}; coverage would be meaningless')
        return 1

    # 2) gcov -> json for EVERY instrumented object (one json per source file, and the
    #    same source can appear from several TUs — counts are merged below).
    objs = []
    for dirpath, _, files in os.walk(args.build_dir):
        for f in files:
            if f.endswith(('.obj', '.o')) and os.path.exists(os.path.join(dirpath, f[:-4] + '.gcno')):
                objs.append(os.path.join(dirpath, f))
    if not objs:
        print('FAIL: no instrumented objects found under', args.build_dir)
        return 1
    for obj in objs:
        subprocess.run(['gcov', '--json-format', obj], cwd=args.gcov_dir, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
    print(f'[info] objetos instrumentidos analisados: {len(objs)}')

    allowed = set()
    if args.allow and os.path.exists(args.allow):
        for line in open(args.allow, encoding='utf-8'):
            line = line.split('#', 1)[0].strip()
            if line:
                allowed.add(line)

    root = os.path.realpath(args.src_root)
    funcs = {}          # name -> {count, file, line}
    lines = {}          # file -> [executed, total]
    for name in os.listdir(args.gcov_dir):
        if not name.endswith('.gcov.json.gz'):
            continue
        with gzip.open(os.path.join(args.gcov_dir, name), 'rt', encoding='utf-8') as fh:
            data = json.load(fh)
        for entry in data.get('files', []):
            path = os.path.realpath(entry.get('file', ''))
            if not path.startswith(root):
                continue                      # libstdc++ / toolchain headers: out of scope
            rel = os.path.relpath(path, root).replace(os.sep, '/')
            # Merge lines across TUs: a header line included in N translation units
            # counts ONCE, covered if ANY unit ran it (max count). Summing per TU
            # double-counts every shared header and skews the percentage.
            per_line = lines.setdefault(rel, {})
            for ln in entry.get('lines', []):
                if ln.get('unified_block_count') is None and 'count' not in ln:
                    continue
                cnt = ln.get('count', ln.get('unified_block_count', 0)) or 0
                n = ln.get('line_number')
                per_line[n] = max(per_line.get(n, 0), cnt)
            for f in entry.get('functions', []):
                key = f.get('demangled_name') or f.get('name')
                prev = funcs.get(key)
                cnt = f.get('execution_count', 0)
                if prev is None or cnt > prev['count']:
                    funcs[key] = {'count': cnt, 'file': rel,
                                  'line': f.get('unified_line', f.get('line', '?'))}

    def _stat(rel):
        d = lines[rel]
        return sum(1 for c in d.values() if c > 0), len(d)

    reached = {k: v for k, v in funcs.items() if v['count'] > 0}
    unreached = {k: v for k, v in funcs.items() if v['count'] == 0}
    tot_hit = sum(_stat(rel)[0] for rel in lines)
    tot_all = sum(_stat(rel)[1] for rel in lines)

    print(f'[{args.label}] arquivos do modulo cobertos: {len(lines)}')
    for rel in sorted(lines):
        e, t = _stat(rel)
        print(f'   {rel:44} {100.0*e/max(t,1):5.1f}%  ({e}/{t} linhas)')
    print(f'   {"LINHAS DO MODULO":44} {100.0*tot_hit/max(tot_all,1):5.1f}%  ({tot_hit}/{tot_all})')
    print(f'   funcoes: {len(funcs)} total, {len(reached)} executadas, '
          f'{len(unreached)} nunca')

    offenders = []
    for name, info in sorted(unreached.items(), key=lambda kv: (kv[1]['file'], kv[1]['line'])):
        token = f"{info['file']}:{info['line']} {name}"
        if any(a in token or a == name for a in allowed):
            continue
        offenders.append(token)

    if offenders:
        print(f'\nFAIL: {len(offenders)} funcao(oes) do modulo que a propria suíte nunca entra:')
        for o in offenders[:40]:
            print('   ' + o)
        if len(offenders) > 40:
            print(f'   … e mais {len(offenders)-40}')
        print('\nCada uma é uma destas duas coisas: código morto (remover) ou um caminho que a')
        print('suíte não exercise (escrever o teste). Exceções vão em tests/coverage_allow.txt,')
        print('com o motivo na linha — como nas allow-lists de posse e limite de linhas.')
        return 1
    print(f'\nok: toda funcao alcancancavel pela suíte foi alcançada '
          f'({len(reached)} funções, {len(allowed)} exceções registradas)')
    return 0


if __name__ == '__main__':
    sys.exit(main())