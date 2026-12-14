# verify_shc.py — B4 soundness independente via mpmath (dps=60) para claims do lote shc-alg.
# NOTA: C8 FAIL eh EVIDENCIA PROPOSITAL do defeito ALG-001 (apart descarta Q(x));
# nao e falha deste verificador. Controle de qualidade = N1/N2.
# SELF-TEST: controles negativos N1/N2 (claims ERRADAS deliberadas) DEVEM falhar; se passarem,
# o proprio verificador esta quebrado -> exit 2. Claims corretos devem PASSAR.
import sys
from mpmath import mp, mpf, sin, cos, cosh, sinh, tan, tanh

mp.dps = 60


def rel_close(a, b):
    scale = max(abs(a), abs(b), mpf(1))
    return abs(a - b) / scale < mpf(10)**-40


def check(id_, lhs, rhs, pts):
    ok = all(rel_close(lhs(p), rhs(p)) for p in pts)
    print(f"{'PASS' if ok else 'FAIL'} {id_}")
    return ok


GRID = [mpf(7) / 10, mpf(3) / 5, mpf(-11) / 7, mpf(2)]
TPTS = [mpf(3) / 10, mpf(-1) / 2, mpf(2), mpf(9) / 5]
APTS = [mpf(0), mpf(3), mpf(5), mpf(-7) / 2]

controles, claims = [], []

# --- CONTROLES NEGATIVOS: devem FALHAR (self-test do verificador) ---
controles.append(check("N1 sen^2-cos^2 == 1 [ERRADO de proposito]",
                       lambda p: sin(p)**2 - cos(p)**2, lambda p: mpf(1), GRID))
controles.append(check("N2 apart near-miss RHS+1/1000 [ERRADO de proposito]",
                       lambda p: (3 * p + 2) / ((p - 1) * (p - 2)),
                       lambda p: -5 / (p - 1) + 8 / (p - 2) + mpf(1) / 1000, APTS))

# --- Claims dinamicamente afirmados pelo motor nos probes ---
claims.append(check("C1 CO-03/TR-PIN-04 sen^2-cos^2 == -cos(2x)",
                    lambda p: sin(p)**2 - cos(p)**2, lambda p: -cos(2 * p), GRID))
claims.append(check("C2 TR-EQ-05 3sen^2+4cos^2 == 4-sen^2",
                    lambda p: 3 * sin(p)**2 + 4 * cos(p)**2, lambda p: 4 - sin(p)**2, GRID))
claims.append(check("C3 TR-EQ-07 (1/2)(sen^2+cos^2) == 1/2",
                    lambda p: (sin(p)**2 + cos(p)**2) / 2, lambda p: mpf(1) / 2, GRID))
claims.append(check("C4 CO-15/CO-21 cosh^2+sinh^2 == cosh(2t)",
                    lambda p: cosh(p)**2 + sinh(p)**2, lambda p: cosh(2 * p), TPTS))
claims.append(check("C5 CO-16 tanh^2 == 1-cosh^-2",
                    lambda p: tanh(p)**2, lambda p: 1 - 1 / cosh(p)**2, TPTS))
claims.append(check("C6 CO-17 sen^2+cos^2+tan^2 == 1+tan^2",
                    lambda p: sin(p)**2 + cos(p)**2 + tan(p)**2,
                    lambda p: 1 + tan(p)**2, [mpf(7) / 10, mpf(3) / 5, mpf(-11) / 7]))
claims.append(check("C7 AP-01 (3x+2)/((x-1)(x-2)) == -5/(x-1)+8/(x-2)",
                    lambda p: (3 * p + 2) / ((p - 1) * (p - 2)),
                    lambda p: -5 / (p - 1) + 8 / (p - 2), APTS))
claims.append(check("C8 AP-05 (x^3+2x+1)/((x-1)(x-2)(x+3)) decomposicao grau 3",
                    lambda p: (p**3 + 2 * p + 1) / ((p - 1) * (p - 2) * (p + 3)),
                    lambda p: -1 / (p - 1) + mpf(13) / 5 / (p - 2) - mpf(8) / 5 / (p + 3), APTS))
claims.append(check("C9 AP-07 x/(x^2-1) == 1/(2(x-1))+1/(2(x+1))",
                    lambda p: p / (p**2 - 1),
                    lambda p: 1 / (2 * (p - 1)) + 1 / (2 * (p + 1)), APTS))
claims.append(check("C10 AP-08 (2x+5)/(x^2+3x+2) == 3/(x+1)-1/(x+2)",
                    lambda p: (2 * p + 5) / (p**2 + 3 * p + 2),
                    lambda p: 3 / (p + 1) - 1 / (p + 2), APTS))
claims.append(check("C11 AP-15 (3x+1)/(2x^2-2) == 2/(2x-2)+1/(2(x+1))",
                    lambda p: (3 * p + 1) / (2 * p**2 - 2),
                    lambda p: 2 / (2 * p - 2) + 1 / (2 * (p + 1)), APTS))
claims.append(check("C12 TR-11 trig_reduce 3sen^2+4cos^2 == 7/2+cos(2x)/2",
                    lambda p: 3 * sin(p)**2 + 4 * cos(p)**2,
                    lambda p: mpf(7) / 2 + cos(2 * p) / 2, GRID))
Y = mpf(4) / 7
claims.append(check("C13 CL-02 collect 2xy+5x+3y == x(2y+5)+3y (y=4/7)",
                    lambda p: 2 * p * Y + 5 * p + 3 * Y,
                    lambda p: p * (2 * Y + 5) + 3 * Y, GRID))

bad_control = any(controles)          # controle passou => verificador quebrado
failed_claims = sum(1 for c in claims if not c)
print(f"\nself-test: controles negativos {'CORRETAMENTE refutados' if not bad_control else 'QUEBRADO!'}")
print(f"claims: {len(claims) - failed_claims}/{len(claims)} PASS")
sys.exit(2 if bad_control else (1 if failed_claims else 0))