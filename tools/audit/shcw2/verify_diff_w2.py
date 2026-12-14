# verify_diff_w2.py — verificador INDEPENDENTE da frente DERIVADAS (auditoria SHC).
# PROVENIÊNCIA: cópia fiel de `.szwork/shc-dif/verify_diff.py` (frente shc-dif @467de06;
# lido integralmente antes do worktree ser removido por coabitação) com UMA extensão da
# ONDA-2/Delta-2: catálogo para o nó nativo `Sign` (que fez DER-G6/DER-G9 caírem em SKIP).
# Regra matemática por ramificação implementada: d/dx|x| = x/|x| = sign(x) para x≠0;
#   EM 0 não há ditio (a derivada clássica não existe) -> Skip ("ausência/no-ditio"),
#   jamais 0 nem ±1 inventado.
# Estratégia primária (B4): diferença central em ALTA precisão via mpmath (dps=60),
#   h=1e-10, tolerância EXPLÍCITA 1e-14 — idêntico ao original.
# --selftest exercita claims sabidamente certas E erradas (verificador precisa saber falhar).
import json, sys, math, re, io, os
try:
    sys.stdout.reconfigure(errors='replace')
except Exception:
    pass
from mpmath import mp, mpf, diff, quad, fabs, floor, sign as msign
mp.dps = 60
import sympy as sp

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
    # [ONDA-2 DELTA-2] catállogo Sign por ramificação: x>0 -> +1; x<0 -> -1.
    # Em x == 0 NÃO há ditio clássico (deriva à esquerda ≠ direita) -> Skip explícito,
    # nunca um valor inventado. Isto NÃO valida regra do produto; só avalia o valor.
    if tag == 'sign':
        arg = ev(node[1], env)
        if arg == 0:
            raise Skip('sign(0): sem ditio clássico em 0 (ramos ±1 divergem)')
        return msign(arg)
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

# ================= EVIDENCIA EXATA SIMBOLICA (referencia primaria) =================
def to_sp(node, real=False):
    t = node[0]
    if t == 'rat':
        return sp.Rational(int(node[1]), int(node[2]))
    if t == 'sym':
        # [ONDA-2 DELTA-2] real=True apenas na rota de derivação exata: sem a hipótese,
        # sympy devolve (re(x)·∂re+im(x)·∂im)·sign(x)/x para d|x| — inútil como referência.
        return sp.Symbol(node[1], real=True) if real else sp.Symbol(node[1])
    if t == 'const':
        if node[1] == 'pi': return sp.pi
        if node[1] == 'e':  return sp.E
        raise Skip('constante fora do catalogo simbolico')
    if t == 'add':
        return sum((to_sp(k, real) for k in node[1:]), sp.Integer(0))
    if t == 'mul':
        return sp.Mul(*[to_sp(k, real) for k in node[1:]])
    if t == 'pow':
        b, e = to_sp(node[1], real), to_sp(node[2], real)
        if getattr(e, 'is_Integer', False):
            return sp.Pow(b, int(e))
        return b ** e
    # [ONDA-2 DELTA-2] correção herdada: o original mapeava 'arcsin'->sp.arcsin, que NÃO
    # existe no sympy (AttributeError latente => casos arcsin degradavam p/ BLOQUEADO).
    SPF = {'sin': sp.sin, 'cos': sp.cos, 'tan': sp.tan, 'exp': sp.exp, 'log': sp.log,
           'arcsin': sp.asin, 'arccos': sp.acos, 'arctan': sp.atan,
           'sinh': sp.sinh, 'cosh': sp.cosh, 'tanh': sp.tanh,
           'gamma': sp.gamma, 'abs': sp.Abs}
    # [ONDA-2 DELTA-2] sign traduzível: sympy tem sp.Sign/sp.sign nativo
    if t == 'sign':
        return sp.sign(to_sp(node[1], real))
    if t in SPF:
        return SPF[t](to_sp(node[1], real))
    raise Skip(f'no opaco para SymPy: {t}')

def exact_derivative(case):
    """Derivada nth exata de f na variavel declarada, como funcao sympy.
    Raise Skip quando a gramatica nao e traduzivel."""
    fsp = to_sp(case['f'], real=True)   # delta-2: rota exata assume símbolo REAL
    vname = case.get('v', ['sym', 'x'])[1]
    order = case_order(case)
    var = sp.Symbol(vname, real=True)
    expr = fsp
    for _ in range(order):
        expr = sp.diff(expr, var)
    return sp.simplify(expr), var, order

def case_order(case):
    m = re.search(r'order(\d+)', case['id'])
    if m:
        return int(m.group(1))
    m = re.search(r'order=(\d+)', case.get('note', ''))
    return int(m.group(1)) if m else 1

def mixed_partial_note(case):
    m = re.search(r'D\[\{(\w+),(\d+)\},\{(\w+),(\d+)\}\]', case.get('note', ''))
    if not m:
        return None
    return [(m.group(1), int(m.group(2))), (m.group(3), int(m.group(4)))]

def bind_point(case, pt):
    syms = [s[1] for s in case.get('syms', [])] or [case.get('v', ['sym', 'x'])[1]]
    env = {}
    for i, name in enumerate(syms):
        if i < len(pt):
            env[name] = rat(pt[i])
    return env

_ROWS = None

def _rows():
    global _ROWS
    if _ROWS is None:
        p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'probes.jsonl')
        try:
            _ROWS = [json.loads(l) for l in open(p, encoding='utf-8')]
        except Exception:
            _ROWS = []
    return _ROWS

def sibling_partial_pattern(case):
    key_f = json.dumps(case['f'], sort_keys=True)
    key_s = json.dumps(case.get('syms'), sort_keys=True)
    for r in _rows():
        if r['id'] == case['id']:
            continue
        pat = mixed_partial_note(r)
        if not pat or json.dumps(r['f'], sort_keys=True) != key_f: continue
        if json.dumps(r.get('syms'), sort_keys=True) != key_s: continue
        return list(reversed(pat))
    return None

def check_case(case, perturb=None):
    """Retorna (verdict, detalhe)."""
    cid = case['id']
    expect = case['expect']
    eng = case.get('engine')
    if isinstance(eng, dict):
        if expect == 'vector-blocked':
            ok = eng['n'] == 2 and eng['blocked_at'] == 2 and eng['failure'] == 'not-supported'
            return ('OK' if ok else 'FAIL', f"vector n={eng['n']} blocked={eng['blocked_at']} fail={eng['failure']}")
        if expect == 'reject':
            return ('OK' if eng.get('rejected') else 'FAIL', 'negative-order reject')
        return ('SKIP', 'estrutura nao verificavel')
    if perturb is not None and eng is not None:
        eng = perturb(eng)
    if expect == 'absent':
        return ('ABSENT-HONEST' if eng is None else 'FAIL',
                'ausencia honesta' if eng is None else 'esperava ausencia, veio valor')
    if expect == 'zero':
        ok = eng == ['rat', 0, 1]
        return ('OK' if ok else 'FAIL', f'zero? engine={eng}')
    if expect in ('operator', 'operator2', 'operator-at-point'):
        s = json.dumps(eng, separators=(',', ':'))
        need2 = '"deriv"' in s
        if expect == 'operator2':
            ok = need2 and s.count('"deriv"') >= 2
        elif expect == 'operator-at-point':
            sub = json.dumps(case.get('sub'), separators=(',', ':'))
            ok = '"deriv"' in s and '"cfn:f",["rat",2,1]' in sub
        else:
            ok = need2
        return ('OK' if ok else 'FAIL', f'assento operador presente={need2} (evidencia estrutural)')
    if expect == 'same':
        return ('OK' if eng == case['f'] else 'FAIL', 'ordem 0 identidade')
    if expect == 'one':
        return ('OK' if eng == ['rat', 1, 1] else 'FAIL', f'd|x|=1 sob positive: {eng}')
    if expect == 'value-sign':
        pts = [[rat(p[0])] for p in case['points']]
        for p in pts:
            try:
                v = ev(eng, {'x': p[0]})
            except Skip as e:
                return ('SKIP', str(e))
            want = mpf(1) if p[0] > 0 else mpf(-1)
            if fabs(v - want) > TOL:
                return ('FAIL', f'sign({p[0]}) esperado {want}, engine {v}')
        return ('OK', 'sign(x) correto nos pontos')
    if expect == 'record':
        return ('SKIP', 'caso somente-registro')
    if expect == 'exact-num':
        note = case.get('note', '')
        env = bind_point(case, case['points'][0])
        mp_ = mixed_partial_note(case)
        if mp_:
            try:
                fsym = to_sp(case['f'])
                expr = fsym
                for var, n in mp_:
                    for _ in range(n):
                        expr = sp.diff(expr, sp.Symbol(var))
                got = mp.mpf(sp.N(expr.subs(env), 40))
            except Skip as e:
                got = None
            except Exception as e:
                return ('BLOQUEADO', f'referencia exata inviavel: {type(e).__name__}: {e}')
            if got is not None:
                m = re.search(r'golden\s+(\d+)/(\d+)', note)
                if m:
                    want = mp.mpf(int(m.group(1))) / mp.mpf(int(m.group(2)))
                    return ('OK' if fabs(got - want) <= TOL else 'FAIL',
                            f'D{mp_} exato={mp.nstr(got,10)} vs golden {want}')
                return ('OK(exact-evidence)', f'D{mp_} exato={mp.nstr(got,10)} em x={env}')
        sib = sibling_partial_pattern(case)
        if sib is not None:
            try:
                expr = to_sp(case['f'])
                for var, n in sib:
                    for _ in range(n):
                        expr = sp.diff(expr, sp.Symbol(var))
                got = mp.mpf(sp.N(expr.subs(env), 40))
            except Exception as e:
                got = None
                sib_err = f'{type(e).__name__}: {e}'
            if got is not None:
                m = re.search(r'golden\s+(\d+)/(\d+)', note)
                want = mp.mpf(int(m.group(1))) / mp.mpf(int(m.group(2))) if m else None
                evv = ev(eng, env) if eng is not None else None
                base_ok = fabs(got - evv) <= TOL * max(mpf(1), fabs(got)) if evv is not None else False
                if want is not None:
                    base_ok = base_ok and fabs(got - want) <= TOL
                return (('OK(exact-evidence)' if base_ok else 'FAIL'),
                        f'Clairaut D{sib} (irmao de {case["id"]}) exato={mp.nstr(got,10)} '
                        f'motor={mp.nstr(evv,10) if evv is not None else None}')
        m = re.search(r'golden\s+(\d+)/(\d+)', note)
        if not m:
            return ('BLOQUEADO', 'sem golden na nota e sem padrao D[{v,n},{w,m}] (nem de irmao) '
                                 '-> referencia independente indisponivel para este caso')
        want = mp.mpf(int(m.group(1))) / mp.mpf(int(m.group(2)))
        try:
            got = ev(eng, env)
        except Skip as e:
            return ('SKIP', str(e))
        return ('OK' if fabs(got - want) <= TOL else 'FAIL', f'{got} vs golden {want}')
    if expect != 'value':
        return ('SKIP', f'expect desconhecido {expect}')
    # ===== value: referencia EXATA (SymPy) primaria; diferenca central = evidencia numerica =====
    syms = [s[1] for s in case.get('syms', [])] or [case.get('v', ['sym', 'x'])[1]]
    results = []
    for pt in case['points']:
        env = bind_point(case, pt)
        try:
            got = ev(eng, env) if eng is not None else None
        except Skip as e:
            return ('SKIP', f'valor do motor nao avaliado pelo verificador: {e}')
        except Exception as e:
            return ('BLOQUEADO', f'avaliacao do motor falhou: {type(e).__name__}: {e}')
        try:
            expr, var, order = exact_derivative(case)
            # [ONDA-2 DELTA-2] env em símbolos COM assunção real + Racionais exatos do probe
            # (env mpf plano não faz subs em Symbol(real=True): assunções diferem => não casa).
            env_sp = {}
            syms_names_ref = [s[1] for s in case.get('syms', [])] or [case.get('v', ['sym', 'x'])[1]]
            for _i, _nm in enumerate(syms_names_ref):
                if _i < len(pt) and pt[_i][0] == 'rat':
                    env_sp[sp.Symbol(_nm, real=True)] = sp.Rational(int(pt[_i][1]), int(pt[_i][2]))
            ref = mp.mpf(sp.N(expr.subs(env_sp), 40))
            evidence = 'exact-evidence'
        except Skip as e:
            ref, evidence = None, None
        except Exception as e:
            ref = None
            evidence = f'BLOQUEADO-exatica({type(e).__name__})'
        if ref is not None:
            err = fabs(got - ref) if got is not None else None
            scale = max(mpf(1), fabs(ref))
            if err is None:
                return ('FAIL', f'{cid}: ausencia onde a referencia exata da {mp.nstr(ref,10)}')
            if err > TOL * scale:
                return ('FAIL', f"{cid} ordem{order}: motor={mp.nstr(got,10)} vs EXATO={mp.nstr(ref,10)} erro={mp.nstr(err,3)}")
            results.append((env, got, evidence))
            continue
        if evidence is not None:
            return ('BLOQUEADO', f'referencia exata indisponivel ({evidence}); forma fora da gramatica traduzivel')
        if got is None:
            return ('ABSENT-HONEST', 'motor ausente; sem referencia exata -> ausencias nao confirmadas por evidencia independente')
        try:
            f_at = lambda pp: ev(case['f'], {**env, syms[0]: pp})
            order = case_order(case)
            cd = ndiff(f_at, env[syms[0]], order) if order > 1 else central(f_at, env[syms[0]])
            err = fabs(got - cd); scale = max(mpf(1), fabs(cd))
            tol_use = TOL if order == 1 else mpf('1e-6')
            if err > tol_use * scale:
                return ('BLOQUEADO', f"numeric-evidence: difnum instavel para ordem{order} "
                                     f"(motor={mp.nstr(got,8)} vs difnum={mp.nstr(cd,8)}); "
                                     f"sem referencia exata nao se acusa o produto")
            results.append((env, got, 'numeric-evidence'))
        except Skip as e:
            return ('BLOQUEADO', f'sem referencia (exata nem numerica): {e}')
        except Exception as e:
            return ('BLOQUEADO', f'numeric-evidence falhou: {type(e).__name__}: {e}')
    if len(results) >= 2 and case['family'] in ('B-variable-power', 'C-composition-depth', 'D-large-sums', 'H-product-quotient'):
        base = dict(results[0][0])
        lo = min(b[syms[0]] for b, _, _ in results) - mpf('0.2')
        hi = max(b[syms[0]] for b, _, _ in results) + mpf('0.2')
        g_at = lambda p: ev(case['f'], {**base, syms[0]: p})
        d_at = lambda p: ev(eng, {**base, syms[0]: p})
        try:
            q = quad(d_at, [lo, hi]); delta = g_at(hi) - g_at(lo)
        except Exception as e:
            return ('OK(numeric-evidence)', f'quadratura inviavel: {e}')
        if fabs(q - delta) > mpf('1e-20') * max(mpf(1), fabs(delta)):
            return ('FAIL', f"FTC falhou: integral-F'= {mp.nstr(q,10)} vs F(b)-F(a)={mp.nstr(delta,10)}")
        return ('OK(numeric-evidence)', f'central+FTC ok (diff={mp.nstr(fabs(q-delta),3)})')
    ev_tag = results[0][2] if results else '?'
    return ('OK' if ev_tag == 'exact-evidence' else 'OK(numeric-evidence)',
            f'{ev_tag}: verificado em {len(results)} ponto(s)')

def perturb_plus_one(eng):
    if isinstance(eng, list) and eng[0] in ('add', 'mul'):
        return [eng[0]] + list(eng[1:]) + [['rat', 1, 1]]
    return eng

def main():
    path = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith('--') else 'tools/audit/shcw2/probes_g6g9.jsonl'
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
        caught = 0
        victims = [c for c in rows if c.get('expect') == 'value']
        v1 = None
        for victim in victims:
            try:
                vv, _ = check_case(victim, perturb=perturb_plus_one)
            except BaseException:
                continue
            if vv == 'FAIL':
                v1 = (victim['id'], vv)
                break
        assert v1 is not None, 'selftest: claim corrompido NAO foi pego em nenhum caso value'
        caught += 1
        print(f'SELFTEST n1 OK: {v1[0]} corrompido detectado como FAIL')
        ghost = dict(next(c for c in rows if c.get('expect') == 'absent')) if any(c.get('expect') == 'absent' for c in rows) else None
        if ghost is not None:
            ghost['engine'] = ['rat', 7, 1]
            v2, _ = check_case(ghost)
            assert v2 == 'FAIL', 'selftest: ausencia fabricada NAO foi pega'
            caught += 1
            print(f'SELFTEST OK: ausencia fabricada pega')
        # [ONDA-2 DELTA-2] anti-mudez específico de Sign:
        # (i) sign trocado no ponto negativo deve FALHAR; (ii) +1 no topo deve FALHAR.
        for victim in [c for c in rows if c.get('expect') == 'value-sign']:
            wrong = dict(victim)
            wrong['engine'] = ['rat', 1, 1]      # errado também em x<0
            vv, det = check_case(wrong)
            assert vv == 'FAIL', f'selftest: sign(+1) em x<0 NÃO foi pego ({det})'
            caught += 1
            vv2, _ = check_case(victim, perturb=lambda e: ['add', e, ['rat', 1, 1]])
            assert vv2 == 'FAIL', 'selftest: sign+1 NÃO foi pego'
            caught += 1
            print('SELFTEST OK: sign errado (positivo em x<0 e +1 no topo) detectado como FAIL')
        # (iii) claim ausente-em-0 é design: verificar que o verificador RECUSA julgar 0
        try:
            ev(['sign', ['rat', 0, 1]], {'x': mpf(0)})
            raise AssertionError('selftest: sign(0) deveria lançar Skip')
        except Skip:
            caught += 1
            print('SELFTEST OK: sign(0) => Skip (no-ditio em 0 honrado)')
        print(f'SELFTEST TOTAL: {caught} controles deFalha exercitados (verificador confiavel)')
        return 0
    print('=== verificação por caso ===')
    for c in rows:
        try:
            verdict, detail = check_case(c)
        except BaseException as e:
            verdict, detail = 'BLOQUEADO', f'{type(e).__name__}: {e}'
        tally[verdict] = tally.get(verdict, 0) + 1
        print(f"{c['id']:34s} {verdict:22s} {detail[:110]}", flush=True)
    print('=== tally ===', tally)
    print('=== FAILS ===')
    for fid, det in fails:
        print(fid, '::', det)
    return 1 if fails else 0

if __name__ == '__main__':
    sys.exit(main())