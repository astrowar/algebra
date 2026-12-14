# verify_diff.py — verificador INDEPENDENTE da frente DERIVADAS (SHC-DIF auditoria).
# Estratégia primária (B4): diferença central em ALTA precisão via mpmath (dps=60),
#   h=1e-10, tolerância EXPLÍCITA 1e-14 (relativa ou absoluta) — truncamento O(h^2)~1e-20
#   dominates errand; round-off ~1e-50 irrelevante em dps=60.
# Estratégia secundária: quadratura numérica de F' (engine) vs F(b)-F(a) em janelas limpas.
# --selftest: claims ERRADAS deliberadas DEVEM falhar (verificador auditado antes de uso).
import json, sys, math, re, io
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
from mpmath import mp, mpf, diff, quad, fabs, floor, sign as msign
mp.dps = 60

H = mpf('1e-10')
TOL = mpf('1e-14')

def rat(node):
    return mpf(int(node[1])) / mpf(int(node[2]))

class Skip(Exception):
    pass

def ev(node, env):
    """Avalia a gramática do probe. Raise Skip quando não avaliable."""
    tag = node[0]
    if tag == 'rat':
        return rat(node)
    if tag == 'sym':
        name = node[1]
        if name not in env:
            raise Skip(f'símbolo {name} sem atribuição')
        return env[name]
    if tag == 'const':
        if node[1] == 'pi': return mp.pi
        if node[1] == 'e':  return mp.e
        raise Skip('constante complexa/reservada')
    if tag == 'add':
        return mp.fsum(ev(k, env) for k in node[1:])
    if tag == 'mul':
        r = mpf(1)
        for k in node[1:]:
            r *= ev(k, env)
        return r
    if tag == 'pow':
        return ev(node[1], env) ** ev(node[2], env)
    FN = {'sin': mp.sin, 'cos': mp.cos, 'tan': mp.tan, 'exp': mp.exp, 'log': mp.log,
          'arcsin': mp.asin, 'arccos': mp.acos, 'arctan': mp.atan,
          'sinh': mp.sinh, 'cosh': mp.cosh, 'tanh': mp.tanh,
          'gamma': mp.gamma, 'abs': lambda z: mp.fabs(z)}
    if tag == 'sign':
        raise Skip('sign nativo fora do catálogo do verificador')
    if tag.startswith('cfn:') or tag == 'deriv' or tag in ('ext', 'approx', 'inact', 'list', 'other'):
        raise Skip(f'nó opaco {tag}')
    if tag in FN:
        arg = ev(node[1], env)
        v = FN[tag](arg)
        if isinstance(v, (mp.mpc, complex)):
            raise Skip(f'{tag} saiu complexo em {arg}')
        return v
    raise Skip(f'tag desconhecida {tag}')

def central(fexpr, p, step=None):
    h = H if step is None else step
    return (fexpr(p + h) - fexpr(p - h)) / (2 * h)

def ndiff(fexpr, p, n):
    # diferença central n-ária iterada (passos maiores por aplicação: estabilidade)
    step = mpf('1e-6')
    cur = p
    for _ in range(n):
        cur = central(lambda z: fexpr(z), cur, step)
    return cur

def check_case(c, perturb=None):
    """Retorna (verdict, detalhe). Verdicts: OK / ABSENT-HONEST / SKIP / FAIL."""
    cid = c['id']
    eng = c.get('engine')
    expect = c['expect']
    if isinstance(eng, dict):   # canal vetor / reject
        if expect == 'vector-blocked':
            ok = eng['n'] == 2 and eng['blocked_at'] == 2 and eng['failure'] == 'not-supported'
            return ('OK' if ok else 'FAIL', f"vector n={eng['n']} blocked={eng['blocked_at']} fail={eng['failure']}")
        if expect == 'reject':
            return ('OK' if eng.get('rejected') else 'FAIL', 'negative-order reject')
        return ('SKIP', 'estrutura não verificável')
    if perturb is not None and eng is not None:
        eng = perturb(eng)
    if expect == 'absent':
        return ('ABSENT-HONEST' if eng is None else 'FAIL',
                'ausência honesta' if eng is None else f'esperava ausência, veio valor')
    if expect == 'zero':
        ok = eng == ['rat', 0, 1]
        return ('OK' if ok else 'FAIL', f'zero? engine={eng}')
    if expect in ('operator', 'operator2', 'operator-at-point'):
        s = json.dumps(eng)
        need2 = '"deriv"' in s
        if expect == 'operator2':
            ok = need2 and s.count('"deriv"') >= 2
        elif expect == 'operator-at-point':
            sub = json.dumps(c.get('sub'))
            ok = '"deriv"' in s and '["cfn","f"]' not in sub and '"cfn:f",["rat",2,1]' in sub.replace("'", '"') or '"cfn:f",["rat",2,1]' in sub
        else:
            ok = need2
        return ('OK' if ok else 'FAIL', f'assento operador presente={need2}')
    if expect == 'same':
        return ('OK' if eng == c['f'] else 'FAIL', 'ordem 0 identidade')
    if expect == 'one':
        return ('OK' if eng == ['rat', 1, 1] else 'FAIL', f'd|x|=1 sob positive: {eng}')
    if expect == 'value-sign':
        pts = [[rat(p[0])] for p in c['points']]
        for p in pts:
            try:
                v = ev(eng, {'x': p[0]})
            except Skip as e:
                return ('SKIP', str(e))
            want = mpf(1) if p[0] > 0 else mpf(-1)
            if fabs(v - want) > TOL:
                return ('FAIL', f'sign({p[0]}) esperado {want}, engine {v}')
        return ('OK', 'sign(x) correto nos pontos')
    if expect == 'exact-num':
        # golden embutido na nota: procurar fração 'GOLDEN a/b'
        note = c.get('note', '')
        m = re.search(r'golden\s+(\d+)/(\d+)', note)
        if not m:
            return ('SKIP', 'sem golden na nota')
        want = mpf(int(m.group(1))) / mpf(int(m.group(2)))
        env = dict(zip([s[1] for s in c['syms']], [rat(p[0]) for p in c['points'][0]]))
        try:
            got = ev(eng, env)
        except Skip as e:
            return ('SKIP', str(e))
        return ('OK' if fabs(got - want) <= TOL else 'FAIL', f'{got} vs golden {want}')
    if expect == 'record':
        return ('SKIP', 'caso somente-registro')
    if expect != 'value':
        return ('SKIP', f'expect desconhecido {expect}')
    # ===== value: diferença central + quadratura opcional =====
    order = int(re.search(r'order(\d+)', cid).group(1)) if 'order' in cid else 1
    golden = re.search(r'golden\s+(\d+)/(\d+)', c.get('note', ''))
    syms = [s[1] for s in c.get('syms', [])] or ['x']
    results = []
    for pt in c['points']:
        base = {name: rat(pt[i]) for i, name in enumerate(syms)}
        try:
            f_at = lambda p: ev(c['f'], {**base, syms[0]: p})
            cd = ndiff(f_at, base[syms[0]], order) if order > 1 else central(f_at, base[syms[0]])
            dv = ev(eng, base)
        except Skip as e:
            if golden and eng is not None:
                want = mpf(int(golden.group(1))) / mpf(int(golden.group(2)))
                try:
                    got = ev(eng, base)
                except Skip:
                    return ('SKIP', str(e))
                return ('OK' if fabs(got - want) <= TOL else 'FAIL',
                        f'f opaco: engine={mp.nstr(got,10)} vs golden {want}')
            return ('SKIP', str(e))
        err = fabs(dv - cd)
        scale = max(mpf(1), fabs(cd))
        tol_use = TOL if order == 1 else mpf('1e-9')
        if err > tol_use * scale:
            return ('FAIL', f"p={base} ordem{order}: F^(n)(motor)={mp.nstr(dv,10)} vs difnum={mp.nstr(cd,10)} erro={mp.nstr(err,3)}")
        results.append((base, dv))
    # quadratura F' vs F(b)-F(a) na janela ao redor dos pontos (se todos reais-finitos)
    if len(results) >= 2 and c['family'] in ('B-variable-power', 'C-composition-depth', 'D-large-sums', 'H-product-quotient'):
        lo = min(b[syms[0]] for b, _ in results) - mpf('0.2')
        hi = max(b[syms[0]] for b, _ in results) + mpf('0.2')
        g_at = lambda p: ev(c['f'], {**base0(results, syms), syms[0]: p})
        d_at = lambda p: ev(eng, {**base0(results, syms), syms[0]: p})
        try:
            q = quad(d_at, [lo, hi])
            delta = g_at(hi) - g_at(lo)
        except Exception as e:
            return ('OK-central-only', f'quadratura inviável: {e}')
        if fabs(q - delta) > mpf('1e-20') * max(mpf(1), fabs(delta)):
            return ('FAIL', f'FTC falhou: ∫F\'={mp.nstr(q,10)} vs F(b)-F(a)={mp.nstr(delta,10)}')
        return ('OK', f'central+FTC ok (∫F\'−ΔF={mp.nstr(fabs(q-delta),3)})')
    return ('OK', f'central ok em {len(results)} ponto(s)')

def base0(results, syms):
    return dict(results[0][0])

def perturb_plus_one(eng):
    # injeta +1 no topo para simular claim errado (usado só pelo --selftest)
    if isinstance(eng, list) and eng[0] in ('add', 'mul'):
        return [eng[0]] + list(eng[1:]) + [['rat', 1, 1]]
    return eng

def main():
    path = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith('--') else '.szwork/shc-dif/probes.jsonl'
    selftest = '--selftest' in sys.argv
    rows = [json.loads(l) for l in open(path, encoding='utf-8')]
    fails, skips = [], []
    tally = {}
    for c in rows:
        verdict, detail = check_case(c)
        tally[verdict] = tally.get(verdict, 0) + 1
        if verdict == 'FAIL':
            fails.append((c['id'], detail))
        elif verdict == 'SKIP':
            skips.append((c['id'], detail))
    if selftest:
        # claims erradas DELIBERADAS devem falhar:
        caught = 0
        victim = next(c for c in rows if c['expect'] == 'value')
        v1, _ = check_case(victim, perturb=perturb_plus_one)
        assert v1 == 'FAIL', f'selftest: claim corrompido NÃO foi pego em {victim["id"]}'
        caught += 1
        ghost = dict(next(c for c in rows if c['expect'] == 'absent'))
        ghost['engine'] = ['rat', 7, 1]
        v2, _ = check_case(ghost)
        assert v2 == 'FAIL', 'selftest: ausência fabricada NÃO foi pega'
        caught += 1
        print(f'SELFTEST OK: {caught}/2 claims errados detectados (verificador confiável)')
        return 0
    print('=== verificação por caso ===')
    for c in rows:
        verdict, detail = check_case(c)
        print(f"{c['id']:34s} {verdict:16s} {detail[:110]}")
    print('=== tally ===', tally)
    print('=== FAILS ===')
    for fid, det in fails:
        print(fid, '::', det)
    return 1 if fails else 0

if __name__ == '__main__':
    sys.exit(main())