"""Quanto .text o arquivo dedica a PRODUZIR TEXTO HUMANO (diagnostico/relatorio)?

Separa tres familias que nao sao a mesma coisa:
  A) contrato de valor  — print()/num_key(): texto que reparseia ou chave estavel
  B) diagnostico humano — trace/explain/log/describe/method: ninguem le em runtime
  C) algoritmo          — o resto
"""
import subprocess, os, re, collections, tempfile, sys

AR = sys.argv[1] if len(sys.argv) > 1 else r'C:/dev/algebra/build-size-noeng/libalgebra.a'
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']
ex = os.path.join(tempfile.gettempdir(), 'artext')
os.makedirs(ex, exist_ok=True)
for f in os.listdir(ex):
    os.remove(os.path.join(ex, f))
subprocess.run(['ar', 'x', AR], cwd=ex, check=True)

sizes = {}
for obj in sorted(os.listdir(ex)):
    out = subprocess.run(['objdump', '-h', obj], capture_output=True, text=True, cwd=ex).stdout
    for line in out.splitlines():
        m = re.match(r'\s*\d+\s+(\.text\S*)\s+([0-9a-f]+)\s', line)
        if not m:
            continue
        sec, size = m.group(1), int(m.group(2), 16)
        sym = sec.split('$', 1)[1] if '$' in sec else ''
        base = sym.split('.')[0]
        sizes[base] = max(sizes.get(base, 0), size)

names = list(sizes)
dem = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
dm = dict(zip(names, dem))

HUMAN = re.compile(r'render_trace|explain|to_string|describe|print_summary|note|'
                   r'blocked_detail|summary|method|log|reason_text|what\b')
VALUE = re.compile(r'print_into_impl|print_num|num_key|sort_key|skey|::print\(|short_print')

buckets = collections.Counter()
rows_h, rows_v = [], []
for s, v in sizes.items():
    d = dm[s]
    if VALUE.search(d) or VALUE.search(s):
        buckets['A contrato de valor (printer/chaves)'] += v
        rows_v.append((v, d))
    elif HUMAN.search(d):
        buckets['B diagnostico humano'] += v
        rows_h.append((v, d))
    else:
        buckets['C algoritmo'] += v

tot = sum(buckets.values())
print('=== texto no .text unico do arquivo (%.1f KB) ===' % (tot / 1024))
for k, v in buckets.most_common():
    print('%8.1f KB (%4.1f%%)  %s' % (v / 1024, 100.0 * v / tot, k))

print('\n=== familia B por funcao (top) ===')
for v, d in sorted(rows_h, reverse=True)[:14]:
    print('%7d  %s' % (v, d[:100]))
print('\n=== familia A por funcao (top) ===')
for v, d in sorted(rows_v, reverse=True)[:8]:
    print('%7d  %s' % (v, d[:100]))