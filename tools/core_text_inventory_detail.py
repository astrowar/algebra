import collections
import os
import re

ROOT = 'C:/dev/algebra'
BS = chr(92)


def files(base):
    out = []
    for dp, _d, fs in os.walk(os.path.join(ROOT, base)):
        for f in fs:
            if f.endswith(('.cpp', '.hpp')):
                p = os.path.join(dp, f).replace(BS, '/')
                if '/parser/' not in p:
                    out.append(p)
    return out


core = [p for p in files('src/core')]

# 1) std::string por arquivo (corpos de .cpp -- fora do gate de headers de proposito)
by_file = collections.Counter()
kinds = collections.Counter()
for p in core:
    for raw in open(p, 'rb').read().decode('utf-8', errors='replace').split('\n'):
        ln = re.sub(r'//.*$', '', raw)
        if 'std::string' not in ln:
            continue
        rel = p.split('src/core/', 1)[-1]
        by_file[rel.split('/')[0]] += 1
        by_file['FILE:' + rel] += 1
        if re.search(r'(vector|map|set|deque)<[^>]*std::string', ln):
            kinds['container<vector/map/set<string>>'] += 1
        elif re.search(r'\bauto\s+\w+\([^)]*std::string|std::string\s+\w+\s*(=|\{|;)', ln):
            kinds['variavel/parametro'] += 1
        elif re.search(r'->\s*std::string|std::string\s*\)', ln):
            kinds['retorno/assinatura'] += 1
        else:
            kinds['outro'] += 1

print('== std::string em src/core por MODULO ==')
for m, c in by_file.most_common():
    if not m.startswith('FILE:'):
        print(f'  {c:4d}  {m}')
print('\n== formas de uso ==')
for k, c in kinds.most_common():
    print(f'  {c:4d}  {k}')
print('\n== TOP 12 arquivos ==')
top = [(k[5:], v) for k, v in by_file.items() if k.startswith('FILE:')]
for f, c in sorted(top, key=lambda x: -x[1])[:12]:
    print(f'  {c:4d}  {f}')

# 2) construcao de nos: nome POR DONO (name_of) vs LITERAL vs nome de runtime
own = lit = rt = 0
lit_samples = []
for p in core:
    for i, raw in enumerate(open(p, 'rb').read().decode('utf-8', errors='replace').split('\n'), 1):
        ln = re.sub(r'//.*$', '', raw)
        m = re.search(r'(Expr|E)::(apply|app1|variable|var)\(([^)]*)\)', ln)
        if not m:
            continue
        arg = m.group(3)
        if 'name_of(' in arg or 'sym_id()' in arg:
            own += 1
        elif re.search(r'"[a-z_]+"', arg):
            lit += 1
            if len(lit_samples) < 8:
                lit_samples.append(f'{p.split("src/core/",1)[-1]}:{i}  {ln.strip()[:80]}')
        else:
            rt += 1
print(f'\n== construcao de nos por origem do nome ==\n  dono (name_of/id): {own}\n  LITERAL:             {lit}\n  nome de runtime:     {rt}')
for s in lit_samples:
    print('   ex:', s)

# 3) literais usados como IDENTIDADE (comparacao) -- a classe que resta migrar
print('\n== comparacoes com literal / nome em src/core ==')
cnt = collections.Counter()
samples = []
for p in core:
    for i, raw in enumerate(open(p, 'rb').read().decode('utf-8', errors='replace').split('\n'), 1):
        ln = re.sub(r'//.*$', '', raw)
        if re.search(r'name_eq\(|(==|!=)\s*"[A-Za-z_]+"', ln):
            mod = p.split('src/core/', 1)[-1].split('/')[0]
            cnt[mod] += 1
            if len(samples) < 10:
                samples.append(f'{p.split("src/core/",1)[-1]}:{i}  {ln.strip()[:78]}')
for m, c in cnt.most_common():
    print(f'  {c:4d}  {m}')
for s in samples:
    print('   ex:', s)