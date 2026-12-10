# Pseudocode for the 65 Remaining Integration Cases

## 1. Scope, evidence and implementation instructions

This English handoff targets the 65 unresolved elementary queries in `Integration_Core_100_Challenging_Tests.md`, using the reported result of 25 passing elementary cases out of 90. INT-091..INT-100 are separate scope controls, not part of these 65.

This document specifies algorithms and tests; it is not implemented C++ and is not evidence that the production integrator has executed them. Inspect the repository before adding code. Reuse existing matching, derivative, polynomial, rational, conditions, budget and integration-result components. Do not create parallel implementations solely because their existing names differ.

The earlier failure classification mixed algorithm families and had incorrect per-row counts. The following primary ownership is exhaustive and disjoint; several cases may also be solved by secondary methods.

| Primary family | Pending IDs | Count |
| --- | --- | ---: |
| S: generalized derivative substitution | 005, 006, 010, 039, 041–045, 047, 048, 050, 059–061, 063–065, 067–070 | 22 |
| R: rational functions over Q(x) | 011–014, 016–020 | 9 |
| P: parts and finite cyclic families | 021–030 | 10 |
| K: real radical kernels/substitutions | 051, 053–058 | 7 |
| A: parameterized rules and exceptional branches | 071–080 | 10 |
| D: original-domain preservation and sign branches | 081–083, 085–088 | 7 |
| **Total** | **65 distinct IDs** | **65** |

Do not hardcode integration behavior by test ID. IDs identify fixtures; dispatch must depend on expression structure and mathematical preconditions. Do not match only the printed input strings.

Important corrections to the earlier classification:

- INT-005, 006 and 010 are substitution problems, not partial-fraction problems.
- INT-039 is a logarithmic derivative with a negative inner derivative, close to passing INT-040.
- INT-063 is the negative cosine-argument counterpart of passing INT-062.
- INT-017/018 are inverse-tangent quadratic forms; INT-019/020 involve repeated quadratic factors.
- INT-061 is nested polynomial/trigonometric composition, not a radical kernel.
- INT-071..080 concern affine parameters, quadratic forms and exponential/trig parameters, not the unrelated generic family 1/(x^n+1).

## 2. Mathematical contract and shared result types

All integration variables and parameters are real in this scope. Parameters are constant with respect to x unless stated otherwise. Return one primitive representative, without inserting a literal C into Expr.

A candidate F is valid on a declared nonempty open region R when:

```text
R is within the original integrand's defined set;
F is defined and differentiable on R;
dF/dx = original_integrand on R.
```

The primitive may be defined at more points than the original integrand. Returning F does not erase the original restrictions. A narrower sufficient region is permitted only with explicit conditional coverage; do not describe it as full original-domain coverage.

Use outcomes equivalent to:

```text
Attempt = NotApplicable
        | Candidate(F, conditions, evidence, coverage)
        | Incomplete(reason)

reason = ResourceLimit | ArithmeticOverflow | UnsupportedExpression
       | UnsupportedSemantics | InvalidContext | ValidationInconclusive
```

NotApplicable means this method did not establish a candidate. It does not prove that no primitive exists. Resource exhaustion is not a structural mismatch. A symbolic guard that is Unknown is not permission to apply a rule.

Maintain one request state:

```text
RequestState:
    immutable original_integrand
    integration_variable
    validated context
    original_domain_information
    shared resource_budget
    active_attempt_keys
    memoized confirmed results, if supported
    optional bounded trace
```

Use a fresh-symbol facility for temporary substitution variables. Never choose an ordinary user name such as u without checking freshness. Integral queries are binders/query types, not generic Apply("integral",...) expressions.

## 3. Top-level dispatch

The ordering below prioritizes cheap rules and current near misses. It does not require every method to run on every expression.

```text
INTEGRATE(f, x, context, state):
    preflight f and context before unsafe recursive work
    if context contradictory: return Incomplete(InvalidContext)
    if exact mode and f contains Real: return Incomplete(UnsupportedSemantics)
    preserve domain of ORIGINAL f before algebraic reduction

    if Independent(f,x):
        return CHECK_CANDIDATE(f*x, original_domain, constant_rule)

    if f is Add/Sub/Neg:
        recursively integrate children under the SAME budget
        reconstruct signs exactly
        return complete or explicitly partial result
        // do not mark a partially solved sum Complete

    key = semantic_key(f,x,context,method_profile)
    if key already active: return NotApplicable for this recursive route
    enter key using an RAII/scoped active-set guard

    try audited normalization with provenance and original guards
    for method in [basic_table, parameterized_affine,
                   generalized_substitution, rational_Qx,
                   real_radical_kernels, finite_parts,
                   audited_domain_reduction]:
        charge method admission
        result = method(...)
        if result is Incomplete(ResourceLimit/ArithmeticOverflow):
            preserve any confirmed partial result and report the refusal
        if result is Candidate:
            checked = CHECK_CANDIDATE(result, original f, context, state)
            if checked valid: return checked
            if invalid: reject candidate; diagnose or continue safely
            if inconclusive: keep uncertainty explicit; do not promote to proof
    return Unevaluated/NotApplicable with an actionable reason
```

If a domain reduction would expose a cheap case, it may be scheduled earlier. Never send unguarded legacy simplify output into the integrator as if it were the original query.

### Candidate checking

```text
CHECK_CANDIDATE(F, f_original, supplied_conditions, evidence, state):
    verify conditions consistent with caller's context
    construct/validate the declared region R
    prove original input is defined throughout R
    prove F is defined and differentiable throughout R
    obtain derivative using an audited derivative path
    prove derivative(F) = f_original throughout R
        by checked rule composition or exact symbolic identity
    determine whether R covers all requested original-domain components
    return validated candidate with accurate coverage and evidence status
```

A CommonDomain equality of derivative(F) and f is not sufficient by itself: separately establish that R lies in both defined/differentiability regions. Conversely, demanding that F and f have identical domains is too strong and is not the primitive contract.

## 4. The main reusable fix: signed exact proportionality

Many missing cases are not missing integration techniques. They require recognizing that the multiplier is a signed exact multiple of the derivative of a captured argument.

### 4.1 Definition

Given target A and expected derivative-containing shape B, find c such that:

```text
A = c * B on the original validity region;
c is independent of x;
all conditions needed for c are proved or explicitly returned.
```

Negative constants, exact rational constants and grouped products must work. Never compare only one factor, a coefficient's absolute value, or a numerical sample.

### 4.2 Algorithm

```text
EXACT_PROPORTIONAL(A, B, x, state):
    if B is identically zero under context: return NotApplicable
    try bounded exact polynomial/rational extraction
        treating identical supported functional subexpressions as opaque atoms
    if extraction unsupported: try a bounded registered rewrite route
    if both forms available:
        discover a candidate coefficient c by exact algebra
        prove Independent(c,x)
        verify the FULL identity A = c*B by cross multiplication/checker
        verify/provide any parameter-denominator guards in c
        return c and evidence
    return NotApplicable or Incomplete(actual refusal reason)
```

For plain polynomial maps, proportionality can use a common nonzero coefficient to propose c and then compare every coefficient of A-c*B exactly. For rational forms A=Na/Da and B=Nb/Db, verify Na*Db = c*Nb*Da with overflow and size checks. A failed extraction is not a zero polynomial.

Opaque atom keys require structural/AC comparison after hash lookup. They do not make sin, cos or exp algebraically independent truths in every operation; they are a safe representation for verifying identities that require only rational algebra. Additional relations need registered checked rewrites.

### 4.3 Do not introduce g' != 0

The formal ratio f/g' may be useful to discover a substitution, but division by g' is not part of the returned primitive or a justification for excluding its zeros.

Example: f=2*x*cos(x^2), g=x^2. Discovering cos(g) by canceling 2*x does not justify adding x!=0. The final composed primitive sin(x^2) is differentiable at zero and its derivative equals f there.

A discovery-stage cancellation must be followed by verification of the undivided identity f=c*g'*K(g) and candidate differentiability on the original region. If only a local comparison with extra exclusions is available, do not claim full coverage.

### 4.4 Immediate regression targets

```text
INT-039: g = 2+cos(x)
    g' = -sin(x)
    f = (-1)*g'/g
    F = -log(g)  // g is strictly positive

INT-063: g = cos(x)
    g' = -sin(x)
    f = (-1)*g'/(1+g^2)
    F = -atan(g)
```

If the positive counterparts already pass, inspect coefficient/sign handling before adding new hardcoded trigonometric rules.

## 5. S: generalized derivative substitution

### 5.1 Candidate inner expressions

Do not enumerate arbitrary expressions. Build a deterministic bounded list from useful subexpressions of f:

- Arguments of registered Apply nodes.
- Bases and selected complete powers.
- Denominators and denominator factors.
- Arguments of sqrt and log.
- Repeated composite subexpressions.
- x itself as a fallback for a kernel lookup.

Include nested candidates, not just the innermost variable. Rank by structural relevance and size; use a stable tie-break. Deduplicate structurally/AC as appropriate, never by hash alone. Bound candidates, differentiation work, normalization and recursion depth.

### 5.2 Kernel representation

A kernel record contains a scalar-variable integrand K(t), its primitive J(t), domain/differentiability requirements, a matcher/constructor, and checked derivative evidence.

Start with:

| K(t) | J(t) | Required real region |
| --- | --- | --- |
| 1/t | log(abs(t)) | t!=0 |
| t^m, integer m!=-1 | t^(m+1)/(m+1) | Preserve power domain; exclude t=0 for negative m |
| t^(-1/2), interpreted as 1/sqrt(t) | 2*sqrt(t) | t>0 |
| exp(t) | exp(t) | All real t |
| sin(t) | -cos(t) | All real t |
| cos(t) | sin(t) | All real t |
| 1/(1+t^2) | atan(t) | All real t |
| 1/sqrt(1-t^2) | asin(t) | -1<t<1 |
| 1/sqrt(1+t^2) | log(t+sqrt(1+t^2)) | All real t |
| 1/(t*log(t)) | log(abs(log(t))) | t>0 and t!=1 |

The last kernel can instead be solved by a second substitution; it is not mandatory as a separate table entry. Logarithms can use log(t) rather than log(abs(t)) when positivity is proved.

### 5.3 Main substitution algorithm

```text
TRY_SUBSTITUTION(f, x, state):
    for g in bounded_inner_candidates(f):
        dg = audited_derivative(g,x)
        if dg is identically zero: continue

        for kernel in relevant_kernel_index(f,g):
            // Construct a complete expected differential, not a partial factor hit.
            expected = dg * kernel.K(g)
            expected = bounded_audited_normalize(expected)
            c = EXACT_PROPORTIONAL(f, expected, x, state)
            if c not established: continue

            requirements = kernel.requirements after t:=g
            prove requirements on requested region or return explicit conditions
            F = c * kernel.J(g)
            verify original guards and the complete derivative identity
            if valid: return Candidate(F,...)

        // Optional extension: recover a nontrivial rational K(t).
        k = TRY_REWRITE_DIFFERENTIAL_AS_RATIONAL_IN_G(f,dg,g)
        if k established:
            J = INTEGRATE_RATIONAL_IN_FRESH_VARIABLE(k)
            F = substitute_fresh_variable(J,g)
            verify the undivided composed identity and domain coverage
            if valid: return Candidate(F,...)
    return NotApplicable
```

The optional rational differential recovery is a formal discovery step. It must prove that the recovered expression contains only the fresh t and parameters independent of x. If residual x remains, do not pretend a substitution succeeded.

Do not repeatedly substitute a textual name inside a captured tree. Use typed simultaneous substitution. The choice of g need not be invertible; no inverse or branch choice is required for direct composition recognition.

### 5.4 Specific missing-case routes

| IDs | Inner expression g | Useful outer kernel |
| --- | --- | --- |
| 005 | sin(x^2) | exp(g), c=1 |
| 006 | 1+sin(x)^2 | 1/g, c=1/2 |
| 010 | (x^2+x+1)^2 | exp(g), c=1/2 |
| 039 | 2+cos(x) | 1/g, c=-1 |
| 041 | log(x) | 1/g |
| 042 | log(x) | sin(g) |
| 043 | log(x) | g^2 |
| 044 | log(x) | g^(-2) |
| 045 | log(log(x)) | 1/g |
| 047 | exp(x) | 1/(1+g^2) |
| 048 | exp(x) | 1/sqrt(1-g^2) |
| 050 | 1+exp(x^2) | 1/g, c=1/2 |
| 059 | atan(x) | 1/g |
| 060 | atan(x) | g |
| 061 | (x^2+x)^2 | sin(g), c=1/2 |
| 063 | cos(x) | 1/(1+g^2), c=-1 |
| 064 | log(x) | 1/(1+g^2) |
| 065 | 1+log(x)^2 | g^(-1/2), c=1/2 |
| 067 | sin(x^3-x) | exp(g) |
| 068 | log(1+x^2) | 1/g |
| 069 | 1+sqrt(1+x^2) | 1/g |
| 070 | atan(x^2) | g^2 |

The half-power row uses an audited real-root interpretation, not an unrestricted symbolic power identity.

### 5.5 Necessary preprocessing: INT-047 and INT-048

Their inputs contain exp(2*x), while the expected kernels contain exp(x)^2. Rational algebra over opaque atoms alone will not equate them.

Register a bounded, directed exact-real identity:

```text
exp(2*u) <-> exp(u)^2
```

Use it in a candidate-local common representation, not as two global opposing rules that can loop. Prove exact-real semantics and preserve conditions. Never extend this license to arbitrary complex power/log rules.

For INT-048, x<0 implies 0<exp(x)<1. Use a registered exponential sign/monotonicity fact or retain a sufficient explicit condition with honest conditional coverage. Do not ignore asin's or the square root's region.

## 6. R: rational integration over Q(x)

### 6.1 Boundary of support

The initial backend accepts exact rational coefficients and one integration variable. Other free symbols do not automatically belong to Q(x); route parameterized cases to explicit guarded formulas or a later coefficient-field extension.

Preserve the original denominator restrictions before reducing the fraction. A reduced rational function can have fewer poles than the original AST.

### 6.2 Backend algorithm

```text
INTEGRATE_RATIONAL_QX(f,x,state):
    form = checked_extract_rational(f,x)
    if unsupported/overflow/budget refusal: return appropriate outcome
    N,D = form
    if D is identically zero: refuse undefined input
    save original-domain obligations

    gcd_result = checked_gcd(N,D)
    if gcd_result completed:
        divide out the confirmed common factor
        retain canceled-factor restrictions
    else:
        do not call inputs coprime
        continue without reduction only if the next algorithm supports it safely
        otherwise report the actual refusal

    (Q,R) = checked_polynomial_division(N,D)
    verify N = Q*D + R
    F_polynomial = exact_termwise_integral(Q)
    if R==0: return checked F_polynomial with original guards

    factors = bounded_supported_factorization(D)
    require exact recomposition D = c * product(q_i^m_i)
    require distinct q_i pairwise coprime, or merge/re-factor overlaps
    supported q_i: rational linear or quadratic factors
    if unsupported residual factor remains: return Partial/NotApplicable honestly

    construct partial-fraction ansatz:
        sum over i and j=1..m_i of A_ij(x)/q_i(x)^j
        degree(A_ij) < degree(q_i)
    clear denominators and compare exact polynomial coefficients
    solve the exact linear coefficient system under bounds
    verify the reconstructed FULL rational identity

    integrate each term using the linear/quadratic routines below
    return F_polynomial + sum(primitives), with all original guards
```

Reuse the existing corrected `apart` and division implementations if they expose these capabilities. Do not discard numeric denominator content or polynomial quotient; those were previously identified defect classes.

### 6.3 Linear factors

```text
integral C/(alpha*x+beta)^j dx, alpha!=0:
    if j==1: (C/alpha)*log(abs(alpha*x+beta))
    else: C*(alpha*x+beta)^(1-j)/(alpha*(1-j))
```

C, alpha and beta are exact rational in this backend. Preserve alpha*x+beta!=0 where the original denominator requires it.

INT-013 and INT-014 require all multiplicities. For INT-014, factor `(x^2-1)^2` as `(x-1)^2*(x+1)^2`; linear-factor primitives suffice after decomposition.

### 6.4 Quadratic factors and repeated powers

For `(A*x+B)/q(x)^j`, q=alpha*x^2+beta*x+gamma:

```text
lambda = A/(2*alpha)
mu = B-lambda*beta
A*x+B = lambda*q'(x)+mu

if j==1:
    primitive_derivative_part = lambda*log(abs(q))
else:
    primitive_derivative_part = lambda*q^(1-j)/(1-j)

remaining primitive = mu * INTEGRATE_INVERSE_QUADRATIC_POWER(q,j)
```

For a quadratic with negative discriminant, complete the square:

```text
t = x + beta/(2*alpha)
s2 = (4*alpha*gamma-beta^2)/(4*alpha^2) > 0
q = alpha*(t^2+s2)
s = positive_sqrt(s2)
```

Define J_m(t)=integral 1/(t^2+s^2)^m dt:

```text
J_1(t) = atan(t/s)/s

J_m(t) = t/[2*s^2*(m-1)*(t^2+s^2)^(m-1)]
       + (2*m-3)/[2*s^2*(m-1)] * J_(m-1)(t), m>=2

integral q^(-m) dx = alpha^(-m) * J_m(t)
```

Check recurrence arithmetic exactly and bound m. Preserve the sign/scale alpha^(-m). This closes INT-019/020 without a general special-function algorithm.

For discriminant zero, reduce to a repeated linear factor. For positive discriminant, use supported real linear factors or an audited log formula; if exact algebraic coefficients are not represented safely, return an explicit unsupported result rather than approximate roots.

### 6.5 Case routing

- INT-011/012/016: polynomial division first, then simple rational terms.
- INT-013: three simple linear factors.
- INT-014: repeated linear factors after factoring x^2-1.
- INT-017: inverse quadratic x^2+4.
- INT-018: complete square `(x+1)^2+4`.
- INT-019/020: repeated irreducible quadratic recurrence.

## 7. P: integration by parts with guaranteed progress

Do not implement unrestricted “try parts in every possible way”. Begin with finite families, each with a decreasing measure. Arbitrary recursive parts easily creates cycles or combinatorial searches.

### 7.1 Polynomial times exp/sin/cos

For a polynomial P(x) of degree m and affine argument a*x+b, require a!=0. The initial nonparameter backend may restrict a,b to rationals.

```text
PARTS_POLY_EXP(P,a,b):
    if a==0: integrate P*exp(b) as polynomial times constant
    S = 0
    D = P
    sign = +1
    for k=0..degree(P):
        S += sign * D / a^(k+1)
        D = derivative_polynomial(D)
        sign = -sign
    return exp(a*x+b)*S
```

For sine and cosine:

```text
I_s(P) = -P*cos(a*x+b)/a + I_c(P')/a
I_c(P) =  P*sin(a*x+b)/a - I_s(P')/a
I_s(0)=I_c(0)=0
```

Each recursive step reduces the polynomial degree. Implement iteratively if convenient. INT-021, 023 and 024 are covered. Do not apply this family when P contains an unclassified x-dependent function.

### 7.2 Logarithms and atan: parts followed by rational integration

```text
PARTS_POLY_FUNCTION(P, H):
    require P polynomial and H in supported [log(affine), atan(affine)]
    V = exact_polynomial_integral(P)
    dH = audited_derivative(H)
    remainder = bounded_normalize(V*dH)
    require remainder belongs to supported rational backend
    R = integrate_rational(remainder)
    return V*H - R
```

Use the original log domain, not only the rational remainder's domain. This covers INT-026, 028, 029 and 030; INT-078 can use a guarded parameter-specific version later.

For INT-025, P=x^-2 is not polynomial. Use the explicit supported monomial extension:

```text
integral x^m*log(x) dx, x>0:
    if m == -1: log(x)^2/2
    else: x^(m+1)*(log(x)/(m+1)-1/(m+1)^2)
```

Start with literal integer m and checked m+1 arithmetic. This extension covers INT-025 with m=-2 and INT-028 with m=2.

### 7.3 Powers of log

For nonnegative integer k:

```text
L_0(x) = x
L_k(x) = x*log(x)^k - k*L_(k-1)(x), x>0
```

The measure k strictly decreases. INT-027 uses k=2. Do not recurse on symbolic unknown k without a proven terminating recurrence and supported arithmetic.

### 7.4 Cyclic exp times trig

INT-022 is not handled by decreasing polynomial degree. Use the finite closed family, or solve its two-equation relation exactly:

```text
integral exp(a*x)*sin(b*x) dx
    = exp(a*x)*(a*sin(b*x)-b*cos(b*x))/(a^2+b^2)

integral exp(a*x)*cos(b*x) dx
    = exp(a*x)*(a*cos(b*x)+b*sin(b*x))/(a^2+b^2)
```

Require real constant a,b and a^2+b^2>0. For INT-022 use a=2,b=3. For a=b=0, integrate the resulting constant separately; do not divide by zero. These formulas also support INT-079.

Do not implement cyclic parts by repeatedly calling the same integration request until the stack or budget runs out.

## 8. K: real radical kernels and substitutions

### 8.1 Base kernel table

Let c be a proven positive real constant independent of x, and t the kernel variable.

| Integrand in t | Primitive | Region |
| --- | --- | --- |
| 1/sqrt(c^2-t^2) | asin(t/c) | -c<t<c |
| 1/sqrt(t^2+c^2) | log(t+sqrt(t^2+c^2)) | all real t |
| sqrt(1-t^2) | (t*sqrt(1-t^2)+asin(t))/2 | -1<t<1 |
| t^2/sqrt(1-t^2) | (asin(t)-t*sqrt(1-t^2))/2 | -1<t<1 |
| 1/[t*sqrt(t^2-1)] | acos(1/t) | t>1 |

The last row is branch-specific. Do not silently extend that exact primitive to t<-1. The positive-sqrt convention and logarithm argument positivity are part of the rule justification.

INT-051 uses c=2; INT-053 uses c=2 in the positive quadratic form; INT-056/057/058 use the remaining explicit kernels.

### 8.2 sqrt(x) substitution for INT-054/055

A dedicated change of variable is acceptable because the declared region is x>0:

```text
u = sqrt(x), so x=u^2 and dx=2*u du, with u>0

INT-054:
    sqrt(x)/(1+x) dx -> 2*u^2/(1+u^2) du
    rational backend -> 2*u-2*atan(u)
    substitute u=sqrt(x)

INT-055:
    1/[sqrt(x)*(1+x)] dx -> 2/(1+u^2) du
    rational backend -> 2*atan(u)
    substitute u=sqrt(x)
```

This is an explicitly justified variable change with a chosen positive branch. It is not a general permission to replace x by u^2 or invert arbitrary candidates. INT-054's declared open region excludes x=0 even though the original integrand has a boundary value there; report local/conditional coverage accordingly.

## 9. A: parameterized formulas and branch dispatch

Parameterized matching and mathematical eligibility are separate. A capture such as a=x is a valid raw match for some patterns but is not a constant slope.

```text
MATCH_AFFINE(g,x):
    obtain candidate g = a*x+b using typed matching or polynomial degree-1 extraction
    prove Independent(a,x) and Independent(b,x)
    prove/check exact identity g=a*x+b
    return a,b without assuming a!=0
```

Use three-way guard results, not booleans pretending that an unknown parameter is nonzero.

```text
TRY_AFFINE_FAMILY(f,x,context):
    match the supported outer function and affine argument
    obtain a,b
    if context proves a==0:
        specialize the ORIGINAL integrand with a=0
        integrate the resulting constant if defined
        preserve parameter-domain restrictions
    else if context proves a!=0:
        apply the corresponding checked nondegenerate formula
    else:
        return conditional formula with a!=0 if API supports it,
        or an honest unresolved result
        // complete piecewise results require separately justified branches
```

### Parameterized formula table

| IDs | Formula/decision |
| --- | --- |
| 071 | integral 1/(a*x+b) = log(abs(a*x+b))/a; a!=0 and a*x+b!=0 |
| 072 | integral exp(a*x+b) = exp(a*x+b)/a; a!=0 |
| 073 | integral sin(a*x+b) = -cos(a*x+b)/a; a!=0 |
| 074 | integral (a*x+b)^n = (a*x+b)^(n+1)/(a*(n+1)); a!=0, integer n>=1 |
| 075 | integral 1/(a*x+b)^2 = -1/(a*(a*x+b)); a!=0 and a*x+b!=0 |
| 076 | integral 1/(x^2+a^2) = atan(x/a)/a; sufficient regime a>0 |
| 077 | integral 1/(a^2-x^2) = log(abs((a+x)/(a-x)))/(2*a); a>0, x!=±a |
| 078 | parts for x*log(a*x+b); a!=0 and a*x+b>0 |
| 079 | exp(a*x)*sin(b*x) finite cyclic family; a^2+b^2>0 |
| 080 | specialize 1/(a*x+b) with a=0,b!=0; primitive x/b |

For INT-078, use the checked explicit result:

```text
F = (x^2-b^2/a^2)*log(a*x+b)/2 - x^2/4 + b*x/(2*a)
```

Alternatively derive it through parameterized rational parts if that coefficient field is genuinely supported. Do not route it to a Q(x)-only backend and silently treat a,b as numeric rationals.

### Degenerate branches requiring tests

- INT-071/072/073/075 with a=0 must be redispatched as constant integrands where defined.
- INT-080 must not select the first matching formula dividing by a.
- INT-076 with a=0 becomes 1/x^2; the nondegenerate atan formula is forbidden.
- INT-077 with a=0 becomes -1/x^2; its primitive is 1/x on x!=0.
- INT-079 with a=b=0 has zero integrand; primitive 0, not 0/0.
- INT-074's initial fragment excludes n=-1. Future exponent extensions must separate the logarithmic case and manage real noninteger-power domains.

## 10. D: domain-preserving preparation and sign-sensitive branches

### 10.1 Restricted normalization

```text
PREPARE_RESTRICTED(f_original,context,state):
    D0 = analyze original domain before cancellation or zero folding
    if original domain unresolved: preserve limitation explicitly
    reduced, steps = audited_reduce(f_original)
    establish equality of values on D0 under context
    retain D0 as integration-query restrictions
    return reduced, D0, evidence

TRY_DOMAIN_REDUCED_INTEGRATION(...):
    prepared = PREPARE_RESTRICTED(...)
    if no useful reduction: try only supported sign branches, else NotApplicable
    F = integrate(prepared.reduced, same variable/context/budget)
    validate dF/dx against ORIGINAL f on the requested region within D0
    return F with retained restrictions and honest coverage
```

Do not force the primitive expression itself to preserve all input singularities. Preserve the query restrictions in the result. The domain of an integrand and the domain of its primitive are different concepts.

### 10.2 Pending case transformations

| ID | Reduced integrand | Primitive | Required original region |
| --- | --- | --- | --- |
| 081 | x+1 | x^2/2+x | x!=1 |
| 082 | 1 | x | x!=±1 |
| 083 | 0 | 0 | x!=0 |
| 085 | sin(x) | -cos(x) | cos(x)!=0 |
| 086 | cos(x) | sin(x) | sin(x)!=0 |
| 087 | x | x^2/2 | x>0 |
| 088 | -x | -x^2/2 | x<0 |

INT-085 is a common confusion: `tan(x)*cos(x)` simplifies to sin(x), but its primitive is **-cos(x)**, not sin(x).

### 10.3 Branch handling for sqrt(x^2)

Real identity: sqrt(x^2)=abs(x), not x globally.

```text
if context proves x>0: integrate x
else if context proves x<0: integrate -x
else:
    either return an explicitly conditional branch,
    or use a separately checked global candidate x*abs(x)/2,
    or return unresolved if abs differentiability is unsupported
```

The global candidate needs a check at x=0 as well if full-domain differentiability is claimed; do not rely exclusively on a sign(x) derivative formula that omits the zero point.

INT-084 is reported as passing, but audit its carried x>0 restriction too. The same caution applies to every already passing log/pole case. A correct printed zero is not a full domain test.


## 11. Exhaustive per-case acceptance matrix

This matrix reproduces the reference input, one primitive and sufficient region from the original 100-case document, with a primary algorithm label. Every pending ID appears exactly once. There are no new expected formulas hidden behind the family classification. Equivalent valid primitives are accepted.

`S` = generalized substitution; `R` = rational Q(x); `P` = finite parts/cyclic family; `K` = radical kernel; `A` = parameter dispatch; `D` = restricted domain/sign reduction.

| ID | Route | Original integrand | One reference primitive | Sufficient validity region |
| --- | --- | --- | --- | --- |
| INT-005 | S | `2*x*cos(x^2)*exp(sin(x^2))` | `exp(sin(x^2))` | All real x. |
| INT-006 | S | `sin(x)*cos(x)/(1+sin(x)^2)` | `log(1+sin(x)^2)/2` | All real x. |
| INT-010 | S | `(2*x+1)*(x^2+x+1)*exp((x^2+x+1)^2)` | `exp((x^2+x+1)^2)/2` | All real x. |
| INT-011 | R | `x^3/(1+x^2)` | `x^2/2-log(1+x^2)/2` | All real x. |
| INT-012 | R | `(x^4+1)/(x^2+1)` | `x^3/3-x+2*atan(x)` | All real x. |
| INT-013 | R | `1/(x*(x+1)*(x+2))` | `log(abs(x))/2-log(abs(x+1))+log(abs(x+2))/2` | x != 0, -1, -2. |
| INT-014 | R | `1/(x^2-1)^2` | `-x/(2*(x^2-1))-log(abs((x-1)/(x+1)))/4` | x != -1, 1. |
| INT-016 | R | `(x^2+1)/(x*(x-1))` | `x-log(abs(x))+2*log(abs(x-1))` | x != 0, 1. |
| INT-017 | R | `1/(x^2+4)` | `atan(x/2)/2` | All real x. |
| INT-018 | R | `1/(x^2+2*x+5)` | `atan((x+1)/2)/2` | All real x. |
| INT-019 | R | `1/(1+x^2)^2` | `x/(2*(1+x^2))+atan(x)/2` | All real x. |
| INT-020 | R | `x^2/(1+x^2)^2` | `atan(x)/2-x/(2*(1+x^2))` | All real x. |
| INT-021 | P | `x^2*exp(2*x)` | `exp(2*x)*(x^2/2-x/2+1/4)` | All real x. |
| INT-022 | P | `exp(2*x)*sin(3*x)` | `exp(2*x)*(2*sin(3*x)-3*cos(3*x))/13` | All real x. |
| INT-023 | P | `x*sin(x)` | `sin(x)-x*cos(x)` | All real x. |
| INT-024 | P | `x^2*cos(x)` | `x^2*sin(x)+2*x*cos(x)-2*sin(x)` | All real x. |
| INT-025 | P | `log(x)/x^2` | `-(log(x)+1)/x` | x > 0. |
| INT-026 | P | `x*log(x+1)` | `(x^2-1)*log(x+1)/2-x^2/4+x/2` | x > -1. |
| INT-027 | P | `log(x)^2` | `x*(log(x)^2-2*log(x)+2)` | x > 0. |
| INT-028 | P | `x^2*log(x)` | `x^3*log(x)/3-x^3/9` | x > 0. |
| INT-029 | P | `atan(x)` | `x*atan(x)-log(1+x^2)/2` | All real x. |
| INT-030 | P | `x*atan(x)` | `(x^2+1)*atan(x)/2-x/2` | All real x. |
| INT-039 | S | `sin(x)/(2+cos(x))` | `-log(2+cos(x))` | All real x. |
| INT-041 | S | `1/(x*log(x))` | `log(abs(log(x)))` | x > 0 and x != 1. |
| INT-042 | S | `sin(log(x))/x` | `-cos(log(x))` | x > 0. |
| INT-043 | S | `log(x)^2/x` | `log(x)^3/3` | x > 0. |
| INT-044 | S | `1/(x*log(x)^2)` | `-1/log(x)` | x > 0 and x != 1. |
| INT-045 | S | `1/(x*log(x)*log(log(x)))` | `log(abs(log(log(x))))` | x > 1 and x != exp(1). |
| INT-047 | S | `exp(x)/(1+exp(2*x))` | `atan(exp(x))` | All real x. |
| INT-048 | S | `exp(x)/sqrt(1-exp(2*x))` | `asin(exp(x))` | x < 0. |
| INT-050 | S | `x*exp(x^2)/(1+exp(x^2))` | `log(1+exp(x^2))/2` | All real x. |
| INT-051 | K | `1/sqrt(4-x^2)` | `asin(x/2)` | -2 < x < 2. |
| INT-053 | K | `1/sqrt(x^2+4)` | `log(x+sqrt(x^2+4))` | All real x. |
| INT-054 | K | `sqrt(x)/(1+x)` | `2*sqrt(x)-2*atan(sqrt(x))` | x > 0. |
| INT-055 | K | `1/(sqrt(x)*(1+x))` | `2*atan(sqrt(x))` | x > 0. |
| INT-056 | K | `1/(x*sqrt(x^2-1))` | `acos(1/x)` | x > 1. |
| INT-057 | K | `sqrt(1-x^2)` | `(x*sqrt(1-x^2)+asin(x))/2` | -1 < x < 1. |
| INT-058 | K | `x^2/sqrt(1-x^2)` | `(asin(x)-x*sqrt(1-x^2))/2` | -1 < x < 1. |
| INT-059 | S | `1/((1+x^2)*atan(x))` | `log(abs(atan(x)))` | x != 0. |
| INT-060 | S | `atan(x)/(1+x^2)` | `atan(x)^2/2` | All real x. |
| INT-061 | S | `(2*x+1)*(x^2+x)*sin((x^2+x)^2)` | `-cos((x^2+x)^2)/2` | All real x. |
| INT-063 | S | `sin(x)/(1+cos(x)^2)` | `-atan(cos(x))` | All real x. |
| INT-064 | S | `1/(x*(1+log(x)^2))` | `atan(log(x))` | x > 0. |
| INT-065 | S | `log(x)/(x*sqrt(1+log(x)^2))` | `sqrt(1+log(x)^2)` | x > 0. |
| INT-067 | S | `(3*x^2-1)*cos(x^3-x)*exp(sin(x^3-x))` | `exp(sin(x^3-x))` | All real x. |
| INT-068 | S | `2*x/((1+x^2)*log(1+x^2))` | `log(abs(log(1+x^2)))` | x != 0. |
| INT-069 | S | `x/(sqrt(1+x^2)*(1+sqrt(1+x^2)))` | `log(1+sqrt(1+x^2))` | All real x. |
| INT-070 | S | `2*x*atan(x^2)^2/(1+x^4)` | `atan(x^2)^3/3` | All real x. |
| INT-071 | A | `1/(a*x+b)` | `log(abs(a*x+b))/a` | a != 0 and a*x+b != 0; a,b independent of x. |
| INT-072 | A | `exp(a*x+b)` | `exp(a*x+b)/a` | a != 0; a,b independent of x. |
| INT-073 | A | `sin(a*x+b)` | `-cos(a*x+b)/a` | a != 0; a,b independent of x. |
| INT-074 | A | `(a*x+b)^n` | `(a*x+b)^(n+1)/(a*(n+1))` | a != 0; integer n>=1; a,b,n independent of x. |
| INT-075 | A | `1/(a*x+b)^2` | `-1/(a*(a*x+b))` | a != 0 and a*x+b != 0; parameters independent of x. |
| INT-076 | A | `1/(x^2+a^2)` | `atan(x/a)/a` | a > 0 and independent of x. |
| INT-077 | A | `1/(a^2-x^2)` | `log(abs((a+x)/(a-x)))/(2*a)` | a > 0 and x != -a,a; a independent of x. |
| INT-078 | A | `x*log(a*x+b)` | `(x^2-b^2/a^2)*log(a*x+b)/2-x^2/4+b*x/(2*a)` | a != 0 and a*x+b > 0; parameters independent of x. |
| INT-079 | A | `exp(a*x)*sin(b*x)` | `exp(a*x)*(a*sin(b*x)-b*cos(b*x))/(a^2+b^2)` | a^2+b^2 > 0; real parameters independent of x. |
| INT-080 | A | `1/(a*x+b)` | `x/b` | a=0 and b!=0; parameters independent of x. |
| INT-081 | D | `(x^2-1)/(x-1)` | `x^2/2+x` | x != 1. |
| INT-082 | D | `(x^2-1)/(x^2-1)` | `x` | x != -1,1. |
| INT-083 | D | `0*(1/x)` | `0` | x != 0. |
| INT-085 | D | `tan(x)*cos(x)` | `-cos(x)` | cos(x) != 0. |
| INT-086 | D | `sin(2*x)/(2*sin(x))` | `sin(x)` | sin(x) != 0. |
| INT-087 | D | `sqrt(x^2)` | `x^2/2` | x > 0. |
| INT-088 | D | `sqrt(x^2)` | `-x^2/2` | x < 0. |

## 12. Additional implementation detail: rational-kernel discovery without unsafe division

The substitution method may need more than a fixed K table. A controlled discovery algorithm can help INT-054/055 and future rational functions of an inner expression.

```text
DISCOVER_RATIONAL_KERNEL(f,g,dg,x,state):
    create fresh opaque symbol T for the complete expression g
    create a reversible atom table for other functional expressions
    form the formal differential ratio f/dg in an exact algebraic workspace
        // discovery only; not an asserted equality at dg=0
    reduce within checked rational algebra under work limits
    rewrite complete occurrences of g as T, including registered power relations
    if any x-dependent atom remains outside T:
        return NotApplicable
    if result is not rational in T over supported constant coefficients:
        return NotApplicable
    k(T) = recovered rational function
    reconstruct B = dg * k(g)
    prove undivided identity f = B on the requested original region
    integrate k(T), substitute T:=g into its primitive
    check differentiability and domain of that composed primitive
    if any original valid points were excluded merely by dg division:
        remove discovery-only exclusions only when the final proof covers them
        otherwise report conditional coverage or reject the candidate
    return the checked candidate
```

The minimal implementation may omit this discovery method and use explicit kernel matching plus the dedicated sqrt(x) substitution. Do not block the first 22 substitution cases on a general inverse-substitution engine.

A useful implementation simplification is to try more informative g first: INT-006 can use g=1+sin(x)^2 and the already supported logarithmic kernel, rather than requiring rational integration of sin(x) as a new symbolic variable.

## 13. Termination, budgets and caches

### 13.1 Measures that must decrease

| Method | Termination mechanism |
| --- | --- |
| Fixed kernel substitution | Finite candidate list and finite kernel list |
| Recursive substitution to a rational kernel | Bounded nesting plus active-query detection; require actual reduction of the remaining problem |
| Polynomial exp/trig parts | Polynomial degree decreases |
| Log-power parts | Nonnegative integer log exponent decreases |
| Repeated quadratic reduction | Positive integer denominator exponent decreases |
| Partial fractions | Finite factor multiplicities and finite exact coefficient system |
| Parameter branching | Explicit finite case split; do not repeatedly add equivalent conditions |
| Domain preprocessing | Bounded directed rewrites; no globally competing expansion/factoring cycle |

Use one request budget for candidate enumeration, derivative construction, proof work, atomization, polynomial maps, partial-fraction systems, recursion and validation. Do not reset the budget when a method calls a helper or another integrator method.

Check size before cloning expanded candidates. If a table pattern has missing default coefficient 1 or offset 0, handle it with a declared optional-operand adapter or direct affine extraction. Do not silently redefine raw AC matching to include identities.

An active-query key must include the variable, context/conditions and method profile. Re-entering an active query stops that recursive route; it does not prove non-integrability. A method-independent permanent failure cache is unsafe.

Cache only confirmed results under adequate semantic keys. ResourceLimit/ArithmeticOverflow outcomes cannot become permanent evidence that a table entry does not exist. Later calls with more resources must be able to retry.

### 13.2 Atomicity and partial results

A method builds a provisional candidate and commits only after its justification is complete. On refusal, discard the provisional candidate, but keep its consumed work charged.

For linearity, a confirmed primitive of one term may be returned alongside untouched residual integrals of other terms. Do not present such a result as a complete primitive. For rational integration, a confirmed polynomial quotient primitive can similarly accompany an explicitly unresolved proper rational remainder if the result type supports it.

Do not return a half-built sum, an unverified coefficient solution, or a canceled expression without its guards.

### 13.3 Refusal versus implementation defect

An unsupported family or exhausted budget is normal incompleteness. A registered rule's checker finding a wrong derivative or inconsistent binding is a verification failure and a regression signal. Do not silently relabel that failure as ordinary NotApplicable and hide the defect behind another method's success.

Programming errors such as malformed ASTs, missing required capture references or misuse of an API remain typed errors; do not swallow them in a catch-all handler.

## 14. Regression tests for the new algorithms

These are additional checks attached to the 65 existing queries. They are not 65 new primitive formulas.

### SUB-01 — Negative proportional coefficient

Run INT-039 and INT-063. Assert the negative coefficient is retained, the expected primitive differentiates correctly, and no new domain exclusion appears.

### SUB-02 — Missing coefficient in a near miss

Change INT-005 from 2*x*cos(x^2)*exp(sin(x^2)) to x*cos(x^2)*exp(sin(x^2)). The primitive must gain an outer 1/2. Returning the original INT-005 primitive is incorrect.

### SUB-03 — Derivative zeros are not excluded

For INT-005/010/061/067/070, check valid points where a recognized derivative factor vanishes. A proportionality/discovery step must not carry an artificial NonZero(g') condition into a full-coverage answer.

For instance INT-005 is valid at x=0. INT-010 is valid at x=-1/2, where 2*x+1 vanishes.

### SUB-04 — Shared argument mismatch

Change only one inner argument in INT-067, for example the cosine argument from x^3-x to x^3+x. The original composition rule must not fire with inconsistent captures. Another separately justified method may still try the modified input.

### SUB-05 — Factor permutations

Reassociate and reorder all factors in INT-005, 010, 061 and 067. A generalized factor/proportionality method must retain valid candidate recognition independent of the binary Mul association.

Do not demand a particular ambiguous binding orientation; demand a sound full-expression witness and satisfied guards.

### SUB-06 — Constant inner expression

If g is independent of x, dg=0. Skip derivative substitution and use constant/other dispatch when appropriate. Never construct f/0 during discovery.

### SUB-07 — Logarithmic branches

INT-041 must support both 0<x<1 and x>1 through log(abs(log(x))). A formula log(log(x)) alone does not cover the first interval. INT-045 additionally requires x>1 and x!=exp(1).

### RAT-01 — Quotient is not discarded

Run INT-011/012/016. Verify the full derivative including the polynomial quotient part. The partial-fraction backend must not integrate only the proper remainder.

### RAT-02 — Repeated factors are not collapsed

Run INT-014 and INT-019/020. Confirm factor multiplicity is preserved. A simple-pole-only ansatz is insufficient.

### RAT-03 — Rational coefficient content

Multiply INT-013 by 1/2 and verify the primitive also scales by 1/2. Numeric denominator content must not be lost during extraction/decomposition.

### RAT-04 — GCD refusal does not certify coprimality

Force the checked GCD to return ResourceLimit or ArithmeticOverflow. The integrator must preserve that incompleteness, or continue with a method that does not rely on coprimality. It must not state that no common factor exists.

### RAT-05 — Check partial-fraction coefficients before integration

Inject one wrong coefficient into the decomposition for INT-013. Exact rational recomposition must reject it before a primitive is accepted. Comparing only the number of factors does not detect the error.

### PART-01 — Degree progress is observable

For INT-021/024, record the polynomial degree at each parts step and assert a strict decrease until termination. The derivative of a constant polynomial is zero, not another degree-zero recursive request.

### PART-02 — Cyclic family terminates by finite algebra

INT-022 must use the checked finite exp/sin/cos relation or another terminating method. Assert that the integration request does not recurse repeatedly on the same unchanged integrand.

### PART-03 — Log domain survives rational remainder integration

INT-025/026/027/028 may reduce intermediate work to rational functions. Their returned answers must still carry the original logarithm's positivity requirements.

### RAD-01 — Complete the square with both scale factors

INT-018 has primitive atan((x+1)/2)/2, not atan(x+1), not atan((x+1)/2), and not atan(x/2)/2. Test differentiation rather than only recognizing an atan node.

### RAD-02 — Branch of inverse secant form

For INT-056, validate acos(1/x) on x>1. Do not claim this exact primitive also works for x<-1 without a separate derivative/sign check.

### RAD-03 — Conditional endpoint coverage

INT-054/057 have sufficient open regions in the benchmark. Do not claim validation at endpoints merely because the original radical has a value there. Conversely, if a stronger implementation establishes endpoint differentiability with an appropriate contract, do not reject that valid extension.

### PAR-01 — Independence is not NonZero

For INT-072 with a symbolic slope, independence of a from x does not permit division by a. With unknown a, return a conditional branch or honest unresolved outcome.

### PAR-02 — Zero-slope dispatch

Run INT-080 with a=0,b!=0. The reciprocal affine formula dividing by a must not run; primitive is x/b. Also test b=0: the original input is undefined, not a constant with a primitive.

### PAR-03 — Simultaneously zero cyclic parameters

INT-079 with a=b=0 must return primitive 0 without evaluating the formula denominator 0. With a=0,b!=0 or b=0,a!=0, the nondegenerate finite formula is allowed.

### PAR-04 — Symbolic exponent context

INT-074 uses integer n>=1. If context extraction cannot prove that condition, return an explicit conditional result or defer. Do not cast a symbolic exponent to an integer or assume n!=-1 from its variable name.

### DOM-01 — Original holes remain

INT-081/082/083/085/086 must keep their original restrictions even if F and dF/dx extend elsewhere. Assert the result's query restrictions separately from value equality.

### DOM-02 — Positive and negative root branches

INT-087 and INT-088 use the same integrand sqrt(x^2) but opposite sign contexts. Both must work. Reusing x^2/2 in the negative region is incorrect.

### DOM-03 — Audit the already passing zero/log case

Recheck INT-084: accepting primitive 0 is not enough; x>0 must be retained or justified by caller assumptions. Apply the same audit to previously passing log/pole cases.

### RES-01 — Shared exhausted budget

Use a tiny budget while processing INT-067 or the partial-fraction system in INT-014. Return a resource-limited result without a partially built primitive. Raising the budget must permit a new attempt.

### RES-02 — Validation uncertainty is not proof

Make the derivative equality checker return Unknown for an otherwise plausible candidate. A registered independently checked rule may still justify the result, but the equality path itself must not be labeled verified. If no other evidence exists, return validation incompleteness.

## 15. Short algebraic checks for the proposed recurrences

### Repeated quadratic recurrence

Let q=t^2+s^2, m>=2 and s^2>0. Differentiating the nonrecursive term gives:

```text
d/dt [ t / (2*s^2*(m-1)*q^(m-1)) ]
  = [s^2-(2*m-3)*t^2] / [2*s^2*(m-1)*q^m]
```

The derivative of the recursive contribution is:

```text
(2*m-3)*q / [2*s^2*(m-1)*q^m]
```

Adding the numerators leaves `(2*m-2)*s^2`, hence exactly `1/q^m`. This is why the recurrence's coefficients and signs cannot be changed heuristically.

### Polynomial times exponential

Let S=sum((-1)^k*P^(k)/a^(k+1)). Differentiating exp(a*x+b)*S gives exp(a*x+b)*(a*S+S'). Consecutive derivative terms cancel, leaving exp(a*x+b)*P because sufficiently high derivatives of P vanish.

### Cyclic exp/trig family

For F=exp(a*x)*(a*sin(b*x)-b*cos(b*x))/(a^2+b^2), differentiation produces sin terms with coefficient a^2+b^2 and cosine terms that cancel. The formula is therefore valid whenever the real constant denominator is nonzero. The a=b=0 branch must be handled before construction.

These derivations justify algorithm families; they do not replace checking each generated AST, parameter condition or original domain.

## 16. Recommended implementation order and measurable gates

### Gate 1 — signs, grouped factors and existing near misses

Implement/fix EXACT_PROPORTIONAL and test INT-039/063 first. Then try INT-005/006/010/050/061/067. Do not write separate string-based cases for these IDs; they should share the same mechanism.

Acceptance: correct signed/rational coefficient, full-expression witness, and no artificial g'!=0 condition.

### Gate 2 — reusable substitution kernels

Wire log, powers, atan and asin kernels into the generalized substitution path. Add directed exp(2*u)=exp(u)^2 normalization only when needed. Re-run all S-family cases and already passing substitution cases.

Acceptance: report per-ID outcomes and true reasons; do not treat all 22 as automatically fixed by adding one matcher branch.

### Gate 3 — rational backend and repeated quadratics

Reuse checked divide/apart; add missing reconstruction validation, quotient handling and repeated-quadratic primitives. Re-run R cases with exact derivative/recomposition checks.

Acceptance: every successful decomposition preserves numeric content and original poles, and every refusal remains explicit.

### Gate 4 — finite parts families

Implement polynomial exp/trig, rational-remainder log/atan parts, log-power recurrence and the two-function cyclic family. Re-run P cases.

Acceptance: a documented decreasing measure or a finite checked algebraic formula for every recursive family.

### Gate 5 — radicals and parameter dispatch

Add real radical kernels, sqrt(x) change of variable and the A-family guarded formulas, including zero-parameter branches. Do not expand to arbitrary complex powers or special functions in this gate.

Acceptance: branch, positivity, independence, nonzero and overflow tests all run; conditions are not lost between helper calls.

### Gate 6 — domain-reduced integration and global regression

Integrate the D-family with restricted normalization and re-audit already passing partial-domain inputs. Execute all 90 elementary queries plus 10 scope controls.

Acceptance report must distinguish:

```text
complete elementary queries with checked validity: N/90
honestly unresolved elementary queries: IDs + reasons
scope controls safely handled: M/10
incorrect primitive/domain/coverage failures: IDs
resource-limit outcomes: IDs and configured allowances
actual build/test commands and results
```

An unresolved elementary case is not a successful integration. An unchanged or unevaluated scope control can be a successful safety test. Do not combine those two meanings into a misleading 100/100 integration score.

## 17. Non-goals and final handoff checklist

No full Risch algorithm, general inverse substitutions, e-graph backend, complex branch system, integration over distributions, definite-integral convergence analysis, or general special-function library is required to implement these proposed families.

Before declaring the work complete:

- Every pending ID in the matrix has an explicit implemented route or documented refusal.
- Existing 25 passing cases still pass their value AND domain/coverage assertions.
- No test was weakened to accept a mathematically false primitive.
- Tests compare derivatives/conditions, not only printed forms or the existence of an output node.
- Hash collisions cannot create repeated-capture matches or evidence.
- No legacy simplify/PowerExpand step enters the rigorous integration path without audited semantics.
- Exactness and arithmetic-overflow gates remain active.
- The production implementation was actually built and executed; this pseudocode document alone is not a test result.
