# API Reference

Public interface of the `algebra` library (C++20). The public API
lives in `namespace algebra`; the internal machinery lives under
`namespace algebra::detail`, organized into sub-namespaces per functional area
(`algebra::detail::domain`, `::polynomial`, `::rational`, `::equality`,
`::elementary`, `::proof`, and the Part I helpers `::expr`, `::simplify`,
`::parser`, `::canonicalize`, `::derivative`, `::solve`, `::condition`,
`::systems`). Both headers (`include/algebra/<area>/`) and source files
(`src/<area>/`) are organized into 20 subdirectories matching these areas.
Public umbrella and component headers are accessible directly as `<algebra/*.hpp>`
via forwarding headers, or canonically via `<algebra/<area>/*.hpp>`.
The library is hybrid: headers keep the types, constants and declarations, while
the function bodies are compiled in `src/<area>/*.cpp` into the static `algebra`
target.

> `ARCHITECTURE.md` — how the pieces fit and the invariants they maintain.
> `README.md` — *what* each transformation does algebraically.
> This file — the symbol-level reference.

## Two parts

The API splits cleanly into two layers, and the split matters because the simple
operations do **not** depend on the proof machinery:

| Part | What it is | When you need it |
| --- | --- | --- |
| **I — Basic algebra** | `Expr`, the numeric types, `parse` / `parse_condition`, `simplify`/`expand`/`replace`, `trig_expand`/`trig_reduce`, `canonicalize`, `match`, `solve`, `derivative`, `evaluate`, conditions + `solve_systems` (Phase 7) | Building and transforming expressions; solving integer systems |
| **II — Equality & proof engine** | domain analysis, polynomial / rational forms, sign provers, the tri-state `check_equality` | Only when proving or disproving that two expressions are equal |

**Part I is essentially self-contained**: its basic-algebra headers pull in no
Part II header. Two Phase 7 entry points are the exception, and only in the
internal machinery they *reuse* — `solve_systems` rides on the engine's
polynomial extraction (`<algebra/polynomial.hpp>`, entirely `detail`) and the
assumptions overload of `simplify` rides on the engine's context vocabulary
(`EqualityContext` / `Constraint`, in `<algebra/equality_types.hpp>`). Neither
runs the equality pipeline: if you never call `check_equality`, you never name
`EqualityContext` or any of the `algebra::detail` machinery
(`domain::DomainInfo`, `polynomial::CoefficientMap`, `rational::RationalForm`,
the witness searchers, the tier drivers). The only Part II
symbols a user ever names
are the engine itself — `check_equality` / `equals` / `verify_result` — and its
context / options / result / evidence / verification types.

## Umbrella headers

**Basic (Part I):**

| Header | Provides |
| --- | --- |
| `<algebra/core.hpp>` | **the CORE-only umbrella**: values, tree, every transform and the symbol store — nothing that needs the parser or the report layer. Include this and link only `algebra_core` on a bare target (ESP32). Its counterpart is `<algebra/algebra.hpp>` (core + frontend); `<algebra/funclib/funclib.hpp>` adds the function registry. |
| `<algebra/numeric.hpp>` | `Rational`, `NumValue`, `Real` |
| `<algebra/expr.hpp>` | `Expr` tree, `UExpr`, factories, `evaluate`, `print`, `clone` |
| `<algebra/parser.hpp>` | `parse`, `parse_condition`, `default_variable_names` |
| `<algebra/manipulation.hpp>` | `simplify` (context-free), `expand`, `replace`, `together`, `apart`, `cancel_checked`, `factor`, `factor_terms`, `collect`, `horner_form`, `coefficient`/`coefficient_list`/`exponent`, `numerator`/`denominator`/`part`/`exponent_of`, `full_simplify`, `refine` — plus `simplify(e, assumptions)` in the part header `<algebra/simplify_context.hpp>` |
| `<algebra/trig.hpp>` | `trig_expand`, `trig_reduce` — one-pass rewrites over the fixed trig relation table |
| `<algebra/canonicalize.hpp>` | `canonicalize` |
| `<algebra/simplify_low.hpp>` | `simplify_low` — the cheap structural pass: signs moved out, factors and powers merged, like terms joined; no cancellation, no function rewrites |
| `<algebra/matching.hpp>` | `match`, `matches`, `structurally_equal`, `MatchResult` |
| `<algebra/product_pairs.hpp>` | `product_pairs`, `only_product_pair`, `ProductPair`, `kMaxPairs` — structural decompositions f = g·h (fraction-aware, redundancy-filtered); see `PRODUCT_PAIR_DECOMPOSITION.md` |
| `<algebra/funclib/funclib.hpp>` | `lookup`, `kind_of`, `name_of`, `known`, `parity_of`, `Entry{anti_composed, integrate_self, parity}`, `Kind`, `Parity` — the function registry (canonical path; there is no root forwarding header): one row per known function name, carrying its chain-reversal and direct-integration rule hooks plus its mathematical symmetry (`Parity::{Odd,Even}`) and rule family (`Family::{Trig,Hyper,ExpLog}`, via `family_of`); consumers compare `Kind` enums and build nodes via `name_of`, never string literals of their own. Identity dispatch: `id_of(Kind)` / `kind_of(SymbolId)` / `is_call(e, Kind)` compare integers instead of text, and `warm_standard_vocabulary()` interns the whole standard vocabulary up front (idempotent; returns how many names the registry refused — zero unless a deliberately tiny `ALGEBRA_SYMBOL_CAPACITY` budget cannot hold them) |
| `<algebra/rules/definitions.hpp>` | `define_function(name, var, body, props)` → `FunctionDefinition{expand rule, symmetry rules, FunctionSemantics, props}` — user-defined functions at runtime: the definition unfolds through the rewrite engine (after which every module sees plain algebra); declared parity (`funclib::Parity`) becomes reflection rules (odd f(-x)→-f(x), even f(-x)→f(x)); `continuous`/`differentiable` are carried hypotheses; `arg_domain` maps to `FunctionSemantics` for equality/domain analysis. Redefining a funclib-known name is refused |
| `<algebra/rules/rules.hpp>` | internal module header: per-family single-argument fold probes (`trig_fold`, `hyper_fold`, `explog_fold`) dispatched by `funclib::family_of` from `fold_elementary`; carries the extension recipe for new families (e.g. special functions with value knots and recurrences) |
| `<algebra/solve.hpp>` | `solve`, `verify_root`, `SolveResult` |
| `<algebra/derivative.hpp>` | `derivative` |
| `<algebra/condition.hpp>` | `Condition` (comparison atoms + `And`/`Or`/`Not`, `True`/`False`), `UCond`, `to_nnf`, `evaluate_condition` |
| `<algebra/systems.hpp>` | `solve_systems`, `NumberDomain`, `SystemStatus`, `SystemReason`, `SearchLimits`, `Assignment`, `Box`, `SystemResult` |
| `<algebra/limits.hpp>` | the library's resource ceilings: `kDefaultMaxMonomials`, `kDefaultMaxPolyDegree`, `kMaxExpandMonomials`, `kMaxExpandSteps`, `kMaxParseDepth`, `kMaxReportedDepth`, `kMaxTransformDepth`, and the named `PolyLimits{monomials, degree}` pair the polynomial/rational extractors take |
| `<algebra/algebra.hpp>` | everything above — the whole public API in one include (Part I and Part II) |

**Equality & proof engine (Part II):**

| Header | Public symbols (`algebra::`) |
| --- | --- |
| `<algebra/domain.hpp>` | `GuardKind`, `to_string`, `Valuation`, `ArgDomain`, `FunctionSemantics`, `FunctionRegistry`, `default_function_registry`, `DomainGuard` |
| `<algebra/polynomial.hpp>` | `polynomial_divide`, `polynomial_remainder`; the rest is `algebra::detail::polynomial` |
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
internal — include the umbrella, not the parts. One exception:
`<algebra/simplify_context.hpp>` is a part header you may include directly (the
`manipulation.hpp` umbrella does not pull it in).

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

Integer systems (Phase 7 — Part I vocabulary, WL parity `Solve[..., Integers]`):

```cpp
#include <algebra/parser.hpp>   // parse_condition
#include <algebra/systems.hpp>
using namespace algebra;
auto r = solve_systems(
    parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0"),
    {"x", "y"});
// r.status == SystemStatus::Solved — three verified integer solutions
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
No stream operators (core-I/O rule): the text form is `numerator()`/`denominator()`
as `n` (denominator 1) or `n/d`, built by the caller — see `to_string(NumValue)`.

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

Supports `+ - * /`, unary `-`, and the full comparison set.

Text form goes through **`algebra::to_string(NumValue) -> std::string`** — the
numeric headers carry no stream operators and the core never touches a terminal
(ESP32 rule, `check_ownership.sh` §5); the frontend prints what this returns.
Integral values of any kind print as an integer, non-integral rationals as
`n/d`, reals in defaultfloat (`%g`, 6 significant digits).

### Complex numbers (level A)

`NumValue` has a fourth kind, `ComplexValue`: the algebra's own two-part
number — **Re and Im, each a scalar `NumValue`** (Int/Rational/Real). It has
nothing to do with `std::complex`, and the parts keep their kind: exact
rational complex stays exact (`(1/2 + 3/4 i) + (1/4 − 1/4 i)` = `3/4 + 1/2 i`,
and `z1/z2 = −5/17 + 14/17 i` with no floating point anywhere). Only `N()`
inputs and Real leaves make a part approximate.

- Complex arises from `N()`/evaluation only (`N(sqrt(-4))` = `2i`); the parser
  has no complex literal, so the printed form (`"3 + 2i"`, `"3/4 + 1/2i"`)
  does not round-trip.
- `==` is component-wise and kind-agnostic (`2 == 2+0i == 2.0+0i`).
- Complex numbers are **not ordered**: every `<`/`<=`/`>`/`>=` with one is the
  defined `false`.
- Poison propagates (a complex or poison part poisons the whole value);
  `to_real()` is NaN and `to_rational()` poisons — a complex has no real or
  rational form.
- Level B (partial): **`i` is a reserved constant** (exact, `i^2 = -1`),
  **`conj`/`re`/`im`** work on complex values (exact parts stay exact), and
  **`sqrt` of a complex** gives the principal root — exact when `|z|` and
  `(|z|±Re)/2` are perfect-square rationals (`sqrt(3+4i) = 2+i`), an honest
  Real approximation otherwise. `abs` works: `|3+4i| = 5`. **Structural
  simplification folds i-powers inside an unevaluated tree**: `i*i → -1`,
  `i^3 → -i`, `2*i*i → -2`, `x*i^2 → -x`, `i^-2 → -1` (period 4, negative
  exponents included); `conj`/`re`/`im` fold when their argument is a folded
  constant (`conj(i^2) → -1`, `im(i^3) → -1`). An unevaluated sum under
  `conj` stays structural — no distribution without a rule for it. Still
  deferred (honest refusals): transcendentals of complex arguments,
  `sign`/`floor`/`ceil` of complex, factorization over ℂ.
- Plan and design: `COMPLEX_VALIDATION.md (unificado, formerly COMPLEX_NUMBERS_TEST_PLAN)`, `TODO_COMPLEXOS.md`;
  tests: sections CX and CB.

### `N()` — the numeric version of an expression

`algebra::N(const Expr&) -> NumValue` (in `<algebra/expr.hpp>`) converts a
closed expression to its **closest** numeric value: anything exactly
representable stays exact (`N(sqrt(4)) = 2`, `N(1/3+1/6) = 1/2`), irrational
values promote to Real (`N(pi) = 3.14159…`, `N(sqrt(5)) = 2.236…`,
`N(1+sqrt(2)) = 2.414…`, and in N-mode transcendentals of exact arguments
promote too: `N(sin(1)) = 0.841…`). Unbound variables and domain errors yield
poison (`ok() == false`) — never a fabricated number.

This is the **only** place floating point enters on purpose. Until `N()` (or
`evaluate()`) is invoked, the tree keeps its closest representation, so the
engine can never produce `sqrt(2)/sqrt(2) = 1.000001`: simplified, it is
exactly `1`, and `N` of that is exactly `1`. `evaluate()` keeps its exact-only
contract (irrational `sqrt` and non-Real transcendental arguments still
refuse); `N` is the explicit relaxation. A **rational power**
`Pow(positive base, p/q)` follows the same rule: an exact Int/Rational base
that is a perfect q-th power stays exact (`4^(1/2) = 2`, `(9/4)^(1/2) = 3/2`,
`8^(1/3) = 2`); any other exact base promotes to Real under `N`
(`2^(1/2) = 1.414…`) and refuses under `evaluate()`; a Real base is a
floating-point power; a negative or complex base refuses in both modes (no
branch-cut selection). This is what makes the integration power rule's
outputs (`g^(-1/2)` and the like) evaluable and independently checkable.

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
    UExpr lhs;                // binary + Neg
    UExpr rhs;                // binary
    std::vector<UExpr> args;  // Apply: 1+ positional arguments
    // move-only: copy deleted
};
```

**Factories** (each returns `UExpr`):

```cpp
static auto number(NumValue v);
static auto number_int(std::int64_t v);
static auto number_rational(Rational v);
static auto number_real(double v);
static auto variable(std::string_view n);
static auto neg(UExpr operand);
static auto add(UExpr l, UExpr r);
static auto sub(UExpr l, UExpr r);
static auto mul(UExpr l, UExpr r);
static auto div(UExpr l, UExpr r);
static auto pow(UExpr base, UExpr exp);
static auto apply(std::string_view name, std::vector<UExpr> a);
```

**Operations:**

```cpp
[[nodiscard]] auto evaluate() const -> NumValue;        // throws on unbound vars / domain errors
[[nodiscard]] auto clone() const -> UExpr;
[[nodiscard]] auto print() const -> std::string;
[[nodiscard]] auto short_print(int max_depth = 2) const -> std::string; // truncates deep branches with "..."
```

`print()` is part of the value contract: `parse(e->print())` must give back an expression with
the same value, and `print(parse(print(e))) == print(e)`. That holds for the forms the parser
cannot produce either — a `Rational` coefficient is emitted as a mul-precedence expression, so
`x^(1/2)` prints as `x^(1 / 2)` (glued, `x^1/2` would re-parse as `x/2`) and `Mul(1/3, x)` as
`1 / 3 * x`. The gate is `DEF-04`; the defects were R13 (`(-2)^2` → `-2^2`) and R21.

**Structural helpers:**

```cpp
[[nodiscard]] auto is_number(const NumValue& v) const -> bool;
[[nodiscard]] auto is_zero() const -> bool;
[[nodiscard]] auto is_one() const -> bool;
[[nodiscard]] auto is_neg_one() const -> bool;
[[nodiscard]] auto is_var(std::string_view n) const -> bool;
[[nodiscard]] auto free_variables() const -> std::vector<std::string>;  // sorted, distinct
```

### AST Inspection and Extraction

Umbrella header `<algebra/parts.hpp>`. Structural traversal and component extraction without canonicalization or arithmetic modification.

```cpp
#include <algebra/parts.hpp>

// Structural access to an expression's operands.
// Applies to Apply, Add, Sub, Mul, Div, Pow, Neg.
// Throws std::out_of_range if `n` is beyond the number of operands.
[[nodiscard]] auto part(const Expr& e, std::size_t n) -> UExpr;

// Returns the structural numerator.
// Rejects negative Pow exponents and Div operations appropriately.
[[nodiscard]] auto numerator(const Expr& e) -> UExpr;

// Returns the structural denominator.
[[nodiscard]] auto denominator(const Expr& e) -> UExpr;
```

Extract the maximum numeric exponent of a variable in `<algebra/manipulation/coefficient.hpp>`:

```cpp
// Retrieves the maximum numeric exponent of `var` acting as a base.
// First tries exact multivariate polynomial extraction, falling back to AST traversal.
[[nodiscard]] auto exponent(const Expr& e, std::string_view var) -> int;
```

`evaluate()` folds the tree to a single promoted `NumValue`. Mathematical constants
`pi`/`e` evaluate to `Real`. (Part II's exact `try_eval` deliberately does not.)

## Symbol identity (names live in the library, ids travel through the tree)

Folhas guardam `SymbolId` (`uint32`), nunca texto. O registro é o dono dos bytes do nome
(arena estática com tetos em `core/algebra_config.hpp`; esgotamento RECUSA, nunca truncamento).

| Função | Papel |
| --- | --- |
| `intern_name(std::string_view)` | nome → id (dedup por conteúdo; `kNoSymbol` quando o teto recusa) |
| `find_symbol(std::string_view)` | lookup **sem inserir**: o id que o nome já tem, `kNoSymbol` se ausente. Não consome arena nem falha com registro cheio — é a peça que permite comparar inteiros em caminhos quentes |
| `name_of(SymbolId)` | decode id → `string_view` (apresentação) |
| `make_var(name)` / `Var::id()` / `SameVar(a,b)` | handle opaco e comparação por inteiro |
| `const_name(MathConst)` · `const_id(MathConst)` · `math_const_of(id)` | constantes reservadas `pi/e/i`: quem CONSTRÓI pede o nome ao dono; quem COMPARA usa o id |
| `core_op_id(CoreOp)` · `core_op_of(id)` | operadores `conj/re/im` — de propósito fora do `funclib` (marcá-los "known" mudaria o motor de regras) |

Contração: `algebra::detail::expr::evaluate_impl` e companhia comparam `sym_id()`; literais de
nome ficam em exatamente dois arquivos (`funclib.cpp` para funções, `expr_core.cpp` para
constantes/op). Barreira automática: gates `hygiene.core_text` e `hygiene.layer`.

## Parser

```cpp
[[nodiscard]] auto parse(std::string_view s,
                         std::set<std::string> variables = default_variable_names(),
                         int max_nesting = kMaxParseDepth)
    -> UExpr;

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

- **Nesting limit**: the parser is recursive-descent, so `parse` caps nesting at
  `kMaxParseDepth` (2000 by default, overridable per call). Over-nested input is an
  **input error** — a parse error like any other, not a crash. `Expr` itself is not
  stack-bounded: `~Expr`, `clone()`, `free_variables()` and `depth()` are iterative, so a
  100 000-level tree can be built, copied, walked and released.
- **Literals**: all-digit → `Int` leaf (int64, range-checked; out-of-range is a parse
  error, never a wrap). A fractional or scientific literal → `Real` leaf.
- **`name(` disambiguation**: a bare `name(` is a *function call* unless `name` is in
  the variable set, in which case it is a variable and `(` starts implicit
  multiplication — `x(y+1)` → `Mul(x, y+1)`, `f(x)` → `Apply(f, [x])`. Pass a custom
  variable set as the second `parse` argument.
- Throws `std::runtime_error` on malformed input or trailing characters.

### `parse_condition` (Phase 7)

```cpp
// Parse a boolean condition: comparisons combined with && / || / !.
// The arithmetic levels are the same as parse(); the optional variable set
// has the same call-vs-product meaning.
[[nodiscard]] auto parse_condition(std::string_view s,
                                   std::set<std::string> variables = default_variable_names())
    -> UCond;
```

Three levels above the arithmetic grammar (pulled in at the bottom of
`parser.hpp`; the arithmetic levels are untouched):

```
boolean      = and-chain ( '||' and-chain )*
and          = comparison ( '&&' comparison )*
comparison   = '!' comparison | expr cmp-op expr | True | False
cmp-op       = '==' | '!=' | '<' | '<=' | '>' | '>='
```

- WL-compatible precedence: comparisons bind tighter than `&&`, `&&` tighter
  than `||`; prefix `!` is tighter than `&&` but looser than comparisons —
  `!a == b && c` parses as `And(Not(Eq(a, b)), c)`. The postfix factorial `!`
  (primary level) is untouched.
- `'(' boolean ')'` disambiguation: a `'('` group is read as a nested boolean
  iff the boolean parse ends exactly at the closing paren; otherwise the
  cursor is rewound and the arithmetic `primary` handles the group — so
  `(x + 1) == 2` still parses as an arithmetic atom.
- `True` / `False` are the boolean constants; a bare arithmetic expression
  with no comparison operator is valid only as `True` / `False`.
- Connectives are **flattened**: `a && b && c` is one `And` node with three
  children — the shape NNF and `solve_systems` consume.
- `parse()` (arithmetic) is a separate path: a comparison operator there is
  still trailing characters, so arithmetic input never silently drops a
  comparison.

```cpp
auto c1 = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
// And(Eq(x^2 + 2 y^3, 3681), Gt(x, 0), Gt(y, 0))
auto c2 = parse_condition("x > 1 || x < -1");
auto c3 = parse_condition("!x == 3");      // Not(Eq(x, 3))
auto c4 = parse_condition("True");
```

## Manipulation

Umbrella `<algebra/manipulation.hpp>` pulls in all three.

### `simplify`

```cpp
[[nodiscard]] auto simplify(UExpr e) -> UExpr;
```

Single bottom-up pass. Handles negation (double-neg, constant fold), 0/1 identities
for every operator, constant folding, `x*x → x^2`, flattening + combining like terms
by canonical monomial key, sorting by total degree descending, the Pythagorean fold
`sin(u)² + cos(u)² → 1`, the unconditional trig identities and the
`exp(u)·exp(v) → exp(u+v)` merge (`elementary_trig.hpp`), and single-arg `Apply`
constant folds (`fact(n)`, `sqrt(n)`, `sqrt(u²) → abs(u)`, elementary value folds).

### `simplify` with assumptions (Phase 7)

WL parity: `Simplify[expr, x > 0]`. The overload lives in the part header
`<algebra/simplify_context.hpp>` (the `manipulation.hpp` umbrella does not
pull it in); it reuses the engine's context vocabulary to express the
assumptions, but never runs the equality pipeline.

```cpp
// assumptions: a Phase 7 condition string, e.g. "x > 0 && y > 0".
// Pipeline: context-free simplify → one context-rules pass (every rule
// fires only under a proved sign fact) → context-free simplify.
[[nodiscard]] auto simplify(UExpr e,
                           std::string_view assumptions)
    -> UExpr;
```

Extraction from the NNF condition is **sound and deliberately incomplete**:
`And`-branches are processed conjunctively; an atom comparing a (possibly
negated) variable against an exact constant maps to the sign region it
forces — `x > 0 → Positive`, `x >= 0 → NonNegative`, `x == 0 → Zero`,
`x != 0 → NonZero`, `x < 0 → Negative`, `x <= 0 → NonPositive` (and the
constant variants: `x > c` with `c > 0` → `Positive`, `x < c` with
`c < 0` → `NonZero`, …). `Or` / `Not` / richer predicates prove nothing, and
a constraint that forces no region (`x < 5`) is skipped. Contradictory
assumptions throw `std::runtime_error` (PL-04).

A failed sign proof leaves the sub-tree untouched, so the result is always
valid on the assumption's domain. The context rules this pass applies:
`sqrt(a/b) → sqrt(a)/sqrt(b)` (a ≥ 0, b > 0), `log(a/b) → log(a) − log(b)`
(a, b > 0), `log(u^k) → k·log(u)` (u > 0, integer k ≥ 1),
`log(a) − log(b) → log(a/b)` (a, b > 0), the perfect-square trinomial
`sqrt(u² ± 2uv + v²) → u ± v` (sign of u ± v proved), plus the engine's
sign-justified function rules.

```
simplify(parse("1/sqrt(x) - sqrt(1/x)"), "x > 0")          // 0
simplify(parse("sqrt(x/y)"), "x >= 0 && y > 0")            // sqrt(x) / sqrt(y)
simplify(parse("sqrt(1/x^2)"), "x != 0")                   // 1 / abs(x)
simplify(parse("log(x/y)"), "x > 0 && y > 0")              // log(x) - log(y)
```

### `simplify_low`

```cpp
[[nodiscard]] auto simplify_low(UExpr e) -> UExpr;
```

The structural half of `simplify` on its own: one bottom-up pass that

- turns `a - b` into `a + -b` and moves a minus out of a product, out of a power
  with a positive integer exponent, and over a nested sum — every sum it emits is
  flat, every term carries one sign;
- merges factors inside products and collects repeated bases into powers
  (`x * x^2 * -(2y)` → `-2 * (x * x^2) * y`, `x^2` twice → `x^4`);
- joins like additive terms and orders them by descending degree in the first
  variable that splits them.

It does **not** cancel across a division (`(x+1)/(x+1)` stays, `exp(x)*exp(-x)`
stays), does not rewrite a function call, does not fold trig identities, and does
not use sign assumptions. That is what makes it cheap and reviewable, and it is
the shape `expand` wants before its trailing `simplify`: without it the
 distributed sum reaches `simplify` in signed chunks and like powers stay apart.
Refuses (returns the input unchanged) when the tree is deeper than
`kMaxTransformDepth`.

```cpp
simplify_low(parse("x * -(2x)"))->print();                 // -2 * x^2
simplify_low(parse("-(a - (b - c))"))->print();            // -a + b - c
simplify_low(parse("2x + 3 - x - 3"))->print();            // x
simplify_low(parse("(x+1)/(x+1)"))->print();               // (x + 1) / (x + 1)
```

### `expand`

```cpp
[[nodiscard]] auto expand(UExpr e) -> UExpr;
```

Distributes products over sums/differences (both sides), recurses, then calls
`simplify_low` and `simplify`. Distributes **products only** — `(x+y+z)^2` stays
factored. A minus on a factor is pulled out of the product before distribution,
so `-(x+1)*(x-1)` expands to `-x^2 + 1` instead of leaving a half-distributed
term.

### `trig_expand` / `trig_reduce`

```cpp
[[nodiscard]] auto trig_expand(UExpr e) -> UExpr;
[[nodiscard]] auto trig_reduce(UExpr e) -> UExpr;
```

One-pass bottom-up rewrites over a **fixed, pre-defined relation table** —
the mirror of Wolfram's `TrigExpand` / `TrigReduce` — with no domain
machinery, budgets, or trailing simplify:

| Relation | `trig_reduce` (compose) | `trig_expand` (split) |
| --- | --- | --- |
| `2·tan(u)/(1+tan(u)²)` | `sin(2u)` | |
| `1/(1+tan(u)²)` | `cos(u)²` | |
| `sin(u)²+cos(u)²` | `1` | |
| `cos(u)²−sin(u)²` | `cos(2u)` | |
| `sin(u)²−cos(u)²` | `−cos(2u)` | |
| `2·sin(u)·cos(u)` | `sin(2u)` | |
| `sin(u)·cos(u)` | `sin(2u)/2` | |
| `tan(u)·cos(u)` | `sin(u)` | |
| | | `sin(2u) → 2·sin(u)·cos(u)` |
| | | `cos(2u) → cos(u)²−sin(u)²` |
| | | `tan(2u) → 2·tan(u)/(1−tan(u)²)` |

Each rule fires only on the exact argument shape — `sin(3x)` is never
expanded, and `tan(x)` stays `tan(x)` (a lone `tan` never reduces). Every
rewrite is an identity **on the original tree's domain**: the reduced form
is valid wherever the original is defined, so the rewrites carry no domain
obligations of their own (e.g. `tan(u)·cos(u) → sin(u)` is a one-sided
rewrite). Outputs never re-match a table rule, so a single pass is the
table's fixed point. The two directions also feed the equality engine:
the `tan` rows are the same identities the engine applies in its
elementary tier (`context_rules_pass`).

```cpp
trig_reduce(parse("2*tan(x)/(1+tan(x)^2)"))->print();  // sin(2*x)
trig_expand(parse("sin(2*x)"))->print();               // 2 * sin(x) * cos(x)
```

### `replace`

```cpp
[[nodiscard]] auto replace(UExpr e, std::string_view name,
                           UExpr replacement) -> UExpr;
```

Structural substitution: clones `replacement` at every occurrence of variable `name`.

### `together`, `apart`, `cancel_checked`, `factor`

```cpp
[[nodiscard]] auto together(UExpr e) -> UExpr;
[[nodiscard]] auto apart(UExpr e) -> UExpr;                       // partial fractions in x
[[nodiscard]] auto cancel_checked(UExpr e) -> CancelResult;       // value + changed + method
[[nodiscard]] auto factor(UExpr e) -> FactorResult;               // value + changed + method
```

`apart` decomposes a **univariate** rational function over the exact rational factors of the
denominator: the whole part from polynomial division is kept, a numeric denominator is kept as
an outer division, and repeated factors are merged (`1/(x·(x+1)²)` → simple terms for `x` and
for both powers of `x+1`).

```cpp
apart(parse("x/2"))->print();                 // x / 2
apart(parse("(x^2-1)/(x-1)"))->print();       // x + 1
apart(parse("1/(x*(x+1))"))->print();         // 1 / x + -1 / (x + 1)
```

It **refuses** (returns the input unchanged) rather than producing a plausible wrong value
when: the expression is not a single-variable fraction (`x/2/y` keeps `x/2/y` as a nested
division), a denominator factor has degree ≥ 4 (closed-form roots), a quadratic factor has no
rational root and no real root, the coefficient linear system is singular, or coefficient
arithmetic would overflow. Those refusals are capability gaps tracked in `TODO_CAPACIDAD.md`
§10; the wrong-value behaviour that used to sit there is ISSUES R14 and is pinned by exact
regression tests (`AP apart(...) keeps its value`) plus the numeric property gate.

`cancel_checked` divides numerator and denominator by the polynomial GCD and reports the
factor it cancelled as a `DomainGuard{NonZero, gcd}` — cancelling `(x²-y²)/(x-y)` down to
`x + y` is only valid where `x - y ≠ 0`, and the guard is how that is kept honest:

```cpp
cancel_checked(parse("(x^2-y^2)/(x-y)")).value->print();   // x + y   guard: x - y
cancel_checked(parse("(x^2+2xy+y^2)/(x+y)")).value->print(); // x + y  guard: x + y
cancel_checked(parse("(x^2+1)/(x+1)")).changed;             // false — nothing found
```

This works multivariately since R31 fixed the monomial order. It is bounded by the same
bound as `polynomial_gcd`: when a GCD step refuses (budget / overflow) the fraction comes
back unchanged (`changed = false`). That "unchanged" is now reported honestly through
`CancelResult::gcd_complete` — **true** means the GCD ran to completion, so
`changed == false` genuinely means the fraction is coprime/reduced; **false** means a step
refused and nothing was proved. (Before this field, an unchanged fraction could not tell
the two apart; see `GcdStatus` / `polynomial_gcd_checked` below.)

### Product-pair decomposition (`product_pairs`, `only_product_pair`)

```cpp
struct ProductPair { UExpr g; UExpr h; bool verified = false; };

[[nodiscard]] auto product_pairs(const Expr& f) -> std::vector<ProductPair>;
[[nodiscard]] auto only_product_pair(const Expr& f) -> std::optional<ProductPair>;
```

Enumerates the decompositions `f = g*h` suggested by the expression's own structure: a bag of
distinct factors with integer multiplicities and **fraction-line positions** (`Div(n,d)` places
`d`'s factors below the bar; negative powers flip position), split into two non-empty sides.
Each side is rebuilt as a fraction — `x/(x²+1)`, never the redundant wrap `x·(1/(x²+1))` — so
powers split across the bar (`x²/y → x · x/y`). Passes: structural bag, then `factor(f)`, then
`factor_terms` per free variable (`x³+x → x·(x²+1)`); dedup by unordered printed keys,
capped at `kMaxPairs`, empty list above `kMaxTransformDepth`.

Redundancy policy: pairs with a unit side or a bare-reciprocal side are never reported (`1*f`
asserts nothing; `h·(1/k)` restates f). An irreducible fraction or an atomic factor yields an
empty list. `verified` means `together(simplify(g*h))` matches `together(simplify(f))` in
printed form — normalisation comparison, not a certificate. When exactly one pair survives,
`only_product_pair` returns it directly; zero and ≥2 are both `nullopt` (emptiness and
ambiguity are facts, not errors).

The intended use beyond display is pattern recognition on top of the enumeration — e.g. the
f·f′ check (`sin(x)*cos(x)` and `(x²+1)*2*x` match with their f recovered; `sec(x)*tan(x)`
and `2*x*cos(x²)` correctly do **not**: they are formula #4 and u-sub shapes respectively).
Full recipe, measured table and limitations: `PRODUCT_PAIR_DECOMPOSITION.md`. CLI:
`algebra_pairs ["expr" ...]` prints every pair for eyeballing.

### Radical forms (`denest_sqrt`, `rationalize_denominator`)

```cpp
[[nodiscard]] auto denest_sqrt(const Expr& e) -> lazy::generator<UExpr>;
[[nodiscard]] inline auto denest_sqrt_first(const Expr& e) -> std::optional<UExpr>;
[[nodiscard]] auto rationalize_denominator(const Expr& e, std::string* err = nullptr) -> UExpr;
```

The public counterparts of SymPy's `sqrtdenest` and `radsimp`, restricted to the exact-rational
class where both identities close by construction — nothing is sampled, nothing is fabricated.

`denest_sqrt` accepts `sqrt(a ± c·sqrt(n))` with a, c, n exact rationals (c signed, n ≥ 0; the
constant term may be absent). Denesting exists exactly when `p+q = a`, `4pq = c²·n` have
non-negative rational roots — i.e. `a² − c²·n` is a perfect rational square r² — and the answer
is `sqrt((a+r)/2) ± sign(c)·sqrt((a−r)/2)`, whose square returns the input by identity. Perfect
square pieces fold (`sqrt(7 − 4·sqrt(3)) → 2 − sqrt(3)`); symbolic content, negative or
non-square discriminants yield an **empty stream** (honest "no denest in this class"). The
result is a generator because multi-branch answers are the general concept — keep the input
alive during iteration (the coroutine reads it lazily, like `product_pairs`);
`denest_sqrt_first` takes the principal candidate and stops at the first answer. Tests RF-01…RF-06, RF-11.

`rationalize_denominator` multiplies top and bottom by the conjugate of a surd denominator using
the norm identity `(a + c√n)(a − c√n) = a² − c²·n` in exact Rational arithmetic:
`m/(a + c·sqrt(n)) → (m·a − c·m·sqrt(n))/(a² − c²·n)`, and `m/(c·sqrt(n)) → m·sqrt(n)/(c·n)`.
The surd stays in the numerator (that is the point); pipe the result through `simplify()`/`together()`
for a canonical form. Non-fractions, denominators without a recognised surd, and zero-norm
denominators return the input unchanged with the reason in `err`. Tests RF-07…RF-10.

## Canonicalization

```cpp
[[nodiscard]] inline auto canonicalize(UExpr node) -> UExpr;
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

### AC matching (200-case plan P2)

`<algebra/matching/matching_ac.hpp>` — separate entry point for
commutative+associative matching of `Add`/`Mul` roots; AC is never exposed
through the structural `match()`:

```cpp
enum class MatchNormalize { None, Expand };
struct AcMatchOptions { MatchNormalize normalize = None; size_t max_nodes = 4096; };
struct AcMatchHit { UExpr subtree; Bindings bindings; };

[[nodiscard]] auto match_ac(const Expr& expr, const Expr& pattern,
                            const std::set<std::string>& pattern_vars,
                            const AcMatchOptions& opts = {}) -> MatchResult;
[[nodiscard]] auto find_matches_ac(const Expr& expr, const Expr& pattern,
                                   const std::set<std::string>& pattern_vars,
                                   const AcMatchOptions& opts = {}) -> std::vector<AcMatchHit>;
[[nodiscard]] auto ac_equivalent(const Expr& a, const Expr& b) -> bool;
[[nodiscard]] auto instantiate_bindings(const Expr& pattern, const Bindings& binds) -> UExpr;
```

- `match_ac` — full-expression AC matching: Add/Mul are operand
  multisets at ANY nesting depth (root or nested — the base of
  `(3+2*x)^5 ~ (a*x+b)^n`), with finite backtracking; each pattern
  operand consumes a disjoint NONEMPTY group of target operands (no
  invented empty captures: `x+y ~ x+a+b` fails); the whole bag must be
  covered (`(x+y)+z ~ a+z` binds `a = x+y`); a compound literal operand
  `(w+z)` may consume a group of target elements. Same non-AC roots (Sub,
  Div, Pow, Apply) use the AC-aware structural matcher (binding
  consistency is AC-aware: `sin(x+1)/cos(1+x) ~ sin(u)/cos(u)` with
  u = x+1); different roots NEVER match (no implicit 0/1 operands, no
  distribution, no exponent arithmetic: `x*x*y ~ a*a+b` NO,
  `x+x*y ~ a*b` NO, `x-y ~ y-x` NO) — those fall back to the strict
  structural matcher.
- `find_matches_ac` — all-subtree search of the (optionally normalized)
  target, one hit per matched position, root first. With `normalize =
  Expand` the target is first distributed (limited: products over sums; sum
  powers untouched) and the match aborts when the result exceeds `max_nodes`
  — it never reports a truncated hit. This is what lets pattern `a*b` be
  found inside `x*(1+y)` (expands to `x + x*y`).
- `ac_equivalent` / `instantiate_bindings` — the witness pair: EVERY
  positive match re-instantiates the pattern to an AC-equivalent copy of
  the matched tree (recursive equivalence: order-insensitive Add/Mul at
  any depth, strictly positional otherwise); no hit is exempt.
- The integration-table acceptance suite (IT-001..080 raw shapes,
  IG-01..16 parameter guards, IS-01..14 subtree search + witnesses)
  lives in `tests/expression_match_integration_tests.cpp`.

## Rewrite rules

Umbrella `<algebra/rewrite.hpp>` — typed pattern → replacement rules applied
by strategy, built on the structural matcher. `rule.hpp`/`replace.hpp` hold
the rule/operation contracts; `rewrite.hpp`/`rewrite.cpp` hold the *bottom-up*
`apply_rules` engine. The two traversal strategies are distinct on purpose:

- **bottom-up** — `apply_rules(UExpr, const RuleSet&, const RewriteContext&)`: children
  before parents, a replacement is re-checked against the rules in the same visit
  (cascading), iterated over passes until stable. Bounded by `max_steps` / `max_rule_firings`.
- **top-down** — `replace_all`: at each node the rules are tried in list order and the
  first approved one replaces the node (the original children are *not* visited and the
  replacement is *not* re-tested in that pass); with no hit the children are visited in
  structural order and the rebuilt parent is not re-tested. One pass only.

```cpp
struct Rule { std::string name; Pattern pattern; Replacement replacement; };
[[nodiscard]] auto make_rule(UExpr pattern_tree, std::set<std::string> pattern_metas,
                             UExpr template_tree, std::set<std::string> template_metas,
                             std::string name = "") -> std::optional<Rule>;   // rejects MT-10

struct RewriteResult { UExpr expression; bool changed; RewriteStop stop; RewriteUsage usage; };
enum class RewriteStop { SinglePass, FixedPoint, CycleDetected, ResourceLimit, Unsupported };

[[nodiscard]] auto replace(UExpr e, const Rule&) -> RewriteResult;            // root only
[[nodiscard]] auto replace(UExpr e, const std::vector<Rule>&) -> RewriteResult;
[[nodiscard]] auto replace_all(UExpr e, const Rule& / const std::vector<Rule>&,
                               const ReplaceOptions& = {}) -> RewriteResult;  // one top-down pass
```

`Rule` captures are private internal names compiled against the pattern, so a
metavariable can never collide with a literal symbol; a template that names a
metavariable the pattern never declared is refused at `make_rule` (MT-10), and
instantiation is a single simultaneous pass (a captured tree is never re-scanned).

**`replace_repeated` — FixedPoint looping** (step 5 of the transformation-rule
plan; `RepeatedOptions{max_passes, max_total_firings}`): runs `replace_all` in
successive top-down passes until one of three terminal conditions — kept
distinct, never collapsed into a fixed point:

- **`FixedPoint`** — the new state is structurally equal to the previous one
  (a pass that changed nothing, or that changed to an equal tree, registers
  without consuming further passes);
- **`CycleDetected`** — the new state equals a state seen earlier in the run;
- **`ResourceLimit`** — the *single shared* firing budget (or the hard pass bound)
  is exhausted. The in-progress pass is discarded and the **last committed**
  state is returned; the discarded work is charged to the budget.

State identity is decided by an **`ExprCons` interning table** (see
[Hash-consing](#hash-consing-exprcons)): a state that interns to a committed
state's canonical pointer is equal *by construction* (interning verifies with
`structurally_equal` at insert), so the checks are pointer comparisons instead
of O(n) structural equality per state per pass. A hash refusal (over budget)
or a pointer mismatch degrades to structural equality — the verdict is never
weakened, only the fast path is lost. A budget or a cycle is never presented
as a fixed point.

```
[[nodiscard]] auto replace_repeated(UExpr e, const Rule&) -> RewriteResult;
[[nodiscard]] auto replace_repeated(UExpr e, const std::vector<Rule>&,
                                   const RepeatedOptions& = {}) -> RewriteResult;

// TR-05  RR(x, [x->y, y->z])       -> z    stop = FixedPoint
// TR-10  RR(f[x], [x->y, f[y]->z])  -> z    stop = FixedPoint
// RR-01  RR(x, [x->y, y->z, z->x])        stop = CycleDetected
// RR-02  RR(x, x->x+1)                     stop = ResourceLimit (not a cycle)
```

## Hash-consing (`ExprCons`)

Umbrella-less header `<algebra/expr/expr_cons.hpp>`: structural interning of
`Expr` trees — the foundation for O(1) state identity (used by
`replace_repeated`) and the roadmap item for an O(1) structural equality tier.

- **`structural_hash(const Expr&, ConsOptions)`** — iterative (stack-safe like
  the `Expr` destructor, for the 20 000-level trees the suite exercises),
  consistent with `NumValue::operator==` across numeric kinds (`2`, `2/1` and
  `2.0` hash together; poison values are tagged and never merge). Refuses
  (`nullopt`) above `ConsOptions::max_nodes` — an honest refusal, never a
  claim about the input.
- **`ExprCons::intern(const Expr&)`** — the canonical pointer of the tree's
  structural equivalence class, owned by the table. Two trees intern to the
  same pointer **iff** they are `structurally_equal`; every hash-bucket
  candidate is verified with `structurally_equal`, so a collision can never
  fabricate equality. Single-context by design: no internal synchronization
  (ESP32 rule — give each context its own table).

```cpp
struct ConsOptions { long long max_nodes = 1000000; };

class ExprCons {
public:
    [[nodiscard]] auto intern(const Expr& e, const ConsOptions& opts = {})
        -> const Expr*;                      // nullptr over budget
    [[nodiscard]] auto size() const -> std::size_t;
    auto clear() -> void;
};
```

## Solving

Umbrella `<algebra/solve.hpp>`.

```cpp
enum class SolveStatus { Finite, All, None, Partial, Unknown };

struct SolveResult {
    SolveStatus               status;
    std::vector<UExpr>        expr_roots;  // exact symbolic roots (Expr trees)
    std::vector<std::string>  roots;       // string representation
    std::string               method;      // "identity"/"linear"/"quadratic"/
                                           // "rational_root"/"cubic (cardano)"/...
};

[[nodiscard]] auto solve(UExpr expr, std::string_view var) -> SolveResult;

[[nodiscard]] auto verify_root(const Expr& expr, std::string_view var,
                                NumValue value) -> bool;

// Linear systems: exact rational Gauss for any n×n numeric system;
// Cramer 2×2 for symbolic coefficients. Failures (inconsistent, singular,
// #eq != #vars, overflow, nonlinear) are reported via `err` — never thrown.
[[nodiscard]] auto solve_system(std::vector<UExpr> equations,
                                 std::vector<std::string> vars,
                                 std::string* err = nullptr)
    -> std::map<std::string, UExpr>;
```

- `solve` — solves `expr = 0` for `var`. Classifies the simplified expression by
  degree and dispatches: degree 0 (identity / no solution), 1 (linear formula),
  2 (quadratic, exact `sqrt` check for `Int`/`Rational`), ≥ 3 (content-GCD
  factoring for symbolic coefficients → rational-root theorem + synthetic
  division → Cardano for irreducible numeric cubics, Ferrari for quartics;
  a leftover quadratic factor is solved by the exact quadratic solver).
  Degree ≥ 5 without rational roots, and symbolic coefficients with no common
  content, return honest `Partial` results with a stated reason (Abel–Ruffini;
  no general parametric formula). Real roots print with 12 digits and snap to
  exact integers within tolerance. Full contract: `Solve.md`.
- `verify_root` — substitutes `value` for `var` and checks the result is `0`.

The coefficient-vector extraction (`polynomial_coefficients`), the
content-GCD divider (`divide_content`), and the per-degree solvers live in
`algebra::detail::solve`; `solve` drives them internally.

## Derivative

```cpp
[[nodiscard]] inline auto derivative(UExpr e, std::string_view var)
    -> UExpr;
```

Post-order chain-rule differentiation, then `simplify`. Supports `+ - * / ^`
(constant and general exponent), and the functions `sin cos tan sec csc cot
asin acos atan sinh cosh tanh exp log sqrt abs floor ceil`. Constants `pi`/`e`
differentiate to `0`. Non-constant `floor`/`ceil`, `fact` of a non-constant,
and unknown/unregistered functions are reported through `*err` (returns
`nullptr` — never throws, never fabricates).

## Conditions (Phase 7)

Umbrella `<algebra/condition.hpp>`: the logical layer above `Expr` — boolean
trees produced by `parse_condition` and consumed by `solve_systems`. The
arithmetic layer is untouched: atoms own `Expr` trees, so the whole Part I
pipeline (parser, simplify, canonicalize, matching, evaluate) keeps working
on the atom sides unchanged.

```cpp
class Condition {
public:
    enum class Op { True, False, Not, And, Or, Eq, Ne, Lt, Le, Gt, Ge };

    Op op = Op::True;
    UExpr lhs;                 // atoms: the compared trees
    UExpr rhs;
    UCond sub;            // Not: the negated sub-condition
    std::vector<UCond> children;   // And / Or: 2..n
    // move-only (copy deleted)

    // Factories (all return UCond; 'not'/'and'/'or'
    // are suffixed like true_c/false_c in common compilers):
    //   true_c(), false_c()
    //   not_c(sub), and_c(a, b), or_c(a, b)
    //   connective(Op k, {c1..cn}) — flattens nested same-kind connectives
    //   atom(cmp, l, r), plus eq / ne / lt / le / gt / ge shorthand
    [[nodiscard]] auto is_atom() const -> bool;
    [[nodiscard]] auto clone() const -> UCond;
    [[nodiscard]] auto free_variables() const -> std::vector<std::string>;  // sorted, distinct
    [[nodiscard]] auto print() const -> std::string;   // parens by boolean precedence
};

// NNF: Not pushed to the atoms (De Morgan, double-negation elimination,
// atom flipping Eq<->Ne, Lt<->Ge, Le<->Gt; the sides are never swapped).
// Idempotent; the result contains no Not node.
[[nodiscard]] auto to_nnf(UCond c) -> UCond;

// Truth of the condition under a full integer valuation (variable -> int64);
// nullopt when an atom still has an unbound variable.
[[nodiscard]] auto evaluate_condition(const Condition& c,
    const std::map<std::string, std::int64_t>& val) -> std::optional<bool>;
```

The internals (`algebra::detail::condition`) — structural negation
(`negate`, atom `flip_cmp`) and exact atom evaluation under a valuation —
are driven by `to_nnf` and `evaluate_condition`, not called directly.

## Integer systems (Phase 7)

Umbrella `<algebra/systems.hpp>`: Diophantine solve — find the integer
solutions of a conjunction of polynomial conditions. WL parity:
`Solve[cond, {x, y}, Integers]`.

Pipeline (four internal headers, driven by `solve_systems`; every stage is
sound — boxes only shrink, and no budget ever weakens a verdict):

1. **normalize** (`systems_normalize`) — NNF, atom classification, support validation
2. **bounds** (`systems_bounds`) — box derivation to a fixpoint (univariate
   Cauchy bound, dominant-monomial bounds, linear sign / inequality rules)
3. **linear** (`systems_linear`) — cross-atom rules: Gauss-Jordan point
   boxes for pure-linear subsystems; disjunctions pinning one variable
4. **search** (`systems_search`) — DFS over the derived boxes,
   most-constrained variable first, with candidate reduction; every
   recorded solution is independently verified against the **original**
   condition

### Entry point

```cpp
// Solve the condition over `vars` in the integer domain. Throws
// std::runtime_error for programming-level errors (a free variable of the
// condition not in `vars`, an empty variable list); mathematical
// incompleteness is reported in the result, never thrown.
[[nodiscard]] auto solve_systems(UCond cond,
                                 std::vector<std::string> vars,
                                 NumberDomain domain = NumberDomain::Integers,
                                 SearchLimits limits = {}) -> SystemResult;
```

### Public types

```cpp
// Value domain of the unknowns. Integers is Phase 7; the others are
// reserved (rationals / reals need root isolation — out of scope).
enum class NumberDomain { Integers };

enum class SystemStatus { Solved, NoSolutions, Indeterminate };

// Stable cause codes for Indeterminate — branch on the code, not on
// diagnostic substrings (the Phase 6A pattern).
enum class SystemReason {
    None, UnboundedVariable, UnsupportedExpression, ResourceLimit
};
[[nodiscard]] to_string(SystemStatus) / to_string(SystemReason) -> std::string_view;

// Budgets. Hitting a budget can only turn a complete verdict into
// Indeterminate, never a wrong solution (every recorded solution is
// independently verified).
struct SearchLimits {
    int max_search_states = 100000;   // DFS node visits
    int max_solutions = 1000;         // recorded-solution cap
};

using Assignment = std::map<std::string, std::int64_t>;   // variable -> value

// Finite/infinite integer interval [lo, hi]; a nullopt end is ±∞.
struct Box {
    std::optional<std::int64_t> lo, hi;
    [[nodiscard]] auto finite() const -> bool;
    [[nodiscard]] auto empty() const -> bool;
    [[nodiscard]] auto size() const -> std::optional<std::int64_t>;
    void refine(std::optional<std::int64_t> nlo, std::optional<std::int64_t> nhi);
    [[nodiscard]] auto contains(std::int64_t v) const -> bool;
    [[nodiscard]] auto print() const -> std::string;
    [[nodiscard]] friend auto operator==(const Box& a, const Box& b) -> bool;
};

struct SystemResult {
    SystemStatus status = SystemStatus::Indeterminate;
    SystemReason reason = SystemReason::None;
    std::vector<Assignment> solutions;   // verified, unique, query variable order
    std::map<std::string, Box> boxes;   // derived box per listed variable
    std::int64_t search_states = 0;
    bool budget_stop = false;
    std::string blocked_detail;          // why an atom was outside the grammar
    [[nodiscard]] auto print_summary() const -> std::string;
};
```

**Honesty contract** (same philosophy as the equality engine's `UnknownReason`):

| Status | Meaning |
| --- | --- |
| `Solved` | every listed variable has a finite derived box and the search covered it completely — the solution list is complete |
| `NoSolutions` | a complete search (or a derived contradiction) found none |
| `Indeterminate` | the search could not be made complete; `reason` says why — `UnboundedVariable` (no finite box for some listed variable), `UnsupportedExpression` (an atom outside the Diophantine grammar: function call, division by a variable, Real leaf, math constant — `blocked_detail` names which and why), `ResourceLimit` (a budget bound stopped the search; partial solutions are kept and `budget_stop` is set) |

**Supported condition shape**: the NNF form — an And of conjuncts, each
conjunct a single atom or an Or of atoms. Deeper alternation (an And nested
under an Or, e.g. `a || (b && c)`) is reported
`Indeterminate(UnsupportedExpression)` — distribute the condition first.
The search's candidate reduction reuses Part I's per-degree solvers
(`<algebra/solve.hpp>`: linear / quadratic / rational-root theorem).

```cpp
#include <algebra/parser.hpp>    // parse_condition
#include <algebra/systems.hpp>
using namespace algebra;

// 3681 = 15^2 + 2·12^3 = 41^2 + 2·10^3 = 57^2 + 2·6^3
auto c1 = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
auto r1 = solve_systems(std::move(c1), {"x", "y"});
// r1.status == Solved — three solutions:
//   {x = 15, y = 12}  {x = 41, y = 10}  {x = 57, y = 6}

// Pure-linear: pinned to the unique integer point by Gauss-Jordan
auto r2 = solve_systems(parse_condition("x + y == 2 && x - y == 0"), {"x", "y"});
// r2.status == Solved — {x = 1, y = 1}

// Unbounded: never claimed "Solved"
auto r3 = solve_systems(parse_condition("x + y == 1"), {"x", "y"});
// r3.status == Indeterminate, r3.reason == UnboundedVariable
```

The internals (`algebra::detail::systems`) — the `Plan` (conjuncts / atoms /
disjuncts), the exact overflow-checked `Box` / `Range` interval arithmetic,
`refine_from_equation` / `refine_from_inequality`, the Gauss-Jordan point
boxes, and the DFS driver — are driven by `solve_systems`, not called
directly.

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
    UExpr arg;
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
[[nodiscard]] inline auto to_exact(const Expr& e) -> std::optional<UExpr>;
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
struct  MonomialLess { /* graded reverse lexicographic, x ≻ y ≻ z (R31) */ };
using CoefficientMap = std::map<Monomial, Rational, MonomialLess>;  // monomial -> coeff (no zero slots)

[[nodiscard]] auto try_to_polynomial(const Expr& e, CoefficientMap& out,
                                     PolyLimits limits = PolyLimits::defaults()) -> bool;

[[nodiscard]] auto find_polynomial_witness(
        const CoefficientMap& pa, const CoefficientMap& pb,
        const std::map<std::string, unsigned>& symbol_regions,
        std::size_t max_degree = 512)
    -> std::optional<Valuation>;
}
```

- `try_to_polynomial` — translates an expression into its exact coefficient map.
  Returns `false` when outside the polynomial grammar (a function call, a
  variable-bearing divisor, a negative/symbolic exponent), when coefficient arithmetic
  would overflow, or when the map would exceed the ceilings — all of which mean *this
  tier is not applicable*. `PolyLimits{monomials, degree}` (from `<algebra/limits.hpp>`) is
  a named pair on purpose: two positional `int`s made `(512, 4096)` vs `(4096, 512)` a legal
  call that only changes when the tier gives up. A non-positive field means **the library
  ceiling** (`kDefaultMaxMonomials` / `kDefaultMaxPolyDegree`), never "no bound"; the
  equality tiers pass their own bound from `ResourceLimits`, and `PolyLimits::rational_tier()`
  names the pair the rational tier uses. The ceiling is checked at every step of `Pow`
  extraction, not only at the end.
- `find_polynomial_witness` — for two distinct maps, an exact rational valuation at
  which they differ; `nullopt` when the maps are equal or no in-range,
  context-admissible witness is found (incompleteness, never a false proof).

All coefficient arithmetic is overflow-checked; a step that would leave the int64
range degrades to `Unknown`.

**Univariate division in the `algebra` namespace** (public, and the only polynomial
symbols outside `detail::`):

```cpp
[[nodiscard]] auto polynomial_divide(UExpr a, UExpr b, std::string_view var)
    -> std::pair<UExpr, UExpr>;          // (quotient, remainder)
[[nodiscard]] auto polynomial_remainder(UExpr a, UExpr b, std::string_view var)
    -> UExpr;
[[nodiscard]] auto polynomial_gcd(UExpr a, UExpr b, std::string_view var)
    -> UExpr;                            // constant 1 on a true coprime OR a refused step
[[nodiscard]] auto polynomial_gcd_checked(UExpr a, UExpr b, std::string_view var)
    -> PolynomialGcdResult;             // { GcdStatus, value, polynomial_input }
```

Both expand their arguments, and **a refused operation is reported, not thrown**: when a
side is not a polynomial in `var`, when coefficient arithmetic overflows, or when `b`
expands to the zero polynomial, `polynomial_divide` returns the two expanded inputs
unchanged and `polynomial_remainder` returns the (expanded) dividend. The `var` argument
is documentation — the representation is multivariate.

**The same contract holds one level down**, in `detail::poly_ops::divide`: any step that
refuses (the coefficient arithmetic bails out on `add_term`/`mul_map`/`sub_map`) yields an
EMPTY quotient with the dividend untouched — never a partial quotient beside an
unreduced remainder. That distinction is load-bearing for Euclid's algorithm: reading a
partial quotient as progress made `poly_ops::gcd` loop forever on denominators whose
rational coefficients overflow mid-division (`x^4 + 86x^3 + x^2 + x + 1` against its
derivative), which hung every `apart()` call built on such a denominator. `gcd` also
carries a hard step cap (§12 discipline): a correct run needs O(deg) steps, so anything
past the cap is a refusal, not a search.

**The monomial order, and what it buys.** The coefficient map is ordered graded reverse
lexicographic (`MonomialLess`, alphabetical order of the names as the variable priority:
`x ≻ y ≻ z`). Long division is defined by leading terms, so the order has to survive
multiplication; the lexicographic comparison of exponent maps that was there before did not
(`{y:2} > {x:2}`, but `{x:1,y:2} < {x:3}`), and division stalled with a nonzero remainder on
divisors that divide exactly — `polynomial_gcd(x^2+2xy+y^2, x+y)` reported `1`
(ISSUES.md R31). Under grevlex a single divisor is a Gröbner basis of the ideal it generates, so the
remainder comes back empty exactly when the division is exact. The GCD is now the full
R32 algorithm (content × primitive-part gcd over the fraction field), so a non-constant
`polynomial_gcd` answer really does divide both sides *and* is the greatest such divisor.
Output rebuilt from a map is presented highest monomial first: `together(1/x + 1/y)` is
`(x + y) / (x * y)`, `expand((x+y)^3)` is `x^3 + 3 * (x^2 * y) + 3 * (x * y^2) + y^3`.

**Completion vs. refusal.** `polynomial_gcd` is a value-only *adapter*: it returns the
constant `1` both when the inputs are genuinely coprime and when a GCD step was *refused*
(budget / overflow / verification), so it cannot tell the two apart. `polynomial_gcd_checked`
can: its `status` is `Coprime`, `Common`, `ResourceLimit`, `Overflow`, or
`VerificationFailed`, and `completed()` is true only for the first two. The value is the
monic gcd on completion and the neutral `1` on a refusal — a refusal is never a coprimality
proof. Maximality of a *completed* gcd is guaranteed by the field-Euclid + Gauss
construction (see `polynomial_gcd.hpp`), not by the "divides both" verification gate.

## Rational functions

Umbrella `<algebra/rational.hpp>`. Exact `(numerator, denominator)` polynomial pairs
behind the rational tier. Domain guards are deliberately **not** part of the form —
they stay with the original tree. Entirely `algebra::detail::rational` — internal to
the engine.

```cpp
namespace algebra::detail::rational {
class RationalForm {          // not default-constructible: see the note below
public:
    [[nodiscard]] static auto zero() -> RationalForm;              // num = 0 polynomial
    [[nodiscard]] static auto one() -> RationalForm;               // 1 / 1
    [[nodiscard]] static auto constant(const Rational& c) -> RationalForm;
    [[nodiscard]] static auto from(CoefficientMap num, CoefficientMap den) -> RationalForm;

    [[nodiscard]] auto zero_denominator() const -> bool;  // den empty == undefined everywhere
    [[nodiscard]] auto invariant() const -> bool;         // maps hold no zero-valued slots

    CoefficientMap num;   // empty map == the zero polynomial
    CoefficientMap den;
};

[[nodiscard]] auto try_to_rational_form(const Expr& e, RationalForm& out,
                                        PolyLimits limits = PolyLimits::rational_tier()) -> bool;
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

**Why there is no default constructor.** A `RationalForm{}` used to mean `1/1`, because an
empty `CoefficientMap` is the *zero* polynomial and the members were initialized to a constant
`1`. Zero then extracted as `1/1` (`together(0) -> 1`, `together(1/0) -> 1`) and a negation
accumulated onto the default numerator (`together(-x) -> 1 - x`). The type now has no default
constructor and no default member initializers: `zero()`, `one()`, `constant()` and `from()`
are the only ways in, each field is named at the call site. The representation is defined
by what an *empty* map means, and the two axes are independent: an empty `num` is the
*zero polynomial* (the numerator is 0, e.g. a defined zero has `num` empty and `den = {1}`),
and an empty `den` means *undefined everywhere* (the `1/0` form, e.g. an undefined
expression has `den` empty regardless of `num`). `invariant()` asserts the sparse-representation
invariant — no zero-valued coefficient in either map — at the extraction boundary in debug
builds. `DEF-03` keeps it pinned, including a `static_assert` that the type is not
default-constructible.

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

    UExpr left_canonical;    // Canonical: owned snapshots
    UExpr right_canonical;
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
    UExpr tree;
    bool fixed_point = false;
};

[[nodiscard]] inline auto elementary_normalize(UExpr e,
        const EqualityContext& ctx, equality::ResourceBudget& budget) -> NormalizeResult;

[[nodiscard]] inline auto context_rules_pass(UExpr node,
        const EqualityContext& ctx) -> UExpr;

[[nodiscard]] inline auto try_elementary_tier(EqualityResult& r, const Expr& a, const Expr& b,
        const std::function<bool(const Valuation&)>& universe,
        const EqualityContext& context, const EqualityOptions& options,
        equality::ResourceBudget& budget)
    -> EqualityResult;
}
```

- `context_rules_pass` — one bottom-up pass where each sign-sensitive rewrite
  fires only under a proved sign fact: `tan(u) → sin(u)/cos(u)`, `abs(u) → ±u`,
  `log(u·v) → log u + log v` and `sqrt(u·v) → sqrt u · sqrt v` (both factors
  `> 0`, binary `Mul` only), `log(u^k) → k·log(u)` (u > 0, k an int ≥ 1),
  `log(u) − log(v) → log(u/v)` (u, v > 0), the perfect-square trinomial
  `sqrt(u² ± 2uv + v²) → u ± v` (sign proved); plus the **unconditional trig
  identity family** (`elementary_trig.hpp`): `1 + (sin u/cos u)² → 1/cos u²`
  (Pythagorean), `a/(1/c) → a·c` (reciprocal division), `2·sin(u)·cos(u) →
  sin(2u)`, `(a/b)·b^k → a·b^(k-1)` (cancellation), `sin(u)·cos(u) →
  sin(2u)/2`, `tan(u)·cos(u) → sin(u)`, `2·tan(u)/(1+tan(u)²) → sin(2u)`,
  `a/(1+tan(u)²) → a·cos(u)²`, the Pythagorean differences and the
  sum-to-product pair — this is what closes `2·tan(x)/(1+tan(x)²) == sin(2x)`.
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

## Integration

Umbrella `<algebra/integration.hpp>` — one-variable indefinite integration over exact
real expressions (first stage; the full plan is `docs/archive/Plano_Integracao_Simbolica.md`).
The engine v2 technique hub (`<algebra/integration_engine/engine.hpp>`, callback table
ordered simplest → most complex) supersedes it for strategy work: §2.02 general-formula
coverage, the grouped u-sub fallback and the recognisers are mapped, with their measured
matrix and honest limits, in `GENERAL_FORMULAS_INTEGRATION.md`.

```cpp
[[nodiscard]] auto integrate(const Expr& integrand, std::string_view variable,
                            const IntegrationContext& context,
                            const IntegrationOptions& options = {})
    -> IntegrationResult;
```

The integrand is borrowed, never mutated; every returned expression is owned by the
result. Other free variables are treated as parameters constant in `variable`. The
result's axes are deliberately **separate** so a partial or failed run can't be read as
a proof:

```cpp
enum class IntegrationCompletion { Complete, Partial, Unevaluated };
enum class IntegrationStopReason { Finished, UnsupportedExpression, UnsupportedSemantics,
                                  ResourceLimit, ArithmeticOverflow, InvalidContext,
                                  ValidationInconclusive };
enum class IntegrationValidation { RuleChecked, DerivativeChecked, Unverified };
enum class IntegrationCoverage   { OriginalDomainCovered, ConditionalRegion, Unresolved };

struct IntegrationResult {
    UExpr primitive;                    // empty when no primitive component
    std::vector<ResidualTerm> residual_terms;   // f = dP/dx + Σ rᵢ on the region
    std::vector<std::string> validity_conditions;
    IntegrationCoverage   coverage;
    IntegrationCompletion completion;
    IntegrationStopReason stop_reason;
    IntegrationValidation validation;
    IntegrationUsage usage; std::string diagnostic;
};
```

- **Completion** — `Complete` means `d(primitive)/dx == integrand` on the declared region;
  `Partial` means a primitive `P` plus unresolved residuals (the integrand is
  `dP/dx + Σ rᵢ`); `Unevaluated` means no primitive was produced and the integrand is
  preserved. **A search failure is `Unevaluated` with a reason — never a claim that no
  elementary primitive exists.**
- **Validation** — `RuleChecked` (an audited rule with explicit preconditions fired) is
  distinct from `DerivativeChecked` (the candidate's derivative was proved equal to the
  integrand through the equality engine). An `Unknown` from that engine **never refutes** a
  `RuleChecked` result; `Unverified` means no independent route confirmed it.

### Engine v2 (`<algebra/integration_engine/engine.hpp>`, namespace `algebra::engine`)

The strategy hub: a callback table folded by first-match, ordered simplest → most complex
(identities/linearity → direct chain-reversal kernels → grouped u-sub + exact-differential
recognisers → by-parts → shape rules → registry rows → reductions → trig → partial-fraction
bridge → identity retry). Symbol level:

```cpp
enum class Status : unsigned char {
    Success,        // an antiderivative was produced
    Unevaluated,    // no strategy applied; the integrand is preserved
    Unsupported,    // a subexpression is outside the supported fragment
    ResourceLimit,  // the firing budget was exhausted (NOT a non-elementary claim)
};

struct Result {
    Status status = Status::Unevaluated;
    UExpr  antiderivative;    // owned; null unless Success
    bool   verified = false;  // dF/dx checked against the integrand (§14)
    int    firings = 0;       // strategy callbacks invoked (budget accounting)
};

[[nodiscard]] auto integrate(const Expr& integrand, std::string_view variable,
                             int budget = 256) -> Result;
```

The four axes stay separate so a failed run can't be read as a proof: `ResourceLimit`
is budget exhaustion, never a "non-elementary" claim; `verified` reports whether the
derivative oracle confirmed the primitive (Unknown from that engine never refutes).
The shared firing budget bounds every tier including nested recursion. Formula coverage,
tier ladder, recogniser mechanics and honest limits: `GENERAL_FORMULAS_INTEGRATION.md`.
- **Coverage** — how much of the original domain the primitive covers; a condition (e.g.
  `x ≠ 0`) marks `ConditionalRegion` rather than a false `OriginalDomainCovered`.

**First-stage scope:** preflight (a `Real` leaf → `UnsupportedSemantics`, no implicit
rationalization; a contradictory context → `InvalidContext`, never a vacuous `Complete`;
zero budget → `ResourceLimit` with the query preserved), the polynomial MVP
(constants, linear decomposition, `c·xⁿ`, affine powers — IN-01…IN-07), and the elementary
affine table (`1/x → log|x|`, `1/(a·x+b)`, `exp/sin/cos(a·x+b)`, `1/(1+x²) → atan`,
`log(x)` — IN-08…IN-15). Out-of-fragment inputs (`exp(x²)`, unknown `f(x)`, non-affine
arguments) come back `Unevaluated` / `UnsupportedExpression`. Inner-derivative substitution,
integration by parts, and the rational backend are later stages (plan §13). Tests:
`tests/integration_tests.cpp`.

## Build

The library is a static target: headers keep the types and declarations,
and function bodies live in `src/<area>/*.cpp`, listed in `CMakeLists.txt`
organized by subfolder. Headers live in `include/algebra/<area>/*.hpp` with
forwarding headers in `include/algebra/*.hpp`. Adding or renaming headers
requires no build changes (extracting a new body adds one `.cpp` line to
`CMakeLists.txt`). See `README.md` for the CMake + `ctest` workflow.
