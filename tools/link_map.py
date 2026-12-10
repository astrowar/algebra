"""Atribui bytes de .text do EXECUTIVO linkado a objetos da biblioteca (map file).

O que realmente ocupa flash apos gc-sections e apos a dedup de COMDAT —
diferente do total do arquivo .a.
"""
import re, sys, collections, os, subprocess

MAP = sys.argv[1] if len(sys.argv) > 1 else r'C:/dev/algebra/build-gcsec/map.txt'
ROOT = r'C:/dev/algebra'
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']

srcmap = {}
for dp, _, fs in os.walk(os.path.join(ROOT, 'src')):
    for f in fs:
        if f.endswith('.cpp'):
            rel = os.path.relpath(dp, ROOT).replace(os.sep, '/')
            srcmap[f] = '.' if rel == 'src' else rel

NAME = re.compile(r'^\s+(\.\S+?)\s*$')
ENTRY = re.compile(r'^\s+0x[0-9a-f]+\s+0x([0-9a-f]+)\s+(\S+)\s*$')

per_obj = collections.Counter()
sym_size = collections.Counter()
cur = None
started = False
for line in open(MAP, encoding='utf-8', errors='replace'):
    # ignora a listagem 'Discarded input sections': so o que foi ALOCADO conta
    if line.startswith('Linker script and memory map'):
        started = True
        continue
    if not started:
        continue
    m = NAME.match(line.rstrip('\n'))
    if m:
        cur = m.group(1)
        continue
    e = ENTRY.match(line.rstrip('\n'))
    if not (e and cur):
        continue
    size, obj = int(e.group(1), 16), e.group(2)
    base = obj[obj.rfind('(') + 1:].rstrip(')') if '(' in obj else os.path.basename(obj)
    if not cur.startswith('.text'):
        cur = None
        continue
    base = base[:-4] if base.endswith('.obj') else base
    per_obj[base] += size
    if cur.startswith('.text'):
        sym = cur[len('.text'):]
        sym = sym.lstrip('$')
        sym_size[sym] += size
    cur = None

tot = sum(per_obj.values())
lib_objs = set(srcmap)
lib_text = sum(v for k, v in per_obj.items() if k in lib_objs)
print('=== .text LINKADO no executivel ===')
print('total: %.1f KB' % (tot / 1024))
print('  biblioteca: %.1f KB' % (lib_text / 1024))
print('  runtime/STL/main: %.1f KB' % ((tot - lib_text) / 1024))

bymod = collections.Counter()
for k, v in per_obj.items():
    if k in lib_objs:
        bymod[srcmap[k].replace('src/', '') or '(raiz)'] += v
print('\n=== por modulo da biblioteca (flash real) ===')
for m, v in bymod.most_common():
    print('%9d (%5.1f KB)  %s' % (v, v / 1024, m))

names = list(sym_size)
dem = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True,
                     text=True).stdout.splitlines()
dmap = dict(zip(names, dem))
print('\n=== top funcoes linkadas ===')
for s, v in sym_size.most_common(int(sys.argv[2]) if len(sys.argv) > 2 else 30):
    print('%8d  %-30s %s' % (v, '', dmap.get(s, s)[:100]))

print('\n=== runtime externo (top) ===')
ext = [(v, k) for k, v in per_obj.items() if k not in lib_objs]
for v, k in sorted(ext, reverse=True)[:15]:
    print('%8d  %s' % (v, k))