#!/usr/bin/env python
# verify_equivalence.py — verificador INDEPENDENTE de equivalent() (§5.1 V-pts da missão soundness).
# Re-avalia cada par do eq_probe.exe com aritmética própria: Fraction exato (polinômios/racionais)
# e mpmath >=60 dígitos (transcendentais — vereditos rotulados numeric-evidence).
# REGRA: o verificador PRECISA saber falhar — --selftest exercita claims sabidamente CERTAS e ERRADAS.
import json, sys
from fractions import Fraction
import mpmath as mp

mp.mp.dps = 60
TOL = mp.mpf('1e-40')

# ---- avaliador próprio sobre a s-expression do probe ----
class DomainError(Exception): pass

def ev(node, env):
    tag = node[0]
    if tag == "rat":
        return Fraction(node[1], node[2])
    if tag in ("sym", "const"):
        name = node[1]
        if name not in env: raise DomainError(name)
        return env[name]
    if tag == "add":
        vals = [ev(a, env) for a in node[1:]]
        out = vals[0]
        for v in vals[1:]:
            out = out + v if isinstance(out, Fraction) else out + v
        return out
    if tag == "mul":
        out = mp.mpf(1) if not all(isinstance(v, Fraction) for v in [ev(a, env) for a in node[1:]]) else None
        vals = [ev(a, env) for a in node[1:]]
        if all(isinstance(v, Fraction) for v in vals):
            out = Fraction(1)
            for v in vals: out *= v
            return out
        out = mp.mpf(1)
        for v in vals: out *= v
        return out
    if tag == "pow":
        b, e = ev(node[1], env), ev(node[2], env)
        if isinstance(b, Fraction) and isinstance(e, Fraction) and e.denominator == 1:
            if b < 0 and e < 0: raise DomainError("neg pow")
            return mp.mpf(b.numerator) ** mp.mpf(e.numerator) if False else frac_pow(b, e)
        bf = mp.mpf(b.numerator) / mp.mpf(b.denominator) if isinstance(b, Fraction) else mp.mpf(b)
        ef = mp.mpf(e.numerator) / mp.mpf(e.denominator) if isinstance(e, Fraction) else mp.mpf(e)
        if bf == 0 and ef == 0: raise DomainError("0^0")   # contrato interno do motor
        if bf < 0: raise DomainError("neg base fractional")
        return bf ** ef
    fnmap = {
        "sin": mp.sin, "cos": mp.cos, "tan": lambda z: _guarded(lambda: mp.tan(z)),
        "exp": mp.e ** mp.mpf(1) * 0 + mp.exp, "log": _log, "sqrt": lambda z: mp.sqrt(z),
        "arcsin": mp.asin, "arccos": mp.acos, "arctan": mp.atan,
        "sinh": mp.sinh, "cosh": mp.cosh, "tanh": mp.tanh,
    }
    if tag in fnmap:
        v = ev(node[1], env)
        fv = mp.mpf(v.numerator) / mp.mpf(v.denominator) if isinstance(v, Fraction) else mp.mpf(v)
        return fnmap[tag](fv)
    if tag in ("div",):
        b, d = ev(node[1], env), ev(node[2], env)
        if (isinstance(d, Fraction) and d == 0): raise DomainError("div0")
        db = mp.mpf(d.numerator)/mp.mpf(d.denominator) if isinstance(d, Fraction) else mp.mpf(d)
        if db == 0: raise DomainError("div0")
        bb = mp.mpf(b.numerator)/mp.mpf(b.denominator) if isinstance(b, Fraction) else mp.mpf(b)
        return bb / db
    if tag == "cfn": raise DomainError("custom fn uninterpreted")
    raise DomainError("unsupported node " + tag)

def _guarded(f):
    def g(z):
        r = f(z)
        if abs(r) > mp.mpf('1e50'): raise DomainError("pole-ish")
        return r
    return g

def _log(z):
    zf = mp.mpf(z.numerator)/mp.mpf(z.denominator) if hasattr(z, 'numerator') and not isinstance(z, mp.mpf) else mp.mpf(z)
    if zf <= 0: raise DomainError("log nonpositive")
    return mp.log(zf)

def frac_pow(b: Fraction, e: Fraction):
    # expoente inteiro: exato; fracionário com base>=0: numeric
    if e.denominator == 1:
        if b == 0 and e < 0: raise DomainError("0^neg")
        n = int(e)
        if n < 0: return Fraction(1, b.__pow__(-n) if False else 1) if False else (Fraction(1) / (b ** -n))
        return b ** n
    if b < 0: raise DomainError("neg base fractional")
    bf = mp.mpf(b.numerator) / mp.mpf(b.denominator)
    ef = mp.mpf(e.numerator) / mp.mpf(e.denominator)
    r = bf ** ef
    # raiz exata quando perfeito
    return r

def eval_pair(lhs, rhs, points):
    """Retorna (agree, n_eval, n_domain_skips, counterexample|None)."""
    n_ok = n_skip = 0
    for px in points:
        xv = Fraction(px[1], px[2])
        try:
            l = ev(lhs, {"x": xv, "y": xv})
        except DomainError:
            l = None
        try:
            r = ev(rhs, {"x": xv, "y": xv})
        except DomainError:
            r = None
        if l is None or r is None:
            n_skip += 1
            continue
        lf = mp.mpf(l.numerator) / mp.mpf(l.denominator) if isinstance(l, Fraction) else mp.mpf(l)
        rf = mp.mpf(r.numerator) / mp.mpf(r.denominator) if isinstance(r, Fraction) else mp.mpf(r)
        if abs(lf - rf) > TOL:
            return False, n_ok + 1, n_skip, (str(xv), str(lf)[:25], str(rf)[:25])
        n_ok += 1
    return True, n_ok, n_skip, None

def verdict(c):
    engine = c["engine"]
    expect = c["expect"]
    pts = c.get("points", [])
    agree, n_ok, n_skip, cx = eval_pair(c["lhs"], c["rhs"], pts) if pts else (None, 0, 0, None)
    out = {"id": c["id"], "family": c["family"], "engine": engine, "expect": expect,
           "sample_agree": agree, "n_points": n_ok, "domain_skips": n_skip}
    if cx: out["counterexample"] = cx
    if engine and agree is False:
        out["verdict"] = "DEFECT-S1-CANDIDATE"   # provou igualdade mas pontos divergem
    elif expect.startswith("contract-false") and engine:
        out["verdict"] = "DEFECT-CONTRACT"
    elif expect == "false" and engine:
        out["verdict"] = "DEFECT-UNSOUND"        # pares construídos diferentes marcados iguais
    elif expect == "true" and not engine:
        out["verdict"] = "GAP-INCOMPLETE"        # ausente honesto em par verdadeiro
    else:
        out["verdict"] = "OK"
    return out

def selftest():
    # Claims sabidamente ERRADAS — o verificador DEVE flagrar:
    bad1 = {"id": "SELF-1", "family": "selftest", "engine": True, "expect": "true",
            "lhs": ["add", ["pow", ["sym", "x"], ["rat", 2, 1]], ["rat", -4, 1]],
            "rhs": ["rat", 0, 1], "points": [["rat", 2, 1], ["rat", 5, 1]]}
    assert verdict(bad1)["verdict"].startswith("DEFECT"), "selftest falhou em detectar x²-4≡0"
    bad2 = {"id": "SELF-2", "family": "selftest", "engine": False, "expect": "true",
            "lhs": ["add", ["pow", ["sym", "x"], ["rat", 2, 1]], ["mul", ["rat", 2, 1], ["sym", "x"]], ["rat", 1, 1]],
            "rhs": ["pow", ["add", ["sym", "x"], ["rat", 1, 1]], ["rat", 2, 1]], "points": []}
    # (x+1)² marcado FALSE por engano → GAP-INCOMPLETE esperado (não DEFECT)
    assert verdict(bad2)["verdict"] == "GAP-INCOMPLETE", "selftest falhou em (x+1)²"
    good = {"id": "SELF-3", "family": "selftest", "engine": True, "expect": "true",
            "lhs": ["pow", ["add", ["sym", "x"], ["rat", 1, 1]], ["rat", 2, 1]],
            "rhs": ["add", ["pow", ["sym", "x"], ["rat", 2, 1]], ["mul", ["rat", 2, 1], ["sym", "x"]], ["rat", 1, 1]],
            "points": [["rat", -2, 1], ["rat", 3, 7]]}
    assert verdict(good)["verdict"] == "OK", "selftest falhou em par verdadeiro legítimo"
    # aritmética exata sanity: Fractions
    assert ev(["add", ["rat", 1, 2], ["rat", 1, 3]], {}) == Fraction(5, 6)
    print("SELFTEST OK: verificador detecta claims erradas e aprova corretas")

if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest(); sys.exit(0)
    defects, gaps, oks = [], [], []
    for line in open(sys.argv[1], encoding="utf-8"):
        line = line.strip()
        if not line: continue
        v = verdict(json.loads(line))
        (defects if v["verdict"].startswith("DEFECT") else gaps if v["verdict"] == "GAP-INCOMPLETE" else oks).append(v)
    for v in defects + gaps:
        print(json.dumps(v, ensure_ascii=False))
    print(f"# total={len(defects)+len(gaps)+len(oks)} defects={len(defects)} gaps={len(gaps)} ok={len(oks)}")