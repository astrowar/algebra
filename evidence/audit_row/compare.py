#!/usr/bin/env python3
# Compara cada out_<variante>.txt contra out_base.txt:
#  FLUXO: caso que FECHAVA na base e NÃO fecha na variante (perda real da regra)
#  GANHO : caso que NÃO fechava na base e passa a fechar (efeito colateral — raro)
#  VALOR : caso que fecha nos dois mas com primitiva DIFERENTE (rota alternativa assume)
import sys, glob, os

def load(path):
    d = {}
    with open(path, encoding='utf-8') as f:
        for line in f:
            parts = line.rstrip('\n').split('\t')
            dsl = parts[0]
            n = parts[1]; h = parts[2]
            val = parts[3] if len(parts) > 3 else ''
            d[dsl] = (n, h, val)
    return d

base = load('evidence/audit_row/out_base.txt')
print(f"{'variante':<14} {'perdas':>6} {'ganhos':>6} {'val_dif':>7}")
for path in sorted(glob.glob('evidence/audit_row/out_*.txt')):
    tag = os.path.basename(path)[4:-4]
    if tag == 'base':
        continue
    cur = load(path)
    losses, gains, vdiff = [], [], []
    for dsl, (n, h, val) in base.items():
        cn, ch, cval = cur.get(dsl, ('?', '?', ''))
        base_closed = (n, h) != ('n0', 'h0')
        cur_closed = (cn, ch) != ('n0', 'h0')
        if base_closed and not cur_closed:
            losses.append(dsl)
        elif cur_closed and not base_closed:
            gains.append(dsl)
        elif base_closed and cur_closed and val != cval:
            vdiff.append(dsl)
    print(f"{tag:<14} {len(losses):>6} {len(gains):>6} {len(vdiff):>7}")
    if losses:
        print('   PERDAS:', ', '.join(sorted(losses)))
    if gains:
        print('   GANHOS:', ', '.join(sorted(gains)))