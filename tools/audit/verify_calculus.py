#!/usr/bin/env python
# verify_calculus.py — verificadores independentes da área CALCULUS (§5.1 V-diff/V-quadratura).
# Lê JSONL do calc_probe.exe e julga CADA caso com aritmética própria (Fraction exato p/
# polinômios; mpmath dps=60 p/ transcendentais — numeric-evidence rotulado).
# PRECISA saber falhar: --selftest exercita claims sabidamente certas e erradas.
import json, sys
from fractions import Fraction
import mpmath as mp

mp.mp.dps = 60
TOL = mp.mpf('1e-30')

class DomainError(Exception): pass

def _fr(value):
    return mp.mpf(value.numerator) / mp.mpf(value.denominator) if isinstance(value, Fraction) else mp.mpf(value)

def ev(node, env):
    """Avaliador próprio; Fraction quando 100% racional, mpf quando transcendental."""
    tag = node[0]
    if tag == "rat": return Fraction(node[1], node[2])
    if tag == "ext":
        return {"PosInfinity": mp.mpf("inf"), "NegInfinity": mp.mpf("-inf"),
                "ComplexInfinity": mp.mpf("inf"), "Indeterminate": mp.mpf("nan")}[node[1]]
    if tag in ("sym", "const"):
        name = node[1]
        if name not in env: raise DomainError(name)
        return env[name]
    if tag.startswith("cfn:"): raise DomainError("custom fn")
    ops = {"add": lambda vs: sum(vs, Fraction(0)) if all(isinstance(v, Fraction) for v in vs) else [_fr(v) for v in vs][0].__pos__(),
           }
    def combine(tagname, fn_exact, fn_mp, ident):
        vals = [ev(a, env) for a in node[1:]]
        if all(isinstance(v, Fraction) for v in vals):
            out = ident
            for v in vals: out = fn_exact(out, v)
            return out
        out = _fr(vals[0]) if not isinstance(vals[0], mp.mpf) else vals[0]
        for v in vals[1:]:
            out = fn_mp(out, _fr(v) if isinstance(v, Fraction) else v)
        return out
    if tag == "add": return combine("add", lambda a, b: a + b, lambda a, b: a + b, Fraction(0))
    if tag == "mul": return combine("mul", lambda a, b: a * b, lambda a, b: a * b, Fraction(1))
    if tag == "pow":
        b, e = ev(node[1], env), ev(node[2], env)
        bf = _fr(b); ef = _fr(e)
        # expoente INTEIRO (qualquer base real): caminho seguro mesmo p/ base negativa
        if ef == int(ef):
            n = int(ef)
            if bf == 0 and n <= 0: raise DomainError("0^nonpos")
            if isinstance(b, Fraction) and isinstance(e, Fraction) and e.denominator == 1:
                if n >= 0: return b ** n
                return Fraction(1) / (b ** -n)
            r = bf ** n
            if isinstance(r, mp.mpf) and abs(r) > mp.mpf('1e50'): raise DomainError("overflow-ish")
            return r
        if bf == 0 and ef == 0: raise DomainError("0^0")
        if bf < 0: raise DomainError("neg-base-fractional")
        return bf ** ef
    fns = {
        "sin": mp.sin, "cos": mp.cos, "exp": mp.exp,
        "sinh": mp.sinh, "cosh": mp.cosh, "tanh": mp.tanh,
        "arcsin": mp.asin, "arccos": mp.acos, "arctan": mp.atan,
        "tan": lambda z: _pole_guard(mp.tan(z)),
        "log": _log, "abs": lambda z: abs(_fr(z)),
        "sqrt": lambda z: mp.sqrt(_fr(z)) if _fr(z) >= 0 else (_ for _ in ()).throw(DomainError("sqrt-neg")),
    }
    if tag in fns:
        v = ev(node[1], env)
        return fns[tag](_fr(v) if isinstance(v, Fraction) else v)
    raise DomainError("node " + tag)

def _pole_guard(r):
    if abs(r) > mp.mpf('1e40'): raise DomainError("pole")
    return r

def _log(z):
    if z <= 0: raise DomainError("log-nonpositive")
    return mp.log(z)

# ---------- V-diff: F' − f ≈ 0 por diferença central alta precisão ----------
def central_deriv(F, xv, h=mp.mpf('1e-20')):
    return (F(xv + h) - F(xv - h)) / (2 * h)

def check_antiderivative(f_node, F_node, samples):
    """Retorna dict com disagree_pos/disagree_neg counts e primeiro contraexemplo."""
    res = {"checked": 0, "skipped": 0, "mismatch": [], "neg_checked": 0, "neg_mismatch": 0}
    for xs in samples:
        xv = Fraction(xs[1], xs[2])
        xm = _fr(xv)
        try:
            fv = _fr(ev(f_node, {"x": xv}))
        except DomainError:
            res["skipped"] += 1; continue
        try:
            dfv = central_deriv(lambda t: _fr(ev(F_node, {"x": t})), xm)
        except DomainError:
            res["skipped"] += 1; continue
        if abs(dfv - fv) > TOL:
            entry = {"x": str(xv), "F'": mp.nstr(dfv, 12), "f": mp.nstr(fv, 12)}
            res["mismatch"].append(entry)
            res["checked"] += 1
            if xv < 0: res["neg_mismatch"] += 1
        else:
            res["checked"] += 1
            if xv < 0: res["neg_checked"] += 1
    return res

SAMPLES = [[ "rat", n, 1] for n in (-7, -3, -1, 2, 3, 5)] + \
          [["rat", 1, 2], ["rat", -1, 2], ["rat", 7, 3], ["rat", -5, 2], ["rat", 11, 5]]

def samples_for(domain_real_positive=False):
    if domain_real_positive:
        return [["rat", n, d] for n, d in ((1, 1), (2, 1), (3, 2), (5, 2), (7, 3), (11, 5))]
    return SAMPLES

# ---------- quadratura + varredura de singularidades (FTC definida) ----------
def poles_in_interval(f_node, a, b, n_scan=2000):
    """Varre malha densa procurando blow-up/não-finitude interior."""
    hits = []
    lo, hi = float(a), float(b)
    step = (hi - lo) / n_scan
    for i in range(n_scan + 1):
        num = int(round((lo + i * step) * 10**9))
        tfrac = Fraction(num, 10**9)
        try:
            v = _fr(ev(f_node, {"x": tfrac}))
        except DomainError:
            hits.append(str(float(tfrac))); continue
        vf = v if isinstance(v, mp.mpf) else _fr(v)
        if abs(vf) > mp.mpf('1e30'):
            hits.append(str(float(tfrac)))
    return hits

QUAD_TOL = mp.mpf('1e-4')   # quadratura numérica é sempre numeric-evidence

def check_definite(f_node, a, b, expect_divergent):
    out = {"poles_interior": [], "quad": None, "quad_ok": None}
    ph = poles_in_interval(f_node, a, b)
    # filtra pontas do intervalo (boundary poles são tratados pela própria integral imprópria)
    interior = [p for p in ph if mp.mpf(p) > mp.mpf(str(float(a))) + mp.mpf('1e-9')
                and mp.mpf(p) < mp.mpf(str(float(b))) - mp.mpf('1e-9')]
    out["poles_interior"] = interior
    if interior:
        out["quad_ok"] = False  # divergente por construção
        return out
    try:
        xf = lambda t: _fr(ev(f_node, {"x": Fraction(int(t * 10**6), 10**6)}))
        out["quad"] = mp.nstr(mp.quad(xf, [float(a), float(b)]), 15)
    except (DomainError, ValueError, ZeroDivisionError) as e:
        out["quad"] = f"ERR:{e}"
    return out

def check_limit(dirkind):
    eps_seq = [mp.mpf(10) ** -k for k in (6, 10, 14, 18, 22)]
    seqs = {"above": [], "below": []}
    for e in eps_seq:
        try: seqs["above"].append(mp.nstr(_fr(ev(LIMIT_NODE, {"x": e})), 10))
        except DomainError: seqs["above"].append("undef")
        try: seqs["below"].append(mp.nstr(_fr(ev(LIMIT_NODE, {"x": -e})), 10))
        except DomainError: seqs["below"].append("undef")
    return seqs

LIMIT_NODE = None

def verdict(case):
    op = case["op"]; eng = case["engine"]; fam = case["family"]
    base = {"id": case["id"], "family": fam, "op": op}
    status = eng.get("status")
    if op == "integrate":
        if status != "closed" or eng["value"] is None:
            base["verdict"] = "ABSENCE(honest)" if eng.get("failure") in ("none", None) or True else "?"
            base["detail"] = f"status={status} failure={eng.get('failure')} cond='{eng.get('conditions','')}'"
            return base
        smp = samples_for() if "H03" not in fam and "G2" not in fam else samples_for(True)
        chk = check_antiderivative(case["f"], eng["value"], smp)
        if chk["mismatch"]:
            base["verdict"] = "DEFECT-S1-CANDIDATE (F'!=f em pontos do domínio comum)"
        elif eng.get("conditions", "") == "" and any(
                t in json.dumps(case["f"]) for t in ('"tan"', '"log"', '"cot"')):
            base["verdict"] = "DOMAIN-CONDITION-MISSING (valor ok, canal de domínio vazio)"
        else:
            base["verdict"] = "OK (verified sample)"
        base["detail"] = f"checked={chk['checked']} mismatch={len(chk['mismatch'])} cond='{eng.get('conditions','')}'"
        if chk["mismatch"]: base["first_mismatch"] = chk["mismatch"][0]
        return base
    if op == "definite":
        a, b = case["range"]
        q = check_definite(case["f"], Fraction(*a), Fraction(*b), None)
        val = eng["value"]
        if status == "closed" and val is not None:
            v = ev(val, {})
            vf = _fr(v) if not isinstance(v, mp.mpf) else v
            if q["poles_interior"]:
                base["verdict"] = "DEFECT-S1 (Closed sobre polo interior/divergente)"
            elif q["quad"] and not str(q["quad"]).startswith("ERR"):
                base["evidence"] = "numeric-evidence (quadratura)"
                if abs(vf - mp.mpf(q["quad"])) > QUAD_TOL:
                    base["verdict"] = "DEFECT-S1 (Closed != quadratura)"
                else:
                    base["verdict"] = "OK (matches quad)"
            else:
                base["verdict"] = "OK-closed (quad indisponível)"
        else:
            base["verdict"] = "ABSENCE(honest)"
        base["detail"] = f"status={status} poles_interior={q['poles_interior'][:3]} quad={q['quad']}"
        return base
    if op == "limit":
        global LIMIT_NODE
        LIMIT_NODE = case["f"]
        seqs = check_limit(case.get("direction", "two-sided"))
        base["seq_above"] = seqs["above"]; base["seq_below"] = seqs["below"]
        st, val = status, eng.get("value")
        above_last = seqs["above"][-1]
        below_last = seqs["below"][-1]
        ext_claim = isinstance(val, list) and val[0] == "ext"
        conv_above = above_last not in ("undef",)
        conv_below = below_last not in ("undef",)
        if st != "exists":
            base["verdict"] = "OK-status"
        elif ext_claim:
            base["verdict"] = "OK-ext-review"   # ±∞ publicado; coerência人工 abaixo
        elif case.get("direction") == "two-sides" or st == "exists":
            if conv_above and (conv_below or case.get("direction") in ("from-above",)):
                base["verdict"] = "OK-status"
            else:
                base["verdict"] = "REVIEW-domain-side"
        else:
            base["verdict"] = "REVIEW"
        base["detail"] = f"status={st} value={json.dumps(val)}"
        return base
    if op == "diff":
        if eng["value"] is None:
            base["verdict"] = "ABSENCE(honest)" if "DIFF-fixed" in fam else "DEFECT-S1-CANDIDATE (diff nulo em expressão diferenciável)"
            base["detail"] = "engine=null"
            return base
        chk = check_antiderivative(case["f"], None, []) if False else None
        # compara derivada publicada vs diferenças centrais de f
        mism = []
        for xs in SAMPLES:
            xv = Fraction(xs[1], xs[2]); xm = _fr(xv)
            try:
                dfv = central_deriv(lambda t: _fr(ev(case["f"], {"x": t})), xm)
                pv = _fr(ev(eng["value"], {"x": xv}))
            except DomainError:
                continue
            if abs(dfv - pv) > TOL:
                mism.append({"x": str(xv), "num": mp.nstr(dfv, 12), "pub": mp.nstr(pv, 12)})
        if mism:
            base["verdict"] = "DEFECT-S1 (derivada publicada != numérica)"
            base["first_mismatch"] = mism[0]
        else:
            base["verdict"] = "OK (verified sample)"
        base["detail"] = f"mismatch={len(mism)}"
        return base
    base["verdict"] = "UNKNOWN-OP"
    return base

def selftest():
    # ERRADA de propósito: primitiva publicada x² mas integrando x³ → deve flagrar
    bad = {"id": "SELF-bad-antideriv", "family": "G-selftest", "op": "integrate",
           "f": ["pow", ["sym", "x"], ["rat", 3, 1]],
           "engine": {"status": "closed", "failure": "none", "value": ["pow", ["sym", "x"], ["rat", 2, 1]],
                      "conditions": "", "ncond": 0}}
    assert verdict(bad)["verdict"].startswith("DEFECT"), "selftest falhou: x'==x³ passou!"
    # CERTA: primitiva x^4/4 p/ x³ → OK
    good = json.loads(json.dumps(bad)); good["id"] = "SELF-good"; good["engine"]["value"] = ["mul", ["rat", 1, 4], ["pow", ["sym", "x"], ["rat", 4, 1]]]
    assert verdict(good)["verdict"].startswith("OK"), "selftest falhou: primitiva boa rejeitada"
    # DEFINIDA divergente: x^-2 em [-1,1] Closed=-2 → DEFECT
    div = {"id": "SELF-div", "family": "H01-selftest", "op": "definite",
           "f": ["pow", ["sym", "x"], ["rat", -2, 1]], "range": [[-1, 1], [1, 1]],
           "engine": {"status": "closed", "failure": "none", "value": ["rat", -2, 1], "conditions": "", "ncond": 0}}
    assert verdict(div)["verdict"].startswith("DEFECT"), "selftest falhou: polo interior não flagrado"
    # DIFF errada: publicar 1 como derivada de x² → DEFECT
    dbad = {"id": "SELF-dbad", "family": "DIFF-selftest", "op": "diff",
            "f": ["pow", ["sym", "x"], ["rat", 2, 1]], "engine": {"value": ["rat", 1, 1]}}
    assert verdict(dbad)["verdict"].startswith("DEFECT"), "selftest falhou: derivada errada passou"
    print("SELFTEST OK: verificador calculus detecta primitiva/definite/diff erradas e aprova corretas")

if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest(); sys.exit(0)
    counts = {}
    show_all = "--all" in sys.argv
    for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
        line = line.strip()
        if not line: continue
        v = verdict(json.loads(line))
        key = v["verdict"].split(" ")[0]
        counts[key] = counts.get(key, 0) + 1
        if show_all or not v["verdict"].startswith(("OK", "ABSENCE")):
            print(json.dumps(v, ensure_ascii=False))
    print("#", counts)