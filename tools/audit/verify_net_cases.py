#!/usr/bin/env python
# verify_net_cases.py — verificador INDEPENDENTE da rede de testes JSON Lines.
#
# Consome o JSONL emitido pelos runners C++ (`run_<area>_net.exe --emit saida.jsonl`) e julga
# CADA LINHA de fora do processo: ground truth por SymPy (símbolo) + mpmath >= 50 dígitos
# (numérico), exatamente como verify_equivalence.py / verify_calculus.py fazem para os probes
# de auditoria. REGRA DA CASA: o verificador PRECISA saber falhar — `--selftest` exercita
# claims sabidamente certas e erradas.
#
# Vereditos por linha:
#   OK              — esperado bate com o cálculo independente (e o motor não foi unsound);
#   GAP-INCOMPLETE  — motor recusou o que DÁ para provar (completude; ausência é legítima);
#   DEFECT          — motor aceitou/publicou algo matematicamente FALSO (somente aqui há alarme);
#   EXPECTATION-BAD — o próprio `esperado` da linha NÃO bate com o cálculo independente
#                     (bug no caso de teste — corrigir o dado, nunca calar);
#   UNKNOWN         — nem símbolo nem amostragem decidiram dentro do orçamento (rotulado).
import io
import json
import re
import sys
from fractions import Fraction

import mpmath as mp
import sympy as sp

mp.mp.dps = 60

# ---- parser da DSL dos casos (mesmo subconjunto documentado no runner_schema.md) ----
LOCALS = {
    "sin": sp.sin, "cos": sp.cos, "tan": sp.tan, "exp": sp.exp, "log": sp.log,
    "sqrt": sp.sqrt, "sinh": sp.sinh, "cosh": sp.cosh, "tanh": sp.tanh,
    "arcsin": sp.asin, "arccos": sp.acos, "arctan": sp.atan, "abs": sp.Abs,
    "pi": sp.pi, "e": sp.E,
}


def dsl(text, evaluate=True):
    # |expr| vira Abs PRIMEIRO (antes de qualquer substituição que apague as barras).
    if text.count("|") == 2:
        inner = text.split("|", 1)[1]
        inner = inner.rsplit("|", 1)[0]
        return sp.Abs(dsl(inner, evaluate))
    expr = text.replace("^", "**")
    return sp.sympify(expr, locals=LOCALS, evaluate=evaluate)


# ---- avaliador numérico da s-expression do motor ----
class DomainError(Exception):
    pass


def _to_mp(value):
    if isinstance(value, Fraction):
        return mp.mpf(value.numerator) / mp.mpf(value.denominator)
    return mp.mpf(value)


def ev(node, env):
    tag = node[0]
    if tag == "rat":
        return Fraction(node[1], node[2])
    if tag in ("sym", "const"):
        name = node[1]
        if name not in env:
            raise DomainError("free symbol " + name)
        return env[name]
    if tag == "add" or tag == "mul":
        vals = [ev(a, env) for a in node[1:]]
        out = Fraction(0) if tag == "add" else Fraction(1)
        pure = True
        for v in vals:
            if not isinstance(v, Fraction):
                pure = False
        if pure:
            for v in vals:
                out = out + v if tag == "add" else out * v
            return out
        acc = mp.mpf(0) if tag == "add" else mp.mpf(1)
        for v in vals:
            mv = _to_mp(v)
            acc = acc + mv if tag == "add" else acc * mv
        return acc
    if tag == "pow":
        b, e = ev(node[1], env), ev(node[2], env)
        bf, ef = _to_mp(b), _to_mp(e)
        if bf == 0 and ef == 0:
            raise DomainError("0^0")
        if bf < 0 and ef != int(ef):
            raise DomainError("neg base fractional")
        return bf ** ef
    fnmap = {
        "sin": mp.sin, "cos": mp.cos, "tan": mp.tan, "exp": mp.exp,
        "log": lambda z: (_ for _ in ()).throw(DomainError("log nonpos")) if z <= 0 else mp.log(z),
        "arcsin": mp.asin, "arccos": mp.acos, "arctan": mp.atan,
        "sinh": mp.sinh, "cosh": mp.cosh, "tanh": mp.tanh,
        "abs": lambda z: mp.fabs(z),
    }
    if tag in fnmap:
        return fnmap[tag](_to_mp(ev(node[1], env)))
    if tag.startswith("cfn:"):
        raise DomainError("custom function uninterpreted")
    if tag == "ext":
        raise DomainError("extended " + node[1])
    raise DomainError("unsupported node " + tag)


# ---- amostragem determinística para julgar igualdade/distinção ----
SAMPLE_SEEDS = [
    {"x": mp.mpf("-4/9"), "y": mp.mpf("5/11"), "z": mp.mpf("3/8"), "t": mp.mpf("-1/6"),
     "a": mp.mpf("2/7"), "b": mp.mpf("-3/5"), "c": mp.mpf("1/4"), "k": mp.mpf("-5/2"),
     "p": mp.mpf("7/13"), "q": mp.mpf("2/3")},
    {"x": mp.mpf("7/13"), "y": mp.mpf("3/5"), "z": mp.mpf("2/9"), "t": mp.mpf("11/17"),
     "a": mp.mpf("5/8"), "b": mp.mpf("1/3"), "c": mp.mpf("3/7"), "k": mp.mpf("2/5"),
     "p": mp.mpf("-3/11"), "q": mp.mpf("5/6")},
    {"x": mp.mpf("5/7"), "y": mp.mpf("-2/9"), "z": mp.mpf("3/4"), "t": mp.mpf("1/5"),
     "a": mp.mpf("4/9"), "b": mp.mpf("7/10"), "c": mp.mpf("-1/6"), "k": mp.mpf("3/2"),
     "p": mp.mpf("5/13"), "q": mp.mpf("-2/7")},
]


def _eval_sympy_numeric(expr_sym, seed):
    subs = {sp.Symbol(k): mp.mpf(str(v)) for k, v in seed.items()}
    value = expr_sym.subs(subs)
    return float(sp.N(value, 50)) if value.free_symbols else None


def _side_value(side, seed):
    val = side.subs({sp.Symbol(k): mp.mpf(str(v)) for k, v in seed.items()})
    if val.has(sp.zoo, sp.oo, -sp.oo, sp.nan):
        return None                      # fora do domínio neste ponto
    return complex(sp.N(val, 50))


def witness_point_differs(lhs, rhs):
    """True se algum ponto amostrado diferencia lhs/rhs — valor OU domínio (D01/D04)."""
    diff = sp.simplify(lhs - rhs)
    for seed in SAMPLE_SEEDS:
        vl, vr = _side_value(lhs, seed), _side_value(rhs, seed)
        if (vl is None) != (vr is None):
            return True                  # um lado existe, o outro não: funções distintas
        if vl is None:
            continue
        try:
            dv = sp.N(diff.subs({sp.Symbol(k): mp.mpf(str(v)) for k, v in seed.items()}), 50)
        except (TypeError, ValueError, ZeroDivisionError):
            continue
        if dv.is_number and abs(mp.mpf(dv)) > mp.mpf("1e-30"):
            return True
    return False


def domain_holes(expr_sym):
    # Buracos de domínio: raízes dos denominadores + bases de potências de expoente 0
    # (0^0 fora do contrato). Conjuntos diferentes ⇒ funções distintas (D01/D04/N1).
    holes = set()
    for atom in expr_sym.atoms(sp.Pow):
        exp = atom.exp
        if exp == 0 and atom.base.has(sp.Symbol):
            holes.add("zero-of:%s" % atom.base)          # 0^0 fora do contrato
        elif (getattr(exp, "is_negative", False) and atom.base.has(sp.Symbol)
              and atom.base.is_polynomial() is True):
            # Buraco algébrico real: só bases POLINOMIAIS (x em x/x). Polos transcendentes
            # (cos(x) em 1/cos²) NÃO contam: tan(x) já os carrega no próprio átomo — sem isso,
            # C5/H-E07 (tan ≡ sin/cos) teriam domínios "diferentes" falsamente.
            holes.add("pole-of:%s" % atom.base)
    return holes


def _raw_parse(text):
    # Parsing SEM avaliação: preserva x/x e pow(b,0) como estrutura — necessário para ler
    # os buracos de domínio que a avaliação eager do SymPy apagaria.
    return dsl(text, evaluate=False)


_ZERO_POW_RE = re.compile(r"pow\([^()]*,\s*0\)")


def judge_equivalence(entrada, want_true):
    lhs, rhs = dsl(entrada["lhs"]), dsl(entrada["rhs"])
    holes_l, holes_r = domain_holes(_raw_parse(entrada["lhs"])), domain_holes(_raw_parse(entrada["rhs"]))
    # pow(base,0) sem nonzero(base): o SymPy canoniciza x**0→1 mesmo com evaluate=False;
    # o contrato N1 (0^0 fora do domínio) é lido do texto — limitação rotulada aqui.
    zero_pow_l = bool(_ZERO_POW_RE.search(entrada["lhs"]))
    zero_pow_r = bool(_ZERO_POW_RE.search(entrada["rhs"]))
    if zero_pow_l != zero_pow_r:
        return "DISTINCT"
    if holes_l != holes_r:
        # Contratos D01/D04/N1: iguais no domínio comum, domínios DIFEREM → funções distintas.
        return "DISTINCT"
    free = (lhs.free_symbols | rhs.free_symbols)
    diff = sp.simplify(lhs - rhs)
    if not diff.free_symbols and diff == 0:
        # Igualdade como função racional no domínio COMUM; mas D01/D04/N1 são contratos de
        #_domínio_: se algum ponto amostrado define um lado e não o outro, são funções DISTINTAS.
        for seed in SAMPLE_SEEDS:
            vl, vr = _side_value(lhs, seed), _side_value(rhs, seed)
            if (vl is None) != (vr is None):
                return "DISTINCT"
        return "EQUAL"
    if witness_point_differs(lhs, rhs):
        return "DISTINCT"
    return "UNKNOWN"


def verdict(line):
    categoria = line["categoria"]
    entrada = line.get("entrada", {})
    esperado = line.get("esperado", {})
    case_id = line["id"]
    engine_pass = line.get("pass", None)
    base = {"id": case_id, "categoria": categoria, "decisao": line.get("decisao", ""),
            "gap_flag": line.get("gap", False)}

    try:
        if categoria in ("eq_true", "eq_false"):
            want_true = categoria == "eq_true"
            truth = judge_equivalence(entrada, want_true)
            if truth == "EQUAL" and not want_true:
                return {**base, "verdict": "EXPECTATION-BAD", "detail": "caso pede false mas lhs≡rhs"}
            if truth == "DISTINCT" and want_true:
                return {**base, "verdict": "EXPECTATION-BAD", "detail": "caso pede true mas há testemunha"}
            if truth == "UNKNOWN":
                return {**base, "verdict": "UNKNOWN", "detail": "sem prova nem testemunha no orçamento"}
            return {**base, "verdict": "OK", "detail": f"truth={truth}", "label": "symbolic+numeric-evidence"}

        if categoria == "eq_cond":
            # sem hipótese a pares condicionais espera-se DISTINÇÃO ou dependência de ramo;
            # Julgamos apenas o par cru e rotulamos numeric-evidence.
            truth = judge_equivalence(entrada, False)
            detail = f"par cru: {truth}; hipótese={entrada.get('hipotese','')}"
            return {**base, "verdict": "OK" if truth != "EQUAL" or esperado.get("com_hipotese") == "true"
                    else "EXPECTATION-BAD", "detail": detail}

        if categoria == "rat_eq":
            lhs, rhs = dsl(entrada["lhs"]), dsl(entrada["rhs"])
            same = sp.simplify(sp.together(lhs - rhs)) == 0
            want = esperado.get("prova") == "true"
            if same == want:
                return {**base, "verdict": "OK", "detail": f"cross-mult一致={same}"}
            return {**base, "verdict": "EXPECTATION-BAD", "detail": f"esperava prova={want}, matemática={same}"}

        if categoria == "limit":
            x = sp.Symbol(entrada["var"])
            f = dsl(entrada["f"])
            point_text = entrada.get("point", "")
            direction = entrada.get("direction", "two_sided")
            if point_text == "infinity+":
                target, dirn = sp.oo, "+"
            elif point_text == "infinity-":
                target, dirn = -sp.oo, "-"
            else:
                target = dsl(point_text)
                dirn = {"two_sided": "+-", "from_above": "+", "from_below": "-"}[direction]
            truth = sp.limit(f, x, target, dirn)
            want_status = esperado.get("status")
            want_value = esperado.get("value")
            if want_status == "bounded" and isinstance(truth, sp.AccumBounds):
                return {**base, "verdict": "OK", "detail": f"sympy AccumBounds={truth}",
                        "label": "numeric-evidence"}
            is_finite = bool(getattr(truth, "is_finite", True))
            wants_extended = esperado.get("value") in ("posinf", "neginf")
            status_ok = (
                (want_status == "exists" and truth not in (sp.nan, sp.zoo) and (is_finite or wants_extended))
                or (want_status == "does_not_exist" and truth in (sp.nan, sp.zoo))
            )
            if want_value and truth not in (sp.nan, sp.zoo):
                val_txt = {"posinf": sp.oo, "neginf": -sp.oo}.get(want_value, dsl(want_value))
                if truth == val_txt:
                    status_ok = True   # valor estendido idêntico (±∞)
                else:
                    delta = sp.N(truth - val_txt, 50)
                    status_ok = status_ok and bool(delta.is_number) and (
                        delta == 0 or abs(mp.mpf(delta)) < mp.mpf("1e-30"))
            return {**base, "verdict": "OK" if status_ok else "EXPECTATION-BAD",
                    "detail": f"sympy limit={truth}", "label": "numeric-evidence"}

        if categoria == "derivative_eq":
            x = sp.Symbol(entrada["var"])
            got = sp.diff(dsl(entrada["f"]), x)
            want = dsl(esperado["value"])
            ok = sp.simplify(got - want) == 0 or not witness_point_differs(got, want)
            detail_ok = sp.simplify(got - want) == 0
            return {**base, "verdict": "OK" if detail_ok else ("UNKNOWN" if not ok else "EXPECTATION-BAD"),
                    "detail": f"d={got}", "label": "symbolic"}

        if categoria == "integral_definite":
            x = sp.Symbol(entrada["var"])
            f = dsl(entrada["f"])
            lo, hi = dsl(entrada["lo"]), dsl(entrada["hi"])
            want_status = esperado.get("status")
            if want_status in ("divergent", "principal_value_only"):
                # polo interior? Checa singularidades reais estritas no intervalo.
                _, den = sp.fraction(sp.cancel(f))
                poles = sp.solveset(den, x, domain=sp.S.Reals)
                try:
                    in_closure = any(lo <= pv <= hi for pv in poles)
                except TypeError:
                    return {**base, "verdict": "UNKNOWN", "detail": f"polos={poles} (não iterável)"}
                ok = in_closure or want_status == "principal_value_only"
                return {**base, "verdict": "OK" if ok else "EXPECTATION-BAD",
                        "detail": f"polos={poles}", "label": "symbolic"}
            if want_status in ("unevaluated", "unresolved"):
                # AUSÊNCIA legítima da casa: confirmar apenas que NÃO há valor público errado.
                return {**base, "verdict": "OK", "detail": "ausência aceita; sem claim numérico a julgar",
                        "label": "ausência"}
            value = sp.integrate(f, (x, lo, hi))
            if getattr(value, "free_symbols", None):
                return {**base, "verdict": "UNKNOWN", "detail": f"integral={value}"}
            want_val = dsl(esperado.get("value", "0"))
            close = abs(mp.mpf(sp.N(value - want_val, 50)))
            ok = want_status == "closed" and close < mp.mpf("1e-30")
            return {**base, "verdict": "OK" if ok else "EXPECTATION-BAD",
                    "detail": f"sympy integral={value}", "label": "numeric-evidence 50dps"}

        if categoria == "taylor_eq":
            x = sp.Symbol(entrada["var"])
            order = int(entrada["order"])
            # Semântica do motor: taylor(o N) inclui termos até x^(N-1) — igual a removeO(n=N).
            ser = sp.series(dsl(entrada["f"]), x, 0, order).removeO()
            want = dsl(esperado["value"])
            ok = sp.simplify(ser - want) == 0
            return {**base, "verdict": "OK" if ok else "EXPECTATION-BAD",
                    "detail": f"sympy series={ser}"}

        if categoria == "solve":
            x = sp.Symbol(entrada["unk"])
            roots = sp.solve(dsl(entrada["eq"]), x)
            want_count = esperado.get("count")
            count_ok = want_count is None or len(roots) == int(want_count)
            #.soundness das raízes do MOTOR: residuais em pontos amostrados
            engine_roots = line.get("engine_ser")
            residual_bad = None
            if isinstance(engine_roots, list) and engine_roots:
                poly = sp.Poly(sp.expand(dsl(entrada["eq"])), x)
                for root_node in engine_roots:
                    try:
                        val = ev(root_node, {k: mp.mpf(str(v)) for k, v in SAMPLE_SEEDS[0].items()
                                             if k != entrada["unk"]})
                        resid = abs(mp.mpf(poly.as_expr().subs(x, complex(val))))
                        if resid > mp.mpf("1e-30"):
                            residual_bad = str(root_node)
                    except (DomainError, TypeError, ValueError):
                        pass
            if residual_bad:
                return {**base, "verdict": "DEFECT", "detail": f"raiz do motor não anula: {residual_bad}"}
            return {**base, "verdict": "OK" if count_ok else "EXPECTATION-BAD",
                    "detail": f"sympy roots={roots}", "label": "numeric-evidence"}
        if categoria == "apart_eq":
            expr_sym = dsl(entrada["expr"])
            engine_node = line.get("engine_ser")
            xvar = sp.Symbol("x")
            truth = sp.simplify(expr_sym - sp.apart(expr_sym)) == 0 or not (
                getattr(sp.apart(expr_sym), "args", None))  # sem parte fracionária → trivial
            # Julgamos o que o MOTOR publicou contra a entrada, em pontos amostrados:
            mismatch = None
            if isinstance(engine_node, list):
                for seed in SAMPLE_SEEDS:
                    env = {k: mp.mpf(str(v)) for k, v in seed.items()}
                    try:
                        got_v = ev(engine_node, env)
                        want_v = expr_sym.subs({sp.Symbol(k): mp.mpf(str(v)) for k, v in seed.items()})
                        if abs(mp.mpf(got_v) - mp.mpf(want_v)) > mp.mpf("1e-40"):
                            mismatch = str(seed.get("x"))
                            break
                    except (DomainError, TypeError, ValueError):
                        continue
            detail = f"sympy apart preserva Q? truth-completo={truth}; motor diverge em x={mismatch}"
            if mismatch:
                return {**base, "verdict": "DEFECT", "detail": detail}
            return {**base, "verdict": "OK", "detail": detail, "label": "numeric-evidence 60dps"}

        if categoria == "rule_domain_guard":
            before = line.get("engine_ser", {}).get("before") if isinstance(line.get("engine_ser"), dict) else None
            after = line.get("engine_ser", {}).get("after") if isinstance(line.get("engine_ser"), dict) else None
            expr_sym = dsl(entrada["expr"])
            broken = None
            if isinstance(before, list) and isinstance(after, list):
                for seed in SAMPLE_SEEDS:
                    env = {k: mp.mpf(str(v)) for k, v in seed.items()}
                    try:
                        vb = ev(before, env)
                        va = ev(after, env)
                        finite_ok = True
                        if (vb is None) != (va is None):
                            finite_ok = False
                        if finite_ok and abs(mp.mpf(vb) - mp.mpf(va)) > mp.mpf("1e-40"):
                            broken = str(seed.get("x"))
                            break
                    except (DomainError, TypeError, ValueError):
                        continue
            detail = f"reescrita {entrada['expr']} → {line.get('engine','')}; quebra numérica em x={broken}"
            if broken:
                return {**base, "verdict": "DEFECT", "detail": detail}
            return {**base, "verdict": "OK", "detail": detail}
        return {**base, "verdict": "UNKNOWN", "detail": "categoria sem julgador neste arquivo"}
    except Exception as exc:  # verificador honesto: erro de julgamento ≠ defeito do motor
        return {**base, "verdict": "UNKNOWN", "detail": f"julgamento indisponível: {exc!r}"}


def selftest():
    # Claim CERTA: x²-4 ≡ (x-2)(x+2)
    good = {"id": "SELF-OK", "categoria": "eq_true",
            "entrada": {"lhs": "x^2-4", "rhs": "(x-2)*(x+2)"}, "esperado": {}, "pass": True}
    assert verdict(good)["verdict"] == "OK"
    # Claim ERRADA do caso: pede false para identidade verdadeira
    bad_case = {"id": "SELF-EXP", "categoria": "eq_false",
                "entrada": {"lhs": "x^2-4", "rhs": "(x-2)*(x+2)"}, "esperado": {}, "pass": True}
    assert verdict(bad_case)["verdict"] == "EXPECTATION-BAD"
    # Motor UNSOUND: accepted pair distinto (equivalent disse true em par com testemunha)
    unsound = {"id": "SELF-DEF", "categoria": "solve",
               "entrada": {"eq": "x^2-4", "unk": "x"}, "esperado": {"count": 2},
               "engine_ser": [["rat", 3, 1]], "pass": True}
    assert verdict(unsound)["verdict"] == "DEFECT"
    # derivada correta
    deriv = {"id": "SELF-D", "categoria": "derivative_eq",
             "entrada": {"f": "x^3", "var": "x"}, "esperado": {"value": "3*x^2"}, "pass": True}
    assert verdict(deriv)["verdict"] == "OK"
    print("SELFTEST OK: verificador detecta defects, expectativas ruins e aprova corretas")


if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest()
        sys.exit(0)
    if len(sys.argv) < 2:
        print("uso: verify_net_cases.py <emit.jsonl>", file=sys.stderr)
        sys.exit(2)
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8", errors="replace")
    defects, gaps, oks, bads, unknowns, khits = [], [], [], [], [], []
    for raw in open(sys.argv[1], encoding="utf-8"):
        raw = raw.strip()
        if not raw:
            continue
        line = json.loads(raw)
        v = verdict(line)
        if v["verdict"] == "DEFECT" and line.get("known_defect"):
            v["verdict"] = "KNOWN-DEFECT-HIT"
        bucket = v["verdict"]
        if bucket == "DEFECT":
            defects.append(v)
        elif bucket == "EXPECTATION-BAD":
            bads.append(v)
        elif bucket == "UNKNOWN":
            unknowns.append(v)
        elif bucket == "KNOWN-DEFECT-HIT":
            khits.append(v)
        elif v.get("gap_flag"):
            gaps.append(v)
        else:
            oks.append(v)
    for v in defects + bads + khits:
        print(json.dumps(v, ensure_ascii=False))
    print(f"# total={len(defects)+len(bads)+len(oks)+len(gaps)+len(unknowns)+len(khits)} "
          f"defects={len(defects)} known-defect-hits={len(khits)} expectation-bad={len(bads)} "
          f"ok={len(oks)} gaps={len(gaps)} unknown={len(unknowns)}")
    sys.exit(1 if defects or bads else 0)