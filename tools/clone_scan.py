"""Clone detector v2: blocos repetidos nao-triviais entre arquivos."""
import os, re, sys, collections

ROOT = r'C:/dev/algebra'
N = int(sys.argv[1]) if len(sys.argv) > 1 else 8

def norm_line(l):
    s = l.strip()
    if not s or s.startswith('//') or s.startswith('/*') or s.startswith('*'):
        return None
    s = re.sub(r'\s+', ' ', s)
    s = re.sub(r'#\s*(include|pragma|if|ifdef|ifndef|else|endif|define|elif)', '#', s)
    s = re.sub(r'\b\d+\b', '@', s)
    s = re.sub(r'"[^"]*"', '"@"', s)
    s = re.sub(r"'.'", "'@'", s)
    return s

TRIVIAL = re.compile(r'^[\{\}\(\);]*$|^namespace |^using |^\} *;?$|^#|^return;$|^static constexpr|^template|^inline ')

files = []
for sub in ('src', 'include'):
    for dp, _, fs in os.walk(os.path.join(ROOT, sub)):
        for f in fs:
            if f.endswith(('.cpp', '.hpp')):
                files.append(os.path.join(dp, f))

toks = {}
blocks = collections.defaultdict(list)
for path in sorted(files):
    rel = os.path.relpath(path, ROOT).replace(os.sep, '/')
    canon = []
    with open(path, encoding='utf-8', errors='replace') as f:
        for i, line in enumerate(f, 1):
            n = norm_line(line)
            if n is None:
                continue
            canon.append((i, n, TRIVIAL.match(n)))
    toks[rel] = canon
    # janela de N linhas contiguas onde ao menos 70% das linhas sao nao-triviais
    for i in range(len(canon) - N + 1):
        win = canon[i:i + N]
        nz = sum(1 for _, n, tr in win if not tr)
        if nz < max(4, int(N * 0.7)):
            continue
        blocks[tuple(n for _, n, _ in win)].append((rel, win[0][0]))

dups = [(k, v) for k, v in blocks.items() if len(set(p for p, _ in v)) > 1]
pair = collections.Counter()
for win, occ in dups:
    locs = sorted(set(p for p, _ in occ))
    for a in range(len(locs)):
        for b in range(a + 1, len(locs)):
            pair[(locs[a], locs[b])] += 1

top = int(sys.argv[2]) if len(sys.argv) > 2 else 30
print('=== pares com clones >=%d linhas (nao-triviais) ===' % N)
for (a, b), c in pair.most_common(top):
    print('%4d  %-44s %s' % (c, a, b))
print('\npares: %d   janelas: %d' % (len(pair), sum(pair.values())))

# exemplos concretos dos maiores grupos
groups = sorted(dups, key=lambda kv: -len(kv[1]))[:int(sys.argv[3]) if len(sys.argv) > 3 else 6]
for win, occ in groups:
    print('\n--- bloco (%d ocorrencias) ---' % len(occ))
    for i, (p, ln) in enumerate(occ[:6]):
        print('  %s:%d' % (p, ln))
    print('  texto:')
    for l in win[:N]:
        print('    | ' + l)

lines_total = sum(len(v) for v in toks.values())
uniq = set()
for win, occ in dups:
    for p, ln in occ:
        uniq.add((p, ln))
print('\nlinhas totais normalizadas: %d ; em blocos >=%d: %d (%.1f%%)' % (
    lines_total, N, len(uniq), 100.0 * len(uniq) / max(lines_total, 1)))