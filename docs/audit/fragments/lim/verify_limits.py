#!/usr/bin/env python
# verify_limits.py — verificador INDEPENDENTE da area LIMITES (frente shc-lim).
# Lê JSONL do probe_shc_lim.exe e julga CADA caso com aritmética própria (mpmath dps=60,
# sequencia encolhente + extrapolacao Richardson — numeric-evidence rotulado).
# ANTES de julgar o motor: --selftest prova que este verificador SABE falhar
# (claims sabidamente errados -> DEFECT; claims certos -> OK).
import json, sys
import mpmath as mp

mp.mp.dps = 60

class DomainError(Exception): pass

def _fr(v):
    return mp.mpf(v)

# ---------------- avaliador proprio do AST (ser() do probe) ----------------
def ev(node, env):
    tag = node[0]
    if tag == "rat":
        return mp.mpf(node[1]) / mp.mpf(node[2])
    if tag == "ext":
        s = node[1].lower()
        if "-" in s or "neg" in s: return mp.mpf("-inf")
        if "+" in s or "pos" in s: return mp.mpf("inf")
        return {"indeterminate": mp.mpf("nan"), "infinity": mp.mpf("inf")}[s]
    if tag in ("sym", "const"):
        name = node[1]
        if name not in env: raise DomainError("free-symbol:" + name)
        return env[name]
    def combine(fn, ident):
        vals = [ev(a, env) for a in node[1:]]
        out = _fr(ident)
        for v in vals: out = fn(out, v)
        return out
    if tag == "add": return combine(lambda a, b: a + b, 0)
    if tag == "mul": return combine(lambda a, b: a * b, 1)
    if tag == "pow":
        b, e = ev(node[1], env), ev(node[2], env)
        if b == 0 and e <= 0: raise DomainError("0^nonpos")
        if b < 0 and e != int(e): raise DomainError("neg-base-fractional")
        return b ** e
    fns = {"sin": mp.sin, "cos": mp.cos, "exp": mp.exp, "log": mp.log,
           "tan": lambda z: _pole_guard(mp.tan(z)),
           "sinh": mp.sinh, "cosh": mp.cosh, "tanh": mp.tanh,
           "arcsin": mp.asin, "arccos": mp.acos, "arctan": mp.atan,
           "sqrt": lambda z: (_ for _ in ()).throw(DomainError("sqrt-neg")) if z < 0 else mp.sqrt(z)}
    if tag in fns:
        return fns[tag](ev(node[1], env))
    raise DomainError("node " + tag)

def _pole_guard(r):
    if abs(r) > mp.mpf('1e40'): raise DomainError("pole")
    return r

def has_free_symbol(node, bound="x"):
    if node[0] == "sym":
        return node[1] != bound
    if node[0] in ("const", "ext", "rat"):
        return False
    out = False
    for a in node[1:]:
        if isinstance(a, list) and has_free_symbol(a, bound): out = True
    return out

# ---------------- amostragem e extrapolacao ----------------
HS = ["1e-2", "1e-3", "1e-4", "1e-5", "1e-6", "1e-7"]

def _explodes(vals):
    """Polo: magnitude cresce geometricamente (~1/h) conforme h encolhe, terminando >> 1."""
    if len(vals) < 3: return None
    m = [abs(v) for _, v in vals]
    if m[-1] < mp.mpf('1e5'): return None
    if m[-1] <= m[-2] or m[-2] <= m[-3]: return None
    r1, r2 = m[-1] / m[-2], m[-2] / m[-3]
    if r1 >= 8 and r2 >= 8:
        return "+" if vals[-1][1] > 0 else "-"
    return None

def sample_points(point_node, direction):
    tgt = ev(point_node, {}) if point_node[0] == "rat" else None
    pts_above, pts_below = [], []
    for hs in HS:
        h = mp.mpf(hs)
        pts_above.append((h, tgt + h))
        pts_below.append((h, tgt - h))
    return pts_above, pts_below

def numeric_limit(case_f, point_node, direction):
    """Retorna ('finite', valor) | ('inf', +/-inf por lado) | ('divergent',) | ('error', msg)."""
    pts_above, pts_below = sample_points(point_node, direction)
    seqs = {}
    for side, pts in (("above", pts_above), ("below", pts_below)):
        vals = []
        for h, x in pts:
            try:
                vals.append((h, ev(case_f, {"x": x})))
            except DomainError as e:
                return ("domain-error", str(e))
            except (ValueError, ZeroDivisionError) as e:
                return ("domain-error", str(e))
        # checar se os valores explodem (polo) ou convergem
        boom = _explodes(vals)
        if boom is not None:
            seqs[side] = ("inf", boom)
        elif any(abs(v) > mp.mpf('1e30') for _, v in vals[-2:]):
            sign = (vals[-1][1] > 0)
            seqs[side] = ("inf", "+" if sign else "-")
        else:
            # Extrapolação polinomial (nós h/100, h/10, h com razões 10): L = (1000·f1 − 110·f10 + f100)/891.
            f100, f10, f1 = vals[-3][1], vals[-2][1], vals[-1][1]
            est = (mp.mpf(1000) * f1 - mp.mpf(110) * f10 + f100) / mp.mpf(891)
            seqs[side] = ("finite", est, [abs(v - est) / float(h) for h, v in vals])
    if direction == "from-above": return _wrap(seqs.get("above"))
    if direction == "from-below": return _wrap(seqs.get("below"))
    a, b = seqs["above"], seqs["below"]
    if a[0] == "inf" or b[0] == "inf":
        if a == b: return ("inf", a[1])
        return ("divergent",)
    drift = abs(a[1] - b[1])
    scale = max(abs(a[1]), mp.mpf('1'))
    if drift > mp.mpf('1e-6') * scale: return ("divergent",)
    return ("finite", (a[1] + b[1]) / 2, a[2])

def _wrap(s):
    if s is None: return ("domain-error", "no-side")
    if s[0] == "inf": return ("inf", s[1])
    return ("finite", s[1], s[2])

def converged(err_rates):
    # erros/h deve crescer no maximo linearmente; exigir taxa final pequena OU decrescente
    if not err_rates: return False
    tail = err_rates[-3:]
    return all(r < mp.mpf('0.5') for r in tail)

# ---------------- julgamento de UM caso ----------------
def verdict(case):
    fid = case["id"]
    f = case["f"]; pt = case["point"]; eng = case["engine"]
    st, val = eng["status"], eng["value"]
    if has_free_symbol(f) or (val is not None and has_free_symbol(val)):
        return {"id": fid, "verdict": "UNVERIFIABLE-PARAMETRIC",
                "note": "simbolo livre em f/valor; Julgamento estrutural manual"}
    nl = numeric_limit(f, pt, case["direction"])
    if nl[0] == "domain-error":
        return {"id": fid, "verdict": "DOMAIN-NUMERIC", "note": nl[1]}
    if st == "exists":
        try:
            v = ev(val, {})
        except DomainError as e:
            return {"id": fid, "verdict": "VERIFIER-EVAL-ERROR", "note": str(e)}
        if nl[0] == "finite":
            _, est, rates = nl
            if abs(v - est) <= mp.mpf('1e-8'):
                return {"id": fid, "verdict": "OK", "note": "numeric-evidence dps=60; extrapolação bate com claim"}
            # tolerancia maior p/ convergencia lenta (casos 1/log)
            if abs(v - est) <= mp.mpf('1e-2'):
                return {"id": fid, "verdict": "OK-slow", "note": "numeric-evidence; erro pequeno mas taxa nao-linear"}
            return {"id": fid, "verdict": "DEFECT-S1",
                    "note": f"motor={mp.nstr(v,10)} numeric-est={mp.nstr(est,10)}"}
        if nl[0] == "inf":
            want = "+" if nl[1] == "+" else "-"
            got = "+" if v > 0 else "-"
            if mp.isfinite(v):
                return {"id": fid, "verdict": "DEFECT-S1", "note": f"motor Finite vs numeric {want}inf"}
            side_ok = (case["direction"] == "two-sided") or want == got
            return ({"id": fid, "verdict": "OK", "note": "numeric-evidence"} if side_ok else
                    {"id": fid, "verdict": "DEFECT-S1", "note": f"sinal {got} vs numeric {want}"})
        return {"id": fid, "verdict": "DEFECT-S1",
                "note": f"motor Exists vs numeric divergente ({nl[0]}); reverter antes de julgar"}
    if st == "does-not-exist":
        if nl[0] == "divergent" or nl[0] == "inf":
            return {"id": fid, "verdict": "OK", "note": "numeric-evidence: lados discordam/explodem"}
        return {"id": fid, "verdict": "DEFECT-S1",
                "note": f"DNE declarado mas limite finito existe (~{mp.nstr(nl[1],10)})"}
    # unknown
    exp = ""
    if nl[0] == "finite": exp = f"esperado~{mp.nstr(nl[1], 8)}"
    elif nl[0] == "inf": exp = f"esperado {nl[1]}inf"
    return {"id": fid, "verdict": "GAP-absent-honest", "note": "Ausencia honesta; " + exp}

def selftest():
    base = {"op": "limit", "point": ["rat", 0, 1], "direction": "two-sided"}
    sxoverx = ["mul", ["sin", ["sym", "x"]], ["pow", ["sym", "x"], ["rat", -1, 1]]]
    invxm1 = ["pow", ["add", ["sym", "x"], ["mul", ["rat", -1, 1], ["rat", 1, 1]]], ["rat", -1, 1]]
    # 1) claim ERRADO: sin(x)/x@0 = 2 (certo: 1) -> DEVE falhar
    bad = dict(base, id="SELF-wrong-value", f=sxoverx, engine={"status": "exists", "value": ["rat", 2, 1], "failure": "none"})
    assert verdict(bad)["verdict"].startswith("DEFECT"), "selftest FALHOU: valor errado passou!"
    # 2) claim CERTO: sin(x)/x@0 = 1 -> OK
    good = dict(base, id="SELF-right-value", f=sxoverx, engine={"status": "exists", "value": ["rat", 1, 1], "failure": "none"})
    assert verdict(good)["verdict"] in ("OK", "OK-slow"), "selftest FALHOU: valor certo rejeitado!"
    # 3) claim ERRADO de lateral: 1/(x-1)@1+ = -inf (certo: +inf)
    lat = dict(base, id="SELF-wrong-side", f=invxm1, point=["rat", 1, 1], direction="from-above",
               engine={"status": "exists", "value": ["ext", "NegInfinity"], "failure": "none"})
    assert verdict(lat)["verdict"].startswith("DEFECT"), "selftest FALHOU: sinal lateral errado passou!"
    # 4) claim ERRADO DNE: sin(x)/x@0 DNE (existe=1)
    dne = dict(base, id="SELF-false-dne", f=sxoverx, engine={"status": "does-not-exist", "value": None, "failure": "none"})
    assert verdict(dne)["verdict"].startswith("DEFECT"), "selftest FALHOU: DNE falso passou!"
    # 5) ausência honesta -> GAP
    unk = dict(base, id="SELF-gap", f=sxoverx, engine={"status": "unknown", "value": None, "failure": "none"})
    assert verdict(unk)["verdict"].startswith("GAP"), "selftest FALHOU: gap mal classificado!"
    print("SELFTEST OK: verificador detecta valor-errado, sinal-errado, DNE-falso; aprova claims certos; classifica ausencia.")

if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest(); sys.exit(0)
    path = sys.argv[1]
    for line in open(path, encoding="utf-8"):
        line = line.strip()
        if not line: continue
        v = verdict(json.loads(line))
        print(json.dumps(v, ensure_ascii=False))