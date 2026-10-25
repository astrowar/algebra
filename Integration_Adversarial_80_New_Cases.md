# Integration Adversarial Extension — 80 New Acceptance Cases

## Purpose and execution contract

This suite extends the already-covered integration rules. It targets combinations, signs, parameter degeneracy, domain holes, and dispatcher interactions rather than repeating the earlier 33 examples. It contains 64 explicit positive mathematical cases (IX-001–IX-064) and 16 behavioral/negative/protocol cases (IX-065–IX-080).

Use English diagnostics and preserve the IDs. Adapt parser syntax to the repository: `^` denotes exponentiation, `log` is natural logarithm, and every displayed fraction is exact. All variables and parameters are real unless a test explicitly requests another domain. Parameters are independent of x. Constants of integration are omitted.

For every positive case require an actual primitive, not Unknown, assuming the tested family is advertised as supported. Accept equivalent primitives that differ by a constant on each connected component. The expected formula is a mathematical reference, not a required output string.

Each row's guard is the scope in which its primitive must work. The harness must preserve original definedness restrictions independently of any convenient verification region. Do not infer additional points are excluded merely because a chosen sample avoids them. Conversely, a primitive defined outside the original domain does not fill a hole in that domain.

For every row, assert: (1) returned result is supported under the stated assumptions; (2) exact derivative equals the ORIGINAL integrand on the stated domain; (3) retained domain conditions are correct; (4) no arbitrary parameter division is unguarded. For arbitrary symbolic parameters verify symbolically and additionally substitute several assignments, including negative values and exceptional ones in the protocol section.

Do not use numerical agreement alone as the production acceptance oracle. It cannot prove a symbolic identity, domain coverage, or correct exceptional-parameter behavior.


## A. Symbolic affine structure and degenerate coefficients

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-001 | `1/((a-b)*x+c)` | `log(abs((a-b)*x+c))/(a-b)` | a!=b; (a-b)*x+c!=0 | The slope is an expression, not one symbol. |
| IX-002 | `exp((a^2-b^2)*x+c)` | `exp((a^2-b^2)*x+c)/(a^2-b^2)` | a^2!=b^2 | Both a=b and a=-b invalidate division. |
| IX-003 | `cos((a+b)*x+c)` | `sin((a+b)*x+c)/(a+b)` | a+b!=0 | A negative or zero composite frequency. |
| IX-004 | `sin(a*(x+b)+c)` | `-cos(a*(x+b)+c)/a` | a!=0 | Collect a distributed affine intercept. |
| IX-005 | `1/(sin(a)*x+b)^2` | `-1/(sin(a)*(sin(a)*x+b))` | sin(a)!=0; sin(a)*x+b!=0 | Function-valued independent coefficient. |
| IX-006 | `exp((a-a)*x+b)` | `x*exp(b)` | all real x,a,b | Prove the slope zero before building 1/slope. |
| IX-007 | `cos((a-b)*x+c)` | `x*cos(c)` | assumption a=b | A zero slope leaves a nonzero constant phase. |
| IX-008 | `1/((a^2-1)*x+b)` | `x/b` | assumption a=-1; b!=0 | Specialization zeros a polynomial coefficient. |

## B. Powers and logarithms with exceptional exponents

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-009 | `(3-2*x)^(-3)` | `(3-2*x)^(-2)/4` | x!=3/2 | Negative slope and negative integer exponent. |
| IX-010 | `sqrt(5-3*x)` | `-2*(5-3*x)^(3/2)/9` | x<5/3 | A negative affine slope changes the primitive sign. |
| IX-011 | `1/sqrt(5-3*x)` | `-2*sqrt(5-3*x)/3` | x<5/3 | Reciprocal radical uses a stricter endpoint domain. |
| IX-012 | `(a*x+b)^(n-1)` | `(a*x+b)^n/(a*n)` | a!=0; n!=0; a*x+b>0 | The exceptional exponent is now n=0, not n=-1. |
| IX-013 | `(a*x+b)^(n-1)` | `log(abs(a*x+b))/a` | assumption n=0; a!=0; a*x+b!=0 | Specialize the exponent before rule selection. |
| IX-014 | `log(4-2*x)/(4-2*x)` | `-log(4-2*x)^2/4` | x<2 | Two chain-rule constants in logarithmic substitution. |
| IX-015 | `x*log(3-2*x)` | `(x^2/2-9/8)*log(3-2*x)-x^2/4-3*x/4` | x<3/2 | Negative slope in affine-log integration by parts. |
| IX-016 | `(x-2)*log((x-2)^2)` | `(x-2)^2*(log((x-2)^2)-1)/2` | x!=2 | Log argument is positive on both disconnected components. |

## C. Affine radicals with polynomial weights

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-017 | `(x+1)*sqrt(3-2*x)` | `-(3-2*x)^(3/2)*5/6+(3-2*x)^(5/2)/10` | x<3/2 | Substituted polynomial includes a constant shift. |
| IX-018 | `x^2*sqrt(2*x+1)` | `(2*x+1)^(7/2)/28-(2*x+1)^(5/2)/10+(2*x+1)^(3/2)/12` | x>-1/2 | Quadratic polynomial weight after affine substitution. |
| IX-019 | `x^2/sqrt(2*x+1)` | `(2*x+1)^(5/2)/20-(2*x+1)^(3/2)/6+sqrt(2*x+1)/4` | x>-1/2 | Do not reuse numerator-radical coefficients. |
| IX-020 | `(x-1)/(3*x+2)^(3/2)` | `2*sqrt(3*x+2)/9+10/(9*sqrt(3*x+2))` | x>-2/3 | Negative fractional powers require original exclusions. |
| IX-021 | `(2*x+3)^2*sqrt(2*x+3)` | `(2*x+3)^(7/2)/7` | x>-3/2 | Combine powers without expanding the whole expression. |
| IX-022 | `sqrt(9-6*x)/(3-2*x)` | `-sqrt(3)*sqrt(3-2*x)` | x<3/2 | Extract a positive constant from a radical. |
| IX-023 | `(x+2)^2/sqrt(4-2*x)` | `-16*sqrt(4-2*x)+4*(4-2*x)^(3/2)/3-(4-2*x)^(5/2)/20` | x<2 | Descending affine argument with a shifted square weight. |
| IX-024 | `(2*x-1)/sqrt(2*x+3)` | `(2*x+3)^(3/2)/3-4*sqrt(2*x+3)` | x>-3/2 | Numerator is not just the radical derivative. |

## D. Quadratic radicals, perfect squares, and disconnected domains

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-025 | `sqrt(x^2-4*x+8)` | `(x-2)*sqrt(x^2-4*x+8)/2+2*asinh((x-2)/2)` | all real x | Translation must survive completing the square. |
| IX-026 | `1/sqrt(4*x^2+4*x+5)` | `asinh((2*x+1)/2)/2` | all real x | Both translation and scale in a quadratic kernel. |
| IX-027 | `(2*x+1)/sqrt(4*x^2+4*x+5)` | `sqrt(4*x^2+4*x+5)/2` | all real x | Exact proportional derivative with nonunit scale. |
| IX-028 | `sqrt(9-(x-2)^2)` | `(x-2)*sqrt(9-(x-2)^2)/2+9*asin((x-2)/3)/2` | -1<x<5 | Concave translated quadratic. |
| IX-029 | `1/sqrt((x+2)^2-9)` | `acosh((x+2)/3)` | x>1 | Exterior positive component. |
| IX-030 | `1/sqrt((x+2)^2-9)` | `-acosh(-(x+2)/3)` | x<-5 | Exterior negative component has the opposite acosh sign. |
| IX-031 | `sqrt((2*x-3)^2)` | `(2*x-3)*abs(2*x-3)/4` | all real x | Perfect square must become an absolute value; check kink separately. |
| IX-032 | `1/sqrt((2*x-3)^2)` | `-log(3-2*x)/2` | x<3/2 | The reciprocal of an absolute value is sign-sensitive. |

## E. Resonant products and nonzero trigonometric phases

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-033 | `sin(3*x)^2*cos(6*x)` | `sin(6*x)/12-x/4-sin(12*x)/48` | all real x | A product-to-sum frequency vanishes exactly. |
| IX-034 | `cos(3*x)^2*cos(6*x)` | `sin(6*x)/12+x/4+sin(12*x)/48` | all real x | Same resonance with the opposite linear term. |
| IX-035 | `sin(2*x)*sin(-2*x)` | `-x/2+sin(4*x)/8` | all real x | Opposite frequencies and sine parity. |
| IX-036 | `cos(2*x+1)*cos(2*x-1)` | `x*cos(2)/2+sin(4*x)/8` | all real x | Zero difference frequency retains a constant phase. |
| IX-037 | `sin(2*x+1)*cos(2*x-1)` | `-cos(4*x)/8+x*sin(2)/2` | all real x | Zero frequency sine need not be zero when phase is nonzero. |
| IX-038 | `sin(2*x)^2*cos(4*x)^2` | `x/4-sin(4*x)*3/32+sin(8*x)/32-sin(12*x)/96` | all real x | Repeated frequencies merge after two product reductions. |
| IX-039 | `sin(a*x)*cos(a*x)` | `-cos(2*a*x)/(4*a)` | a!=0 | Specialization and symbolic frequency collection. |
| IX-040 | `sin(a*x+b)*cos(-a*x+b)` | `-cos(2*a*x)/(4*a)+x*sin(2*b)/2` | a!=0 | Opposite slopes with shared symbolic phase. |

## F. Higher-degree polynomial–exponential–trigonometric coefficients

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-041 | `exp(1*x)*(((1/1)*x^2)*sin(1*x)+0*cos(1*x))` | `exp(1*x)*(((-1/2)*x^0+(1/2)*x^2)*sin(1*x)+((-1/2)*x^0+(1/1)*x^1+(-1/2)*x^2)*cos(1*x))` | all real x | Degree two sine target. |
| IX-042 | `exp(1*x)*(0*sin(1*x)+((1/1)*x^2)*cos(1*x))` | `exp(1*x)*(((1/2)*x^0+(-1/1)*x^1+(1/2)*x^2)*sin(1*x)+((-1/2)*x^0+(1/2)*x^2)*cos(1*x))` | all real x | Degree two cosine target. |
| IX-043 | `exp(-2*x)*(((1/1)*x^0+(-2/1)*x^1+(1/1)*x^3)*sin(3*x)+0*cos(3*x))` | `exp(-2*x)*(((-5370/28561)*x^0+(952/2197)*x^1+(15/169)*x^2+(-2/13)*x^3)*sin(3*x)+((-1815/28561)*x^0+(960/2197)*x^1+(-36/169)*x^2+(-3/13)*x^3)*cos(3*x))` | all real x | Negative exponential slope and degree three. |
| IX-044 | `exp(2*x)*(0*sin(-1*x)+((2/1)*x^0+(1/1)*x^4)*cos(-1*x))` | `exp(2*x)*(((-2234/3125)*x^0+(576/625)*x^1+(-132/125)*x^2+(16/25)*x^3+(-1/5)*x^4)*sin(-1*x)+((1588/3125)*x^0+(168/625)*x^1+(24/125)*x^2+(-12/25)*x^3+(2/5)*x^4)*cos(-1*x))` | all real x | Even polynomial with negative frequency. |
| IX-045 | `exp(1*x)*(((1/1)*x^0+(1/1)*x^2)*sin(2*x)+((1/1)*x^1)*cos(2*x))` | `exp(1*x)*(((-17/125)*x^0+(16/25)*x^1+(1/5)*x^2)*sin(2*x)+((-31/125)*x^0+(13/25)*x^1+(-2/5)*x^2)*cos(2*x))` | all real x | Both target components must be solved together. |
| IX-046 | `exp(1*x)*(((1/1)*x^5)*sin(1*x)+0*cos(1*x))` | `exp(1*x)*(((-15/1)*x^1+(15/1)*x^2+(-5/1)*x^3+(1/2)*x^5)*sin(1*x)+((-15/1)*x^0+(15/1)*x^1+(-5/1)*x^3+(5/2)*x^4+(-1/2)*x^5)*cos(1*x))` | all real x | Degree five; expose recursion and coefficient-growth defects. |
| IX-047 | `exp(0*x)*(((1/1)*x^2)*sin(2*x)+0*cos(2*x))` | `exp(0*x)*(((1/2)*x^1)*sin(2*x)+((1/4)*x^0+(-1/2)*x^2)*cos(2*x))` | all real x | Zero exponential slope with nonzero frequency. |
| IX-048 | `exp(-1*x)*(0*sin(0*x)+((1/1)*x^2)*cos(0*x))` | `exp(-1*x)*(0*sin(0*x)+((-2/1)*x^0+(-2/1)*x^1+(-1/1)*x^2)*cos(0*x))` | all real x | Zero trigonometric frequency; only cosine survives. |

## G. Hidden exclusions and assumption-sensitive reductions

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-049 | `(x^2-1)/(x-1)` | `x^2/2+x` | x!=1 | Canceled polynomial factor must leave its original hole. |
| IX-050 | `(sin(x)^2+cos(x)^2)/sin(x)` | `log(abs(tan(x/2)))` | sin(x)!=0 | Trig normalization reveals a reciprocal sine, not a constant. |
| IX-051 | `tan(x)^2*cos(x)^2` | `x/2-sin(2*x)/4` | cos(x)!=0 | Cancellation hides tangent poles. |
| IX-052 | `(1-cos(2*x))/(2*sin(x))` | `-cos(x)` | sin(x)!=0 | Double-angle cancellation hides sine zeros. |
| IX-053 | `sqrt((x-1)^2)/(x-1)` | `x` | x>1 | Absolute-value quotient on positive component. |
| IX-054 | `sqrt((x-1)^2)/(x-1)` | `-x` | x<1 | Same syntax under opposite sign assumption. |
| IX-055 | `log((x-2)^2)/(x-2)` | `log((x-2)^2)^2/4` | x!=2 | Log of square is real on both sides of the hole. |
| IX-056 | `exp(log(x-1))` | `x^2/2-x` | x>1 | Exp-log cancellation must retain positivity. |

## H. Composition, substitution constants, and dispatch interaction

| ID | Integrand | Reference primitive | Assumptions/domain | Targeted defect |
|---|---|---|---|---|
| IX-057 | `2*x*sqrt(x^2+1)` | `2*(x^2+1)^(3/2)/3` | all real x | Composition of quadratic argument with affine-root kernel. |
| IX-058 | `x^3/sqrt(x^2+1)` | `(x^2+1)^(3/2)/3-sqrt(x^2+1)` | all real x | Substitution leaves a polynomial residual. |
| IX-059 | `(2*x+1)*sqrt(x^2+x+2)` | `2*(x^2+x+2)^(3/2)/3` | all real x | Collect derivative terms across AC operands. |
| IX-060 | `(2*x+1)*exp(x^2+x)*sin(2*(x^2+x))` | `exp(x^2+x)*(sin(2*(x^2+x))-2*cos(2*(x^2+x)))/5` | all real x | Substitution followed by cyclic exponential-trig integration. |
| IX-061 | `cos(x)*sin(x)^2*exp(sin(x))` | `exp(sin(x))*(sin(x)^2-2*sin(x)+2)` | all real x | Derivative substitution followed by polynomial-exponential rule. |
| IX-062 | `cos(x)*sin(x)*log(2*sin(x)+3)` | `((sin(x)^2)/2-9/8)*log(2*sin(x)+3)-sin(x)^2/4+3*sin(x)/4` | all real x | Affine-log parts inside a nonlinear substitution; argument is always positive. |
| IX-063 | `(2*x+1)/(1+(x^2+x)^2)` | `atan(x^2+x)` | all real x | Derivative may vanish at one point; substitution does not require a nonzero derivative everywhere. |
| IX-064 | `(2*x+1)*sqrt(4-(x^2+x)^2)` | `(x^2+x)*sqrt(4-(x^2+x)^2)/2+2*asin((x^2+x)/2)` | abs(x^2+x)<2 | Substitution followed by concave quadratic numerator radical. |

## I. Exceptional parameters, false matches, and evaluation protocol

These are executable behavioral requirements, not optional observations. A requirement to reject a specific candidate does not require the entire integration attempt to fail: an engine may return a different correctly verified primitive.

| ID | Input / setup | Expected outcome | Failure this exposes |
|---|---|---|---|
| IX-065 | Re-run IX-001 under `a=b`, with `c!=0`; then with `c=0` | First primitive `x/c`; second input undefined everywhere | Generic slope formula reused after specialization |
| IX-066 | Re-run IX-002 under `a=-b` | Primitive `x*exp(c)`; no division by `a^2-b^2` | Testing only the `a=b` degeneracy |
| IX-067 | Re-run IX-004 under `a=0` | Primitive `x*sin(c)`; b drops out | Carrying the old intercept `a*b+c` incorrectly |
| IX-068 | Re-run IX-012 under `n=0` | Route to IX-013; require nonzero affine slope and base | Shifted exponent uses the wrong exceptional value |
| IX-069 | Re-run IX-040 under `a=0` | Primitive `x*sin(2*b)/2`, equivalently `x*sin(b)*cos(b)` | Zero frequency with nonzero phase treated as zero |
| IX-070 | Integrate `sqrt((2*x-3)^2)` without sign assumptions; evaluate the returned primitive at x=3/2 and differentiate there | A global choice is `(2*x-3)*abs(2*x-3)/4`; derivative at x=3/2 is zero, established by a limit or piecewise proof | Derivative of abs undefined at the kink is confused with derivative of its smooth product |
| IX-071 | Integrate `sqrt(x^2-1)` with no interval assumption | Support both x>1 and x<-1 or disclose unresolved coverage; `x*sqrt(x^2-1)/2-log(abs(x+sqrt(x^2-1)))/2` works on both open components | Positive exterior branch silently reused with an incorrect acosh sign |
| IX-072 | Integrate `(2*x+1)*exp((x^2+x)^2)*sin(3*(x^2+x))`; propose `exp((x^2+x)^2)` as an intentionally incorrect candidate | Candidate must fail exact derivative verification. A more capable backend may solve the input; otherwise return unresolved | Recognizing one inner substitution is mistaken for a full primitive |
| IX-073 | Integrate `sin(x)*exp(x^2)`; intentionally propose `-cos(x)*exp(x^2)` | Reject proposed primitive; derivative contains an additional product term | False derivative-factor matching and incomplete substitution |
| IX-074 | Run IX-053 then IX-054 with a shared cache; reverse order; also run IX-025–IX-030 in mixed order | Results and conditions depend on each call's assumptions and component; order must not change mathematical answers | Cache keys omit assumptions or region |
| IX-075 | Integrate `x^5*exp(x)*sin(x)` using a tiny degree/coefficient budget, then a sufficient budget | Low-budget result is typed incomplete/unresolved if exceeded; sufficient-budget result differentiates correctly; no cached failure poisons the second call | Budget failure cached as permanent unsupported status; incomplete polynomial marked complete |
| IX-076 | Force term expansion budget exhaustion on a high-power product such as `sin(2*x)^20*cos(3*x)^20` | Either a complete alternative method succeeds, or report a limit; never integrate only the terms generated before abort | Partial expansion mistaken for the entire integrand |
| IX-077 | Re-run IX-037 and IX-038 after reordering factors, adding harmless grouping, and writing squares as repeated products | Equivalent primitives and retained conditions; matching ambiguity must not change results | Recognition depends on printed operand order or AST association |
| IX-078 | Bind a coefficient candidate to `a(x)` or to `sin(x)` while attempting an affine-in-x rule | Reject the binding as an independent coefficient; do not return the affine formula | FreeOf is implemented as a number-vs-symbol check |
| IX-079 | Run a real-domain polynomial-exp-trig rule with requested complex parameters `a=1,b=i`, where i is the imaginary unit | Real-only route must not infer `a^2+b^2=0 => a=b=0`; use a supported complex resonance algorithm or return a typed unsupported result | Real sum-of-squares implication applied in the complex domain |
| IX-080 | Run IX-049 and IX-056 through the production parse/construct/simplify/integrate pipeline | Preserve x!=1 and x>1 respectively; the integrator cannot recover them after destructive cancellation unless construction retained them | Unit tests bypass the actual domain-losing front end |

## J. Oracle details and implementation notes

### Exact soundness

Use the original AST and its definedness metadata, not only the simplified integrand. A candidate is accepted only after its derivative is proved equal to the input on the asserted domain. Use three-valued proof results; Unknown is distinct from False and from verified success.

For `log(abs(u))`, the useful local derivative is `u'/u` under real u!=0. For quadratic radicals, prove the relevant signs before splitting or merging roots. For trigonometric products, a directed sum representation is often a useful verification normal form. Do not compare only the printed result.

The selected formulas can differ from outputs of a direct table lookup. For instance, log and inverse-hyperbolic forms can be equivalent up to a component-wise constant. Do not require the same constant on two disconnected components.

### Independent testing of the polynomial coefficient backend

IX-041–IX-048 use eight different polynomial targets and parameter choices. Independently differentiate the returned U,V and check:

```text
U' + a*U - b*V == P
V' + b*U + a*V == Q
```

Also check the derivative of the full expression. The two checks target different errors: coefficient indexing vs AST construction or chain-rule mistakes. Avoid merely re-running the same coefficient-generation routine as the test oracle.

### Parameter assignment matrix

For every symbolic generic row, supplement the exact proof with applicable assignments from:

```text
(a,b,c) = (2,3,5), (-2,3,5), (3,-2,1), (-3,-2,-1)
```

Filter or split assignments by the row's conditions. Do not evaluate a primitive on a guard-violating assignment and report that as failure of the guarded formula. Exceptional assignments are tested from the ORIGINAL input through IX-065–IX-069.

For symbolic n, test -3, -1, 0, 1, 2, 1/2, and 3/2 where each formula's conditions allow them. Preserve exact rational exponents in the parser. Integer exponents often admit a wider real domain than the positive-base scope sufficient for arbitrary real exponents.

### Additional generated stress dimensions

After the named tests pass, generate derivative-based positive cases with reproducible seeds:

1. Choose a known polynomial U,V of degree at most 8 and real rational a,b with a^2+b^2!=0.
2. Construct P=U'+a*U-b*V and Q=V'+b*U+a*V using exact arithmetic.
3. Ask the production integrator to integrate `exp(a*x)*(P*sin(b*x)+Q*cos(b*x))`.
4. Verify the returned primitive by a separate differentiation path; the construction gives an independent known primitive.
5. Apply translations x->r*x+s with nonzero rational r, exact constant scaling, operand permutations, and phase shifts.

These generated variants are additional checks, not extra named cases included in the count of 80. Set bounded degrees and shared resource budgets so the stress suite terminates predictably.

### Results to report

For each ID record support status, primitive or reason, assumptions, retained original domain, branch coverage, exact-verification outcome, and resource-limit diagnostics. Report functional unsupported cases separately from mathematically incorrect results and verifier-inconclusive cases. Do not label a numerical spot check as a symbolic proof or as a production C++ test run.

## K. Verification performed while preparing this document

The 64 positive reference primitives were differentiated independently with SymPy. Every derivative passed numerical evaluation against its integrand at three or more interior points, with appropriate parameter specialization for the explicitly degenerate rows. Direct symbolic simplification established zero residual for 54 cases. Ten cases require additional domain, sign, or trigonometric reasoning beyond that direct simplification: IX-001, IX-013, IX-029, IX-030, IX-032, IX-036, IX-038, IX-050, IX-053, and IX-054. Numerical checks for those cases are supplemental evidence, not a symbolic certificate.

The 16 behavioral requirements have not been executed against the production CAS. No production C++ compilation or test execution is claimed. Endpoint and parameter coverage must still be exercised by the implementation's own test harness.
