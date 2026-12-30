#!/usr/bin/env python3
"""Host-only semantic path fuzzer for SymMath's smu_adapter. Python 3.10+, stdlib."""
from __future__ import annotations

import argparse
import ast
import cmath
import csv
import itertools as it
import math
import os
import random
import re
import shlex
import subprocess
import sys
from collections import Counter
from dataclasses import dataclass
from fractions import Fraction as Q
from pathlib import Path

# Deliberately independent of the CAS. Never eval/exec input or output.
OPS = ("simplify", "full_simplify", "expand", "factor", "together", "refine")
ATOL, RTOL = 1.1e-6, 1e-10  # two displayed components, six decimal places each
FUN = {"sqrt": cmath.sqrt, "ln": cmath.log, "log": cmath.log, "exp": cmath.exp,
       "sin": cmath.sin, "cos": cmath.cos, "abs": abs}
CONST = {"I": 1j, "pi": math.pi, "e": math.e}
BAD = {"VALUE", "ROOT_SET", "CRASH", "TIMEOUT"}
FIELDS = ("case", "family", "route", "status", "input", "point", "expected",
          "actual", "command", "rc", "output")


class Outside(Exception):
    """The independent oracle does not cover this form or its conditioning."""


class Pole(Exception):
    """A proved domain exclusion in the original expression."""


def tree(text):
    if not text or len(text) > 320 or not re.fullmatch(r"[a-zA-Z0-9_+*/.,()^ \-]+", text):
        raise Outside("use explicit arithmetic, ^, and one expression only")
    try:
        t = ast.parse(text.replace("^", "**"), mode="eval").body
    except (SyntaxError, RecursionError) as err:
        raise Outside("outside the input grammar") from err
    if sum(1 for _ in ast.walk(t)) > 140:
        raise Outside("AST budget")
    return t


def source(t):
    return ast.unparse(t).replace("**", "^").replace(" ", "")


def variables(t):
    calls = {n.func for n in ast.walk(t) if isinstance(n, ast.Call)}
    return sorted({n.id for n in ast.walk(t) if isinstance(n, ast.Name)
                   and n not in calls and n.id not in CONST})


def power(x, p, mode):
    if abs(p) > 32 or (isinstance(x, Q) and max(x.numerator.bit_length(),
                                               x.denominator.bit_length()) > 512):
        raise Outside("power budget")
    if not x:
        if not isinstance(p, Q) or not p:
            raise Outside("zero power convention or uncertain zero")
        if p < 0:
            if not isinstance(x,Q): raise Outside("uncertain zero")
            raise Pole
        return Q(0)
    if isinstance(p, Q) and p.denominator == 1:
        return x ** int(p)
    if isinstance(p, Q) and not complex(x).imag and complex(x).real < 0 and p.denominator % 2:
        if mode == "real":
            return (-1 if p.numerator % 2 else 1) * abs(x) ** float(p)
    # Principal argument on the negative real axis is +pi, not -pi from signed zero.
    base = complex(x)
    if base.imag == 0.0: base = complex(base.real, 0.0)
    return base ** complex(p)


def reference(t, env, mode="principal"):
    def rec(n):
        if isinstance(n, ast.Constant) and type(n.value) in (int, float):
            if abs(n.value) > 10**7:
                raise Outside("literal budget")
            return Q(str(n.value))
        if isinstance(n, ast.Name):
            if n.id in CONST:
                return CONST[n.id]
            if n.id not in env:
                raise Outside("unbound symbol " + n.id)
            return Q(env[n.id])
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, (ast.UAdd, ast.USub)):
            v = rec(n.operand)
            return -v if isinstance(n.op, ast.USub) else v
        if isinstance(n, ast.BinOp):
            a, b = rec(n.left), rec(n.right)
            if isinstance(n.op, ast.Add): return a + b
            if isinstance(n.op, ast.Sub): return a - b
            if isinstance(n.op, ast.Mult): return a * b
            if isinstance(n.op, ast.Div):
                if not b and isinstance(b, Q): raise Pole
                if abs(b) < 1e-8: raise Outside("near pole")
                return a / b
            if isinstance(n.op, ast.Pow): return power(a, b, mode)
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and not n.keywords:
            name = n.func.id
            args = [rec(a) for a in n.args]
            if name in ("add", "mul") and args:
                return sum(args) if name == "add" else math.prod(args)
            if name == "pow" and len(args) == 2: return power(*args, mode)
            if name in FUN and len(args) == 1:
                a = args[0]
                if name in ("log", "ln") and not a and isinstance(a, Q): raise Pole
                if name in ("log", "ln", "sqrt") and complex(a).imag == 0:
                    a = complex(complex(a).real, 0.0)
                return FUN[name](a)
        raise Outside("unsupported AST: use + - * / ^, ln/log, sin, cos, exp, sqrt, abs")
    v = rec(t)
    if not math.isfinite(abs(v)) or abs(v) > 1e8:
        raise Outside("magnitude budget")
    return v


def oracle(expr, point):
    t = tree(expr)
    try:
        main = reference(t, point)
    except Pole:
        return None, None
    try:
        alt = reference(t, point, "real")
    except (Outside, Pole, ArithmeticError, ValueError):
        alt = main
    return main, alt


def close(a, b):
    return abs(a-b) <= ATOL + RTOL * max(abs(a), abs(b))


def show(v):
    if v is None: return "undefined"
    if isinstance(v, Q): return str(v)
    return "%.11g%+.11gi" % (complex(v).real, complex(v).imag)


def decode(raw):
    # The host renders e.g. ~0.500000+~-0.866025I, add(1/2,I), 0-2I.
    text = re.sub(r"(?<=[0-9)])I\b", "*I", raw.replace("~", "").strip())
    return reference(tree(text), {})


@dataclass
class Answer:
    command: str
    rc: object
    out: str
    status: str
    raw: str = ""
    value: object = None


def read_answer(cmd, rc, out):
    if rc == "timeout": return Answer(cmd, rc, out, "TIMEOUT")
    if rc not in (0, 1): return Answer(cmd, rc, out, "CRASH" if rc != 2 else "HARNESS")
    if re.search(r"(?i)AddressSanitizer:|UndefinedBehaviorSanitizer:|runtime error:",out):
        return Answer(cmd,rc,out,"SANITIZER")
    if re.search(r"(?im)^erro\[|^error\[", out):
        if re.search(r"(?i)nesting too deep|profundidade|line too long|buffer overflow",out):
            return Answer(cmd,rc,out,"LIMIT")
        return Answer(cmd, rc, out, "ERROR")
    if re.search(r"(?im)^(recusado|refused|ausente|absent|parcial|partial)\b", out):
        return Answer(cmd, rc, out, "REFUSED")
    lines = re.findall(r"(?m)^\[(?:exato|aproximado|exact|approximate|estado-desconhecido|unknown|desconhecido|unknown-status)\]\s*(?:<[^>]+>\s*)?([^\n]*)", out)
    if not rc and not lines and re.search(r"(?m)^\[[^\]]+\] +<(?:unknown|complete|generic|branch-limited)>",out):
        lines=[out.splitlines()[-1].strip()]
    if rc or not lines: return Answer(cmd, rc, out, "UNREADABLE")
    return Answer(cmd, rc, out, "OK", lines[-1].strip())


def parse_answer(ans):
    if ans.status != "OK": return ans
    try:
        ans.value = decode(ans.raw)
    except (ArithmeticError, ValueError, Outside, Pole, RecursionError):
        ans.status = "UNREADABLE"
    return ans


class Host:
    def __init__(self, exe, timeout):
        self.exe, self.timeout, self.calls = exe, timeout, 0
        self.cache = {}

    def run(self, cmd, fresh=False):
        cmd = "format canonical; " + cmd
        if not fresh and cmd in self.cache: return self.cache[cmd]
        if len(cmd.encode()) >= 510: return Answer(cmd, "-", "", "BUDGET")
        self.calls += 1
        try:
            p = subprocess.run([self.exe, "-c", cmd], timeout=self.timeout, shell=False,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               encoding="utf-8", errors="replace")
            rc, out = p.returncode, p.stdout.strip()
        except subprocess.TimeoutExpired as ex:
            rc, out = "timeout", (ex.output or b"").decode(errors="replace")
        if len(self.cache) >= 12000: self.cache.clear()
        self.cache[cmd] = read_answer(cmd, rc, out)
        return self.cache[cmd]


def bind(expr, env):
    for name, val in sorted(env.items()):
        if re.search(r"\b"+name+r"\b", expr):
            expr = f"substitute({expr},{name},{val})"
    return expr


def paths(ops, depth):
    for d in range(depth+1):
        yield from it.product(ops, repeat=d)


def wrap(expr, seq):
    for op in seq:
        expr = f"{op}({expr})"
    return expr


def scalar(host, expr, point, seq, order="after", verb="numv"):
    arg = bind(wrap(expr, seq), point) if order == "after" else wrap(bind(expr, point), seq)
    return parse_answer(host.run(f"{verb}({arg})"))


def judge(ans, target, other):
    if ans.status != "OK":
        if ans.status == "REFUSED":
            return "POLE_REFUSED" if target is None else "GAP"
        return ans.status
    if target is None: return "DOMAIN"
    if close(ans.value, target): return "OK"
    if other is not None and close(ans.value, other): return "BRANCH"
    return "VALUE"


def at_text(env):
    return ",".join(f"{k}={v}" for k,v in sorted(env.items())) or "-"


def bindings(text):
    env = {}
    if text != "-":
        for part in text.split(","):
            k, v = part.split("=")
            if not re.fullmatch(r"[a-z]", k) or k == "e" or abs(int(v)) > 10000:
                raise ValueError("use x=2,y=3 (integer values)")
            env[k] = int(v)
    return env


class Log:
    def __init__(self, path=None, verbose=False, strict=False):
        self.stats, self.routes, self.families = Counter(), Counter(), Counter()
        self.first = set()
        self.verbose, self.strict = verbose, strict
        self.fp = open(path, "w", encoding="utf-8", newline="") if path else None
        if self.fp:
            self.table = csv.writer(self.fp, delimiter="\t", quoting=csv.QUOTE_MINIMAL)
            self.table.writerow(FIELDS)

    def add(self, case, family, route, status, expr, point, want, ans):
        self.stats[status] += 1
        self.routes[route] += 1
        self.families[family] += 1
        got = ans.raw or ans.out.partition("\n")[0]
        if self.fp:
            self.table.writerow((case, family, route, status, expr, at_text(point), want,
                                 got, ans.command, ans.rc, ans.out.replace("\n", "\\n")))
            self.fp.flush()
        key = (family, status)
        if self.verbose or (status not in ("OK","POLE_REFUSED","SAME_SIGNATURE","FORM_CONTROL","FORM_HIT","UNCHANGED") and key not in self.first):
            print(f"[{status}] {case}/{family} {route}: {expr} @ {at_text(point)}"
                  f" | ref={want} | repl={got[:150]}\n  {ans.command}", flush=True)
        self.first.add(key)

    def summary(self, host):
        if self.fp: self.fp.close()
        print(f"checks={self.stats.total()} processes={host.calls} route_labels={len(self.routes)}")
        print(" ".join(f"{k}={v}" for k,v in sorted(self.stats.items())))
        print("families:", " ".join(f"{k}={v}" for k,v in sorted(self.families.items())))
        if not self.stats: return 2
        if self.strict:
            return int(any(k not in {"OK", "POLE_REFUSED", "FORM_CONTROL", "FORM_HIT", "UNCHANGED", "SAME_SIGNATURE"} for k in self.stats))
        return int(any(k in BAD or k in ("PERIOD","HARNESS","SANITIZER") for k in self.stats))


def review(expr, env):
    # No shell, no arbitrary Python evaluation. Probe only the declared grammar.
    if set(variables(tree(expr))) - env.keys():
        raise Outside("specify bindings with --at x=2,y=3,a=4")
    try:
        return oracle(expr, env)
    except (ArithmeticError, ValueError, RecursionError) as err:
        raise Outside(str(err)) from err


def audit(host, log, case, family, expr, point, ops, depth, cross=False):
    main, other = review(expr, point)
    expected = show(main)
    if other is not None and main is not None and not close(main, other):
        expected += " | real=" + show(other)
    rows = []
    for seq in paths(ops, depth):
        for order in (("after", "before") if cross and point and seq else ("after",)):
            route = ">".join(seq) or "direct"
            if point: route += "/bind-" + order
            ans = scalar(host, expr, point, seq, order)
            status = judge(ans, main, other)
            rows.append((seq, order, status, ans))
    for seq, order, status, ans in rows:
        route = ">".join(seq) or "direct"
        if point: route += "/bind-" + order
        log.add(case, family, route, status, expr, point, expected, ans)
    return rows


def reductions(t):
    # One subtree replacement anywhere; repeat to a local minimum, not a global one.
    for child in ast.iter_child_nodes(t):
        if isinstance(child, ast.expr) and not (isinstance(t, ast.Call) and child is t.func):
            yield child
    for val in (0, 1, -1):
        yield ast.Constant(val)
    for field in ("operand", "left", "right", "args"):
        if not hasattr(t, field): continue
        vals = getattr(t, field)
        for i, v in enumerate(vals if isinstance(vals, list) else [vals]):
            import copy
            for small in reductions(v):
                clone = copy.copy(t)
                if isinstance(vals, list):
                    newvals = vals[:]
                    newvals[i] = small
                    setattr(clone, field, newvals)
                else:
                    setattr(clone, field, small)
                yield clone


def minimize(host, expr, env, seq, order, goal, budget):
    # Keep the same witness class and path; do not replace a valid control by a refusal.
    def signature(e, path):
        try: pair = review(e, env)
        except Outside: return False
        first = scalar(host, e, env, ())
        hit = scalar(host, e, env, path, order)
        return judge(hit, *pair) == goal and judge(first, *pair) == anchor
    anchor = judge(scalar(host, expr, env, ()), *review(expr, env))
    tries = 0
    while tries < budget:
        alternatives = [(expr, seq[:j] + seq[j+1:]) for j in range(len(seq))]
        expressions = {source(n) for n in reductions(tree(expr))}
        alternatives += [(s, seq) for s in sorted(expressions, key=lambda s: (len(s),s))
                         if len(s) < len(expr)]
        for smaller, route in alternatives:
            if tries >= budget: break
            tries += 1
            if signature(smaller, route):
                expr, seq = smaller, route
                break
        else: break
    return expr, seq, scalar(host, expr, env, seq, order)


def root_check(host, log, case, n, a):
    if n not in range(2, 7) or not 0 < abs(a) <= 1000:
        raise ValueError("use 2..6 and a nonzero integer [-1000,1000]")
    eq = f"solve(z^{n}=={a},z)"
    ans = host.run(eq)
    roots = [abs(a)**(1/n)*cmath.exp(1j*((math.pi if a<0 else 0)+2*k*math.pi)/n)
             for k in range(n)]
    values = re.findall(r"(?m)^(?:\d+\)\s*)?z=(.*)$", ans.out)
    status = ans.status
    if status == "OK":
        if not re.search(r"<(?:complete|completo)>", ans.out): status = "PARTIAL"
        elif not values: status = "UNREADABLE"
        elif len(values) != n: status = "ROOT_SET"
        else:
            try:
                remaining = roots.copy()
                for val in values:
                    v = decode(val)
                    j = min(range(len(remaining)), key=lambda k: abs(v-remaining[k]))
                    if not close(v, remaining.pop(j)) or abs(v**n-a) > ATOL*n*max(1,abs(v))**(n-1)+RTOL*abs(a):
                        status = "ROOT_SET"
                        break
            except (Outside, Pole, ValueError, ArithmeticError):
                status = "OPAQUE"  # e.g. RootOf; cardinality alone is insufficient.
    log.add(case, "roots", "solve", status, eq, {}, "; ".join(map(show,roots)), ans)
    for route, arg in (("solve>numv", eq), ("list>numv", "[1,sqrt(2),1+I]")):
        ans = host.run(f"numv({arg})")
        status = {"REFUSED":"GAP", "OK":"REVIEW_CONTAINER"}.get(ans.status, ans.status)
        log.add(case, "propagation", route, status, arg, {}, "capability probe", ans)


def log_shape(host, log, case, expr, variables_xy=("x","y")):
    # A single log is a preferred shape, not a correctness requirement.
    for positive in (False, True):
        pre = "".join(f"assume {name}>0; " for name in variables_xy) if positive else ""
        for op in OPS[:2]:
            ans = host.run(pre + f"{op}({expr})")
            count = len(re.findall(r"\b(?:ln|log)\(", ans.raw))
            status = ans.status
            if status == "OK":
                status = ("FORM_MISS" if count > 1 else "FORM_HIT" if count == 1 else "FORM_OTHER") if positive else "FORM_CONTROL"
            log.add(case, "logs", ("positive/" if positive else "free/")+op, status,
                    expr, {}, "shape only", ans)


def calculus(host, log, case, p, x):
    # p = descending integer coefficients. Horner evaluation never invokes the CAS.
    expr = "+".join(f"({a})*x^{i}" if i else f"({a})"
                    for i, a in reversed(list(enumerate(reversed(p)))))
    derivative, value = 0, 0
    for a in p:
        derivative, value = derivative*x + value, value*x + a
    for route, term, expected in [
        ("diff", f"diff({expr},x)", derivative),
        ("expand>diff", f"diff(expand({expr}),x)", derivative),
        ("diff>simplify", f"simplify(diff({expr},x))", derivative),
        ("intg>diff", f"diff(intg({expr},x),x)", value)]:
        ans = scalar(host, term, {"x":x}, ())
        log.add(case, "calculus", route, judge(ans, expected, expected), expr,
                {"x":x}, str(expected), ans)


def core():
    for b, d, m in it.product((-8,-2,-1,0,1,2,8),(2,3,5),(-1,1,2)):
        if b == 0 and m < 0: continue
        yield "powers", f"({b})^({m}/{d})", {}
    for formula, pts in [
        ("x/x",(-1,0,1)), ("1/x-1/x",(-1,0,1)), ("(x-1)/(x-1)",(0,1,2)),
        ("(x^2-1)/(x-1)",(0,1,2)), ("(x+1)/(x+1)",(-1,0,1)),
        ("sqrt(x^2)",(-3,0,3)), ("(x^2)^(1/2)",(-3,0,3)),
        ("(x^(1/2))^2",(-4,0,4)), ("log(x^2)",(-3,0,3)),
        ("(x^(1/3))^2",(-8,-2,0,1)), ("(x+1)^3-(x^3+3*x^2+3*x+1)",(-2,0,2)),
        ("sin(x)^2+cos(x)^2",(-2,0,2)), ("abs(x)*abs(x)",(-2,0,2)),
        ("exp(log(x))",(-2,0,2)), ("sqrt(x)*sqrt(x)",(-2,0,2))]:
        for val in pts: yield "boundary", formula, {"x":val}
    for x,y in it.product((-2,0,2),(-3,0,3)):
        for expr in ("a*ln(x)-a*log(y)","log(x)-ln(y)","log(abs(x))-log(abs(y))"):
            yield "logs", expr, {"a":2,"x":x,"y":y}
    for expr in ("sqrt(-1)", "ln(-1)", "I*I", "sin(pi/2)", "cos(pi)", "exp(pi*I)",
                 "1/(2+I)", "1+(-1)^(1/3)", "sqrt(2)*sqrt(2)", "(-1)^(-2/3)"):
        yield "complex", expr, {}


def make_expr(rng, d):
    if d <= 0 or rng.random() < .25:
        return rng.choice(["x","x","x","(-1)","0","1","2","3","I","pi","(1/2)"])
    a = make_expr(rng, d-1)
    kind = rng.randrange(12)
    if kind < 4: return f"({a}{'+-*/'[kind]}{make_expr(rng,d-1)})"
    if kind < 6: return f"({a})^({rng.choice(['2','3','-1','1/2','1/3','2/3'])})"
    if kind < 8: return rng.choice([f"({a})/({a})",f"(({a})^2)^(1/2)",f"({a})-({a})"])
    return f"{rng.choice(['abs','sqrt','ln','log','sin','cos'])}({a})"


def generate(seed, count, height):
    rng = random.Random(seed)
    seen = set()
    for _ in range(count*50):
        expr = make_expr(rng, height)
        if len(expr) > 105 or len(expr)<4: continue
        env = {"x":rng.choice([-3,-2,-1,0,1,2,3])} if "x" in variables(tree(expr)) else {}
        key = (expr, at_text(env))
        if key in seen: continue
        try:
            ref, _ = review(expr, env)
        except Outside: continue
        if ref is not None and abs(ref) > 1e4: continue
        seen.add(key)
        yield "grammar", expr, env
        if len(seen) == count: return
    if len(seen) < count: raise Outside("generator budget exhausted: raise --height or lower --fuzz")


class Emitter:
    def __init__(self, fp):
        self.fp, self.calls, self.skipped, self.seen = fp, 0, 0, set()

    def run(self, cmd):
        if len(cmd.encode())>=490:
            self.skipped += 1
        elif cmd not in self.seen:
            self.seen.add(cmd)
            self.calls += 1
            print(cmd, file=self.fp)
        return Answer(cmd,"-","","GENERATED")


class Silent:
    verbose=False
    def add(self,*args): pass


def equation_seeds(seed, count):
    """Generate fresh equations, then apply identity-preserving mutations to each."""
    rng = random.Random(seed)
    seen = set()
    for i in range(40*count):
        var = rng.choice(("x","y","z","u","t","k"))
        a = rng.choice((-9,-7,-3,-2,-1,1,2,3,5,7,9))
        b, c = rng.randint(-5,5), rng.randint(1,6)
        term = f"({a}*{var}+({b}))"
        left,right = [
            (f"e^({a}*{var})","1"),
            (f"exp({term})",f"exp({b})"),
            (f"({var}-({a}))*({var}-({b}))","0"),
            (f"ln({term})",f"log({c})"),
            (f"sin({term})","0"),
            (f"({var}^2-({a})^2)/({var}-({a}))",str(c)),
            (f"sqrt({term}^2)",str(c)),
            (f"({term})^({rng.choice((2,3,4))})",str(c)),
            (f"abs({term})",str(c)),
            (f"cos({term})",rng.choice(("1","0","-1"))),
        ][i%10]
        text=f"solve({left}=={right},{var})"
        if text in seen: continue
        seen.add(text)
        yield text
        if len(seen)==count: return
    raise Outside("equation grammar exhausted")


def recognize_exp(line):
    a,b,x=solve_parts(line)
    for t,u in ((a,b),(b,a)):
        if u.strip()!="1": continue
        m=re.fullmatch(r"(?:e\^|exp)\((-?\d+)\*"+x+r"\)", t.replace(" ",""))
        if m and 0<abs(int(m[1]))<=100: return int(m[1])
    return None


def solve_parts(line):
    # Match only one equality and one unknown. Split at the outer comma.
    hit = re.fullmatch(r"\s*solve\s*\(([^;\r\n]+)\s*,\s*([a-z])\s*\)\s*", line)
    if not hit or hit[1].count("==") != 1 or len(line)>180:
        raise ValueError("expected solve(lhs==rhs,x)")
    a,b = (s.strip() for s in hit[1].split("=="))
    for s in (a,b):
        if not s or not re.fullmatch(r"[a-zA-Z0-9_+*/.,()^ \-]+",s):
            raise ValueError("unsupported equation syntax")
        level = 0
        for ch in s:
            if ch == "(": level += 1
            if ch == ")": level -= 1
            if level<0 or (level==0 and ch==","): raise ValueError("unbalanced equation")
        if level: raise ValueError("unbalanced equation")
    return a,b,hit[2]


def synonyms(term):
    """Only exact identities. Never take logs, square both sides, or divide by a symbol."""
    if re.search(r"[a-zA-Z0-9_)] +[a-zA-Z0-9_]",term):
        return [term]  # avoid merging identifiers or inventing implicit multiplication
    compact = term.strip().replace(" ","")
    variants = [compact]
    if compact=="1": variants += ["exp(0)", "e^0", "(2-1)", "(1/1)"]
    m = re.fullmatch(r"(?:exp\((.*)\)|e\^\((.*)\)|e\^([a-z]))", compact)
    if m:
        arg = next(v for v in m.groups() if v is not None)
        # Ensure the matching paren really ends the outer call.
        level = 0
        for c in arg:
            level += (c=="(")-(c==")")
            if level<0: return variants
        if level or not arg: return variants
        arguments = [arg]
        mul = re.fullmatch(r"(-?\d+)\*([a-z])",arg)
        if mul: arguments.append(f"{mul[2]}*({mul[1]})")
        for s in arguments:
            variants += [f"exp({s})", f"e^({s})"]
    for old,new in (("ln(","log("),("log(","ln(")):
        if compact.startswith(old): variants.append(new+compact[len(old):])
    return list(dict.fromkeys(variants))


def equivalents(line, limit):
    a,b,x = solve_parts(line)
    yield "seed", line
    seen = {line}
    pairs = list(it.product(synonyms(a),synonyms(b)))
    for pivot in ("alias","shift","scale","residual"):
        for swap in (False,True):
            for u,v in pairs:
                lhs,rhs = (v,u) if swap else (u,v)
                l,r = {"alias":(lhs,rhs),"shift":(f"({lhs})+1",f"({rhs})+1"),
                       "scale":(f"(-2)*({lhs})",f"(-2)*({rhs})"),
                       "residual":(f"({lhs})-({rhs})","0")}[pivot]
                new = f"solve({l}=={r},{x})"
                if new in seen: continue
                if len(seen)>=limit: return
                seen.add(new)
                yield ("swap/" if swap else "")+pivot,new


def solve_class(ans, var):
    if ans.status != "OK": return ans.status
    meta = re.search(r"<([^>]+)>",ans.out)
    label = meta[1] if meta else "unlabelled"
    roots = re.findall(r"(?m)^(?:\[[^\]]+\][ \t]*(?:<[^>]+>[ \t]*)?|\d+\)\s*)?"+var+r"\s*=\s*([^\n]+)",ans.out)
    conditions = re.findall(r"(?m)^\s*integer\(([a-z])\)",ans.out)
    # Cardinality and parameterization are useful signatures, NOT set equality.
    return f"{label}:rows={len(roots)}:integer_params={len(conditions)}"


def exp_family_check(ans, var, coefficient):
    if ans.status != "OK": return ans.status
    if not re.search(r"<(?:complete|completo)>",ans.out): return "PARTIAL"
    xs = re.findall(r"(?m)^(?:\[[^\]]+\][ \t]*(?:<[^>]+>[ \t]*)?|\d+\)\s*)?"+var+r"\s*=\s*([^\n]+)",ans.out)
    ks = re.findall(r"(?m)^\s*integer\(([a-z])\)",ans.out)
    if not xs: return "UNREADABLE"
    if len(xs) != 1 or len(ks) != 1 or ks[0]==var: return "REVIEW_FAMILY"
    try:
        t = tree(xs[0])
        # Only a linear parametric form can pass these samples as a checked family.
        def degree(n):
            if isinstance(n,ast.Constant): return 0
            if isinstance(n,ast.Name):
                if n.id not in (ks[0], "I", "pi"): raise Outside
                return int(n.id == ks[0])
            if isinstance(n,ast.UnaryOp): return degree(n.operand)
            if isinstance(n,ast.BinOp):
                left,right=degree(n.left),degree(n.right)
                if isinstance(n.op, (ast.Add, ast.Sub)): return max(left,right)
                if isinstance(n.op,ast.Mult): return left+right
                if isinstance(n.op,ast.Div) and right==0: return left
            if isinstance(n,ast.Call) and isinstance(n.func,ast.Name):
                if n.func.id=="mul": return sum(map(degree,n.args))
                if n.func.id=="add": return max(map(degree,n.args))
            raise Outside
        if degree(t)!=1: return "REVIEW_FAMILY"
        v0, v1 = (reference(t,{ks[0]:k}) for k in (0,1))
        step = 2j*math.pi/coefficient
        # A change of sign or integer shift of k is allowed.
        if not min(abs(v1-v0-step),abs(v1-v0+step)) <= ATOL: return "PERIOD"
        if not close(v0/step,round((v0/step).real)): return "PERIOD"
    except (Outside, Pole, ArithmeticError, ValueError):
        return "UNREADABLE"
    return "OK"


def equations(host, log, case, seed, limit, coefficient=None):
    var = solve_parts(seed)[2]
    rows = [(route,s,host.run(s)) for route,s in equivalents(seed,limit)]
    signatures = [solve_class(ans,var) for _,_,ans in rows]
    different = len(set(signatures))>1
    for (route,cmd,ans),signature in zip(rows,signatures):
        status = ans.status
        if coefficient is not None:
            status = exp_family_check(ans,var,coefficient)
            want = f"period=2*pi*I/({coefficient}); integer parameter"
        else:
            want = "equivalent equations; compare status and cardinality"
            if status == "OK": status = "SAME_SIGNATURE"
        if different and status not in ("CRASH","TIMEOUT","PERIOD","ERROR","HARNESS"):
            status = "SPLIT_" + status
        if ans.status == "OK":
            ans = Answer(ans.command,ans.rc,ans.out,ans.status,ans.out.replace("\n"," | "))
        log.add(case, "equations", route, status, seed, {}, want+" | "+signature, ans)
    if log.verbose or (different and not isinstance(log,Silent)):
        print("  signatures:",dict(Counter(signatures)))


def families(host, log, slopes, limit):
    for n in slopes:
        if not 0 < abs(n) <= 100: raise ValueError("use nonzero slopes up to 100")
        equations(host,log,f"exp{n}",f"solve( e^({n}*x) == 1 ,x  ) ",limit,n)


def replay(host, log, path, only):
    # The TSV is data, not a shell script. Replay trusted local files only.
    with open(path,encoding="utf-8",newline="") as f:
        for i,row in enumerate(csv.DictReader(f,delimiter="\t"),1):
            if only and row["status"] not in only: continue
            cmd = row["command"].removeprefix("format canonical; ")
            new = host.run(cmd, fresh=True)
            old = row["output"].replace("\\n","\n")
            same = new.out == old and str(new.rc)==row["rc"]
            state = new.status if new.status in BAD else "UNCHANGED" if same else "CHANGED"
            log.add(i, "replay", row["route"], state, row["input"], {}, row["status"], new)


def batch(host, log, cfg):
    if cfg.equations:
        for j,seed in enumerate(equation_seeds(cfg.seed,cfg.equations),1):
            equations(host,log,"generated"+str(j),seed,cfg.limit,recognize_exp(seed))
    if cfg.solve:
        equations(host,log,1,cfg.solve,cfg.limit,recognize_exp(cfg.solve))
    if cfg.corpus:
        with open(cfg.corpus,encoding="utf-8-sig") as stream:
            for j,line in enumerate(stream,1):
                line=line.strip()
                if not line or line.startswith("#"): continue
                if line.startswith("solve("):
                    equations(host,log,"corpus"+str(j),line,cfg.limit,recognize_exp(line))
                else:
                    formula,_,env=line.partition("@")
                    audit(host,log,"corpus"+str(j),"corpus",formula.strip(),bindings(env.strip() or "-"),
                          cfg.ops,cfg.depth,cfg.cross)
    if cfg.slopes:
        families(host,log,[int(n) for n in cfg.slopes.split(",")],cfg.limit)
    if cfg.roots: root_check(host,log,1,*cfg.roots)
    if cfg.replay: replay(host,log,cfg.replay,set(cfg.only.split(",")) if cfg.only else set())
    if cfg.suite:
        families(host,log,[7,-3,1],cfg.limit)
        for n,a in it.product((2,3,4),(-1,1,-8)):
            root_check(host,log,f"z{n}={a}",n,a)
        for j,s in enumerate(("a*ln(x)-a*log(y)", "ln(x)-log(y)", "log(abs(x))-log(abs(y))")):
            log_shape(host,log,f"shape{j}",s)
        for j,(poly,x) in enumerate([([1,2,-3],2),([-3,0,0,2],-1),([2,-1,5,0,-3],3)]):
            calculus(host,log,f"horner{j}",poly,x)
    inputs = []
    if cfg.expr: inputs.append(("probe",cfg.expr,bindings(cfg.at)))
    if cfg.suite: inputs.extend(core())
    if cfg.fuzz: inputs.extend(generate(cfg.seed,cfg.fuzz,cfg.height))
    reduced = set()
    for i,(kind,expr,env) in enumerate(inputs,1):
        rows = audit(host,log,i,kind,expr,env,cfg.ops,cfg.depth,cfg.cross)
        if not cfg.shrink: continue
        for seq,order,status,ans in rows:
            if status not in {"BRANCH","DOMAIN","VALUE","GAP"} or (kind,status) in reduced:
                continue
            reduced.add((kind,status))
            s,short,hit = minimize(host,expr,env,seq,order,status,cfg.shrink)
            print(f"  REDUCED {kind}/{status}: {s} | {hit.command}")
            if s!=expr or short!=seq:
                target,alt = review(s,env)
                log.add(i,"reduced",">".join(short)+"/"+order,judge(hit,target,alt),s,env,show(target),hit)


def locate_exe():
    for base in (Path("ui/build-adapter"),Path("build/ui"),Path("build"),Path("ui/build")):
        for stem in ("smu_adapter","smu_adapter.exe","s"+"mu_adapter","s"+"mu_adapter.exe"):
            if (base/stem).is_file(): return str(base/stem)
    return os.environ.get("SYMMATH_REPL","")


def arguments():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--exe", default=locate_exe(), help="path to the host REPL executable")
    p.add_argument("--suite", action="store_true",help="bounded regression matrix")
    p.add_argument("--expr", help="compare all configured paths on this scalar expression")
    p.add_argument("--at", default="-", help="x=0,y=-2,a=3 (substitute, not assume)")
    p.add_argument("--ops",default=",".join(OPS[:3]),help="comma-separated transformations")
    p.add_argument("--depth",type=int,default=1,choices=range(5),help="max transformation sequence length")
    p.add_argument("--cross",action="store_true",help="substitute before AND after the path")
    p.add_argument("--fuzz",type=int,default=0,help="number of generated scalar inputs")
    p.add_argument("--height",type=int,default=3,choices=range(1,6),help="grammar recursion bound")
    p.add_argument("--seed",type=int,default=42)
    p.add_argument("--shrink",type=int,default=0,help="reduction attempts per family/status")
    p.add_argument("--equations",type=int,default=0,help="fresh equation seeds; each yields up to --limit forms")
    p.add_argument("--solve", help="mutate one solve(lhs==rhs,x) command")
    p.add_argument("--slopes",help="comma-separated nonzero integers for solve(e^(a*x)==1,x)")
    p.add_argument("--limit",type=int,default=40,help="equivalent commands per solve seed")
    p.add_argument("--roots",type=int,nargs=2,metavar=("N","A"),help="check z^N=A and numeric propagation")
    p.add_argument("--emit",help="generate a plain REPL corpus instead of launching processes")
    p.add_argument("--corpus",help="file with scalar seeds (@ x=...) and solve commands")
    p.add_argument("--report",help="full TSV with commands and engine responses")
    p.add_argument("--replay",help="compare raw answers with a trusted TSV report")
    p.add_argument("--only",help="restrict replay to these comma-separated status codes")
    p.add_argument("--timeout",type=float,default=4)
    p.add_argument("--verbose",action="store_true")
    p.add_argument("--strict",action="store_true",help="fail on gaps and review classes too")
    p.add_argument("--interactive", "-i", action="store_true")
    return p


def run(args, host=None):
    p=arguments()
    cfg=p.parse_args(args)
    cfg.ops=tuple(dict.fromkeys(cfg.ops.split(",")))
    if any(op not in OPS for op in cfg.ops): p.error("choose from "+",".join(OPS))
    if not (1<=cfg.limit<=500 and 0<=cfg.equations<=10000 and 0<=cfg.fuzz<=100000 and 0<=cfg.shrink<=1000
            and math.isfinite(cfg.timeout) and .02<=cfg.timeout<=300):
        p.error("limit 1..500, fuzz 0..100000, shrink 0..1000, timeout .02..300")
    if cfg.replay and cfg.report and Path(cfg.report).resolve()==Path(cfg.replay).resolve():
        p.error("do not overwrite the replay input")
    if cfg.only and not cfg.replay: p.error("--only requires --replay")
    if cfg.replay and any((cfg.expr,cfg.suite,cfg.fuzz,cfg.solve,cfg.roots,cfg.slopes,cfg.corpus,cfg.equations)):
        p.error("use --replay separately")
    if cfg.expr: cfg.expr=cfg.expr.strip()
    if cfg.emit:
        if cfg.replay or cfg.report or cfg.shrink or cfg.interactive:
            p.error("--emit is generation only, not compatible with --report/--shrink/--replay/-i")
        if cfg.corpus and Path(cfg.emit).resolve()==Path(cfg.corpus).resolve(): p.error("output == input")
        if not any((cfg.suite,cfg.expr,cfg.solve,cfg.fuzz,cfg.equations,cfg.corpus,cfg.slopes,cfg.roots)):
            p.error("choose --suite or another generator for --emit")
        with open(cfg.emit,"w",encoding="utf-8",newline="") as f:
            sink=Emitter(f)
            batch(sink,Silent(),cfg)
            print(f"commands={sink.calls} seed={cfg.seed} skipped_too_long={sink.skipped}")
        return 0 if sink.calls else 2
    if cfg.report and cfg.corpus and Path(cfg.report).resolve()==Path(cfg.corpus).resolve():
        p.error("report == corpus")
    if host is None:
        if not cfg.exe or not Path(cfg.exe).is_file(): p.error("pass --exe PATH to smu_adapter")
        host=Host(str(Path(cfg.exe).resolve()),cfg.timeout)
        if host.run("numv(2+3)").status != "OK":
            p.error("host preflight failed: check -c and format canonical")
        host.calls=0
    if cfg.interactive and cfg.report: p.error("use :run --report FILE with each batch")
    if cfg.interactive: return prompt(host,cfg)
    if not any((cfg.expr,cfg.suite,cfg.fuzz,cfg.equations,cfg.solve,cfg.roots,cfg.slopes,cfg.replay,cfg.corpus)):
        return prompt(host,cfg)
    print(f"seed={cfg.seed} ops={','.join(cfg.ops)} depth={cfg.depth} timeout={host.timeout}s")
    log=Log(cfg.report,cfg.verbose,cfg.strict)
    try:
        batch(host,log,cfg)
        return log.summary(host)
    finally:
        if log.fp and not log.fp.closed: log.fp.close()


HELP = """:solve solve( e^(7*x) == 1 ,x  )
:paths (-1)^(1/3)
:paths x/x @ x=0
:paths a*ln(x)-a*log(y) @ a=2,x=5,y=3
:roots 3 -1
:equations 10
:fuzz 50 42
:run --suite --depth 1 --report run.tsv
:quit
Other lines go directly to a fresh adapter -c process. Use ; for a session."""


def prompt(host,cfg):
    print(HELP)
    while True:
        try:
            line=input("fuzz> ").strip()
            if not line: continue
            if line in (":q",":quit"): return 0
            if line==":help": print(HELP); continue
            if not line.startswith(":"):
                print(host.run(line, fresh=True).out); continue
            cmd,_,tail=line.partition(" ")
            common=["--depth",str(cfg.depth),"--ops",",".join(cfg.ops),"--limit",str(cfg.limit)]
            if cmd==":solve": args=["--solve",tail,"--verbose"]
            elif cmd==":paths":
                expr,_,env=tail.partition("@")
                args=["--expr",expr.strip(),"--at",env.strip() or "-","--cross","--verbose"]
            elif cmd==":equations":
                args=["--equations",tail.strip() or "10","--seed",str(cfg.seed)]
            elif cmd==":roots": args=["--roots",*tail.split(),"--verbose"]
            elif cmd==":fuzz":
                parts=tail.split()
                args=["--fuzz",parts[0] if parts else "50","--seed",parts[1] if len(parts)>1 else str(cfg.seed)]
            elif cmd==":run": args=shlex.split(tail)
            else: print(HELP); continue
            host.cache.clear()
            host.calls=0
            run(common+args,host)
        except (EOFError,KeyboardInterrupt): print(); return 0
        except SystemExit: continue
        except (Outside, ValueError, OSError, KeyError) as exc: print("input:",exc)


if __name__=="__main__":
    try: sys.exit(run(sys.argv[1:]))
    except (Outside, ValueError, OSError, KeyError) as exc:
        print("input:",exc,file=sys.stderr)
        sys.exit(2)
