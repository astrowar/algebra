# Per-file architectural analysis — `src/algebra/`

Documentation only. No production or test code was modified for this
analysis; pre-existing working-tree modifications (including
`src/algebra/parity.cpp`, `src/algebra/simplify_detail.cpp`,
`src/algebra/structural.cpp`) were preserved untouched. Inventory:
`find src/algebra -type f | sort` → **17 files, 12,488 LOC**, all read
completely (files >200 lines in 200-line chunks). Companion tracker:
`docs/architecture/trackers/src-algebra.md`.

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, branch `v2`, versão
> 0.5.0 — `CMakeLists.txt:17`)** — This revalidation is
> **documentation-only and append-only**: the original analysis
> below is preserved verbatim; status notes are appended under the
> header (this box) and as a `Revalidação` block at the top of each
> §1–§17 and of the X-07 section. Verified by reading the current
> code and `git log --oneline <baseline>..HEAD -- <file>` only — no
> builds, no source/test edits, no commit. Baseline for the
> original analysis: the document commit `405ff59f` (27/dez/2026,
> after `0587f932`/`0b1b0750`).
>
> **Result: 18 proposal entries revalidated (§1–§17 + X-07) —
> 0 fully IMPLEMENTED, 18 STILL OPEN, 0 SUPERSEDED/OBSOLETE.**
> None of the proposed core types/tables (`PowerMergePolicy`,
> `RationalFunction`, `Factorization`, `FieldElement`/`OrderedPoly`,
> `GroebnerComputation`, `ParityProof`, `ExpansionReport`,
> `SimplifyOutcome`, `EulerForm`, `AlgebraHead` dispatch,
> `BudgetLedger`) occurs anywhere in `src/`/`include/` (verified by
> grep); the `FailureKind` enum still has only `None`, `NotSupported`,
> `InvalidArgument`, `ResourceLimit` (`include/symmath/core/failure.hpp:38-43`),
> so the E-01 `BudgetExhausted`/`NotProven` kinds several proposals
> require do not exist yet. Nine entries carry a landed *increment*
> that does **not** close the proposal: §1 (SHC-108/111 `pow(0,r)`
> folds), §3 (`complex_expand(Assumptions)`), §10/§11/§14 (single
> `sorted_atom_keys` owner, C-08 in part), §13 (`match_flat` as a
> candidate), §16 (`pow(0,r)` fold in `n_evaluate`), §17
> (ExpToTrig/FunctionExpand behaviour), X-07 (example round-trip
> tests). Seven files are untouched since the analysis commit
> (`git log 405ff59f..HEAD -- <file>` empty): `arith_fold.hpp`,
> `expand_factor_detail.hpp`, `factor.cpp`, `groebner.cpp`,
> `rational_reduce.cpp`, `simplify_detail.hpp` — and `parity.cpp`
> only via the pre-analysis `604ed856`.
>
> **Revalidated inventory (28/dez/2026, `wc -l`): 17 files,
> 14,651 LOC** (+2,163 vs. the 12,488 baseline):
> `arith_fold.cpp` 1331, `arith_fold.hpp` 238, `complex.cpp` 829,
> `expand.cpp` 1384, `expand_factor_detail.cpp` 771,
> `expand_factor_detail.hpp` 102, `factor.cpp` 353,
> `groebner.cpp` 1863, `parity.cpp` 148, `polynomial.cpp` 1372,
> `rational.cpp` 683, `rational_reduce.cpp` 440,
> `simplify.cpp` 1263, `simplify_detail.cpp` 628,
> `simplify_detail.hpp` 213, `structural.cpp` 1120,
> `trigonometric.cpp` 1913. Per-file `git log` since the analysis:
> 10 files changed (`arith_fold`, `complex`, `expand`,
> `expand_factor_detail`, `polynomial`, `rational`, `simplify`,
> `simplify_detail`, `structural`, `trigonometric`), 7 unchanged.
> The headline post-analysis landings relevant here are
> `77c5feac` (arbitragem A.1–A.16: SHC-108/111, `complex_expand`
> `Assumptions`, single-`sorted_atom_keys` owner), `9063dd99`
> (exact folds: `Pow(Pow)`, `sqrt(x^2)`, …), `582d0483`/`b30b1897`
> (`match_flat` in `simplify`/`full_simplify`).
> D-06 (`factor_list_report`) predates this analysis
> (`e8d45e75`, 26/dez) and is recorded in §7 as already landed,
> not as a post-analysis increment.

## How to read this document

Each of §§1–17 is one file, in `find` order, and contains: what the file
does (from the actual code), specific concerns with `file:line`
evidence, and either a concrete proposal (before snippet, before/after
sketch, short-/long-term impact, alternatives, risk, priority, effort)
or an explicit **No proposal** justification grounded in the code.
`—` and `see module doc` are never used as an analysis.

## Proposal-ID allocation (read first)

The base catalogues define `T-01…T-12`, `S-01…S-05`, `C-01…C-04`,
`P-01…P-03`, `E-01…E-05`, `X-01…X-05`. Other module analyses have
since allocated `T-13…T-17`, `C-05`, `C-06`, `P-04`, `S-06…S-08` and
`X-06` **with different meanings** (e.g. `T-13` is `AlgebraicWitness`
in solver, `AssumptionVerdict` in core, `PathScopedTrail` in calculus).
Reusing those numbers here would collide, so this module **reuses only
the base catalogue** and allocates new IDs only from the next free
ranges, registered here and in the tracker:

| New ID | Title | Primary section |
|---|---|---|
| T-18 | `PowerMergePolicy` — typed policy replacing three bools in `merge_power_factors` | §2 |
| T-19 | `RationalFunction` — invariant `num/den` value type replacing bare `RatFn` | §§14, 11 |
| T-20 | `Factorization` — content/primitive/pieces + completeness invariant | §§5, 7 |
| T-21 | `FieldElement<F>` — typed QQ / GF(p) coefficients for Groebner | §8 |
| T-22 | `OrderedSparsePoly` — sorted-by-monomial-order invariant for Groebner `Poly` | §8 |
| T-23 | `EulerForm` — parse-once, validated Euler-shape value | §17 |
| C-07 | Single `AlgebraHead` dispatch table for the exhaustive family/subtype switches | §§1, 4 |
| C-08 | Single monomial-content / common-factor owner in `poly_canon` | §§14, 17 |
| S-09 | `BudgetLedger` — named, scoped budget with exhaustion kind | §§1, 5 |
| S-10 | `GroebnerComputation` — RAII owner of clock, limits and first-error state | §8 |
| P-05 | `ParityProof` — GateReport-backed parity proof replacing `bool verified` | §9 |
| X-07 | Algebra property/oracle matrix (expand↔factor, rational certificate, Groebner verify, trig round-trip, squarefree recomposition) | §11 (cross-cutting) |

## Cross-cutting findings (detail is per-file below)

1. **The exhaustive family/subtype `switch` is the module's dominant
   shape.** `arith_fold.cpp:780,887`, `expand.cpp:67,201,325,726`,
   `complex.cpp:276`, `simplify_detail.cpp:300`, `structural.cpp:931`
   and the trig trees (`trigonometric.cpp:193,352,551,777,1116`) each
   enumerate every `NodeFamily` and every subtype only to act on
   2–4 heads. A new node family/subtype silently falls into the
   `break`/fall-through of every one of them. This is C-07.
2. **`CanonBudget` literals are policy, but behave like constants.**
   `4096` (`polynomial.cpp:35`, `rational.cpp:37`,
   `simplify_detail.cpp` callers, `structural.cpp:315`), `512`
   (`arith_fold.cpp:133,281`), `65536` (`expand_factor_detail.hpp:27`),
   `16384/65536` (`rational_reduce.cpp:30-31`), plus loop guards of the
   form `budget.limit + 1` (`polynomial.cpp:1127`,
   `simplify_detail.cpp:485`). Nothing records *which* cap cut a run.
   This is S-09 / T-12.
3. **Three failure channels compete for the same fact.**
   `std::optional` (budget vs. domain vs. not-proven are one
   `nullopt`), `FrontierReport` with a free-text `reason`
   (`factor.cpp:104`, `complex.cpp:520`, `rational.cpp:545`), and
   `*_labeled` structs carrying a raw `const char*`
   (`trigonometric.cpp:959`, `simplify_detail.hpp:204`). Callers that
   want to retry or distinguish "cut" from "not in domain" must parse
   strings. This is E-01/E-02/E-03 throughout.
4. **Canonical-form duplication is a discipline, not a type.**
   Distinct-atom collection is re-implemented as
   sort-then-`std::unique` in `polynomial.cpp:141`,
   `rational.cpp:116`, `simplify_detail.cpp:260`, and
   `trigonometric.cpp:880`; monomial content is re-implemented in
   `simplify_detail.cpp:517` (via `mono_common_factor`), `factor.cpp`
   (`strip_var_power`), and `trigonometric.cpp:880`. All currently
   sort first (verified by reading), so this is C-04/T-03 + C-08
   risk, not a live bug — except where it is coupled to a second,
   genuinely divergent representation (see §10, `KFrac`/`PVoly`).
5. **Proof is a `bool` wherever a gate report would fit.**
   `parity.cpp:117,122` sets `verified = true` after `equivalent(...)`
   but does not record which cross-product identity closed;
   `simplify.cpp:660-670`'s `CandidateSearch.truncated` is a bool
   that `simplify_report` must re-derive by re-running the search
   (`simplify.cpp:1010-1019`). This is T-06/P-01/P-05.

### Revalidação dos achados transversais (28/dez/2026, HEAD `bb67dd42`)

- **1. Exhaustive switches — STILL OPEN.** Now 19
  `switch (…type().family)` sites in `src/algebra/*.cpp`
  (`arith_fold.cpp:1216`, `complex.cpp:519`, `expand.cpp:296,432,558,1176`,
  `groebner.cpp:582`, `rational_reduce.cpp:36,142`,
  `simplify_detail.cpp:300`, `structural.cpp:992`,
  `trigonometric.cpp:194,374,582,951,1307,1431,1694,1810`); no
  `AlgebraHead` dispatch table (C-07) exists.
- **2. `CanonBudget` literals — STILL OPEN.** `512`
  (`arith_fold.cpp:133,281`, `expand.cpp:1378`), `2048`/`128`
  (`complex.cpp:36,670`), `4096` (`complex.cpp:243` is the
  `|k| ≤ 4096` pow cap), `65536` (`expand_factor_detail.hpp:27`)
  all remain bare literals; no `BudgetLedger` (S-09), and no
  `budget.limit + 1` guard was removed (`polynomial.cpp:356,1119`).
- **3. Three failure channels — STILL OPEN.** `FrontierReport`
  with free-text `reason` still drives `factor.cpp:100-108`,
  `rational.cpp:523-525` (`frontier_of` → `InvalidArgument` for
  every reason) and `trigonometric.cpp` labelled faces;
  `std::optional` still conflates budget/domain/not-proven.
- **4. Canonical-form duplication — PARTIALLY IMPROVED, still
  open.** `77c5feac` made distinct-atom collection a single owner:
  `sorted_atom_keys` (`src/internal/poly_canon.cpp:1015`), with
  `polynomial.cpp:141`, `rational.cpp:117` and
  `simplify_detail.cpp:268` delegating to it, and
  `poly_constant_content`/`poly_monomial_content`
  (`poly_canon.cpp:1000,940`) similarly owned — but monomial
  content is still re-implemented in `trigonometric.cpp:1062`
  (`monomial_content`) and `factor.cpp:139,159`
  (`min_exponent_of`/`strip_var_power`). C-08 is therefore
  partially landed, not closed.
- **5. Proof as a `bool` — STILL OPEN.** `parity.cpp:117,122`
  still sets `verified = true` with no closing-identity record;
  `simplify.cpp:551-568` still carries `CandidateSearch.truncated`
  and `simplify_report` still re-runs `build_candidates`
  (`simplify.cpp:1243-1244`).

---

## §1 — `src/algebra/arith_fold.cpp` (1,002 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> C-07 + S-09 (T-09/C-03 increment).** Current: 1,331 LOC
> (was 1,002). `normalize_container` (`arith_fold.cpp:1089`)
> and `fold_exact` (`:1211`, switch `:1216`) are still exhaustive
> family/subtype switches; no `AlgebraHead` table. `LikeFold` still
> carries `CanonBudget budget{512}` (`:133`) and `merge_exponent`
> still uses `CanonBudget{512}` (`:281`); `assemble_fold` still
> dedups by linear scan over `emitted` (`:220-236`). No
> `BudgetLedger` (S-09). Zero-policy increment **partially
> landed behaviourally**: SHC-108/111 folds `pow(0, r>0)` in
> `src/internal/power_rules.cpp:104` and
> `src/internal/poly_canon.cpp:600` (via `77c5feac`/`9063dd99`
> era), and `fold_pow` (`:970`) now folds `0^a` for proven-positive
> `a` (`:989-995`) — but the policy is still per-function
> (`fold_product` `:589`), not a shared `PowerClass`. File changed
> since the analysis (`git log 405ff59f..HEAD`): 5 commits, last
> `9063dd99`.

### What it does

Exact folding kernel for the whole system: `subst_node`/`subst_var`
(binder- and capture-aware substitution), `fold_sum`/`fold_product`/
`fold_pow`, `fold_exact` dispatch, `merge_exp_factors`, notable-value
evaluation (`trig_pi_value`, `inverse_trig_value`,
`lambert_self_identity`), and `normalize_container`. The header
contract is strict: numeric folding is forbidden; only exact rational /
integer-power / notable-point reductions are produced, everything else
stays structural. It is consumed by calculus through `calc_detail`.

### Concerns

- **Exhaustive dispatch boilerplate dominates the file.**
  `normalize_container` (`:780`) and `fold_exact` (`:887`) are
  ~110-line family/subtype switches whose only live arms are
  `Add`/`Mul`/`Pow`/`Fn`; every other subtype is a `break`. Adding a
  node family requires editing every switch in the module, and the
  compiler cannot tell you which you missed. **C-07.**
- **`LikeFold` carries unowned state and a hard-coded budget.**
  `struct LikeFold { CanonBudget budget{512}; … }` (`:132-135`) and
  `merge_exponent`'s local `CanonBudget budget{512}` (`:281`) are
  magic caps with no name, no caller visibility, and no record of
  exhaustion; `assemble_fold` (`:210-`) dedups groups with a linear
  scan over `emitted` (`seen == piece.sig`). **S-09, T-12, T-03.**
- **Zero handling is policy, but looks like arithmetic.**
  `fold_product` returns `number(0)` for a zero literal when no
  extended factor is present (`:589`), while `fold_pow` preserves
  `0^0` (`:647-650`) and `0^a` only for proven-positive `a`
  (`:660-664`). The pointwise/rational-function distinction is
  encoded per function, not as a parameter — the same concept
  `simplify.cpp:148` (`rational_form_candidate`) implements with the
  opposite zero-numerator convention. **C-03, T-09.**
- **State lifetime is lexical but fragile.** `LikeFold` groups are
  accumulated across terms in `route_fold_term` (`:170-`) and only
  rendered at the end; a budget cut inside `canon_polynomial` falls
  back to the legacy path silently (`:176`), so the same input can
  take the canonical or legacy path depending on budget headroom.
  **S-09.**

### Proposal — C-07 + S-09 (P1, M; T-09/C-03 as the zero-policy increment)

```cpp
// BEFORE — arith_fold.cpp:887-900 (fold_exact, abbreviated): one of five
// identical exhaustive switches in this file
switch (expr.type().family) {
  case NodeFamily::Algebraic:
    switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
      case AlgebraicNodeType::Add: { /* flatten -> fold_sum */ }
      case AlgebraicNodeType::Mul: { /* flatten -> fold_product */ }
      case AlgebraicNodeType::Pow: return fold_pow(expr);
      case AlgebraicNodeType::RootOf:
      case AlgebraicNodeType::Count: break;
    }
    break;
  // ... Numeric, Atomic, Functional, Evaluation, Structural, Calculus,
  //     LinearAlgebra, Logic, Quantum: all `break` except Fn -> fold_fn
}
return expr;
```

```cpp
// AFTER — C-07: dispatch is data, not nested switches. One table, keyed
// by NodeIdentity; handlers are the existing functions.
using AlgebraHandler = Expression (*)(const Expression&);
constexpr auto FOLD_HANDLERS = std::to_array<std::pair<NodeIdentity, AlgebraHandler>>({
  {identity_of(AlgebraicNodeType::Add),  &fold_exact_add},
  {identity_of(AlgebraicNodeType::Mul),  &fold_exact_mul},
  {identity_of(AlgebraicNodeType::Pow),  &fold_pow},
  {identity_of(FunctionalNodeType::Fn),  &fold_fn},
});
Expression fold_exact(const Expression& expr) {
  if (auto h = lookup(FOLD_HANDLERS, expr.type())) return (*h)(expr);
  return expr;  // everything else: structural, by construction
}
// S-09: the 512 becomes a named, scoped budget whose exhaustion is a value
struct BudgetLedger { std::size_t limit; std::size_t used = 0;
  bool spend(std::size_t n); FailureKind exhaustion_kind() const; };
LikeFold::budget -> BudgetLedger{LikeFoldBudget};  // kLikeFoldBudget, named in T-12 audit
```

**Short-term.** Behaviour-neutral: handlers are the existing
functions; the `512` literal moves to a named constant. The linear
`emitted` scan in `assemble_fold` can be replaced by a
`DistinctSet<std::vector<MonoKey>>` (T-03) in the same touch.
**Long-term.** A new node head is one table row; a missing handler
is a compile-time/static-assert question, not a probe. Budget
exhaustion becomes queryable (`exhaustion_kind()` → E-01
`BudgetExhausted`), ending the silent canonical/legacy path switch.
**Alternatives.** Keep switches and add a comment — rejected: that is
the current state and it is what produced the Erfi-class omissions
elsewhere. Generate the switches — rejected: generation without a
single table still duplicates the handler list.
**Risk.** Medium: `fold_exact` is on every calculus path; the table
must preserve the exact `return expr` fallback for
`Numeric::Rational/Approximate` and `Hold/Inactive` inertness.
**Priority / effort:** P1 / M (dispatch) + P2 / S (budget naming).

---

## §2 — `src/algebra/arith_fold.hpp` (238 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-18 `PowerMergePolicy`.** Unchanged since the analysis:
> `git log 405ff59f..HEAD -- src/algebra/arith_fold.hpp` is
> empty (last touch `58ec0c67`, pre-analysis). Current: 238
> LOC. `merge_power_factors` still takes three booleans
> (`arith_fold.hpp:144-147`); call sites still pass them
> positionally — `arith_fold.cpp:1054` (`false,false,true`)
> and `expand.cpp:616-622` (`true,true,false`). No
> `PowerMergePolicy` type exists. The header-template scan
> concern is also unchanged (`:161-197`).

### What it does

Private (non-public) header declaring the exact-fold API
(`fold_exact`, `fold_sum`, `fold_product`, `fold_pow`,
`normalize_container`, `eval_at`, …) and, unusually, *implementing*
`merge_power_factors` as a header template plus
`merge_same_base_powers`. The template merges same-base powers using
a caller-supplied exponent-sum lambda and three boolean guard flags.

### Concerns

- **Three booleans encode a policy, and callers must remember all
  three.** `merge_power_factors(…, bool preserve_mul_base, bool
  absorb_unitary_fractions, bool fold_result)` (`:142-146`). The
  four call sites (fold_product via `merge_same_base_powers` at
  `arith_fold.cpp:719`, `expand.cpp:386` with `true,true,false`,
  `merge_same_base_powers` with `false,false,true`) encode
  "which caller am I?" only in argument order. Swapping two bools
  compiles and changes Riccati residual-prover behaviour — the
  header comment at `:118-121` documents exactly this hazard.
  **T-18.**
- **Header template with mutable scan state.** The template mutates
  parallel vectors `bases`/`exponents`/`group_from_pow` with a
  linear `expr_equal` scan per factor (`:168-`) and a second scan
  for unitary fractions (`:185-`). O(n²) in factor count, and the
  `group_from_pow` guard is a state machine expressed as a flag
  array. **T-03, T-18.**
- **A function-pointer traversal contract with no context.**
  `ContainerSelfRule` is a plain function pointer (`:110-118`);
  the ROM-08b comment admits capturing callers cannot exist. This
  is a deliberate, documented constraint — not a defect — but it
  means any future context-carrying rule must fork the traversal.

### Proposal — T-18 `PowerMergePolicy` (new, P1, M)

```cpp
// BEFORE — arith_fold.hpp:142-146
template <typename SumExponents>
std::optional<std::vector<Expression>> merge_power_factors(
    const std::vector<Expression>& factors,
    SumExponents&& sum_exponents,
    bool preserve_mul_base, bool absorb_unitary_fractions, bool fold_result);
```

```cpp
// AFTER — the policy is a named value; the template takes it, not three flags
struct PowerMergePolicy {
  enum class MulBase { Fuse, Preserve };          // was preserve_mul_base
  enum class UnitaryFractions { Absorb, Keep };   // was absorb_unitary_fractions
  enum class Result { FoldEach, Leave };          // was fold_result
  MulBase mul_base = MulBase::Fuse;
  UnitaryFractions unitary = UnitaryFractions::Keep;
  Result result = Result::FoldEach;
  static PowerMergePolicy fold_product();         // Fuse / Keep / FoldEach
  static PowerMergePolicy expand_postpass();      // Preserve / Absorb / Leave
};
template <typename SumExponents>
std::optional<std::vector<Expression>> merge_power_factors(
    const std::vector<Expression>& factors, SumExponents&& sum_exponents,
    PowerMergePolicy policy);
```

**Short-term.** Mechanical rename at the four call sites; the two
named factories capture the two real policies today. The linear
scan can be replaced by a `CanonicalKey` map (T-03) behind the same
signature. **Long-term.** A new caller states its policy by name;
"did I pass the Riccati guard?" becomes a type question. The
`group_from_pow` flag array becomes a `Group { base, exponent,
from_pow }` value. **Alternatives.** A struct of bools with
initializers — rejected: still positional, still swap-prone.
Keep bools + assert — rejected: asserts don't help the next
caller who reads only the signature. **Risk.** Low: the template
is internal to `src/algebra` + `expand.cpp`. **Priority / effort:**
P1 / M.

---

## §3 — `src/algebra/complex.cpp` (560 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> S-09 + E-02 (C-07 increment).** Current: 829 LOC (was 560).
> Caps unchanged: `depth >= 8` (`:101,118,137`), `|k| <= 4096`
> (`:243`), `WalkCtx` `budget = 2048` / `depth >= 128`
> (`:36,670`); `reduce_node` still an exhaustive switch
> (`:519`); `complex_conjugate_report`/`complex_abs_report`
> still return `NotSupported, nullptr` (`:789,826`). No
> `ComplexOutcome`/`BudgetLedger`. **Landed increment (not the
> proposal):** `complex_expand(const Expression&,
> const Assumptions&)` (`complex.cpp:741`, header
> `include/symmath/algebra/complex.hpp:31`) with guarded
> `assumed_real_expr`/`exp_euler_under` rules — `77c5feac`
> (arbitragem A.1–A.16, D-08 ordem 3). The SHC-108/111
> Gaussian-zero fold is also there (`:231`). File changed
> since the analysis: 3 commits, last `77c5feac`.

### What it does

Literal arithmetic in `Q(i)`: recognition of `LitC` (alias for the
shared `detail::Gauss`), `fold_add`/`fold_mul`/`fold_pow` over
literals, a post-order `walk` with budget/depth guard, and the
public `complex_expand`, `complex_conjugate`/`complex_abs` plus
their `*_report` wrappers. Symbolic distribution (e.g.
`(x+i)(x-i) = x²+1`) is an explicitly documented gap.

### Concerns

- **Depth and exponent caps are bare literals, and they disagree.**
  `lit_of_depth`/`mul_lit`/`add_lit` cut at `depth >= 8` (`:96,110,
  132`), `WalkCtx` at `depth >= 128` and `budget = 2048` (`:31-36,
  446`), and `fold_pow` at `|k| <= 4096` (`:229`). Three budgets,
  three units, no shared type; `complex_expand` reports only
  `Expression()` on truncation (`:470`), so a caller cannot tell
  "cut" from "not a literal". **T-12, S-09, E-03.**
- **Reports use `NotSupported` with a `nullptr` reason for the
  "not a literal" case** (`complex_conjugate_report:520`,
  `complex_abs_report:557`), while the null-input case gets
  `InvalidArgument` + `"null_expression"`. The `FrontierReport`
  precedence rule (refusal echoes the input) is followed, but
  `nullptr` reason makes "out of scope" indistinguishable from
  "no diagnostic recorded". **E-02, E-05.**
- **The `reduce_node` exhaustive switch** (`:276-374`) enumerates
  every family/subtype to act on `Complex`/`Add`/`Mul`/`Pow`, with
  duplicated `return std::nullopt;` at `:374`. **C-07.**
- **State lifetime is handled correctly — keep it.** `WalkCtx`
  marks `truncated` and the public face converts it to absence
  instead of publishing a partial walk (`:446-470`). This is the
  COR-02 pattern done right and should be the template for S-09,
  not replaced.

### Proposal — S-09 + E-02 (P1, M; C-07 as the dispatch increment)

```cpp
// BEFORE — complex.cpp:518-521
FrontierReport complex_conjugate_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto result = complex_conjugate(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, nullptr};  // why?
  return FrontierReport{*result, FailureKind::None, nullptr};
}
```

```cpp
// AFTER — the refusal carries its kind; the walk budget is a ledger value
enum class ComplexRefusal { NullInput, NotALiteral, BudgetExhausted, DepthExhausted };
struct ComplexOutcome { std::optional<Expression> value; ComplexRefusal refusal = ComplexRefusal::NullInput; };
// complex_conjugate() -> ComplexOutcome; *_report maps refusal -> FailureKind
// (NotALiteral -> NotSupported + "not_a_literal"; Budget/Depth -> E-01 BudgetExhausted)
WalkCtx -> BudgetLedger{ComplexWalkBudget /*2048*/, ComplexDepthBudget /*128*/};
```

**Short-term.** Additive outcome type beside the existing
`std::optional` faces; `*_report` becomes a pure mapping.
**Long-term.** "Cut vs. not a literal" is queryable; the three caps
become one policy table (T-12). **Alternatives.** Keep `nullopt`
and document — rejected: the report already exists to carry this
and currently throws it away. **Risk.** Low: faces are leaf
functions. **Priority / effort:** P1 / M (outcome) + P2 / S
(dispatch table via C-07).

---

## §4 — `src/algebra/expand.cpp` (910 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> S-03 + C-07 (`ExpansionReport`).** Current: 1,384 LOC
> (was 910). `expand_report` still returns
> `FrontierReport{expand(...), FailureKind::None, nullptr}`
> for every non-null input (`:811-816`); no strategy/
> `complete` record. Binomial cap still `count > 64`
> (`:38,202`); four exhaustive switches remain
> (`:296,432,558,1176`). No `ExpansionReport`/
> `ExpansionStrategy`. (Behaviour increment only:
> `9063dd99` added tower/`sqrt(x^2)` folds, e.g.
> `combine_powers` `Pow` handling `:570-590`.) File changed
> since the analysis: 5 commits, last `9063dd99`.

### What it does

Distributive expansion built on `internal/poly_canon`: `expand`
(normalize → rebuild → `combine_powers`), `expand_all`
(`expand_node`), `expand_children` fallback distributing over sums
and integer powers when the canon refuses the input, binomial
expansion (`expand_binomial_pow`, `2 <= n <= 64`), and a large
`piecewise_expand` that distributes `Add`/`Mul`/integer powers over
`Piecewise` cases via `PwCase`. `*_report` faces only reject null.

### Concerns

- **Four traversals, four exhaustive switches, one job each.**
  `expand_children` (`:67`), `expand_node` (`:201`),
  `combine_powers` (`:325`), `piecewise_expand_node` (`:726`) each
  enumerate all families/subtypes. The `Mul` distribution fallback
  in `expand_children` (`:86-103`) and the `(a·b)^n` distribution
  in both `expand_children` (`:104-112`) and `expand_node`
  (`:222-231`) are near-duplicates with subtly different recursion
  (`expand` vs `expand_node`). **C-07, C-01.**
- **Budget exhaustion is invisible by design, and the header says
  so.** The file comment states an overflow "devolve-se expansão
  parcial via descida estrutural" — a partial expansion is
  returned with `FailureKind::None` from `expand_report`
  (`:507-515`). A caller cannot distinguish "fully expanded" from
  "canon cut, structural fallback ran". **E-01, T-05, S-03.**
- **`expand_binomial_pow` hard-codes `count > 64` rejection**
  (`:40`) and re-expands recursively with no shared budget; the
  64 is the same "anti-soufflement" cap class as `rational_reduce`'s
  `kMaxExponent = 64` and `simplify.cpp`'s `literal_rational` cap.
  **T-12, S-09.**
- **`piecewise_expand` is the most careful file in the module about
  proof strength** (conditions and otherwise-case preserved, no
  reordering to `otherwise`). It is also the largest single
  function here and has no `*_report` face of its own — budget/
  fallback state is unobservable.

### Proposal — S-03 + C-07 (P1, M)

```cpp
// BEFORE — expand.cpp:507-515
FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  return FrontierReport{expand(expression, assumptions), FailureKind::None, nullptr};
  // canon cut? structural fallback? binomial cap? all "None"
}
```

```cpp
// AFTER — expansion records which strategy ran and whether it completed
struct ExpansionReport { Expression value; ExpansionStrategy strategy;
                         bool complete = true;  // false => canon cut, fallback only
                         FailureKind failure = FailureKind::None; };
enum class ExpansionStrategy { Canon, StructuralFallback, Binomial };
FrontierReport expand_report(...) -> reports complete=false with
  FailureKind::BudgetExhausted (E-01) when the canon cut, else None.
```

**Short-term.** `expand` keeps its signature; a new
`expand_with_report` internal face records the strategy.
**Long-term.** Callers (solver residual proofs, `simplify`
candidates) can stop treating a fallback expansion as a canonical
one — the `combine_powers` tower guard at `:355-365` exists
precisely because expansions are not all the same strength.
**Alternatives.** Add a `bool complete` out-parameter — rejected:
that is the `bool& inconclusive` pattern already rejected in
calculus S-06. **Risk.** Medium: `expand` is called recursively
from `combine_powers` itself (`:386`); the report must not
re-enter the recursion. **Priority / effort:** P1 / M.

---

## §5 — `src/algebra/expand_factor_detail.cpp` (781 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-20 `Factorization` + S-09.** Current: 771 LOC (was 781).
> `factorize` still returns `std::optional<FactorResult>` and
> takes `const char** abort_reason` (`:745-746`); the
> `bool* truncated` / `const char* abort` threading through
> `fail_scan`/`find_rational_root`/`univariate_factor`/
> `recurse_factor` is intact (`:332,365,422,585,637`). No
> `Factorization`/`BudgetLedger`. Incidental only:
> `77c5feac` delegated `content_of` to
> `poly_constant_content` (`:677`). File changed since the
> analysis: 1 commit (`77c5feac`).

### What it does

Private helpers for expand/factor: Gauss content and primitive
parts, dense univariate projection, lazy divisor streams
(`DivisorCursor`), rational-root scan (`run_sign_pass`,
`find_rational_root`), synthetic division, difference-of-squares
recursion, and `factorize` (content → `recurse_factor` →
`merge_multiplicities`). Budgets are layered: `CanonBudget`,
`ScanWorkAccount` (8192 candidate-degree units), and
`kDivisorEnumerationUnits = 1<<20`.

### Concerns

- **Three independent budget accounts, three exhaustion channels,
  one public `nullopt`.** `find_rational_root` conflates "no root"
  and "interrupted" into `bool` (`:420-447`); `univariate_factor`
  breaks the loop on either (`:612`); `factorize` distinguishes
  them only through the side channels `bool* truncated` and
  `const char** abort` (`:755-776`). The header comment at
  `expand_factor_detail.hpp:97-99` documents this as the contract —
  it is a boundary signature that forces `factor.cpp` to invent
  `FactorFail` (`factor.cpp:66`) to recover what was lost.
  **E-03, S-09.**
- **The `const char* abort` first-wins channel** (`mark_abort`,
  `:91-95`) is a stringly-typed failure kind. `factor_report_impl`
  (`factor.cpp:104-111`) maps any non-null `abort_reason` to
  `ResourceLimit`, including `coefficient_outside_long_long` and
  `degree_ceiling_exceeded` — which are domain limits, not budget
  cuts. **E-01, E-02.**
- **`ScanWorkAccount` is a well-documented, well-tested policy
  knob** (`:68-79`, calibration history in comments) — but it is
  the third accounting system in one file, and `scan_work_spend`
  charges `trimmed.size()` per candidate (`:388`), a heuristic
  whose units are not named anywhere a caller can see.
  **T-12.**
- **`DivisorCursor` is a resumable stream with `rewind()`**
  (`:273-345`); `run_sign_pass` replays the whole `q` stream for
  every `p` (`:379`). Correct (legacy order preserved), but the
  O(p·q) replay is a state-lifetime hazard: `head` is mutable and
  `failed` is sticky, and neither is visible in the return type.

### Proposal — T-20 `Factorization` + S-09 (P1, M)

```cpp
// BEFORE — expand_factor_detail.hpp:99-102 / expand_factor_detail.cpp:755
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason = nullptr);
// callers recover the reason via bool* truncated + const char* abort (factor.cpp:80-89)
```

```cpp
// AFTER — the outcome is a value; completeness is a field, not a side channel
struct Factorization {
  Rational content; std::vector<FactorPiece> pieces;   // primitive, distinct, multiplicity >= 1
  bool complete = false;                               // true iff no budget cut anywhere
  FactorRefusal refusal = FactorRefusal::None;         // BudgetExhausted | DomainLimit | NotApplicable
};
Factorization factorize(const CanonPoly& poly, BudgetLedger& budget);  // no out-params
// FactorResult kept as a projection: Factorization::to_factor_result() for existing callers
```

**Short-term.** `factorize` returns `Factorization` internally;
`factor.cpp`'s `FactorFail` enum and the `bool*`/`const char**`
threading disappear. **Long-term.** "Partially factored" is
unrepresentable as success: `factor()`'s identity fallback
(`factor.cpp:285`) is triggered by `!complete`, not by a
reinterpreted `nullopt`. **Alternatives.** Keep `nullopt` + a
struct out-param — rejected: that is the current `FactorFail`
pattern, one more invented kind per caller. **Risk.** Medium:
`factorize` is called from `factor.cpp` (×3), `rational.cpp`
(`rational_linear_shape`), and `trigonometric.cpp`
(`trig_factor_labeled`); all three must migrate together.
**Priority / effort:** P1 / M.

---

## §6 — `src/algebra/expand_factor_detail.hpp` (102 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-20 (header half of §5).** Unchanged since the analysis:
> `git log 405ff59f..HEAD -- src/algebra/expand_factor_detail.hpp`
> is empty (last touch `8825d31d`, pre-analysis). Current:
> 102 LOC. `FactorResult` still has no completeness field
> (`:86-89`); `factorize` still takes `const char**`
> (`:99-100`); `reciprocal` still carries the caller-guaranteed
> `r != 0` precondition (`:70`, defined `:697` in the `.cpp`);
> `kDefaultBudget = 65536` (`:27`) still a bare literal.
> No `try_reciprocal` / `Factorization`.

### What it does

Private header for the expand/factor helpers: `kDefaultBudget =
65536`, `NormalizedPolynomial` (`CanonPoly` + `CanonAtoms`),
scalar helpers (`content_of`, `scale_poly`, `reciprocal`,
`scale_coefficient`), `FactorPiece`/`FactorResult`, and the
`factorize` declaration with its `const char** abort_reason`
parameter.

### Concerns

- **`reciprocal` and `scale_coefficient` are declared with
  caller-guaranteed preconditions** (`:56-70`, "`r != 0` garantido
  pelo chamador") and re-declared identically in the `.cpp`
  (`:681-700`). Two declarations, one contract, no enforcement —
  a caller passing zero gets a trap/division, not a refusal.
  **S-04, T-10.**
- **`FactorResult` has no completeness field** (`:90-94`): a
  `FactorResult` produced after a non-budget abort (remaining
  form published as irreducible) is indistinguishable from a
  complete factorization. The header comment at `:96-99` states
  the distinction exists but encodes it only in the
  `abort_reason` out-parameter. **T-20.**
- **`kDefaultBudget` is a bare `inline constexpr std::size_t`**
  with a Portuguese comment about partial expansion being
  "honest, never a reject". It is the only budget in this header,
  but the `.cpp` adds two more accounts that the header does not
  mention. **T-12, S-09.**

### Proposal — T-20 (P1, S; the header half of §5)

```cpp
// BEFORE — expand_factor_detail.hpp:90-102
struct FactorResult { Rational content = Rational{1}; std::vector<FactorPiece> pieces; };
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason = nullptr);
```

```cpp
// AFTER — header carries the invariant, not the out-param
struct Factorization {  // see §5
  Rational content; std::vector<FactorPiece> pieces;
  bool complete; FactorRefusal refusal;
  // invariant: pieces are pairwise-distinct CanonPolys, each primitive,
  // content * prod(pieces^exp) == input (when complete)
};
Factorization factorize(const CanonPoly& poly, BudgetLedger& budget);
Rational reciprocal(const Rational& r);  // precondition -> checked factory:
std::optional<Rational> try_reciprocal(const Rational& r);  // nullopt on zero
```

**Short-term.** Header-only move of the type; `reciprocal` call
sites (3 in this file's TU) switch to `try_reciprocal` or keep a
documented internal `reciprocal` behind an assert. **Long-term.**
Completeness is a field of the value, so `factor_list_report`'s
"abort_reason != nullptr with factored present" case
(`factor.cpp:311-314`) becomes `!complete` — readable, testable.
**Alternatives.** Add `bool complete` to `FactorResult` and keep
the out-param — rejected: two channels for one fact. **Risk.**
Low. **Priority / effort:** P1 / S.

---

## §7 — `src/algebra/factor.cpp` (353 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-20 + E-01/E-05.** Unchanged since the analysis:
> `git log 405ff59f..HEAD -- src/algebra/factor.cpp` is empty
> (last touch `e8d45e75`, 26/dez — D-06, pre-analysis).
> Current: 353 LOC. `FactorFail` still invented here
> (`:60`) with `factor_polynomial(..., FactorFail*,
> const char**)` (`:72-73`) and the `OutsideDomain` →
> `InvalidArgument` / interrupted → `ResourceLimit` mapping
> (`:100-108`); `FactorListReport::failure` still defaults
> to `NotSupported` (`include/symmath/algebra/factor.hpp:59`).
> No `FactorOutcome`/`failure_kind_of` table. D-06 itself
> (`factor_list_report`, zero-polynomial refusal
> `factor.cpp:287-324`) was already landed before this
> analysis and is **not** a post-analysis increment.

### What it does

Public factor faces over `ef::normalize`/`ef::factorize`:
`factor`, `factor_complete`, `factor_terms`, `factor_list` /
`factor_list_report`, `factor_content_and_primitive`, and
`factor_report` via `factor_polynomial` + `FactorFail`.

### Concerns

- **`FactorFail` is invented in this TU to recover a lost
  distinction** (`:66-67, 80-89`): `OutsideDomain` vs
  `Interrupted` was collapsed into `std::optional` by
  `ef::factorize`, so `factor_report_impl` re-derives it.
  `OutsideDomain` is then mapped to `InvalidArgument` while
  `Interrupted` maps to `ResourceLimit` (`:104-111`) — but
  `factor_polynomial`'s normalize failure includes its own
  `CanonBudget` exhaustion, so a budget cut can be reported as
  `InvalidArgument` ("outside_polynomial_domain"). **E-01,
  E-03.**
- **`factor()` silently returns the input on failure**
  (`:285-288`), including budget cuts. `factor_report` is the
  only place the cut is visible, and it re-runs the whole
  factorization (`:104`) — the pure and report faces share an
  implementation, but the report pays for it twice.
- **`factor_list_report` has a deliberate zero-polynomial
  refusal** (`:317-324`, D-06: empty list would read as 1) and a
  "abort with factored present" success path (`:311-314`) that
  publishes remaining forms as irreducible — the completeness
  question again, answered by comment. **T-20, E-01.**
- **`FactorListReport.failure` defaults to `NotSupported`**
  (`include/symmath/algebra/factor.hpp:60`): a default-constructed
  report is indistinguishable from a genuine "not implemented"
  refusal. **E-05.**
- **`min_exponent_of` / `strip_var_power` re-implement monomial
  content extraction** (`:130-175`) that `simplify_detail` and
  `trigonometric` also implement. **C-08.**

### Proposal — T-20 + E-01/E-05 (P1, M)

```cpp
// BEFORE — factor.cpp:66-89, 104-111
enum class FactorFail { None, OutsideDomain, Interrupted };
std::optional<Expression> factor_polynomial(..., FactorFail* fail = nullptr,
                                            const char** abort_reason = nullptr);
if (!result) {
  if (fail == FactorFail::OutsideDomain)
    return FrontierReport{expression, FailureKind::InvalidArgument, "outside_polynomial_domain"};
  return FrontierReport{expression, FailureKind::ResourceLimit,
                        abort_reason ? abort_reason : "scan_interrupted_by_budget"};
}
```

```cpp
// AFTER — one outcome value, one mapping table (E-02)
FactorOutcome factor_polynomial(const Expression& e, const Assumptions& a);  // §5 type
FailureKind failure_kind_of(FactorRefusal r);   // BudgetExhausted -> BudgetExhausted (E-01),
                                                // DomainLimit -> InvalidArgument,
                                                // NotApplicable -> NotSupported
// factor() uses outcome.complete; factor_report uses the same outcome, no second run.
FactorListReport::failure default -> FailureKind::None + empty entries is not
  a state; use a factory: FactorListReport::refused(kind, reason) / ::ok(entries).
```

**Short-term.** `FactorFail` and both out-params die; `factor`
and `factor_report` share one `FactorOutcome`. **Long-term.**
Budget cuts stop masquerading as domain errors; the E-01
`NotProven`/`BudgetExhausted` distinction becomes testable
(X-03 taxonomy mutants). **Alternatives.** Keep `FactorFail`
and document the normalize-budget ambiguity — rejected: it is
exactly the ambiguity E-01 exists to remove. **Risk.** Low–
medium: `factor_list`'s bit-identical delegation contract
(`:336`) must be preserved. **Priority / effort:** P1 / M.

---

## §8 — `src/algebra/groebner.cpp` (1,863 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-21 + T-22 + S-10 (E-01 status map).** Unchanged since
> the analysis: `git log 405ff59f..HEAD --
> src/algebra/groebner.cpp` is empty (last touch
> `00ff144b`, pre-analysis). Current: 1,863 LOC. `Coeff`
> still a tagged union keyed on `bool gf` (`:23-35`); `Poly`
> still bare `std::vector<Term>` with the order invariant by
> comment (`:185`); `Ctx` still mutable first-error/timeout
> state (`:187-207`); `is_groebner` still bare `bool`
> (`:1183`); `extract_level` still `bool` + `const char**`
> (`:1694`); `eliminate` still re-parses the rendered basis
> (`:1294-1296`); the `groebner_solve_system` status switch
> still falls `Ok/Unsupported/Cancelled/InternalError`
> through to `failure` unchanged (see `:1795-1825` in the
> current file, `Overflow` → `ResourceLimit`). No
> `FieldElement`/`OrderedPoly`/`GroebnerComputation`.

### What it does

A complete Buchberger implementation over QQ and GF(p): internal
`Coeff`/`Term`/`Poly` representation ordered by a monomial order,
`normal_form`, `s_polynomial`, `compute_basis` with product
criterion and reduced-basis pass, plus `groebner`,
`polynomial_reduce`, `is_groebner`, `ideal_contains`, `eliminate`,
`groebner_verify`, and `groebner_solve_system` (LEX basis +
back-substitution via `solve_one`/`polynomial_gcd`).

### Concerns

- **`Coeff` is a tagged union carrying its field in every value**
  (`:23-35`): `bool gf`, `long long prime`, `long long mod`,
  `Rational rat`. Every operation re-derives "which field am I
  in?" from `a.gf` (`coeff_add:59`, `coeff_mul:92`), and nothing
  checks that `a.prime == b.prime` or that `rat` is unused in GF
  mode. `coeff_inv` for GF assumes `a.mod != 0` with no check.
  **T-21.**
- **`Poly` is a bare `std::vector<Term>` with a documented
  invariant** ("ordenada decrescente pela ordem vigente",
  `:176-178`) that is maintained by hand in `add_poly`,
  `mul_term`, `monic_poly` and never checked on entry. The order
  is a parameter of `Ctx` (`:188`), so the same `Poly` value is
  valid under one order and meaningless under another.
  **T-22.**
- **`Ctx` is mutable state with first-error semantics.**
  `fail()` keeps only the first error (`:200-207`),
  `check_timeout()` consults a `steady_clock::start` taken at
  construction (`:193`), and `stats` accumulates across calls.
  `run_with_parsed` copies `result.stats` before and after
  `compute_basis` (`:975-978`). There is no RAII boundary:
  `eliminate` re-parses the rendered basis (`:1280-1295`) to
  filter eliminated variables, losing internal state.
  **S-10.**
- **`groebner_solve_system` maps statuses through a `switch`
  whose `Ok`/`Unsupported`/`Cancelled`/`InternalError` cases
  fall through to "return result" with `failure` still
  `None`-defaulted** (`:1801-1826`); `Overflow` is mapped to
  `ResourceLimit` with a comment admitting `FailureKind` has no
  overflow channel. The `default:` maps unknown statuses to
  `NotSupported` (`:1823-1825`). **E-01, E-02.**
- **`extract_level` returns `bool` with a `const char** refusal`
  side channel** (`:1694-1760`) and treats "dead branch" and
  "inconclusive" as the same success-with-no-solutions, which
  `groebner_solve_system` then converts to
  `NotSupported`/`"groebner_not_zero_dimensional"` (`:1846-1851`)
  even for genuinely empty systems. **E-03, T-05.**
- **Public `is_groebner` returns bare `bool`** (`:1185-1210`):
  invalid input, budget cut, and "not a basis" are one `false`.
  `ideal_contains` compares remainders with `expr_equal`
  against a fresh reduction of zero (`:1213-1219`) instead of
  checking emptiness directly. **T-06.**

### Proposal — T-21 + T-22 + S-10 (P1, L; E-01 for the status map)

```cpp
// BEFORE — groebner.cpp:23-35, 176-178
struct Coeff { bool gf = false; long long prime = 0; long long mod = 0; Rational rat{}; };
using Poly = std::vector<Term>;  // invariant: sorted decreasing by ctx.order — by comment only
```

```cpp
// AFTER — the field and the order are parameters of the value
template <class Field> struct FieldElement;   // QQ: Rational; GF(p): residue in [0,p), prime in Field
using QQElem = FieldElement<QqField>;  using GfElem = FieldElement<GfField>;  // T-21
template <class Elem, MonomialOrder Order> class OrderedPoly {
  // construction asserts descending order; front() is the leading term by construction
  // (T-22). coeff operations are FieldElement methods, not free functions keyed on bool gf.
};
// Ctx -> GroebnerComputation: RAII owner of start/timeout/limits/stats/first-error (S-10);
// eliminate() filters the internal OrderedPoly basis, never re-parses the rendering.
```

**Short-term.** `Coeff` operations become methods; `Poly` gains a
`check_order()` debug assert first, then becomes `OrderedPoly`.
**Long-term.** Mixed-field arithmetic is a compile error; the
leading term is a field of the value, not a convention about
`front()`. **Alternatives.** Add `assert(a.prime == b.prime)` —
rejected: that is the current `bool gf` discipline with asserts.
Keep `Poly` and document harder — rejected: the invariant is
load-bearing for `normal_form` (`:440`) and `s_polynomial`
(`:477`). **Risk.** High: this is the module's largest TU and
`compute_basis`'s termination argument depends on the order
invariant; migrate `add_poly`/`mul_term` first, behind the
existing `groebner_verify` oracle (X-07). **Priority / effort:**
P1 / L.

---

## §9 — `src/algebra/parity.cpp` (148 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> P-05 `ParityProof`.** Unchanged since the analysis:
> `git log 405ff59f..HEAD -- src/algebra/parity.cpp` is
> empty. Current: 148 LOC. `report.verified = true` still
> set after each `equivalent(...)` with no closing-identity
> record (`:117,122`); `parity_assumption` still trusts the
> bool (`:138`); `decompose_fraction` failures still collapse
> to the single reason `"parity_form_outside_rational_domain"`
> (`:102-111`). No `ParityProof`/`GateReport`. The
> `LLONG_MIN` guard (`:45`) remains correct as noted.

### What it does

`parity(f, variable)` proves even/odd by canonization:
`at_x = together(expand(f))`, `at_neg_x` from `substitute(f,
variable, negated(variable))`, `decompose_fraction` into num/den,
then cross-product identities via `equivalent` — even iff
`N_B·D_A ≡ N_A·D_B`, odd iff `N_B·D_A ≡ −(N_A·D_B)`.
`parity_assumption` converts a proven report into an `even`/`odd`
`Assumption` for abstract `Fn` subjects only.

### Concerns

- **Proof is a bare `bool`.** `report.verified = true` at
  `:117` and `:122` after `equivalent(...)` returns true, but
  the report does not record *which* identity closed, what
  budget `equivalent` used, or whether the other identity was
  also tried. `parity_assumption` trusts the bool
  (`:138`) — sound only because the function sets it
  conservatively. **T-06, P-01, P-05.**
- **`decompose_fraction` returns `nullopt` for five distinct
  shapes** (`:29, 45, 54, 58`) — null input, `LLONG_MIN`
  exponent, Add mixed with denominator, single-factor-with-
  denominator — all reported as the single reason
  `"parity_form_outside_rational_domain"` (`:109`). A caller
  cannot distinguish "not in domain" from "integer overflow".
  **E-02.**
- **`Neither` is reserved and unreachable by construction**
  (`:129-131` comment, `parity_name` at `:76-84`): the function
  only ever returns `Even`, `Odd`, or `Unknown`. The enum
  value exists for API completeness, but the implementation's
  contract is narrower than the type suggests. **T-06.**
- **The `LLONG_MIN` guard is correct and local** (`:45`) —
  `-LLONG_MIN` UB avoided by early `nullopt`. This is the
  pattern T-09 should generalize, not a defect.

### Proposal — P-05 `ParityProof` (new, P1, S)

```cpp
// BEFORE — parity.cpp:115-123
if (equivalent(cross_b_a, cross_a_b)) {
  report.kind = Parity::Even;
  report.verified = true;
  return report;
}
if (equivalent(cross_b_a, make_mul({number(-1), n_a, d_b}))) {
  report.kind = Parity::Odd;
  report.verified = true;
  return report;
}
```

```cpp
// AFTER — proof is a derived GateReport naming the closing identity
struct ParityProof { GateId gate;                 // CrossProductEven | CrossProductOdd
                     FailureKind kind = FailureKind::None; };
struct ParityReport { Parity kind; std::optional<ParityProof> proof; /* verified derived: proof.has_value() */
                      FailureKind failure; const char* reason; };
// parity_assumption requires proof.has_value() AND proof->gate matches kind.
```

**Short-term.** `verified` becomes a derived accessor; existing
callers see no change. **Long-term.** "Proven by which
identity?" is answerable from the result; `Neither` either
becomes constructible with a proof or is removed from the
published enum. **Alternatives.** Keep bool + add a `reason`
string — rejected: that is the current state and the reason is
already overloaded. **Risk.** Low. **Priority / effort:**
P1 / S.

---

## §10 — `src/algebra/polynomial.cpp` (1,380 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-19 + T-04 (C-08 in part).** Current: 1,372 LOC (was
> 1,380). `KFrac` still an unreduced `CanonPoly` fraction
> with `den` "never zero" by comment (`:179-182`); `PVoly`
> still `std::vector<KFrac>` (`:273`); `RationalSlice`
> still a third dense-rational representation (`:953`);
> `budget.limit + 1` / `kWorkBudget + 1` guards remain
> (`:356,1119`). No `RationalFunction`/`UnivariatePolynomial`.
> C-08 increment only: `sorted_variables` now delegates to
> the single owner `sorted_atom_keys` (`:141`, via
> `77c5feac`). File changed since the analysis: 1 commit
> (`77c5feac`).

### What it does

Polynomial inspection over `CanonPoly`: `collect`, `coefficient`,
`coefficient_list`, `monomial_list`, `terms_list`, `exponent`,
`degree` (`DegreeResult` tri-state), `polynomial_quotient` /
`polynomial_remainder` (`divide_full` over `Q(átomos)[v]`), and
`polynomial_gcd` with a parametric `KFrac`/`PVoly` Euclidean
algorithm over free-atom coefficients, plus dense rational
`resultant`, `discriminant`, and `square_free_decomposition`
with a scalar-closure check.

### Concerns

- **`KFrac` is an unreduced fraction over `CanonPoly` with no
  invariant.** `den` is "never zero" by comment (`:187-191`);
  `kf_add`/`kf_mul` do not reduce, and `kfrac_render`
  (`:383-403`) reduces only when `canon_poly_div` happens to
  succeed. `PVoly` (`:281`) is a `vector<KFrac>` indexed by
  exponent with trailing-zero trimming left to `pv_degree`
  scans. This is a second rational-function representation
  alongside `algebra_detail::RatFn` — the exact duplication
  T-19 should unify. **T-19, C-01.**
- **Three dense-rational representations coexist.**
  `KFrac`/`PVoly` (parametric gcd), `RationalSlice`
  (`:957-982`, ascending `vector<Rational>`), and
  `algebra_detail::RatFn` (`simplify_detail.hpp:96`). Each has
  its own `degree`, `monic`, `divrem`, and `render`. **C-01,
  T-04.**
- **Distinct-atom collection is re-implemented**
  (`sorted_variables` at `:141-150`), then `parametric_domain`
  (`:831-837`) merges two of its results with a second
  sort+unique. `shared_atom_key` (`:170-182`) and
  `param_main_key` (`:848-862`) both rescan `sorted_variables`
  per operand. **T-03, C-08.**
- **Guards are `budget.limit + 1` counters** (`pv_gcd:363`,
  `rat_gcd:1127`, `squarefree_classes:1317`) — a loop budget
  derived from a canon budget, with no record of which loop
  exhausted it. **S-09.**
- **Failure kinds are mixed by path.** `polynomial_gcd_report`
  maps `gcd_unit_not_published` to `NotSupported`
  (`:904-908`) while `gcd_no_shared_atom` maps to
  `InvalidArgument` (`:865-869`) and budget cuts to
  `ResourceLimit` (`:870-873`) — defensible individually, but
  `polynomial_resultant_report`/`polynomial_discriminant_report`
  (`:1185-1210`) collapse every pure-face `nullopt` to
  `NotSupported` with a `nullptr` reason, including degree
  and budget failures. **E-01, E-02, E-05.**
- **`degree`'s tri-state is the good pattern here**
  (`:724-738`): non-polynomial, zero, and degree are distinct
  fields. It is the template for the `*_report` fixes.

### Proposal — T-19 + T-04 (P1, M; C-08 for atom sets)

```cpp
// BEFORE — polynomial.cpp:187-191, 281
struct KFrac { CanonPoly num; CanonPoly den;   // never zero — by comment
};
using PVoly = std::vector<KFrac>;   // position == exponent of the main variable
// vs simplify_detail.hpp:96: struct RatFn { CanonPoly num; CanonPoly den; };
// vs polynomial.cpp:957: struct RationalSlice { std::vector<Rational> coeffs; AtomMap atoms; };
```

```cpp
// AFTER — one rational-function value, one dense-polynomial value
template <class Coeff> class UnivariatePolynomial {  // T-04 generalised: Coeff = Rational or CanonPoly-fraction
  // invariant: trimmed, degree() == last nonzero index, monic() is a view
};
using RationalFunction = RationalFunction<CanonPoly>;  // T-19: den != 0, reduced on demand
// KFrac -> RationalFunction<CanonPoly>; PVoly -> UnivariatePolynomial<RationalFunction<CanonPoly>>
// RationalSlice -> UnivariatePolynomial<Rational>. Atom sets via C-08 DistinctAtomSet.
```

**Short-term.** `KFrac` becomes a `RationalFunction` alias with
the `den != 0` invariant checked in the factory; `pv_*` keeps
its names. **Long-term.** Parametric gcd, `RatFn`, and
`RationalSlice` share one reduction/division implementation
instead of three. **Alternatives.** Keep three representations
and document the boundaries — rejected: they already drift
(e.g. `kf_den_is_one` vs `rf_den_is_one` vs
`poly_is_unit` in `rational_reduce.cpp:228`). **Risk.** Medium:
`divide_full`'s `pv_leading_is_rational` gate (`:427-433`)
depends on the unreduced `KFrac` shape; preserve it as a
predicate on the new type. **Priority / effort:** P1 / M.

---

## §11 — `src/algebra/rational.cpp` (619 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-19 + X-07 (E-01/E-02 report mapping).** Current: 683
> LOC (was 619). `frontier_of` still maps every
> `Tagged.reason` to `InvalidArgument` (`:523-525`);
> `Tagged` still carries only `const char* reason`
> (`simplify_detail.hpp:208`); `rational_equivalent` still
> returns `std::optional<GuardedExpression>`, publishing
> `lhs` (`:627-634`). C-08 increment only: `canon_keys` now
> delegates to `sorted_atom_keys` (`:117`, via `77c5feac`),
> and `CanonAtoms` lookups are `AtomId`-keyed (A.9/L-STRINGS
> in the same commit). No typed `RationalRefusal`.

### What it does

Rational-expression faces over `algebra_detail::RatFn`:
`together`, `cancel`, `apart` (simple-pole partial fractions via
`DenominatorShape`/`cover_up_residue`), `cancel_with_domain`,
`domain_restrictions`, `rational_equivalent`, each with a
`Tagged` internal and a `*_report` wrapper via `frontier_of`.

### Concerns

- **Every `*_report` collapses every refusal to
  `InvalidArgument`.** `frontier_of` (`:545-551`) maps any
  `Tagged::reason` to `InvalidArgument`, including
  `"poly_division_failed"` (`apart_tagged:508`) and
  `"rebuild_failed"` (`:516`) — which are budget/representation
  failures, not invalid input. `Tagged` itself
  (`simplify_detail.hpp:204-208`) carries only a `const char*`
  reason. **E-01, E-02.**
- **`canon_keys` duplicates `sorted_variables`** (`:116-126`
  vs `polynomial.cpp:141-150`), and `sole_symbol_id`
  (`:165-178`) scans `AtomMap` for the unique symbol — a
  third way of asking "what atoms are here?". **C-08, T-03.**
- **`DenominatorShape` is built by two different paths**
  (`linear_shape` structural, `rational_linear_shape` via
  `ef::factorize`, `:186-245`) with different failure modes,
  and `apart_tagged`'s `Tagged` reasons (`not_rationalizable`,
  `no_unique_symbol`, `pole_shape_unsupported`, …) are the
  only record of which path failed. **E-03, T-19.**
- **`rational_equivalent` returns `std::optional<GuardedExpression>`**
  (`:586-598`) and publishes `lhs` (not a canonical form) with
  denominator conditions added to the premises. The proof
  (`canon_rat_functions_equal`) is not recorded; a caller
  cannot tell whether equality was proven or the check was
  skipped. **T-06, P-01.**

### Proposal — T-19 + X-07 (P1, M; E-01/E-02 for the report mapping)

```cpp
// BEFORE — rational.cpp:545-551
FrontierReport frontier_of(const Tagged& tagged) {
  if (!tagged.reason) return FrontierReport{tagged.expr, FailureKind::None, nullptr};
  return FrontierReport{tagged.expr, FailureKind::InvalidArgument, tagged.reason};  // every reason
}
```

```cpp
// AFTER — Tagged carries a typed refusal; RatFn becomes RationalFunction (T-19, §10)
struct Tagged { Expression expr; RationalRefusal refusal = RationalRefusal::None; };
enum class RationalRefusal { None, NotRationalizable, NoUniqueSymbol, PoleShapeUnsupported,
                             PolyDivisionFailed, RebuildFailed, BudgetExhausted };
FailureKind failure_kind_of(RationalRefusal r);  // BudgetExhausted -> E-01 BudgetExhausted; others -> typed
// RationalFunction (T-19) gains den != 0 invariant; apart() records which
// DenominatorShape path (structural vs factorize) produced the shape in its result.
```

**Short-term.** `frontier_of` becomes a table lookup; `Tagged`
gains a `RationalRefusal` field beside `reason` (kept for
compatibility). **Long-term.** `apart`'s failure mode is a
value, not a string; the two `DenominatorShape` paths become
two strategies in one attempt record (S-03). **Alternatives.**
Keep `InvalidArgument` for all — rejected: it is the E-01
catch-all this module should not reproduce. **Risk.** Low:
`Tagged` is internal to this TU and `simplify_detail.hpp`.
**Priority / effort:** P1 / M. See also **X-07** (oracle
matrix) in the X-07 section below — `rational_equivalent`'s proof should be
asserted by a generated round-trip property, not by
inspection.

---

## §12 — `src/algebra/rational_reduce.cpp` (440 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> E-01 + S-09 (C-07 for the switches).** Unchanged since
> the analysis: `git log 405ff59f..HEAD --
> src/algebra/rational_reduce.cpp` is empty (last touch
> `00ff144b`, pre-analysis). Current: 440 LOC. Caps still
> `kMaxExponent = 64`, `kMaxLeaves = 64`, `kMaxBases = 8`
> (`:16-18`) and still reported as `InvalidArgument` /
> `"outside_polynomial_domain"` (e.g. `:283,290,318,334,357`);
> the `canon_rat_functions_equal` certificate still maps
> failure to `InvalidArgument` / `"rebuild_failed"`
> (`:410-414`). The two exhaustive switches remain
> (`:36,142`). No `BudgetExhausted`/`NotProven` kind exists
> to map to (`failure.hpp:38-43` has only four kinds).

### What it does

`rational_reduce` / `rational_reduce_report`: distributes sums
over products (`distribute_sums`), collects product factors
(`collect_product_factors`), combines terms by denominator
bases, renders a single num/den, and publishes only after a
cross-check with `canon_rat_functions_equal`
(`:395-400`).

### Concerns

- **Caps are declared as domain, then reported as
  `InvalidArgument`.** `kMaxExponent = 64`, `kMaxLeaves = 64`,
  `kMaxBases = 8` (`:28-33`) are wave-1 policy caps, but
  exceeding them yields `InvalidArgument` /
  `"outside_polynomial_domain"` (`:313-318, 356-361`) — the
  same kind as a genuinely non-polynomial input. A caller
  cannot retry with a larger cap because the failure says the
  input was invalid. **E-01, T-12.**
- **Two exhaustive family/subtype switches** (in
  `collect_product_factors` `:50-` and `distribute_sums`
  `:145-`) enumerate every family to find `Add`/`Mul`/`Pow`.
  **C-07.**
- **The certificate is good; its failure is mislabelled.**
  `canon_rat_functions_equal` failing maps to
  `InvalidArgument` / `"rebuild_failed"` (`:397-400`), the
  same as a render failure. The certificate is the proof;
  its failure should be `NotProven` (E-01), not invalid
  input. **T-06, E-01.**
- **`CanonBudget`s are per-call literals** (`kRegistryBudget`
  4096, `kReduceBudget` 16384, `kCertificateBudget` 65536,
  `:28-31`) with no shared ledger; `powers` is computed per
  base with a fresh `base_budget` each time. **S-09.**

### Proposal — E-01 + S-09 (P1, M; C-07 for the switches)

```cpp
// BEFORE — rational_reduce.cpp:313-318, 395-400
if (too_big || leaves.empty()) {
  report.failure = FailureKind::InvalidArgument;
  report.reason = "outside_polynomial_domain";   // a cap is not the domain
  return report;
}
if (!canon_rat_functions_equal(reduced, expression, Assumptions{}, certificate)) {
  report.failure = FailureKind::InvalidArgument;
  report.reason = "rebuild_failed";
  return report;
}
```

```cpp
// AFTER — caps are BudgetExhausted; the certificate is a gate
struct RationalReduceOutcome { std::optional<Expression> value; GateReport gates; };
GateId::Certificate;   // canon_rat_functions_equal result recorded, not inferred from failure
// kMax* become fields of ResourceBudget (T-12) passed in; exceeding them -> BudgetExhausted.
```

**Short-term.** Cap hits get `BudgetExhausted` (new E-01 kind);
certificate failure gets `NotProven`. **Long-term.** The
certificate becomes a gate that `X-07` property tests can
assert directly. **Alternatives.** Keep `InvalidArgument`
with distinct reason strings — rejected: E-02 rule (2)
forbids deriving kind from a string. **Risk.** Low: the
function is a leaf face. **Priority / effort:** P1 / M.

---

## §13 — `src/algebra/simplify.cpp` (1,044 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> S-03 + T-05 (C-03/T-09 increment).** Current: 1,263 LOC
> (was 1,044). `CandidateSearch.truncated` is still a bool
> (`:551-568`); `choose_searched` still returns
> `Expression()` on truncation (`:791-792`); and
> `simplify_report` still re-runs `build_candidates` after
> `simplify_recursive` (`:1243-1244`) — the second full
> search this proposal deletes. `contains_undetermined_zero_power`
> still exempts `positive(u)` only, not `nonzero(u)`
> (`:98-109`, DEC-09=A); `rational_form_candidate` still
> returns `number(0)` for a zero numerator (`:122,153`).
> No `SimplifyOutcome`/`CandidateTrace`. **Landed increment
> (not the proposal):** `match_flat` as a candidate via
> `flat_ac_candidate` in `src/internal/simplify_candidate.cpp:745,887,1027,1039`
> (`582d0483`/`b30b1897`); `simplify.cpp` itself last
> changed by `9063dd99` (exact folds).

### What it does

Guided simplification: `candidate_forms`/`best_candidate`
(generate real variants — canonical, expanded, factored,
rational — and pick by injected `ComplexityFunction` with
`structural_order` tie-break), `simplify_recursive`
(bottom-up, re-search while cost strictly decreases, max 4
passes, depth 32), `refine` under hypotheses, and
`simplify_report`/`full_simplify_report`.

### Concerns

- **`CandidateSearch.truncated` is a bool that the report
  re-derives by re-running the search.**
  `simplify_recursive` calls `best_candidate` (which calls
  `build_candidates`) up to 4 times per node; `choose_searched`
  returns `Expression()` when truncated (`:790-794`); then
  `simplify_report` runs `simplify_recursive` again, and if
  the result is null runs `build_candidates` a third time to
  check `search.truncated` (`:1010-1019`). The truncation
  fact exists in exactly one place and is thrown away twice.
  **T-05, S-02, E-03.**
- **Transformations are `RewriteFunctor` function pointers
  with `void* context`** (`:810-815, 851-865`), cached in
  `static const` vectors (`default_rewrite_functors_cached`,
  `:640-660`) that ignore `Assumptions` — the header comment
  at `:676-682` admits the preset "não vê assumptions" and
  adds a separate hypothesis-guarded candidate path.
  **S-03.**
- **`rational_form_candidate` implements the BUG-21
  zero-numerator convention** (`:148-151` comment, `:155-158`:
  zero numerator → `number(0)` regardless of denominator),
  while `arith_fold.cpp:589` and `fold_pow` implement
  pointwise guards. The policy is per-function, not a
  parameter. **C-03.**
- **`contains_undetermined_zero_power` is a `u^0` screen that
  exempts `positive(u)` but not `nonzero(u)`** (`:104-122`)
  — a documented asymmetry (DEC-09=A). It is correct and
  local, but it is the fourth zero-power predicate in the
  module alongside `arith_fold.cpp:647`, `expand.cpp:343`,
  and `structural.cpp:624`. **T-09.**
- **`simplify` returns bare `Expression`** for all faces, so
  "which candidate won, under what assumptions, and was the
  search truncated?" is unanswerable from the result.
  `candidate_forms` returns the ordered list but the
  truncation signal is "observable pelo tamanho da lista"
  (`:871-878`). **T-05, T-10.**

### Proposal — S-03 + T-05 (P1, L; C-03/T-09 as the zero-policy increment)

```cpp
// BEFORE — simplify.cpp:790-794, 1010-1019
Expression choose_searched(const CandidateSearch& search, const ComplexityFunction& cost) {
  if (search.truncated || search.forms.empty()) return Expression();
  return choose_best(search.origin, cost, search.forms);
}
FrontierReport simplify_report(...) {
  const Expression simplified = simplify_recursive(...);
  if (!simplified.is_null()) return FrontierReport{simplified, FailureKind::None, nullptr};
  const CandidateSearch search = build_candidates(...);   // second full search
  if (search.truncated) return FrontierReport{expression, FailureKind::ResourceLimit, "candidate_search_truncated"};
  ...
}
```

```cpp
// AFTER — one search, one outcome value
struct SimplifyOutcome { std::optional<Expression> value; CandidateTrace trace;
                         bool complete = true; /* !complete => BudgetExhausted (E-01) */ };
SimplifyOutcome simplify_search(const Expression& e, const Assumptions& a, const SimplifyOptions& o);
// simplify() -> value_or(input); simplify_report() -> one call; candidate_forms() -> trace.forms.
// CandidateTrace records: which transforms ran, which candidate won, which gates (guards_covered,
//   zero-power screen) blocked cancellation — S-03 strategy record.
```

**Short-term.** `SimplifyOutcome` is additive; `simplify`
keeps its signature via `value_or`. The second search in
`simplify_report` is deleted. **Long-term.** "Why did
simplify not cancel?" is answerable from `trace` instead of
by reading `guards_covered`/`contains_undetermined_zero_power`
in the source. **Alternatives.** Keep `bool truncated` in
`CandidateSearch` and pass it through — rejected: that is
the current state with the re-run still present. **Risk.**
Medium: `simplify_recursive`'s termination argument
(cost-decreasing + pass cap) must be preserved; the
`is_closed_constant` exception in `apply_choice` (`:700-716`)
must stay. **Priority / effort:** P1 / L.

---

## §14 — `src/algebra/simplify_detail.cpp` (628 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-19 + C-08 (E-02 for `Tagged`).** Current: 628 LOC
> (unchanged). `rf_from_expr` still an exhaustive switch
> (`:292`); `collect_atoms` still returns `std::nullopt`
> for an atom-free input (`:176-181`); `rf_reduce` still
> returns `reduced` silently when a stage is out of domain
> (`:513-545`); `Tagged` still stringly-typed
> (`simplify_detail.hpp:208`). C-08 increment only:
> `atom_keys_of` now delegates to `sorted_atom_keys`
> (`:268`, via `77c5feac`). No `RationalFunction` type.

### What it does

Private shared layer for `polynomial`/`rational`/`simplify`:
`collect_atoms`, `render_poly`, `RatFn` arithmetic
(`rf_from_expr`, `rf_add`/`rf_mul`/`rf_pow`, `rf_reduce`,
`poly_gcd`), `collect_denominators`, `as_linear`/`linear_root`,
and the `Tagged` refusal type.

### Concerns

- **`rf_from_expr` is an exhaustive switch** (`:300-405`) whose
  `Numeric`/`Atomic`/`Functional`/`Evaluation`/`Structural`/
  `Calculus`/`LinearAlgebra`/`Logic`/`Quantum` arms all fall
  through to `std::nullopt`. Only `Add`/`Mul`/`Pow` (negative
  integer exponent) are live. **C-07.**
- **`rf_reduce` has three reduction stages** (monomial common
  factor, constant gcd, univariate gcd) that return `reduced`
  silently when a stage is out of domain (`:505-545`); the
  caller cannot tell whether reduction ran or was skipped.
  `rf_to_expr` similarly returns `number(0)` for a zero
  numerator (`:551-557`) without recording that the
  rational-function convention was used. **C-03, T-19.**
- **`atom_keys_of` / `shared_atoms`** (`:260-281`) are the
  fourth and fifth distinct-atom helpers in the module.
  **C-08.**
- **`Tagged` is the module's best refusal shape and still
  stringly-typed** (`simplify_detail.hpp:204-208`):
  `const char* reason = nullptr` with a comment explaining the
  dual pure/report contract. It should become the
  `RationalRefusal` type from §11, not stay a string.
  **E-02.**
- **`collect_atoms` returns `nullopt` when the atom map is
  empty** (`:175-183`) — a legitimate atom-free input (pure
  constant) is reported as failure, forcing every caller to
  special-case it (`polynomial.cpp:56-62`, `rational.cpp:62-72`).
  This is a boundary signature forcing callers to invent a
  workaround. **T-19, E-03.**

### Proposal — T-19 + C-08 (P1, M; E-02 for `Tagged`)

```cpp
// BEFORE — simplify_detail.cpp:260-281, 175-183
std::vector<AtomId> atom_keys_of(const CanonPoly& poly) { /* sort + unique, 4th copy */ }
std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget) {
  AtomMap atoms; walk_atoms(expr, atoms, budget);
  if (atoms.empty()) return std::nullopt;   // atom-free is not failure
  return atoms;
}
```

```cpp
// AFTER — one atom-set type, one empty-means-empty contract
DistinctAtomSet atoms_of(const CanonPoly& poly);   // C-08: sorted, unique, built once
AtomMap collect_atoms(const Expression& expr, BudgetLedger& b);  // empty map is a valid result
struct RationalFunction { CanonPoly num, den; /* den != 0 invariant, T-19 */
  bool reduced() const;  // rf_reduce records which stages ran in a ReductionReport
};
```

**Short-term.** `collect_atoms` returns an empty map for
constants; the two special cases in `polynomial.cpp`/`rational.cpp`
die. **Long-term.** `RatFn` becomes `RationalFunction` with
reduction as a recorded gate. **Alternatives.** Keep
`nullopt`-on-empty and document — rejected: two callers
already pay for it. **Risk.** Medium: `rf_*` functions are
used by `rational.cpp`, `structural.cpp` (`split_fraction`),
and `simplify.cpp` (`rational_form_candidate` uses
`canon_rational_form` directly). **Priority / effort:**
P1 / M.

---

## §15 — `src/algebra/simplify_detail.hpp` (213 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-19 (header half of §14).** Unchanged since the analysis:
> `git log 405ff59f..HEAD -- src/algebra/simplify_detail.hpp`
> is empty (last touch `8825d31d`, pre-analysis). Current:
> 213 LOC. `RatFn` still a bare `num`/`den` struct (`:93-96`);
> `degree_in`/`poly_degree_in` still return `-1` for absent
> (`:56,78`); `Tagged` still `const char* reason`
> (`:208`). No `RationalFunction` class or `RationalRefusal`.

### What it does

Private header shared by `polynomial`/`rational`/`simplify`:
`AtomMap` (alias of `CanonAtoms`), atom/poly predicates,
`RatFn` declarations, `LinearForm`, `collect_denominators`,
and `Tagged`.

### Concerns

- **`RatFn` is a bare struct with no invariant** (`:96-100`):
  `CanonPoly num; CanonPoly den;` — nothing prevents
  `den == 0`, and `rf_reciprocal` guards against zero
  numerator only by comment (`:119-121`). **T-19.**
- **`degree_in` returns `-1` for absent and `poly_degree_in`
  returns `-1` for absent** (`:54-58, 78-82`) — the same
  sentinel overloaded for "absent" and "no such atom", and
  callers must remember that `-1` is not a degree. This is
  the sentinel class T-04/T-12 should remove via
  `std::optional<long long>`. **T-04.**
- **`Tagged` is the module's dual-channel contract in one
  struct** (`:204-208`), but its `reason` is a raw
  `const char*` and its comment defines the contract in prose.
  **E-02.**
- **The header's render-order convention** (degree
  descending, atom key descending, `:6-8`) is stated once and
  honoured by `render_poly` via `CanonRenderOrder::DegreeDesc`
  — but `ef::rebuild` (`expand_factor_detail.cpp:735`) and
  `rational_reduce`'s render (`:383-384`) independently use
  `DegreeDesc`, while `complex.cpp`'s `canonical_c` and
  `polynomial.cpp`'s `render_rational_poly` have their own
  orders. **C-01.**

### Proposal — T-19 (P1, S; the header half of §14)

```cpp
// BEFORE — simplify_detail.hpp:96-100, 54-58, 204-208
struct RatFn { CanonPoly num; CanonPoly den; };
long long degree_in(const MonoKey& mono, AtomId atom);   // -1 when absent
struct Tagged { Expression expr; const char* reason = nullptr; };
```

```cpp
// AFTER — invariants and optionals, same names where possible
class RationalFunction { /* num/den, den != 0, T-19 */ };
std::optional<long long> degree_in(const MonoKey& mono, AtomId atom);  // absent is a value
struct Tagged { Expression expr; RationalRefusal refusal = RationalRefusal::None; };
```

**Short-term.** Header-only; `degree_in` call sites get a
`value_or(-1)` at the boundary or adopt `optional` directly.
**Long-term.** The `-1` sentinel class dies in this TU.
**Alternatives.** Keep sentinels with a comment — rejected:
the header already documents the convention; the type is
where it belongs. **Risk.** Low–medium: `degree_in` is
called from `poly_eval_at`, `as_linear` paths, and
`polynomial.cpp`. **Priority / effort:** P1 / S.

---

## §16 — `src/algebra/structural.cpp` (1,013 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-09 + E-03 (C-07 for the switch).** Current: 1,120 LOC
> (was 1,013). `n_evaluate` still returns `Expression()` for
> every failure mode (`:1102-1111`); `eval_numeric_node`
> still an exhaustive switch (`:992`); `fold_rat_int_pow`
> still returns `nullopt` for `0^0` (`:710-711`).
> `replace_deep` still has no budget/depth bound (`:102`).
> No `EvaluationOutcome`/`PowerClass`. **Landed increment
> (behaviour only):** `77c5feac` added the SHC-108/111
> `0^(r>0)` rational fold in `fold_pow` (`:756-775`), so
> `n_evaluate` no longer falls through to `double` for
> literal-zero bases — but the `0^0`/`0^-n` decisions are
> still spread across `fold_rat_int_pow`, `fold_pow` and
> `fold_linear`.

### What it does

Structural operations: `part`/`first`/`last`/`part_path`
(1-based indices), deep `substitute`/`replace_deep`
(binder-aware, capture-avoiding, `Hold`/`Inactive`/`RootOf`
inert), `numerator`/`denominator` via `rf_from_expr` +
`rf_reduce`, `GuardedExpression` substitution with condition
transport, and `n_evaluate` (bottom-up numeric evaluation
with exact-rational then `double` fallback, `approximate()`
nodes only).

### Concerns

- **`n_evaluate` has three absence shapes.** A child that
  fails to evaluate returns `std::nullopt` from
  `eval_children` (`:798-811`), a non-finite result returns
  `Expression()` from `fold_linear`/`fold_pow`
  (`:623-626, 677-678`), and a non-numeric child returns
  `std::nullopt` from `fold_linear` (`:602-612`). The public
  `n_evaluate` returns `Expression()` for all of them
  (`:1005-1011`) — division by zero, domain error, and
  "not numeric" are one null. **E-03, E-04.**
- **The `0^0` policy is re-implemented a fifth time.**
  `fold_rat_int_pow` returns `nullopt` for `0^0`
  (`:624`), `fold_pow` returns `nullopt` for `0.0^0.0`
  (`:672`), and `fold_pow`'s zero-exponent block
  (`:658-680`) re-derives zero-ness for rational,
  approximate, and complex bases. **T-09.**
- **`eval_numeric_node` is an exhaustive switch** (`:931-`)
  whose live arms are `Complex`, `Rational`, `Approximate`,
  `Add`, `Mul`, `Pow`, `Fn`. **C-07.**
- **`split_fraction` special-cases atom-free inputs**
  (`:320-335`), the same workaround `polynomial.cpp` and
  `rational.cpp` make for `collect_atoms`'s empty-map
  failure. **T-19, §14.**
- **`replace_deep` is the module's most careful binder
  handling** (Lambda parameter filtering, capture-avoiding
  renaming via `IdentifierGenerator`, calculus-binder
  free-slot handling). It has no budget or depth bound:
  recursion is unbounded, unlike `complex.cpp`'s `WalkCtx`
  and `groebner.cpp`'s parse depth. **S-09, T-12.**

### Proposal — T-09 + E-03 (P1, M; C-07 for the switch)

```cpp
// BEFORE — structural.cpp:602-612, 623-626, 677-678
std::optional<Expression> fold_linear(...) { ... if (!linear_step(...)) return std::nullopt; ... }
std::optional<Expression> fold_rat_int_pow(...) { if (expo.is_zero()) return base.is_zero() ? std::nullopt : ...; }
// non-finite -> Expression() (absence), domain error -> Expression() (absence), not-numeric -> nullopt
```

```cpp
// AFTER — one evaluation outcome; PowerClass decides 0^0 once
struct EvaluationOutcome { std::optional<Expression> value; EvalRefusal refusal = EvalRefusal::None; };
enum class EvalRefusal { None, DomainError, NonFinite, NotNumeric, BudgetExhausted };
PowerClass classify_power(base, exponent) -> ZeroBaseZeroExponent => refuse (DEC-09), total
// fold_pow uses classify_power; the three zero-ness re-derivations collapse into it.
```

**Short-term.** `n_evaluate` gains an internal outcome type;
its public signature is unchanged. **Long-term.** `0^k`
handling is one decision (T-09) instead of five; refusal
kind is queryable. **Alternatives.** Keep `nullopt` vs
`Expression()` as the distinction — rejected: the current
code already uses both for the same cases. **Risk.** Medium:
`n_evaluate` is used by the REPL and solver; the
`has_free_symbol` identity short-circuit (`:1008`) must be
preserved. **Priority / effort:** P1 / M.

---

## §17 — `src/algebra/trigonometric.cpp` (1,194 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN —
> T-23 + C-07.** Current: 1,913 LOC (was 1,194). `EulerShape`
> still a loose struct (`:638`), `parse_euler` (`:756`) still
> fills it and `to_trig_tree` still assembles twice
> (`:997-998`); `addition_formula`'s `default:` still falls
> through to `quotient_formula` (`:165`) with `Tan`/`Tanh`
> in the fall-through list; `rebuild_with` still recomputes
> `Node::depth` by hand with a `uint16_t` cast and no
> overflow check (`:28-40`); `monomial_content` still
> re-implements monomial content (`:1062`); five tree
> traversals still duplicate the `Evaluation`/`Hold` guard
> switches (`:194,374,582,951,1694` in the current file).
> No `EulerForm` factory. **Landed increments (behaviour,
> not the refactor):** `77c5feac` added single-exp Euler
> recognition (`single_exp_to_trig`, `:899`) and
> `function_expand` gamma expansion for positive integers
> and half-integers (`:1742-1864`); the SHC-108/111 folds
> are pinned in `tests/algebra_trig_structural_test.cpp:1109-1207`.

### What it does

Real trig/hyperbolic transformations: `trig_expand` (addition
formulas via `fn_catalog::kTrigExpansionMates`),
`trig_reduce` (even-power double-angle reduction +
`recombine_sums` via `canon_polynomial`), `trig_to_exp` /
`exp_to_trig` (Euler definitions and conservative inverse
recognition via `EulerShape`), `trig_factor` (ring
factorization over trig atoms via `ef::factorize`), and
guarded `power_expand` under `Assumptions`.

### Concerns

- **`addition_formula`'s `default:` falls through to
  `quotient_formula`** (`:89-148`): `Tan`/`Tanh` are handled
  by the default branch, and every other `FnKind` also hits
  the default and gets a quotient formula it should not.
  The only guard is `fn_in_family` in `addition_rule`
  (`:158-170`). A future family member added to the catalog
  would silently receive a quotient formula. **C-07, T-08.**
- **`to_trig_tree` calls `assemble_trig` twice**
  (`:826-827`): `if (shape && assemble_trig(*shape)) return
  *assemble_trig(*shape);` — the second call re-runs the
  consistency check and rebuilds the expression. Pure, so
  only a performance smell, but it shows `EulerShape` is not
  a validated value: `parse_euler` fills a loose struct
  (`:562-600`) and `assemble_trig` re-validates it
  (`:762-780`). **T-23.**
- **`rebuild_with` recomputes `Node::depth` by hand**
  (`:28-40`): `copy.depth = 1; … child.node()->depth + 1`
  with a `uint16_t` cast and no overflow check. This is the
  F-13 precedent that S-04 generalizes; a deep tree can
  wrap the depth silently. **S-04, T-12.**
- **Four tree traversals** (`expand_tree`, `reduce_tree`,
  `to_exp_tree`, `to_trig_tree`, `power_tree`) each
  duplicate the `Evaluation`/`Hold` guard switch
  (`:193, 352, 551, 777, 1116`). **C-07.**
- **`monomial_content` / `strip_monomial`**
  (`:880-930`) re-implement the monomial-content extraction
  that `simplify_detail` (`:517`) and `factor.cpp`
  (`strip_var_power`) implement. **C-08.**
- **`trig_factor_labeled`'s budget cut maps to
  `ResourceLimit` with a `nullptr`-free but stringly reason**
  (`:959-975`); `has_trig_surface` failure maps to
  `InvalidArgument` (`:966-970`) — same E-01 ambiguity as
  §7. **T-20, E-01.**

### Proposal — T-23 + C-07 (P1, M)

```cpp
// BEFORE — trigonometric.cpp:826-827, 762-780
const auto shape = parse_euler(expr);
if (shape && assemble_trig(*shape)) return *assemble_trig(*shape);   // assembled twice
// EulerShape: loose struct { coefficient, inverted_i, circular, alternating, angle, scale }
```

```cpp
// AFTER — parse once, validate at construction
class EulerForm {  // T-23
  Rational coefficient; bool inverted_i, circular, alternating; Expression angle; Rational scale;
  static std::optional<EulerForm> parse(const Expression& node);  // checks coefficient == 1/2,
     // inverted_i == (circular && alternating) inside the factory
  Expression to_trig() const;   // no re-validation
};
// addition_formula: explicit case FnKind::Tan / FnKind::Tanh -> quotient_formula;
// default: return std::nullopt. Family membership stays in fn_catalog (T-08 pattern).
```

**Short-term.** `EulerShape` becomes `EulerForm` with a
factory; the double assembly dies. **Long-term.** An
`EulerForm` is proof-carrying: `to_trig` cannot be called on
an unvalidated shape. **Alternatives.** Keep struct + keep
double call — rejected: it is exactly the "validate by
re-running" pattern P-01 forbids. **Risk.** Low: the
`EulerShape` logic is local to this file. **Priority /
effort:** P1 / M.

---

## Cross-cutting test proposal — X-07 (P1, M)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN.**
> No generated, seeded-PRNG property matrix for `src/algebra`
> exists beside `tests/harness.hpp` (grep for `mt19937` /
> seeded property generators in `tests/*algebra*` is empty).
> The eight rows are covered only by *example* tests:
> `expand(factor(x))` round-trips
> (`tests/algebra_expand_factor_test.cpp:34,467`),
> `groebner_verify` checks (`tests/algebra_groebner_test.cpp:244-255`),
> `exp_to_trig(trig_to_exp(e))` round-trips
> (`tests/algebra_trig_identities_test.cpp:263-264,605-609`)
> and `square_free_decomposition` examples
> (`tests/algebra_expand_factor_test.cpp:693-728`). No
> property asserts `Factorization::complete` (that type does
> not exist, §5), `parity` cross-product proof on generated
> rationals, or `CanonPoly` add/mul commutativity over
> random sparse polys. The matrix as specified is
> unimplemented; the example coverage is a partial
> substitute only.

**Algebra property/oracle matrix** (new, registered here and
in the tracker). Generated, dependency-free, seeded PRNG
with shrink-by-retry, beside `tests/harness.hpp`:

| Property | Oracle / invariant | Catches |
|---|---|---|
| `expand(factor(p))` ≡ `p` (canonical) | `canon_rat_functions_equal` | T-20 completeness, §5 |
| `factor` never returns a partial factorization as complete | `Factorization::complete` + X-03 taxonomy mutant | E-01 |
| `rational_reduce` certificate | `canon_rat_functions_equal(reduced, input)` | §12 |
| `groebner_verify(generators, groebner(generators)) == Valid` | round-trip through `compute_basis` | T-21/T-22, §8 |
| `parity(f) == Even ⇒ f(-x) ≡ f(x)` (cross-product) | `equivalent` on generated rational `f` | P-05, §9 |
| `exp_to_trig(trig_to_exp(e))` ≡ `e` for `e` in the generated image | structural equality | T-23, §17 |
| `square_free_decomposition` recomposes: `content · ∏ Cⱼ^mⱼ == f` | exact quotient check | §10 |
| `CanonPoly` `add`/`mul` commutative/associative, `gcd` divides both | random sparse polys over Q | C-01, X-01 |

**Short-term.** One test TU per property family, reusing
existing `tests/algebra_*_test.cpp` harness conventions.
**Long-term.** The defect classes found in this analysis
(budget-as-domain, partial-as-complete, proof-as-bool)
become killable by construction. **Alternatives.** Example
tests only — rejected: every fix in this module's history
had a concrete counterexample that a property would have
found first. **Risk.** Low. **Priority / effort:** P1 / M.

## No-proposal record

No file in this module is a no-proposal file. The two
strongest "already correct" patterns — `complex.cpp`'s
`WalkCtx.truncated` handling and `structural.cpp`'s
binder-aware `replace_deep` — are cited above as templates
for S-09 and S-04 respectively, not as proposals of their
own; their surrounding boundaries still carry the concerns
documented in §§3 and 16.

## Verification

- `find src/algebra -type f | sort` → 17 files; all 17 read
  completely (chunked reads for files >200 lines).
- `docs/architecture/trackers/src-algebra.md` has 17 rows,
  all `- [x]`, verified by count against the `find` output.
- New IDs are allocated only from T-18/T-19/T-20/T-21/T-22/
  T-23, C-07/C-08, S-09/S-10, P-05, X-07, because
  T-13…T-17, C-05/C-06, P-04, S-06…S-08 and X-06 were
  already allocated with different meanings by other module
  analyses. No other file was edited.

### Revalidação — verificação (28/dez/2026, HEAD `bb67dd42`)

- Revalidation was performed by reading the current code
  (`src/algebra/*`, `src/internal/poly_canon.*`,
  `src/internal/power_rules.cpp`, `include/symmath/core/failure.hpp`,
  `include/symmath/algebra/{complex,factor,trigonometric}.hpp`)
  and `git log --oneline 405ff59f..HEAD -- <file>` / per-file
  `git log -3 -- <file>`; no build was run. Absence claims
  (e.g. no `PowerMergePolicy`, `RationalFunction`,
  `Factorization`, `FieldElement`, `OrderedPoly`,
  `GroebnerComputation`, `ParityProof`, `ExpansionReport`,
  `SimplifyOutcome`, `EulerForm`, `AlgebraHead`,
  `BudgetLedger`, `PowerClass`) are grep results over
  `src/` + `include/`, not spot checks.
- Still-open evidence is cited at current `file:line` in
  each § revalidation block; landed increments are cited
  with commit (`77c5feac`, `9063dd99`, `582d0483`,
  `b30b1897`, and pre-analysis `e8d45e75` for D-06).
  Seven files are untouched since the analysis commit
  (`arith_fold.hpp`, `expand_factor_detail.hpp`,
  `factor.cpp`, `groebner.cpp`, `rational_reduce.cpp`,
  `simplify_detail.hpp`, plus `parity.cpp` with no
  post-analysis commit).
- Only this file was edited in the revalidation; no source
  or test code, no `docs/PENDENCIAS.md`, and no other module
  document was touched, and nothing was committed or pushed.


