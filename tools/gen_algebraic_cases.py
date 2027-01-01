import argparse
import json
import random
import sympy as S

T = S.Symbol('t')
Q = S.QQ


def poly(xs):
    return S.Poly(sum(S.Rational(c)*T**i for i, c in enumerate(xs)), T, domain=Q)


def vec(p):
    if p.is_zero:
        return []
    return [str(p.nth(i)) for i in range(int(p.degree())+1)]


def rand_q(rng, bits=5):
    return S.Rational(rng.randint(-(1 << bits), 1 << bits),
                      rng.randint(1, 1 << min(bits, 8)))


def eisenstein(rng, n):
    p = rng.choice([2, 3, 5, 7, 11, 13, 17, 19])
    v = [p*rng.randint(-8, 8) for _ in range(n)] + [1]
    c = rng.choice([i for i in range(-12, 13) if i % p])
    v[0] = p*c
    return poly(v)


def affine_modulus(m, r, s):
    return S.Poly(S.expand(r**m.degree()*m.as_expr().subs(T, (T-s)/r)),
                  T, domain=Q).monic()


def pow_mod(a, k, m):
    if k < 0:
        a = a.invert(m)
        k = -k
    result = poly([1])
    while k:
        if k & 1:
            result = (result*a).rem(m)
        k >>= 1
        if k:
            a = (a*a).rem(m)
    return result


def coord(p, n):
    return S.Matrix([p.nth(i) for i in range(n)])


def matrix_invariants(a, m):
    n = int(m.degree())
    columns = [coord((a*poly([0]*j+[1])).rem(m), n) for j in range(n)]
    M = S.Matrix.hstack(*columns)
    # charpoly + gcd with derivative gives its square-free part.
    # For multiplication by an element of a number field the charpoly
    # is a power of its irreducible minimal polynomial.
    cp = S.Poly(M.charpoly(T).as_expr(), T, domain=Q)
    mp = cp.exquo(cp.gcd(cp.diff())).monic()
    # Independent check using first exact linear dependence of powers.
    powers = [coord(poly([1]), n)]
    p = poly([1])
    for d in range(1, n+1):
        p = (p*a).rem(m)
        v = coord(p, n)
        U = S.Matrix.hstack(*powers)
        if U.row_join(v).rank() == d:
            c, params = U.gauss_jordan_solve(-v)
            assert params.rows == 0
            independent_mp = poly(list(c)+[1])
            assert independent_mp == mp
            break
        powers.append(v)
    else:
        raise AssertionError('no dependence by degree n')
    return str(M.trace()), str(M.det()), vec(mp)


def generate(seed, count):
    rng = random.Random(seed)
    for i in range(count):
        n = 2 + i % 11   # 2..12
        m = eisenstein(rng, n)
        family = 'eisenstein'
        if i % 4 == 1:
            r = rng.choice([S.Rational(-3, 2), S.Rational(2, 3), S.Integer(3)])
            m = affine_modulus(m, r, rand_q(rng))
            family = 'affine'
        elif i % 4 == 2:
            # Reciprocal of irreducible nonzero-constant polynomial.
            m = poly(list(reversed(vec(m)))).monic()
            family = 'reciprocal'
        elif i % 4 == 3:
            # General random monic polynomial; independent irreducibility oracle.
            for _ in range(40):
                candidate = poly([rng.randint(-9, 9) for _ in range(n)]+[1])
                if candidate.is_irreducible:
                    m = candidate
                    family = 'random_irreducible'
                    break
        assert m.is_irreducible
        bits = 80 if i % 13 == 0 else 5
        A = poly([rand_q(rng, bits) for _ in range(n+3)])
        B = poly([rand_q(rng) for _ in range(n+1)])
        C = poly([rand_q(rng) for _ in range(n)])
        a, b, c = [v.rem(m) for v in (A, B, C)]
        if a.is_zero:
            A = a = poly([1])
        if b.is_zero:
            B = b = poly([2])
        k = rng.choice([-7, -3, -1, 0, 1, 2, 5, 9])
        q = poly([rand_q(rng) for _ in range(n+2)])
        scale = rng.choice([S.Rational(-3, 7), S.Integer(2), S.Integer(-5)])
        # Keep expensive invariants in a deterministic subset.
        invariants = {}
        if i % 5 == 0 and n <= 7 and bits <= 5:
            tr, norm, mp = matrix_invariants(a, m)
            invariants = {'trace_a': tr, 'norm_a': norm, 'minpoly_a': mp}
        expected = {
            'reduce_a': vec(a), 'reduce_b': vec(b), 'reduce_c': vec(c),
            'add': vec((a+b).rem(m)), 'sub': vec((a-b).rem(m)),
            'mul': vec((a*b).rem(m)), 'neg_a': vec(-a),
            'inv_a': vec(a.invert(m)), 'div_ab': vec((a*b.invert(m)).rem(m)),
            'pow_a_k': vec(pow_mod(a, k, m)),
            'distribute': vec((a*(b+c)).rem(m)),
            'zero_from_modulus': [], 'one_from_inverse': ['1'],
            'equal_a_a_plus_one': False,
        }
        expected.update(invariants)
        yield {
            'id': f'{seed}:{i}', 'family': family,
            'modulus': vec(m), 'scaled_modulus': vec(m.mul_ground(scale)),
            'degree': n, 'a': vec(A), 'b': vec(B), 'c': vec(C), 'k': k,
            'redundant_a': vec(A+m*q), 'expected': expected,
        }
        if i % 5 == 0:
            # Negative fixture: both factors have degree >= 2, with no
            # rational roots; rejecting only rational roots is insufficient.
            bad = m*eisenstein(rng, 2+(i % 3))
            yield {'id': f'{seed}:{i}:red', 'modulus': vec(bad),
                   'expected_error': 'ReducibleModulus'}


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--seed', type=lambda s: int(s, 0), default=0xA19EB4)
    ap.add_argument('--count', type=int, default=100)
    args = ap.parse_args()
    for case in generate(args.seed, args.count):
        print(json.dumps(case, separators=(',', ':')))
