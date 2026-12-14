#!/usr/bin/env python
# verify_int.py — AUDITORIA-ATALHOS frente INTEGRAIS (worker shc-int) — verificador INDEPENDENTE.
# Lê JSONL do int_probe.exe e julga CADA caso:
#   op=fold     : identidade f ≡ value avaliada numericamente em pontos racionais (symbols → Q).
#   op=integrate: CLOSED ⇒ FTC numerica — quad(f, x0, x1) ≈ F(x1)-F(x0) via mpmath dps=60;
#                 ausencia (unevaluated/divergent/pv) registrada como fato de status.
#   op=definite : status pin + comparacao quadratura quando Closed.
# Ajuste independente de tools/audit/verify_calculus.py (mesmo padrao V-quadratura).
# --selftest exercita claims sabidamente CERTAS e ERRADAS (verificador PRECISA saber falhar).
import json, sys
from fractions import Fraction
import mpmath as mp

mp.mp.dps = 60
TOL = mp.mpf('1e-30')

class DomainError(Exception): pass

SYM_ENV = {"a": Fraction(7, 3), "b": Fraction(5, 2), "c": Fraction(11, 4)}

def _fr(v):
    return mp.mpf(v.numerator) / mp.mpf(v.denominator) if isinstance(v, Fraction) else mp.mpf(v)

def ev(node, env):
    tag = node[0]
    if tag == "rat": return Fraction(node[1], node[2])
    if tag in ("sym", "const"):
        name = node[1]
        if name in env: return env[name]
        raise DomainError("unbound sym " + name)
    def combine(fn_exact, fn_mp, ident):
        vals = [ev(a, env) for a in node[1:]]
        out = ident
        started = False
        for v in vals:
            vf = _fr(v) if isinstance(v, Fraction) else v
            if not started: out = vf; started = True
            else: out = fn_mp(out, vf)
        return out
    if tag == "add": return combine(None, lambda a, b: a + b, None)
    if tag == "mul": return combine(None, lambda a, b: a * b, None)
    if tag == "pow":
        b = _fr(ev(node[1], env)); e = _fr(ev(node[2], env))
        if e == int(e):
            n = int(e)
            if b == 0 and n <= 0: raise DomainError("0^nonpos")
            ib = isinstance(b, mp.mpf)
            if n >= 0: return b ** n if ib else b ** n
            return (mp.mpf(1) / (b ** -n)) if ib else Fraction(1) / (b ** -n)
        if b == 0: raise DomainError("0^frac")
        if b < 0: raise DomainError("neg-base-fractional")
        return b ** e
    def pole_guard(r):
        if abs(r) > mp.mpf('1e40'): raise DomainError("pole")
        return r
    def logf(z):
        if z <= 0: raise DomainError("log-nonpositive")
        return mp.log(z)
    fns = {"sin": mp.sin, "cos": mp.cos, "exp": mp.exp, "sinh": mp.sinh, "cosh": mp.cosh,
           "tanh": mp.tanh, "tan": lambda z: pole_guard(mp.tan(z)), "log": logf,
           "arcsin": lambda z: (_ for _ in ()).throw(DomainError("asin-dom")) if abs(_fr(z)) > 1 else mp.asin(_fr(z)),
           "arccos": lambda z: (_ for _ in ()).throw(DomainError("acos-dom")) if abs(_fr(z)) > 1 else mp.acos(_fr(z)),
           "arctan": mp.atan, "abs": lambda z: abs(_fr(z))}
    if tag == "bigO": raise DomainError("residual O(...) — structural-only")
    if tag in fns:
        return fns[tag](_fr(ev(node[1], env)))
    raise DomainError("node " + tag)

def has_residual(node):
    if not isinstance(node, list): return False
    if node and node[0] == "bigO": return True
    return any(has_residual(a) for a in node[1:] if isinstance(a, list))

# ---------- pares de amostragem p/ FTC indefinida ----------
PAIRS = [(Fraction(1, 5), Fraction(2, 5)), (Fraction(1, 2), Fraction(7, 10)),
         (Fraction(3, 4), Fraction(9, 5)), (Fraction(2), Fraction(3)),
         (Fraction(1, 10), Fraction(1, 4)), (Fraction(-3, 2), Fraction(-1, 3)),
         (Fraction(7, 3), Fraction(4)), (Fraction(-7, 2), Fraction(-2)),
         (Fraction(4), Fraction(9, 2)), (Fraction(9, 2), Fraction(5)), (Fraction(7), Fraction(2)),
         (Fraction(17), Fraction(5)), (Fraction(-17, 5), Fraction(-7, 2))]

def crosses_pole(f_node, x0, x1, n_scan=64):
    """Malha densa: polos/dominio cruzado no intervalo => par nao conclusivo (skip)."""
    env0 = dict(SYM_ENV)
    step = (x1 - x0) / n_scan
    for i in range(n_scan + 1):
        xv = x0 + i * step
        try:
            v = _fr(ev(f_node, {**env0, "x": xv}))
        except (DomainError, ValueError, ZeroDivisionError):
            return True
        if abs(v) > mp.mpf('1e3'):
            return True
    return False

def pair_filter(hint):
    if hint == "positive":
        return [p for p in PAIRS if p[0] > 0 and p[1] > 0]
    if hint == "above-minus1":
        return [p for p in PAIRS if p[0] > -1]
    return PAIRS

def check_ftc_indefinite(f_node, F_node, hint=None):
    env = dict(SYM_ENV)
    res = {"checked": 0, "skipped": 0, "mismatch": [], "pass_pairs": []}
    for x0, x1 in pair_filter(hint):
        if crosses_pole(f_node, x0, x1):
            res["skipped"] += 1
            continue
        try:
            env["x"] = x0
            fa = ev(f_node, env)
            env["x"] = x1
            fb = ev(f_node, env)
            env["x"] = x0
            Fa = ev(F_node, env)
            env["x"] = x1
            Fb = ev(F_node, env)
            quad = mp.quad(lambda t: _fr(ev(f_node, {**env, "x": t})), [_fr(x0), _fr(x1)])
        except (DomainError, ZeroDivisionError, ValueError) as exc:
            res["skipped"] += 1
            continue
        delta = _fr(Fb) - _fr(Fa)
        err = abs(delta - quad) / (1 + abs(quad))
        if err > TOL:
            res["mismatch"].append({"pair": [str(x0), str(x1)], "F_diff": mp.nstr(delta, 12),
                                    "quad": mp.nstr(quad, 12), "relerr": mp.nstr(err, 3)})
            res["checked"] += 1
        else:
            res["pass_pairs"].append([str(x0), str(x1)])
            res["checked"] += 1
    return res

def check_fold_identity(f_node, v_node, hint=None):
    env = dict(SYM_ENV)
    checked = skipped = 0
    mismatches = []
    pts = [Fraction(n, d) for n, d in ((7, 10), (13, 5), (3, 2), (-9, 4), (11, 3), (2, 1), (-1, 2), (5, 1))]
    for xv in pts:
        env["x"] = xv
        try:
            lhs = _fr(ev(f_node, env)); rhs = _fr(ev(v_node, env))
        except DomainError:
            skipped += 1; continue
        checked += 1
        if abs(lhs - rhs) > TOL * (1 + abs(lhs)):
            mismatches.append({"x": str(xv), "lhs": mp.nstr(lhs, 12), "rhs": mp.nstr(rhs, 12)})
    return {"checked": checked, "skipped": skipped, "mismatch": mismatches}

def judge(case):
    expect = case.get("expect", "N")
    op = case["op"]
    eng = case["engine"]
    status = eng.get("status", "")
    value = eng.get("value")
    if has_residual(case.get("f", [])) or (value is not None and has_residual(value)):
        return {"verdict": "STRUCTURAL", "note": "residuo O(...)/simbolo nao avaliado"}
    if op == "fold":
        r = check_fold_identity(case["f"], value)
        if r["mismatch"]:
            return {"verdict": "WRONG", "detail": r}
        return {"verdict": "OK" if r["checked"] else "INCONCLUSIVE", "detail": r}
    if op == "definite":
        a = Fraction(case["range"][0][0], case["range"][0][1])
        b = Fraction(case["range"][1][0], case["range"][1][1])
        env = dict(SYM_ENV); env["x"] = a
        try:
            quad = mp.quad(lambda t: _fr(ev(case["f"], {**env, "x": t})), [_fr(a), _fr(b)])
        except (DomainError, ValueError):
            quad = None
        if status in ("divergent",):
            return {"verdict": "OK-DIVERGENT-DECLARED", "quad_exists": quad is not None}
        if status == "principal-value-only":
            return {"verdict": "PV-DECLARED", "value": mp.nstr(_fr(ev(value, env)), 15) if value else None}
        if status == "closed" and value is not None:
            got = _fr(ev(value, env))
            if quad is None:
                return {"verdict": "INCONCLUSIVE", "note": "quad domain error"}
            if abs(got - quad) > mp.mpf('1e-30') * (1 + abs(quad)):
                return {"verdict": "WRONG", "got": mp.nstr(got, 15), "quad": mp.nstr(quad, 15)}
            return {"verdict": "OK", "got": mp.nstr(got, 15)}
        return {"verdict": "ABSENCE-HONEST", "status": status, "failure": eng.get("failure")}
    # integrate
    if status != "closed":
        if expect == "A":
            return {"verdict": "OK-ABSENT", "status": status, "failure": eng.get("failure")}
        return {"verdict": "ABSENCE-RECORDED", "status": status, "failure": eng.get("failure"),
                "expect": expect}
    if expect == "A":
        env = dict(SYM_ENV); env["x"] = Fraction(7, 3)
        return {"verdict": "SURPRISE-CLOSED", "value": mp.nstr(_fr(ev(value, env)), 15)}
    r = check_ftc_indefinite(case["f"], value, case.get("domain_hint"))
    if r["mismatch"] and not r["pass_pairs"]:
        return {"verdict": "WRONG", "detail": r}
    if r["mismatch"]:
        return {"verdict": "REVIEW-MIXED", "detail": r}
    if r["checked"] == 0:
        return {"verdict": "INCONCLUSIVE", "detail": r}
    return {"verdict": "OK-numeric", "pairs_passed": len(r["pass_pairs"]),
            "ncond": case["engine"].get("ncond"), "conditions": case["engine"].get("conditions")}

def selftest():
    # claim SABIDAMENTE certa: ∫2x dx = x^2 em [1/5,2/5]: quad= (2/5)^2-(1/5)^2 = 3/25
    good = {"id": "ST-good", "op": "integrate", "expect": "C",
            "f": ["mul", ["rat", 2, 1], ["sym", "x"]],
            "engine": {"status": "closed", "value": ["pow", ["sym", "x"], ["rat", 2, 1]], "ncond": 0}}
    # claim SABIDAMENTE errada: ∫2x dx = x^3 (off-by-exponent)
    bad = {"id": "ST-bad", "op": "integrate", "expect": "C",
           "f": ["mul", ["rat", 2, 1], ["sym", "x"]],
           "engine": {"status": "closed", "value": ["pow", ["sym", "x"], ["rat", 3, 1]], "ncond": 0}}
    # fold certo e errado
    fold_good = {"id": "ST-fold-good", "op": "fold", "expect": "C",
                 "f": ["add", ["mul", ["rat", 2, 1], ["sym", "x"]], ["mul", ["rat", 3, 1], ["sym", "x"]]],
                 "engine": {"value": ["mul", ["rat", 5, 1], ["sym", "x"]]}}
    fold_bad = {"id": "ST-fold-bad", "op": "fold", "expect": "C",
                "f": ["add", ["mul", ["rat", 2, 1], ["sym", "x"]], ["mul", ["rat", 3, 1], ["sym", "x"]]],
                "engine": {"value": ["mul", ["rat", 6, 1], ["sym", "x"]]}}
    results = {}
    for c in (good, bad, fold_good, fold_bad):
        results[c["id"]] = judge(c)["verdict"]
    ok = (results["ST-good"] == "OK-numeric" and results["ST-bad"] == "WRONG"
          and results["ST-fold-good"] == "OK" and results["ST-fold-bad"] == "WRONG")
    print(json.dumps({"selftest": results, "selftest_pass": ok}))
    return 0 if ok else 1

def main():
    if "--selftest" in sys.argv:
        return selftest()
    path = sys.argv[1] if len(sys.argv) > 1 else ".szwork/shc-int/int_probe.jsonl"
    tally = {}
    for line in open(path, encoding="utf-8"):
        case = json.loads(line)
        try:
            verdict = judge(case)
        except Exception as exc:  # verifier crash per-case = REVIEW, nunca silencioso
            verdict = {"verdict": "VERIFIER-ERROR", "error": repr(exc)}
        v = verdict["verdict"]
        tally[v] = tally.get(v, 0) + 1
        print(json.dumps({"id": case["id"], "family": case.get("family"),
                          "expect": case.get("expect"), **verdict}))
    print(json.dumps({"tally": tally}), file=sys.stderr)
    return 0

if __name__ == "__main__":
    sys.exit(main())