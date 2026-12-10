"""Relatorio de tamanho: .text do arquivo por modulo (parametrizavel)."""
import subprocess, os, re, collections, sys, tempfile

AR = sys.argv[1]
ROOT = r'C:/dev/algebra'
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']
ex = os.path.join(tempfile.gettempdir(), 'armod')
os.makedirs(ex, exist_ok=True)
for f in os.listdir(ex):
    os.remove(os.path.join(ex, f))
subprocess.run(['ar', 'x', AR], cwd=ex, check=True)

srcmap = {}
for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
    for f in fs:
        if f.endswith('.cpp'):
            rel = os.path.relpath(dp, ROOT).replace(os.sep, '/')
            srcmap[f + '.obj'] = '.' if rel == 'src' else rel.replace('src/', '')

mod = collections.Counter()
tot = 0
per_file = []
for obj in sorted(os.listdir(ex)):
    out = subprocess.run(['size', obj], capture_output=True, text=True, cwd=ex, env=os.environ).stdout.splitlines()
    if len(out) < 2:
        continue
    text = int(out[1].split()[0])
    data = int(out[1].split()[1])
    tot += text
    m = srcmap.get(obj, '?')
    mod[m] += text
    per_file.append((text, obj.replace('.cpp.obj', ''), m))

print('=== %s ===' % os.path.basename(os.path.dirname(AR)))
print('.text total do arquivo: %d B (%.1f KB)' % (tot, tot / 1024))
print('\n=== por modulo ===')
for k, v in mod.most_common():
    print('%9d (%6.1f KB)  %s' % (v, v / 1024, k))
per_file.sort(reverse=True)
n = int(sys.argv[2]) if len(sys.argv) > 2 else 12
print('\n=== top objetos ===')
for t, name, m in per_file[:n]:
    print('%8d  %-26s %s' % (t, name, m))