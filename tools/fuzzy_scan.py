"""Fuzzy clone detector:Similaridade entre FUNCOES (corpo normalizado), por
modulo. Pega 'mesmo algoritmo escrito duas vezes com nomes diferentes'.

Normalizacao agressiva: identificadores viram tokens posicao-insensiveis mas
conservamos a forma; removemos comentarios/espacos; calculamos similaridade de
Jaccard sobre shingles de 4 linhas + ordenacao de linhas? Nao: preservamos ordem
(shingles de linha sequenciais) para evitar falso positivo de 'lista de chamadas'.
"""
import os, re, sys, collections, itertools

ROOT = r'C:/dev/algebra'
SH = int(sys.argv[1]) if len(sys.argv) > 1 else 4
MINLINES = int(sys.argv[2]) if len(sys.argv) > 2 else 12
THRESH = float(sys.argv[3]) if len(sys.argv) > 3 else 0.55


def strip_comments(src):
    src = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
    src = re.sub(r'//[^\n]*', '', src)
    return src


FUNC_RE = re.compile(
    r'^[ \t]*(?:template\s*<[^<>]*>\s*)?'
    r'(?:\[\[[^\]]*\]\]\s*)?'
    r'(?:(?:auto|void|int|bool|double|float|std::\w+(?:<[^;]*>)?|[A-Z]\w*(?:::[A-Z]\w*)*)(?:\s|&|\*|<)+)'
    r'([\w:~]+)\s*\([^;{]*?\)\s*(?:const)?\s*(?:->[^{;]*)?\{',
    flags=re.M | re.S)

files = []
for sub in ('src', 'include'):
    for dp, _, fs in os.walk(os.path.join(ROOT, sub)):
        for f in fs:
            if f.endswith(('.cpp', '.hpp')):
                files.append(os.path.join(dp, f))


def norm_body(b):
    b = re.sub(r'\s+', ' ', b)
    # remove literais numericos e strings
    b = re.sub(r'"[^"]*"', '"@"', b)
    b = re.sub(r'\b\d+\b', '@', b)
    # remove prefixos de tipo/qualificador que sao 'muleta'
    toks = re.split(r'([(),;{}]|[A-Za-z_][A-Za-z_0-9:]*)', b)
    out = [t for t in toks if t.strip() not in ('', ' ', '\t')]
    return out


funcs = {}
for path in sorted(files):
    rel = os.path.relpath(path, ROOT).replace(os.sep, '/')
    src = open(path, encoding='utf-8', errors='replace').read()
    src = strip_comments(src)
    for m in FUNC_RE.finditer(src):
        name = m.group(1)
        start = m.end() - 1
        depth = 0
        i = start
        while i < len(src):
            if src[i] == '{':
                depth += 1
            elif src[i] == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        body = src[start:i + 1]
        nlines = body.count('\n')
        if nlines < MINLINES:
            continue
        sh = norm_body(body)
        grams = set(tuple(sh[k:k + SH]) for k in range(len(sh) - SH + 1))
        if len(grams) < 4:
            continue
        funcs[(rel, m.start())] = (name, nlines, grams)

print('funcoes analisadas:', len(funcs))
items = list(funcs.items())
pairs = []
for (k1, v1), (k2, v2) in itertools.combinations(items, 2):
    j = len(v1[2] & v2[2]) / max(1, len(v1[2] | v2[2]))
    if j >= THRESH:
        pairs.append((j, k1, v1, k2, v2))
pairs.sort(reverse=True)

byfile = collections.Counter()
for j, k1, v1, k2, v2 in pairs:
    print('%5.2f  %-38s %5d L   <->  %-38s %5d L' % (
        j, v1[0], v1[1], v2[0], v2[1]))
    print('       %s   <->   %s' % (k1[0], k2[0]))
print('\npares acima de %.2f: %d' % (THRESH, len(pairs)))