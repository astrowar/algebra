#!/usr/bin/env python3
"""verify_slv.py — MISSÃO SHC-SLV B4: verificação independente das raízes publicadas.

Cada root s-expression emitido pelo motor é REPARSEADO e reavaliado na equação ORIGINAL
com mpmath dps=60 (tol explícito por classe). Famílias com parâmetro k∈ℤ: k amostrado em
{-3..3}. Símbolos livres (a,b,z,w,...): fixados em valores concretos que satisfazem as
conditions publicadas. Self-test OBRIGATÓRIO primeiro (raiz errada deve FALHAR).
"""
import json
import sys

from mpmath import (mp, mpf, pi as MPI, asin, acos, atan, sin as msin, cos as mcos,
                    tan as mtan, sqrt as msqrt)

mp.dps = 60
TOL = mpf("1e-40")       # resíduo para expressões inteiras (arcsin/arccos/sqrt/rationais)
TOL_TAN = mpf("1e-30")   # tan acumula erro perto de polos — folga declarada

FN = {"arcsin": asin, "arccos": acos, "arctan": atan, "sin": msin, "cos": mcos,
      "tan": mtan, "sqrt": lambda v: msqrt(v)}


def tokenize(s):
    toks, i = [], 0
    while i < len(s):
        ch = s[i]
        if ch in "(),":
            toks.append(ch)
            i += 1
            continue
        j = i
        while j < len(s) and s[j] not in "() ,":
            j += 1
        toks.append(s[i:j])
        i = j
    return toks


class Parser:
    def __init__(self, toks, env):
        self.toks, self.pos, self.env = toks, 0, env

    def peek(self):
        return self.toks[self.pos] if self.pos < len(self.toks) else None

    def eat(self, tok=None):
        t = self.peek()
        if tok is not None and t != tok:
            raise ValueError(f"esperava {tok!r}, veio {t!r}")
        self.pos += 1
        return t

    def atom(self, t):
        if t == "pi":
            return mp.pi
        if "/" in t:
            num, den = t.split("/")
            return mpf(int(num)) / mpf(int(den))
        try:
            return mpf(int(t))
        except ValueError:
            pass
        if t in self.env:
            return self.env[t]
        raise KeyError(f"simbolo sem valor fixado: {t}")

    def expr(self):
        t = self.eat()
        if self.peek() == "(":
            self.eat("(")
            args = []
            while self.peek() != ")":
                args.append(self.expr())
                if self.peek() == ",":
                    self.eat(",")
            self.eat(")")
            return self.apply(t, args)
        return self.atom(t)

    def apply(self, name, args):
        if name == "add":
            tot = mpf(0)
            for a in args:
                tot += a
            return tot
        if name == "mul":
            prod = mpf(1)
            for a in args:
                prod *= a
            return prod
        if name == "pow":
            return power(args[0], args[1])
        if name in FN:
            return FN[name](*args)
        raise KeyError(f"funcao desconhecida: {name}")


def power(base, exp):
    if exp == int(exp):
        return base ** int(exp)
    return mp.power(base, exp)


def eval_root(root_str, env):
    p = Parser(tokenize(root_str), env)
    v = p.expr()
    if p.peek() is not None:
        raise ValueError(f"resto no parser: {p.peek()}")
    return v


def residual_worst(rhs_str, f, env, k_samples=(-3, -2, -1, 0, 1, 2, 3), k_sym="k"):
    """Pior |residuo| sobre a amostra de k (k substituído no env)."""
    worst = mpf(0)
    for kv in k_samples:
        e = dict(env)
        e[k_sym] = mpf(kv)
        val = eval_root(rhs_str, e)
        r = abs(f(val))
        if r > worst:
            worst = r
    return worst


# ---------------- tabela: equação ORIGINAL + fixações (params) [+ tol opcional] ----------
CASES = {
    "SN-01": (lambda x: msin(x) - mpf(1)/2, {}),
    "SN-02": (lambda x: msin(x) - mpf(-3)/mpf(5), {}),
    "SN-03": (lambda x: msin(x) - mpf(1), {}),
    "SN-04": (lambda x: msin(x) - mpf(-1), {}),
    "SN-07": (lambda x: msin(x) - mpf("0.3"), {"z": mpf("0.3")}),
    "SN-08": (lambda x: msin(x) - msqrt(mpf(1)/2), {}),
    "SN-12": (lambda x: msin(x), {}),
    "CN-01": (lambda x: mcos(x) - mpf(1)/2, {}),
    "CN-02": (lambda x: mcos(x) - mpf(-4)/mpf(5), {}),
    "CN-03": (lambda x: mcos(x) - mpf(1), {}),
    "CN-04": (lambda x: mcos(x) - mpf(-1), {}),
    "CN-07": (lambda x: mcos(x) - mpf("0.6"), {"w": mpf("0.6")}),
    "CN-09": (lambda x: mcos(x), {}),
    "TN-01": (lambda x: mtan(x) - mpf(1), {}, TOL_TAN),
    "TN-02": (lambda x: mtan(x) - mpf(-3), {}, TOL_TAN),
    "TN-03": (lambda x: mtan(x), {}, TOL_TAN),
    "TN-04": (lambda x: mtan(x) - mpf(1000), {}, TOL_TAN),
    "TN-05": (lambda x: mtan(x) - msqrt(mpf(1)/2), {}, TOL_TAN),
    "TN-07": (lambda x: mtan(x) - mpf("0.25"), {"z": mpf("0.25")}, TOL_TAN),
    "TN-08": (lambda x: mtan(x) - mpf(-1)/mpf(3), {}, TOL_TAN),
    "AF-01": (lambda x: msin(x * 2) - mpf(1)/2, {}),
    "AF-02": (lambda x: mcos(3 * x + MPI / 6) - mpf(1)/2, {}),
    "AF-05": (lambda x: mcos(2 * x - MPI / 4) - mpf("0.7"), {"z": mpf("0.7")}),
    "AF-06": (lambda x: msin(x + MPI / 3) - mpf(1)/2, {}),
    "DZ-01": (lambda x: msin(mpf("2.5") * x), {"a": mpf("2.5")}),
    "DZ-02": (lambda x: msin(mpf("2.5") * x + mpf("0.4")), {"a": mpf("2.5"), "b": mpf("0.4")}),
    "DZ-03": (lambda x: mcos(mpf("-1.3") * x), {"a": mpf("-1.3")}),
    "KN-01": (lambda x: msin(mpf(3) * x), {"k": mpf(3)}, TOL, "n"),
    "KN-05": (lambda x: msin(x), {}),
    "TR-02": (lambda x: (power(x, 2) - 1) / (x - 1), {}),
    "H1": (lambda x: power(x, 2) + mpf("0.3") - 4, {"z": mpf("0.3")}),
    "H2": (lambda x: mpf(2) * power(x, 2) + mpf(1) * x - mpf(3),
           {"a": mpf(2), "b": mpf(1), "c": mpf(-3)}),
    "H3": (lambda x: mpf("1.7") * power(x, 2) + mpf(2), {"z": mpf("1.7"), "c": mpf(2)}),
    "H4": (lambda x: mpf(2) * power(x, 2) + mpf(1) * x - mpf(3),
           {"a": mpf(2), "b": mpf(1), "c": mpf(-3)}),
}
K_SAMPLES = (-3, -2, -1, 0, 1, 2, 3)


def key_of(cid):
    # SN-01-sin-half -> SN-01 ; H1-solv001-x2z4 -> H1
    parts = cid.split("-")
    if parts[0].startswith(("SN", "CN", "TN", "AF", "DZ", "KN", "SY", "TR")):
        return "-".join(parts[:2])
    return parts[0]


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "cases_467de06.jsonl"
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None

    print("== SELF-TEST anti-verificador-mudo ==")
    st_bad = 0
    tests = [
        ("root_falso_pi+0.1", mp.pi + mpf(1)/10, lambda x: msin(x) - mpf(1)/2),
        ("root_aserrado_quarto_volta", asin(mpf(1)/2) + 2 * mp.pi * mpf(1)/2,
         lambda x: msin(x) - mpf(1)/2),
        ("root_CORTO_controle", asin(mpf(1)/2), lambda x: msin(x) - mpf(1)/2),
    ]
    for label, val, f in tests:
        r = abs(f(val))
        expect_pass = label.startswith("root_CORTO")
        ok = (r <= TOL) == expect_pass
        if not ok:
            st_bad += 1
        print(f"  {label}: residuo={mp.nstr(r, 6)} => "
              f"{'detectado como errado (ok)' if not expect_pass and r > TOL else ('aceito (ok)' if expect_pass and r <= TOL else 'INVASOR')}")
    if st_bad:
        print("SELF-TEST FALHOU — abortando.")
        sys.exit(2)
    print("  self-test OK\n")

    print("== corrida real ==")
    for line in open(path, encoding="utf-8"):
        d = json.loads(line)
        cid = d["id"]
        if only and not cid.startswith(only):
            continue
        spec = CASES.get(key_of(cid))
        roots = d.get("roots", [])
        if spec is None:
            print(f"{cid:38s} SKIP-sem-spec     status={d['status']} nsol={d.get('nsol')}")
            continue
        f, params = spec[0], spec[1]
        tol = spec[2] if len(spec) > 2 else TOL
        k_sym = spec[3] if len(spec) > 3 else "k"
        if not roots:
            print(f"{cid:38s} SEM-ROOTS          status={d['status']} pe={d.get('proven_empty')}")
            continue
        all_ok, worst_all = True, mpf(0)
        for r in roots:
            rhs = r.partition("=")[2]
            try:
                w = residual_worst(rhs, f, params, K_SAMPLES, k_sym)
            except Exception as exc:
                print(f"{cid:38s} ERRO-PARSER       {exc}")
                all_ok = False
                break
            if w > tol:
                all_ok = False
            worst_all = max(worst_all, w)
        print(f"{cid:38s} {'OK' if all_ok else 'RESIDUO-FORA':16s} "
              f"pior={mp.nstr(worst_all, 6)} (tol={mp.nstr(tol, 3)}) status={d['status']}")


if __name__ == "__main__":
    main()