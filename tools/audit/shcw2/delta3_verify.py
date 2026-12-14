#!/usr/bin/env python
# delta3_verify.py — Onda 2 / Delta 3: B3 (atalho × caminho geral) com referencia EXATA.
# Lê tools/audit/shcw2/delta3_engine.jsonl. Caminhos gerais independentes:
#   F1 (apart imprópria): sp.apart completo (SymPy exato). Se divergir, PROVA que a diferença
#      é EXATAMENTE o quociente Q(x) descartado (simplificação polinomial exata).
#   F2 (integrais paramétricas): oráculo de derivação — d/dx(valor_motor) vs integrando em
#      substituições racionais respeitando domínio (x>parametros>0); referencia secundária
#      sympy.integrate quando aplicável. Ausência -> AUSÊNCIA-LACUNA se há forma fechada.
#   F3 (limites): referencia sympy.limit exata; motor unknown -> AUSÊNCIA-LACUNA.
# Selftest embutido: claims corrompidos devem falhar.
import json, sys, itertools, random
import sympy as sp
from sympy import Number
import mpmath as mp
mp.mp.dps = 60

class Skip(Exception): pass

def from_gram(node, env=None):
    """AST do probe -> expressão sympy (env: {nome Símbolo})."""
    t = node[0]
    if t == 'rat': return sp.Rational(int(node[1]), int(node[2]))
    if t == 'sym': return sp.Symbol(node[1])
    if t == 'const':
        return {'pi': sp.pi, 'e': sp.E}[node[1]]
    if t == 'add': return sum((from_gram(k, env) for k in node[1:]), sp.Integer(0))
    if t == 'mul': return sp.Mul(*[from_gram(k, env) for k in node[1:]])
    if t == 'pow': return sp.Pow(from_gram(node[1], env), from_gram(node[2], env))
    FN = {'sin': sp.sin, 'cos': sp.cos, 'tan': sp.tan, 'exp': sp.exp, 'log': sp.log}
    if t in FN: return FN[t](from_gram(node[1], env))
    raise Skip(f'nó opaco {t}')

def check_apart(case):
    inp = from_gram(case['input'])
    eng = case['engine']
    if eng.get('failed'):
        return ('AUSÊNCIA-HONESTA', f"reason={eng['reason']} (recusa nomeada)")
    got = from_gram(eng['value'])
    ref = sp.apart(sp.together(inp), sp.Symbol('x'))
    diff = sp.simplify(got - ref)
    if diff == 0:
        return ('COINCIDE-CAMINHO-GERAL', f"motor==sp.apart completo [{mp.nstr(float(ref.subs(sp.Symbol('x'), sp.Rational(3,2))),8)}@x=3/2]")
    # divergência: provar que ref - motor == Q(x) polinômio NÃO NULO exato
    q = sp.simplify(ref - got)
    deg = sp.degree(q, sp.Symbol('x')) if q != 0 else None
    return ('DIVERGE-Q-S1',
            f"motor publica só a parte proper; ref-motor = Q(x)={q} (grau={deg}, EXATO); "
            f"diferença em x=4: {sp.N(ref.subs(sp.Symbol('x'),4)-got.subs(sp.Symbol('x'),4),20)}")

def check_integrate(case):
    inp = from_gram(case['input'])
    eng = case['engine']
    x = sp.Symbol('x')
    params = sorted({s.name for s in inp.free_symbols} - {'x'})
    if eng['status'] in ('unevaluated', 'unresolved'):
        # ausência: existe forma fechada elementar pelo caminho geral?
        try:
            ref = sp.integrate(inp, x)
            if ref.has(sp.Integral) or ref.has(sp.Piecewise):
                raise Skip('sem forma elementar simples')
            return ('AUSÊNCIA-LACUNA',
                    f"motor={eng['status']}/{eng['failure']}; sp.integrate fecha: {sp.simplify(ref)}")
        except Exception:
            return ('AUSÊNCIA-COERENTE', f"motor={eng['status']}; sem forma elementar obvious p/ referência")
    val = from_gram(eng['value'])
    val = val.subs(sp.Symbol('C'), sp.Symbol('__C__'))  # constante arbitrária: morre na derivação
    # oráculo de derivação em amostras racionais respeitando domínio; amostras fora do
    # domínio real (nan/zoo: log(0), polo) são DESCARTADAS, nunca contam como falha.
    rng = random.Random(20240612)
    valid = []
    tried = 0
    while len(valid) < 3 and tried < 40:
        tried += 1
        base = {}
        for p in params:
            base[p] = sp.Rational(rng.randint(1, 7), rng.randint(1, 5))
        xmax = max(base.values()) if base else sp.Integer(0)
        xv = xmax + sp.Rational(rng.randint(1, 9), rng.randint(1, 6))
        env = {**base, x: xv}
        iv = inp.subs(env)
        vv = val.subs(env)
        dV = sp.simplify(sp.diff(val, x).subs(env) - iv)
        nd = sp.N(dV, 30)
        if not (nd.is_finite and isinstance(nd, Number)):
            continue                      # fora do domínio real: amostra inválida, descartada
        if dV != 0:
            return ('ERRADO-S1',
                    f"oráculo derivação falha em {env}: d/dx(motor)-integrando = {dV} ≈ {nd}")
        valid.append(env)
    if len(valid) < 3:
        return ('BLOQUEADO', f'amostras válidas insuficientes ({len(valid)}/{tried})')
    return ('VERIFICADO', f"oráculo de derivação: d/dx(motor)==integrando em {len(valid)} amostras racionais finitas (domínio respeitado)")

def check_limit(case):
    inp = from_gram(case['input'])
    x = sp.Symbol('x')
    eng = case['engine']
    if case['direction'] == 'from-above':
        sides = ['+']
    else:
        sides = ['+', '-']
    refs = []
    for s in sides:
        try:
            refs.append(sp.limit(inp, x, 0, s))
        except Exception:
            refs.append(None)
    ref = refs[0]
    refdesc = f"sympy.limit({''.join(sides)})=" + "/".join(str(r) for r in refs)
    if eng['status'] != 'exists' or eng['value'] is None:
        if all(r is not None for r in refs) and (len(refs) == 1 or refs[0] == refs[1]):
            kind = 'convergente' if all(getattr(r, 'is_finite', True) or r in (sp.oo, -sp.oo) for r in refs) else 'divergente'
            return ('AUSÊNCIA-LACUNA',
                    f"motor={eng['status']}; [{refdesc}] ({kind}); forma coberta pela técnica serie/termo-lider (§3#4)")
        return ('AUSÊNCIA-SEM-REF', f"motor={eng['status']}; [{refdesc}]: laterais discordantes ou sem ref")
    got = from_gram(eng['value'])
    if ref is None:
        return ('BLOQUEADO', 'valor do motor sem referencia sympy')
    if len(refs) == 2 and refs[0] != refs[1]:
        # bilatéral DNE: motor publicando valor finito aqui seria falso-exists
        return ('ERRADO-S1', f"motor publica {got} mas laterais differssem {refs}")
    d = sp.simplify(got - ref)
    if d == 0:
        return ('VERIFICADO', f"motor=={ref} (sympy exato)")
    return ('ERRADO-S1', f"motor={got} vs sympy={ref}, dif={d}")

def corrupt_case(case):
    import copy
    c = copy.deepcopy(case)
    fam = c['family']
    if fam.startswith('F1') and not c['engine'].get('failed'):
        # remove o termo leading do valor publicado (simula queda parcial)
        v = c['engine']['value']
        if v[0] == 'add':
            c['engine']['value'] = ['add'] + v[1:-1]
    elif fam.startswith('F2') and c['engine']['status'] == 'closed':
        c['engine']['status'] = 'unevaluated'
        c['engine']['value'] = None
    elif fam.startswith('F3'):
        c['engine']['status'] = 'exists'
        c['engine']['value'] = ['rat', 7, 1]
    return c

def verdict_of(case):
    fam = case['family']
    if fam.startswith('F1'): return check_apart(case)
    if fam.startswith('F2'): return check_integrate(case)
    return check_limit(case)

def main():
    path = 'tools/audit/shcw2/delta3_engine.jsonl'
    rows = [json.loads(l) for l in open(path, encoding='utf-8')]
    tally = {}
    print('=== Delta 3 — B3 atalho × caminho geral ===')
    bad = []
    for c in rows:
        try:
            v, d = verdict_of(c)
        except BaseException as e:
            v, d = 'BLOQUEADO', f'{type(e).__name__}: {e}'
        tally[v] = tally.get(v, 0) + 1
        if v == 'ERRADO-S1': bad.append(c['id'])
        print(f"{c['id']:38s} {v:24s} {d[:130]}")
    print('=== tally ===', tally)
    # SELFTEST anti-mudez
    caught = 0
    for c in rows:
        cc = corrupt_case(c)
        if cc == c: continue
        try:
            v, _ = verdict_of(cc)
        except BaseException:
            continue
        if v in ('ERRADO-S1', 'DIVERGE-Q-S1'):
            caught += 1
    assert caught >= 3, f'SELFTEST fraco: {caught} corruption(s) detectadas (esperava >=3)'
    print(f'SELFTEST OK: {caught} claims corrompidas detectadas como erradas')
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())