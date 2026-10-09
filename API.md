# API Reference

Public interface of the `algebra` header-only library (C++20). The public API
lives in `namespace algebra`; the internal machinery lives under
`namespace algebra::detail`, organized into one sub-namespace per functional area
(`algebra::detail::domain`, `::polynomial`, `::rational`, `::equality`,
`::elementary`, `::proof`, and the Part I helpers `::expr`, `::simplify`,
`::parser`, `::canonicalize`, `::derivative`, `::solve`). You never call the
`detail` symbols; the equality engine does. The library is header-only: include the **umbrella**
headers and link nothing — there is no compiled target to add.

> `ARCHITECTURE.md` — how the pieces fit and the invariants they maintain.
> `README.md` — *what* each transformation does algebraically.
> This file — the symbol-level reference.

## Two parts

The API splits cleanly into two layers, and the split matters because the simple
operations do **not** depend on the proof machinery:

| Part | What it is | When you need it |
| --- | --- | --- |
| **I — Basic algebra** | `Expr`, the numeric types, `parse`, `simplify`/`expand`/`replace`, `canonicalize`, `match`, `solve`, `derivative`, `evaluate` | Building and transforming expressions |
| **II — Equality & proof engine** | domain analysis, polynomial / rational forms, sign provers, the tri-state `check_equality` | Only when proving or disproving that two expressions are equal |

**Part I is self-contained**: none of its headers pull in a Part II header. If you
never call `check_equality`, you never touch `EqualityContext` or any of the
`algebra::detail` machinery (`domain::DomainInfo`, `polynomial::CoefficientMap`,
`rational::RationalForm`, the witness searchers, the tier drivers). The only Part II
symbols a user ever names
are the engine itself — `check_equality` / `equals` / `verify_result` — and its
context / options / result / evidence / verification types.

## Umbrella headers

**Basic (Part I):**

| Header | Provides |
| --- | --- |
| `<algebra/numeric.hpp>` | `Rational`, `NumValue`, `Real` |
| `<algebra/expr.hpp>` | `Expr` tree, factories, `evaluate`, `print`, `clone` |
| `<algebra/parser.hpp>` | `parse`, `default_variable_names` |
| `<algebra/manipulation.hpp>` | `simplify`, `expand`, `replace` |
| `<algebra/canonicalize.hpp>` | `canonicalize` |
| `<algebra/matching.hpp>` | `match`, `matches`, `structurally_equal`, `MatchResult` |
| `<algebra/solve.hpp>` | `solve`, `verify_root`, `SolveResult` |
| `<algebra/derivative.hpp>` | `derivative` |

**Equality & proof engine (Part II):**

| Header | Public symbols (`algebra::`) |
| --- | --- |
| `<algebra/domain.hpp>` | `GuardKind`, `to_string`, `Valuation`, `ArgDomain`, `FunctionSemantics`, `FunctionRegistry`, `default_function_registry`, `DomainGuard` |
| `<algebra/polynomial.hpp>` | — (entirely `algebra::detail::polynomial`) |
| `<algebra/rational.hpp>` | — (entirely `algebra::detail::rational`) |
| `<algebra/equality.hpp>` | `check_equality`, `equals`, `verify_certificate`, `verify_result`, and the context / options / result / trace / certificate / verification types |
| `<algebra/elementary.hpp>` | — (entirely `algebra::detail::elementary`) |

The only symbols you call are the **engine** (`check_equality` / `equals`) and the
**vocabulary types** it takes and returns (context, options, result, and the domain
vocabulary: `GuardKind`, `DomainGuard`, `FunctionSemantics`, …). Everything the
engine uses to *reason* — domain analysis, the polynomial / rational forms, witness
searchers, the tier drivers, the sign provers — lives under `algebra::detail::`
(split by functional area) and is documented below for reference, not for direct use.

Part headers (e.g. `expr_core.hpp`, `equality_detail.hpp`, `*_witness.hpp`) are
internal — include the umbrella, not the parts.

## Quick start

Basic algebra (Part I only):

```cpp
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
using namespace algebra;

auto e = parse("2 + x + x + x*x");
std::cout << simplify(std::move(e))->print();   // x^2 + 2x + 2
```

Proving equality (pulls in Part II):

```cpp
#include <algebra/equality.hpp>
auto a = parse("(x+1)^2");
auto b = parse("x^2+2*x+1");
auto r = check_equality(*a, *b);
// r.status == EqualityStatus::Equal, r.method == ProofMethod::Polynomial
// r.certificate: the replayable evidence (Summary mode is the default)
auto rep = verify_result(r, *a, *b);   // rep.status == VerifyStatus::Verified
```

---

# Part I — Basic algebra

Everything here operates on `Expr` trees and needs only the Part I headers above.

## Core numeric types

### `Rational`

Exact rational number `p/q` (reduced, `q > 0`). Fully `constexpr` — rational
arithmetic can run at compile time. Division by zero throws `std::runtime_error`.

```cpp
constexpr Rational();                       // 0/1
constexpr Rational(std::int64_t n);         // n/1
constexpr Rational(std::int64_t n, std::int64_t d);

[[nodiscard]] constexpr auto numerator() const     -> std::int64_t;
[[nodiscard]] constexpr auto denominator() const   -> std::int64_t;
[[nodiscard]] constexpr operator std::int64_t() const;  // integer value (for exponents/degrees)
[[nodiscard]] constexpr operator int() const;
```

Supports `+ - * /` (free operators), unary `-`, compound assignment `+= -= *= /=`,
and the full comparison set `< <= > >= == !=` (cross-multiplied, exact).
`operator<<` prints `n` when the denominator is 1, else `n/d`.

### `NumValue`

The per-leaf numeric value. One tree may mix kinds freely (e.g. `1 + 3.14`).
Arithmetic **promotes** `Int < Rational < Real`; comparison is kind-agnostic
(`2 == 2/1 == 2.0`).

```cpp
using Real = double;                         // alias

struct NumValue {
    enum class Kind { Int, Rational, Real };
    Kind         kind;                        // default Int
    std::int64_t i;
    Rational     q;
    double       d;

    NumValue(int v); NumValue(std::int64_t v);
    NumValue(Rational v); NumValue(double v);

    [[nodiscard]] auto is_int() const      -> bool;
    [[nodiscard]] auto is_rational() const -> bool;
    [[nodiscard]] auto is_real() const     -> bool;
    [[nodiscard]] auto is_exact() const    -> bool;      // !is_real()
    [[nodiscard]] auto as_int() const      -> std::optional<std::int64_t>;
    [[nodiscard]] auto to_real() const     -> double;
    [[nodiscard]] auto to_rational() const -> Rational;  // throws for Real
};
```

- `as_int()` — the exact integer value when the value is integral, else `nullopt`.
- `to_rational()` — exact value only; throws `std::runtime_error` for `Real` leaves.
- Division: `Int / Int` stays `Int` when it divides evenly, otherwise promotes to
  `Rational` (no silent truncation). Division by zero throws.

Supports `+ - * /`, unary `-`, and the full comparison set. `operator<<` prints
Int/Real in decimal, Rational as `n` or `n/d`.

### `Expr`

A **move-only** expression tree. The numeric type is a leaf property (`NumValue`),
not a template parameter. `Sub` is a first-class operator and is never rewritten to
`Add(a, -b)`.

```cpp
class Expr {
public:
    enum class Op { Number, Variable, Neg, Add, Sub, Mul, Div, Pow, Apply };

    NumValue num;                             // Number leaf
    std::string name;                         // Variable name / Apply function name
    Op op = Op::Number;
    std::unique_ptr<Expr> lhs;                // binary + Neg
    std::unique_ptr<Expr> rhs;                // binary
    std::vector<std::unique_ptr<Expr>> args;  // Apply: 1+ positional arguments
    // move-only: copy deleted
};
```

**Factories** (each returns `std::unique_ptr<Expr>`):

```cpp
static auto number(NumValue v);
static auto number_int(std::int64_t v);
static auto number_rational(Rational v);
static auto number_real(double v);
static auto variable(std::string_view n);
static auto neg(std::unique_ptr<Expr> operand);
static auto add(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
static auto sub(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
static auto mul(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
static auto div(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
static auto pow(std::unique_ptr<Expr> base, std::unique_ptr<Expr> exp);
static auto apply(std::string_view name, std::vector<std::unique_ptr<Expr>> a);
```

**Operations:**

```cpp
[[nodiscard]] auto evaluate() const -> NumValue;        // throws on unbound vars / domain errors
[[nodiscard]] auto clone() const -> std::unique_ptr<Expr>;
[[nodiscard]] auto print() const -> std::string;
```

**Structural helpers:**

```cpp
[[nodiscard]] auto is_number(const NumValue& v) const -> bool;
[[nodiscard]] auto is_zero() const -> bool;
[[nodiscard]] auto is_one() const -> bool;
[[nodiscard]] auto is_neg_one() const -> bool;
[[nodiscard]] auto is_var(std::string_view n) const -> bool;
[[nodiscard]] auto free_variables() const -> std::vector<std::string>;  // sorted, distinct
```

`evaluate()` folds the tree to a single promoted `NumValue`. Mathematical constants
`pi`/`e` evaluate to `Real`. (Part II's exact `try_eval` deliberately does not.)

## Parser

```cpp
[[nodiscard]] auto parse(std::string_view s,
                         std::set<std::string> variables = default_variable_names())
    -> std::unique_ptr<Expr>;

[[nodiscard]] inline const std::set<std::string>& default_variable_names();  // {x,y,z,w,a,b,c}
```

Recursive descent. Grammar and precedence:

```
expr    = term  (('+' | '-') term)*
term    = unary (('*' | '/') unary | implicit unary)*
unary   = '-' unary | power
power   = primary ('^' unary)?      // right-associative
primary = '(' expr ')' | NUMBER | name  (+ postfix '!')
```

Precedence `! > ^ > unary - > * / > + -`, so `-x^2` is `-(x^2)`.

- **Literals**: all-digit → `Int` leaf (int64, range-checked; out-of-range is a parse
  error, never a wrap). A fractional or scientific literal → `Real` leaf.
- **`name(` disambiguation**: a bare `name(` is a *function call* unless `name` is in
  the variable set, in which case it is a variable and `(` starts implicit
  multiplication — `x(y+1)` → `Mul(x, y+1)`, `f(x)` → `Apply(f, [x])`. Pass a custom
  variable set as the second `parse` argument.
- Throws `std::runtime_error` on malformed input or trailing characters.

## Manipulation

Umbrella `<algebra/manipulation.hpp>` pulls in all three.

### `simplify`

```cpp
[[nodiscard]] auto simplify(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr>;
```

Single bottom-up pass. Handles negation (double-neg, constant fold), 0/1 identities
for every operator, constant folding, `x*x → x^2`, flattening + combining like terms
by canonical monomial key, sorting by total degree descending, the Pythagorean fold
`sin(u)² + cos(u)² → 1`, and single-arg `Apply` constant folds (`fact(n)`,
`sqrt(n)`, `sqrt(u²) → abs(u)`, elementary value folds).

### `expand`

```cpp
[[nodiscard]] auto expand(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr>;
```

Distributes products over sums/differences (both sides), recurses, then calls
`simplify`. Distributes **products only** — `(x+y+z)^2` stays factored.

### `replace`

```cpp
[[nodiscard]] auto replace(std::unique_ptr<Expr> e, std::string_view name,
                           std::unique_ptr<Expr> replacement) -> std::unique_ptr<Expr>;
```

Structural substitution: clones `replacement` at every occurrence of variable `name`.

## Canonicalization

```cpp
[[nodiscard]] inline auto canonicalize(std::unique_ptr<Expr> node) -> std::unique_ptr<Expr>;
```

Deterministic, idempotent, semantics-preserving structural standardization for
`Add`/`Mul` (AC): flatten, sort operands by an injective structural key, drop
`0`/`1` identities, normalize signs (`0 - x → -x`, `a - a → 0` when `a` is
division-free, `(-1) * x → -x`). It does **not** expand, combine like terms,
reorder `Apply` arguments, or apply exponent/conditional rules — and never erases a
singularity.

## Matching

Umbrella `<algebra/matching.hpp>`.

```cpp
using Bindings = std::map<std::string, std::shared_ptr<const Expr>>;

struct MatchResult {
    bool      matched  = false;
    Bindings  bindings;
};

[[nodiscard]] inline auto match(const Expr& expr, const Expr& pattern,
                                const std::set<std::string>& pattern_vars) -> MatchResult;

[[nodiscard]] inline auto matches(const Expr& expr, const Expr& pattern,
                                  const std::set<std::string>& pattern_vars) -> bool;

[[nodiscard]] inline auto structurally_equal(const Expr& a, const Expr& b) -> bool;
```

- `match` — strictly structural matching with metavariables. `pattern_vars` names the
  variables that act as wildcards; all others must match literally. A metavariable
  bound in one position must bind to a *structurally equal* tree in every other
  occurrence. No commutativity assumed; positional `Apply` args; any arity.
- `matches` — boolean convenience wrapper around `match`.
- `structurally_equal` — deep structural tree comparison (also the engine's fast
  path in Part II).

## Solving

Umbrella `<algebra/solve.hpp>`.

```cpp
struct SolveResult {
    bool                   solved = false;
    std::vector<std::string> roots;
    std::string            method;      // "identity"/"constant"/"linear"/"quadratic"/...
};

[[nodiscard]] inline auto solve(std::unique_ptr<Expr> expr, std::string_view var)
    -> SolveResult;

[[nodiscard]] inline auto verify_root(const Expr& expr, std::string_view var,
                                      NumValue value) -> bool;
```

- `solve` — solves `expr = 0` for `var`. Classifies the simplified expression by
  degree and dispatches: degree 0 (identity / no solution), 1 (linear formula),
  2 (quadratic, exact `sqrt` check for `Int`/`Rational`), ≥ 3 (rational-root theorem
  + synthetic division).
- `verify_root` — substitutes `value` for `var` and checks the result is `0`.

The coefficient-vector extraction (`polynomial_coefficients`) and the per-degree
solvers live in `algebra::detail::solve`; `solve` drives them internally.

## Derivative

```cpp
[[nodiscard]] inline auto derivative(std::unique_ptr<Expr> e, std::string_view var)
    -> std::unique_ptr<Expr>;
```

Post-order chain-rule differentiation, then `simplify`. Supports `+ - * / ^`
(constant and general exponent), and the functions `sin cos tan asin acos atan
sinh cosh tanh exp log sqrt abs floor ceil`. Constants `pi`/`e` differentiate to
`0`. Non-constant `floor`/`ceil`, `fact` of a non-constant, and unknown/unregistered
functions throw `std::runtime_error`.

---

# Part II — Equality & proof engine

Only needed when deciding whether two expressions are equal. Depends on Part I plus
its own headers. The invariant that binds the whole part: **`NotEqual` is produced
only by a verified witness** — a concrete `Rational` valuation where the sides differ,
or where exactly one side is defined. `Unknown` always means "no proof at the
configured tier", never "probably not equal".

## Domain analysis

Umbrella `<algebra/domain.hpp>`. Tracks where an expression is defined over the real
base domain, using **original-domain guards** (read from the tree as written, so no
later rewrite can erase a singularity).

The public surface is the *vocabulary* (the guard and function-registry types below);
the analyzer, `DomainInfo`, and the witness searchers are `algebra::detail::domain`.

### Public types

```cpp
enum class GuardKind { NonZero, NonNegative, Positive };
[[nodiscard]] inline auto to_string(GuardKind k) -> std::string_view;  // "!=0" / ">=0" / ">0"

using Valuation = std::map<std::string, Rational>;   // symbol -> exact value

enum class ArgDomain { Any, NonNegative, Positive, CosNonZero };

struct FunctionSemantics {
    bool        pure = true;
    ArgDomain   arg_requirement = ArgDomain::Any;
    bool        uncharacterizable = false;  // domain not expressible with the guard set
};
using FunctionRegistry = std::map<std::string, FunctionSemantics>;
[[nodiscard]] inline auto default_function_registry() -> FunctionRegistry;

struct DomainGuard {
    GuardKind kind;
    std::unique_ptr<Expr> arg;
    // deep-copied; key() is the canonical "kind:sort_key(arg)" multiset key
    [[nodiscard]] auto key() const -> std::string;
    [[nodiscard]] auto print() const -> std::string;
    [[nodiscard]] auto satisfied_at(const Valuation& v) const -> bool;
    [[nodiscard]] auto decisively_violated_at(const Valuation& v) const -> bool;
};
```

### Internal machinery (`algebra::detail::domain`)

The analyzer, its result type, and the witness searchers. Driven by the equality
engine, not called directly.

```cpp
namespace algebra::detail::domain {
struct DomainInfo {
    std::vector<DomainGuard> guards;
    bool        unresolved = false;          // uncharacterizable (unregistered fn, x^y, ...)
    std::string unresolved_reason;
    bool        empty_domain = false;        // violated at every valuation
    [[nodiscard]] auto is_total() const -> bool;
    [[nodiscard]] auto key() const -> std::string;      // canonical multiset key
    [[nodiscard]] auto describe() const -> std::string;
};

[[nodiscard]] inline auto analyze_domain(const Expr& e, const FunctionRegistry& registry)
    -> DomainInfo;

[[nodiscard]] inline auto try_eval(const Expr& e, const Valuation& vals)
    -> std::optional<Rational>;    // exact rational evaluation; nullopt if not exactly evaluable

[[nodiscard]] inline auto has_real_leaf(const Expr& e) -> bool;
[[nodiscard]] inline auto to_exact(const Expr& e) -> std::optional<std::unique_ptr<Expr>>;
// to_exact: the exact (Int/Rational-leaf) view, or nullopt if a Real leaf is present (CT-03 gate)

[[nodiscard]] inline auto find_domain_witness(
        const DomainInfo& off, const DomainInfo& on,
        const std::function<bool(const Valuation&)>& universe,
        equality::ResourceBudget& budget, std::size_t max_symbols = 3)
    -> std::optional<Valuation>;
}
```

- `analyze_domain` — collects the guard set, `unresolved` flag, and `empty_domain`
  flag for `e`.
- `try_eval` — exact rational evaluation at a valuation; the only basis on which
  guards, witnesses, and the sign prover may decide. `Real` leaves and inexact
  arguments yield `nullopt` (conservative).
- `find_domain_witness` — bounded rational grid + linear-root search for a valuation
  where the `off` side is proved undefined and the `on` side is defined. Each
  candidate valuation is admitted by (and charged to) the shared per-request
  budget. A returned valuation is exactly re-verified (a proof); absence is only
  `Unknown`.

## Polynomials

Umbrella `<algebra/polynomial.hpp>`. Exact multivariate polynomial forms behind the
polynomial tier. Entirely `algebra::detail::polynomial` — internal to the engine.

```cpp
namespace algebra::detail::polynomial {
using Monomial       = std::map<std::string, std::int64_t>;   // variable -> nonneg exponent (sorted)
using CoefficientMap = std::map<Monomial, Rational>;          // monomial -> exact coefficient (no zero slots)

[[nodiscard]] inline auto try_to_polynomial(const Expr& e, CoefficientMap& out) -> bool;

[[nodiscard]] inline auto find_polynomial_witness(
        const CoefficientMap& pa, const CoefficientMap& pb,
        const std::map<std::string, unsigned>& symbol_regions,
        std::size_t max_degree = 512)
    -> std::optional<Valuation>;
}
```

- `try_to_polynomial` — translates an expression into its exact coefficient map.
  Returns `false` when outside the polynomial grammar (a function call, a
  variable-bearing divisor, a negative/symbolic exponent) or when coefficient
  arithmetic would overflow — both mean *this tier is not applicable*.
- `find_polynomial_witness` — for two distinct maps, an exact rational valuation at
  which they differ; `nullopt` when the maps are equal or no in-range,
  context-admissible witness is found (incompleteness, never a false proof).

All coefficient arithmetic is overflow-checked; a step that would leave the int64
range degrades to `Unknown`.

## Rational functions

Umbrella `<algebra/rational.hpp>`. Exact `(numerator, denominator)` polynomial pairs
behind the rational tier. Domain guards are deliberately **not** part of the form —
they stay with the original tree. Entirely `algebra::detail::rational` — internal to
the engine.

```cpp
namespace algebra::detail::rational {
struct RationalForm {
    CoefficientMap num{{Monomial{}, Rational{1}}};
    CoefficientMap den{{Monomial{}, Rational{1}}};
    [[nodiscard]] auto zero_denominator() const -> bool;  // den empty == undefined everywhere
};

[[nodiscard]] inline auto try_to_rational_form(const Expr& e, RationalForm& out,
                                               int max_monomials = 4096,
                                               int max_degree = 512) -> bool;
}
```

**Witness helpers** (used by the rational / elementary tiers, all
`algebra::detail::rational`):

```cpp
namespace algebra::detail::rational {
[[nodiscard]] inline auto complete_valuation(Valuation v, const std::set<std::string>& syms,
                                             const std::map<std::string, unsigned>& symbol_regions)
    -> Valuation;
[[nodiscard]] inline auto common_domain_nonempty(const DomainInfo& da, const DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        equality::ResourceBudget& budget, std::size_t max_symbols = 3) -> bool;
[[nodiscard]] inline auto find_grid_value_witness(const Expr& ea, const Expr& eb,
        const DomainInfo& da, const DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        const std::set<std::string>& grid_symbols,
        equality::ResourceBudget& budget) -> std::optional<Valuation>;
[[nodiscard]] inline auto find_rational_value_witness(const Expr& ea, const Expr& eb,
        const DomainInfo& da, const DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        const CoefficientMap& delta, const std::set<std::string>& grid_symbols,
        equality::ResourceBudget& budget) -> std::optional<Valuation>;
}
```

- `try_to_rational_form` — Expr → bounded exact `(num, den)` pair. Returns `false`
  outside the rational grammar (function calls) or when the exact arithmetic exceeds
  the limits / overflows.
- `common_domain_nonempty` — bounded proof that a valuation satisfying the universe
  and every original-domain guard of both sides exists; no point ⇒ `Unknown`, never
  "empty".
- `find_grid_value_witness` / `find_rational_value_witness` — bounded searches for a
  valuation where both originals are defined, the universe holds, and the exact
  values differ. A returned valuation is a verified counterexample; `nullopt` is
  incompleteness, never a false disproof.

## Equality engine

Umbrella `<algebra/equality.hpp>`. The top of the stack: a context-aware, tri-state
equality query with proof tiers.

### Entry points

```cpp
[[nodiscard]] inline auto check_equality(const Expr& a, const Expr& b,
                                         const EqualityContext& context,
                                         EqualityOptions options = {})
    -> EqualityResult;

[[nodiscard]] inline auto equals(const Expr& a, const Expr& b,
                                 EqualityOptions options = {})
    -> EqualityResult;   // check_equality with the conservative default context
```

`check_equality` runs the layered pipeline: context validation → structural fast
path → original-domain witness → canonical → polynomial → rational → elementary.

**Soundness contract:** a canonical-form mismatch, a nonzero cross product, or a
normalization mismatch alone is `Unknown` — never a disproof. Only a verified
witness yields `NotEqual`.

### Context

```cpp
enum class ArithmeticSemantics { Exact, IEEE754, BoundedInt /* reserved */ };
enum class BaseDomain          { Integers, Rationals, Reals /*, Complex — reserved */ };

enum class Constraint {
    Real, Integer,
    Positive, Negative, Zero,
    NonNegative, NonPositive, NonZero
};

struct EqualityContext {
    ArithmeticSemantics arithmetic = ArithmeticSemantics::Exact;
    BaseDomain base_domain = BaseDomain::Reals;
    std::map<std::string, std::vector<Constraint>> symbols;
    FunctionRegistry functions = default_function_registry();
    std::vector<DomainGuard> assumptions;   // rich universe predicates (e.g. x != 1)

    [[nodiscard]] static constexpr auto sign_regions(Constraint c) -> unsigned;
    [[nodiscard]] auto validate() const -> std::string;  // PL-04: "" if consistent, else diagnostic
    [[nodiscard]] auto id() const -> std::size_t;        // stable context fingerprint
};
```

`sign_regions` returns the permitted sign bitmask (`bit0 = x<0`, `bit1 = x=0`,
`bit2 = x>0`). `validate()` rejects contradictory symbol constraints.

### Options

```cpp
enum class DomainPolicy { SameDomain, CommonDomain };   // SameDomain = default

enum class ProofTier {
    StructuralOnly,
    Canonical,
    Polynomial,
    Rational,
    Rewrite       // Phase 5 elementary identities
};
[[nodiscard]] constexpr auto tier_at_least(ProofTier t, ProofTier min) -> bool;

struct ResourceLimits {
    int max_ast_nodes = 10000;
    int max_rewrite_steps = 1000;
    int max_search_states = 1000;
    int max_recursion_depth = 256;
    int max_poly_monomials = 4096;
    int max_poly_degree = 512;
    int max_trace_events = 128;      // Phase 6C: detailed-trace event budget
};

// Phase 6C/6D: how much evidence the result carries. Off: the mathematical
// result only. Summary (default): + the explanation and, for decisive
// verdicts, the replayable certificate. Detailed: + the ordered event trace
// (bounded by max_trace_events). Tracing never changes the verdict
// (trace-mode independence).
enum class EvidenceMode { Off, Summary, Detailed };

struct EqualityOptions {
    DomainPolicy   domain_policy = DomainPolicy::SameDomain;
    ProofTier      max_tier = ProofTier::Rewrite;          // all implemented tiers
    bool           allow_conditional = false;              // no-op until conditions can be hidden
    bool           enable_counterexample_search = false;   // Phase 5
    ResourceLimits limits = {};
    EvidenceMode   evidence_mode = EvidenceMode::Summary;  // Phase 6C/6D
};
```

`ProofTier` is an **upper bound**, not a set: capping `max_tier` can turn a provable
case into `Unknown`, never into a wrong answer.

Phase 6A: the three runtime limits (`max_search_states`, `max_rewrite_steps`,
`max_ast_nodes`) are enforced by **one shared budget per request** — see the Result
section. The extraction limits (`max_poly_monomials`, `max_poly_degree`) remain
per-operation bounds inside the polynomial / rational tiers.

Phase 6E: `max_recursion_depth` is a **preflight gate** — a side deeper than the
bound (leaf = 1) is refused with `Unknown(ResourceLimit)` before any tier runs. A
zero limit is a bound, not "unlimited".

### Result

```cpp
enum class EqualityStatus { Equal, NotEqual, Unknown };

enum class ProofMethod {
    Structural, Canonical, Polynomial, Rational,
    ElementaryIdentity, Rewrite, Counterexample,
    DomainWitness
};

// Why an Unknown was returned (Phase 6A). Stable, machine-readable — tests and
// callers can branch on this instead of parsing `diagnostic`.
enum class UnknownReason {
    None,                     // set iff status != Unknown (decisive results carry no reason)
    InvalidContext,           // contradictory / invalid EqualityContext (PL-04)
    UnsupportedSemantics,     // IEEE-754 gate or a Real leaf on an exact tier (CT-03)
    UnsupportedExpression,    // outside the grammar of the enabled tiers
    UnprovenDomain,           // domain / guard equivalence not established (PL-10)
    UnprovenSideCondition,    // reserved (Phase 6B: side conditions)
    EmptyDomain,              // undefined everywhere — no comparison domain
    InsufficientProofMethods, // tiers exhausted (or capped by max_tier) without a verdict
    ResourceLimit,            // a resource budget bound stopped the reasoning
    ArithmeticLimit           // exact-arithmetic range / overflow bound
};

// O(1) accounting for one request (Phase 6A). Always populated on the result —
// a decisive result shows what the proof actually consumed.
struct ResourceUsage {
    std::int64_t witness_candidates = 0;      // total candidate valuations tested (shared)
    std::int64_t rewrite_steps = 0;           // elementary normalization steps taken
    std::int64_t ast_nodes_peak = 0;          // largest AST seen during normalization
    std::int64_t domain_witness_candidates = 0;
    std::int64_t common_domain_candidates = 0;
    std::int64_t value_witness_candidates = 0;
    bool         budget_stop = false;         // some bound stopped a search early
};

// Phase 6B: a short, human-oriented summary of the decision. Informational
// only — it explains the verdict, it does not verify it (no field here is
// evidence; replayable certificates are Phase 6D).
struct EqualityExplanation {
    std::string summary;                  // method-specific, one or two sentences
    std::string left_domain;              // original-domain guards of the left side
    std::string right_domain;             // original-domain guards of the right side
    std::optional<Rational> left_at_witness;   // exact value at the witness (nullopt = undefined/not evaluable)
    std::optional<Rational> right_at_witness;
};

struct EqualityResult {
    EqualityStatus status = EqualityStatus::Unknown;
    std::optional<ProofMethod> method;          // set iff status != Unknown
    std::vector<DomainGuard> conditions;        // CommonDomain conditions not implied by the context
    std::string domain_note;                    // e.g. "left undefined, right defined at witness"
    std::optional<Valuation> counterexample;    // verified witness for NotEqual
    EqualityOptions used_options;               // reproducibility
    std::size_t context_id = 0;
    std::string diagnostic;                     // why Unknown: budget, tier gap, gating, ...
    UnknownReason reason = UnknownReason::None; // set iff status == Unknown (Phase 6A)
    ResourceUsage usage{};                      // always populated (Phase 6A)
    EqualityExplanation explanation{};          // always populated (Phase 6B)
    std::optional<Certificate> certificate;     // decisive verdicts, Summary or Detailed (Phase 6D)
    Trace trace;                                // populated iff evidence_mode == Detailed (Phase 6C)
    [[nodiscard]] auto is_decisive() const -> bool;   // status != Unknown
};
```

**Evidence** (Phase 6C/6D) — the result carries two distinct evidence artifacts
in addition to the 6B explanation. `certificate` (default Summary mode) is the
small, versioned, replayable artifact for a decisive verdict; `trace` (Detailed
mode) is the ordered event log of what the pipeline actually did. Tracing never
changes the verdict. The recorder itself (`algebra::detail::proof::ProofRecorder`)
is internal.

### Traces (Phase 6C)

```cpp
enum class TraceStepKind {
    Query,               // header: both sides + policy/tier
    ContextValidation,   // PL-04 gate
    StructuralComparison,
    DomainExtract,       // original-domain guards of one side
    DomainWitness,       // verified domain witness (decisive)
    CanonicalTransform,  // canonical form of one side
    CanonicalComparison, // comparison of the two canonical forms
    PolynomialExtract,   // coefficient-map extraction (one side)
    PolynomialIdentity,  // exact coefficient-map equality (decisive)
    RationalExtract,     // (num, den) extraction (one side)
    CrossMultiply,       // delta = P1·Q2 − P2·Q1
    ElementaryRewrite,   // one context rule fired (name + side condition)
    NormalizationResult, // fixed point reached / budget-stopped
    ValueWitness,        // verified value witness (decisive)
    ResourceStop,        // a limit blocked progress
    Diagnostic           // why a tier declined or stopped
};

struct TraceEvent {
    int step_id = 0;
    TraceStepKind kind = TraceStepKind::Diagnostic;
    std::string note;
    std::vector<int> expr_refs;   // stable IDs into Trace::expressions
    bool decisive = false;        // this event supports the verdict
};

struct Trace {
    std::vector<std::string> expressions;  // interned snapshots; index = stable ID
    std::vector<TraceEvent> events;
    bool truncated = false;   // the event budget cut recording short
    bool complete = false;    // the decisive argument was fully recorded
};

[[nodiscard]] inline auto to_string(TraceStepKind k) -> std::string_view;
[[nodiscard]] inline auto render_trace(const Trace& t) -> std::string;
```

- Expressions are captured as **interned printed strings** addressed by stable
  integer IDs — never as `Expr*` into temporary nodes (lifetime-safe by
  construction).
- `render_trace` prints numbered steps, labels decisive ones `[decisive]`, and
  marks truncated traces explicitly. Truncation (the `max_trace_events` budget)
  affects only the log: `truncated == true`, `complete == false`, the verdict is
  untouched.
- `complete` is true only when the trace actually recorded a decisive argument.

### Certificates (Phase 6D)

```cpp
inline constexpr int kCertificateSchemaVersion = 1;
inline constexpr std::string_view kMathSemanticsVersion = "exact-v1";

// What a certificate carries. The checker switches on this, not on the method
// label: a witness found during the elementary tier is checked as a witness.
enum class CertStepKind {
    Structural,       // claim: the original trees are structurally equal
    Canonical,        // claim: the recorded canonical snapshots are identical
                      //        canonical fixed points
    Polynomial,       // claim: the recorded coefficient maps are identical
    Rational,         // claim: the recorded forms' cross product is zero
    ValueWitness,     // claim: exact values differ at the recorded valuation
    DomainWitness,    // claim: one side is decisively undefined at the
                      //        recorded valuation
    ElementaryRewrite // rewrite argument — no independent checker yet
                      //        (verify => Unsupported, never Verified)
};

struct Certificate {
    int schema_version = 0;
    std::string math_semantics_version;
    CertStepKind kind = CertStepKind::Structural;
    EqualityStatus claimed_status = EqualityStatus::Unknown;
    ProofMethod claimed_method = ProofMethod::Structural;

    std::unique_ptr<Expr> left_canonical;    // Canonical: owned snapshots
    std::unique_ptr<Expr> right_canonical;
    std::optional<detail::polynomial::CoefficientMap> left_poly;  // Polynomial
    std::optional<detail::polynomial::CoefficientMap> right_poly;
    std::optional<detail::rational::RationalForm> left_form;      // Rational
    std::optional<detail::rational::RationalForm> right_form;
    std::optional<Valuation> witness;        // witness evidence (NotEqual)
    std::optional<Rational> left_value;      // exact value of the left side there
    std::optional<Rational> right_value;
    int witness_side = -1;                   // DomainWitness: 0 = left, 1 = right
    std::vector<std::string> rewrite_log;    // ElementaryRewrite: rules + side conditions
};

[[nodiscard]] inline auto to_string(CertStepKind k) -> std::string_view;

// Stamps the current versions and the claim; the tiers fill the evidence.
[[nodiscard]] inline auto make_certificate(EqualityStatus st, ProofMethod m,
                                           CertStepKind k) -> Certificate;
```

- A certificate exists **exactly for decisive results** in `Summary` or
  `Detailed` mode (nullopt for `Unknown`, and for `Off`). The result never claims
  verification of its own — that is the checker's job.
- Because `Certificate` owns expressions, `EqualityResult` is **move-only**:
  pass results by value (a move) or reference, never copy.
- `ElementaryRewrite` certificates are honest: their verifier returns
  `Unsupported`, never `Verified`.

### Independent verification (Phase 6D)

```cpp
enum class VerifyStatus { Verified, Rejected, Unsupported };
[[nodiscard]] inline auto to_string(VerifyStatus s) -> std::string_view;
[[nodiscard]] inline auto to_string(EvidenceMode m) -> std::string_view;

struct VerificationReport {
    VerifyStatus status = VerifyStatus::Unsupported;
    std::string detail;
};

// Re-derive the certificate's evidence from the ORIGINAL query and check the
// claim. `ctx` and `opts` must be the context and options the query ran under
// (the limits bound the re-derivation exactly as they did then).
[[nodiscard]] inline auto verify_certificate(const Certificate& c, const Expr& a,
                                             const Expr& b, const EqualityContext& ctx,
                                             const EqualityOptions& opts)
    -> VerificationReport;

// Convenience: verify a result's own certificate against the original query.
[[nodiscard]] inline auto verify_result(const EqualityResult& r, const Expr& a,
                                        const Expr& b,
                                        const EqualityContext& ctx = {},
                                        const EqualityOptions& opts = {})
    -> VerificationReport;
```

Three distinct outcomes, never merged: **`Verified`** — the recorded evidence
re-derives and supports the claim; **`Rejected`** — a supported certificate
fails checking (tampered evidence, wrong query, arithmetic that does not
re-derive, a witness that violates the context); **`Unsupported`** — the checker
cannot judge (unknown schema / semantics version, or the evidence kind has no
checker yet). The checker uses a deliberately small trusted base — structural
comparison, the canonicalizer, exact re-extraction, exact rational
re-evaluation — and never re-runs the decision pipeline.

The context and the domain policy are part of every claim, and the checker
re-validates the binding under the `ctx`/`opts` you supply:

- **Method tag** — the claimed `ProofMethod` must agree with the evidence
  kind (a flipped tag is a false claim about how the verdict was
  established → `Rejected`).
- **Domain soundness of an Equal claim** — under `SameDomain` the original
  domains must be proven equivalent in the supplied context; under
  `CommonDomain` the common domain must be nonempty in the supplied
  context. Both are re-derived with the supplied function registry, so a
  certificate produced under `x > 0` or a narrower registry no longer
  validates unrestricted.
- **Domain witnesses are SameDomain-only** — a `DomainWitness` certificate
  checked under `CommonDomain` is `Rejected`: on the common domain the
  sides are compared where both are defined, so one-sided undefinedness
  is not a disproof there.
- **Verification budgets** — re-derivation runs under the limits in the
  supplied `opts`; a certificate that only re-derives under a larger
  budget is `Rejected` under the tighter one.

### Result rendering

```cpp
[[nodiscard]] inline auto to_string(EqualityStatus s)    -> std::string_view;
[[nodiscard]] inline auto to_string(ProofMethod m)       -> std::string_view;
[[nodiscard]] inline auto to_string(UnknownReason r)     -> std::string_view;
[[nodiscard]] inline auto to_string(DomainPolicy p)      -> std::string_view;
[[nodiscard]] inline auto to_string(ProofTier t)         -> std::string_view;

// Phase 6B: render the result's explanation as a human-readable block —
// verdict, policy, original-domain guards, exact witness values, carried
// conditions, and the method-specific summary. Pure over the result
// (read-only), safe to call at any time:
//
//   NotEqual (DomainWitness)
//     policy: SameDomain, max_tier: Rewrite
//     left domain:  x !=0
//     right domain: total
//     at x=0: left undefined, right 1
//     left side undefined at the witness, right side defined
[[nodiscard]] inline auto explain(const EqualityResult& r) -> std::string;
```

**Unknown ⇒ reason != None.** Every `Unknown` carries a stable reason code; a
decisive result always carries `None`. When a budget bound stopped the reasoning,
the diagnostic additionally ends with a machine-checkable note, e.g.
`" [budget stop: witness_candidates 1000/1000]"`. A budget-stopped search is
incompleteness — it never produces a mathematical claim (a refused candidate
search ends as `Unknown(ResourceLimit)`, never as `NotEqual`).

**Explanation, not verification** (Phase 6B): `explanation` is a concise
summary of the decisive method, populated at the decision site — original-domain
guards, the exact witness values when a witness exists, and a method-specific
sentence. It is never evidence: it does not re-derive or re-check the proof —
that is the job of the Phase 6C `trace` and the Phase 6D `certificate` +
`verify_result` pair documented below — and `explain()` only renders what the
result already carries. Every result has a nonempty `summary` (Unknown results
explain themselves by their final diagnostic).

**One shared budget per request** (Phase 6A): every witness search — domain,
common-domain, rational, elementary — draws from the *same* `max_search_states`
candidate budget, and all normalizations share `max_rewrite_steps` /
`max_ast_nodes`. The user limits therefore bound the whole request, not each
individual search; the per-search counters in `ResourceUsage` show the breakdown.

### Internal machinery (`algebra::detail::equality`)

The context helpers the engine uses to build the search universe and check domain
equivalence, plus the shared per-request budget. Not part of the public surface.

```cpp
namespace algebra::detail::equality {
[[nodiscard]] inline auto make_universe_filter(const EqualityContext& ctx)
    -> std::function<bool(const Valuation&)>;   // valuation satisfies every symbol constraint + assumption
[[nodiscard]] inline auto guard_implied_by_context(const DomainGuard& g,
        const EqualityContext& ctx) -> bool;    // context literally implies this guard
[[nodiscard]] inline auto guard_discharged(const DomainGuard& g,
        const EqualityContext& ctx) -> bool;    // trivially true OR context-implied
[[nodiscard]] inline auto same_domain_equivalence(const DomainInfo& da, const DomainInfo& db,
        const EqualityContext& ctx) -> bool;    // identical guard sets, or all discharged
[[nodiscard]] inline auto common_domain_conditions(const DomainInfo& da, const DomainInfo& db,
        const EqualityContext& ctx)
    -> std::pair<std::vector<DomainGuard>, std::string>;  // guards to carry as conditions + note
[[nodiscard]] inline auto has_apply(const Expr& e) -> bool;

// Shared per-request resource budget (Phase 6A): one instance per
// check_equality call, created from EqualityOptions::limits. Every witness
// search admits its candidate valuations here (shared max_search_states);
// elementary normalization admits its rewrite steps and AST size here. A
// refused admission ends a search as "no witness" (incompleteness) and
// records a stop note for the Unknown's diagnostic.
struct ResourceBudget { /* explicit ResourceBudget(const ResourceLimits&) */
    [[nodiscard]] auto admit_candidate(SearchArea area) -> bool;  // charge one shared candidate
    [[nodiscard]] auto admit_rewrite_step() -> bool;
    [[nodiscard]] auto admit_ast_nodes(int n) -> bool;            // records the peak
    auto note_stop(BudgetStop k) -> void;                         // exhaustion the admits cannot see
    [[nodiscard]] auto candidates_count() const -> std::int64_t;
    [[nodiscard]] auto stopped() const -> bool;
    [[nodiscard]] auto stop_note() const -> std::string;          // "witness_candidates 1000/1000"
    [[nodiscard]] auto usage() const -> ResourceUsage;            // report into EqualityResult
};
}
```

## Elementary tier (Phase 5)

Umbrella `<algebra/elementary.hpp>`. Function identities the polynomial/rational
tiers cannot reach. Reached when rational extraction fails on a function
application and the `Rewrite` tier is enabled. Everything runs on exact rational
trees; `NotEqual` is still produced only by a verified witness, never by a rule.
Entirely `algebra::detail::elementary` — internal to the engine.

```cpp
namespace algebra::detail::elementary {
// A normalization result plus whether a stable sort key was actually reached.
// A budget-stopped reduction is not a normal form (RB-05): the tier reports
// Unknown(ResourceLimit) rather than claiming a completed comparison.
struct NormalizeResult {
    std::unique_ptr<Expr> tree;
    bool fixed_point = false;
};

[[nodiscard]] inline auto elementary_normalize(std::unique_ptr<Expr> e,
        const EqualityContext& ctx, equality::ResourceBudget& budget) -> NormalizeResult;

[[nodiscard]] inline auto context_rules_pass(std::unique_ptr<Expr> node,
        const EqualityContext& ctx) -> std::unique_ptr<Expr>;

[[nodiscard]] inline auto try_elementary_tier(EqualityResult& r, const Expr& a, const Expr& b,
        const std::function<bool(const Valuation&)>& universe,
        const EqualityContext& context, const EqualityOptions& options,
        equality::ResourceBudget& budget)
    -> EqualityResult;
}
```

- `context_rules_pass` — one bottom-up pass where each rewrite fires only under a
  proved sign fact: `tan(u) → sin(u)/cos(u)`, `abs(u) → ±u`, `log(u·v) → log u + log v`
  and `sqrt(u·v) → sqrt u · sqrt v` (both factors `> 0`, binary `Mul` only).
- `elementary_normalize` — repeats `simplify` + `context_rules_pass` until the
  canonical sort key is stable or the shared rewrite / AST budgets run out;
  reports whether the stable key was reached (`fixed_point`).
- `try_elementary_tier` — normalizes both sides; structural equality ⇒
  `Equal(ElementaryIdentity)`, else the grid witness may give `NotEqual`, else
  `Unknown` (with `ResourceLimit` when a normalization stopped short of a fixed
  point or the candidate budget was exhausted).

**Sign provers** (in `algebra::detail::elementary`; the provable subset of `{−,0,+}`
as a bitmask `NEG=1 | ZERO=2 | POS=4`, depth-bounded):

```cpp
namespace algebra::detail::elementary {
[[nodiscard]] inline auto sign_of(const Expr& e, const EqualityContext& ctx, int depth = 8)
    -> unsigned;
[[nodiscard]] inline auto prove_positive(const Expr& e, const EqualityContext& ctx) -> bool;
[[nodiscard]] inline auto prove_nonnegative(const Expr& e, const EqualityContext& ctx) -> bool;
[[nodiscard]] inline auto prove_nonpositive(const Expr& e, const EqualityContext& ctx) -> bool;
}
```

Sound and deliberately incomplete — anything unprovable keeps all bits set.

---

## Build

The library target is header-only; adding or renaming headers requires no build
changes. See `README.md` for the CMake + `ctest` workflow.
