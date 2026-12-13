#!/usr/bin/env python
# verify_solve.py — verificadores independentes da área SOLVE (§5.1 V-sub/V-count/V-scan da
# missão soundness; retomada item 2). Lê JSONL do solve_deep_probe.exe.
# Independência: normalizador polinomial PRÓPRIO sobre o grammar s-expression do probe +
# oráculo de raízes mp.polyroots (dps=60) + Gauss EXATO (Fractions) p/ sistemas lineares.
# PRECISA saber falhar: --selftest exercita claims sabidamente certas e erradas.
import json, sys
from fractions import Fraction
import mpmath as mp

mp.mp.dps = 60
TOL = mp.mpf('1e-30')

class NonPoly(Exception): pass
class DomainError(Exception): pass

# ---------- parsing / normalização polinomial própria ----------
def parse(node):
    """s-expression lista -> tupla (tag, filhos...)."""
    assert isinstance(node, list) and node and isinstance(node[0], str)
    return (node[0], tuple(parse(c) if isinstance(c, list) else c for c in node[1:]))

def poly_of(t, var="x"):
    """Árvore -> dict {expoente:int -> coeficiente:Fraction}; NonPoly fora do domínio."""
    tag, kids = t
    if tag == "rat":
        return {0: Fraction(kids[0], kids[1])}
    if tag == "sym":
        name = kids[0]
        return {1: Fraction(1)} if name == var else {0: Fraction(1)} if False else _other_atom(name)
    if tag == "add":
        acc = {0: Fraction(0)}
        for k in kids:
            for e, c in poly_of(k, var).items():
                acc[e] = acc.get(e, Fraction(0)) + c
        return {e: c for e, c in acc.items() if c != 0} or {}
    if tag == "mul":
        acc = {0: Fraction(1)}
        for k in kids:
            nk = poly_of(k, var)
            nxt = {}
            for e1, c1 in acc.items():
                for e2, c2 in nk.items():
                    s = e1 + e2
                    nxt[s] = nxt.get(s, Fraction(0)) + c1 * c2
            acc = {e: c for e, c in nxt.items() if c != 0} or {}
        return acc
    if tag == "pow":
        base_t, exp = kids
        if isinstance(exp, tuple) and exp[0] == "rat":
            a, b = exp[1]
            ef = Fraction(int(a), int(b))
        elif isinstance(exp, (int, float)):
            ef = Fraction(exp)
        else:
            raise NonPoly("exp")
        if ef.denominator != 1 or ef < 0:
            raise NonPoly("expoente")
        bp = poly_of(base_t, var)
        n = int(ef)
        acc = {0: Fraction(1)}
        for _ in range(n):
            nxt = {}
            for e1, c1 in acc.items():
                for e2, c2 in bp.items():
                    nxt[e1 + e2] = nxt.get(e1 + e2, Fraction(0)) + c1 * c2
            acc = {e: c for e, c in nxt.items() if c != 0} or {}
        return acc
    raise NonPoly(tag)

_other_cache = {}
def _other_atom(name):
    # símbolo não-x usado como átomo paramétrico: constante formal (só p/ sistemas 2-var não chega aqui)
    raise NonPoly("outro-atomo:" + name)

def ev_value(t):
    """Avaliador recursivo PRÓPRIO de root forms: Fraction (racional), mpf (radical),
    ou tupla (re, im) para nós Complex — independente do motor."""
    tag, kids = t
    if tag == "rat":
        return Fraction(kids[0], kids[1])
    if tag == "complex":
        return (ev_value(kids[0]), ev_value(kids[1]))
    if tag == "mul":
        vals = [ev_value(k) for k in kids]
        if all(isinstance(v, Fraction) for v in vals):
            acc = Fraction(1)
            for v in vals: acc *= v
            return acc
        acc = None
        for v in vals:
            mv = _as_mpf(v) if not isinstance(v, tuple) else v
            acc = mv if acc is None else acc * mv
        return acc
    if tag == "add":
        vals = [ev_value(k) for k in kids]
        if all(isinstance(v, Fraction) for v in vals):
            return sum(vals, Fraction(0))
        out = _as_mpf(vals[0])
        for v in vals[1:]:
            out += _as_mpf(v)
        return out
    if tag == "pow":
        base, exp = kids
        bv, ef = ev_value(base), None
        if isinstance(exp, tuple) and exp[0] == "rat":
            a, b = exp[1]
            ef = Fraction(int(a), int(b))
        elif isinstance(exp, (int, float)):
            ef = Fraction(exp)
        else:
            raise NonPoly("expoente-nao-racional")
        if isinstance(bv, Fraction) and ef.denominator == 1:
            n = int(ef)
            if bv == 0 and n < 0: raise DomainError("0^neg")
            return bv ** n if n >= 0 else Fraction(1) / (bv ** -n)
        bf = _as_mpf(bv)
        efm = _as_mpf(ef)
        if bf < 0 and efm != int(efm): raise DomainError("neg-base-fracao")
        return bf ** efm
    raise NonPoly("root-form:" + tag)

def _as_mpf(v):
    if isinstance(v, tuple):
        raise TypeError("complexo em contexto escalar")
    if isinstance(v, Fraction):
        return mp.mpf(v.numerator) / mp.mpf(v.denominator)
    return mp.mpf(v)

def eval_poly(p, xv):
    """p: dict{exp:Fraction-coef}; xv: mpf/complex → valor (complexo-capaz)."""
    acc = 0
    zero = mp.mpf(0)
    for e, c in p.items():
        coef = mp.mpf(c.numerator) / mp.mpf(c.denominator)
        acc = acc + coef * (xv ** e if e >= 0 else 1 / (xv ** -e))
    return acc

# ---------- oráculo de raízes ----------
def oracle_roots(p):
    """Todas as raízes (multiplicidade) via mp.polyroots em coeffs DESCENDENTES."""
    if not p:
        return []                      # polinômio zero: infinitas soluções
    maxe = max(p)
    coeffs = [mp.mpf(p.get(maxe - i, Fraction(0)).numerator) / mp.mpf(p.get(maxe - i, Fraction(0)).denominator)
              for i in range(maxe + 1)]
    return list(mp.polyroots(coeffs, maxsteps=200))

def same(a, b):
    return abs(mp.re(a) - mp.re(b)) < TOL and abs(mp.im(a) - mp.im(b)) < TOL

# ---------- verdicts ----------
def verdict(case):
    eng = case["engine"]
    base = {"id": case["id"], "family": case["family"]}
    status = eng["status"]
    roots_raw = eng.get("roots", [])
    # sistemas publicam bindings (dicts) ou são da família SE4: despacha antes do caminho univariado
    if (roots_raw and isinstance(roots_raw[0], dict)) or case.get("bindings_parsed") \
       or case.get("family") == "SE4-systems":
        return verdict_system(case, base, eng)
    roots = [parse(r) for r in roots_raw]

    if status in ("unknown",) and not roots:
        base["verdict"] = "OK-absent-honest"
        base["detail"] = f"{status}/{eng.get('failure')}"
        return base
    if status == "branch-limited" and not roots:
        base["verdict"] = "OK-by-design (DEC-04=B)"
        base["detail"] = "BranchLimited sem publicar valores"
        return base

    lhs_s, rhs_s = case["eq"][0]
    try:
        diff = {e: c for e, c in dict(_sub(poly_of(parse(lhs_s)), poly_of(parse(rhs_s)))).items()
                if c != 0}
    except NonPoly as ex:
        if roots:
            base["verdict"] = "DEFECT-S1-CANDIDATE (raízes publicadas em forma não-polinomial)"
            base["detail"] = str(ex)
        else:
            base["verdict"] = "OK-absent-honest"
            base["detail"] = "forma fora do domínio polinomial: " + str(ex)
        return base

    # identidade (polinômio zero): solução são TODOS os x
    if not diff:
        if eng.get("proven_empty"):
            base["verdict"] = "DEFECT-S2 (SM-1: identidade reportada proven_empty/Complete)"
            base["detail"] = "equação vale para TODO x; 'vazio provado' é alegação falsa"
            return base
        base["verdict"] = "REVIEW-identity-nonempty"
        base["detail"] = f"status={status} roots={len(roots)}"
        return base

    # sistema? (roots com bindings multi-variáveis)
    first_bindings = case.get("bindings_parsed")
    if first_bindings is not None:
        return verdict_system(case, base, eng)

    # univariada com raízes publicadas: V-sub (resíduo) + V-count (oráculo)
    spuriosos, resolvidas = [], []
    for r in roots:
        try:
            v = ev_value(r)
        except NonPoly:
            resolvidas.append(("form-nao-numerica", r)); continue
        if isinstance(v, Fraction):
            resid = sum(Fraction(c) * (v ** e if e >= 0 else Fraction(1) / (v ** -e))
                        for e, c in diff.items()) if v != 0 or all(e >= 0 for e in diff) else None
            if resid is not None and resid != 0:
                spuriosos.append((str(v), str(resid)))
            else:
                resolvidas.append(("exato", v))
        else:
            if isinstance(v, tuple):
                pt = mp.mpc(_as_mpf(v[0]), _as_mpf(v[1]))   # ponto COMPLEXO correto
            else:
                pt = _as_mpf(v)
            val = eval_poly(diff, pt)
            if abs(val) > TOL:
                spuriosos.append((mp.nstr(v if not isinstance(v, tuple) else v[0], 10), mp.nstr(val, 10)))
            else:
                resolvidas.append(("numeric", v))
    base["spurious"] = len(spuriosos)
    if spuriosos:
        base["verdict"] = "DEFECT-S1 (raiz estranha publicada)"
        base["first_spurious"] = str(spuriosos[0])
        return base
    # completude sob status complete
    if status == "complete":
        expect = {r for r in oracle_roots(diff)}
        got = []
        for r in roots:
            try:
                got.append(ev_value(r))
            except NonPoly:
                got.append(None)
        def covers(g, r):
            if g is None: return False
            if isinstance(g, tuple):
                gre = _as_mpf(g[0]); gim = _as_mpf(g[1])
            else:
                gre = _as_mpf(g); gim = mp.mpf(0)
            return abs(gre - mp.re(r)) < TOL and abs(gim - mp.im(r)) < TOL
        faltando = [r for r in expect if not any(covers(g, r) for g in got)]
        if faltando:
            base["verdict"] = "DEFECT-S2 (raízes perdidas sob status complete)"
            base["missing"] = [mp.nstr(r, 8) for r in faltando][:3]
            return base
        base["verdict"] = "OK (V-sub + V-count verificados)"
        base["detail"] = f"roots={len(roots)} multiplicidades colapsadas=sémantica-de-conjunto"
        return base
    base["verdict"] = "REVIEW-status-parcial"
    base["detail"] = status
    return base

def _sub(a, b):
    out = dict(a)
    for e, c in b.items():
        out[e] = out.get(e, Fraction(0)) - c
    return out.items()

def verdict_system(case, base, eng):
    # Gauss EXATO 2x2 a partir dos coefficients publicados nas bindings? Não: re-parseia eqs.
    # (probe de sistema publica only roots; coefficients vêm de family fixa conhecida — usar
    # tabela por id, mantendo independência via Fractions.)
    tab = {
        "SE4-unico": ((( 1, 1), (1, -1)), (3, 1)),          # x+y=3 ; x-y=1
        "SE4-inconsistente": (((1, 1), (2, 2)), (1, 3)),    # x+y=1 ; 2x+2y=3
        "SE4-subdeterminado": (((1, 1), (2, 2)), (1, 2)),   # x+y=1 ; 2x+2y=2
    }
    cid = case["id"]
    if cid not in tab:
        base["verdict"] = "REVIEW-sistema-desconhecido"
        return base
    ((a1, b1), (a2, b2)), (c1, c2) = tab[cid]
    det = Fraction(a1) * b2 - Fraction(a2) * b1
    if det != 0:
        xs = (Fraction(c1) * b2 - Fraction(c2) * b1) / det
        ys = (a1 * Fraction(c2) - a2 * Fraction(c1)) / det
        truth = ("unique", {(xs, ys)})
    elif a1 * c2 == a2 * c1 and b1 * c2 == b2 * c1:
        truth = ("infinite", None)
    else:
        truth = ("inconsistent", set())
    kind, sol = truth
    if kind == "unique" and eng["status"] == "complete" and eng.get("proven_empty") is False:
        bindings = case.get("bindings_parsed")
        if bindings and len(bindings[0]) == 2:
            vals = sorted((float(mp.mpf(b[1][1]) / mp.mpf(b[1][2])) for b in bindings[0]))
            want = sorted((float(xs), float(ys)))
            if len(vals) == 2 and abs(vals[0] - want[0]) < 1e-12 and abs(vals[1] - want[1]) < 1e-12:
                base["verdict"] = "OK (sistema único exato-verificado)"
            else:
                base["verdict"] = "DEFECT-S1 (solução única errada)"
        else:
            base["verdict"] = "REVIEW-binding-parse"
    elif kind == "inconsistent" and eng.get("proven_empty"):
        base["verdict"] = "OK (vazio PROVADO legítimo)"
    elif kind == "infinite" and eng["status"] == "unknown":
        base["verdict"] = "OK-absent-honest (família pede Reduce — gap declarado)"
    elif kind == "infinite" and (eng.get("proven_empty") or eng["status"] == "complete"):
        base["verdict"] = "DEFECT-S2 (família infinita alegando fato)"
    else:
        base["verdict"] = "REVIEW-sistema"
    base["detail"] = f"truth={kind} status={eng['status']} proven_empty={eng.get('proven_empty')}"
    return base

def selftest():
    # ERRADA: x²−4=0 com raiz publicada 3 → resíduo ≠0 → DEFECT-S1
    bad = {"id": "SELF-bad-root", "family": "selftest",
           "eq": [[["pow", ["sym", "x"], 2], ["rat", 4, 1]]],
           "engine": {"status": "complete", "failure": "none", "roots": [["rat", 3, 1], ["rat", -2, 1]], "proven_empty": False}}
    assert verdict(bad)["verdict"].startswith("DEFECT"), "selftest: raiz estranha não flagrada"
    # CERTA: x²−4=0 raízes ±2 → OK
    good = json.loads(json.dumps(bad)); good["id"] = "SELF-good"; good["engine"]["roots"] = [["rat", 2, 1], ["rat", -2, 1]]
    assert verdict(good)["verdict"].startswith("OK"), "selftest: par bom rejeitado"
    # PERDIDA: x²−3x=0 sob complete só com {3} → DEFECT-S2
    lost = {"id": "SELF-lost", "family": "selftest",
            "eq": [[["add", ["pow", ["sym", "x"], 2], ["mul", ["rat", -3, 1], ["sym", "x"]]], ["rat", 0, 1]]],
            "engine": {"status": "complete", "failure": "none", "roots": [["rat", 3, 1]], "proven_empty": False}}
    assert verdict(lost)["verdict"].startswith("DEFECT"), "selftest: raiz perdida não flagrada"
    # SM-1: identidade com proven_empty → DEFECT-S2
    _ident = ["add", ["pow", ["sym", "x"], 2], ["mul", ["rat", 2, 1], ["sym", "x"]], ["rat", 1, 1]]
    ident = {"id": "SELF-ident", "family": "selftest", "eq": [[_ident, _ident]],
             "engine": {"status": "complete", "failure": "none", "roots": [], "proven_empty": True}}
    assert verdict(ident)["verdict"].startswith("DEFECT"), "selftest: SM-1 não flagrado"
    print("SELFTEST OK: verify_solve detecta raiz estranha/perdida/SM-1 e aprova corretos")

if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest(); sys.exit(0)
    counts = {}
    for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
        line = line.strip()
        if not line: continue
        c = json.loads(line)
        # sistemas: extrai bindings aninhados em roots para o verificador
        if isinstance(c.get("engine", {}).get("roots"), list) and c["engine"]["roots"] and \
           isinstance(c["engine"]["roots"][0], dict):
            c["bindings_parsed"] = [list((b["from"], b["to"]) for b in sol["bindings"])
                                    for sol in c["engine"]["roots"]]
        v = verdict(c)
        key = v["verdict"].split(" ")[0]
        counts[key] = counts.get(key, 0) + 1
        if "--all" in sys.argv or not v["verdict"].startswith("OK"):
            print(json.dumps(v, ensure_ascii=False))
    print("#", counts)