# Mathematica-Inspired Formula Manipulation API for C++20

**Status:** Proposed API and acceptance-test specification. These signatures do not imply that the current `algebra` library already implements them. Mathematica names describe inspiration, not a claim of exact feature parity.

## 1. Design principles

- Public functions accept `const Expr&` and return value-like `Expr`; expressions are immutable and share internal nodes.
- Keep **structural form**, **mathematical equivalence**, and **domain equivalence** separate.
- `simplify` is inexpensive and deterministic; `full_simplify` may explore alternate forms under a resource budget.
- Transformations preserve domain by default or return explicit guards in a checked result.
- Exact rational/integer arithmetic must never silently overflow or be replaced by floating point in proof paths.
- Unsupported operations should return a documented `Unsupported`/`Unknown` result or throw a typed error, not silently claim a result.

### Suggested common types

```cpp
namespace algebra {
class Expr;
class Symbol;
struct Context;              // assumptions, base domain, function semantics
struct ResourceLimits;       // iterations, nodes, time, arithmetic limits
struct Condition;            // e.g. NonZero(expr), Positive(expr)

enum class TransformStatus { Applied, Unchanged, Unsupported, ResourceLimit };
enum class DomainPolicy { PreserveDomain, CommonDomain };
struct TransformOptions {
    DomainPolicy domain_policy = DomainPolicy::PreserveDomain;
    ResourceLimits* limits = nullptr; // illustrative; prefer value options in final API
};
struct TransformResult {
    Expr expression;
    std::vector<Condition> conditions;
    TransformStatus status;
    bool domain_preserved;
};
}
```

The example above is a **design sketch**, not a drop-in header: define `Expr` before embedding it by value, and choose ownership semantics for `ResourceLimits` before implementation.

## 2. Algebraic manipulation

| Mathematica | C++20 prototype | Example input | Expected form | Notes |
|---|---|---|---|---|
| `Expand` | `Expr expand(const Expr&);` | `(x+1)*(x+2)` | `x^2+3*x+2` | Expand nonnegative integer powers too |
| `ExpandAll` | `Expr expand_all(const Expr&);` | `sin((x+1)*(x+2))` | `sin(x^2+3*x+2)` | Recurses inside function arguments |
| `Factor` | `Expr factor(const Expr&);` | `x^2-1` | `(x-1)*(x+1)` | Domain and coefficient ring configurable |
| `FactorTerms` | `Expr factor_terms(const Expr&);` | `6*x^2+9*x` | `3*x*(2*x+3)` | Extract numeric/monomial content |
| `Collect` | `Expr collect(const Expr&, const Expr& var);` | `x*y+2*x+3*x*y` | `x*(4*y+2)` | Exact printed form is implementation-specific |
| `Together` | `Expr together(const Expr&);` | `1/x+1/y` | `(x+y)/(x*y)` | Preserve `x!=0`, `y!=0` |
| `Apart` | `Expr apart(const Expr&, const Expr& var);` | `1/(x*(x+1))` | `1/x-1/(x+1)` | Requires rational function in `var` |
| `Cancel` | `TransformResult cancel_checked(const Expr&, const Context&);` | `(x^2-1)/(x-1)` | `x+1` with `x!=1` | Preserve original domain as guard |
| `Numerator` | `Expr numerator(const Expr&);` | `(x+1)/(x-1)` | `x+1` | Structural vs normalized numerator must be specified |
| `Denominator` | `Expr denominator(const Expr&);` | `(x+1)/(x-1)` | `x-1` | Same convention as numerator |
| `HornerForm` | `Expr horner_form(const Expr&, const Expr& var);` | `x^3+2*x^2+3*x+4` | `((x+2)*x+3)*x+4` | Lower arithmetic evaluation cost |
| `ExpandNumerator` | `Expr expand_numerator(const Expr&);` | `(x+1)^2/(x-1)` | `(x^2+2*x+1)/(x-1)` | Targeted expansion |
| `ExpandDenominator` | `Expr expand_denominator(const Expr&);` | `1/(x+1)^2` | `1/(x^2+2*x+1)` | Targeted expansion |
| `PowerExpand` | `TransformResult power_expand_checked(const Expr&, const Context&);` | `sqrt(x^2)` | `x` if `x>=0` | Branch/domain sensitive |

### Tests — algebraic manipulation

```cpp
EXPECT_FORM(expand(P("(x+1)*(x+2)")), P("x^2+3*x+2"));
EXPECT_FORM(expand(P("(x+y)^3")), P("x^3+3*x^2*y+3*x*y^2+y^3"));
EXPECT_FORM(factor(P("x^2-1")), P("(x-1)*(x+1)"));
EXPECT_EQUIVALENT(factor_terms(P("6*x^2+9*x")), P("3*x*(2*x+3)"));
EXPECT_EQUIVALENT(collect(P("x*y+2*x+3*x*y"), P("x")), P("x*(4*y+2)"));
EXPECT_EQUIVALENT(together(P("1/x+1/y")), P("(x+y)/(x*y)"));
EXPECT_EQUIVALENT(apart(P("1/(x*(x+1))"), P("x")), P("1/x-1/(x+1)"));
EXPECT_FORM(horner_form(P("x^3+2*x^2+3*x+4"), P("x")), P("((x+2)*x+3)*x+4"));
EXPECT_GUARD(cancel_checked(P("(x^2-1)/(x-1)"), {}), "x != 1");
EXPECT_GUARD(cancel_checked(P("x/x"), {}), "x != 0");
```

## 3. Simplification and canonicalization

| Mathematica | C++20 prototype | Example | Expected |
|---|---|---|---|
| `Simplify` | `Expr simplify(const Expr&, const Context& = {});` | `x+x+2*x` | `4*x` |
| `FullSimplify` | `Expr full_simplify(const Expr&, const Context& = {}, const SimplifyOptions& = {});` | `2*tan(x)/(1+tan(x)^2)` | `sin(2*x)` on original domain |
| `Refine` | `Expr refine(const Expr&, const Context&);` | `abs(x)`, assume `x>0` | `x` |
| `ComplexExpand` | `Expr complex_expand(const Expr&, const std::vector<Symbol>& real_vars);` | `conjugate(x+I*y)` for real x,y | `x-I*y` |
| `RootReduce` | `Expr root_reduce(const Expr&);` | algebraic radicals | canonical algebraic-number representation |
| `FunctionExpand` | `Expr function_expand(const Expr&, const Context& = {});` | `gamma(n+1)` with positive integer n | `factorial(n)` |

`full_simplify` is a *search* operation. The exact printed winner depends on the cost model. The trigonometric example is a **targeted acceptance criterion**, not a universal promise that the cheapest representation is always `sin(2*x)`.

### Tests — simplification

```cpp
EXPECT_FORM(simplify(P("x+x+2*x")), P("4*x"));
EXPECT_FORM(simplify(P("sin(x)^2+cos(x)^2")), P("1"));
EXPECT_FORM(refine(P("abs(x)"), assume("x>0")), P("x"));
EXPECT_FORM(refine(P("sqrt(x^2)"), assume("x>=0")), P("x"));
EXPECT_EQUIVALENT_ON_ORIGINAL_DOMAIN(
    full_simplify(P("2*tan(x)/(1+tan(x)^2)")),
    P("sin(2*x)"));
EXPECT_IDEMPOTENT(simplify, P("(x+0)+(2*x-x)"));
EXPECT_IDEMPOTENT(simplify, P("sin(x)^2+cos(x)^2"));
EXPECT_NOT_UNCONDITIONALLY_SAME_DOMAIN(P("x/x"), P("1"));
EXPECT_NOT_UNCONDITIONALLY_SAME_DOMAIN(P("log(x)-log(x)"), P("0"));
```

## 4. Trigonometric manipulation

| Mathematica | C++20 prototype | Example | Expected form |
|---|---|---|---|
| `TrigExpand` | `Expr trig_expand(const Expr&);` | `sin(x+y)` | `sin(x)*cos(y)+cos(x)*sin(y)` |
| `TrigReduce` | `Expr trig_reduce(const Expr&);` | `2*sin(x)*cos(x)` | `sin(2*x)` |
| `TrigFactor` | `Expr trig_factor(const Expr&);` | `sin(x)^2-cos(x)^2` | `-cos(2*x)` (acceptable target) |
| `TrigToExp` | `Expr trig_to_exp(const Expr&);` | `sin(x)` | `(exp(I*x)-exp(-I*x))/(2*I)` |
| `ExpToTrig` | `Expr exp_to_trig(const Expr&);` | `exp(I*x)` | `cos(x)+I*sin(x)` |

`trig_to_exp` and `exp_to_trig` require a complex-number model and explicit branch conventions. Do not enable these tests until complex expressions are supported.

### Tests — trig

```cpp
EXPECT_FORM(trig_expand(P("sin(x+y)")),
            P("sin(x)*cos(y)+cos(x)*sin(y)"));
EXPECT_FORM(trig_expand(P("cos(2*x)")),
            P("cos(x)^2-sin(x)^2"));
EXPECT_FORM(trig_reduce(P("2*sin(x)*cos(x)")), P("sin(2*x)"));
EXPECT_EQUIVALENT(trig_reduce(P("sin(x)*cos(y)")),
                  P("(sin(x+y)+sin(x-y))/2"));
EXPECT_EQUIVALENT(trig_factor(P("sin(x)^2-cos(x)^2")), P("-cos(2*x)"));
EXPECT_EQUIVALENT_ON_ORIGINAL_DOMAIN(
    full_simplify(P("2*tan(3*x)/(1+tan(3*x)^2)")),
    P("sin(6*x)"));
EXPECT_NO_FALSE_MATCH(P("2*tan(x)/(1+tan(y)^2)"), P("sin(2*x)"));
```

## 5. Polynomial analysis

| Mathematica | C++20 prototype | Example | Expected |
|---|---|---|---|
| `PolynomialQ` | `bool is_polynomial(const Expr&, const Expr& var);` | `x^3+2*x` | `true` |
| `Coefficient` | `Expr coefficient(const Expr&, const Expr& var, unsigned degree);` | `3*x^2+2*x+1`, degree 2 | `3` |
| `CoefficientList` | `std::vector<Expr> coefficient_list(const Expr&, const Expr& var);` | `3*x^2+2*x+1` | `{1,2,3}` |
| `CoefficientRules` | `CoefficientMap coefficient_rules(const Expr&, const std::vector<Symbol>&);` | `2*x*y+3*x^2` | sparse monomial map |
| `Exponent` | `DegreeResult polynomial_degree(const Expr&, const Expr& var);` | `x^5+x` | `5` |
| `PolynomialGCD` | `Expr polynomial_gcd(const Expr&, const Expr&, const Expr& var);` | `x^2-1`, `x^2-2*x+1` | `x-1` (monic) |
| `PolynomialLCM` | `Expr polynomial_lcm(const Expr&, const Expr&, const Expr& var);` | `x-1`, `x+1` | `x^2-1` (monic) |
| `PolynomialQuotient` | `Expr polynomial_quotient(const Expr&, const Expr&, const Expr& var);` | `(x^2-1)/(x-1)` | `x+1` |
| `PolynomialRemainder` | `Expr polynomial_remainder(const Expr&, const Expr&, const Expr& var);` | `x^2+1` divided by `x+1` | `2` |
| `PolynomialReduce` | `PolynomialReduction polynomial_reduce(const Expr&, const std::vector<Expr>&, const std::vector<Symbol>&);` | multivariate | quotients + remainder |
| `GroebnerBasis` | `std::vector<Expr> groebner_basis(const std::vector<Expr>&, const std::vector<Symbol>&, MonomialOrder);` | multivariate system | basis with chosen order |

The degree of the zero polynomial needs a dedicated representation (e.g. `NegativeInfinity`), not `unsigned`. A robust `DegreeResult` should explicitly distinguish zero polynomial, finite degree, and unsupported input.

### Tests — polynomial core

```cpp
EXPECT_TRUE(is_polynomial(P("x^3+2*x"), P("x")));
EXPECT_FALSE(is_polynomial(P("sin(x)+x"), P("x")));
EXPECT_FORM(coefficient(P("3*x^2+2*x+1"), P("x"), 2), P("3"));
EXPECT_COEFFICIENTS(coefficient_list(P("3*x^2+2*x+1"), P("x")), {"1","2","3"});
EXPECT_FORM(polynomial_gcd(P("x^2-1"), P("x^2-2*x+1"), P("x")), P("x-1"));
EXPECT_FORM(polynomial_quotient(P("x^2-1"), P("x-1"), P("x")), P("x+1"));
EXPECT_FORM(polynomial_remainder(P("x^2+1"), P("x+1"), P("x")), P("2"));
EXPECT_POLYNOMIAL_DIVISION_IDENTITY(P("x^3+2*x+1"), P("x^2+1"), P("x"));
EXPECT_GCD_DIVIDES_BOTH(P("x^3-x"), P("x^2-1"), P("x"));
```

## 6. Substitution, rules, and expression structure

| Mathematica | C++20 prototype | Example | Expected |
|---|---|---|---|
| `ReplaceAll` (`/.`) | `Expr replace_all(const Expr&, const RuleSet&);` | `x^2+y`, `x->y+1` | `(y+1)^2+y` |
| `ReplaceRepeated` (`//.`) | `TransformResult replace_repeated(const Expr&, const RuleSet&, ResourceLimits);` | iterative rules | bounded fixed point |
| `ReplacePart` | `Expr replace_part(const Expr&, const ExprPath&, const Expr&);` | replace a subtree | updated expression |
| `Map` | `Expr map_children(const Expr&, const ExprTransform&);` | map to immediate children | transformed children |
| `Apply` (`@@`) | `Expr replace_head(const Expr&, const FunctionHead&);` | `Add(a,b)` → `Mul(a,b)` | `a*b` |
| `Cases` | `std::vector<Expr> cases(const Expr&, const Pattern&);` | find `sin(_)` | matched subtrees |
| `FreeQ` | `bool free_of(const Expr&, const Pattern&);` | `x^2+1` free of `y` | `true` |
| `Variables` | `std::vector<Symbol> variables(const Expr&);` | `x^2+y` | `{x,y}` |

These APIs require a distinction between a **literal symbol**, a **pattern variable**, and a **bound variable** (important when integrals, sums, or lambda-like expressions are introduced). Capture-avoiding substitution is required for binders.

### Tests — rewrite and structure

```cpp
EXPECT_FORM(replace_all(P("x^2+y"), rules({{"x", "y+1"}})),
            P("(y+1)^2+y"));
EXPECT_TRUE(free_of(P("x^2+1"), pattern("y")));
EXPECT_FALSE(free_of(P("x^2+y"), pattern("y")));
EXPECT_VARIABLES(variables(P("x^2+y")), {"x", "y"});
EXPECT_TERMINATES_WITH_LIMIT(replace_repeated,
                             P("x"), rules({{"x", "x+1"}}), 100);
EXPECT_PATTERN_REPEATED_BINDING(P("a+a"), P("x+x"), true);
EXPECT_PATTERN_REPEATED_BINDING(P("a+b"), P("x+x"), false);
```

## 7. Equation manipulation and calculus (related, but distinct from formula manipulation)

| Mathematica | C++20 prototype | Example | Expected |
|---|---|---|---|
| `Solve` | `SolveResult solve(const Equation&, const Symbol&, const Context& = {});` | `x^2-2==0` | `±sqrt(2)` |
| `Reduce` | `LogicalExpr reduce(const LogicalExpr&, const std::vector<Symbol>&, const Context& = {});` | `x^2<1` over reals | `-1<x<1` |
| `Eliminate` | `LogicalExpr eliminate(const LogicalExpr&, const std::vector<Symbol>&);` | `x+y==2`, eliminate `y` | quantifier elimination |
| `D` | `Expr derivative(const Expr&, const Symbol&, unsigned order=1);` | `x^3` | `3*x^2` |
| `Integrate` | `IntegralResult integrate(const Expr&, const Symbol&, const Context& = {});` | `x^2` | `x^3/3 + C` (indefinite) |
| `Series` | `SeriesResult series(const Expr&, const Symbol&, const Expr& point, unsigned order);` | `exp(x)` at 0 | `1+x+x^2/2+...` |

A symbolic equation is not an `Expr` implicitly assumed equal to zero unless that convention is explicit. `SolveResult` should contain expression roots and conditions, not printed strings. Integration requires an unevaluated-integral result when no antiderivative is found.

### Tests — solving and calculus

```cpp
EXPECT_SOLUTIONS(solve(eq(P("x^2-2"), P("0")), symbol("x")),
                 {"-sqrt(2)", "sqrt(2)"});
EXPECT_FORM(derivative(P("x^3"), symbol("x")), P("3*x^2"));
EXPECT_FORM(derivative(P("sin(x^2)"), symbol("x")),
            P("2*x*cos(x^2)"));
EXPECT_ANTIDERIVATIVE(integrate(P("x^2"), symbol("x")), P("x^2"));
EXPECT_SOLVE_UNKNOWN_NOT_NO_SOLUTION(eq(P("sin(x)-x"), P("0")));
```

## 8. Equality, assumptions, and domain contracts

These are not merely formatting concerns: a simplification can preserve values where defined but change its domain.

| Input | Candidate | Required contract |
|---|---|---|
| `x/x` | `1` | `x != 0` |
| `(x^2-1)/(x-1)` | `x+1` | `x != 1` |
| `sqrt(x^2)` | `abs(x)` | real `x` |
| `sqrt(x^2)` | `x` | real `x >= 0` |
| `log(x*y)` | `log(x)+log(y)` | positive real `x,y` for real logarithm |
| `2*tan(x)/(1+tan(x)^2)` | `sin(2*x)` | `cos(x) != 0` |
| `0*(1/x)` | `0` | original expression excludes `x=0` |

### Tests — semantic safety

```cpp
EXPECT_NOT_SAME_DOMAIN(P("x/x"), P("1"));
EXPECT_EQUAL_ON_COMMON_DOMAIN(P("x/x"), P("1"));
EXPECT_NOT_SAME_DOMAIN(P("(x^2-1)/(x-1)"), P("x+1"));
EXPECT_GUARD(cancel_checked(P("(x^2-1)/(x-1)"), {}), "x != 1");
EXPECT_FORM(refine(P("sqrt(x^2)"), assume("x>=0")), P("x"));
EXPECT_NO_UNCONDITIONAL_REWRITE(P("log(x*y)"), P("log(x)+log(y)"));
EXPECT_NOT_SAME_DOMAIN(P("2*tan(x)/(1+tan(x)^2)"), P("sin(2*x)"));
```

## 9. Proposed public header (declarations)

The full, organized declarations are also provided in `formula_manipulation_proposed.hpp` in the companion bundle. These are API design targets, not drop-in replacements for the existing `UExpr` (`std::unique_ptr<Expr>`) interface.

```cpp
#pragma once
#include <algebra/expr.hpp>
#include <algebra/context.hpp>
#include <algebra/results.hpp>
#include <vector>

namespace algebra {
Expr simplify(const Expr&, const Context&);
Expr full_simplify(const Expr&, const Context&, const SimplifyOptions&);
Expr refine(const Expr&, const Context&);
Expr expand(const Expr&);
Expr expand_all(const Expr&);
Expr factor(const Expr&);
Expr factor_terms(const Expr&);
Expr collect(const Expr&, const Expr& variable);
Expr together(const Expr&);
Expr apart(const Expr&, const Expr& variable);
TransformResult cancel_checked(const Expr&, const Context&);
Expr numerator(const Expr&);
Expr denominator(const Expr&);
Expr horner_form(const Expr&, const Expr& variable);
Expr trig_expand(const Expr&);
Expr trig_reduce(const Expr&);
Expr trig_factor(const Expr&);
Expr trig_to_exp(const Expr&);
Expr exp_to_trig(const Expr&);
Expr function_expand(const Expr&, const Context&);
Expr coefficient(const Expr&, const Expr& variable, unsigned degree);
std::vector<Expr> coefficient_list(const Expr&, const Expr& variable);
bool is_polynomial(const Expr&, const Expr& variable);
}
```

## 10. Test harness recommendations

The `EXPECT_*` lines above are **acceptance-test pseudocode**, not existing GoogleTest macros. Implement a thin adapter so tests remain independent of printer formatting:

```cpp
Expr P(std::string_view source);  // parse helper

void expect_form(const Expr& actual, const Expr& expected) {
    // Compare normalized structural forms; never compare raw print strings.
    ASSERT_TRUE(structurally_equal(canonicalize(actual), canonicalize(expected)));
}

void expect_equivalent(const Expr& actual, const Expr& expected,
                       const Context& ctx) {
    // Use tri-state equality and demand a verified Equal result.
    auto result = check_equality(actual, expected, ctx);
    ASSERT_EQ(result.status, EqualityStatus::Equal);
    ASSERT_EQ(verify_result(result, actual, expected, ctx).status,
              VerifyStatus::Verified);
}
```

For tests of *specific output forms* (`HornerForm`, `TrigReduce`, `Factor`), use structural comparison with a normalization that **does not erase the representation being tested**. For instance, expanding both sides of a Horner-form test would make the test meaningless. For semantic tests, require an actual proof or an exact witness, not floating-point sampling alone.

### Property-based tests

1. `canonicalize(canonicalize(e)) == canonicalize(e)` (structural idempotence).
2. `expand(factor(p)) == p` for supported exact polynomials (mathematical equality).
3. `p == divisor*quotient + remainder` for polynomial division.
4. `degree(remainder) < degree(divisor)` for nonzero divisor.
5. `together(apart(r,x)) == r` on the original rational domain.
6. `differentiate(integrate(f,x),x) == f` where the integration algorithm succeeds and domains are respected.
7. `simplify(simplify(e)) == simplify(e)` for deterministic basic simplification.
8. All transformations either preserve domain or report the original-domain guard.
9. Unknown equality must never be reported as `NotEqual` without a verified witness.
10. Budget exhaustion must never produce a false mathematical claim.

## 11. Recommended implementation order

| Phase | Deliverable | Exit criterion |
|---|---|---|
| A | Immutable `Expr`, exact arithmetic, canonicalization | Idempotence + arithmetic edge cases pass |
| B | Polynomial core and `Expand`/`Collect`/`HornerForm` | Sparse polynomial identities pass |
| C | `Factor`/`Together`/`Apart`/`Cancel` | Exact rational and domain tests pass |
| D | Rewrite engine and `Simplify` | Pattern + no-cycle + idempotence tests pass |
| E | Trig functions and `FullSimplify` | Double-angle and domain-guard tests pass |
| F | `Solve`, `Series`, integration and advanced algebra | Symbolic result and incomplete-result tests pass |

**Compatibility note:** the current documented API uses move-only `UExpr` (`std::unique_ptr<Expr>`) in several operations. Migrate with adapters rather than replacing all headers at once. Keep old tests and proof certificates working throughout the refactor.
