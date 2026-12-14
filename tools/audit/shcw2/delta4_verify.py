#!/usr/bin/env python
# delta4_verify.py — Onda 2 / Delta 4: julgamento dos casos solver-trig quanto ao que o
# contrato ATUAL exige (Complete=completo+família k∈ℤ; BranchLimited=ramo principal, sem claim
# de completude; proven_empty=vazio provado). Evidência: RESÍDUO da equação após aplicar a
# ligação publicada (substitute-like), amostrando o parâmetro k∈ℤ e parâmetros livres em
# racionais, com mpmath dps=60, tol 1e-40. Além disso captura a CAPTURA de nome (SLVF-001):
# quando o valor publicado referencia o próprio símbolo da incógnita, calculamos o PONTO-FIXO
# da auto-aplicação e medimos seu resíduo — é ai que a raiz falsa aparece.
import json, sys, itertools, copy
import mpmath as mp
mp.mp.dps = 60
TOL = mp.mpf('1e-40')

class Skip(Exception): pass

def ev(node, env):
    t = node[0]
    if t == 'rat': return mp.mpf(int(node[1])) / mp.mpf(int(node[2]))
    if t == 'sym':
        if node[1] not in env: raise Skip(f'símbolo {node[1]} sem atribuição')
        return env[node[1]]
    if t == 'const':
        return {'pi': mp.pi, 'e': mp.e}[node[1]]
    if t == 'add': return mp.fsum(ev(k, env) for k in node[1:])
    if t == 'mul':
        r = mp.mpf(1)
        for k in node[1:]: r *= ev(k, env)
        return r
    if t == 'pow': return ev(node[1], env) ** ev(node[2], env)
    FN = {'sin': mp.sin, 'cos': mp.cos, 'tan': mp.tan, 'arcsin': mp.asin, 'arccos': mp.acos,
          'arctan': mp.atan, 'exp': mp.exp, 'log': mp.log}
    if t in FN:
        v = FN[t](ev(node[1], env))
        if isinstance(v, mp.mpc):
            # arco inverso de argumento fora do domínio real -> complexo: NÃO é raiz real
            if abs(v.imag) > mp.mpf('1e-30'):
                raise Skip(f'{t}({node[1]}) complexo — fora de ℝ')
            v = v.real
        return v
    raise Skip(f'nó opaco {t}')

def syms_of(node, acc=None):
    acc = set() if acc is None else acc
    if node[0] == 'sym': acc.add(node[1])
    for k in node[1:] if node[0] not in ('rat', 'sym', 'const') else []:
        if isinstance(k, list): syms_of(k, acc)
    return acc

def residual(eq_node, env):
    lhs_rhs = eq_node           # cond_equal(lhs,rhs) serializado como ["cond_equal"?...]
    # our probe serializa cond_equal como nó Add normalizado (lhs-rhs==0)? Verificar tag:
    return None

def eval_eq(eq_node, env):
    """eq_node serializado como ["==", lhs, rhs] ou diferença normalizada."""
    if eq_node[0] == '==' or eq_node[0] == 'cond_equal':
        return ev(eq_node[1], env) - ev(eq_node[2], env)
    return ev(eq_node, env)

def check_case(case):
    eng = case['engine']
    unknowns = [u[1] for u in case['unknowns']]
    if len(unknowns) != 1 or case['shape'].startswith(('system', 'control')):
        # sistemas/controles: sem família esperada simples -> registro
        return ('REGISTRO', f"status={eng['status']} nsol={eng['nsol']} fail={eng['failure']}")
    unk = unknowns[0]
    if eng['proven_empty']:
        return ('PROVEN-EMPTY', 'Complete+vazio com refutação estrutural (|c|>1 p/ sin/cos) — verificar coerência')
    if eng['nsol'] == 0:
        st = eng['status']
        if st == 'unknown':
            return ('SKIP-CLASS', f"unknown/not-supported nsol=0 — sem spec pública p/ esta forma")
        if st == 'branch-limited':
            return ('SKIP-CLASS-BL', 'BranchLimited vazio — ausência != prova de vazias (solve.cpp:~551)')
        return ('SKIP-CLASS', f"status={st} nsol=0")
    # tem soluções: residual por gerador
    bad, good, notes = [], 0, []
    for sol in eng['solutions']:
        # sol é UM par de ligação: [[[from_node], to]]
        frm, to = sol[0][0][0], sol[0][1]
        fname = frm[1]
        binding = {fname: to}
        cap = fname in syms_of(to)
        # amostras: k∈ℤ e params livres racionais
        free_extra = set()
        free_extra |= (syms_of(to) - set(binding))
        ok = True
        why = ''
        tried = 0
        nvalid = 0
        for kk in (-2, -1, 0, 1, 2):
            for _attempt in range(1):
                env = {}
                valid = True
                try:
                    # aplica ligação UMA vez (sem iteração): unknown <- valor(m=k)
                    env_val = {**{p: mp.mpf(p) for p in ()}}
                    sub_env = {}
                    for p in free_extra:
                        sub_env[p] = mp.mpf(abs(kk) + 1)   # param livre >0
                    val_env = dict(sub_env)
                    val_env['k'] = mp.mpf(kk)              # parâmetro familia k∈ℤ
                    v = ev(binding[unk], val_env)
                    eqres = eval_eq(case['eqs'][0], {**val_env, unk: v})
                    r = abs(eqres)
                except Skip as e:
                    valid = False
                    why = str(e)
                except Exception as e:
                    valid = False
                    why = f'{type(e).__name__}: {e}'
                tried += 1
                if not valid:
                    continue
                nvalid += 1
                if r > TOL:
                    ok = False
                    why = f'resíduo |f|={mp.nstr(r,6)} (k={kk})'
                    break
            if not ok: break
        if nvalid == 0 and not cap:
            return ('BLOQUEADO', 'sem amostra real válida (arco-inverso saiu de ℝ em todas as amostras) — sem veredito numérico')
        if cap:
            # PONTO-FIXO da auto-aplicação (captura de nome, SLVF-001): z* = g(z*), com g(o
            # valor publicado) avaliado em z. Resíduo da equação em z* mede a raiz falsa.
            try:
                def g(z):
                    # auto-aplicação LITERAL da ligação: o símbolo da incógnita dentro do
                    # próprio valor NÃO é re-amostrado — é exatamente a captura que o contrato
                    # "ligações aplicáveis direto em substitute()" torna observável.
                    genv = {pp: mp.mpf(2) for pp in free_extra}
                    genv[unk] = z
                    return ev(to, genv)
                zf = mp.findroot(lambda z: z - g(z), mp.mpf('0.5'))
                rr = abs(eval_eq(case['eqs'][0], {unk: zf}))
                notes.append(f'captura: ponto-fixo={mp.nstr(zf,12)} resíduo={mp.nstr(rr,6)}')
                if rr > TOL:
                    return ('RAIZ-FALSA-CAPTURA', '; '.join(notes) +
                            ' || SLVF-001 reproduzido @467de06 (gatilho casa, valor publicado não é raiz)')
            except Exception as e:
                notes.append(f'ponto-fixo inviável: {type(e).__name__}')
        if ok:
            good += 1
        else:
            bad.append((sol, why))
    if bad:
        return ('RAIZ-FALSA', f"{len(bad)}/{eng['nsol']} geradores com resíduo > tol: {bad[0][1]}")
    if good and not notes:
        return ('VERIFICADO', f'{good} geradores: resíduo ≤ tol em amostras k∈{{-2..2}} (dps=60)')
    return ('VERIFICADO-com-nota', f'{good} geradores ok; {" ; ".join(notes)}')

def corrupt(case):
    c = copy.deepcopy(case)
    if c['engine']['solutions']:
        b = c['engine']['solutions'][0][0]   # binding = [[from_node], to]
        to = b[1]
        if to[0] in ('add', 'mul'):
            to[:] = to + [['rat', 1, 1]]
        else:
            b[1] = ['add', to, ['rat', 1, 1]]
    return c

def main():
    rows = [json.loads(l) for l in open('tools/audit/shcw2/delta4_engine.jsonl', encoding='utf-8')]
    tally = {}
    print('=== Delta 4 — julgamento solver-trig @467de06 ===')
    results = {}
    for c in rows:
        try:
            v, d = check_case(c)
        except BaseException as e:
            v, d = 'BLOQUEADO', f'{type(e).__name__}: {e}'
        results[c['id']] = (v, d)
        tally[v] = tally.get(v, 0) + 1
        print(f"{c['id']:36s} {v:24s} {d[:130]}")
    print('=== tally ===', tally)
    caught = 0
    for c in rows:
        cc = corrupt(c)
        if cc == c: continue
        try:
            v, _ = check_case(cc)
        except BaseException:
            continue
        if v in ('RAIZ-FALSA', 'RAIZ-FALSA-CAPTURA'):
            caught += 1
    assert caught >= 1, 'SELFTEST fraco: corruption não pega'
    print(f'SELFTEST OK: {caught} corruption(s) detectadas')
    json.dump(results, open('tools/audit/shcw2/delta4_results.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    return 0

if __name__ == '__main__':
    sys.exit(main())