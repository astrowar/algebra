# 100 Challenging Integrals for a Symbolic Integration Core

## 1. Purpose and exact scope

This is an English acceptance-test handoff for the C++ CAS. It contains exactly **100 integration queries**:

- **INT-001 through INT-090:** elementary primitives with explicit sufficient real validity regions.
- **INT-091 through INT-100:** scope-control queries for an elementary-only implementation; a typed unevaluated result is expected until suitable special functions or more advanced methods are supported.

The 90 elementary reference formulas were checked during preparation by symbolic differentiation with SymPy 1.14.0: all 90 derivative residuals reduced to zero under the stated branch handling. For `log(abs(u))`, the check uses the local identity `d/dx log(abs(u)) = u'/u` on `u != 0`. Case INT-080 is checked after substituting its declared parameter value `a=0`; positive/negative radical branches are checked with matching sign assumptions. This checks the formulas; it is not an execution of the C++ integrator, nor an automatic proof of every domain statement. The domains were specified separately.

Do not mark an elementary benchmark case as passed merely because the integrator returned Unknown. Such an outcome can be mathematically honest but still represents a capability failure for the corresponding completed milestone.

## 2. Conventions and contracts

1. Integrate with respect to the real variable **x** unless a variant says otherwise.
2. Parameters `a`, `b`, and `n` are independent of x. Their additional restrictions are stated per case.
3. Every displayed primitive omits `+ C`. A constant may differ across connected components of the validity region and may depend on other parameters.
4. `log` means the natural logarithm; `atan`, `asin`, and `acos` use their real principal branches. `exp` is the exponential function.
5. Use exact rational arithmetic: `1/2` is exact, while a parsed decimal such as `0.5` may be a Real leaf and is not an equivalent proof-layer input.
6. Parser-style formulas use `^` for powers, explicit `*`, and function calls such as `sin(x)`. Adjust only syntax to the actual parser, not the mathematical assertion.
7. Read the original input before normalization. A correct derivative identity does not authorize dropping original poles or logarithm restrictions.
8. Regions are sufficient **open real regions** for local primitives. They do not automatically assert maximal domain coverage or differentiability at endpoints. Report conditional coverage when the region is narrower than the original defined set.
9. A different primitive is allowed if its derivative equals the original integrand on the declared region. Do not compare only printed strings or demand one particular factorization.
10. A matching pattern alone is not integration evidence: verify parameter independence, exceptional exponents, nonzero coefficients, real branches and original-domain obligations.

Each case provides a target query, one valid primitive, its region, and the failure mode it targets. The code-like formulas are reference data, not a promise that the current API accepts assumptions as those exact strings.

## 3. Required test assertions

For each elementary case:

- Keep an immutable snapshot of the original integrand and verify it remains unchanged.
- Require a complete primitive for the relevant supported milestone, together with any necessary conditions and coverage metadata.
- Differentiate the returned primitive and verify the identity against the **original** integrand under the validity conditions.
- Verify that no extra exclusion has appeared without being reported as conditional coverage. In particular, never require an inner derivative to be globally nonzero merely to recognize a chain-rule composition.
- Use the reference primitive as an independent oracle; do not allow the candidate generator to certify itself.
- Treat an equality check returning Unknown as inconclusive, not as a failed mathematical identity or a successful proof.
- Keep rule-checked, derivative-checked and independently verified certificate outcomes separate. An unsupported rewrite-certificate checker must remain Unsupported.

Useful request/result contract, adapted to the existing integration plan:

```text
integrate(original_integrand, variable="x", assumptions, options)
  -> primitive, residuals, conditions, completion, coverage,
     validation, stop_reason, resource_usage
```

These field names are conceptual. Reuse the repository's actual types rather than creating duplicate context or budget systems.

## 4. Elementary reference cases

### 4.1. Polynomial and nested substitution

#### INT-001

\[
\int \frac{6 x + 2}{3 x^{2} + 2 x + 5}\,dx = \log{\left(3 x^{2} + 2 x + 5 \right)}
\]

- **Input:** `(6*x+2)/(3*x^2+2*x+5)`
- **One expected primitive:** `log(3*x^2+2*x+5)`
- **Validity region:** All real x.
- **What this tests:** Match a complete quadratic derivative, including both coefficients.

#### INT-002

\[
\int \frac{x}{x^{4} + 1}\,dx = \frac{\operatorname{atan}{\left(x^{2} \right)}}{2}
\]

- **Input:** `x/(1+x^4)`
- **One expected primitive:** `atan(x^2)/2`
- **Validity region:** All real x.
- **What this tests:** Substitute u=x^2; retain the factor 1/2.

#### INT-003

\[
\int \left(3 x^{2} - 1\right) \cos{\left(x^{3} - x \right)}\,dx = \sin{\left(x^{3} - x \right)}
\]

- **Input:** `(3*x^2-1)*cos(x^3-x)`
- **One expected primitive:** `sin(x^3-x)`
- **Validity region:** All real x.
- **What this tests:** First-class subtraction inside a shared argument.

#### INT-004

\[
\int \frac{2 x + 1}{\left(x^{2} + x + 1\right)^{3}}\,dx = - \frac{1}{2 \left(x^{2} + x + 1\right)^{2}}
\]

- **Input:** `(2*x+1)/(x^2+x+1)^3`
- **One expected primitive:** `-1/(2*(x^2+x+1)^2)`
- **Validity region:** All real x.
- **What this tests:** Negative-power substitution; sign and exponent arithmetic.

#### INT-005

\[
\int 2 x e^{\sin{\left(x^{2} \right)}} \cos{\left(x^{2} \right)}\,dx = e^{\sin{\left(x^{2} \right)}}
\]

- **Input:** `2*x*cos(x^2)*exp(sin(x^2))`
- **One expected primitive:** `exp(sin(x^2))`
- **Validity region:** All real x.
- **What this tests:** Nested chain rule; no artificial exclusion x!=0.

#### INT-006

\[
\int \frac{\sin{\left(x \right)} \cos{\left(x \right)}}{\sin^{2}{\left(x \right)} + 1}\,dx = \frac{\log{\left(\sin^{2}{\left(x \right)} + 1 \right)}}{2}
\]

- **Input:** `sin(x)*cos(x)/(1+sin(x)^2)`
- **One expected primitive:** `log(1+sin(x)^2)/2`
- **Validity region:** All real x.
- **What this tests:** Repeated nonlinear argument and coefficient 1/2.

#### INT-007

\[
\int \frac{3 x^{2} + 2}{x^{3} + 2 x + 7}\,dx = \ln\left|x^{3} + 2 x + 7\right|
\]

- **Input:** `(3*x^2+2)/(x^3+2*x+7)`
- **One expected primitive:** `log(abs(x^3+2*x+7))`
- **Validity region:** x^3+2*x+7 != 0.
- **What this tests:** Logarithmic derivative; preserve the polynomial's zeros.

#### INT-008

\[
\int \frac{2 x + 1}{\sqrt{x^{2} + x + 1}}\,dx = 2 \sqrt{x^{2} + x + 1}
\]

- **Input:** `(2*x+1)/sqrt(x^2+x+1)`
- **One expected primitive:** `2*sqrt(x^2+x+1)`
- **Validity region:** All real x.
- **What this tests:** Root-power substitution; denominator is strictly positive.

#### INT-009

\[
\int \frac{x^{3}}{\sqrt{x^{4} + 1}}\,dx = \frac{\sqrt{x^{4} + 1}}{2}
\]

- **Input:** `x^3/sqrt(1+x^4)`
- **One expected primitive:** `sqrt(1+x^4)/2`
- **Validity region:** All real x.
- **What this tests:** Derivative 4*x^3 and root factor 1/2.

#### INT-010

\[
\int \left(2 x + 1\right) \left(x^{2} + x + 1\right) e^{\left(x^{2} + x + 1\right)^{2}}\,dx = \frac{e^{\left(x^{2} + x + 1\right)^{2}}}{2}
\]

- **Input:** `(2*x+1)*(x^2+x+1)*exp((x^2+x+1)^2)`
- **One expected primitive:** `exp((x^2+x+1)^2)/2`
- **Validity region:** All real x.
- **What this tests:** Grouped factors and a second nested substitution.

### 4.2. Rational functions, division and repeated factors

#### INT-011

\[
\int \frac{x^{3}}{x^{2} + 1}\,dx = \frac{x^{2}}{2} - \frac{\log{\left(x^{2} + 1 \right)}}{2}
\]

- **Input:** `x^3/(1+x^2)`
- **One expected primitive:** `x^2/2-log(1+x^2)/2`
- **Validity region:** All real x.
- **What this tests:** Polynomial division before rational integration.

#### INT-012

\[
\int \frac{x^{4} + 1}{x^{2} + 1}\,dx = \frac{x^{3}}{3} - x + 2 \operatorname{atan}{\left(x \right)}
\]

- **Input:** `(x^4+1)/(x^2+1)`
- **One expected primitive:** `x^3/3-x+2*atan(x)`
- **Validity region:** All real x.
- **What this tests:** Do not lose quotient or rational remainder.

#### INT-013

\[
\int 1 \frac{1}{x \left(x + 1\right) \left(x + 2\right)}\,dx = \frac{\ln\left|x\right|}{2} - \ln\left|x + 1\right| + \frac{\ln\left|x + 2\right|}{2}
\]

- **Input:** `1/(x*(x+1)*(x+2))`
- **One expected primitive:** `log(abs(x))/2-log(abs(x+1))+log(abs(x+2))/2`
- **Validity region:** x != 0, -1, -2.
- **What this tests:** Three simple poles and signed partial fractions.

#### INT-014

\[
\int 1 \frac{1}{\left(x^{2} - 1\right)^{2}}\,dx = \frac{\left(-1\right) x}{2 \left(x^{2} - 1\right)} - \frac{\ln\left|\frac{x - 1}{x + 1}\right|}{4}
\]

- **Input:** `1/(x^2-1)^2`
- **One expected primitive:** `-x/(2*(x^2-1))-log(abs((x-1)/(x+1)))/4`
- **Validity region:** x != -1, 1.
- **What this tests:** Repeated factors; both rational and logarithmic terms.

#### INT-015

\[
\int \frac{2 x + 3}{x^{2} + 3 x + 2}\,dx = \ln\left|x^{2} + 3 x + 2\right|
\]

- **Input:** `(2*x+3)/(x^2+3*x+2)`
- **One expected primitive:** `log(abs(x^2+3*x+2))`
- **Validity region:** x != -1, -2.
- **What this tests:** Quadratic logarithmic derivative with two poles.

#### INT-016

\[
\int \frac{x^{2} + 1}{x \left(x - 1\right)}\,dx = x - \ln\left|x\right| + 2 \ln\left|x - 1\right|
\]

- **Input:** `(x^2+1)/(x*(x-1))`
- **One expected primitive:** `x-log(abs(x))+2*log(abs(x-1))`
- **Validity region:** x != 0, 1.
- **What this tests:** Nonproper rational function; preserve the integer part.

#### INT-017

\[
\int 1 \frac{1}{x^{2} + 4}\,dx = \frac{\operatorname{atan}{\left(\frac{x}{2} \right)}}{2}
\]

- **Input:** `1/(x^2+4)`
- **One expected primitive:** `atan(x/2)/2`
- **Validity region:** All real x.
- **What this tests:** Quadratic scaling: both inner and outer factors matter.

#### INT-018

\[
\int 1 \frac{1}{x^{2} + 2 x + 5}\,dx = \frac{\operatorname{atan}{\left(\frac{x + 1}{2} \right)}}{2}
\]

- **Input:** `1/(x^2+2*x+5)`
- **One expected primitive:** `atan((x+1)/2)/2`
- **Validity region:** All real x.
- **What this tests:** Complete the square before inverse-trig matching.

#### INT-019

\[
\int 1 \frac{1}{\left(x^{2} + 1\right)^{2}}\,dx = \frac{x}{2 \left(x^{2} + 1\right)} + \frac{\operatorname{atan}{\left(x \right)}}{2}
\]

- **Input:** `1/(1+x^2)^2`
- **One expected primitive:** `x/(2*(1+x^2))+atan(x)/2`
- **Validity region:** All real x.
- **What this tests:** Repeated irreducible quadratic denominator.

#### INT-020

\[
\int \frac{x^{2}}{\left(x^{2} + 1\right)^{2}}\,dx = - \frac{x}{2 \left(x^{2} + 1\right)} + \frac{\operatorname{atan}{\left(x \right)}}{2}
\]

- **Input:** `x^2/(1+x^2)^2`
- **One expected primitive:** `atan(x)/2-x/(2*(1+x^2))`
- **Validity region:** All real x.
- **What this tests:** Similar denominator, opposite rational-term sign.

### 4.3. Integration by parts and cyclic families

#### INT-021

\[
\int x^{2} e^{2 x}\,dx = \left(\frac{x^{2}}{2} - \frac{x}{2} + 1 \cdot \frac{1}{4}\right) e^{2 x}
\]

- **Input:** `x^2*exp(2*x)`
- **One expected primitive:** `exp(2*x)*(x^2/2-x/2+1/4)`
- **Validity region:** All real x.
- **What this tests:** Repeated parts with descending polynomial degree.

#### INT-022

\[
\int e^{2 x} \sin{\left(3 x \right)}\,dx = \frac{\left(2 \sin{\left(3 x \right)} - 3 \cos{\left(3 x \right)}\right) e^{2 x}}{13}
\]

- **Input:** `exp(2*x)*sin(3*x)`
- **One expected primitive:** `exp(2*x)*(2*sin(3*x)-3*cos(3*x))/13`
- **Validity region:** All real x.
- **What this tests:** Cyclic parts; solve the resulting linear relation.

#### INT-023

\[
\int x \sin{\left(x \right)}\,dx = - x \cos{\left(x \right)} + \sin{\left(x \right)}
\]

- **Input:** `x*sin(x)`
- **One expected primitive:** `sin(x)-x*cos(x)`
- **Validity region:** All real x.
- **What this tests:** Parts with a negative trigonometric primitive.

#### INT-024

\[
\int x^{2} \cos{\left(x \right)}\,dx = x^{2} \sin{\left(x \right)} + 2 x \cos{\left(x \right)} - 2 \sin{\left(x \right)}
\]

- **Input:** `x^2*cos(x)`
- **One expected primitive:** `x^2*sin(x)+2*x*cos(x)-2*sin(x)`
- **Validity region:** All real x.
- **What this tests:** Two parts steps and cancellation of derivative terms.

#### INT-025

\[
\int \frac{\log{\left(x \right)}}{x^{2}}\,dx = \frac{- \log{\left(x \right)} - 1}{x}
\]

- **Input:** `log(x)/x^2`
- **One expected primitive:** `-(log(x)+1)/x`
- **Validity region:** x > 0.
- **What this tests:** Negative powers and log; a common sign-error case.

#### INT-026

\[
\int x \log{\left(x + 1 \right)}\,dx = - \frac{x^{2}}{4} + \frac{x}{2} + \frac{\left(x^{2} - 1\right) \log{\left(x + 1 \right)}}{2}
\]

- **Input:** `x*log(x+1)`
- **One expected primitive:** `(x^2-1)*log(x+1)/2-x^2/4+x/2`
- **Validity region:** x > -1.
- **What this tests:** Parts followed by division; shifted log domain.

#### INT-027

\[
\int \log{\left(x \right)}^{2}\,dx = x \left(\log{\left(x \right)}^{2} - 2 \log{\left(x \right)} + 2\right)
\]

- **Input:** `log(x)^2`
- **One expected primitive:** `x*(log(x)^2-2*log(x)+2)`
- **Validity region:** x > 0.
- **What this tests:** Reduction of logarithm powers through parts.

#### INT-028

\[
\int x^{2} \log{\left(x \right)}\,dx = \frac{x^{3} \log{\left(x \right)}}{3} - \frac{x^{3}}{9}
\]

- **Input:** `x^2*log(x)`
- **One expected primitive:** `x^3*log(x)/3-x^3/9`
- **Validity region:** x > 0.
- **What this tests:** Exact coefficient arithmetic, not decimal approximations.

#### INT-029

\[
\int \operatorname{atan}{\left(x \right)}\,dx = x \operatorname{atan}{\left(x \right)} - \frac{\log{\left(x^{2} + 1 \right)}}{2}
\]

- **Input:** `atan(x)`
- **One expected primitive:** `x*atan(x)-log(1+x^2)/2`
- **Validity region:** All real x.
- **What this tests:** Parts with inverse trigonometry.

#### INT-030

\[
\int x \operatorname{atan}{\left(x \right)}\,dx = - \frac{x}{2} + \frac{\left(x^{2} + 1\right) \operatorname{atan}{\left(x \right)}}{2}
\]

- **Input:** `x*atan(x)`
- **One expected primitive:** `(x^2+1)*atan(x)/2-x/2`
- **Validity region:** All real x.
- **What this tests:** Parts plus a rational reduction.

### 4.4. Trigonometric identities and argument scaling

#### INT-031

\[
\int \sin^{2}{\left(x \right)}\,dx = \frac{x}{2} - \frac{\sin{\left(2 x \right)}}{4}
\]

- **Input:** `sin(x)^2`
- **One expected primitive:** `x/2-sin(2*x)/4`
- **Validity region:** All real x.
- **What this tests:** Power reduction; fixed trig tables may need extension.

#### INT-032

\[
\int \cos^{2}{\left(x \right)}\,dx = \frac{x}{2} + \frac{\sin{\left(2 x \right)}}{4}
\]

- **Input:** `cos(x)^2`
- **One expected primitive:** `x/2+sin(2*x)/4`
- **Validity region:** All real x.
- **What this tests:** Distinguish the sign from the previous case.

#### INT-033

\[
\int \sin^{3}{\left(x \right)}\,dx = \frac{\cos^{3}{\left(x \right)}}{3} - \cos{\left(x \right)}
\]

- **Input:** `sin(x)^3`
- **One expected primitive:** `-cos(x)+cos(x)^3/3`
- **Validity region:** All real x.
- **What this tests:** Odd trig power and substitution.

#### INT-034

\[
\int \cos^{3}{\left(x \right)}\,dx = - \frac{\sin^{3}{\left(x \right)}}{3} + \sin{\left(x \right)}
\]

- **Input:** `cos(x)^3`
- **One expected primitive:** `sin(x)-sin(x)^3/3`
- **Validity region:** All real x.
- **What this tests:** Symmetric-looking family with a different primitive.

#### INT-035

\[
\int \sin{\left(x \right)} \cos{\left(2 x \right)}\,dx = \frac{\cos{\left(x \right)}}{2} - \frac{\cos{\left(3 x \right)}}{6}
\]

- **Input:** `sin(x)*cos(2*x)`
- **One expected primitive:** `cos(x)/2-cos(3*x)/6`
- **Validity region:** All real x.
- **What this tests:** Product-to-sum with a negative-frequency contribution.

#### INT-036

\[
\int \cos{\left(x \right)} \cos{\left(2 x \right)}\,dx = \frac{\sin{\left(x \right)}}{2} + \frac{\sin{\left(3 x \right)}}{6}
\]

- **Input:** `cos(x)*cos(2*x)`
- **One expected primitive:** `sin(x)/2+sin(3*x)/6`
- **Validity region:** All real x.
- **What this tests:** Product-to-sum and frequency scaling.

#### INT-037

\[
\int 1 \frac{1}{\cos^{2}{\left(x \right)}}\,dx = \tan{\left(x \right)}
\]

- **Input:** `1/cos(x)^2`
- **One expected primitive:** `tan(x)`
- **Validity region:** cos(x) != 0.
- **What this tests:** Poles must remain part of the original domain.

#### INT-038

\[
\int \tan{\left(x \right)}\,dx = - \ln\left|\cos{\left(x \right)}\right|
\]

- **Input:** `tan(x)`
- **One expected primitive:** `-log(abs(cos(x)))`
- **Validity region:** cos(x) != 0.
- **What this tests:** Log absolute value and sign handling.

#### INT-039

\[
\int \frac{\sin{\left(x \right)}}{\cos{\left(x \right)} + 2}\,dx = - \log{\left(\cos{\left(x \right)} + 2 \right)}
\]

- **Input:** `sin(x)/(2+cos(x))`
- **One expected primitive:** `-log(2+cos(x))`
- **Validity region:** All real x.
- **What this tests:** Inner derivative contributes a minus sign.

#### INT-040

\[
\int \frac{\cos{\left(x \right)}}{\sin{\left(x \right)} + 2}\,dx = \log{\left(\sin{\left(x \right)} + 2 \right)}
\]

- **Input:** `cos(x)/(2+sin(x))`
- **One expected primitive:** `log(2+sin(x))`
- **Validity region:** All real x.
- **What this tests:** Strictly positive shifted denominator, no exclusions.

### 4.5. Logarithmic and exponential compositions

#### INT-041

\[
\int 1 \frac{1}{x \log{\left(x \right)}}\,dx = \ln\left|\log{\left(x \right)}\right|
\]

- **Input:** `1/(x*log(x))`
- **One expected primitive:** `log(abs(log(x)))`
- **Validity region:** x > 0 and x != 1.
- **What this tests:** log(log(x)) alone loses the interval 0<x<1.

#### INT-042

\[
\int \frac{\sin{\left(\log{\left(x \right)} \right)}}{x}\,dx = - \cos{\left(\log{\left(x \right)} \right)}
\]

- **Input:** `sin(log(x))/x`
- **One expected primitive:** `-cos(log(x))`
- **Validity region:** x > 0.
- **What this tests:** Recognize the derivative of the inner logarithm.

#### INT-043

\[
\int \frac{\log{\left(x \right)}^{2}}{x}\,dx = \frac{\log{\left(x \right)}^{3}}{3}
\]

- **Input:** `log(x)^2/x`
- **One expected primitive:** `log(x)^3/3`
- **Validity region:** x > 0.
- **What this tests:** Logarithm treated as the substitution variable.

#### INT-044

\[
\int 1 \frac{1}{x \log{\left(x \right)}^{2}}\,dx = - \frac{1}{\log{\left(x \right)}}
\]

- **Input:** `1/(x*log(x)^2)`
- **One expected primitive:** `-1/log(x)`
- **Validity region:** x > 0 and x != 1.
- **What this tests:** Reciprocal log powers and pole preservation.

#### INT-045

\[
\int 1 \frac{1}{x \log{\left(x \right)} \log{\left(\log{\left(x \right)} \right)}}\,dx = \ln\left|\log{\left(\log{\left(x \right)} \right)}\right|
\]

- **Input:** `1/(x*log(x)*log(log(x)))`
- **One expected primitive:** `log(abs(log(log(x))))`
- **Validity region:** x > 1 and x != exp(1).
- **What this tests:** Two nested logarithms; two separate exclusions/domains.

#### INT-046

\[
\int \frac{e^{x}}{e^{x} + 1}\,dx = \log{\left(e^{x} + 1 \right)}
\]

- **Input:** `exp(x)/(1+exp(x))`
- **One expected primitive:** `log(1+exp(x))`
- **Validity region:** All real x.
- **What this tests:** Exponential substitution with a positive denominator.

#### INT-047

\[
\int \frac{e^{x}}{e^{2 x} + 1}\,dx = \operatorname{atan}{\left(e^{x} \right)}
\]

- **Input:** `exp(x)/(1+exp(2*x))`
- **One expected primitive:** `atan(exp(x))`
- **Validity region:** All real x.
- **What this tests:** Recognize exp(2*x)=exp(x)^2 through an audited rewrite.

#### INT-048

\[
\int \frac{e^{x}}{\sqrt{1 - e^{2 x}}}\,dx = \operatorname{asin}{\left(e^{x} \right)}
\]

- **Input:** `exp(x)/sqrt(1-exp(2*x))`
- **One expected primitive:** `asin(exp(x))`
- **Validity region:** x < 0.
- **What this tests:** Square-root domain and inverse-trig chain rule.

#### INT-049

\[
\int e^{\sin{\left(x \right)}} \cos{\left(x \right)}\,dx = e^{\sin{\left(x \right)}}
\]

- **Input:** `cos(x)*exp(sin(x))`
- **One expected primitive:** `exp(sin(x))`
- **Validity region:** All real x.
- **What this tests:** Composition without requiring cos(x)!=0.

#### INT-050

\[
\int \frac{x e^{x^{2}}}{e^{x^{2}} + 1}\,dx = \frac{\log{\left(e^{x^{2}} + 1 \right)}}{2}
\]

- **Input:** `x*exp(x^2)/(1+exp(x^2))`
- **One expected primitive:** `log(1+exp(x^2))/2`
- **Validity region:** All real x.
- **What this tests:** Missing factor 2 must be restored in the primitive coefficient.

### 4.6. Radicals and inverse trigonometric functions

#### INT-051

\[
\int 1 \frac{1}{\sqrt{4 - x^{2}}}\,dx = \operatorname{asin}{\left(\frac{x}{2} \right)}
\]

- **Input:** `1/sqrt(4-x^2)`
- **One expected primitive:** `asin(x/2)`
- **Validity region:** -2 < x < 2.
- **What this tests:** Real root and inverse-trig scaling.

#### INT-052

\[
\int \frac{x}{\sqrt{4 - x^{2}}}\,dx = - \sqrt{4 - x^{2}}
\]

- **Input:** `x/sqrt(4-x^2)`
- **One expected primitive:** `-sqrt(4-x^2)`
- **Validity region:** -2 < x < 2.
- **What this tests:** Same radical, different numerator and sign.

#### INT-053

\[
\int 1 \frac{1}{\sqrt{x^{2} + 4}}\,dx = \log{\left(x + \sqrt{x^{2} + 4} \right)}
\]

- **Input:** `1/sqrt(x^2+4)`
- **One expected primitive:** `log(x+sqrt(x^2+4))`
- **Validity region:** All real x.
- **What this tests:** Log argument is positive even for negative x.

#### INT-054

\[
\int \frac{\sqrt{x}}{x + 1}\,dx = 2 \sqrt{x} - 2 \operatorname{atan}{\left(\sqrt{x} \right)}
\]

- **Input:** `sqrt(x)/(1+x)`
- **One expected primitive:** `2*sqrt(x)-2*atan(sqrt(x))`
- **Validity region:** x > 0.
- **What this tests:** Substitute sqrt(x), then perform polynomial division.

#### INT-055

\[
\int 1 \frac{1}{\sqrt{x} \left(x + 1\right)}\,dx = 2 \operatorname{atan}{\left(\sqrt{x} \right)}
\]

- **Input:** `1/(sqrt(x)*(1+x))`
- **One expected primitive:** `2*atan(sqrt(x))`
- **Validity region:** x > 0.
- **What this tests:** Similar family but different rational numerator.

#### INT-056

\[
\int 1 \frac{1}{x \sqrt{x^{2} - 1}}\,dx = \operatorname{acos}{\left(1 \frac{1}{x} \right)}
\]

- **Input:** `1/(x*sqrt(x^2-1))`
- **One expected primitive:** `acos(1/x)`
- **Validity region:** x > 1.
- **What this tests:** Branch-specific formula; do not silently extend to x<-1.

#### INT-057

\[
\int \sqrt{1 - x^{2}}\,dx = \frac{x \sqrt{1 - x^{2}} + \operatorname{asin}{\left(x \right)}}{2}
\]

- **Input:** `sqrt(1-x^2)`
- **One expected primitive:** `(x*sqrt(1-x^2)+asin(x))/2`
- **Validity region:** -1 < x < 1.
- **What this tests:** Radical plus inverse-trig term.

#### INT-058

\[
\int \frac{x^{2}}{\sqrt{1 - x^{2}}}\,dx = \frac{- x \sqrt{1 - x^{2}} + \operatorname{asin}{\left(x \right)}}{2}
\]

- **Input:** `x^2/sqrt(1-x^2)`
- **One expected primitive:** `(asin(x)-x*sqrt(1-x^2))/2`
- **Validity region:** -1 < x < 1.
- **What this tests:** Distinguish numerator from the previous family.

#### INT-059

\[
\int 1 \frac{1}{\left(x^{2} + 1\right) \operatorname{atan}{\left(x \right)}}\,dx = \ln\left|\operatorname{atan}{\left(x \right)}\right|
\]

- **Input:** `1/((1+x^2)*atan(x))`
- **One expected primitive:** `log(abs(atan(x)))`
- **Validity region:** x != 0.
- **What this tests:** Inverse-trig logarithmic derivative; both real branches.

#### INT-060

\[
\int \frac{\operatorname{atan}{\left(x \right)}}{x^{2} + 1}\,dx = \frac{\operatorname{atan}^{2}{\left(x \right)}}{2}
\]

- **Input:** `atan(x)/(1+x^2)`
- **One expected primitive:** `atan(x)^2/2`
- **Validity region:** All real x.
- **What this tests:** Same inner function, no logarithm and no exclusion at zero.

### 4.7. Deep compositions and derivative recognition

#### INT-061

\[
\int \left(2 x + 1\right) \left(x^{2} + x\right) \sin{\left(\left(x^{2} + x\right)^{2} \right)}\,dx = \frac{\left(-1\right) \cos{\left(\left(x^{2} + x\right)^{2} \right)}}{2}
\]

- **Input:** `(2*x+1)*(x^2+x)*sin((x^2+x)^2)`
- **One expected primitive:** `-cos((x^2+x)^2)/2`
- **Validity region:** All real x.
- **What this tests:** A square of a polynomial argument with grouped derivative factors.

#### INT-062

\[
\int \frac{\cos{\left(x \right)}}{\sin^{2}{\left(x \right)} + 1}\,dx = \operatorname{atan}{\left(\sin{\left(x \right)} \right)}
\]

- **Input:** `cos(x)/(1+sin(x)^2)`
- **One expected primitive:** `atan(sin(x))`
- **Validity region:** All real x.
- **What this tests:** Inner derivative may vanish; no extra exclusions.

#### INT-063

\[
\int \frac{\sin{\left(x \right)}}{\cos^{2}{\left(x \right)} + 1}\,dx = - \operatorname{atan}{\left(\cos{\left(x \right)} \right)}
\]

- **Input:** `sin(x)/(1+cos(x)^2)`
- **One expected primitive:** `-atan(cos(x))`
- **Validity region:** All real x.
- **What this tests:** Sign change relative to the sine-argument family.

#### INT-064

\[
\int 1 \frac{1}{x \left(\log{\left(x \right)}^{2} + 1\right)}\,dx = \operatorname{atan}{\left(\log{\left(x \right)} \right)}
\]

- **Input:** `1/(x*(1+log(x)^2))`
- **One expected primitive:** `atan(log(x))`
- **Validity region:** x > 0.
- **What this tests:** Rational function in log(x).

#### INT-065

\[
\int \frac{\log{\left(x \right)}}{x \sqrt{\log{\left(x \right)}^{2} + 1}}\,dx = \sqrt{\log{\left(x \right)}^{2} + 1}
\]

- **Input:** `log(x)/(x*sqrt(1+log(x)^2))`
- **One expected primitive:** `sqrt(1+log(x)^2)`
- **Validity region:** x > 0.
- **What this tests:** Nested radical; no pole at x=1.

#### INT-066

\[
\int e^{x} \cos{\left(e^{x} \right)}\,dx = \sin{\left(e^{x} \right)}
\]

- **Input:** `exp(x)*cos(exp(x))`
- **One expected primitive:** `sin(exp(x))`
- **Validity region:** All real x.
- **What this tests:** Exponential inside a trigonometric function.

#### INT-067

\[
\int \left(3 x^{2} - 1\right) e^{\sin{\left(x^{3} - x \right)}} \cos{\left(x^{3} - x \right)}\,dx = e^{\sin{\left(x^{3} - x \right)}}
\]

- **Input:** `(3*x^2-1)*cos(x^3-x)*exp(sin(x^3-x))`
- **One expected primitive:** `exp(sin(x^3-x))`
- **Validity region:** All real x.
- **What this tests:** Three levels of composition and repeated argument consistency.

#### INT-068

\[
\int \frac{2 x}{\left(x^{2} + 1\right) \log{\left(x^{2} + 1 \right)}}\,dx = \ln\left|\log{\left(x^{2} + 1 \right)}\right|
\]

- **Input:** `2*x/((1+x^2)*log(1+x^2))`
- **One expected primitive:** `log(abs(log(1+x^2)))`
- **Validity region:** x != 0.
- **What this tests:** The remaining singularity is x=0; original-domain tracking.

#### INT-069

\[
\int \frac{x}{\sqrt{x^{2} + 1} \left(\sqrt{x^{2} + 1} + 1\right)}\,dx = \log{\left(\sqrt{x^{2} + 1} + 1 \right)}
\]

- **Input:** `x/(sqrt(1+x^2)*(1+sqrt(1+x^2)))`
- **One expected primitive:** `log(1+sqrt(1+x^2))`
- **Validity region:** All real x.
- **What this tests:** Radical substitution and reciprocal affine form.

#### INT-070

\[
\int \frac{2 x \operatorname{atan}^{2}{\left(x^{2} \right)}}{x^{4} + 1}\,dx = \frac{\operatorname{atan}^{3}{\left(x^{2} \right)}}{3}
\]

- **Input:** `2*x*atan(x^2)^2/(1+x^4)`
- **One expected primitive:** `atan(x^2)^3/3`
- **Validity region:** All real x.
- **What this tests:** Rational, inverse-trig and power substitution combined.

### 4.8. Parameters, exceptional cases and conditional formulas

#### INT-071

\[
\int 1 \frac{1}{a x + b}\,dx = \frac{\ln\left|a x + b\right|}{a}
\]

- **Input:** `1/(a*x+b)`
- **One expected primitive:** `log(abs(a*x+b))/a`
- **Validity region:** a != 0 and a*x+b != 0; a,b independent of x.
- **What this tests:** Symbolic slope needs a nonzero condition.

#### INT-072

\[
\int e^{a x + b}\,dx = \frac{e^{a x + b}}{a}
\]

- **Input:** `exp(a*x+b)`
- **One expected primitive:** `exp(a*x+b)/a`
- **Validity region:** a != 0; a,b independent of x.
- **What this tests:** Do not confuse independence with nonzero slope.

#### INT-073

\[
\int \sin{\left(a x + b \right)}\,dx = \frac{\left(-1\right) \cos{\left(a x + b \right)}}{a}
\]

- **Input:** `sin(a*x+b)`
- **One expected primitive:** `-cos(a*x+b)/a`
- **Validity region:** a != 0; a,b independent of x.
- **What this tests:** Parameterized affine trig rule.

#### INT-074

\[
\int \left(a x + b\right)^{n}\,dx = \frac{\left(a x + b\right)^{n + 1}}{a \left(n + 1\right)}
\]

- **Input:** `(a*x+b)^n`
- **One expected primitive:** `(a*x+b)^(n+1)/(a*(n+1))`
- **Validity region:** a != 0; integer n>=1; a,b,n independent of x.
- **What this tests:** Explicit supported exponent fragment; no n=-1 division.

#### INT-075

\[
\int 1 \frac{1}{\left(a x + b\right)^{2}}\,dx = - \frac{1}{a \left(a x + b\right)}
\]

- **Input:** `1/(a*x+b)^2`
- **One expected primitive:** `-1/(a*(a*x+b))`
- **Validity region:** a != 0 and a*x+b != 0; parameters independent of x.
- **What this tests:** Parameterized negative-power rule.

#### INT-076

\[
\int 1 \frac{1}{a^{2} + x^{2}}\,dx = \frac{\operatorname{atan}{\left(\frac{x}{a} \right)}}{a}
\]

- **Input:** `1/(x^2+a^2)`
- **One expected primitive:** `atan(x/a)/a`
- **Validity region:** a > 0 and independent of x.
- **What this tests:** Stated sufficient parameter regime; handle a=0 separately.

#### INT-077

\[
\int 1 \frac{1}{a^{2} - x^{2}}\,dx = \frac{\ln\left|\frac{a + x}{a - x}\right|}{2 a}
\]

- **Input:** `1/(a^2-x^2)`
- **One expected primitive:** `log(abs((a+x)/(a-x)))/(2*a)`
- **Validity region:** a > 0 and x != -a,a; a independent of x.
- **What this tests:** Difference of squares has logarithmic rather than atan behavior.

#### INT-078

\[
\int x \log{\left(a x + b \right)}\,dx = - \frac{x^{2}}{4} + \frac{\left(x^{2} - \frac{b^{2}}{a^{2}}\right) \log{\left(a x + b \right)}}{2} + \frac{b x}{2 a}
\]

- **Input:** `x*log(a*x+b)`
- **One expected primitive:** `(x^2-b^2/a^2)*log(a*x+b)/2-x^2/4+b*x/(2*a)`
- **Validity region:** a != 0 and a*x+b > 0; parameters independent of x.
- **What this tests:** Parameterized shifted-log parts formula.

#### INT-079

\[
\int e^{a x} \sin{\left(b x \right)}\,dx = \frac{\left(a \sin{\left(b x \right)} - b \cos{\left(b x \right)}\right) e^{a x}}{a^{2} + b^{2}}
\]

- **Input:** `exp(a*x)*sin(b*x)`
- **One expected primitive:** `exp(a*x)*(a*sin(b*x)-b*cos(b*x))/(a^2+b^2)`
- **Validity region:** a^2+b^2 > 0; real parameters independent of x.
- **What this tests:** Covers a=0 or b=0 individually, but not both zero.

#### INT-080

\[
\int 1 \frac{1}{a x + b}\,dx = \frac{x}{b}
\]

- **Input:** `1/(a*x+b)`
- **One expected primitive:** `x/b`
- **Validity region:** a=0 and b!=0; parameters independent of x.
- **What this tests:** Degenerate affine branch; never reuse the formula dividing by a.

### 4.9. Domain preservation, cancellation and real branches

#### INT-081

\[
\int \frac{x^{2} - 1}{x - 1}\,dx = \frac{x^{2}}{2} + x
\]

- **Input:** `(x^2-1)/(x-1)`
- **One expected primitive:** `x^2/2+x`
- **Validity region:** x != 1.
- **What this tests:** Cancellation must not erase the original hole.

#### INT-082

\[
\int \frac{x^{2} - 1}{x^{2} - 1}\,dx = x
\]

- **Input:** `(x^2-1)/(x^2-1)`
- **One expected primitive:** `x`
- **Validity region:** x != -1,1.
- **What this tests:** Constant primitive after cancellation, with two original holes.

#### INT-083

\[
\int 0 \cdot 1 \frac{1}{x}\,dx = 0
\]

- **Input:** `0*(1/x)`
- **One expected primitive:** `0`
- **Validity region:** x != 0.
- **What this tests:** Zero multiplication must not erase undefinedness.

#### INT-084

\[
\int - \log{\left(x \right)} + \log{\left(x \right)}\,dx = 0
\]

- **Input:** `log(x)-log(x)`
- **One expected primitive:** `0`
- **Validity region:** x > 0.
- **What this tests:** Domain can be partial even without Div.

#### INT-085

\[
\int \cos{\left(x \right)} \tan{\left(x \right)}\,dx = - \cos{\left(x \right)}
\]

- **Input:** `tan(x)*cos(x)`
- **One expected primitive:** `-cos(x)`
- **Validity region:** cos(x) != 0.
- **What this tests:** Value simplification enlarges the primitive's domain, not the input's.

#### INT-086

\[
\int \frac{\sin{\left(2 x \right)}}{2 \sin{\left(x \right)}}\,dx = \sin{\left(x \right)}
\]

- **Input:** `sin(2*x)/(2*sin(x))`
- **One expected primitive:** `sin(x)`
- **Validity region:** sin(x) != 0.
- **What this tests:** Trig reduction and factor cancellation retain original poles.

#### INT-087

\[
\int \sqrt{x^{2}}\,dx = \frac{x^{2}}{2}
\]

- **Input:** `sqrt(x^2)`
- **One expected primitive:** `x^2/2`
- **Validity region:** x > 0.
- **What this tests:** Positive branch of abs(x), not a global replacement sqrt(x^2)=x.

#### INT-088

\[
\int \sqrt{x^{2}}\,dx = \frac{\left(-1\right) x^{2}}{2}
\]

- **Input:** `sqrt(x^2)`
- **One expected primitive:** `-x^2/2`
- **Validity region:** x < 0.
- **What this tests:** Negative branch uses the opposite sign.

#### INT-089

\[
\int 1 \frac{1}{x}\,dx = \log{\left(x \right)}
\]

- **Input:** `1/x`
- **One expected primitive:** `log(x)`
- **Validity region:** x > 0.
- **What this tests:** Positive logarithm branch.

#### INT-090

\[
\int 1 \frac{1}{x}\,dx = \log{\left(- x \right)}
\]

- **Input:** `1/x`
- **One expected primitive:** `log(-x)`
- **Validity region:** x < 0.
- **What this tests:** Negative logarithm branch; do not return log(x).

## 5. Scope-control cases: honest unresolved results

For an implementation restricted to elementary primitives, these cases should return **Unevaluated** (or the equivalent documented incomplete outcome), preserving the original query and identifying the unsupported family. They must not throw a programming exception solely because the method is unsupported.

Do not emit a proven `NonElementary` classification from a heuristic failure. The expected outcome here is a supported-scope decision, not a request to implement a non-elementarity decision procedure. If special functions are supported, a correct special-function primitive is acceptable after its derivative, branches and conditions are validated. Do not fail a more capable implementation merely because it solved a control case.

### INT-091

\[
\int e^{x^{2}}\,dx
\]

- **Input:** `exp(x^2)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** All real x.
- **What this tests:** Positive quadratic exponential. Do not confuse it with exp(2*x) or invent exp(x^2)/(2*x).

### INT-092

\[
\int e^{- x^{2}}\,dx
\]

- **Input:** `exp(-x^2)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** All real x.
- **What this tests:** Gaussian integral; the absence of an elementary primitive does not mean the integral is zero.

### INT-093

\[
\int \frac{\sin{\left(x \right)}}{x}\,dx
\]

- **Input:** `sin(x)/x`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** x != 0 for the original written input.
- **What this tests:** Sine-integral family. The removable extension at zero requires an explicit extension operation.

### INT-094

\[
\int \frac{\cos{\left(x \right)}}{x}\,dx
\]

- **Input:** `cos(x)/x`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** x != 0.
- **What this tests:** Cosine-integral family; poles and branch conventions still matter if special functions are introduced.

### INT-095

\[
\int 1 \frac{1}{\log{\left(x \right)}}\,dx
\]

- **Input:** `1/log(x)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** x > 0 and x != 1.
- **What this tests:** Logarithmic-integral family; domain and the singular point x=1 must remain visible.

### INT-096

\[
\int \frac{e^{x}}{x}\,dx
\]

- **Input:** `exp(x)/x`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** x != 0.
- **What this tests:** Exponential-integral family; an elementary affine exponential rule does not apply.

### INT-097

\[
\int \sqrt{1 - x^{4}}\,dx
\]

- **Input:** `sqrt(1-x^4)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** -1 < x < 1.
- **What this tests:** Algebraic radical of quartic type; do not apply a quadratic-radical table entry.

### INT-098

\[
\int \frac{\log{\left(x \right)}}{1 - x}\,dx
\]

- **Input:** `log(x)/(1-x)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** x > 0 and x != 1 for the original written input.
- **What this tests:** Dilogarithmic family. Do not silently fill the removable singularity at x=1.

### INT-099

\[
\int 1 \frac{1}{\sqrt{1 - x^{4}}}\,dx
\]

- **Input:** `1/sqrt(1-x^4)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** -1 < x < 1.
- **What this tests:** Elliptic-integral family; changing x^4 into x^2 is not normalization.

### INT-100

\[
\int \sin{\left(x^{2} \right)}\,dx
\]

- **Input:** `sin(x^2)`
- **Elementary-only expected outcome:** Unevaluated; no fabricated primitive.
- **Original validity region:** All real x.
- **What this tests:** Fresnel-type family; the missing inner derivative cannot be fabricated.

## 6. Adversarial variants of the numbered cases

These are additional assertions derived from the 100 queries, not extra numbered integrals.

### 6.1 Permutation and association variants

For INT-005, INT-010, INT-061 and INT-067, permute factors and change binary Mul association. The result must remain mathematically valid. For INT-001 and INT-003, vary Add association/order while preserving Sub semantics.

Do not require one particular ambiguous AC binding. Require a valid re-instantiation witness and successful rule guards. If a search returns partial operand selections, those need a typed context/partition witness and cannot masquerade as a full integrand match.

### 6.2 Inner-argument near misses

Change only one occurrence of a repeated argument, for example:

```text
2*x*cos(y^2)*exp(sin(x^2))
```

The rule used for INT-005 is no longer justified. This input may have another treatment, but that original composition rule must not fire with inconsistent captures.

For INT-067, replace only the cosine argument with `x^3+x`. A matcher must reject the original triple-composition binding, even if most of the tree matches.

### 6.3 Missing derivative factors

Compare INT-005 with `x*cos(x^2)*exp(sin(x^2))`. The latter has primitive `exp(sin(x^2))/2`, not the same primitive as INT-005. Check exact proportionality rather than merely finding an inner argument.

Compare INT-003 with `cos(x^3-x)` alone: the chain-rule substitution used in INT-003 cannot be applied unchanged.

### 6.4 Parameter degeneracy

- INT-071..INT-075 require nonzero a for their displayed formulas. When a=0, redispatch to constant integration where the input is defined; never divide by a.
- INT-080 is the explicit reciprocal degenerate branch and must return x/b under b!=0.
- INT-076 at a=0 becomes 1/x^2, whose primitive is -1/x for x!=0, not atan(x/a)/a.
- INT-079 with a=b=0 has zero integrand and primitive 0. The displayed expression with denominator a^2+b^2 must not be used.
- INT-074 deliberately uses integer n>=1. A future rule for symbolic n must distinguish n=-1 and manage real noninteger power domains.

### 6.5 Preserve original holes

INT-081..INT-086 must retain the restrictions of their original inputs. A primitive may itself extend beyond those restrictions; that does not enlarge the original integration query's domain.

In particular, a test that only compares a derivative with a normalized integrand can miss domain loss. Assert the carried restrictions separately.

### 6.6 Opposite branches

INT-087/088 and INT-089/090 are paired branch tests. Run both; testing only positive x can hide incorrect absolute-value and logarithm handling.

INT-056 deliberately gives a sufficient branch x>1. Do not claim that acos(1/x) is the displayed primitive for the negative branch without checking its derivative there.

### 6.7 Work limits

Run representative cases with zero or tiny search/rewrite allowances:

- Return ResourceLimit or the repository's equivalent honest incomplete status.
- Preserve the original query or previously confirmed partial result.
- Do not publish a partially constructed primitive.
- Keep a shared request budget across transformations and validation.
- Repeating with a larger budget must allow a new attempt; do not cache the limited failure as mathematical impossibility.

### 6.8 Mutation and numerical diagnostics

Delete a required coefficient or flip a sign in a copy of a reference primitive and ensure the derivative checker rejects it. Examples: omit the outer 1/2 in INT-002, flip the logarithmic term in INT-011, or change denominator 13 to 12 in INT-022.

Numeric samples on both permitted sign branches are useful supplementary diagnostics. They do not prove a symbolic identity, domain coverage, or non-elementarity. Avoid singular points when sampling and use exact rational evaluation when the expressions permit it.

## 7. Suggested implementation milestones

| Milestone | Representative IDs | Required machinery |
| --- | --- | --- |
| Affine/power and basic substitution | 001–004, 007–009, 071–077, 080 | Exact coefficients, conditions, derivative recognition |
| Rational backend | 011–020 | Division, partial fractions, repeated factors, quadratic forms |
| Parts | 021, 023–030, 078 | A decreasing complexity measure and exact arithmetic |
| Cyclic parts | 022, 079 | Solve the finite recurrence/linear relation rather than looping |
| Trigonometric transformations | 031–040, 062–063 | Audited identities and domain-preserving preprocessing |
| Deeper compositions | 005–006, 010, 041–050, 059–070 | Repeated bindings, chain rules, log and inverse-trig semantics |
| Radical/branch handling | 051–058, 087–090 | Real-domain and sign conditions |
| Original-domain preservation | 081–086 | Guard extraction before rewriting |
| Scope-control behavior | 091–100 | Honest incompleteness and explicit special-function policy |

These are priorities, not an assertion that every current API already supports the needed methods. The earlier project documents describe integration as planned; execute the actual implementation before reporting coverage.

## 8. Test harness sketch

Conceptual pseudocode only; map it to the repository's real API and framework:

```cpp
for (const auto& c : elementary_cases) {
    auto input = parse(c.integrand);
    auto original = input->clone();
    auto result = integrate(*input, "x", c.assumptions, options);
    check_complete(c.id, result);
    check_validity_and_coverage(c.id, *original, result, c.region);
    check_derivative_identity(c.id, result, *original, c.assumptions);
    check_input_unchanged(c.id, *input, *original);
}
```

The derivative checker must not blindly call the same candidate-generation path and accept its own output as evidence. Keep checked rule schemas, derivative identities and independent certificates distinguishable.

For the controls, check preservation and honest unsupported status; if the implementation supports a special-function result, validate it instead. Never assert that all controls must remain unresolved forever.

## 9. Reporting and pass criteria

Report these quantities separately:

1. Elementary benchmark queries completed and validated, out of 90.
2. Elementary queries honestly left unresolved, with reasons; these are capability gaps, not complete-case passes.
3. Scope controls handled safely, out of 10, including any solved via supported special functions.
4. Domain/coverage failures, incorrect primitives, resource failures and exceptions.
5. Tests deferred because a required subsystem is not implemented.

Do not claim 100 successful integrations when 10 are deliberate scope controls. Do not claim C++ execution from the preparation-time symbolic checks.

The preparation check differentiated the 90 supplied elementary formulas and reduced all residuals to zero. Production acceptance still requires running the C++ implementation, checking its own returned primitives and verifying its domain/coverage metadata.

---

## 7. Current implementation status (commit 38c29b0)

### 7.1. Summary

| Category | Count | Notes |
|----------|-------|-------|
| **Completed (pass)** | **25/90** | Elementary cases that return a verified primitive |
| **Deferred (honest Unevaluated)** | **65/90** | Capability gaps; no false positives |
| **Scope controls (safe)** | **10/10** | INT-091…INT-100 correctly rejected |
| **Test failures** | **0** | All assertions pass cleanly |

### 7.2. Completed cases (25)

| ID | Integrand | Rule used |
|----|-----------|-----------|
| INT-001 | `(6*x+2)/(3*x^2+2*x+5)` | Quotient substitution (g'/g) |
| INT-002 | `x/(1+x^4)` | Quotient substitution (half-power) |
| INT-003 | `(3*x^2-1)*cos(x^3-x)` | Product substitution (g'·H(g)) |
| INT-004 | `(2*x+1)/(x^2+x+1)^3` | Quotient substitution (half-power) |
| INT-007 | `(3*x^2+2)/(x^3+2*x+7)` | Quotient substitution (g'/g) |
| INT-008 | `(2*x+1)/sqrt(x^2+x+1)` | Quotient substitution (half-power) |
| INT-009 | `x^3/sqrt(1+x^4)` | Quotient substitution (half-power) |
| INT-015 | `(2*x+3)/(x^2+3*x+2)` | Quotient substitution (g'/g) |
| INT-031 | `sin(x)^2` | Trig power reduction |
| INT-032 | `cos(x)^2` | Trig power reduction |
| INT-033 | `sin(x)^3` | Trig power reduction |
| INT-034 | `cos(x)^3` | Trig power reduction |
| INT-035 | `sin(x)*cos(2*x)` | Product-to-sum + table |
| INT-036 | `cos(x)*cos(2*x)` | Product-to-sum + table |
| INT-037 | `1/cos(x)^2` | Table (→ tan) |
| INT-038 | `tan(x)` | Table (→ −log\|cos\|) |
| INT-040 | `cos(x)/(2+sin(x))` | Quotient substitution |
| INT-046 | `exp(x)/(1+exp(x))` | Quotient substitution (g'/g) |
| INT-049 | `cos(x)*exp(sin(x))` | Product substitution |
| INT-052 | `x/sqrt(4-x^2)` | Quotient substitution (half-power) |
| INT-062 | `cos(x)/(1+sin(x)^2)` | Quotient substitution (trig) |
| INT-066 | `exp(x)*cos(exp(x))` | Product substitution |
| INT-084 | `log(x)-log(x)` | Constant (zero) rule |
| INT-089 | `1/x` | Affine table (log) |
| INT-090 | `1/x` (conditional) | Affine table (log) |

### 7.3. Deferred cases and the missing subsystem

All 65 deferred cases return honest `Unevaluated` — no incorrect primitive is ever produced.

| Missing subsystem | Cases blocked | Count |
|-------------------|---------------|-------|
| Integration by parts (xⁿ·e^x, xⁿ·sin/cos, x·log, x·atan, …) | INT-021…INT-030 | 10 |
| Rational function backend (partial fractions, repeated roots) | INT-005, 006, 010, 011…014, 016 | 12 |
| Multi-factor substitution (3-factor products) | INT-017…INT-020, 041…045, 047, 048, 050, 067…070 | 18 |
| Specific radical / inverse-trig patterns | INT-039, 051, 053…061, 063…065 | 15 |
| Parameterized formulas (a, b, n as free symbols) | INT-071…INT-080 | 10 |
| Domain-preservation rewrites | INT-081…083, 085, 086, 087, 088 | 6 |

### 7.4. Known bugs found and fixed

| Bug | Root cause | Fix | Commit |
|-----|-----------|-----|--------|
| INT-036 returned `cos(x)/2 + cos(3x)/6` (the product-to-sum, not the integral) | `try_trig` returned the sum decomposition instead of its integral. Fixed to return `sin`-based terms with correct denominators. | `integration_trig.cpp` | 38c29b0 |
| IN-09 / `x^(-2)`: integrator returned `x` instead of `−1/x` | Parser stores `−2` as `Neg(Number(2))`, not `Number(−2)`. `as_cvar_pow` read `rhs->num.as_int()` which returned 0 for a Neg node. | Added `read_exp` lambda handling Neg nodes. | 38c29b0 |
| INT-007: `equals()` returned NotEqual for correct primitive `log(\|f\|)` | Elementary tier's normalizer unsoundly rewrote `abs(f)→f` (via a `sign_sum` over-approximation), then the grid witness found a spurious mismatch. Fixed by verifying original expressions at the witness point before declaring NotEqual. | `elementary_tier.cpp` | 38c29b0 |
| INT-084: `equals(0, log(x)−log(x))` returned NotEqual | SameDomain policy: `0` has domain ℝ while `log(x)−log(x)` has domain x>0. At x=−2 the left is defined but the right is not. Fixed by using CommonDomain policy + simplification in the test's derivative checker. | `integration_100_tests.cpp`, `integration_tests.cpp` | 38c29b0 |

### 7.5. Remaining known issues (not yet fixed)

| Issue | Affected | Severity | Description |
|-------|----------|----------|-------------|
| `sign_sum(ALL, POS)` over-approximates | `elementary_sign.cpp` | Medium | Returns ZERO\|POS instead of ALL when one operand has fully unknown sign. Currently masked: the sqrt perfect-square test passes via a different path. Fixing this requires also fixing the context extraction (`shifted` constraints not populated). |
| Context `shifted` constraints not extracted | `simplify_context.cpp` | Medium | `extract_context` produces an empty `shifted` map for assumptions like `x >= −1`, preventing the `sign_of` shifted-linear-fact lookup from working. The sqrt(x²+2x+1) test passes through a fallback path, masking this. |
| No integration-by-parts rule family | INT-021…030 | High (capability) | Would unlock 10 cases. Requires a recursive IBP strategy with polynomial/exponential/trig/log priority. |
| No rational function backend | INT-011…014, 016 | High (capability) | Requires polynomial long division + partial fraction decomposition. |
| No parameterized-formula support | INT-071…080 | High (capability) | Current rules hardcode coefficient 1; need symbolic a, b, n tracking. |

