"""Duplicacao no arquivo: simbolos de funcao definidos em MAIS de um objeto.

Cada copia redundante ocupa flash sem precisar existir. Mede por secao
.text$<simbolo> (objdump -h), que e o tamanho real de cada funcao.
"""
import subprocess, os, re, collections, sys, tempfile

ROOT = r'C:/dev/algebra'
AR = sys.argv[1] if len(sys.argv) > 1 else ROOT + '/build-size-gc/libalgebra.a'
TOPN = int(sys.argv[2]) if len(sys.argv) > 2 else 25
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']
ex = os.path.join(tempfile.gettempdir(), 'arx3')
os.makedirs(ex, exist_ok=True)
for f in os.listdir(ex):
    os.remove(os.path.join(ex, f))
subprocess.run(['ar', 'x', AR], cwd=ex, check=True)

srcmap = {}
for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
    for f in fs:
        if f.endswith('.cpp'):
            rel = os.path.relpath(dp, ROOT).replace(os.sep, '/')
            # Camadas em src/ (core|frontend) saem do nome; o modulo e o segmento seguinte.
            seg = rel.split('/')
            srcmap[f + '.obj'] = '/'.join(seg[2:]) if len(seg) > 2 and seg[1] in ('core', 'frontend') else ('.' if rel == 'src' else rel)

# tamanho por simbolo via cabecalho de secoes
sizes = collections.defaultdict(dict)   # symbol -> {obj: bytes}
owners = collections.defaultdict(list)
tot_text = collections.Counter()
for obj in sorted(os.listdir(ex)):
    out = subprocess.run(['objdump', '-h', obj], capture_output=True, text=True, cwd=ex).stdout
    for line in out.splitlines():
        m = re.match(r'\s*\d+\s+(\.text\$\S+)\s+([0-9a-f]+)\s', line)
        if not m:
            continue
        sec, size = m.group(1), int(m.group(2), 16)
        sym = sec[len('.text$'):]
        sizes[sym][obj] = size
        owners[sym].append(obj)
        tot_text[obj] += size

multi = {s: o for s, o in owners.items() if len(set(o)) > 1}
names = list(multi)
dem = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
dmap = dict(zip(names, dem))

rows = []
for s, objs in multi.items():
    per = sizes[s]
    tot = sum(per.values())
    mx = max(per.values())
    rows.append((tot - mx, tot, per, dmap.get(s, s)))

rows.sort(key=lambda r: (-r[0], -r[1]))
print('funcoes (secoes .text$) no arquivo:', len(owners))
print('definidas em mais de um objeto:', len(multi))
print('BYTES DE EXCESSO (todas as copias - a maior): %.1f KB' % (sum(r[0] for r in rows) / 1024))
print('texto total das copias redundantementes: %.1f KB' % (sum(r[1] for r in rows) / 1024))
print('\n=== top copias redundantes ===')
for w, tot, per, name in rows[:TOPN]:
    print('%6dB excess / %6dB total (%d copias)  %s' % (w, tot, len(per), name[:80]))
    print('       ' + ', '.join('%s:%dB' % (o.replace('.cpp.obj', ''), v) for o, v in sorted(per.items()))[:160])

bymod = collections.Counter()
for w, tot, per, name in rows:
    for o, v in per.items():
        bymod[srcmap.get(o, '?').replace('src/', '')] += v
print('\n=== texto dessas funcoes duplicadas por modulo ===')
for m, v in bymod.most_common(15):
    print('%9d  %s' % (v, m))