# algebra

[![build-and-test](https://github.com/astrowar/algebra/actions/workflows/ci.yml/badge.svg)](https://github.com/astrowar/algebra/actions/workflows/ci.yml)

A prototype symbolic algebra system built with C++20.

Expressions are stored as **trees** whose leaves are exactly two kinds of terms —
`Number` and `Variable` — and whose internal nodes are **unary** or **binary**
operator applications or **function calls**. The numeric *type* (int, exact
rational, or floating-point) is a property of each `Number` **leaf**, not of
the tree: a single expression may mix kinds (e.g. `1 + 3.14`).

## Design

| Concept | Model |
| --- | --- |
| Numeric types | `algebra::NumValue` — per-leaf value: `Int` (int64), `Rational` (exact p/q), `Real` (= `double`) |
| Terms | `Number` (holds a `NumValue`) and `Variable` (a name) — the only two leaf kinds |
| Unary operators | `Neg` |
| Binary operators | `Add`, `Sub`, `Mul`, `Div`, `Pow` |
| Function application | `Apply(name, args...)` — variadic, 1+ arguments |
| Representation | `algebra::Expr` — move-only tree (`lhs`/`rhs` for binary, `args` vector for `Apply`); not templated |
| Parser | Recursive descent: `expr → term → unary → power → primary`, supports `+ - * / ^ !`, unary `-`, parens, multi-letter identifiers, function calls `f(a,b,c)`, implicit multiplication, range-checked int64 integer literals, decimal/scientific literals → Real leaves |
| Manipulations | `simplify`, `expand`, `replace`, `canonicalize` |
| Pattern matching | `match()` with metavariable bindings, `structurally_equal()` |
| Like-term matching | Canonical sorted key (`"x:1\|y:2"`) for multi-variable monomials |
| Equality engine | Tri-state `check_equality` (`Equal`/`NotEqual`/`Unknown`) under a mathematical context, domain policy, and proof tiers; exact tiers gated off Real leaves (IEEE-754). Phase 6: stable `UnknownReason` codes, one shared resource budget per request, human-readable explanations, bounded deterministic traces, replayable certificates, and an independent verifier (`verify_result`) that re-derives every certificate from the original query |
| Resource ceilings | Every unbounded-looking operation has a library ceiling, not a caller courtesy (`<algebra/limits.hpp>`): polynomial extraction 4096 monomials / degree, `expand()` 1024 monomials per power + 100 000 distribution steps, parser nesting 2000 levels. Exhausting a ceiling leaves an **equivalent** expression (an un-distributed power or product) or reports refusal — it never fabricates a conclusion. Refusals that are mathematical, not use errors, are reported, not thrown (e.g. a divisor that simplifies to zero) |
| Deep expressions | `Expr`'s destructor, `clone()`, `free_variables()` and `depth()` are iterative, so a 100 000-level tree can be built, cloned, walked and destroyed; the parser rejects over-nesting as an input error; and every value-producing entry point checks `Expr::too_deep()` (`kMaxTransformDepth` 4096) and returns the input unchanged instead of running the stack out — the passes themselves are still recursive, so depth is refused rather than supported (`TODO_ROBUSTEZ_E_HIGIENE.md` §3) |
| Condition parser | `parse_condition` — boolean conditions over expressions (Phase 7): `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`, prefix `!`, `True`/`False`, WL precedence; a `'(' boolean ')'` group is disambiguated from a `'(' expr ')'` group at the comparison level |
| Integer systems | `solve_systems` (Phase 7) — Diophantine solve over the integers: NNF + support validation, exact box derivation to a fixpoint (univariate Cauchy bound, dominant-monomial bounds, linear sign/inequality rules, Gauss-Jordan point boxes for pure-linear subsystems, disjunction pins), DFS with candidate reduction and pruning, every solution independently verified against the original condition; honest status (`Solved`/`NoSolutions`/`Indeterminate`) with stable reason codes |

### Numeric types (`NumValue`)

| Kind | Representation | Exact? |
| --- | --- | --- |
| `Int` | `int64_t` | yes |
| `Rational` | `p/q` (reduced, q > 0), fully `constexpr` | yes |
| `Real` | `double` (IEEE-754) | no |

Arithmetic **promotes** `Int < Rational < Real`; division is exact:
`Int / Int` stays `Int` when it divides evenly, otherwise becomes `Rational`
(no silent truncation). Comparison is kind-agnostic (`2 == 2/1 == 2.0`).

The exactness of leaves is what the equality engine's **exact tiers**
(canonical / polynomial / rational / elementary) require: a query containing a
`Real` leaf in the exact-arithmetic setting reports `Unknown` with a
diagnostic — a `double` constant is a machine value, not an exact real.
`Rational` supports all standard arithmetic (`+`, `-`, `*`, `/`), comparison,
unary negation, compound assignment, construction from `int`/`int64_t`, and
implicit conversion to `int`/`int64_t` (for use as exponents or degrees).
Division by zero throws `std::runtime_error`. The class is fully `constexpr`
(C++20) — rational arithmetic can run at compile time.

```cpp
#include <algebra/numeric.hpp>
#include <algebra/expr.hpp>
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/derivative.hpp>
using namespace algebra;

Rational r{1, 3} + Rational{1, 6};   // 1/2
std::cout << r;                       // "1/2"

// Fractional coefficients in the algebra system
auto e = parse("1/2*x + 1/3*x");
auto s = simplify(std::move(e));
std::cout << s->print();              // "5/6x"

// Derivatives with exact rational constants
auto d = derivative(parse("x^3 + 1/2*x^2"), "x");
std::cout << d->print();              // "3 * x^2 + x"

// Real (double) leaves mix freely with Int leaves in one tree
auto re = parse("2.5*x + 1.5*x");
auto rs = simplify(std::move(re));
std::cout << rs->print();             // "4 * x"
```

## Layout

One concern per header (194 headers), compiled into a static
library from `src/` (129 `.cpp` files) plus the public headers. `<algebra/algebra.hpp>`
pulls in the whole public API; per-concern umbrellas are marked **U**. Part headers next
to an umbrella are installed as well — they are split for compile time and include-order
clarity, not hidden — but the convention (also in `API.md`) is to include the umbrella,
not the parts. The tree below names headers by concern; on disk each
concern is a directory (`include/algebra/<concern>/<header>.hpp`).

```
include/algebra/
│
├── Core
│   ├── numeric.hpp (U)            umbrella → rational_number + num_value
│   ├── rational_number.hpp        Rational (exact p/q, fully constexpr)
│   ├── num_value.hpp              Real (= double) + NumValue (per-leaf value)
│   ├── expr.hpp (U)               Expr tree (NumValue Number leaves)
│   │   ├── expr_core              Op enum, node struct, factories
│   │   ├── expr_eval              evaluate() → NumValue
│   │   ├── expr_print             print()
│   │   └── expr_cons              ExprCons hash-consing (O(1) state identity)
│   ├── sort.hpp                   one sort body for the library (type-erased comparator)
│   ├── parser.hpp (U)             recursive-descent parser (parse)
│   │   └── parser_detail          grammar bodies
│   └── manipulation.hpp (U)       simplify + expand + replace
│       ├── simplify.hpp           bottom-up rewrite driver
│       │   └── simplify_detail    pass infrastructure
│       │       ├── simplify_term        term-level passes
│       │       ├── simplify_combine     like-term combining
│       │       ├── simplify_elementary  elementary function folding
│       │       └── simplify_pi          flatten / pi normalization
│       ├── rewrite_common.hpp     shared rewrite primitives
│       ├── expand.hpp             distribute products over sums
│       └── replace.hpp            variable substitution
│
├── Structural
│   ├── canonicalize.hpp (U)       AC canonical form
│   │   └── canonicalize_detail    passes A–E
│   ├── matching.hpp (U)           structural pattern matching
│   └── solve.hpp (U)              equation solver + solve_system (Gauss n×n)
│       ├── solve_detail           SolveResult + term classification
│       └── solve_solvers          linear / quadratic / Cardano / Ferrari
│
├── Domain analysis
│   ├── domain.hpp (U)             DomainInfo, guards, keys
│   │   ├── domain_analyze         analyze_domain
│   │   ├── domain_eval            guard evaluation
│   │   ├── domain_detail          guard internals
│   │   ├── domain_coerce          to_exact (Real-leaf gate for exact tiers)
│   │   └── domain_witness         domain counterexample search
│   ├── polynomial.hpp (U)         polynomial extraction (Phase 3)
│   │   ├── polynomial_detail      monomial representation
│   │   └── polynomial_witness     polynomial counterexample search
│   └── rational.hpp (U)           rational function form (Phase 4)
│       ├── rational_extract       numerator/denominator extraction
│       ├── rational_form          shared form helpers
│       └── rational_witness       grid counterexample search
│
├── Equality engine
│   ├── equality.hpp (U)           entry point, Phases 1–6
│   │   ├── equality_types         context, options, result + evidence
│   │   │                          types (§1–§3, §3b traces/certificates)
│   │   ├── equality_detail        context helpers, guard logic (§4)
│   │   ├── resource_budget        shared per-request budget + usage (6A)
│   │   ├── equality_poly_tier     polynomial tier (Phase 3)
│   │   ├── equality_rational_tier rational tier (Phase 4)
│   │   ├── equality_check         check_equality pipeline (§5)
│   │   ├── proof_recorder         detailed proof recorder (6C, internal)
│   │   └── proof_verify           independent certificate checker (6D)
│   └── elementary.hpp (U)         elementary functions tier (Phase 5)
│       ├── elementary_sign        context-aware sign provers (bitmask)
│       ├── elementary_rules       context rules + bounded normalize
│       └── elementary_tier        try_elementary_tier
│
├── Conditions & integer systems (Phase 7)
│   ├── condition.hpp (U)          Condition tree: atoms + And/Or/Not + True/False
│   │   └── condition_detail       NNF, negation, evaluation, printing
│   ├── parser_condition.hpp       boolean levels above the arithmetic grammar
│   │                              (pulled in by parser.hpp's bottom include)
│   └── systems.hpp (U)            solve_systems entry point + public types
│       ├── systems_normalize      NNF → conjuncts/atoms + support validation
│       ├── systems_bounds         boxes, monomial ranges, per-atom rules
│       ├── systems_linear         Gauss-Jordan point boxes, disjunct pins
│       └── systems_search         fixpoint driver + DFS + candidate reduction
│
└── derivative.hpp (U)             symbolic differentiation
    └── derivative_detail          apply_outer_derivative helper
```

## API

```cpp
#include <algebra/expr.hpp>
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/matching.hpp>
using namespace algebra;

// Parse and simplify
auto e = parse("2+x+x+x*x");
auto s = simplify(std::move(e));
std::cout << s->print();   // x^2 + 2x + 2

// Expand and simplify (distribution)
auto p = parse("(x+1)*(x+1)");
auto q = expand(std::move(p));
std::cout << q->print();   // x^2 + 2x + 1

// Multi-variable
auto m = parse("(x+y)*(x-y)");
auto r = expand(std::move(m));
std::cout << r->print();   // x^2 - y^2

// Function calls (variadic)
auto f = parse("sin(x^2+1)");
std::cout << f->print();   // sin(x^2 + 1)

auto g = parse("f(g(x+1),h(x+1))");
std::cout << g->print();   // f(g(x + 1), h(x + 1))

// Factorial (postfix !)
auto h = parse("5!");
auto sh = simplify(std::move(h));
std::cout << sh->print();  // 120

// Sqrt with type preservation
auto r1 = simplify(parse("sqrt(64)"));
std::cout << r1->print();  // 8  (int)
auto r2 = simplify(parse("sqrt(1/4)"));
std::cout << r2->print();  // 1/2  (Rational)

// Pattern matching with metavariables
auto expr = parse("(x+1)^2");
auto pat  = parse("a^2");
auto res  = match(*expr, *pat, {"a"});
// res.matched == true
// res.bindings["a"]->print() == "x + 1"

// Substitution and evaluation
auto v = replace(std::move(q), "x", Expr::number(3));
std::cout << v->evaluate(); // 19
```

### simplify

Bottom-up rewrite:

- **Neg**: double negation (`-(-x) → x`), constant fold (`-(-1) → 1`)
- **Identities**: `x+0`, `x-0`, `0-x`, `x*0`, `1*x`, `x*1`, `-1*x`, `x/1`, `x^0`, `x^1`, `1^x`, `0^x`
- **Constant folding**: `2+3 → 5`, `2*3 → 6`, `n^n` for integer exponents, `fact(n) → n!`, `sqrt(n) → r` (perfect squares only for `int`/`Rational`; always folds for `Real`)
- **Power recognition**: `x*x → x^2`
- **Like terms**: flatten `Add`/`Sub`, group by canonical key (`term_key`), combine coefficients
- **Key discipline**: the empty key means "pure number" — only `Number` leaves key to it; non-monomial terms (`Add`, `Sub`, `Div`, functions, composite products) key by their full S-expression, so composites are never pooled with constants
- **Multi-variable monomials**: `x*y + y*x → 2*x*y` (sorted key `"x:1|y:1"`)
- **Fraction merge**: in a sum, `a/d + b/d → (a+b)/d` for identical denominators; the result is re-entered so the fresh numerator gets reduced — `3/(x+3) + x/(x+3) → 1`
- **Structural identity**: `a/a → 1` (lhs/rhs structurally equal after the bottom-up pass)
- **Canonical order**: sort terms by total degree descending (`x^2 + 2x + 2`)
- **Apply**: constant-folds `fact(n)` and `sqrt(n)`; other functions recurse into arguments
- **Printing**: `print()` parenthesizes by precedence — a `Div` operand that binds looser than `/` gets parens (`3/(x+3)` prints `3 / (x + 3)`); function calls are self-delimiting atoms

### simplify with assumptions

`simplify(expr, assumptions)` — WL parity `Simplify[expr, x > 0]`. The
assumption string uses the Phase 7 condition grammar; the extractable
`variable op constant` atoms map to sign constraints (`x > 0` → Positive,
`x >= 0` → NonNegative, `x != 0` → NonZero, …; `Or` and richer predicates
prove nothing). It then runs the context rules once and finishes with the
context-free simplify:

- Every rule fires only under a **proved sign fact** — failure to prove
  leaves the sub-tree untouched, so the result is always valid on the
  assumption's domain; contradictory assumptions throw (PL-04)
- **`sqrt(a/b) → sqrt(a)/sqrt(b)`** when `a ≥ 0` and `b > 0` are proved
  (covers `sqrt(1/u) → 1/sqrt(u)`)
- **`log(a/b) → log(a) - log(b)`** when `a > 0` and `b > 0` are proved
- The sign machinery **squares the base** for even powers: `x ≠ 0` proves
  `x^2 > 0` (a value cannot be both − and +)

```
simplify(parse("1/sqrt(x) - sqrt(1/x)"), "x > 0")       // 0
simplify(parse("sqrt(x/y)"), "x >= 0 && y > 0")         // sqrt(x) / sqrt(y)
simplify(parse("sqrt(1/x^2)"), "x != 0")               // 1 / abs(x)
simplify(parse("log(x/y)"), "x > 0 && y > 0")           // log(x) - log(y)
```

### expand

Distributes products over sums/differences, then calls `simplify`:

- `Mul(A, Add(B,C)) → Add(Mul(A,B), Mul(A,C))`
- `Mul(A, Sub(B,C)) → Sub(Mul(A,B), Mul(A,C))`
- Symmetric (left- and right-side distribution)
- Recursive: after distributing, re-enters to handle nested cases
- **Apply**: recurses into arguments
- Result is always simplified and sorted

Examples:

```
(2*x)*(4*x)     → 8 * x^2
5x*(x+1)        → 5 * x^2 + 5x
(x+1)*(x+1)     → x^2 + 2x + 1
(x+y)*(x-y)     → x^2 - y^2
(x+1)*(x+2)     → x^2 + 3x + 2
```

`expand` distributes **products only**; it does not raise a power to a sum, so
`(x+y+z)^2` stays factored as `(x + y + z)^2`.

### replace

Structural substitution: `replace(e, "x", v)` clones `v` at every occurrence of variable `x`.

### derivative

Symbolic differentiation: `derivative(e, var)` computes `d/dvar` of the expression, then simplifies.

Rules:

| Pattern | Result |
| --- | --- |
| `c` (constant) | `0` |
| `var` | `1` |
| `other_var` | `0` |
| `f + g` | `f' + g'` |
| `f * g` | `f'g + fg'` |
| `f / g` | `(f'g − fg') / g²` |
| `fⁿ` (n constant) | `n·f^(n−1)·f'` |
| `f^g` (g non-constant) | `f^g·(g'·log(f) + g·f'/f)` |
| `f − g` | `f' − g'` |
| `sin(f)` | `cos(f)·f'` |
| `cos(f)` | `−sin(f)·f'` |
| `tan(f)` | `f' / cos(f)²` |
| `asin(f)` | `f' / √(1 − f²)` |
| `acos(f)` | `−f' / √(1 − f²)` |
| `atan(f)` | `f' / (1 + f²)` |
| `sinh(f)` | `cosh(f)·f'` |
| `cosh(f)` | `sinh(f)·f'` |
| `tanh(f)` | `f' / cosh(f)²` |
| `exp(f)` | `exp(f)·f'` |
| `log(f)` | `f'/f` |
| `sqrt(f)` | `f'/(2·sqrt(f))` |
| `abs(f)` | `sign(f)·f'` |
| `floor(f)`, `ceil(f)` | `0` if `f` constant, else throws |
| `fact(c)` (c constant) | `0` |
| `fact(f(x))` | throws (requires Gamma function) |
| math constants (`pi`, `e`) | `0` |
| unknown / unregistered | throws |

### match

Structural pattern matching with metavariables:

```cpp
#include <algebra/matching.hpp>

// (x+1)^2 matches a^2
auto e = parse("(x+1)^2");
auto p = parse("a^2");
auto r = match(*e, *p, {"a"});
// r.matched == true
// r.bindings["a"]->print() == "x + 1"

// (x+3)(x-4) does NOT match (x+a)*(x-a)
auto e2 = parse("(x+3)*(x-4)");
auto p2 = parse("(x+a)*(x-a)");
auto r2 = match(*e2, *p2, {"a"});
// r2.matched == false  (a would need to be both 3 and 4)

// Nested function calls: f(g(h(x+1),h(x+1)),g(h(x+1),h(x+1)))
auto e3 = parse("f(g(h(x+1),h(x+1)),g(h(x+1),h(x+1)))");
auto p3 = parse("f(g(a,a),g(a,a))");
auto r3 = match(*e3, *p3, {"a"});
// r3.matched == true
// r3.bindings["a"]->print() == "h(x + 1)"

// Variadic: f(x+1,y+2,x+1,y+2,x+1,y+2,x+1,y+2)
auto e4 = parse("f(x+1,y+2,x+1,y+2,x+1,y+2,x+1,y+2)");
auto p4 = parse("f(a,b,a,b,a,b,a,b)");
auto r4 = match(*e4, *p4, {"a", "b"});
// r4.matched == true
// r4.bindings["a"]->print() == "x + 1"
// r4.bindings["b"]->print() == "y + 2"
```

**How it works:**

- The third argument (`pattern_vars`) specifies which variable names are **metavariables** (wildcards that bind to sub-expressions). All other variables and function names must match literally.
- Matching is **strictly structural** — same operator tree shape, same argument order.
- A metavariable can appear multiple times in the pattern; it must bind to **structurally equal** expressions in all occurrences. This is what makes `(x+3)(x-4)` fail against `(x+a)(x-a)`, or `sin(x+1)+cos(1+x)` fail against `sin(a)+cos(a)`.
- **Commutativity is NOT assumed**: `x+y` ≠ `y+x`, `x*y` ≠ `y*x` at the structural level.
- **Apply** nodes match by name equality + per-argument structural matching (supports any arity).
- `structurally_equal(a, b)` is also exported for direct tree comparison.

### Parser features

- Multi-letter identifiers: `sin`, `fooBar`, `x_1` (read as `[a-zA-Z_][a-zA-Z0-9_]*`)
- Function calls: `name(arg1, arg2, ..., argN)` — 1 or more arguments
- Postfix factorial: `n!` (highest precedence, binds tighter than `^`)
- Exact integer literals: a literal must fit `N`'s range (`int`: 32-bit,
  `Rational`: 64-bit); out-of-range literals are a parse error, never a
  silent wrap. `Real` accumulates through `double` as before.
- Implicit multiplication: `2x`, `(x+1)(x-1)`, `sin(x+1)cos(x+1)`, `x(y+1)`.
  A bare `name(` is a **function call** unless `name` is a known variable
  (default `x,y,z,w,a,b,c`), in which case it is a product — so `x(y+1)` →
  `Mul(x, y+1)` while `f(x)` → `Apply(f, [x])`. The variable set is an optional
  `parse()` argument: `parse(s, {"x","y"})`.
- Right-associative `^`: `x^2^3` → `x^(2^3)`
- Precedence: `!` > `^` > unary `-` > `* /` > `+ -` (so `-x^2 = -(x^2)`, not `(-x)^2`)

### canonicalize

Structural standardization: `canonicalize(e)` rewrites `e` into a deterministic,
idempotent, semantics-preserving canonical form. It is distinct from
`simplify`/`expand` — it reorders and removes identities but does **no** algebraic
combination or expansion:

- **Add / Mul**: flatten nested chains (associativity) and sort operands by a
  stable structural key (commutativity) → a unique operand order.
- **Identity elimination** (universal): drop `0` from a sum, `1` from a product.
- **Double negation** (universal): `-(-x) → x`.
- **Sign normalization** (universal, domain-preserving): `0 - x → -x`,
  `a - a → 0` (when `a` contains no division), `(-1) * x → -x`. `Sub` stays a
  first-class operator; it is **not** rewritten as `Add(a, -b)`.
- **Ordering policy**: variable-bearing operands first, then pure constants; ties
  broken by an injective structural key.

It does **not** expand `(x+1)*(x+2)`, does **not** combine like terms
(`x+x` stays `x+x`), does **not** reorder `Apply` arguments (`f(x,y)` ≠ `f(y,x)`),
applies **no** exponent rules (`x^0`, `x*x → x^2` stay in `simplify`), and applies
**no** conditional rule (`x/x` stays `x/x`; `sqrt(x^2)` stays
`sqrt(x^2)`) — no domain assumptions are made.

**Frozen semantic decisions (2026-10-08, plan Phases A/D):**

- **Numeric semantics**: `C` is a symbolic/structural operation; numbers are
  compared exactly with `N`'s `==`. No floating-point value reasoning.
- **AC family**: only `Add` and `Mul` are associative/commutative. `Sub`, `Div`,
  `Pow` are non-commutative (children canonicalized in place, operator preserved);
  `Apply` arguments are positional. Division stays explicit to preserve domain info.
- **0^0 / exponents**: `C` applies no exponent rule; `x^0`, `0^x` and
  `x*x → x^2` remain `simplify`'s responsibility (CAS convention `0^0 = 1`).
- **IEEE 754 (`Real`)**: operand reassociation is *not* floating-point
  equivalence — after `C`, evaluation of a `Real` expression may differ
  (DOM-07 test: `1e100 + -1e100 + 1` evaluates to `1`; its canonical form to `0`).
  Use `C` on `Real` inputs for structure only; the equality engine already gates
  its exact tiers off non-exact contexts.
- **Domain preservation**: `C` never erases a singularity — `0*(1/x)` stays
  `0*(1/x)`, `(x²-1)/(x-1)` stays factored, and `a - a → 0` is restricted to
  division-free `a` (so `(x/x)-(x/x)` stays intact).

```cpp
#include <algebra/canonicalize.hpp>
using namespace algebra;

// Commutativity + associativity → stable form
auto a = canonicalize(parse("y + x"));      // x + y
auto b = canonicalize(parse("x+(y+z)"));    // x + y + z  (== C((x+y)+z))
auto c = canonicalize(parse("z*y*x"));      // x * y * z

// Idempotent: C(C(e)) structurally equals C(e)
// Not expanded, not combined, no conditional rules:
auto d = canonicalize(parse("(x+1)*(x+2)")); // (x + 1) * (x + 2)
auto e = canonicalize(parse("x+x"));         // x + x  (NOT 2*x)
```

### solve

Equation solver: `solve(expr, var)` finds roots of `expr = 0`.

Uses the system's **matching** infrastructure to classify each term of the
simplified polynomial (patterns `a*x^n`, `x^n`, `a*x`, `x`, constant, plus
nested products like `2*(a*x^3)`), then applies the appropriate method by
degree:

| Degree | Method |
| --- | --- |
| 0 | Trivial (identity or no solution) |
| 1 | Linear formula: `x = -b/a` |
| 2 | Quadratic formula (exact `sqrt` check for `int`/`Rational`) |
| ≥ 3 | Content-GCD factoring (symbolic) → rational root theorem + synthetic division → Cardano (cubic) / Ferrari (quartic) for irreducible numeric factors |

Honest limits: degree ≥ 5 without rational roots returns `Partial` with a
reason (Abel–Ruffini — no general radical formula); symbolic coefficients with
no common content return `Partial` with an explicit reason, never a silent
`Unknown`. Real roots print with 12 digits and snap to exact integers within
tolerance. See `Solve.md` for the full contract.

```cpp
#include <algebra/solve.hpp>
using namespace algebra;

// Quadratic with integer roots
auto r1 = solve(parse("x*x - 5*x + 6"), "x");
// r1.roots == {"3", "2"}, r1.method == "quadratic"

// Linear
auto r2 = solve(parse("2*x + 6"), "x");
// r2.roots == {"-3"}, r2.method == "linear"

// Cubic with all rational roots
auto r3 = solve(parse("x*x*x - 6*x*x + 11*x - 6"), "x");
// r3.roots == {"1", "2", "3"}, r3.method == "rational_root"

// Irreducible cubic — Cardano (one real root, verified by residual)
auto r5 = solve(parse("x*x*x + x + 1"), "x");
// r5.method == "cubic (cardano)", r5.roots[0] ≈ "-0.682327803828"

// Symbolic content factored out before the root finder
auto r6 = solve(parse("a*x*x*x + a*x"), "x");
// r6.method starts with "content-gcd(a) divided out" → root 0

// Irrational quadratic
auto r4 = solve(parse("x*x - 2"), "x");
// r4.method == "quadratic (irrational)"

// Verify a root by substitution (uses replace + evaluate)
auto e = simplify(parse("x*x - 5*x + 6"));
verify_root(*e, "x", 3);  // true
verify_root(*e, "x", 1);  // false
```

### equality

Context-aware tri-state equality: `check_equality(a, b, context, options)`
returns `Equal` / `NotEqual` / `Unknown` with a proof method, domain
conditions, and — for `NotEqual` — a verified counterexample.

```cpp
#include <algebra/equality.hpp>
using namespace algebra;

// Equal: same polynomial (expansion proves it)
auto r1 = check_equality(parse("(x+1)^2"), parse("x^2+2*x+1"));
// r1.status == Equal, r1.method == ProofMethod::Polynomial

// NotEqual: the domain differs — verified counterexample at x = 1
auto r2 = check_equality(parse("(x^2-1)/(x-1)"), parse("x+1"));
// r2.status == NotEqual, r2.method == ProofMethod::DomainWitness
// r2.counterexample == {x -> 1}
```

Proof tiers (upper bounds — capping a tier can turn a provable case into
`Unknown`, never into a wrong answer):

| Tier | Decides |
| --- | --- |
| Structural | Identical trees (any semantics) |
| Canonical | Structurally equal canonical forms (exact arithmetic only; a mismatch is **not** a disproof) |
| Domain witness | `NotEqual` via a rational valuation where the original domains differ (`SameDomain` policy, exact evaluation) |
| Polynomial | Exact coefficient maps: equal maps → `Equal`; distinct maps → verified value witness → `NotEqual` (total domains, no conditions) |
| Rational | Exact (numerator, denominator) polynomial pairs: zero cross product → `Equal` (domain conditions reported under `CommonDomain`); nonzero cross product → verified value witness → `NotEqual`; original-domain guards are always preserved |
| Rewrite / Elementary (Phase 5) | Sign-justified function rules (`sqrt(u)^2→u` if `u≥0`, `abs(u)→±u`, `log`/`sqrt` product splits when both factors `>0`) applied by a bounded normalizer → `Equal(ElementaryIdentity)`; grid value witness → `NotEqual` |

- **Context**: exact arithmetic by default; IEEE 754 (`Real` inputs without an
  exact-arithmetic context) gates the exact tiers. Supports symbol constraints
  (e.g. `x > 0`), a function registry, and rich assumptions (e.g. `x != 1`)
  validated up front (PL-04).
- **Policy**: `SameDomain` (default) — equality of original-domain expressions;
  `CommonDomain` — equality on the shared domain, reported with conditions.
- **Phase 5 elementary tier**: sign provers resolve context constraints to a
  bitmask (`NEG|ZERO|POS`) that justifies each rewrite rule; the normalizer
  runs to a bounded fixed point (`max_rewrite_steps`, `max_ast_nodes`).
  `NotEqual` is still only produced by a verified grid witness — never by a
  rule firing in one direction.
- `Unknown` is honest: unregistered function calls, symbolic exponents, and
  guard implications the constraint grammar cannot yet express (e.g.
  `{x ≠ 0, y ≠ 0}` vs `{xy ≠ 0}`, or `x = 1`) remain undecided.

### Evidence and verification (Phase 6)

Every result carries a stable machine-readable `UnknownReason` (when
`Unknown`), always-populated `ResourceUsage` accounting (one **shared**
budget per request — `max_search_states` is drawn by every witness search,
`max_rewrite_steps`/`max_ast_nodes` by all normalizations), and a
human-readable `EqualityExplanation` rendered by `explain()`. Two optional
evidence artifacts follow the `EvidenceMode`:

| Mode | Carries |
| --- | --- |
| `Off` | verdict + explanation only |
| `Summary` (default) | + a versioned, replayable `Certificate` for decisive verdicts |
| `Detailed` | + an ordered `Trace` of the pipeline's events (bounded by `max_trace_events`) |

```cpp
#include <algebra/equality.hpp>
using namespace algebra;

auto a = parse("(x^2-1)/(x-1)");
auto b = parse("x+1");
auto r = check_equality(*a, *b);            // NotEqual, witness {x -> 1}
std::cout << explain(r);                    // human-readable block

// Independent verification: re-derive the certificate's evidence from the
// ORIGINAL query, under the context/options that produced the result.
auto rep = verify_result(r, *a, *b);        // rep.status == VerifyStatus::Verified

// Trace the reasoning (deterministic, budget-bounded, verdict-independent):
EqualityOptions det;
det.evidence_mode = EvidenceMode::Detailed;
auto r2 = check_equality(*a, *b, {}, det);
std::cout << render_trace(r2.trace);        // numbered steps, [decisive] markers
```

The verifier (`verify_certificate` / `verify_result`) is an independent
trust boundary: it re-derives all evidence (structural comparison, the
canonicalizer, exact re-extraction, exact witness re-evaluation) under the
caller-supplied context and policy, and never re-runs the decision pipeline.
Three outcomes, never merged: `Verified` (evidence re-derives and supports
the claim), `Rejected` (tampered evidence, wrong query, context/policy
violation, method-tag mismatch), `Unsupported` (unknown schema/semantics
version, or the evidence kind has no checker yet — elementary rewrites are
honestly `Unsupported`, never `Verified`).

### Integer systems (Phase 7)

Diophantine solve over the integers. A **condition** is a boolean tree
(`condition.hpp`) built over the existing expression trees; the full pipeline
is documented in `API.md` (Integer systems) and `ARCHITECTURE.md`.

```cpp
#include <algebra/parser.hpp>     // parse_condition
#include <algebra/systems.hpp>
using namespace algebra;

// The condition grammar is WL-style: ==, !=, <, <=, >, >=, &&, ||, prefix !,
// True/False. Comparisons bind tighter than &&, && tighter than ||; a bare
// arithmetic expression is only valid as True/False.
auto c1 = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
auto r1 = solve_systems(std::move(c1), {"x", "y"});
// r1.status == Solved — three solutions:
//   {x = 15, y = 12}  {x = 41, y = 10}  {x = 57, y = 6}

// A pure-linear system: pinned by Gauss-Jordan to the unique integer point.
auto r2 = solve_systems(parse_condition("x + y == 2 && x - y == 0"), {"x", "y"});
// r2.status == Solved, r2.solutions == {{x = 1, y = 1}}

// An unbounded system is never claimed "Solved":
auto r3 = solve_systems(parse_condition("x + y == 1"), {"x", "y"});
// r3.status == Indeterminate, r3.reason == UnboundedVariable
```

**Honesty contract** (same philosophy as the equality engine's `UnknownReason`):

| Status | Meaning |
| --- | --- |
| `Solved` | every listed variable has a finite derived box and the search covered it completely — the list is complete |
| `NoSolutions` | a complete search (or a derived contradiction) found none |
| `Indeterminate` | the search could not be made complete; `reason` says why: `UnboundedVariable` (no finite box for some variable), `UnsupportedExpression` (an atom outside the Diophantine grammar — function call, division by a variable, Real leaf), `ResourceLimit` (a budget bound stopped the search; partial solutions are kept) |

Budgets (`SearchLimits`) bound the work, never the truth:
`max_search_states` (DFS node visits, default 100000) and `max_solutions`
(recorded-solution cap, default 1000). Programming errors (a free variable of
the condition not in the query list, an empty variable list) throw
`std::runtime_error`; mathematical incompleteness is reported, never thrown.
Every recorded solution is independently verified against the **original**
pre-normalization condition before it is accepted.

## Benchmark

The test suite includes a **30-case aggressive structural matching benchmark**
designed to stress the matcher:

| Category | Cases | What it tests |
| --- | --- | --- |
| Metavariable consistency | 1–2, 5–8, 13–14, 25–26 | Same var must bind to identical sub-trees everywhere |
| Commutativity near-misses | 4, 10, 12, 14, 18, 22, 24, 28, 30 | `x+y` vs `y+x`, `x*y` vs `y*x` must FAIL |
| Nested functions (2–5 levels) | 5–6, 11–12, 19–20, 27–28 | Deep structural agreement through function calls |
| Variadic functions (8 args) | 15–16 | Arity check + positional arg matching |
| Late failures | 2, 8, 12, 14, 20, 22, 28, 30 | Inconsistency appears only near the end of traversal |
| Multi-metavariable independence | 3, 17, 23, 29 | Two vars bind independently, cross-check at shared positions |
| Self-referential patterns | 7, 13, 29 | `a^a`, `a^2+a^2` — same var as base AND exponent |

The full suite passes via `ctest` — two binaries, organized by concern with
per-concern section files:

| Binary | Contents |
| --- | --- |
| `algebra_tests` (expression) | the expression-engine sections: evaluate, zero/one identities, constant folding, like terms, mul combining, expand, pattern matching, derivative (base + advanced + general power rule), factorial, sqrt, `Rational`, `Real`, equation solver, expression tree (ET), canonicalization (CA/CAN/PROP/DOM), integer systems (S-01…S-29, Phase 7), trig rewrite (TR-01…TR-10), rule contracts (MT / TR / RR — incl. `ReplaceRepeated`), symbolic integration (IN-01…IN-15, first stage), Integration Engine v2 (IE-01…IE-99 — hub tiers, grouped u-sub, recognisers), §2.02 general formulas (GF-01…GF-15c), product-pair decomposition (PP-01…PP-07), and the hyperbolic / inverse-trig family-parity matrix (HB/HR/HX/RG/IP/ID) |
| `algebra_equality_tests` | 391 checks: the engine sections (EQ, CT, PL, RF, RP), the Phase 6A–6E evidence tiers (budgets, explanations, traces, certificates, verifier, robustness), and the adversarial acceptance suite (PS proof soundness, CT certificate tampering, CW witness soundness, CP context/policy binding, BG resource robustness, NS numerical soundness, MT mutation invariants, RM per-method regression matrix) per `Phase_6_Adversarial_Proof_Test_Specification.md` |

`ctest` registers **three** entries: `algebra_tests`, `algebra_tests_stress` (same
binary with `ALGEBRA_STRESS=1`) and `algebra_equality_tests`. The split exists
because a handful of rows are heavy by construction (degree-29 expansions,
nine-fold by-parts, multi-family combinations): quick run ≈ 7.5 s, stress run ≈ 10 s.
Skipped heavy rows report through `defer()` — visible and counted, never silent.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # algebra_tests + algebra_tests_stress + algebra_equality_tests
ALGEBRA_STRESS=1 ./build/algebra_tests   # the heavy tier on its own
cmake --install build --prefix /tmp/algebra-install   # static library + headers
```

Helpers that live beside the tests (`tools/`, not part of the library):

| tool | o que faz |
| --- | --- |
| `gen_formula_matrix.py` | TSV da matriz §2.02 → `tests/integration_formula_matrix_tests.cpp` |
| `integ_matrix_probe.cpp` | roda a matriz fora do runner: status, primitivo, oráculo; `ALGEBRA_PROFILE=1` dá os tempos por estágio e `ALGEBRA_SKIP=<ids>` pula casos conhecidos |
| `api_bench.cpp` | microbenchmark por API (parse/derivative/simplify/apart/integrate) |
| `stage_profile.cpp` | cronômetro por estágio de uma expressão única |
| `diff_probe.cpp` | harness diferencial usado nas auditorias de simplificação |

Options: `-DALGEBRA_WERROR=ON` (`-Wall -Wextra -Wvla -Wformat=2 -Wcast-qual`,
promoted to errors), `-DALGEBRA_POOL_ALLOC=ON -DALGEBRA_POOL_SIZE=<bytes>`
(routes `operator new/delete` through a static pool), and
`-DALGEBRA_EMBEDDED=ON` (size-optimized library for bare targets — ESP32:
`-Os`, function/data sections, no exceptions/RTTI in the library), and
`-DALGEBRA_WITH_INTEGRATION=OFF` (drops the integration module — ~25% of
the library's text, a perfect leaf: nothing else calls `integrate()`).
Measured on host: −26% with EMBEDDED, and **−45% total** with both (1.93 MB
→ 1.04 MB library text). Tests adjust automatically.
The tree builds
**warning-free** with GCC 14 and Clang 16, and CI also runs an ASan+UBSan configuration
(`.github/workflows/ci.yml`) — this engine's failure modes are lifetime and depth
failures, so sanitizers are part of the contract, not an extra.

The library targets bare environments (ESP32): it is **lock-free and
context-independent** — no mutexes, atomics or threads in `src/`/`include/`,
no mutable global state; every call owns its contexts (budgets, tables,
options). `tests/check_ownership.sh` §4 fails the build if a synchronization
primitive ever lands in library code.

```
cmake -B build-san -DCMAKE_BUILD_TYPE=Debug       -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"       -DALGEBRA_WERROR=ON
cmake --build build-san && ctest --test-dir build-san
```

### Gates defensivos

Além dos testes de exemplo, o build carrega barreiras que falham quando uma *classe* de
defeito volta (a motivação e as provas estão em `ISSUES.md`, seção 2026-10-22):

| Barreira | Onde | O que impede |
| --- | --- | --- |
| uma TU com **todos** os headers públicos | alvo `algebra_api_gate`, gerado pelo CMake | colisão ODR / redefinition entre subsistemas |
| uma TU **por** header documentado | mesmo alvo; isenções em `tests/api_isolation.allow.txt` | header que só compila "na ordem certa" |
| gate de preservação de valor | `tests/expression_value_preservation_tests.cpp` | transformação que muda o valor da expressão — dois oráculos: um substitui a variável no texto impresso (uma variável), o outro (VP-2) substitui `Variable` na árvore, para entradas com várias variáveis que o primeiro descartava em silêncio |
| tabela de contratos (`DEF-01..09`, 222 checagens) | `tests/expression_defensive_tests.cpp` | falta de recusa por profundidade, exceção em entrada degenerada, extração desonesta, `print` que não round-tripa (R13 e R21: um `Rational` impresso colado voltava como outra árvore; R28: `Add(x, Neg(Add(b,c)))` impresso como `x - b + c`), churn de alocador para o LeakSanitizer, off-by-one no teto de profundidade, teto de polinômio passado como `int` posicional, expoente somado em `int` (R24: `x^2147483647*x` virava `x^-2147483648`), grau lido como `int` fora de intervalo (R25) |
| análise estática | `.clang-tidy`, job `static-analysis` na CI | as famílias `bugprone-*` que o compilador não vê (declaração antecipada em namespace errado, estreitamento sem guarda) |
| pin exato das respostas da camada polinomial (`PV`, R31) | `tests/expression_formula_tests.cpp` | `gcd`/`divide`/`cancel` multivariable que devolve `1` para um divisor que divide (a ordem lexicográfica parava a divisão num resto nulo-falso); o valor fica igual, então o oráculo de valor não vê — o que falha é o *resposta* fixado |
| padrões de posse de memória | `sh tests/check_ownership.sh`, job `hygiene` na CI | `std::move(*p.release())` (o vazamento R2), `new`/`delete` cru, `RationalForm()` defaultável |
| biblioteca lock-free (alvo ESP32) | `check_ownership.sh` §4 | mutex/atomic/thread/thread_local em `src`/`include` — cada contexto é independente, sem sincronização |
| núcleo sem terminal | `check_ownership.sh` §5 | `<iostream>` em código de biblioteca — a saída de texto é do frontend (`main.cpp`, `tools/`); o núcleo só constrói strings (`<sstream>`/`<ostream>`) |
| `-Wshadow` no conjunto de avisos | `CMakeLists.txt` (GCC) | enumerador sombreando alias público — 334 avisos saíram de duas declarações |

Cada uma foi falsificada de propósito: reintroduzir o bug da negação derruba 28 checagens,
volver imprimir achatada uma soma precedida de menos (R28) derruba 5 checagens do DEF-04 com o
valor trocado, devolver o `nullptr` que engolia o sinal em `collect` (R30) derruba 26,
distribuir o menos só um nível (R29) derruba mais de 50 entre simplify, expand, collect e os
dois gates de valor, deletar a guarda `too_deep()` de `simplify` derruba DEF-01 e aborta o binário, reintroduzir
o alias `RewriteContext` faz o build falhar com `conflicting declaration`, devolver o
`struct Parser;` no namespace errado faz o `clang-tidy` reclamar, e pôr `monomials = 0` no
`PolyLimits` derruba DEF-07, voltar a imprimir racionais colados (`x^1/2`, `2/3^x`) derruba
7 checagens do DEF-04 — duas delas com o valor trocado — e voltar a somar expoentes em `int`
derruba DEF-08 com `x^-2147483648` no output. As duas últimas barreiras (análise estática e
posse) não precisam de sanitizer nem de harness próprio — rodam no toolchain puro, por isso
rodam em todo push. A barreira de análise estática já foi verde por erro: sem as paths de
include do compilador, o `clang-tidy` não encontrava `<cstdint>`, não analisava nada e
reportava silêncio (R23). Contar achados faz parte do gate.

The project targets **C++20** (`CMAKE_CXX_STANDARD 20`). Bump it to 23 in
`CMakeLists.txt` when the toolchain allows (full C++23 library features —
`std::format`, `std::print`, `std::expected`, `std::to_underlying` — need
GCC 13+ / Clang 16+). The test harness uses `TEST_ASSERT`, which stays live in every
configuration — the older `assert()`-based checks were compiled out of Release builds.
`cmake --build build --target format` reformats with the checked-in `.clang-format`
(the tree is not bulk-reformatted yet; that is an isolated commit).

## Documentation map

Os documentos da raiz são os VIVOS; o histórico fechado mora em
`docs/archive/` (índice lá, nomes preservados para citações antigas).

| Documento | Papel |
|---|---|
| `README.md` · `ARCHITECTURE.md` · `API.md` | entrada, arquitetura, superfície pública |
| `ISSUES.md` · `PROFILING.md` | registro de defeitos/resoluções; guia de medição |
| `PLANO_DIVISAO_ARQUIVOS.md` | contrato dos 200 linhas por arquivo (gate: `tests/check_line_limits.sh`) |
| `PLANO_FUNCOES_IMPLICITAS.md` + `DESIGN_FUNCOES_NAO_INTERPRETADAS.md` + `TODO_FUNCOES_NAO_INTERPRETADAS.md` | funções não interpretadas — trios contrato/plano/executável (Batch A/B feitos) |
| `PLANO_PATTERN_MATCHING_AVANCADO.md` + `TODO_PATTERN_MATCHING_AVANCADO.md` | pattern matching avançado (M1 feito; M2–M7 abertos) |
| `TODO_*.md` restantes | trackers vivos por domínio (CAPACIDAD, ROBUSTEZ_E_HIGIENE, FUNCOES_CAS, REWRITING, TAMANHO_ESP32, COMPLEXOS…) |
| `*_VALIDATION.md`, `U_SUBSTITUTION.md`, `Solve.md`, `Integration_v2.md`, `GENERAL_FORMULAS_INTEGRATION.md`, `PRODUCT_PAIR_DECOMPOSITION.md`, `Plano_Simplificacao_Elementar.md`, `Regras_Transformacao_Funcoes_e_Testes.md`, `PLANO_DIVISAO_ARQUIVOS.md` | contratos e relatórios de validação com trabalho/pendências registradas |

Convenção dos trios: `DESIGN_*` guarda contratos/fronteiras matemáticas,
`PLANO_*` a análise crítica mapeada no estado da árvore, `TODO_*` o checklist
executável com critérios de aceitação — fecham juntos, com evidência.

## Roadmap

- Equality engine (design: `Algebra_Equality_Engine_Design.md`,
  `Algebra_Equality_Context_and_Policies.md`): **Phases 1–6 done** — tri-state
  `check_equality` with context validation, structural + canonical tiers,
  IEEE 754 gating, domain analysis (original-domain guards, rich context
  assumptions, verified rational **domain witnesses** under SameDomain),
  exact polynomial **coefficient maps** (Phase 3): equal maps decide `Equal`
  (EQ-05/06/07/08/27/28), distinct maps are disproved by verified value
  witnesses (EQ-09/10), and overflow-safe arithmetic degrades out-of-range
  inputs to `Unknown`; exact **rational function** comparison (Phase 4,
  `Phase_4_Rational_Function_Equality.md`): (numerator, denominator) pairs with
  a zero cross product proving value identity, common-domain `Equal` with
  conditions (RF-01/02/03), verified value witnesses for `NotEqual`
  (RF-13/14/16), and spec-labeled `Unknown`s where guard implication is not
  yet provable (RF-04/16/17); the **elementary rewrite tier** (Phase 5,
  `Phase_5_Elementary_Functions_and_Derivatives.md`): context sign provers,
  sign-justified function rules, a bounded normalizer, and grid value
  witnesses for elementary `NotEqual`; and **Phase 6**
  (`Phase_6_Proof_Traces_and_Resource_Budgets.md`,
  `Phase_6_Adversarial_Proof_Test_Specification.md`): stable `UnknownReason`
  codes and one shared resource budget per request (6A), human-readable
  explanations (6B), bounded deterministic traces (6C), replayable certificates
  plus an independent verifier that re-derives every claim under the
  caller-supplied context and policy (6D), and resource-robustness guarantees
  (6E) — accepted by the 165-check adversarial suite.
- `canonicalize` (AC structural standardization for `Add`/`Mul`) **and** AC *matching*
  are both complete — the full-expression matcher does recursive AC at any depth with an
  AC-aware structural fallback (accepted by the P2 / integration-table suites).
- Factor and partial-fraction decomposition are shipped: `factor`, `factor_terms`,
  `collect`, `together`, `apart`, `cancel_checked`, `horner_form`, `coefficient`
  (`API.md` § Manipulation, `FORMULA_MANIPULATION_TEST_MATRIX.csv`).
- A decomposição em pares de produto está disponível: `product_pairs(f)` enumera todas as
  formas estruturais f = g·h que a própria expressão sugere — frações incluídas (o denominador
  fica sob a barra, nunca vira wrap recíproco `g·(1/h)`, e lado-unitário ou reciprocó puro são
  descartados como redundantes), potências atravessando a linha da fração (`x²/y → x·(x/y)`)
  e extração de monômio comum (`x³+x → x·(x²+1)`). Quando há exatamente uma decomposição,
  `only_product_pair` devolve o par direto como resposta. Sobre ela assenta o check rápido de
  padrão f(x)·f′(x): derivar um lado de cada par e comparar com o outro pelo oráculo de igualdade
  — `sin(x)*cos(x)` casa (f = sin), enquanto `sec(x)*tan(x)` e `2*x*cos(x²)` corretamente **não**
  casam (são as fórmulas #4 e u-subst, padrões distintos mantidos distintos). Modelo, política de
  redundância, tabela medida e limitações: `PRODUCT_PAIR_DECOMPOSITION.md`.
- As fórmulas gerais §2.02 estão mapeadas no hub do engine v2 (tiers da mais simples à mais
  complexa): linearidade e by-parts já cobriam a maior parte; entraram os reconhecedores de
  diferença exata (#11 quotient-reverso → f/φ, com candidato negado e recusa honesta na variante
  de sinal trocado), #12 ln(f/φ) sobre pares fatorados do denominador, #15 via ponte de frações
  parciais (`apart` + linearidade — fecha também o IE-79 antes recusado), #17 geral com p,q
  racionais EXATOS (escala irracional recusa), e a tática identity-retry no topo final para
  integrandos que só se resolvem após uma relação dobrar (`cosh²−sinh²`). A família hiperbólica
  ganhou paridade completa: linhas diretas de `acosh`/`atanh` no registry, derivada de `acot`,
  relações (`cosh²−sinh²→1`) integráveis via tier 10. Mapa fórmula→estratégia com matriz
  verificada e limites honestos: `GENERAL_FORMULAS_INTEGRATION.md`.
- A `Neg` é o fator `-1` para **todos** os leitores de um termo — coeficiente, forma,
  combinação de produtos, o `strip_var` de `collect`. Se um leitor conta o sinal e o outro o
  deixa dentro do termo, o sinal é aplicado duas vezes, e isso não é um formato feio: é um
  número diferente. A mesma assimetria apareceu três vezes (`ISSUES.md` R27, R29, R30):
  `expand((x+1)^2*(x-1)^2)` denotava x⁴+18x³−62x²+1, `simplify(a-(b-(c-d)))` virava
  `a-b-c-d`, `collect(-(x^2+1),x)` virava `x^2-1`. Medido com `tools/diff_probe.cpp` sobre 72
  entradas × 9 transformações que produzem valor: a biblioteca antes do lote corrompia **156
  de 1497** comparações de valor (`horner_form` 39, `collect` 36, `factor_terms` 33, `expand`
  33, `simplify` 15); agora, 0. O gate de valor ganhou um segundo oráculo (VP-2) que substitui
  `Variable`s na árvore — com apenas um `x` textual, uma entrada de quatro variáveis nunca
  chegava a ser comparada. Quatro strings de derivada que estavam *pinadas* com o sinal
  trocado (`d/dx sin x·cos x` = `1`) foram re-pinadas contra diferença central.
- `simplify_low` é a parte estrutural de `simplify` como API própria: somas planas com um sinal
  por termo, fatores e potências fundidos, termos semelhantes unidos e ordenados por grau
  decrescente. Não cancela sobre `Div`, não reescreve `Apply`, não dobra constantes nem
  trigonometria, não usa hipóteses — por isso é barato e cabe dentro de outra transformação.
  `expand` agora faz `simplify(simplify_low(expandido))`, que é o que separa
  `x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2` de `x^4 + -5 * x^2 + 4`. Reusa `flatten_negated` /
  `build_sum` / `combine_mul_terms` / `combine_add_terms` em vez de acrescentar uma sexta
  caminhada sobre o termo — as três correções acima são o argumento para fechar o Lote 5 de
  `TODO_DUPRICAO_E_HELPERS.md`.
- A ordem dos monómios da camada polinomial é **grevlex** (`MonomialLess`: grau total
  primeiro; a paridade resolvida na última variável em ordem alfabética — nome maior primeiro
  entre os expoentes, e o menor expoente ali é o maior monómio), com o nome alfabético como
  prioridade (`x ≻ y ≻ z`). Não era estética: o `std::less` default comparava os mapas de
  expoentes lexicograficamente, que **não é translacionalmente invariante** (`{y:2} > {x:2}`
  mas `{x:1,y:2} < {x:3}`); cada passo da divisão multiplica por um monómio, então um orden
  que vira com a multiplicação faz o "termo líder" não ter sentido, e dividir `(x+y)^2` por
  `x+y` parava num resto nulo-falso para um divisor que divide exatamente. Conseqüência
  (`ISSUES.md` R31): `polynomial_gcd(x^2+2xy+y^2, x+y)` devolvia `1` e `cancel_checked`
  não cancelava nenhum fracionário multivariable. Com grevlex, um único divisor é uma base
  de Gröbner do ideal que gera, então o resto fica vazio **exatamente** quando a divisão é
  exata — o que `gcd`/`cancel`/`factor` testam. O que não muda é o valor: o oráculo
  estrutural (1497 comparações) dá `bad=0` antes e depois; o defeito só é visível nas
  *respostas*, que é por isso que o conjunto PV em `tests/expression_formula_tests.cpp` fixa
  `q`, `r` e `gcd` exatos e não apenas a identidade `a = q·b + r` (essa passa nos dois
  ordenamentos). O output reconstruído de um mapa agora apresenta o monómio mais alto
  primeiro (`together(1/x+1/y)` → `(x + y) / (x * y)`), na mesma direção em que
  `combine_add_terms` ordena — quatro strings pinadas mudaram (dois em `expand`, ROB-06,
  DEF-03) e a busca por substrings do P03 virou pin exato.
- Remaining backlog, split by concern and kept current:
  - `TODO_POLYNOMIAL.md` — fechado: a ordem grevlex (R31), o GCD completo sobre `ℚ[x,y]`
    (R32: conteúdo + parte primitiva no campo de frações, com kernel inteiro e CRT modular) e
    as guardas `[[nodiscard]]` de overflow; resta só o swelling honesto de denominadores sob
    orçamento explícito (`kMaxGcdWorkMonomials`), documentado como recusa, nunca valor errado.
  - `TODO_CAPACIDAD.md` — what the existing public functions still cannot do: general irreducible factorization (degree ≥ 4 / multivariate without rational roots), `Gamma`/`digamma` for `fact(f(x))`, transcendent common-factor cancellation and the conditional branch rules (`log(x^2)`, `refine`) in `simplify`, the Sylvester resultant degree ceiling, real projection, and multivariate `apart`. Closed since the last revision: recursive square-free `factor` (`x^4-1` decomposes), Cardano/Ferrari `solve`, `n×n` Gauss `solve_system`, guard implication in `check_equality`, and multivariate `cancel_checked` (full GCD, R32).
  - `TODO_FUNCOES_CAS.md` — public operations that do not exist yet (`TrigFactor`, `FunctionExpand`, `ComplexExpand`, `Element`). Landed since the last revision: `ExpandAll`, `TrigToExp`/`ExpToTrig`, `PowerExpand` (`include/algebra/formal/formal.hpp`, 2026-10-23). `integrate` went far past its first stage (polynomial MVP, affine table, u-sub, parts/trig, rational backend, parameters, independent verification, generalized power rule, transcentental cofactor parts; remaining gaps return `Unevaluated` honestly) and `ReplaceRepeated` (top-down traversal + FixedPoint/CycleDetected/ResourceLimit) is implemented.
  - `TODO_ROBUSTEZ_E_HIGIENE.md` — robustness, contracts and repo hygiene. Largely closed:
    library-wide work ceilings, non-throwing refusals everywhere (the tree-wide
    `throw std::runtime_error` audit ended in 2026-12 with **zero** sites left, and the
    exceptions/RTTI-free contract is now gated automatically by `check_ownership.sh` §6 for
    the ESP32 target — see `TODO_TAMANHO_ESP32.md`), parser depth limit, iterative `Expr`
    lifetime (`~Expr`, `clone`, `free_variables`, `depth`), zero build warnings + `-Werror`,
    CMake presets (gcc/clang/debug/sanitize), an `install` rule, `.clang-format`, GCC
    `-Wshadow`, `clang-tidy` config, and the ODR collision between two different
    `ResourceUsage` structs. Note: the GitHub Actions workflow was deliberately disabled
    (`8d7f161`); every gate runs locally. Still open: iterative
    `simplify`/`canonicalize`/`expand`/`derivative` and the printer, Clang's stricter
    `-Wshadow`, a pinned `clang-format` version, doc references to retired spec files.
  - `TODO_FUNCOES_NAO_INTERPRETADAS.md` — user functions WITHOUT closed forms: declarative axioms (`f(x)=x·f(x−1)` + knot `f(0)`), literal recurrence evaluation under the existing rewrite budget, axiom-aware equality context, Nat/Int membership gates. Design contracts and the mathematical boundaries (domain-relative consistency, Gamma stays Unknown, symbolic induction is future research) live in `DESIGN_FUNCOES_NAO_INTERPRETADAS.md`; SMT/e-graphs are registered as permanent non-goals (dependency + ROM discipline).
  - `TODO_DUPRICAO_E_HELPERS.md` — resolved (see the file's own §6 Progresso): the
    duplication batches were consumed and what remains is registered as won't-do.
    History — lots 1–2 landed (2026-10-23): the shared shape and
    degree readers (`detail::expr::as_int_power` / `as_var_power` / `as_apply`,
    `detail::polynomial::degree_of_var` / `pow_map`), one numeric key (`num_key`), one
    refusing GCD (`detail::numeric::rational_gcd`). Extracting them exposed two more
    defects — `R25` (a degree read as `int` indexed `solve`'s coefficient vector out of
    range: `solve(x^2147483648)` segfaulted) and `R26` (`factor_terms` re-seeded its
    coefficient GCD and factored primitive polynomials) — both gated (`DEF-09`, `A04b`)
    and kept honest by the differential harness `tools/diff_probe.cpp`.
