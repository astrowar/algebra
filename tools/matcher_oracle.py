from fractions import Fraction
from itertools import combinations
import random

ADD = ("builtin", "Add")
MUL = ("builtin", "Mul")
POW = ("builtin", "Pow")
AC = {ADD, MUL}

def N(n, d=1):
    q = Fraction(n, d)
    return ("num", q.numerator, q.denominator)

def S(identity):
    return ("symbol", str(identity))

def V(identity, namespace="default"):
    return ("var", str(namespace), str(identity))

def C(identity):
    return ("constant", str(identity))

def O(head, *args):
    return ("op", head, tuple(args))

def A(*args):
    return O(ADD, *args)

def M(*args):
    return O(MUL, *args)

def P(base, exp):
    return O(POW, base, exp)

def F(identity, *args):
    return O(("custom", str(identity)), *args)

def B(identity, *args):
    return O(("builtin", str(identity)), *args)

def is_var(t):
    return t[0] == "var"

def has_var(t):
    return is_var(t) or (
        t[0] == "op" and any(has_var(c) for c in t[2])
    )

def norm(t, ac=True):
    if t[0] == "num":
        return N(t[1], t[2])
    if t[0] != "op":
        return t
    head = t[1]
    kids = [norm(c, ac) for c in t[2]]
    if ac and head in AC:
        flat = []
        for c in kids:
            if c[0] == "op" and c[1] == head:
                flat.extend(c[2])
            else:
                flat.append(c)
        kids = sorted(flat)  # preserva multiplicidade
    return O(head, *kids)

def equal(a, b, ac=True):
    return norm(a, ac) == norm(b, ac)

class Cycle(Exception):
    pass

def apply(t, env, path=frozenset()):
    if is_var(t) and t in env:
        z = env[t]
        if z == t:  # identidade trivial, não binding cíclico efetivo
            return t
        if t in path:
            raise Cycle("cyclic substitution")
        return apply(z, env, path | {t})
    if t[0] == "op":
        return O(t[1], *(apply(c, env, path) for c in t[2]))
    return t

def occurs(v, t):
    if v == t:
        return True
    return t[0] == "op" and any(occurs(v, c) for c in t[2])

class Limit(Exception):
    pass

def ref_match(pattern, subject, mode="ac_atom", max_steps=50000):
    """Exaustivo no fragmento pequeno. Sujeito rígido (sem Var)."""
    if mode not in {"ordered", "ac_atom", "ac_group"}:
        raise ValueError("unsupported reference mode")
    if has_var(subject):
        raise ValueError("subject must be rigid")
    if max_steps < 1:
        return "UNKNOWN", []
    ac = mode != "ordered"
    pattern = norm(pattern, ac)
    subject = norm(subject, ac)
    steps = 0
    results = []

    def tick():
        nonlocal steps
        steps += 1
        if steps > max_steps:
            raise Limit()

    def ordered(ps, es, env):
        tick()
        if not ps:
            if not es:
                yield env
            return
        if not es:
            return
        for b in solve(ps[0], es[0], env):
            yield from ordered(ps[1:], es[1:], b)

    def partition(head, ps, es, env):
        tick()
        if not ps:
            if not es:
                yield env
            return
        if len(es) < len(ps):
            return
        p = ps[0]
        # Cada filho precisa consumir >=1 operando; sem unidade.
        upper = len(es) - len(ps) + 1
        sizes = range(1, upper+1) if (
            mode == "ac_group" and is_var(p)
        ) else (1,)
        seen = set()
        for k in sizes:
            for inds in combinations(range(len(es)), k):
                tick()
                chosen = tuple(es[i] for i in inds)
                selected = set(inds)
                rest = tuple(e for i,e in enumerate(es) if i not in selected)
                if (chosen, rest) in seen:
                    continue
                seen.add((chosen, rest))
                value = chosen[0] if k == 1 else O(head, *chosen)
                for b in solve(p, value, env):
                    yield from partition(head, ps[1:], rest, b)

    def solve(p, e, env):
        tick()
        if is_var(p):
            if p in env:
                if equal(env[p], e, ac):
                    yield env
            else:
                new_env = dict(env)
                new_env[p] = e
                yield new_env
            return

        if p[0] != "op":
            if p == e:
                yield env
            return

        if e[0] != "op" or p[1] != e[1]:
            return
        if ac and p[1] in AC:
            yield from partition(p[1], p[2], e[2], env)
        elif len(p[2]) == len(e[2]):
            yield from ordered(p[2], e[2], env)

    try:
        seen_env = set()
        for env in solve(pattern, subject, {}):
            # Verifica independentemente cada testemunho.
            assert equal(apply(pattern, env), subject, ac)
            key = tuple(sorted((v, norm(t, ac)) for v,t in env.items()))
            if key not in seen_env:
                seen_env.add(key)
                results.append(env)
        return ("MATCH", results) if results else ("NO_MATCH", [])
    except Limit:
        # Mesmo se encontrou algumas alternativas, conjunto incompleto.
        return "UNKNOWN", []

def ref_unify(left, right, initial=None):
    """Unificação sintática de primeira ordem, NÃO AC geral."""
    env = dict(initial or {})
    pending = [(norm(left, False), norm(right, False))]
    try:
        for key in env:
            if not is_var(key):
                raise ValueError("non-variable binding key")
            apply(key, env)  # validar estado inicial acíclico
        while pending:
            a,b = pending.pop()
            a,b = apply(a,env), apply(b,env)
            if equal(a,b,False):
                continue
            if is_var(b) and not is_var(a):
                a,b = b,a
            if is_var(a):
                if occurs(a,b):
                    return "NO_UNIFIER", None
                env[a] = b
            elif a[0] == "op" and b[0] == "op" and a[1] == b[1]:
                if len(a[2]) != len(b[2]):
                    return "NO_UNIFIER", None
                pending.extend(zip(a[2],b[2]))
            else:
                return "NO_UNIFIER", None
        solved = {key: apply(key,env) for key in env}
        solved = {key: val for key,val in solved.items() if key != val}
        assert equal(apply(left,solved),apply(right,solved),False)
        return "UNIFIED", solved
    except Cycle:
        return "NO_UNIFIER", None

def shuffle_ac(t, rng):
    if t[0] != "op":
        return t
    kids = [shuffle_ac(c,rng) for c in t[2]]
    if t[1] in AC:
        rng.shuffle(kids)
    return O(t[1],*kids)

def self_test():
    a,b,c = S("a"),S("b"),S("c")
    u,v,w = V("u"),V("v"),V("w")
    cases = [
        ("M01", u,a,"ordered","MATCH"),
        ("M03", a,b,"ordered","NO_MATCH"),
        ("M05", N(1,2),N(2,4),"ordered","MATCH"),
        ("M07", C("pi"),S("pi"),"ordered","NO_MATCH"),
        ("M09", B("Sin",u),B("Cos",a),"ordered","NO_MATCH"),
        ("M10", F("f",u),F("g",a),"ordered","NO_MATCH"),
        ("M12", F("f",u,v),F("f",a),"ordered","NO_MATCH"),
        ("M13", F("f",a,b),F("f",b,a),"ordered","NO_MATCH"),
        ("M15", P(u,N(2)),P(a,N(3)),"ordered","NO_MATCH"),
        ("M18", F("f",u),F("f",S("u")),"ordered","MATCH"),
        ("A01", A(u,v),A(a,b),"ac_atom","MATCH"),
        ("A02", A(u,u),A(a,a),"ac_atom","MATCH"),
        ("A03", A(u,u),A(a,b),"ac_atom","NO_MATCH"),
        ("A04", A(a,b),A(b,a),"ac_atom","MATCH"),
        ("A05", A(a,a,b),A(a,b,b),"ac_atom","NO_MATCH"),
        ("A06", M(a,M(b,c)),M(c,b,a),"ac_atom","MATCH"),
        ("A07", F("f",u,u),F("f",a,b),"ordered","NO_MATCH"),
        ("A09", F("f",u,u),F("f",A(a,b),A(b,a)),"ac_atom","MATCH"),
        ("A10", F("f",u,u),F("f",A(a,a,b),A(a,b,b)),"ac_atom","NO_MATCH"),
        ("A11", A(F("f",u),F("g",u)),A(F("f",a),F("g",a)),
         "ac_atom","MATCH"),
        ("A12", A(F("f",u),F("g",u)),A(F("f",a),F("g",b)),
         "ac_atom","NO_MATCH"),
        ("A13", A(F("f",u),F("f",v),F("g",u)),
         A(F("f",a),F("f",b),F("g",b)),"ac_atom","MATCH"),
        ("A14", A(F("f",u),F("f",v),F("g",u)),
         A(F("f",a),F("f",b),F("g",c)),"ac_atom","NO_MATCH"),
        ("A16", A(u,b),A(a,b,c),"ac_atom","NO_MATCH"),
        ("A17", A(u,b),A(a,b,c),"ac_group","MATCH"),
        ("A18", A(u,u),A(a,a,b,b),"ac_group","MATCH"),
        ("A19", A(u,u),A(a,a,b),"ac_group","NO_MATCH"),
        ("A20", M(u,u),M(a,a,b,b),"ac_group","MATCH"),
        ("A21", A(F("f",u),u),A(F("f",A(a,b)),a,b),"ac_group","MATCH"),
        ("A22", A(F("f",u),u),A(F("f",A(a,b)),a,c),"ac_group","NO_MATCH"),
        ("A23", A(u,v),A(a,b,c),"ac_group","MATCH"),
        ("A27", A(a,N(0)),a,"ac_atom","NO_MATCH"),
        ("A28", P(u,u),P(a,b),"ordered","NO_MATCH"),
    ]
    for cid,p,e,mode,expected in cases:
        status, solutions = ref_match(p,e,mode)
        assert status == expected, cid
        if cid == "A13":
            assert solutions == [{u:b,v:a}], solutions
        if cid == "A23":
            assert len(solutions) == 6, solutions

    ucases = [
        (u,a,{},True),
        (u,u,{},True),
        (u,v,{},True),
        (F("f",u,u),F("f",a,b),{},False),
        (F("f",u,v),F("f",v,a),{},True),
        (F("f",u),F("g",u),{},False),
        (u,F("f",u),{},False),
        (u,A(u,N(1)),{},False),
        (v,F("f",u),{u:v},False),
        (v,F("g",u),{u:F("f",v)},False),
        (v,a,{u:F("f",v)},True),
        (w,u,{u:v,v:w},True),
        (w,F("f",u),{u:v,v:w},False),
        (F("f",u,u),F("f",v,F("g",v)),{},False),
        (F("f",u,v),F("f",v,u),{},True),
        (F("f",u,F("f",v)),F("f",F("f",v),u),{},True),
        (F("f",u,v),F("f",F("f",v),F("f",u)),{},False),
    ]
    for i,(left,right,initial,ok) in enumerate(ucases):
        for l,r in [(left,right),(right,left)]:
            status, env = ref_unify(l,r,initial)
            assert (status == "UNIFIED") == ok, i
            if ok:
                assert equal(apply(l,env),apply(r,env),False)

    # Teste negativo do comparador, não do matcher.
    assert not equal(A(a,a,b), A(a,b,b))
    assert not equal(F("f",a,b),F("f",b,a))
    assert not equal(P(a,N(2)),P(a,N(3)))
    assert not equal(apply(F("f",u),{u:N(20)}),F("f",N(10)))
    assert ref_match(A(u,v),A(a,b,c),"ac_group",1)[0] == "UNKNOWN"

    # Positivos construídos + permutações, resposta conhecida.
    rng = random.Random(1337)
    for i in range(64):
        value = F("leaf",S(str(i)),N(rng.randint(-5,5)))
        patt = A(F("f",u),F("g",u),F("h",v))
        subject = shuffle_ac(apply(patt,{u:value,v:B("Sin",a)}),rng)
        status, sols = ref_match(patt,subject)
        assert status == "MATCH" and sols

    print(f"{len(cases)} fixtures de matching, "
          f"{2*len(ucases)} de unificação e 64 positivos gerados: OK")

if __name__ == "__main__":
    self_test()
