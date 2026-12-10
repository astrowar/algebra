import subprocess, re, os, collections, sys

LIB = r'C:/dev/algebra/build-size-gc/libalgebra.a'
ROOT = r'C:/dev/algebra'
import tempfile; export_dir = os.path.join(tempfile.gettempdir(), 'arx')

# map basenames of sources -> module dir
srcmap = {}
for dirpath, _, files in os.walk(os.path.join(ROOT, 'src')):
    for f in files:
        if f.endswith('.cpp'):
            rel = os.path.relpath(dirpath, ROOT).replace(os.sep, '/')
            srcmap[f] = '.' if rel == 'src' else rel
            srcmap[f + '.obj'] = srcmap[f]

env = dict(os.environ)
env['PATH'] = r'C:/dev/mingw64/bin;' + env['PATH']

members = subprocess.run(['ar', 't', LIB], capture_output=True, text=True, cwd=export_dir, env=env).stdout.split()
tot = []
mod = collections.Counter()
for m in members:
    base = m.replace('.obj', '')
    p = os.path.join(export_dir, m)
    out = subprocess.run(['size', p], capture_output=True, text=True, env=env).stdout.splitlines()
    if len(out) < 2:
        continue
    parts = out[1].split()
    text = int(parts[0])
    data = int(parts[1])
    name = base.replace('.cpp', '')
    modl = srcmap.get(m, '?')
    tot.append((text, data, name, modl))
    mod[modl] += text

print('=== por modulo (.text / .data) ===')
for k, v in mod.most_common():
    print('%9d %8d  %s' % (v, 0, k))
tot.sort(reverse=True)
n = int(sys.argv[1]) if len(sys.argv) > 1 else 30
print('\n=== top objetos ===')
for t, d, name, modl in tot[:n]:
    print('%7d %-30s %s' % (t, name, modl))
print('\nTOTAL .text:', sum(t for t, _, _, _ in tot), ' objetos:', len(tot))