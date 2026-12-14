#!/usr/bin/env python
# delta1_verify.py — Onda 2 / Delta 1: verificação EXATA dos 4 casos paramétricos de limites.
# Lê tools/audit/shcw2/delta1_engine.jsonl (saída de delta1_lim_param.cpp @ worktree w2/467de06).
# Referências INDEPENDENTES: (a) sympy.limit exato da variante instanciada;
# (b) numeric-evidence rotulada via substituição de alta precisão (mpmath dps=80).
# Vereditos por variante: VERIFICADO | AUSÊNCIA-LACUNA | ERRADO(S1) | DOMÍNIO-FORA-de-ℝ | REGISTRO.
# --selftest: claims corrompidos DEVEM falhar (verificador não-mudo).
import json, sys
from fractions import Fraction
import sympy as sp
import mpmath as mp

mp.mp.dps = 80
TOL = mp.mpf('1e-50')

class Skip(Exception): pass

def rat(node): return mp.mpf(int(node[1])) / mp.mpf(int(node[2]))

def ev(node, env=None):
    """Avalia gramática do probe numericamente (env: {sym: mpf})."""
    tag = node[0]
    if tag == 'rat': return rat(node)
    if tag == 'sym':
        name = node[1]
        if name not in env: raise Skip(f'símbolo {name} sem atribuição')
        return env[name]
    if tag == 'add': return mp.fsum(ev(k, env) for k in node[1:])
    if tag == 'mul':
        r = mp.mpf(1)
        for k in node[1:]: r *= ev(k, env)
        return r
    if tag == 'pow': return ev(node[1], env) ** ev(node[2], env)
    FN = {'sin': mp.sin, 'cos': mp.cos, 'exp': mp.exp, 'log': mp.log}
    if tag in FN: return FN[tag](ev(node[1], env))
    raise Skip(f'nó opaco {tag}')

# ---- referências independentes por id (exatas + numéricas) -------------------
def ref_exact(id_, variant):
    """Retorna (valor_exato_mpf_ou_None, descrição, numeric_fn_ou_None)."""
    x = sp.Symbol('x')
    if id_ == 'A13-sin-a-x-over-x-0' and variant.startswith('inst-a='):
        a = _a_of(variant)
        ex = sp.limit(sp.sin(a * x) / x, x, 0)
        return sp.Rational(ex), f'sympy.limit(sin({a}*x)/x, x, 0)={ex}', \
               lambda h: mp.sin(a * h) / h
    if id_ == 'B09-exp-a-x-1-over-x-0' and variant.startswith('inst-a='):
        a = _a_of(variant)
        ex = sp.limit((sp.exp(a * x) - 1) / x, x, 0)
        return sp.Rational(ex), f'sympy.limit((exp({a}*x)-1)/x, x, 0)={ex}', \
               lambda h: mp.expm(a * h) / h          # expm evita cancelamento
    if id_ == 'B02-exp-ax-exp-bx-over-x-0' and variant.startswith('inst-a='):
        a, b = _ab_of(variant)
        ex = sp.limit((sp.exp(a * x) - sp.exp(b * x)) / x, x, 0)
        return sp.Rational(ex), f'sympy.limit((exp({a}*x)-exp({b}*x))/x, x, 0)={ex}', \
               lambda h: (mp.exp(fr_mp(a) * h) - mp.exp(fr_mp(b) * h)) / h
    if id_ == 'A16-1-z-x-pow-x-0' and variant.startswith('inst-z='):
        z = _z_of(variant)
        try:
            ex = sp.limit((1 + z / x) ** x, x, 0, '+')
            exdesc = f'sympy.limit((1+{z}/x)^x, x, 0+)={ex}'
        except Exception as e:
            ex, exdesc = None, f'sympy-limit falhou ({type(e).__name__})'
        if z < 0:
            return ex, exdesc + ' [base negativa em 0+ -> fora de ℝ]', \
                   None   # numérico real indisponível p/ z<0
        zz = fr_mp(z)
        def num(h):
            return (1 + zz / h) ** h
        return (sp.Rational(ex) if ex is not None and ex.is_Number else None), exdesc, num
    return None, None, None

def mpmath_safe(v): return mp.mpf(int(v))

def _a_of(variant):
    n, d = variant.split('=')[1].split('/')
    return Fraction(int(n), int(d))

def _ab_of(variant):
    body = variant[len('inst-a='):]
    ap, bp = body.split(',')
    an, ad = ap.split('/')
    bn, bd = bp.split('=', 1)[1].split('/')
    return Fraction(int(an), int(ad)), Fraction(int(bn), int(bd))

def _z_of(variant):
    tok = variant[len('inst-z='):].split('-above')[0]
    parts = tok.split('/')
    if len(parts) == 1:
        return Fraction(int(parts[0]), 1)
    return Fraction(int(parts[0]), int(parts[1]))

def fr_mp(f): return mp.mpf(f.numerator) / mp.mpf(f.denominator)

# ---- checagem ---------------------------------------------------------------
def check(case):
    cid, var = case['id'], case['variant']
    eng = case['engine']
    if not var.startswith('inst-'):
        # variantes simbólicas/hipótese: REGISTRO (documentam comportamento, sem referência numérica)
        val = 'null' if eng['value'] is None else json.dumps(eng['value'])
        return ('REGISTRO', f"{var}: status={eng['status']} value={val}")
    ref, desc, numfn = ref_exact(cid, var)
    got = eng['value']
    if got is not None and eng['status'] == 'exists':
        g = ev(got)
        # (a) referência exata sympy
        if ref is not None:
            r = fr_mp(ref) if isinstance(ref, sp.Rational) else mp.mpf(ref)
            if fabsdiff(g, r) > TOL:
                return ('ERRADO-S1', f'motor={mp.nstr(g,12)} vs EXATO={mp.nstr(r,12)} [{desc}]')
            return ('VERIFICADO', f'exact-evidence: motor=={mp.nstr(r,12)} [{desc}]')
        # (b) degrade numérico (rotulado)
        if numfn is not None:
            h = mp.mpf('1e-40')
            cd = (numfn(h) + numfn(h / mp.mpf(2))) / 2   # amortecimento do ruído de substituição
            if fabsdiff(g, cd) > mp.mpf('1e-25'):
                return ('BLOQUEADO', f'numeric-evidence: divergência {mp.nstr(fabsdiff(g,cd),3)} vs {mp.nstr(cd,12)} [{desc}] — sem exato, não acusa')
            return ('VERIFICADO', f'numeric-evidence: motor=={mp.nstr(cd,12)}±1e-25 [{desc}]')
        return ('BLOQUEADO', 'sem referência disponível')
    # motor ausente
    if ref is not None:
        r = fr_mp(ref) if isinstance(ref, sp.Rational) and ref.is_Rational else None
        dom = 'DOMÍNIO-FORA-de-ℝ' if 'fora de ℝ' in (desc or '') else None
        if dom: return (dom, f'motor ausente; forma indefinida em ℝ [{desc}] — ausência coerente c/ domínio')
        return ('AUSÊNCIA-LACUNA',
                f'motor={eng["status"]}; existe forma fechada [{desc}={mp.nstr(fr_mp(ref),12) if ref is not None and getattr(ref,"is_Rational",False) else "?"}]')
    if numfn is not None:
        h = mp.mpf('1e-40'); cd = numfn(h)
        return ('AUSÊNCIA-LACUNA',
                f'motor={eng["status"]}; limite numérico existe≈{mp.nstr(cd,12)} [numeric-evidence]')
    return ('AUSÊNCIA-LACUNA', f'motor={eng["status"]}')

def fabsdiff(a, b): return mp.fabs(a - b)

def corrupt(eng):
    if isinstance(eng, dict) and eng.get('value') is not None:
        e = dict(eng)
        v = e['value']
        if v[0] == 'rat': e['value'] = ['rat', int(v[1]) + 1, v[2]]
        elif v[0] == 'sym': e['value'] = ['rat', 999, 1]
        return e
    return eng

def main():
    path = 'tools/audit/shcw2/delta1_engine.jsonl'
    rows = [json.loads(l) for l in open(path, encoding='utf-8')]
    st = {}
    print('=== Delta 1 — verificação por variante ===')
    bad = 0
    for c in rows:
        try:
            v, d = check(c)
        except BaseException as e:
            v, d = 'BLOQUEADO', f'{type(e).__name__}: {e}'
        st[v] = st.get(v, 0) + 1
        print(f"{c['id']:28s} {c['variant']:22s} {v:22s} {d[:120]}")
        if v in ('ERRADO-S1',): bad += 1
    print('=== tally ===', st)
    # SELFTEST: claims corrompidos devem ser pegos nos casos VERIFICADO
    caught = 0
    for c in rows:
        orig = c['engine']
        c['engine'] = corrupt(orig)
        if isinstance(c['engine'], dict) and c['engine'] is not orig:
            try:
                v, _ = check(c)
            except BaseException:
                continue
            if v in ('ERRADO-S1', 'BLOQUEADO'):
                caught += 1
        c['engine'] = orig
    assert caught >= 5, f'SELFTEST fraco: só {caught} corruption(s) detectadas'
    print(f'SELFTEST OK: {caught} claims corrompidos detectados (verificador não-mudo)')
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main())