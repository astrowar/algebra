# Integration: Remaining 33 Cases — AI Implementation Guide

## 1. Task and scope

Implement the remaining integration families described here in the existing C++ CAS. This is an implementation handoff: inspect the actual repository before choosing class names, files, or public signatures. Reuse existing exact arithmetic, expression analysis, assumptions, differentiation, matching, and integration helpers.

The current capability inventory is user-reported. No production C++ code was compiled or tested while writing this guide. The pseudocode is architectural, not drop-in C++.

Deliver reusable algorithms, not 33 hard-coded input strings. Preserve the identifiers in Section 3 so regressions remain traceable. Add the adversarial tests in Section 12. Do not modify a mathematically correct implementation to reproduce an incorrect expected answer.

Default scope: real variable x and real parameters independent of x. Complex integration and branch semantics are outside this milestone. Every antiderivative is understood locally on open intervals where the original integrand is defined. Append one arbitrary constant C only when formatting the final result.

## 2. Mandatory corrections before implementation

Five expected primitives in the supplied status list are incorrect.

### TBL-027: square root of a quadratic

For Q=x*(2*x+1), use:

```text
F = (4*x+1)*sqrt(Q)/8
    - log(abs(4*x+1+2*sqrt(2)*sqrt(Q)))/(16*sqrt(2))
```

This is real and differentiable on x>0 and x<-1/2. The logarithm argument is nonzero there. The supplied expression with `-asinh(4*x+1)/16` is incorrect. On x>0 an equivalent alternative is `-acosh(4*x+1)/(16*sqrt(2))` for the logarithmic term, up to a constant.

### TBL-067: distinct-frequency product

```text
integrand = sin(2*x)^2*cos(3*x)
F = sin(3*x)/6 - sin(7*x)/28 - sin(x)/4
```

### TBL-069: distinct-frequency product

```text
integrand = cos(2*x)^2*sin(3*x)
F = -cos(3*x)/6 - cos(7*x)/28 + cos(x)/4
```

### TBL-103: polynomial times exponential times sine

```text
integrand = x*exp(x)*sin(x)
F = exp(x)*(x*sin(x)+(1-x)*cos(x))/2
```

### TBL-104: polynomial times exponential times cosine

```text
integrand = x*exp(x)*cos(x)
F = exp(x)*((x-1)*sin(x)+x*cos(x))/2
```

The supplied TBL-104 expression is also incorrect. The previous conversational statement that it was correct is superseded by this correction. Differentiating the supplied expression produces an extra exp(x)*sin(x) term.

## 3. Complete acceptance matrix: 33 original cases

Notation: `log` means natural logarithm. Fractions in tests must be exact rationals. Conditions below specify sufficient real open regions for derivative verification; they do not silently redefine the original domain. A complete result must cover all supported connected components or identify any unresolved region.

### 3.1 Symbolic parameters: 10 cases

All parameters are independent of x.

| ID | Integrand | Reference primitive F | Conditions and exceptional cases |
|---|---|---|---|
| INT-071 | `1/(a*x+b)` | `log(abs(a*x+b))/a` | `a!=0`, `a*x+b!=0`; see INT-080 |
| INT-072 | `exp(a*x+b)` | `exp(a*x+b)/a` | `a!=0`; for `a=0`, use `x*exp(b)` |
| INT-073 | `sin(a*x+b)` | `-cos(a*x+b)/a` | `a!=0`; for `a=0`, use `x*sin(b)` |
| INT-074 | `(a*x+b)^n` | `(a*x+b)^(n+1)/(a*(n+1))` | `a!=0`, `n!=-1`; positive base is sufficient for arbitrary real n; handle integer n more broadly |
| INT-075 | `1/(a*x+b)^2` | `-1/(a*(a*x+b))` | `a!=0`, base nonzero; for `a=0,b!=0`, use `x/b^2` |
| INT-076 | `1/(x^2+a^2)` | `atan(x/a)/a` | real `a!=0`; for `a=0`, use `-1/x`, `x!=0` |
| INT-077 | `1/(a^2-x^2)` | `log(abs((a+x)/(a-x)))/(2*a)` | real `a!=0`, `x!=a`, `x!=-a`; for `a=0`, use `1/x`, `x!=0` |
| INT-078 | `x*log(a*x+b)` | `(x^2-b^2/a^2)*log(a*x+b)/2-x^2/4+b*x/(2*a)` | `a!=0`, base positive; for `a=0,b>0`, use `x^2*log(b)/2` |
| INT-079 | `exp(a*x)*sin(b*x)` | `exp(a*x)*(a*sin(b*x)-b*cos(b*x))/(a^2+b^2)` | real `a^2+b^2!=0`; real `a=b=0` gives zero |
| INT-080 | `1/(a*x+b)` under `a=0` | `x/b` | must also require `b!=0`; `a=b=0` is undefined |

### 3.2 Guarded reductions: 4 cases

| ID | Integrand | Reference primitive F | Preserve |
|---|---|---|---|
| INT-085 | `tan(x)*cos(x)` | `-cos(x)` | `cos(x)!=0` from the original tangent |
| INT-086 | `sin(2*x)/(2*sin(x))` | `sin(x)` | `sin(x)!=0` from the original denominator |
| INT-087 | `sqrt(x^2)` under `x>0` | `x^2/2` | assumption `x>0` |
| INT-088 | `sqrt(x^2)` under `x<0` | `-x^2/2` | assumption `x<0` |

### 3.3 Radicals: 13 cases

| ID | Integrand | Reference primitive F | Verification region |
|---|---|---|---|
| TBL-017 | `sqrt(x-1)` | `2*(x-1)^(3/2)/3` | `x>1` |
| TBL-020 | `x*sqrt(x-1)` | `2*(3*x+2)*(x-1)^(3/2)/15` | `x>1` |
| TBL-023 | `x/sqrt(x+2)` | `2*(x-4)*sqrt(x+2)/3` | `x>-2` |
| TBL-024 | `sqrt(x/(2-x))` | `-sqrt(x*(2-x))+2*asin(sqrt(x/2))` | `0<x<2` |
| TBL-025 | `sqrt(x/(x+2))` | `sqrt(x*(x+2))-2*log(sqrt(x)+sqrt(x+2))` | `x>0`; see negative component below |
| TBL-026 | `x*sqrt(2*x+3)` | `(x-1)*(2*x+3)^(3/2)/5` | `x>-3/2` |
| TBL-027 | `sqrt(x*(2*x+1))` | corrected logarithmic F from Section 2 | `x>0` or `x<-1/2` |
| TBL-029 | `sqrt(x^2+4)` | `x*sqrt(x^2+4)/2+2*asinh(x/2)` | all real x |
| TBL-030 | `sqrt(4-x^2)` | `x*sqrt(4-x^2)/2+2*asin(x/2)` | `-2<x<2` |
| TBL-036 | `x^2/sqrt(x^2+4)` | `x*sqrt(x^2+4)/2-2*asinh(x/2)` | all real x |
| TBL-037 | `sqrt(x^2+2*x+5)` | `(x+1)*sqrt(x^2+2*x+5)/2+2*asinh((x+1)/2)` | all real x |
| TBL-039 | `1/sqrt(x^2+2*x+5)` | `asinh((x+1)/2)` | all real x |
| TBL-040 | `x/sqrt(x^2+2*x+5)` | `sqrt(x^2+2*x+5)-asinh((x+1)/2)` | all real x |

TBL-025 has another open real domain component, x<-2. A suitable primitive there is:

```text
F_negative = -sqrt(x*(x+2)) - acosh(-x-1)
```

Do not use `sqrt(x)*sqrt(x+2)` or the positive-component formula as a real expression on that component. If the API cannot represent a union of conditioned branches, expose partial domain coverage rather than claiming a globally valid real formula.

### 3.4 Distinct trigonometric frequencies: 4 cases

All have real domain R.

| ID | Integrand | Reference primitive F |
|---|---|---|
| TBL-067 | `sin(2*x)^2*cos(3*x)` | `sin(3*x)/6-sin(7*x)/28-sin(x)/4` |
| TBL-069 | `cos(2*x)^2*sin(3*x)` | `-cos(3*x)/6-cos(7*x)/28+cos(x)/4` |
| TBL-071 | `sin(2*x)^2*cos(3*x)^2` | `x/4-sin(4*x)/16+sin(6*x)/24-sin(10*x)/80-sin(2*x)/16` |
| TBL-072 | `sin(2*x)^2*cos(2*x)^2` | `x/8-sin(8*x)/64` |

### 3.5 Triple products: 2 cases

| ID | Integrand | Reference primitive F |
|---|---|---|
| TBL-103 | `x*exp(x)*sin(x)` | `exp(x)*(x*sin(x)+(1-x)*cos(x))/2` |
| TBL-104 | `x*exp(x)*cos(x)` | `exp(x)*((x-1)*sin(x)+x*cos(x))/2` |

## 4. Shared contracts

### 4.1 Constants are expressions independent of x

Never equate `is_number(expr)` with `is_constant_with_respect_to(expr,x)`.

```text
FreeOf(3,x) = true
FreeOf(a,x) = true                 // distinct symbol a
FreeOf(sin(a)+b^2,x) = true
FreeOf(a*x,x) = false
FreeOf(sin(x),x) = false
```

If the language supports user definitions or dependent functions, resolve them consistently. An application `a(x)` is not the independent symbol `a`.

Use exact three-valued proof queries: ProvenTrue, ProvenFalse, Unknown. Unknown is never permission to divide by a parameter.

### 4.2 Result model

Adapt existing types to preserve this information:

```text
IntegrationResult:
    branches: list of (primitive, parameter_guard, x_region)
    original_domain
    unresolved_regions
    status: Complete | Conditional | Partial | Unknown | Undefined
    diagnostic
```

These are semantic roles, not mandatory enum names. A conditionally valid formula must disclose its condition; a generic parameter branch alone does not cover its exceptional values. Undefined means the original expression is not defined on the considered branch, not merely that integration is unsupported.

A primitive may extend beyond the original domain. Keep original restrictions even when the returned expression is entire. Disconnected intervals may have independent constants of integration.

### 4.3 Guard-aware normalization

```text
GuardedRewrite:
    expression
    required_assumptions
    retained_original_domain
    equivalence_status
```

Collect domain constraints before cancellation or eager simplification. For sqrt, denominator, log, and tangent, track real definedness explicitly. A derivative identity proved only on a stricter region must not be promoted to global coverage.

### 4.4 Resource and termination requirements

Pass a shared budget through every nested integration call. Bound expression size, polynomial degree, expanded term count, rewrite steps, parameter branches, recursion depth, and coefficient growth. Cache by expression, variable, assumptions, and domain/policy; a cache keyed only by expression is unsound for INT-087/088.

Use an active-call key to prevent cycles. Every recurrence must reduce a stated degree, exponent, or remaining unmatched structure. Budget exhaustion returns Unknown/Partial with a reason, never a truncated sum presented as complete.

## 5. Symbolic affine substitution

### 5.1 Structural affine extraction

```text
extract_affine(u,x,context):
    p = collect_polynomial_in(u,x,degree_limit=1)
    if p unsupported or degree(p)>1: return NotAffine
    a = coefficient(p,1)
    b = coefficient(p,0)
    require FreeOf(a,x) and FreeOf(b,x)
    verify u == a*x+b using supported exact algebra
    return Affine(a,b)
```

Do not reject symbolic coefficients. Do not accept `sin(x)*x+b` as affine in x. Bounded polynomial collection should recognize reordered and factored equivalents such as `a*(x+1)+b`.

### 5.2 Rule dispatch

```text
integrate_affine_kernel(H(u),x,ctx):
    (a,b) = extract_affine(u,x,ctx)
    branch using prove(a==0,ctx):
        true:
            evaluate H(b) with original domain checks
            if defined: return x*H(b)
            if undefined: return Undefined
            otherwise: return conditional constant result
        false:
            require/record a!=0
            K = primitive_of_kernel(H,t,ctx)
            return K(t -> a*x+b)/a
        unknown:
            retain separate a=0 and a!=0 branches
            or return conditional nonzero branch plus unresolved remainder
```

The kernel primitive already includes its own conditions. For `H(t)=t^n`, first classify n: integer, arbitrary real, or unsupported. For the generic real exponent branch use `t>0`. Split `n=-1` from `n!=-1`. For negative integer exponents exclude zero; for nonnegative integer exponents a zero base is allowed according to the core's power semantics. Do not introduce an unnecessary positive-base guard for all integer powers.

### 5.3 INT-078: logarithm times x

Use u=a*x+b, x=(u-b)/a, dx=du/a:

```text
integral x*log(a*x+b) dx
  = ( integral u*log(u) du - b*integral log(u) du ) / a^2
```

For u>0:

```text
integral log(u) du = u*log(u)-u
integral u*log(u) du = u^2*log(u)/2-u^2/4
```

Substitute back and simplify safely. The expanded reference in the matrix is one valid presentation, not a mandatory string. Handle a=0 separately, requiring b>0 for real log(b).

## 6. Parameterized reciprocal quadratics

For INT-076 and INT-077, specialized exact formulas are enough for this milestone. Under real a!=0, the formulas in the matrix work for either sign of a. Do not unnecessarily require a>0.

```text
integrate_reciprocal_quadratic(kind,a,x,ctx):
    require FreeOf(a,x) and Real(a)
    branch a==0 / a!=0
    if a==0:
        dispatch to signed x^(-2) rule
    otherwise:
        build atan or log-absolute formula
        retain denominator exclusions
```

Never specialize a generic `1/a` result to a=0 afterward. Re-dispatch the original integrand under the stronger assumption.

A future general `1/(A*x^2+B*x+C)` rule must handle A=0 and the discriminant sign. It must not apply an atan formula with a real square root of a negative discriminant expression.

## 7. Guarded trigonometric and square-root reductions

INT-085:

```text
original domain: cos(x)!=0
rewrite tan(x) as sin(x)/cos(x)
cancel cos(x) only while retaining the original exclusion
integrate sin(x) -> -cos(x)
return primitive with cos(x)!=0
```

INT-086:

```text
original domain: sin(x)!=0
rewrite sin(2*x) -> 2*sin(x)*cos(x)
cancel with denominator while retaining sin(x)!=0
integrate cos(x) -> sin(x)
```

INT-087/088: use the real identity sqrt(x^2)=abs(x). Then prove sign from assumptions. If sign is unknown, do not choose x or -x arbitrarily. A useful real primitive without a sign assumption is `x*abs(x)/2`; verify its derivative at zero separately if claiming validity on all R.

Matching must respect repeated bindings and full-match witnesses. AC search finding a useful subexpression does not mean that subexpression is the whole integrand. Partial operand matches require an explicit remaining factor/context.

## 8. Affine radicals and polynomial weights

For `P(x)*(a*x+b)^r`, with polynomial P and exact rational r, use affine substitution when a!=0. This handles numerator roots and reciprocal roots uniformly.

```text
integrate_affine_radical(P,a,b,r,x,ctx):
    handle a=0 separately
    introduce a fresh temporary variable u
    replace x by (u-b)/a in P
    expand only this bounded polynomial
    multiply by u^r/a
    for each term c*u^s:
        require c independent of u
        if s==-1: primitive c*log(abs(u))
        else: primitive c*u^(s+1)/(s+1)
    substitute u=a*x+b
    retain radical and denominator domain constraints
```

Fresh symbols must not capture existing parameters. For fractional powers use a region where the real identities employed are valid. Do not split arbitrary square roots of products or quotients without sign proofs.

This route covers TBL-017,020,023,026. In particular, the simplified TBL-026 coefficient is `(x-1)/5`, not a guessed coefficient based on textual resemblance to TBL-020.

## 9. Quadratic radical engine

### 9.1 Core definitions

Let Q=A*x^2+B*x+C, A!=0, and define J=integral dx/sqrt(Q) on open real intervals Q>0. Reuse the existing denominator-radical backend after completing the square:

```text
h = B/(2*A)
d = C-B^2/(4*A)
y = x+h
Q = A*y^2+d
```

For real numeric coefficients, the following forms cover the basic kernel:

| Conditions | Primitive J |
|---|---|
| A>0,d>0 | `asinh(sqrt(A)*y/sqrt(d))/sqrt(A)` |
| A>0,d<0 | `sign(y)*acosh(sqrt(A)*abs(y)/sqrt(-d))/sqrt(A)` on each Q>0 component |
| A>0,d=0 | `sign(y)*log(abs(y))/sqrt(A)` on y!=0 |
| A<0,d>0 | `asin(sqrt(-A)*y/sqrt(d))/sqrt(-A)` where Q>0 |
| A<0,d<=0 | no open real interval with Q>0 |

`sign(y)` in the table is a component-wise constant under the stated intervals; do not differentiate it as an arbitrary smooth function. Represent explicit y>0/y<0 branches if sign-function support is absent. Symbolic coefficients require proven conditions or guarded branches; otherwise return unresolved.

If A=0, delegate to the affine radical backend. If the polynomial is identically zero, reciprocal square roots are undefined, whereas the numerator square root may be zero everywhere. Distinguish these cases.

### 9.2 Numerator root from the denominator kernel

Differentiate `(2*A*x+B)*sqrt(Q)` and solve for sqrt(Q). This gives:

```text
integral sqrt(Q) dx
  = (2*A*x+B)*sqrt(Q)/(4*A)
    + (4*A*C-B^2)*J/(8*A)
```

Likewise, using Q'=2*A*x+B:

```text
integral x/sqrt(Q) dx = sqrt(Q)/A - B*J/(2*A)
```

For the weighted reciprocal root:

```text
x^2 = (Q-B*x-C)/A
integral x^2/sqrt(Q) dx
  = ( integral sqrt(Q) dx
      - B*integral x/sqrt(Q) dx
      - C*J ) / A
```

These identities cover TBL-027,029,030,036,037,039,040 using one kernel. For TBL-027, equivalent log/acosh results are acceptable after checking their actual regions.

### 9.3 Quotient radicals need sign-aware rewrites

For real x in 0<x<2:

```text
sqrt(x/(2-x)) = x/sqrt(x*(2-x))
```

Integrate the right-hand side using Q=-x^2+2*x. This yields a form equivalent to TBL-024, possibly differing by a constant.

For Q=x*(x+2)>0:

```text
sqrt(x/(x+2)) = abs(x)/sqrt(Q)
```

Therefore use `x/sqrt(Q)` on x>0 and `-x/sqrt(Q)` on x<-2. This is the essential sign distinction for TBL-025. The unguarded rewrite to `x/sqrt(Q)` is incorrect on the negative component.

## 10. Distinct-frequency trigonometric products

Use real, guarded identities with a finite term budget:

```text
sin(u)^2 = (1-cos(2*u))/2
cos(u)^2 = (1+cos(2*u))/2
cos(u)*cos(v) = (cos(u-v)+cos(u+v))/2
sin(u)*sin(v) = (cos(u-v)-cos(u+v))/2
sin(u)*cos(v) = (sin(u+v)+sin(u-v))/2
```

Pipeline:

```text
integrate_trig_product(f,x,ctx):
    recognize supported bounded integer powers and affine arguments
    perform directed power reduction
    distribute within shared term budget
    replace remaining products by sums
    normalize affine arguments and collect equal frequencies
    integrate each sine/cosine term using Section 5
    verify derivative and retain parameter guards
```

This is directed normalization. Do not also run inverse sum-to-product rules in the same loop. Numeric frequencies cover the four original tests. Symbolic frequencies need separate zero-frequency branches.

A stable kernel abstraction is:

```text
CosIntegral(w,p,x):
    w=0 -> x*cos(p)
    w!=0 -> sin(w*x+p)/w

SinIntegral(w,p,x):
    w=0 -> x*sin(p)
    w!=0 -> -cos(w*x+p)/w
```

Thus resonances such as a=b or 2*a=b are handled by ordinary affine-kernel dispatch, not division by zero followed by a repair. Test both identical and opposite frequencies.

## 11. Polynomial-exponential-trigonometric products

### 11.1 General form

Support:

```text
f = exp(a*x) * (P(x)*sin(b*x) + Q(x)*cos(b*x))
```

P and Q are bounded-degree polynomials in x with coefficients independent of x. A missing sine or cosine component is the zero polynomial. Do not confuse polynomial Q here with the quadratic Q in Section 9.

Seek:

```text
F = exp(a*x) * (U(x)*sin(b*x) + V(x)*cos(b*x))
```

Differentiation gives the exact coefficient equations:

```text
U' + a*U - b*V = P
V' + b*U + a*V = Q
```

### 11.2 Descending coefficient algorithm

Let degree bound d=max(degree(P),degree(Q)); use U,V of degree at most d. Define u[d+1]=v[d+1]=0 and D=a^2+b^2.

```text
integrate_poly_exp_trig(P,Q,a,b,x,ctx):
    require a,b real and independent of x
    if b==0 is proved:
        sine component is zero
        integrate exp(a*x)*Q(x) with polynomial-exponential rule
    otherwise or if b is unknown:
        branch on D==0 / D!=0

    on D!=0:
        for k from d down to 0:
            r = P[k] - (k+1)*u[k+1]
            s = Q[k] - (k+1)*v[k+1]
            u[k] = (a*r+b*s)/D
            v[k] = (-b*r+a*s)/D
        U = sum u[k]*x^k
        V = sum v[k]*x^k
        verify both polynomial coefficient equations exactly
        return exp(a*x)*(U*sin(b*x)+V*cos(b*x))

    on D==0 over reals:
        a=b=0
        original f reduces to Q(x)
        integrate Q polynomially
```

The b=0 shortcut also requires handling a=0; it must not divide by a blindly. If b is unknown, the D!=0 route already supports b=0,a!=0 without a separate branch. Do not apply the real implication D=0 => a=b=0 in a complex domain.

For INT-079, P=1,Q=0,d=0. For TBL-103, P=x,Q=0. For TBL-104, P=0,Q=x. The same method supports x^5*exp(a*x)*sin(b*x) without five recursive integration-by-parts calls.

A constant phase in the exponential can be retained as an independent prefactor under real semantics. Trigonometric phases can be handled by the same derivative system for a shared phase, or decomposed into sine/cosine components. Do not add phase decomposition beyond budget.

## 12. Additional adversarial acceptance tests

These supplement, rather than replace, the 33 original cases. Do not accept exact string comparison as the only oracle.

| ID | Test | Expected behavior |
|---|---|---|
| ADV-01 | `1/(a*x+b)` with `a=0,b=2` | primitive x/2 |
| ADV-02 | same with `a=0,b=0` | undefined branch; no x/0 |
| ADV-03 | `exp(a*x+b)` with `a=0` | x*exp(b) |
| ADV-04 | `sin(a*x+b)` with `a=0` | x*sin(b), including nonzero phase |
| ADV-05 | `(a*x+b)^n` with n=-1 | logarithmic branch, not division by n+1 |
| ADV-06 | same with a=0,b=2,n=3 | 8*x |
| ADV-07 | same with a=0,b=0,n=-2 | undefined |
| ADV-08 | affine power with real n unknown | positive-base condition disclosed; no unjustified global real claim |
| ADV-09 | `1/(x^2+a^2)` with a=-2 | correct derivative on all R |
| ADV-10 | same with a=0 | -1/x, x!=0 |
| ADV-11 | `1/(a^2-x^2)` with a=0 | 1/x, x!=0 |
| ADV-12 | `x*log(a*x+b)` with a=0,b=2 | x^2*log(2)/2 |
| ADV-13 | same with a=0,b=-2 | no real logarithm branch |
| ADV-14 | coefficient `a=sin(c)+d^2` independent of x | accepted conditionally as a coefficient |
| ADV-15 | coefficient expression sin(x) | not treated as independent of x |
| ADV-16 | tan(x)*cos(x) | original poles remain excluded after integration |
| ADV-17 | sin(2*x)/(2*sin(x)) | x=k*pi remains excluded |
| ADV-18 | sqrt(x^2), no sign assumption | do not return x^2/2 unconditionally |
| ADV-19 | integrate sqrt(x^2) twice with opposite assumptions | cache must not leak the positive branch into the negative branch |
| ADV-20 | TBL-025 at x=-3 | verify negative-component formula; reject positive-component real expression |
| ADV-21 | TBL-027 on x>0 and x<-1/2 | both components differentiate correctly |
| ADV-22 | sqrt((x+1)^2) | handle discriminant-zero quadratic without log(0) artifacts |
| ADV-23 | `1/sqrt(-(x+1)^2-1)` | no open real domain; not a real asin answer |
| ADV-24 | TBL-024 at x=1 | regular interior point even if an alternate primitive representation has a removable singularity |
| ADV-25 | sin(a*x)^2*cos(b*x), b=2*a, a!=0 | resonant frequency zero handled before division |
| ADV-26 | sin(a*x)^2*cos(a*x) | equivalent to sin(a*x)^3/(3*a), a!=0 |
| ADV-27 | sin(a*x)^2*cos(a*x)^2 | x/8-sin(4*a*x)/(32*a), a!=0 |
| ADV-28 | symbolic frequencies a=-b | handle opposite-frequency resonance |
| ADV-29 | exp(a*x)*sin(b*x), a=b=0 | zero primitive |
| ADV-30 | x*exp(a*x)*cos(b*x), a=b=0 | x^2/2 |
| ADV-31 | x^2*exp(x)*sin(x) | polynomial coefficient method; derivative equals integrand |
| ADV-32 | x^2*exp(x)*cos(x) | same backend, cosine target |
| ADV-33 | polynomial-exp-trig with symbolic a,b | denominator guard D!=0 retained or exceptional branch covered |
| ADV-34 | complex a=1,b=i | real D=0 inference forbidden; reject/dispatch outside milestone |
| ADV-35 | trig normalization forced over term budget | Unknown/Partial; never a truncated primitive marked complete |
| ADV-36 | integrate `a*(x+1)+b` as an affine argument | collect affine structure instead of requiring one printed arrangement |
| ADV-37 | external variable named u already present | affine substitution introduces a fresh symbol |
| ADV-38 | equivalent expressions reordered under AC | same mathematical result and guards |
| ADV-39 | numerically sample a primitive outside its guard | test harness refuses to use it as a valid comparison |
| ADV-40 | corrected and formerly supplied TBL-103 outputs | corrected output passes derivative test; old output fails |

## 13. Test oracle and verification protocol

### 13.1 Exact derivative validation

For each branch (F,guard,region):

```text
residual = derivative(F,x) - original_integrand
prove residual == 0 under guard AND region AND original_domain
```

Teach the verifier the real local derivative `d(log(abs(u)))/dx=u'/u` for u!=0. Merely differentiating log and abs independently may obscure this result. Also support exact rational coefficients, affine chain rules, trig identities, and the signs required by sqrt simplification.

An inconclusive equality checker is not proof that the primitive is wrong. Store an explicit Unknown verification outcome and improve the relevant verifier or compare a justified normal form. Never weaken a mathematical test solely to hide verifier limitations.

### 13.2 Domain and coverage assertions

Test original integrand definedness separately from derivative equality. Assert retained exclusions for INT-085/086 even though their primitives are entire. Check both signs of symbolic parameters where supported, and both connected radical components when claimed.

Closed endpoints where a numerator root is defined need separate treatment from open-interval differentiation. Do not claim that Q>0 is the entire original domain for a numerator sqrt(Q), which may also be defined at Q=0. Record open regions as derivative-valid interiors; extend by continuity only when justified.

### 13.3 Numerical cross-checks

Use numerical derivative or direct derivative evaluation at several interior points as a secondary regression aid. Avoid poles and branch endpoints, use adequate precision and scaled tolerances, and test multiple nonzero parameter assignments of different signs. Numerical samples alone do not prove a symbolic parameter identity or complete domain coverage.

Reference primitives may differ by constants separately on disconnected components. Compare derivatives and domain behavior rather than requiring F_reference==F_engine globally.

### 13.4 Explicit termination and negative tests

Run branch limits, expression limits, and repeated-call cache tests. Verify unsupported inputs return a typed unresolved result. Preserve previously passing integration tests; do not add a generic simplification pass that changes their domains silently.

## 14. Implementation sequence and completion criteria

1. Inspect existing repository APIs and reproduce the current failures. Correct the five reference answers first.
2. Add or reuse FreeOf, tri-state proofs, original-domain collection, conditional results, and assumption-sensitive caching.
3. Generalize affine extraction and kernel rules to symbolic coefficients. Implement parameter-degenerate branches.
4. Add reciprocal-quadratic parameter rules and affine log integration by parts.
5. Add guarded trig cancellation and real sqrt-square sign reduction.
6. Add bounded affine-radical substitution.
7. Reuse reciprocal quadratic radicals to implement numerator and weighted radical formulas; cover TBL-025's negative component explicitly.
8. Add bounded directed trig normalization with zero-frequency dispatch.
9. Add descending polynomial-exponential-trigonometric coefficients.
10. Run all original 33 cases, the 40 adversarial requirements, and existing regression tests. Report which exact and domain checks are implemented, passed, failed, or unresolved.

Completion requires correct primitives, justified parameter guards, original-domain preservation, declared component coverage, and bounded termination. A conditional generic answer may be useful, but must not be reported as full support for exceptional parameters it leaves unresolved.

## 15. Source and attribution

The 33-case inventory comes from the user's current implementation status. Mathematical formulas, corrections, pseudocode, and additional test requirements in this document are independently developed implementation guidance.

The user's external table is a supplementary catalog, not an authoritative test oracle: [Table of Integrals, hosted by TOBB ETU](https://matservis.etu.edu.tr/mat202/integral-table.pdf). It was inspected earlier in this conversation and contains errors and omitted conditions. Its TBL numbers are retained for traceability; do not import formulas automatically without derivative and domain validation.

## 16. Validation performed for this handoff

All 33 matrix primitives passed numerical finite-difference derivative spot checks at interior real points after correcting the reference errors. The additional negative-component TBL-025 primitive also passed a spot check. These are secondary checks, not symbolic proofs, exhaustive parameter verification, or execution of the production C++ integrator. The 40 adversarial tests are requirements for the implementation, not claimed passing tests.
