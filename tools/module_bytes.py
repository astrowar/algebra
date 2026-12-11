"""Where do the bytes of one module go?

Splits every function section of the module's objects into:
  duplicate  - the same symbol is defined in another TU too (a copy; the final
               link keeps one, so it costs archive space but not necessarily flash)
  unique     - code that exists only here (the module's real footprint),
               subdivided into STL/runtime machinery, lambda closures,
               text/format helpers and the module's own logic.

Usage: python tools/module_bytes.py <libalgebra.a> <module-dir-name>
Reads a real archive (objdump -h + c++filt); no estimates.
"""
import subprocess, os, sys, re, collections, tempfile

AR = sys.argv[1]
MOD = sys.argv[2]                      # e.g. 'simplify'
ROOT = r'C:/dev/algebra'
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']

ex = tempfile.mkdtemp()
for f in os.listdir(ex):
    os.remove(os.path.join(ex, f))
subprocess.run(['ar', 'x', AR], cwd=ex, check=True)

srcmap = {}                            # object -> repo-relative source path
for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
    for f in fs:
        if f.endswith('.cpp'):
            srcmap[f + '.obj'] = os.path.relpath(os.path.join(dp, f), ROOT).replace(os.sep, '/')


def sections(name):
    out = subprocess.run(['objdump', '-h', os.path.join(ex, name)],
                         capture_output=True, text=True).stdout
    secs = {}
    for line in out.splitlines():
        m = re.match(r'\s*\d+\s\.text\$(\S+)\s+([0-9a-f]+)', line)
        if m:
            secs[m.group(1)] = int(m.group(2), 16)
    return secs


# Pass 1: which symbol lives in which object (whole archive).
owners = collections.defaultdict(set)
sizes = {}
for name in srcmap:
    obj = os.path.join(ex, name)          # extracted members live in the temp dir
    if not os.path.exists(obj):
        continue
    for sym, size in sections(obj).items():
        owners[sym].add(name)          # keyed by member name, comparable with mod_objs

mod_objs = {o for o, s in srcmap.items() if s.startswith('src/' + MOD + '/')}


def demangle(sym):
    return subprocess.run(['c++filt', sym], capture_output=True, text=True).stdout.strip() or sym


def kind(sym, others):
    """others = objects (outside this module) that also define sym."""
    if others:
        return 'copy of shared symbol'
    n = demangle(sym)
    # 'algebra::' anywhere means it is OUR function even when the signature opens
    # with a std:: return type (std::unique_ptr<Expr> algebra::simplify(...)).
    if 'algebra::' not in n and ('std::' in n or '__gnu_cxx' in n
                                 or 'operator new' in n or 'operator delete' in n):
        return 'STL / runtime'
    if re.search(r'\{lambda\(|::operator\(\)', n):
        return 'lambda closure'
    if 'print' in n or 'to_string' in n or 'Sink' in n or 'format_' in n:
        return 'text / format'
    return 'own logic'


per_file = collections.defaultdict(collections.Counter)
kind_tot = collections.Counter()
top_unique = []
for obj_name in sorted(mod_objs):
    src = srcmap[obj_name]
    loc = int(subprocess.run(['wc', '-l', os.path.join(ROOT, src)],
                             capture_output=True, text=True).stdout.split()[0])
    per_file[src]['loc'] += loc
    for sym, size in sections(obj_name).items():
        others = owners[sym] - mod_objs
        k = kind(sym, others)
        per_file[src][k] += size
        kind_tot[k] += size
        if k == 'own logic':
            top_unique.append((size, os.path.basename(src), demangle(sym)))
        per_file[src]['text'] += size

hdr = ['own logic', 'copy of shared symbol', 'lambda closure', 'STL / runtime', 'text / format']
print(f'module {MOD}  <-  {os.path.basename(AR)}\n')
print(f'{"source":34} {"LOC":>4} {"text":>7} {"B/ln":>5} ' + ' '.join(f'{h[:11]:>11}' for h in hdr))
for src in sorted(per_file, key=lambda s: -per_file[s]['text']):
    c = per_file[src]
    loc = c['loc']
    print(f'{src:34} {loc:>4} {c["text"]:>7} {c["text"]/max(loc,1):>5.0f} ' +
          ' '.join(f'{c[h]:>11}' for h in hdr))
tot = sum(c['text'] for c in per_file.values())
print(f'{"TOTAL":34} {sum(c["loc"] for c in per_file.values()):>4} {tot:>7}')
print('\npor categoria:')
for k, v in kind_tot.most_common():
    print(f'  {v:>8} B ({100*v/tot:4.1f}%)  {k}')
print('\ntop 15 funcoes PROPIAS (unicas neste modulo):')
for size, base, name in sorted(top_unique, reverse=True)[:15]:
    print(f'  {size:>6} B  {base:26} {name[:88]}')