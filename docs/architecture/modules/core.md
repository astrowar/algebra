# Module: `src/core/` - Per-file architectural analysis (31 files, 10,573 LOC at HEAD `bb67dd42`)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`, branch `v2`, version `0.5.0` in `CMakeLists.txt`).**
> This note and the `**Revalidação 28/dez/2026 ...**` marker inserted at the top of every
> per-file section below are append-only status updates; the original 27/dez/2026 analysis
> (baseline `0587f932` / `0b1b0750`, 7,194 LOC) is preserved verbatim underneath. Method:
> the document was re-read completely; for each section the current file was read/grepped
> and `git log --oneline 0587f932..HEAD -- <file>` was checked. No source/test code was
> changed, no build was run, and no commit was made. Every marker is one of
> **IMPLEMENTED**, **PARTIALLY IMPLEMENTED — STILL OPEN**, **STILL OPEN**, or
> **NO-PROPOSAL CONFIRMED**, with current `file:line` evidence and, where a landing is
> claimed, its commit.
>
> **Inventory refresh (current tree, `find src/core -type f | sort`, `wc -l`).** Still 31
> files (no file added/removed), now **10,573 LOC** (baseline `0b1b0750`: 7,194; +3,379).
> Only 10 files changed since the baseline (`git diff --stat 0587f932..HEAD -- src/core/`);
> the other 21 are byte-for-byte untouched, so their markers below cite the original
> `file:line` evidence, re-verified in place. Current LOC per file:
>
> | File | LOC | File | LOC |
> |---|---|---|---|
> | `assumptions.cpp` | 3,424 (+3,081) | `numeric_core.cpp` | 393 |
> | `attributes.cpp` | 54 | `numeric_value.cpp` | 17 |
> | `complexity.cpp` | 172 | `proof_origin.cpp` | 20 |
> | `constants.cpp` | 11 | `rational_value.cpp` | 132 (+35) |
> | `equivalence.cpp` | 907 (+25) | `serialization.cpp` | 523 (+45 vs `0b1b0750`) |
> | `expression.cpp` | 1,235 (+77) | `symbol.cpp` | 14 |
> | `failure.cpp` | 22 | `trap.cpp` | 42 |
> | `failure_matrix.cpp` | 75 | `node/node_descriptor.cpp` | 95 |
> | `format.cpp` | 930 (−8) | `node/node_identity.cpp` | 205 |
> | `free_symbols.cpp` | 14 | `node/node_properties.cpp` | 186 |
> | `gaussian_value.cpp` | 98 (+10) | `node_invariants.cpp` | 196 |
> | `head.cpp` | 157 | `nodes.cpp` | 489 (+120) |
> | `identifier.cpp` | 64 | `interval.cpp` | 153 |
> | `identifier_generator.cpp` | 35 | `integer.cpp` | 783 |
> | `identifier.hpp` | 0 | `index.cpp` | 23 |
> | `machine_precision.cpp` | 104 | — | — |
>
> The `assumptions.cpp` growth (+3,081, interval-of / SOS helpers, e.g. `interval_of`
> at `assumptions.cpp:411`) does **not** touch the `has_*`/`greater`/`less`/`equal`
> surface T-13 targets (`assumptions.cpp:72-110, 3180-3205`); the `nodes.cpp` growth is
> `validate_formula`/`cond_implies` (`nodes.cpp:294-413`, `1478795b`), not T-16.
>
> **Revalidation counts (23 proposal blocks; 21 unique IDs — T-15, S-07 and X-06 appear
> twice, E-02 three times; 8 No-proposal sections).** **Fully IMPLEMENTED: 0.**
> **PARTIALLY IMPLEMENTED — STILL OPEN: 6** blocks (§10 X-01, §17 T-17, §20/§22 X-06,
> §28 T-08+S-04, §31 C-06). **STILL OPEN with no material change: 17** blocks
> (§1, §2, §3, §5, §6, §7, §8, §11, §13, §14, §16, §18, §19, §21, §23, §24, §30).
> **Fully SUPERSEDED/OBSOLETE: 0** proposals (several sub-concerns closed, listed per
> section). **NO-PROPOSAL CONFIRMED: 8/8** (§4, §9, §12, §15, §25, §26, §27, §29).
> Adjacent landings outside `src/core` that close nothing in this document:
> PolyCanon/`CanonAtoms` `AtomId` keying (`src/internal/poly_canon.hpp:84, 121-130`,
> `AtomId` at `src/internal/atom_intern.hpp:50`), `make_pow` `Pow(Pow)` fold
> (`src/core/expression.cpp:930-989`, `9063dd99`), `sqrt(x²) -> Abs` in
> `src/algebra/arith_fold.cpp:608`, `exact_sqrt` face in `src/core/rational_value.cpp:68-102`
> (`6ebb9f7e`), serialize `text::escape_name` escaping (`serialization.cpp:87, 109`),
> DEC-02 typed `constant("I")` handling (`src/algebra/trigonometric.cpp:633`), and
> Q-05 `FnKind` bound updates (`expression.cpp:195, 201`, now `ArcCosh` — the bound is
> still in two places). The full still-open list with `file:line` evidence is appended
> after the original Summary.

**Scope and method.** Documentation only. No production or test code was modified, formatted,
committed, or reverted. Inventory: `find src/core -type f | sort` = 31 files (listed in
`docs/architecture/trackers/src-core.md`). Every file below was read completely, in chunks for
files over 200 lines; `rg`/`grep` scans were supplements only. `src/core/complexity.cpp` was
analyzed first, as instructed; its header `include/symmath/core/complexity.hpp` (55 LOC) was
read for context only and its section belongs to the `include/symmath` module owner, so no
header section is written here. `src/core/interval.cpp` and `src/core/serialization.cpp` were
already modified in the working tree before this analysis (`git status --short` at start:
30 tracked files modified + untracked entries, all pre-existing); they are analyzed as found,
not as committed HEAD.

**How to read a section.** "What it does" is from the actual code. "Concerns" cites
`file:line` evidence. Each section ends with either a concrete proposal (Before snippet,
After sketch, short-term impact, long-term impact, alternatives considered, risk, priority,
effort) or an explicit **No proposal** with code-grounded justification. Existing proposal
IDs are reused from `docs/architecture/TYPES_AND_STATES.md` (T-/S-/C-/P-),
`docs/architecture/ERROR_TAXONOMY.md` (E-), and `docs/architecture/TEST_STRATEGY.md` (X-).
New IDs are registered in the table below and in the tracker fragment; they are the only
new IDs introduced by this module doc.

**New proposal registry (this module only).**

| ID | Title | Primary file | Priority | Effort |
|---|---|---|---|---|
| T-13 | `AssumptionVerdict` (witness + inference rule, not `bool`) | assumptions.cpp | P1 | M |
| T-14 | `CostVerdict` + `FootprintReport` (replace `-1`/`0` sentinels, real leaves, iterative walk) | complexity.cpp | P1 | M |
| T-15 | Fallible payload accessors (`try_*_ref`) instead of aborting `*_ref()` | expression.cpp, nodes.cpp | P1 | M |
| T-16 | Typed scalar payloads instead of `Rational`/int/`bool` encodings | nodes.cpp | P1 | M |
| T-17 | `IntervalResult` carrying `IntervalRefusal` instead of bare `nullopt` | interval.cpp | P1 | M |
| C-05 | Single payload-dispatch table for `NodeIdentity` family switches | node_identity.cpp | P1 | L |
| C-06 | Total presentation tables: no empty-case fallthrough in formatters | format.cpp | P1 | S |
| P-04 | `EquivalenceVerdict` (proven-equal vs unproven-with-stage, not `bool`) | equivalence.cpp | P1 | M |
| S-06 | Checked `IdentifierGenerator` counter (`advance()` cannot wrap) | identifier_generator.cpp | P2 | S |
| S-07 | Explicit mutable-global / single-thread contract (globals and scratch) | machine_precision.cpp, integer.cpp | P2 | M |
| S-08 | Delete dead shadow header `src/core/identifier.hpp` (0 bytes) | identifier.hpp | P2 | S |
| X-06 | `NodeIdentity` conformance property test (invariants + properties + descriptors + format + serialization agree) | node/node_descriptor.cpp | P1 | M |

**Cross-cutting finding (evidence, not a substitute for per-file sections).** Almost every
file repeats the same exhaustive `switch (family) -> switch (subtype)` dispatch over the
`NodeIdentity` taxonomy, re-deriving payload handling, leaf-ness, and reserved-ness in each
TU: expression.cpp (payload construct/copy/move/destroy, `expr_equal`, `node_category`),
equivalence.cpp (`compare_payload`, `hash_expression_impl`, `payload_alpha_equal`),
format.cpp (`dump`), node_invariants.cpp, head.cpp, complexity.cpp (`estimate_footprint`),
numeric_core.cpp, serialization.cpp. That duplication is C-05. The second cross-cutting
finding is the abort-on-invalid boundary: `trap`/`reject`/`reject_overflow` (trap.cpp)
is the only channel for `Identifier` construction, `push_operand`, payload `*_ref()`
access, and `head()` on null, so fallible consumers (deserializer, formatters, query
helpers) must either pre-validate everything or risk process abort. S-04 (existing) is
the umbrella; T-15/T-16 and the per-file proposals are its local increments.

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`) — cross-cutting: STILL OPEN.** Both
> findings persist across the 21 files with zero commits since the baseline. Dispatch
> duplication is unchanged (e.g. `complexity.cpp:84-169`, `head.cpp:67-154`,
> `node_invariants.cpp:50-180`, `serialization.cpp:52-` still repeat the
> family/subtype switch; no C-05 table exists). The abort-on-invalid boundary is
> unchanged (`trap.cpp:17-41`; `expression.cpp:413-471`, `head.cpp:65`,
> `serialization.cpp:272, 500`), with only two mitigations that do not close it:
> the `serialization.cpp:278-281` depth guard and the `format.cpp:539, 577-581`
> `FunctionOf` fix (see §28 and §31).

---

## 1. `src/core/complexity.cpp` (172 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (T-14).** Zero commits since
> the baseline (`git log 0587f932..HEAD -- src/core/complexity.cpp` is empty; still 172
> LOC). `leaf_count_cost` is still the alias at `complexity.cpp:20-23`, `-1`/`0` sentinels
> still at `complexity.cpp:25-36`, `estimate_footprint` still recursive and
> payload-undercounting at `complexity.cpp:74-170`. No `CostVerdict`, `FootprintReport`,
> or `evaluate_cost_checked` exists anywhere in `src/`/`include/` (grep: no hits).

**What it does.** Defines the complexity criteria as values: `node_count_cost()` returns
a `ComplexityFunction` that counts nodes via `count_nodes`, `leaf_count_cost()` delegates
to it, `with_penalty()` composes a base cost with an additive penalty, and
`evaluate_cost()` invokes a criterion or returns 0 for an empty criterion. It also
implements `estimate_footprint()`, an estimate of representation bytes (fixed node base
plus intrusive-RC overhead, identifier bytes, and `Integer` limbs beyond the first word)
used for memory budgets in the engine.

**Concerns.**
- `leaf_count_cost` is a documented alias, not a leaf count: `complexity.cpp:20-23`
  returns `node_count_cost()` with the comment "Sem folha/cabecalho distintos neste
  estagio: equivale a contar nos." A caller selecting "leaves" gets nodes; any test that
  distinguishes the two would fail, and the header contract (`complexity.hpp:25-27`)
  already admits this.
- `-1` is overloaded as rejection, negative-cost marker, and (via `with_penalty`)
  overflow stand-in: `complexity.cpp:25-32` maps any negative total to `-1`, while
  `with_penalty`'s `base + penalty` addition is unchecked `long long` arithmetic, so a
  genuine overflow is indistinguishable from an intentional rejection. `evaluate_cost`
  (`complexity.cpp:34-36`) returns `0` for an empty criterion, which is indistinguishable
  from a real cost of 0, so `simplify.cpp` callers that test `>= 0` (see
  `src/algebra/simplify.cpp:578`) cannot tell "no criterion" from "free".
- `estimate_footprint` is recursive and unbounded (`complexity.cpp:74-79`), while the
  rest of the core bounds recursion by the 512 depth budget (`internal/stack_budget.hpp:20`);
  a deep-but-legal expression can stack-overflow the budget checker itself.
- The footprint switch undercounts most payloads: `Approximate`, `Complex`, and every
  `Algebraic` subtype `break` after adding only `kNodeBase + 8` (`complexity.cpp:49,77,86-108`),
  so a `Complex` of two big rationals costs the same as a bare `Add`. `kNodeBase =
  sizeof(Node)` (`complexity.cpp:49`) silently changes the metric when the `Node` layout
  changes, which the comments acknowledge as intended coupling, but there is no version
  marker, so budget comparisons across builds are meaningless.
- The exhaustive family/subtype switch duplicates the dispatch in `format.cpp`,
  `node_invariants.cpp`, and `serialization.cpp` (C-05).

**Proposal T-14 - `CostVerdict` + `FootprintReport` (P1, M).** Reuses T-12 (typed caps)
and X-01 (cost properties).
- Before (`complexity.cpp:20-36`):
  ```cpp
  ComplexityFunction leaf_count_cost() { return node_count_cost(); }  // alias, not leaves
  long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression) {
    return cost ? cost(expression) : 0;  // empty criterion == cost 0
  }
  ```
- After (sketch, additive; `ComplexityFunction` kept for compatibility):
  ```cpp
  struct CostVerdict { enum class Kind { Value, Rejected, Overflow, NoCriterion } kind;
                       long long value = 0; };  // Value only when kind == Value
  CostVerdict evaluate_cost_checked(const ComplexityFunction&, const Expression&);
  ComplexityFunction leaf_count_cost();  // counts arity-0 nodes via node_properties, not alias
  struct FootprintReport { std::size_t bytes; std::size_t counted_payload_nodes;
                           std::size_t uncounted_payload_nodes; ResourceBudget budget_used; };
  FootprintReport estimate_footprint(const Expression&, ResourceBudget);  // iterative worklist
  ```
- Short-term impact: `simplify.cpp` gains a checked variant; existing `long long` callers
  keep working, `leaf_count_cost` results change (they were wrong by definition).
- Long-term impact: rejection, overflow, and "no criterion" stop sharing sentinels; budgets
  become comparable because `FootprintReport` states what was counted and which budget cut it.
- Alternatives considered: keep `long long` and add a separate `bool cost_rejected()` - rejected,
  two queries drift; make `leaf_count_cost` count only `Numeric`/`Atomic` leaves - rejected as
  the primary fix, it is exactly what the `HasChildren` property (node_properties.cpp) already
  encodes, so reuse the table instead of a second predicate.
- Risk: medium. Engine memory-budget tests (`tests/memory_budget_test.cpp`) may need new
  expectations once payloads are actually counted; `sizeof(Node)`-coupled `kNodeBase` is
  pinned by a `static_assert` on the report version, not by changing the estimate silently.

## 2. `src/core/assumptions.cpp` (343 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (T-13).** File grew to 3,424
> LOC (+3,081, interval-of/SOS helpers, e.g. `assumptions.cpp:411` onward) but the T-13
> surface is untouched: `has_positive`/`has_negative`/`has_nonzero` are still `bool` at
> `assumptions.cpp:72-110` (note: `has_negative` now also accepts the `Negative` kind at
> `assumptions.cpp:88-91`, slightly broader than the original "explicit `x < 0` only"
> reading — still no witness/rule), `implies_positive` is still the alias at
> `assumptions.cpp:208`, and `greater`/`less`/`equal` still return bare `Assumption`
> without validation at `assumptions.cpp:3180-3205`. No `AssumptionVerdict` /
> `positive_verdict` exists (grep: no hits).

**What it does.** Implements `Assumptions` queries (`has_real`, `has_integer`,
`has_positive`, `has_negative`, `has_nonzero`, parity/property queries, `has_function_of`,
`has_equal`) as linear scans over stored `Assumption` items using `expr_equal`, plus the
factories that build assumptions (`real`, `integer`, `positive`, `nonzero` via macro,
`even`/`odd`, `injective`, `increasing_on`/`decreasing_on`, `function_of`, `periodic`,
`greater`, `less`, `equal`) and name tables (`predicate_kind_name`, `condition_policy_name`).

**Concerns.**
- `has_positive` and `has_negative` are deliberately asymmetric inference, but the `bool`
  API hides which rule fired: `has_positive` proves `x > 0` from a declaration or from a
  single `Greater` rule with non-negative rational bound (`assumptions.cpp:61-69`,
  COR-07), while `has_negative` only accepts an explicit `x < 0` declaration
  (`assumptions.cpp:71-82`) and `has_nonzero` only accepts an explicit declaration
  (`assumptions.cpp:84-90`). A caller that gets `false` cannot distinguish "no
  declaration" from "declaration exists but the one inference rule does not apply", and
  `implies_positive` (`assumptions.cpp:159`) is just `has_positive` under a second name.
- Factories split between two failure channels: `make_function_parity`/`injective`/
  `make_monotone`/`function_of`/`periodic` return `Result<Assumption>` with
  `FailureKind::InvalidArgument` (`assumptions.cpp:196-210, 238-280, 292-303`), while
  `SYMMATH_PREDICATE` (`assumptions.cpp:178-189`) and `greater`/`less`/`equal`
  (`assumptions.cpp:283-303`) return a bare `Assumption` and accept null subjects without
  validation. Callers must know per-factory which channel to expect.
- `predicate_kind_name` correctly ends in `SYMMATH_UNREACHABLE` (`assumptions.cpp:30-37`),
  but `condition_policy_name` returns `"?"` for out-of-enum values (`assumptions.cpp:326-333`),
  a second convention in the same file.
- Every query is an `std::any_of` over `expr_equal` (C-03/T-03 canonical identity is
  re-derived per query); there is no index, so query cost is linear in the number of
  assumptions and in tree size.

**Proposal T-13 - `AssumptionVerdict` (P1, M).** Reuses E-02 (typed reasons) and P-03
(sign/parity proof as report).
- Before (`assumptions.cpp:61-69`):
  ```cpp
  bool Assumptions::has_positive(const Expression& x) const {
    if (const auto literal = x.try_rational()) return literal->sign() > 0;
    return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
      if (a.kind == PredicateKind::Positive && expr_equal(a.subject, x)) return true;
      if (a.kind != PredicateKind::Greater || !expr_equal(a.lhs, x)) return false;
      const auto bound = a.rhs.try_rational();
      return bound && !bound->is_negative();
    });
  }
  ```
- After (sketch, additive; `bool` queries remain as `verdict(x).found` projections):
  ```cpp
  struct AssumptionVerdict { bool found; enum class Rule { DirectDeclaration, RationalLiteral,
                                   GreaterNonNegativeBound } rule; const Assumption* witness; };
  AssumptionVerdict positive_verdict(const Expression&) const;  // has_positive(x) == .found
  Result<Assumption> greater(const Expression&, const Expression&);  // validated, like injective()
  ```
- Short-term impact: one new query family; `has_*` bodies become one-line projections,
  so existing behavior is pinned by existing tests before the verdict is exposed.
- Long-term impact: "proven by declaration vs by inference" becomes a field; the
  `has_positive`/`has_negative` asymmetry becomes documented data (`Rule`) instead of
  comment folklore, and null-subject factories stop being a per-factory convention.
- Alternatives considered: a `std::map<PredicateKind, std::vector<...>>` index - rejected
  for now, it changes storage layout and does not fix the bool-hiding-proof problem;
  keep `bool` and add free-text `reason` - rejected, that is the E-02 anti-pattern.
- Risk: medium. `greater`/`less`/`equal` returning `Result` is a breaking change for
  callers; migrate them last, after `AssumptionVerdict` lands, or keep plain factories
  and add `*_checked` variants first.

## 3. `src/core/attributes.cpp` (54 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (C-04).** Zero commits since
> the baseline; still 54 LOC. Constructors still store the vector as given at
> `attributes.cpp:48-52` (no normalize/sort/unique), `attribute_name` still returns `"?"`
> at `attributes.cpp:21`.

**What it does.** Implements the immutable `SymbolAttributes` value: `attribute_name`
name table, `has` (linear `std::find`), `with` (copy-on-write, no-op if present),
`without` (filter copy), the `attributes(initializer_list)` factory, and the two
constructors that move/copy the underlying `std::vector<Attribute>`.

**Concerns.**
- The constructors (`attributes.cpp:47-52`) store the vector as given, so a caller can
  construct `SymbolAttributes` with duplicate attributes; only `with()` dedupes
  (`attributes.cpp:29-35`). `has`/`with`/`without` then behave as if duplicates existed
  (e.g. `without` removes all copies, but `with` on a duplicated set is a no-op, hiding
  the invariant violation).
- `attribute_name` returns `"?"` for out-of-enum values (`attributes.cpp:20`), the same
  sentinel convention flagged in C-06; no `SYMMATH_UNREACHABLE` fail-loud path.
- `has` is linear in the attribute count; this is fine for the small enum but there is
  no bitset, so the "immutable set" is really a sorted-less vector with copy-on-write.

**Proposal C-04 - normalize in constructors (P2, S).** Reuses C-04 (dedup discipline).
- Before (`attributes.cpp:47-52`):
  ```cpp
  SymbolAttributes::SymbolAttributes(std::vector<Attribute> attributes)
      : attributes_(std::move(attributes)) {}  // duplicates preserved
  ```
- After (sketch):
  ```cpp
  SymbolAttributes::SymbolAttributes(std::vector<Attribute> attributes)
      : attributes_(normalize(std::move(attributes))) {}  // sort by enum order, unique
  // with()/without() then operate on a canonical set; has() stays linear, now over a deduped list
  ```
- Short-term impact: construction from a duplicate list changes observable state only
  by removing duplicates, which `has`/`with` already treated as present.
- Long-term impact: the invariant "attributes are a set" is enforced at the only two
  entry points, not remembered by `with`.
- Alternatives considered: a `std::bitset` backing - rejected, it changes the public
  constructor shape and `attributes_` type; sort+unique in constructors is the minimal
  C-04 move.
- Risk: low. No ordering guarantee existed before; canonical enum order is a new but
  harmless presentation property.

## 4. `src/core/constants.cpp` (11 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 11 LOC and the same null-guarded predicate at
> `constants.cpp:6-9`.

**What it does.** Implements the single predicate `is_constant_named(const Expression&,
std::string_view)`: returns `true` only for a non-null `Atomic::Constant` node whose
`symbol_identity()` text equals the given name. No arithmetic, no text output.

**No proposal.** This TU is one pure, null-guarded predicate with no state, no failure
channel, and no dispatch duplication. A typed `ConstantKind` registry would be a header
design (`include/symmath/core/constants.hpp`, owned by another agent) and would not
change this function's behavior; adding one here would duplicate the identity check
that `symbol_identity()` already performs. The only "concern" is that callers invent
pi/e/I handling - that is a property of the callers and of `format.cpp`/`equivalence.cpp`,
addressed there under C-05, not by growing an 11-line predicate.

## 5. `src/core/equivalence.cpp` (882 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (P-04).** Now 907 LOC
> (+25, `68da6676` only). The `bool` API is unchanged: `equivalent` at
> `equivalence.cpp:250-276` still conflates null/budget/not-polynomializable/trig
> failure, `polynomial_equivalence` still passes one shared `CanonBudget` to both
> sides at `equivalence.cpp:203-210`, and `fold_principal_powers` (now
> `equivalence.cpp:106-`) still inlines the power classification. New since the
> baseline is only the DEC-13 `contains_zero_pow_zero` guard (`equivalence.cpp:237-250`)
> and a Gaussian-literal trajectory (`equivalence.cpp:265-273`) — neither expresses a
> reason/stage. No `EquivalenceVerdict`/`equivalent_checked` (grep: no hits).

**What it does.** Proves `equivalent(l, r)` by real canonicalization: structural identity
first, then a `fold_principal_powers` pre-pass for exact literal powers (including the
principal-branch complex handling for negative bases and `exp(I*c*pi)` on a pi/2 grid),
then polynomial canonicalization of `l - r` via `internal/poly_canon`, then transcendental
trig identities. It also implements `compare_values` (rational-only ordering),
`structural_order`/`structural_less` (total order over payload then lexicographic
children), `expression_hash`, and alpha-equivalence (`alpha_equivalent`) with binder
scoping for `Lambda`, `Sum`/`Product`, `Integral`, `Limit`, and `Series`.

**Concerns.**
- `equivalent()` returns `bool`, so `false` conflates at least four distinct outcomes:
  non-polynomializable input, budget exhaustion (`within_work_budget`,
  `equivalence.cpp:35-38`), `canon_polynomial` refusal, and trig-identity failure
  (`equivalence.cpp:201-238`). The header comment states "absence is not a guess" but
  the API cannot express *which* absence, so callers cannot retry with a bigger budget
  or distinguish "not proven" from "proven different" (the function never proves
  inequality at all).
- `fold_principal_powers` (`equivalence.cpp:98-199`) re-implements `0^0`, integer-power,
  rational-power, and negative-base classification that T-09 (`PowerClass`) is meant to
  own; the `base->is_zero() && power->is_zero()` early return (`equivalence.cpp:115`)
  is the local `0^0` decision, duplicated in `integrate.cpp`/`structural.cpp` per the
  F-06/F-07 history.
- `compare_values`'s `switch (compare_rational(...))` ends in `default: return Equal`
  (`equivalence.cpp:275-280` in the `compare_values` body). `compare_rational` only
  returns -1/0/+1 today, so the default is currently the zero case, but it is a
  fallthrough that would silently equate values if `compare_rational` ever gained a
  fourth return - the same shape the old `core.md` blamed at `equivalence.cpp:268`.
  Note: that earlier claim was imprecise; the actual code is the `default: Equal` in
  `compare_values`, not an order switch.
- `polynomial_equivalence` builds one `CanonBudget budget{query.max_nodes}` and passes
  it to both `canon_polynomial(left)` and `canon_polynomial(right)`
  (`equivalence.cpp:201-208`); whether the budget is consumed cumulatively or per call
  is not stated in this TU, so the effective per-side budget is ambiguous.
- `hash_expression_impl`, `compare_payload`, and `payload_alpha_equal` each re-derive
  the full family/subtype payload dispatch (C-05), and `alpha_impl` recurses without
  a depth budget while `equivalent` guards only its entry point.

**Proposal P-04 - `EquivalenceVerdict` (P1, M).** Reuses T-09 (power classification),
T-06 (gate report shape), X-01 (equivalence properties).
- Before (`equivalence.cpp:234-250`):
  ```cpp
  bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
    if (expr_equal(left, right)) return true;
    if (left.is_null() || right.is_null()) return false;  // which absence? unknown
    if (!within_work_budget(left, right, query.max_nodes)) return false;
    ...
    if (polynomial_equivalence(folded_left, folded_right, query)) return true;
    return transcendental_equivalence(folded_left, folded_right, query);
  }
  ```
- After (sketch, additive; `bool equivalent(...)` remains as `.proven`):
  ```cpp
  struct EquivalenceVerdict { bool proven_equal;
    enum class UnprovenReason { NullInput, BudgetExhausted, NotPolynomializable,
                                TrigIdentityNotFound } reason; std::size_t stage; };
  EquivalenceVerdict equivalent_checked(const Expression&, const Expression&, const EquivalenceQuery&);
  // polynomial_equivalence: fresh CanonBudget per side, or a documented shared budget field
  ```
- Short-term impact: existing `bool` callers unchanged; `fold_principal_powers` is
  split so power classification calls T-09's `classify_power` instead of inline checks.
- Long-term impact: "not proven" becomes queryable and retryable; the `0^0`/negative-base
  matrix lives in one classification, not in this pre-pass plus three other files.
- Alternatives considered: return `std::optional<bool>` - rejected, it cannot express
  budget vs not-polynomializable; add a global "last refusal" - rejected, that is
  mutable global state (S-07).
- Risk: medium. The shared-vs-per-side `CanonBudget` semantics must be confirmed in
  `internal/poly_canon` before the verdict's `BudgetExhausted` stage is trustworthy;
  until then the stage is reported as the entry-point guard only.

## 6. `src/core/expression.cpp` (1,158 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (T-15).** Now 1,235 LOC
> (+77). No fallible payload accessors landed: `reject_wrong_payload` still aborts at
> `expression.cpp:413-471`, `rational_value()`/`symbol_identity()`/`fn_kind()` still
> silently default at `expression.cpp:684-697`, payload construction still goes through
> `node_construct_payload` (`expression.cpp:237`) called from the copy/move constructors
> at `expression.cpp:479, 568`, and the unguarded `g_static_numbers`/`g_static_symbols`
> caches are still at `expression.cpp:800-803`. No `try_numeric_value` /
> `try_symbol_id` / `try_fn_payload` (grep: no hits). Adjacent only: the `Pow(Pow)`
> construction fold at `expression.cpp:930-989` (`9063dd99`) and `FnKind` bound updates
> to `ArcCosh` at `expression.cpp:195, 201` (still two loops, Q-05 — not T-15).

**What it does.** The AST core: `Node` payload construction/destruction (placement-new
dispatch for `Rational`/`Approximate`, `Symbol`/`Constant`, `Fn`, `Extended`,
`Relation`, `Boolean`), intrusive-refcount iterative teardown for deep trees,
`Expression` accessors and factories (`symbol`, `constant`, `number`, `rational`,
`make_add`/`make_mul`/`make_pow`/`make_fn`, `lambda`, `apply_function`, `sqrt`,
reciprocal sugars), structural equality `expr_equal`, `is_equal` overloads, and
`count_nodes`.

**Concerns.**
- Payload access aborts on wrong type: `reject_wrong_payload` (`expression.cpp:405-408`)
  calls `reject(...)`, so `numeric_value_ref()`/`symbol_id_ref()`/`fn_payload_ref()`/
  `extended_ref()`/`relation_ref()`/`boolean_value_ref()` are fatal if misused, while
  the public `try_rational()`/`try_symbol_identity()`/`try_fn_kind()`/
  `try_numeric_payload()` (`expression.cpp:697-720`) return `nullopt` - two access
  disciplines for the same payloads, and the aborting ones are reachable from
  `equivalence.cpp`/`format.cpp`/`serialization.cpp` internals.
- The non-`try` accessors silently default: `rational_value()` returns `Rational()`,
  `symbol_identity()` returns `Identifier()`, `fn_kind()` returns `FnKind::None` for
  wrong-type nodes (`expression.cpp:677-691`), so "wrong type" and "value is the
  default" are indistinguishable without a second `try_*` call.
- Payload construction is written three times: `node_construct_payload`,
  `Node::Node(const Node&)`, and `Node::Node(Node&&)` each contain the full
  family/subtype placement-new switch (`expression.cpp:230-400, 470-660`), so a new
  payload member must be added in three places (C-05).
- `fn_kind_name`/`fn_kind_of`/`catalog_fn_names` derive from one switch
  (`expression.cpp:150-190`), which is the good pattern - but `fn_kind_of` iterates
  `None+1 .. ZetaDeriv` and the comment notes "sin IndefiniteIntegral", so extending
  the enum requires updating the bound in two places.
- Mutable lazy static caches `g_static_numbers[21]` and `g_static_symbols[5]` with
  `*_ready` flags (`expression.cpp:792-795, 827-831, 887-891`) are single-threaded
  by contract and not guarded; the same global-scratch pattern appears in
  `integer.cpp` and `machine_precision.cpp` (S-07).
- `Node::Node(const Node&)` copies `depth` (`expression.cpp:470`); if a copy is later
  mutated via direct `args` insertion (`note_child_depth` sites in `nodes.cpp`),
  the cached depth is only maintained by convention, not by construction.

**Proposal T-15 - fallible payload accessors (P1, M).** Reuses S-04 (fallible
construction boundary) and C-05 (dispatch table).
- Before (`expression.cpp:405-420`):
  ```cpp
  [[noreturn]] void reject_wrong_payload(NodeIdentity type, const char* member) {
    reject(std::string("Node: acceso a membro inativo '") + member + "' em " + node_identity_name(type));
  }
  const NumericValue& Node::numeric_value_ref() const {
    if (!is_any_of(type, NumericNodeType::Rational, NumericNodeType::Approximate))
      reject_wrong_payload(type, "value");
    return value;
  }
  ```
- After (sketch, additive; aborting `*_ref()` kept for internal invariant sites):
  ```cpp
  std::optional<NumericValue> Node::try_numeric_value() const;  // nullopt == wrong type
  std::optional<Identifier> Node::try_symbol_id() const;
  std::optional<FnPayload> Node::try_fn_payload() const;
  // construction/copy/move share one payload-init table keyed by NodeIdentity (C-05)
  ```
- Short-term impact: external consumers switch to `try_*` one call site at a time;
  no behavior change for correctly-typed access.
- Long-term impact: wrong-type access becomes a value, not an abort, so the
  deserializer and formatters can be made total without pre-validation gymnastics.
- Alternatives considered: keep abort and add `static_assert`-style documentation -
  rejected, it leaves the deserializer's abort path in place (S-04); make `Node`
  hold a `std::variant` payload - rejected for this increment, it is a layout
  change with ABI/perf implications beyond the core module.
- Risk: medium. `std::optional<...>` returns copy payloads (not references), which
  is acceptable for `Identifier`/`NumericValue` but must not be used for hot paths
  that currently rely on `*_ref()` references; keep both accessors.

## 7. `src/core/failure.cpp` (22 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (E-01).** Zero commits since
> the baseline; still 22 LOC. `FailureKind` still has exactly four values
> (`include/symmath/core/failure.hpp:38-43`) and `failure_kind_name` still falls through
> to `"?"` at `failure.cpp:13`.

**What it does.** Implements only the name table for the four-value `FailureKind`
(`None`, `NotSupported`, `InvalidArgument`, `ResourceLimit`), `is_failure(kind)`
(`kind != None`), and a T05 comment stating that top-level operations should report
`NotSupported` while stubs and `ResourceLimit` when a budget interrupts them.

**Concerns.**
- `failure_kind_name` returns `"?"` for out-of-enum values (`failure.cpp:10-15`),
  so a cast from an untrusted integer produces a name that looks like a real
  diagnostic; there is no fail-loud path.
- The four-value enum is the root taxonomy defect documented in
  `ERROR_TAXONOMY.md`: `ResourceLimit` is used for budget cuts, unproven
  candidates, partial results, and catch-all gate failures (120 uses in `src/`
  per that analysis). This TU is where the new values must be named.

**Proposal E-01 - split `ResourceLimit` (P1, L).** Reuses E-01 exactly; this TU is
the name-table increment.
- Before (`failure.cpp:8-15`):
  ```cpp
  const char* failure_kind_name(FailureKind kind) {
    switch (kind) {
      case FailureKind::None: return "none";
      case FailureKind::NotSupported: return "not-supported";
      case FailureKind::InvalidArgument: return "invalid-argument";
      case FailureKind::ResourceLimit: return "resource-limit";
    }
    return "?";
  }
  ```
- After (sketch, append-only, existing ordinals unchanged):
  ```cpp
  enum class FailureKind { None, NotSupported, InvalidArgument, ResourceLimit,
    BudgetExhausted, NotProven, Incomplete };  // appended, per DEC-35
  const char* failure_kind_name(FailureKind kind) {
    switch (kind) { /* + "budget-exhausted", "not-proven", "incomplete"; fallthrough: SYMMATH_UNREACHABLE */ }
  }
  ```
- Short-term impact: header append plus three literals; `ResourceLimit` remains a
  legal legacy value, so no existing site breaks.
- Long-term impact: "too expensive" vs "not proven" vs "partial" become queryable
  kinds; `failure_matrix.hpp` literals migrate in the same batch.
- Alternatives considered: encode the distinction only in `reason` strings - rejected,
  that is the current state and `failure_matrix_lookup` exists because strings drift
  (E-02); remove `ResourceLimit` - rejected, breaks pinned goldens and the
  additive-only rule.
- Risk: low for this TU alone; the L effort is the call-site migration, not this file.

## 8. `src/core/failure_matrix.cpp` (75 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (E-02).** Zero commits since
> the baseline; still 75 LOC. String lookup still at `failure_matrix.cpp:60-65`, the
> 256-byte truncating `line_of` still at `failure_matrix.cpp:37-50`, and
> `failure_family_name` still returns `"?"` at `failure_matrix.cpp:54-58` with no
> `static_assert` tying `kFamilyNames` to `FailureFamily::Count`.

**What it does.** Diagnostic-only TU for the normative failure matrix
(`core/failure_matrix.hpp`): `failure_family_name`, linear string lookup
`failure_matrix_lookup(const char*)`, and `failure_matrix_as_text()` rendering
entries via a fixed 256-byte stack buffer with a truncating `append` helper.
It is linked only when a diagnostic face calls it (static-library rule).

**Concerns.**
- Lookup is stringly-typed: `failure_matrix_lookup` compares `entry.reason` strings
  with `std::string(entry.reason) == reason` (`failure_matrix.cpp:62-67`), so a
  typo'd reason silently returns `nullptr`, and two entries with the same reason
  text collide (E-02).
- `line_of` truncates silently at 256 bytes (`failure_matrix.cpp:28-48`): `append`
  stops at `end` with no flag, so a long producer/reason renders as a cut-off line
  that looks complete.
- `failure_family_name` casts `family` to `std::size_t` and checks only against the
  array length (`failure_matrix.cpp:52-55`), returning `"?"` for any out-of-range
  value; `kFamilyNames` is append-only by comment but has no `static_assert` tying
  its size to `FailureFamily::Count`.

**Proposal E-02 - typed matrix keys (P1, M).** Reuses E-02 and E-01.
- Before (`failure_matrix.cpp:62-67`):
  ```cpp
  const FailureMatrixEntry* failure_matrix_lookup(const char* reason) {
    if (reason == nullptr) return nullptr;
    for (const FailureMatrixEntry& entry : kFailureMatrix)
      if (entry.reason != nullptr && std::string(entry.reason) == reason) return &entry;
    return nullptr;
  }
  ```
- After (sketch):
  ```cpp
  const FailureMatrixEntry* failure_matrix_lookup(FailureFamily, FailureKind);  // typed key
  // reason stays a diagnostic literal; line_of uses a std::string accumulator and reports overflow
  static_assert(kFamilyNames.size() == static_cast<std::size_t>(FailureFamily::Count));
  ```
- Short-term impact: diagnostics only; no math path depends on this TU.
- Long-term impact: matrix entries become indexable by the same kinds callers
  actually produce, so E-01's new kinds can be added to the matrix in one place.
- Alternatives considered: keep string lookup and add a uniqueness test - accepted
  only as a stopgap; the typed lookup is the E-02 end state.
- Risk: low. The only risk is a caller that relied on string lookup; it is a
  diagnostic face by design.

## 9. `src/core/free_symbols.cpp` (14 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 14 LOC, still the single delegation at
> `free_symbols.cpp:10-12`.

**What it does.** Public facade for free symbols: `free_symbols_of` delegates to
`internal::free_symbols_of`; a comment states that `mentions_symbol`/`has_free_symbol`
are already defined in `src/internal/ast_args.cpp` under the same public signature.

**No proposal.** This TU contains no logic, state, dispatch, or failure channel -
it is a deliberate single-delegation facade that prevents a second implementation
from drifting (the comment at `free_symbols.cpp:7-8` states exactly that). Adding
wrappers for `mentions_symbol`/`has_free_symbol` here would duplicate the internal
implementation the facade exists to avoid. Testability of the underlying traversal
belongs to `internal/ast_args.cpp` and to X-01 property tests for free-symbol
properties, not to this 14-line delegation.

## 10. `src/core/gaussian_value.cpp` (88 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): PARTIALLY IMPLEMENTED — STILL OPEN
> (X-01).** The unsigned-exponent concern is closed: `gaussian_pow_signed` landed in
> `3809eea5` (D-04) at `gaussian_value.cpp:77-85` (negative exponent via reciprocal,
> `0` to a negative exponent is `nullopt`), declared at
> `include/symmath/core/gaussian_value.hpp:168`, used at
> `src/internal/simplify_candidate.cpp:92, 98`, and pinned by fixed examples at
> `tests/gaussian_foundation_test.cpp:127-137`. Residual: the X-01 property test as
> sketched (generated `a, b` loops proving `div(mul(a,b), b) == a`, `pow` recurrence,
> `to_double` iff `imag == 0`) still does not exist — the test file has only fixed
> examples, no property loops over generated `GaussianValue`s. `gaussian_pow` itself
> is still unsigned at `gaussian_value.cpp:71-75`.

**What it does.** Public facade for `GaussianValue` (exact `Q(i)` pairs of `Rational`):
explicit special members, `operator==`, factory `gaussian_value`, and thin wrappers
(`gaussian_neg`, `gaussian_add`, `gaussian_sub`, `gaussian_mul`, `gaussian_div`,
`gaussian_pow`, `gaussian_collapsed_rational`, `gaussian_to_double`) that convert
to the internal `detail::Gauss` pair, delegate arithmetic to `internal/gauss_detail`,
and convert back. Division by zero and non-collapsible `to_double` return
`std::nullopt` rather than infinity or discarding the imaginary part.

**Concerns.**
- `gaussian_pow` takes `unsigned long long` exponent (`gaussian_value.cpp:65-69`),
  so negative powers are unrepresentable and callers must invert manually; whether
  the internal `gauss_pow` also caps exponent size is not visible from this TU.
- `operator==` is the only comparison; there is no ordering, but `GaussianValue`
  has no natural total order, so this is not a defect.

**Proposal X-01 - property test for the facade (P2, S).** Reuses X-01.
- Before: no test in this TU pins the facade algebra (the arithmetic lives in
  `internal/gauss_detail.hpp`); `gaussian_value.cpp:65-69` is the only place the
  exponent domain is visible.
- After (sketch, test only):
  ```cpp
  // for generated a, b in Q(i) with b != 0:  div(mul(a, b), b) == a
  // gaussian_pow(a, 0) == 1; gaussian_pow(a, n+1) == mul(gaussian_pow(a, n), a)
  // gaussian_to_double returns nullopt iff imag != 0
  ```
- Short-term impact: none on production code.
- Long-term impact: the facade's `nullopt` discipline (zero divisor, non-real
  collapse) becomes a property instead of a comment, and the unsigned-exponent
  limitation is pinned so a future signed variant is a conscious API change.
- Alternatives considered: change `gaussian_pow` to a signed exponent now - rejected
  for this analysis, it is a header signature change with no evidence of a caller
  needing it; pin the current domain first.
- Risk: low, test-only.

## 11. `src/core/head.cpp` (157 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (T-15 + C-05).** Zero commits
> since the baseline; still 157 LOC. `head()` still rejects on null at `head.cpp:65`,
> `structural_type()` still fabricates a `Rational` identity at `head.cpp:30-32`,
> `symbolic_name()` still returns an empty `Identifier` at `head.cpp:34-36`, and the
> final fallback is still `head.cpp:154`. No `try_head` (grep: no hits).

**What it does.** Implements the typed `Head` value (kinds `Structural`, `Symbolic`,
`Functional`) with factories, accessors, equality (structural/symbolic by field,
functional by `expr_equal`), `head_kind_name`, and `head(expression)`, which
classifies a node by family/subtype: `Fn` and `Apply` first arg become functional,
`Symbol`/`Constant` become symbolic, everything else falls back to structural.

**Concerns.**
- `head()` aborts on null: `reject("head: expressao nula nao tem cabecalho")`
  (`head.cpp:61-63`), while `Head::structural_type()` returns a fabricated
  `Rational` identity for non-structural heads (`head.cpp:30-32`) and
  `Head::symbolic_name()` returns an empty `Identifier` for non-symbolic heads
  (`head.cpp:34-36`) - the same default-masking pattern as `Expression` accessors.
- The final fallback `return Head::structural(expression.type())` (`head.cpp:150`)
  makes `Add`, `Mul`, `Pow`, `List`, `Derivative`, etc. all "structural" heads;
  `Head` has only three kinds, so the classification is lossy by design, but
  `Apply` with zero args falls through to the same fallback (`head.cpp:75-78`)
  without distinction.
- The full family/subtype switch duplicates C-05 dispatch.

**Proposal T-15 + C-05 - fallible, table-driven `head` (P1, M).** Reuses T-15 and C-05.
- Before (`head.cpp:61-78`):
  ```cpp
  Head head(const Expression& expression) {
    if (expression.is_null()) reject("head: expressao nula nao tem cabecalho");
    switch (expression.type().family) {
      case NodeFamily::Functional: /* Fn -> functional; Apply -> arg0 if present, else fallthrough */ ...
  ```
- After (sketch, additive):
  ```cpp
  std::optional<Head> try_head(const Expression&);  // nullopt == null input; head() kept as aborting wrapper
  Head Head::structural_type() const;  // returns the stored identity; empty/optional for non-structural
  // family classification from the C-05 dispatch table, not a per-TU switch
  ```
- Short-term impact: callers that already check `is_null()` first are unchanged;
  `try_head` is available for formatters and traversals.
- Long-term impact: `Head` stops fabricating a `Rational` identity for non-structural
  heads, and the classification has one source.
- Alternatives considered: keep abort and document "check first" - rejected, that
  convention is exactly what produced the null-head call sites the F2 comment
  describes.
- Risk: low-medium. `try_head` returning `nullopt` for null input is a new shape;
  keep `head()` for invariant sites.

## 12. `src/core/identifier.cpp` (64 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 64 LOC, validation still precedes the copy and the
> abort-on-invalid constructor is unchanged at `identifier.cpp:12-15`.

**What it does.** Implements `Identifier`: fixed-buffer constructor that validates
length against `max_length` and rejects `'#'` for user-origin names, copies the text
with `memcpy`, and defines `empty`, `origin`, `generated`, `length`, `text`, `data`,
`operator==`/`!=`/`<` (text, then origin), and `std::hash<Identifier>` (length,
origin, then text bytes).

**No proposal.** Validation happens before any copy (`identifier.cpp:13-24`), so no
overflow or truncation path exists; the origin-sensitive equality and ordering are
deliberate (user vs generated names are distinct identities, D18). The abort-on-invalid
constructor follows the house `trap` rule for value construction and is documented in
the header; converting it to an optional factory is a header redesign owned by the
`include/symmath` module, and this TU would gain nothing by anticipating it. The
only testability gap (boundary lengths `max_length` and `max_length + 1`) is covered
by X-01 property tests for value types, not by a change here.

## 13. `src/core/identifier_generator.cpp` (35 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (S-06).** Zero commits since
> the baseline; still 35 LOC. `advance()` still does unchecked `counter_ + 1` at
> `identifier_generator.cpp:31-33` (wraps at `ULLONG_MAX`); no `try_advance` (grep:
> no hits).

**What it does.** Deterministic `IdentifierGenerator`: stores a base `Identifier` and
a `counter`, writes `base + '#' + decimal(counter)` into a stack buffer using
`internal/text` digit writing, rejects when the counter digits do not fit in
`max_length`, and `advance()` returns a new generator with `counter + 1`.

**Concerns.**
- `advance()` (`identifier_generator.cpp:33-35`) does `counter_ + 1` on
  `unsigned long long` with no overflow check, so at `counter_ == ULLONG_MAX` it wraps
  to 0 and `generate()` succeeds with a duplicate `base#0` identity - a silent
  identity collision, the one failure this file's fit-check exists to prevent.
- `generate()` is `const` and the generator is a value, so the wrap is not state
  corruption of a global, but the duplicate is still indistinguishable from the
  original.

**Proposal S-06 - checked counter (P2, S).** New ID; see registry.
- Before (`identifier_generator.cpp:33-35`):
  ```cpp
  IdentifierGenerator IdentifierGenerator::advance() const {
    return IdentifierGenerator(base_, counter_ + 1);  // wraps at ULLONG_MAX
  }
  ```
- After (sketch):
  ```cpp
  std::optional<IdentifierGenerator> IdentifierGenerator::try_advance() const;
  // nullopt at ULLONG_MAX; advance() kept as reject()-on-overflow wrapper for invariant sites
  ```
- Short-term impact: none for counters far from the limit (all real uses).
- Long-term impact: identity uniqueness is enforced at the only place counters
  advance, instead of relying on the fit-check in `generate()`.
- Alternatives considered: saturate at the max counter - rejected, it would emit
  duplicate identities too; reject inside `advance()` - accepted as the wrapper
  behavior, but `try_advance` gives fallible callers a value.
- Risk: low. The change is confined to this TU plus the header declaration.

## 14. `src/core/identifier.hpp` (0 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (S-08).** Still present and
> 0 bytes (`ls -l src/core/identifier.hpp`, zero commits since the baseline); the real
> header is still `include/symmath/core/identifier.hpp`.

**What it does.** Nothing: the file is empty (0 bytes, verified with `wc -l` and
`ls -l`). The real `Identifier` header is `include/symmath/core/identifier.hpp`
(4,411 bytes); `src/core/identifier.cpp` includes `"symmath/core/identifier.hpp"`,
which resolves via the include path, not via this file.

**Concerns.**
- A 0-byte `src/core/identifier.hpp` sitting next to `identifier.cpp` is a shadow
  hazard: if an include path order ever puts `src/core/` before `include/` for a
  quoted or unquoted include, the empty header would silently hide the class
  definition. It also pollutes the `find src/core -type f` inventory (31 files, 1
  of which is dead) and any header-dependency scan.

**Proposal S-08 - delete the dead shadow (P2, S).** New ID; see registry.
- Before: `src/core/identifier.hpp` exists with 0 bytes; `src/core/identifier.cpp:2`
  includes `"symmath/core/identifier.hpp"` (resolves to `include/`).
- After (sketch): delete `src/core/identifier.hpp`; add a build-time guard test
  asserting no `src/**/*.hpp` shadows an `include/symmath/**/*.hpp` path.
- Short-term impact: none; nothing includes the dead file by design.
- Long-term impact: the inventory becomes honest and the shadow risk disappears.
- Alternatives considered: fill it with a `#pragma once` + include of the real
  header - rejected, it preserves a second include path for the same header.
- Risk: low, provided the build guard is checked with the actual include flags.

## 15. `src/core/index.cpp` (23 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 23 LOC, name table plus field-wise `index_equal` at
> `index.cpp:6-18` unchanged.

**What it does.** `index_kind_name` for the four `IndexKind` values and
`index_equal`, which compares `kind`, `start`, and `stop` field-wise. The comment
states the real part-extraction logic lives in `src/algebra/structural.cpp` and that
out-of-range indices return a null `Expression` there.

**No proposal.** This TU is a name table plus a field-wise equality; it has no state,
no dispatch duplication, and no failure channel. Validating `start`/`stop` against
`kind` (e.g. `Span` requiring `start <= stop`) here would duplicate the extraction
contract that `structural.cpp` owns and would still need the target expression's
arity, which this TU cannot see. Any future `Index` invariant belongs in the
extraction boundary, not in a 23-line equality helper.

## 16. `src/core/integer.cpp` (783 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (S-07 + T-12).** Zero commits
> since the baseline; still 783 LOC. Mutable function-local statics still at
> `integer.cpp:263` (`accumulators`) and `integer.cpp:666-667` (`working`/`chunks`), and
> `Integer::pow` still has no budget at `integer.cpp:634-642` (no `ResourceBudget`
> anywhere in `include/symmath/core/`/`src/core/`).

**What it does.** Arbitrary-precision signed integer: `Limbs` storage (inline 2-word
capacity, heap growth with doubling, ownership decided by `heap_words_`, not size),
magnitude add/sub/mul, Knuth Algorithm D division, `gcd`, `pow` by squaring,
`to_decimal` by base-10^9 chunks, `fits_long_long`/`to_long_long`, and `from_decimal`.
Everything is pure value arithmetic; `reject`/`reject_overflow` guard division by
zero, out-of-range limb access, and unrepresentable `long long` conversions.

**Concerns.**
- Mutable function-local statics are the scratch space: `static std::vector<Word>
  accumulators` in `mul_magnitude` (`integer.cpp:263-264`), `static std::vector`
  `working`/`chunks` in `to_decimal` (`integer.cpp:666-668`). The comments argue
  single-thread equivalence to `thread_local`, but the scratch is re-entrant only
  by accident of the current call graph - any future recursive or re-entrant use
  of `operator*` from within a multiplication would corrupt the accumulator.
- `Integer::pow(unsigned exponent)` (`integer.cpp:634-642`) has no budget: exponent
  growth is logarithmic in squarings but limb count is unbounded, so a huge exponent
  allocates without limit (contrast `interval.cpp`'s explicit `kPowExponentCap`).
- `Limbs::at`/`pop_back` abort on invariant violation (`integer.cpp:135-150`) - the
  house rule, and the file documents that callers validate bounds first; the
  ownership-vs-size dispatch fix (FIX-HANG) is already in place and is the model
  for other storage code.

**Proposal S-07 (scratch) + T-12 (pow budget) (P2, M).** Reuses S-07 (new, see
registry) and T-12 (existing).
- Before (`integer.cpp:263-285`):
  ```cpp
  static std::vector<Word> accumulators;  // shared scratch across multiplications
  accumulators.assign(a.size() + b.size(), 0u);
  ...
  Integer result(accumulators.size(), 0u);  // copy out of shared scratch
  ```
- After (sketch):
  ```cpp
  Integer mul_magnitude(const Limbs&, const Limbs&, Scratch&);  // caller-owned arena, no static
  Integer pow(unsigned exponent, ResourceBudget) const;  // T-12 cap on limbs/iterations
  ```
- Short-term impact: `mul_magnitude`/`to_decimal` take a local `Scratch` by reference;
  callers pass a stack-local instance, preserving the amortized-capacity benefit.
- Long-term impact: re-entrancy becomes structural, and `pow` joins the typed-cap
  family instead of being the one unbounded exponentiation in the core.
- Alternatives considered: `thread_local` scratch - rejected, the file's comments
  document the ESP32 pre-scheduler TLS crash that motivated `static`; a caller-owned
  arena avoids both traps.
- Risk: medium. `mul_magnitude` is on the hot path (`expand` benchmarks); a local
  arena must preserve the capacity-reuse property or the allocation regression the
  ALLOC-R3 work removed will return. Benchmark before and after.

## 17. `src/core/interval.cpp` (153 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): PARTIALLY IMPLEMENTED — STILL OPEN
> (T-17).** One sub-concern closed: `kPowExponentCap = 1024` now caps `pow` at
> `interval.cpp:96-99` (added in `604ed856`, the audit-remediation batch; the comment
> there cites the same ceiling discipline as `exact_power`/`integer_root`). The
> proposal itself is still open: there is no `IntervalResult` (grep: no hits), every
> operation still returns bare `std::optional` — `pow` at `interval.cpp:98-99`, `div`
> at `interval.cpp:113-119` (still `canon_rat_div(...).value_or(Rational{})` at
> `interval.cpp:118-119`, then the defensive `swap`), `sqrt` at `interval.cpp:125-128`
> (now delegating to `detail::exact_sqrt`, `interval.cpp:126-127`), `intersection` at
> `interval.cpp:143-146` — and `IntervalRefusal` (`interval.cpp:29-37`) is still never
> returned by any operation.

**What it does.** Exact closed interval arithmetic over `Rational`:
`RationalInterval::build` (rejects inverted pairs via `nullopt`), `add`/`neg`/`sub`,
`mul` by exact extrema products, `scale`, `pow` (repeated multiplication), `div` by
reciprocal of a zero-free interval, `sqrt` by exact perfect-square roots, and
`disjoint`/`overlaps`/`intersection`/`contains`. Soundness arguments are stated in
comments (monotonicity, bilinear extrema, order inversion).

**Concerns.**
- One `nullopt` conflates at least five distinct refusals: negative exponent,
  exponent over the 1024 cap (`interval.cpp:98-99`), divisor containing zero
  (`interval.cpp:113-115`), imperfect square root (`interval.cpp:125-131`), and
  empty intersection (`interval.cpp:138-144`). The `IntervalRefusal` enum and
  `interval_refusal_name` exist (`interval.cpp:19-27`) but the operations never
  return it, so callers that need "empty intersection" vs "too expensive" cannot
  distinguish them.
- `div` masks reciprocal failure: `canon_rat_div(Rational{1}, other.upper_)
  .value_or(Rational{})` (`interval.cpp:118-119`) substitutes zero on failure, then
  a defensive `swap` restores order - a failure becomes a wrong-but-ordered
  interval instead of a refusal.
- `kPowExponentCap = 1024` (`interval.cpp:96`) is a documented local cap, but it is
  the same magic-number pattern T-12 generalizes; `pow` loops `exponent` times with
  exact rationals whose numerators grow, so the cap is doing budget work without a
  budget type.

**Proposal T-17 - `IntervalResult` (P1, M).** New ID; see registry. Reuses T-12
and E-01 (cap exhaustion maps to `BudgetExhausted`, not `ResourceLimit`).
- Before (`interval.cpp:98-101, 113-119`):
  ```cpp
  std::optional<RationalInterval> RationalInterval::pow(long long exponent) const {
    if (exponent < 0 || exponent > kPowExponentCap) return std::nullopt;  // which reason?
  }
  reciprocal.lower_ = canon_rat_div(Rational{1}, other.upper_).value_or(Rational{});
  ```
- After (sketch, additive; `std::optional` methods kept as projections):
  ```cpp
  struct IntervalResult { std::optional<RationalInterval> value; IntervalRefusal refusal; };
  IntervalResult pow(long long exponent, ResourceBudget) const;  // NegativeExponent, OverBudget, ...
  // div: propagate canon_rat_div failure as ZeroInInterval instead of value_or(Rational{})
  ```
- Short-term impact: existing `optional` callers unchanged; `IntervalRefusal`
  becomes reachable from the operations that already name it.
- Long-term impact: "empty intersection" and "budget cut" stop sharing a sentinel,
  and the cap becomes a field in a budget instead of a file-local constant.
- Alternatives considered: extend `std::optional` with a parallel `last_refusal`
  global - rejected (mutable global, S-07); keep `nullopt` and document - rejected,
  that is the current state and the enum already exists unused.
- Risk: low-medium. `IntervalResult` construction must be `IntervalRefusal::Accepted`
  exactly when `value` is present; pin that invariant with an X-01 property test.

## 18. `src/core/machine_precision.cpp` (104 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (S-07).** Zero commits since
> the baseline; still 104 LOC. `power_table_lookup` still saturates at
> `machine_precision.cpp:33-37`, `g_machine_precision` is still the unguarded global at
> `machine_precision.cpp:49`, and `set_machine_precision` still rejects without a lock
> at `machine_precision.cpp:80-84`. No `try_set_machine_precision` /
> `machine_power_of_ten_checked` (grep: no hits).

**What it does.** Single point of machine-precision policy: exact decimal-powers
table (`kDecimalPowers`, exponents -30..18), `machine_precision_measure_binary64`
(measured from `numeric_limits<double>`), `machine_precision_from_ieee`,
global `machine_precision()`/`set_machine_precision()` accessors, and derived
helpers `machine_eps`, `machine_decimal_digits`, `machine_working_digits`,
`machine_default_tolerance` (4 digits below distinguishable resolution), and
`machine_power_of_ten`.

**Concerns.**
- Mutable global configuration: `MachinePrecision g_machine_precision` at namespace
  scope (`machine_precision.cpp:49`), mutated by `set_machine_precision`
  (`machine_precision.cpp:80-84`) with `reject` on degenerate config and no lock,
  under an explicit single-thread contract. Readers pay one struct load, which is
  the documented trade, but any future multi-threaded use inherits a data race by
  design.
- `power_table_lookup` silently saturates out-of-range exponents to [-30, 18]
  (`machine_precision.cpp:33-37`): `machine_power_of_ten(100)` returns `1e18` and
  `machine_default_tolerance` on a coarse machine silently clamps, instead of
  refusing or reporting a clamp. Saturation is the opposite of the house
  "absence over guess" rule for this policy.
- `machine_precision_from_ieee` rejects invalid formats via `reject`
  (`machine_precision.cpp:71-72`), so a caller that wants to probe a format cannot
  do so fallibly.

**Proposal S-07 - explicit precision contract (P2, M).** New ID; see registry.
- Before (`machine_precision.cpp:33-37, 80-84`):
  ```cpp
  double power_table_lookup(long long exponent) {
    if (exponent < kPowerExponentMin) exponent = kPowerExponentMin;  // silent clamp
    if (exponent > kPowerExponentMax) exponent = kPowerExponentMax;
    return kDecimalPowers[static_cast<std::size_t>(exponent - kPowerExponentMin)];
  }
  void set_machine_precision(MachinePrecision precision) { ... g_machine_precision = precision; }
  ```
- After (sketch):
  ```cpp
  struct MachinePrecisionConfig { MachinePrecision value; bool saturating; };  // clamp is opt-in
  Result<void> try_set_machine_precision(MachinePrecision);  // fallible probe, global kept
  // machine_power_of_ten_checked returns std::optional<double> for out-of-table exponents
  ```
- Short-term impact: existing `machine_power_of_ten` callers keep the saturating
  behavior; only new code opts into the checked form.
- Long-term impact: the single-thread global becomes an explicit, documented
  contract with a fallible probe, and saturation stops masquerading as exactness.
- Alternatives considered: make precision a passed-in context everywhere - rejected
  as the first increment, it touches every numeric consumer; the checked accessors
  are the incremental step.
- Risk: low. The power table and `derive_decimal_digits` are pure; only the
  saturation and setter paths change.

## 19. `src/core/node_invariants.cpp` (196 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (T-06).** Only a rename since
> the baseline (`hold_mode_is_typed` -> `hold_mode_is_rational_typed`, `cf6b3fac`);
> still 196 LOC. `invariant_violation` still returns the single generic
> `"invariante de no violada"` at `node_invariants.cpp:191-193`, there is no
> `InvariantReport`/`check_invariants` (grep: no hits), and the `RootOf` case still
> reads `ast_arg_at(expression, 1)` before the `arity == 2` check at
> `node_invariants.cpp:67-70`.

**What it does.** Post-hoc invariant verification for every `NodeIdentity`:
arity and child-shape rules per family/subtype (e.g. `Complex` arity 2, `Pow`
arity 2, `RootOf` index a non-negative rational, `Hold` mode a rational in
`HoldKind` range, `Derivative` orders a list of non-negative integers or
(variable, order) pairs, `Matrix` rectangular), exposed as
`node_invariants_hold` (bool, `true` for null) and `invariant_violation`
(`const char*` or `nullptr`).

**Concerns.**
- Invariants are checked after construction, not enforced by construction: every
  factory in `nodes.cpp`/`expression.cpp` can produce a node that only fails here,
  and the deserializer (`serialization.cpp:464`) is the only caller that gates on
  it. `Node` itself carries no invariant marker.
- `invariant_violation` returns one generic string, `"invariante de no violada"`
  (`node_invariants.cpp:191-193`), so a caller cannot tell which rule failed or
  which identity was involved.
- The `RootOf` case reads `ast_arg_at(expression, 1)` before checking `arity == 2`
  (`node_invariants.cpp:60-64`); this is safe only because `ast_arg_at` returns a
  null `Expression` out of range, an unstated precondition.
- The family/subtype switch duplicates C-05 dispatch and the leaf/property table
  in `node/node_properties.cpp` (the comment at `node_invariants.cpp:5-7` notes
  `NodeProperties` is used only as a boundary here).

**Proposal T-06 - `InvariantReport` (P1, M).** Reuses T-06 (gate report shape) and
X-06 (conformance property test).
- Before (`node_invariants.cpp:186-193`):
  ```cpp
  bool node_invariants_hold(const Expression& expression) {
    if (expression.is_null()) return true;
    return invariants_hold(expression);
  }
  const char* invariant_violation(const Expression& expression) {
    if (node_invariants_hold(expression)) return nullptr;
    return "invariante de no violada";
  }
  ```
- After (sketch, additive; `bool`/`const char*` kept as projections):
  ```cpp
  struct InvariantReport { bool holds; NodeIdentity identity; const char* rule; };
  InvariantReport check_invariants(const Expression&) const;  // first failing rule, not just bool
  // factories that can violate arity return Result<Expression> (S-04), invariants checked at build
  ```
- Short-term impact: `serialization.cpp` switches to the report; no factory changes
  yet.
- Long-term impact: "invariant failed" becomes debuggable, and the report is the
  natural input to a future construction-time gate.
- Alternatives considered: make `Node` unconstructible without invariants - rejected
  as the first increment, it is the S-04 builder redesign, not a report.
- Risk: medium. The `RootOf`/`Hold` cases depend on `ast_arg_at` null-safety; pin
  that precondition with an X-06 test before reordering the arity check.

## 20. `src/core/node/node_descriptor.cpp` (95 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): PARTIALLY IMPLEMENTED — STILL OPEN
> (X-06).** The core conformance test already existed before the baseline
> (`tests/core_node_descriptor_test.cpp`, `4027c47d`, 2026-12-26):
> `test_descritores_cobrem_todas_as_identidades` enumerates every family/subtype and
> checks `is_valid_properties`, `describe()` round-trip, `node_identity_name` and
> `getNodeProperties` agreement. Residual: the After sketch also required
> format/serialize agreement on the identity name — no such check exists in
> `tests/core_node_descriptor_test.cpp` or `tests/node_identity_intrafamiliar_test.cpp`
> (grep: no hits), and the fragile `Evaluatable * 2u - 1u` known-bits mask is still at
> `node/node_descriptor.cpp:63`. Production file: zero commits since the baseline,
> still 95 LOC.

**What it does.** Central `NodeDescriptor` registry: a function-local static
`DescriptorStore` builds one descriptor per valid identity from
`node_identity_name`/`getNodeProperties`/`is_reserved_identity`, `describe()`
returns a pointer by linear scan, `all_node_descriptors()` snapshots the registry,
and `is_valid_properties` checks a `NodeProperty` bitset against per-identity
rules (leaf-ness, `Numeric`, `HoldsArguments`, `HasBoundVars`, `HasChildren`,
`Commutative`/`Associative` restrictions, `Evaluatable` exclusions).

**Concerns.**
- `DescriptorStore` owns `std::vector<std::string> names` and sets each
  descriptor's `name` as a `std::string_view` into that vector (`node_descriptor.cpp:22-43`).
  This is safe only because the store is a function-local static never modified
  after construction and the contract is single-threaded; the lifetime coupling
  is real but undocumented at the `describe()` boundary, which returns raw
  pointers into the static store.
- `is_valid_properties` computes the known-bits mask as
  `(NodeProperty::Evaluatable * 2u - 1u)` (`node_descriptor.cpp:60`), which assumes
  `Evaluatable` is the highest flag and flags are contiguous from bit 0 - a fragile
  encoding assumption if a flag is inserted.
- `describe()` is a linear scan over all descriptors; fine at this scale, but the
  registry is built from `node_identity_count` and `is_valid`, so a mismatch
  between the registry and `node_properties.cpp` is only detectable by test
  (X-06), not by construction.

**Proposal X-06 - conformance property test (P1, M).** New ID; see registry.
- Before: no compile-time or test-time assertion that
  `is_valid_properties(id, getNodeProperties(id))` holds for every identity, or
  that `describe(id)` round-trips `node_identity_name(id)`.
- After (sketch, test only):
  ```cpp
  // X-06: for every NodeFamily f, every subtype s in [0, node_identity_count(f)):
  //   if is_constructible_identity({f, s}): check is_valid_properties(id, getNodeProperties(id));
  //   describe(id) != nullptr; format/serialize round-trip agrees on the identity name
  ```
- Short-term impact: none on production code.
- Long-term impact: the registry, property table, invariants, and formatter can
  no longer drift silently when a new subtype is added.
- Alternatives considered: replace the linear scan with a map - rejected, the
  count is small and the risk is drift, not speed.
- Risk: low, test-only; the `Evaluatable * 2 - 1` mask assumption is pinned by
  the test enumerating all flag combinations for at least one identity.

## 21. `src/core/node/node_identity.cpp` (205 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (C-05).** Zero commits since
> the baseline; still 205 LOC. No `NodeIdentityInfo`/`kNodeIdentityInfo` table exists
> (grep: no hits); `family_subtype_count` still repeats the family-to-`Count` switch at
> `node_identity.cpp:14-29`, `family_is_valid` still casts to `std::uint8_t` at
> `node_identity.cpp:36-39`, and the name/reserved switches below it are unchanged.

**What it does.** Pure `NodeIdentity` queries: family/subtype counts, name tables
(`node_family_name`, `node_subtype_name`, `node_identity_name`), validity
(`is_valid_family`, `is_valid_subtype`, `is_valid`), `is_reserved_identity`
(`SpecialFunction`, `Tensor`, all of `Quantum`), and
`is_constructible_identity` (`is_valid && !is_reserved`). It validates range
before any `static_cast` to a family enum.

**Concerns.**
- `family_subtype_count` repeats the family-to-`Count` mapping that
  `node_identity_name`/`is_reserved_identity` re-derive (`node_identity.cpp:14-29,
  60-130, 180-196`); adding a subtype means editing the count switch, the name
  switch, the reserved switch, and the property table in `node_properties.cpp`
  (C-05).
- `family_is_valid` casts `NodeFamily` to `std::uint8_t` and compares against
  `Count` (`node_identity.cpp:38-41`), which is correct only while the enum is
  byte-sized and contiguous; `subtype_in_range` documents that `subtype < count`
  excludes the `Count` sentinel, but the reasoning is in a comment, not a type.
- `node_family_name`/`node_subtype_name` return `"?"` for out-of-range inputs
  (C-06 convention); `family_of` dereferences `expression.type()` on a possibly
  null expression and relies on `type()`'s trap (see `node_identity.cpp:50-52`).

**Proposal C-05 - single dispatch table (P1, L).** New ID; see registry.
- Before (`node_identity.cpp:14-29`):
  ```cpp
  std::size_t family_subtype_count(NodeFamily family) {
    switch (family) {
      case NodeFamily::Numeric: return static_cast<std::size_t>(NumericNodeType::Count);
      case NodeFamily::Atomic: return static_cast<std::size_t>(AtomicNodeType::Count);
      /* ... 10 families, repeated in name and reserved switches below ... */
    }
  }
  ```
- After (sketch):
  ```cpp
  struct NodeIdentityInfo { NodeFamily family; const char* name; bool reserved;
                            NodeProperty properties; };  // one row per subtype, generated once
  constexpr std::array<NodeIdentityInfo, kIdentityCount> kNodeIdentityInfo = { ... };
  // counts, names, validity, reserved-ness, and properties all derive from this table
  ```
- Short-term impact: none until the table replaces one consumer at a time;
  `serialization.cpp` and `node_descriptor.cpp` are the first adopters.
- Long-term impact: adding a subtype becomes one table row plus a property test
  (X-06) instead of four switch edits; the `uint8_t` cast assumption disappears.
- Alternatives considered: generate the table from the enums with macros - rejected
  for this increment, a hand-written table with a `static_assert` on its size is
  auditable and matches the house style.
- Risk: medium-high. This is the highest-leverage and highest-touch proposal in
  the module; land it behind the X-06 conformance test, not before.

## 22. `src/core/node/node_properties.cpp` (186 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): PARTIALLY IMPLEMENTED — STILL OPEN
> (X-06).** Production file: zero commits since the baseline, still 186 LOC, and
> `getNodeProperties`/`hasProperty` (`node_properties.cpp:150-183`) are unchanged.
> The descriptor test (§20) now covers `getNodeProperties` agreement and
> `is_valid_properties` for every identity, but the exhaustive `hasProperty(id, flag)`
> agreement for *every* flag (including the unreachable `Count` case flagged here)
> is still only spot-checked in `test_propriedades_universais`
> (`tests/core_node_descriptor_test.cpp:100-129`), not enumerated.

**What it does.** Central `NodeProperty` table: one function per family
(`numeric_properties`, `atomic_properties`, `algebraic_properties`, ...), each
mapping a subtype to its flag set (`Numeric`, `HasChildren`, `Commutative`,
`Associative`, `Evaluatable`, `HasBoundVars`, `HoldsArguments`), with reserved
subtypes (`SpecialFunction`, `Tensor`, all `Quantum`) returning `None`.
`getNodeProperties` bounds-checks before dispatching and `hasProperty` tests one
flag.

**Concerns.**
- This is the one place the module already has a single source of truth, and the
  comments correctly note that "depends" cases become absence of flag. The risk is
  divergence with `node_invariants.cpp` (leaf/arity rules) and `node_descriptor.cpp`
  (`is_valid_properties`), which re-derive the same facts - only X-06 catches it.
- `getNodeProperties` checks `subtype >= node_identity_count(family)`
  (`node_properties.cpp:150-153`), which includes the `Count` sentinel in the
  count; the subsequent `switch` has a `case Count` that is unreachable, a sign
  the bound reasoning is subtle.
- `hasProperty` returns `false` for `NodeProperty::None` (`node_properties.cpp:184`),
  which is correct but makes "property is None" indistinguishable from "flag not
  set" at the call site.

**Proposal X-06 - property conformance test (P2, S).** Reuses X-06.
- Before: no test pins that every subtype's flags satisfy `is_valid_properties`
  or that `hasProperty(id, flag)` agrees with `getNodeProperties(id) & flag` for
  all flags, including the unreachable `Count` case.
- After (sketch, test only): enumerate all `(family, subtype)` pairs as in section
  20 and assert `is_valid_properties(id, getNodeProperties(id))` and the
  `hasProperty` agreement for every flag in the enum.
- Short-term impact: none on production code.
- Long-term impact: the property table becomes the tested single source that
  C-05 will eventually absorb.
- Alternatives considered: merge `node_properties.cpp` into `node_identity.cpp`
  now - rejected, that is the C-05 table work; a conformance test first is safer.
- Risk: low, test-only.

## 23. `src/core/nodes.cpp` (369 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (T-16).** Now 489 LOC
> (+120, `1478795b`: `validate_formula`/`cond_implies` at `nodes.cpp:294-413`, which
> use the existing `relation_kind_of`/`logic_op_of` accessors — not T-16). The T-16
> surface is untouched: `HoldKind` is still stored as a `Rational` child at
> `nodes.cpp:27-36`, `hold_kind_of` still masks malformed as `HoldKind::None` at
> `nodes.cpp:37-47`, `extended_kind_of` still defaults to `Indeterminate` at
> `nodes.cpp:112-115`, `bool_value_of` still defaults to `false` at `nodes.cpp:293-294`,
> `custom_function` still rejects reserved names at `nodes.cpp:143`, and `piecewise`
> still rejects odd pair counts at `nodes.cpp:186-188`. No `try_hold_kind` /
> `try_piecewise` (grep: no hits).

**What it does.** Factories for special node shapes that are partitioned out of
`expression.cpp`: `hold` (mode stored as a `Rational` literal child), `list`,
`rebuild`, `derivative_term`, `make_extended` and infinity/indeterminate sugars,
`custom_function`/`abstract_function`/`is_custom_function`, `inactive`,
`piecewise`, `apply_to_args`, relations (`make_relation`, `cond_*`), logical ops
(`cond_and`/`cond_or`/`cond_not`), `boolean_literal`, `make_sum`/`make_product`,
`integral_term`/`limit_term`, `series_term`, `matrix_node`, and `root_of`.

**Concerns.**
- Scalar payloads are encoded in other types: `HoldKind` is stored as a
  `Rational` node (`nodes.cpp:24-32`) and `hold_kind_of` re-decodes it with
  `fits_long_long` + range checks, returning `HoldKind::None` for any malformed
  value (`nodes.cpp:34-46`) - so "no hold mode" and "malformed hold mode" share
  a value. `extended_kind_of` returns `ExtendedKind::Indeterminate` for
  non-Extended nodes (`nodes.cpp:109-112`) and `bool_value_of` returns `false`
  for non-Boolean nodes (`nodes.cpp:290-292`), the same default-masking pattern
  as `Expression` accessors.
- `custom_function` rejects reserved/catalog names via `reject` (`nodes.cpp:150-160`)
  rather than a fallible factory, so a caller cannot probe a name; the
  `is_reserved_function_name` predicate exists for pre-checking, which is the
  "check then call" convention, not a value.
- `apply_to_args` calls `target.args()`, which aborts on a null `target`
  (`expression.cpp:735-737`); `piecewise` rejects odd pair counts via `reject`
  (`nodes.cpp:190-193`); `derivative_term` silently returns the function term
  itself when all orders are zero (`nodes.cpp:75-82`), a semantic shortcut that
  is documented but means `derivative_term(f, {0})` is not a `Derivative` node.

**Proposal T-16 - typed scalar payloads (P1, M).** New ID; see registry.
Reuses T-15 (fallible accessors).
- Before (`nodes.cpp:24-46`):
  ```cpp
  Expression hold(HoldKind kind, const std::vector<Expression>& arguments) {
    auto mode = new_node(identity_of(NumericNodeType::Rational));
    mode->numeric_value_ref() = NumericValue(static_cast<long long>(kind));  // enum as Rational
    ...
  }
  HoldKind hold_kind_of(const Expression& expression) {
    if (/* malformed */) return HoldKind::None;  // masks malformed
  }
  ```
- After (sketch, additive; `Hold` keeps its Rational child until the payload
  migration lands, then the child becomes a typed `HoldKind` payload field):
  ```cpp
  std::optional<HoldKind> try_hold_kind(const Expression&) const;  // nullopt == not Hold / malformed
  Result<Expression> try_piecewise(...);  // odd pair count is a refusal, not a trap
  // ExtendedKind / RelationKind / bool accessors gain try_* forms alongside the defaulting ones
  ```
- Short-term impact: `try_*` accessors land first; factories keep `reject` for
  invariant sites.
- Long-term impact: `HoldKind` stops being a `Rational` in disguise, and
  "malformed" stops sharing a value with "absent".
- Alternatives considered: validate in every factory and keep aborting accessors -
  rejected, it leaves the default-masking accessors in place for existing callers.
- Risk: medium. Changing the `Hold` child representation changes serialization
  and `node_invariants_hold` together; land T-16 with the S-04 builder, not alone.

## 24. `src/core/numeric_core.cpp` (393 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (E-02 + E-03).** Zero commits
> since the baseline; still 393 LOC. `numeric_origin_of` still derives origin from
> `is_machine()` at `numeric_core.cpp:35-37` (so `ArbitraryApproximation`, named at
> `numeric_core.cpp:30`, is still never returned), `numeric_accepts` still returns a
> `const char*` refusal at `numeric_core.cpp:164-170`, and `recognize_rational` still
> returns the default-constructed result on every invalid path at
> `numeric_core.cpp:310-325`. No `NumericAcceptance` (grep: no hits).

**What it does.** `NumericValue` facade over `std::variant<Rational, double>`:
kinds/origins naming, constructors from `int`/`long long`/`Rational`/`double`,
`kind()` derived from the variant, `to_rational`/`to_double` (the latter delegating
to the single `num_detail::rational_to_double`), `numeric_add`/`sub`/`mul`/`div`/
`neg` with exact-vs-machine promotion, `numeric_accepts` (long-long fit gate),
`numeric_from_expression`/`expression_from_numeric` boundaries, and
`recognize_rational` (continued fractions with machine-resolution floors).

**Concerns.**
- `numeric_origin_of` misclassifies: it returns `MachineApproximation` if
  `is_machine()`, otherwise `Exact` (`numeric_core.cpp:35-37`), so
  `NumericOrigin::ArbitraryApproximation` - a real enum value named at
  `numeric_core.cpp:25-30` - is never reported; a `Rational` built from an
  arbitrary-precision source reads as `Exact`.
- `numeric_accepts` returns a struct with a `bool accepted` plus a `const char*`
  refusal string (`numeric_core.cpp:164-170`), and `numeric_from_expression`
  returns a struct whose `value` is default-constructed when `refusal` is set
  (`numeric_core.cpp:180-260`) - callers must check `refusal` first or they read
  a default `NumericValue` as if it were a real conversion.
- `recognize_rational` returns the default-constructed `RationalRecognition` on
  every invalid path (non-finite input, `max_denominator < 1`, tolerance below
  machine resolution, magnitude above the working-digit ceiling,
  `numeric_core.cpp:310-325`) with only one path setting
  `machine_resolution_floor`; "no candidate found" and "invalid input" are the
  same value.

**Proposal E-02 + E-03 - typed refusal, stored origin (P1, M).** Reuses E-02
(typed reasons) and E-03 (one attempt-failure shape).
- Before (`numeric_core.cpp:35-37, 164-170`):
  ```cpp
  NumericOrigin numeric_origin_of(const NumericValue& value) {
    return value.is_machine() ? NumericOrigin::MachineApproximation : NumericOrigin::Exact;
  }  // ArbitraryApproximation never returned
  NumericFacadeBoundary numeric_accepts(const Rational& exact) {
    boundary.accepted = ...; boundary.refusal = boundary.accepted ? nullptr : "inteiro_fora_de_long_long";
  }
  ```
- After (sketch):
  ```cpp
  // variant gains a third alternative carrying origin, or a stored origin field beside the variant
  NumericOrigin numeric_origin_of(const NumericValue&) const;  // stored, not derived from is_machine()
  struct NumericAcceptance { std::optional<Rational> value; NumericRefusal refusal; };
  ```
- Short-term impact: `NumericRefusal` already exists for the expression boundary;
  `numeric_accepts` gains an `optional`-carrying form first.
- Long-term impact: origin stops being inferred from storage, and refusal stops
  being a string plus a default value.
- Alternatives considered: keep derivation and rename `ArbitraryApproximation`
  - rejected, the enum value is the honest vocabulary; store it.
- Risk: medium. `NumericValue` construction sites must pass origin; the variant
  change touches every `NumericValue` consumer, so land it behind a conformance
  test for `kind()`/`to_rational()`/`to_double()` round-trips.

## 25. `src/core/numeric_value.cpp` (17 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 17 LOC, still the single delegation to
> `text::format_fixed` with empty-string-on-failure at `numeric_value.cpp:11-15`.

**What it does.** Implements `Numeric::to_string(unsigned decimals)` by delegating
to `internal/text::format_fixed`; on failure it returns an empty `std::string`
instead of truncating silently, per the comment at `numeric_value.cpp:5-9`.

**No proposal.** This TU is a single delegating function whose failure policy
(empty string, never truncation) is documented and whose formatting rule lives
in `internal/text`, the single owner. Returning `std::optional<std::string>`
would be a header signature change with no caller evidence in this module, and
an empty string is already distinguishable from a real rendering of any number
(`format.cpp` treats empty as the out-of-range case and prints
`<numeric-fora-de-range>`).

## 26. `src/core/proof_origin.cpp` (20 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 20 LOC, exhaustive `proof_origin_name` switch unchanged at
> `proof_origin.cpp:25-36`.

**What it does.** `proof_origin_name(ProofOrigin)`: an exhaustive switch over the
seven `ProofOrigin` values (`Unverified`, `ExactComputation`,
`VerificationBySubstitution`, `RewritingProved`, `ExhaustiveEnumeration`,
`StructuralInduction`, `UserAssumed`) returning canonical string literals, with
`"?"` for out-of-enum values, per the append-only comment at `proof_origin.cpp:1-3`.

**No proposal.** The name table is complete, single-sourced, and append-only
disciplined; the `"?"` fallback is the documented convention for values outside
the enum (the same convention C-06 would tighten, but this TU is not where the
defect lives). The real proof-as-metadata problem - a result carrying
`VerificationBySubstitution` while only a residual gate ran - is a defect of
result structs and their publishers outside `src/core` (T-06/P-01), and changing
this name function alone would fix nothing. No proposal for this TU; P-01/T-06
apply to its consumers.

## 27. `src/core/rational_value.cpp` (97 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED (expanded, not
> changed in kind).** Now 132 LOC (+35, `6ebb9f7e` L-EXACT-SQRT): an additive public
> `exact_sqrt`/`exact_sqrt_report` face at `rational_value.cpp:68-102` delegating to
> the single internal `detail::exact_sqrt`, plus an `exact_sqrt_refusal_name` table
> (which keeps the `"?"` fallback at `rational_value.cpp:74`). The normalized-pair
> invariant and the single `reject` on a zero denominator are unchanged; no proposal
> is triggered by the new face (it is the delegation pattern this section already
> defended).

**What it does.** `Rational` as a normalized pair of `Integer`s: construction
normalizes once (denominator > 0, sign on numerator, `gcd` reduction, zero as
`0/1`) and then the value is immutable; predicates `is_zero`/`is_one`/
`is_negative`/`is_integer`/`sign`; exact cross-multiplication ordering; `igcd`
alias; `operator<<`; and `std::hash<Rational>`.

**No proposal.** This is the module's model value type: the invariant (reduced,
positive denominator, canonical zero) is enforced in the constructor
(`rational_value.cpp:55-78`), not by convention, and equality/ordering/hash all
derive from the normalized pair. The only abort channel (`denominator.is_zero()`
at `rational_value.cpp:58`) is the house `reject` rule for a value-type
invariant, consistent with `Integer`. A fallible factory would duplicate the
normalization logic; the correct increment, if needed, is a `try_rational`
factory in the header (owned by another agent), not a change to this TU.

## 28. `src/core/serialization.cpp` (484 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): PARTIALLY IMPLEMENTED — STILL OPEN
> (T-08 + S-04).** Now 523 LOC (+39 vs `0587f932`; +45 vs the `0b1b0750` snapshot).
> Landed: (a) the depth guard — `parse_node(parser, depth)` returns `nullopt` when
> `depth > internal::stack_budget_max_depth()` at `serialization.cpp:278-281`, recursing
> with `depth + 1` at `serialization.cpp:495`, so deep nesting no longer aborts in
> `push_operand`; (b) identifier escaping — `text::escape_name`/`decode_escaped_name`
> at `serialization.cpp:87, 109` and the quoted-payload `read_payload` at
> `serialization.cpp:206-230` (`8fb4b04c`). Still open: the two hand-synced
> `std::array<FnKind, 37>` tables are still duplicated at `serialization.cpp:24` and
> `serialization.cpp:38` (they grew together 29 -> 37 via manual edits in
> `33fd008d`, `a6758fd6`, `7534e4a4`; no `FN_KIND_REGISTRY`/`kFnKindCount`/
> `static_assert`, and `fn_kind_index` still returns the `all.size()` sentinel at
> `serialization.cpp:35`); `parse_identifier_payload` still constructs `Identifier`
> directly at `serialization.cpp:272` (over-length input still aborts in the
> `Identifier` constructor — no `try_identifier` fallible factory, grep: no hits);
> and `push_operand` is still called unguarded at `serialization.cpp:500`.

**What it does.** Structural serialization to a text format and its inverse:
`append_payload`/`append_node` write `family.subtype` plus payload tokens
(`r:`, `a:` hex bits, `e:`, `s:`/`c:` identifiers, `f:` FnKind index, `k:`
relation kind, `b:` boolean); `Parser` + `parse_node` read tokens, resolve
identities via `node_family_name`/`node_subtype_name`, build nodes with
`push_operand`, and gate the result on `node_invariants_hold`. Depth is
checked against `internal::stack_budget_max_depth()` (512) before descending.

**Concerns.**
- Two hand-synced `std::array<FnKind, 29>` tables, one in `fn_kind_index` and
  one in `fn_kind_from_index` (`serialization.cpp:21-51`), with the `29` as a
  magic number in both. Adding a `FnKind` requires editing both tables in the
  same commit; nothing fails at compile time if one is missed (T-08).
- The depth check is `depth > stack_budget_max_depth()` (`serialization.cpp:237`),
  i.e. `>`, not `>=`, so the effective maximum is 513 levels of `parse_node`
  recursion; whether that matches the construction budget is unstated.
- Untrusted input can still abort: `parse_identifier_payload` constructs
  `Identifier(body, origin)` (`serialization.cpp:230`), whose constructor
  `reject`s on over-length or user `'#'` names (`identifier.cpp:13-24`), and
  `parse_node` calls `push_operand` on children (`serialization.cpp:461`) which
  `reject_overflow`s past the depth budget. Both paths are reachable from
  `deserialize_expression`, whose contract is `std::nullopt`, never abort
  (S-04).
- `parse_node` resolves identities by linear scans over `node_identity_count`
  and name comparisons, duplicating the C-05 dispatch; `fn_kind_index` returns
  `all.size()` for an unknown kind, a sentinel that `append_payload` never
  checks before writing `f:<size>`.

**Proposal T-08 + S-04 (P0, S + M).** Reuses T-08 (FnKind registry) and S-04
(fallible construction boundary); the `Identifier` abort needs the T-15
fallible factory as a prerequisite.
- Before (`serialization.cpp:21-35`):
  ```cpp
  static constexpr std::array<FnKind, 29> all{ FnKind::None, FnKind::Sin, ... FnKind::Erfi };
  // ... and the identical array again in fn_kind_from_index
  ```
- After (sketch):
  ```cpp
  constexpr auto FN_KIND_REGISTRY = std::to_array<FnKind>({ ... });  // one registry
  static_assert(FN_KIND_REGISTRY.size() == kFnKindCount);
  std::size_t fn_kind_index(FnKind);  FnKind fn_kind_from_index(std::size_t);  // derived
  // parse_node: try_identifier(...) instead of Identifier(...); try_push_operand returning bool
  ```
- Short-term impact: indices are unchanged (append-only registry), so existing
  serialized forms round-trip; the `Identifier` fallback converts an abort to
  `nullopt` for malformed payloads.
- Long-term impact: adding a function kind becomes one registry edit plus a
  compile error if a view is missed; the deserializer's `nullopt` contract
  becomes structural rather than dependent on pre-validation.
- Alternatives considered: keep two tables and add a round-trip test for all
  kinds - accepted only as a stopgap (X-01); the registry is the T-08 end state.
- Risk: medium. `push_operand` is also the depth enforcer for every factory, so
  `try_push_operand` must preserve the `Node::depth` recomputation behavior
  exactly, or the X-01 depth property test must catch the regression.

## 29. `src/core/symbol.cpp` (14 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): NO-PROPOSAL CONFIRMED.** Zero commits
> since the baseline; still 14 LOC, `is_symbol`/`symbol_of` unchanged.

**What it does.** `is_symbol` (non-null `Atomic::Symbol` identity check) and
`symbol_of` (returns `symbol_identity()` for symbols, empty `Identifier`
otherwise).

**No proposal.** Two pure, null-guarded predicates that delegate to the single
`Expression::symbol_identity()` implementation. There is no state, dispatch
duplication, or failure channel; adding a `try_symbol_of` or a typed
`Symbol` wrapper here would duplicate `Expression`'s own accessors and change
nothing about the data model.

## 30. `src/core/trap.cpp` (42 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): STILL OPEN (S-04 + E-02).** Zero commits
> since the baseline; still 42 LOC. `trap` still takes an untyped `int kind` (0/1) at
> `trap.cpp:17-30`, and `reject`/`reject_overflow` are unchanged at `trap.cpp:34-41`.
> No `TrapKind` enum (grep: no hits). (The `serialization.cpp` depth guard at
> `serialization.cpp:278-281` is an S-04-adjacent mitigation; it does not change this
> TU or the shared abort channel.)

**What it does.** The single abort entry point: internal `trap(context, kind)`
(0 = malformed parameter, 1 = overflow) honoring an optional compile-time
`SYMMATH_TRAP` hook and otherwise calling `std::abort()`; public `reject`
(`const char*` and `std::string_view` overloads) and `reject_overflow`.

**Concerns.**
- The `kind` is an untyped `int` (0/1) rather than an enum, and the hook
  receives only `(context, kind)` - no typed reason, no module, no invariant
  identifier - so a `SYMMATH_TRAP` platform implementation cannot distinguish
  "programming invariant" from "bad user input" except by parsing the string.
- `reject(std::string_view)` passes `context.data()` to `trap`
  (`trap.cpp:29-32`); the comment says the hook receives "only the static
  prefix", but a caller passing a temporary `std::string` (as
  `expression.cpp:406` does with `reject(std::string(...) + ...)`) hands the
  hook a pointer to a temporary that lives only until the end of the `reject`
  call - safe today only because `trap` aborts immediately after the hook.
- The boundary between "invariant violation, abort" and "bad input, refusal"
  is a comment convention (`trap.cpp:18-23`), not a type: `Identifier`
  construction, `push_operand`, payload `*_ref()`, and `head()` all use the
  same channel as genuinely untrusted-input paths (S-04).

**Proposal S-04 + E-02 (P1, M).** Reuses S-04 (fallible construction boundary)
and E-02 (typed reasons).
- Before (`trap.cpp:24-40`):
  ```cpp
  void reject(const char* context) { trap(context, 0); }
  void reject(std::string_view context) { trap(context.data(), 0); }
  void reject_overflow(const char* context) { trap(context, 1); }
  ```
- After (sketch):
  ```cpp
  enum class TrapKind { Invariant, Overflow, InvalidArgument };  // replaces int 0/1
  void reject(TrapKind, std::string_view);  // hook receives the kind, not a parsed string
  // untrusted-input paths use try_* factories (T-15/T-16) and never reach reject
  ```
- Short-term impact: the `int` kind becomes an enum with the same two values
  plus `InvalidArgument`; existing `reject` call sites are unchanged.
- Long-term impact: the abort channel becomes auditable (which invariants
  exist, which are user-input), and the deserializer/formatter increments
  (S-04, T-15) stop being blocked by the shared channel.
- Alternatives considered: exceptions for user input - rejected, the house
  rule is exception-free everywhere; keep `int` and add a comment - rejected,
  that is the current state.
- Risk: low for the enum rename; medium for the fallible-factory migration,
  which is the S-04 work, not this TU's.

## 31. `src/core/format.cpp` (938 LOC)

> **Revalidação 28/dez/2026 (HEAD `bb67dd42`): PARTIALLY IMPLEMENTED — STILL OPEN
> (C-06).** Now 930 LOC (−8). The live crash is closed: `predicate_label` now delegates
> to the single `predicate_kind_name` at `format.cpp:539`, `dump_assumption_args`
> handles `PredicateKind::FunctionOf` at `format.cpp:577-581` (plus `Complex` /
> `Imaginary` / `Negative` / `Nonnegative` at `format.cpp:569-573`), so
> `format(Assumption{FunctionOf})` no longer aborts. Also landed: `dump_name` escaping
> via `text::escape_name` at `format.cpp:50` (used at `format.cpp:345, 386`;
> `8fb4b04c`, L-CORE-DEC). Still open: `format(const Assumptions&)` still deduplicates
> by splitting the rendered string on `" , "` at `format.cpp:874-903`, `dump` is still
> recursive with no depth budget (`format.cpp:299` onward), and
> `try_format_nonzero_inequality` still calls `factor()` at `format.cpp:13, 815`.

**What it does.** The only AST-to-text unit: a recursive `dump` that renders
nodes as a stable prefix dump (with special cases for `Complex` notation,
`Hold`/`Inactive`, `Integral` as `intg`, `Piecewise`, relations, and booleans),
`format(Expression)`, `format_into` (measure-then-copy, no partial writes),
assumption formatting (`predicate_label`, `dump_assumption_args`,
`try_format_nonzero_inequality` which factors a `nonzero(P)` subject and prints
distinct roots as `s != root`), `format(Assumptions)` deduplication, `join`,
and `operator<<`.

**Concerns.**
- `PredicateKind::FunctionOf` is not rendered at all: `predicate_label` has an
  empty `case PredicateKind::FunctionOf: ;` (`format.cpp:545`) that falls
  through to `SYMMATH_UNREACHABLE`, and `dump_assumption_args` has the same
  empty case (`format.cpp:600`). `format(Assumption{FunctionOf})` therefore
  aborts via the unreachable handler instead of printing - a live crash path
  for a factory (`assumptions.cpp:271-280`) that this module itself defines.
- `format(Assumptions)` deduplicates by splitting the *rendered string* on
  `", "` (`format.cpp:880-900`), relying on the convention that assumption
  dumps use `,` without a space except as list separators. A future dump that
  emits `", "` inside a term would be silently split and deduped wrongly;
  the dedup is over presentation, not over assumptions.
- Presentation does algebra: `try_format_nonzero_inequality` calls
  `factor()` from `symmath/algebra/factor.hpp` (`format.cpp:608-740`) to
  expand `nonzero(P)` into root inequalities. The comment states this is
  presentation only, but the formatter now depends on the algebra engine and
  its cost, and a formatting call can do factorization work.
- `dump` is recursive without a depth budget, unlike `serialization.cpp` and
  `expression.cpp`'s teardown; `dump_complex_node` and `dump_two_operand_call`
  duplicate the "arity over 2 is a named rejection" logic in several places.
- `format()` doubling as a sort/identity key elsewhere (C-01) is a caller
  concern, but this TU's `format(Assumptions)` string-splitting dedup shows
  the same stringly-typed identity pattern inside the core itself.

**Proposal C-06 (P1, S).** New ID; see registry. Reuses C-01 (single
canonicalization entry; `format` is presentation only).
- Before (`format.cpp:528-549`):
  ```cpp
  const char* predicate_label(PredicateKind kind) {
    ...
    case PredicateKind::FunctionOf: ;  // empty: falls through
  }
  SYMMATH_UNREACHABLE("predicate_kind");  // format(FunctionOf) aborts
  ```
- After (sketch):
  ```cpp
  case PredicateKind::FunctionOf: return "function_of";  // mirror assumptions.cpp:30
  // dump_assumption_args: subject + ',' + variable (lhs), mirroring has_function_of
  // format(Assumptions): dedupe on structured Assumption identity, not on rendered ", " tokens
  ```
- Short-term impact: `FunctionOf` prints instead of aborting; existing
  assumption renders are unchanged.
- Long-term impact: presentation tables become total by construction (X-06
  enumerates every `PredicateKind` and `NodeIdentity`), and `format` stops
  being an identity mechanism.
- Alternatives considered: keep string-splitting dedup and document the
  `", "` convention - rejected, it is the same stringly-typed identity the
  module is removing elsewhere; move `try_format_nonzero_inequality` to
  algebra - accepted as a follow-up, but the totality fix lands first.
- Risk: low for the label fix; medium for the structured dedup, which changes
  `format(Assumptions)` output ordering only when duplicate root inequalities
  arise from distinct assumptions (the case the current code handles).

---

## Summary of reuse vs new

Reused (from the three catalogue docs): T-03, T-06, T-08, T-09, T-10, T-12,
C-01, C-04, P-01, P-03, S-04, E-01, E-02, E-03, X-01, X-03 (via X-01/S-07
discussions), X-04 (serialization depth fuzzing). New, registered above and
in the tracker: T-13, T-14, T-15, T-16, T-17, C-05, C-06, P-04, S-06, S-07,
S-08, X-06. No other new IDs are introduced by this module doc.

---

## Revalidação 28/dez/2026 — resumo (HEAD `bb67dd42`, appended only)

Revalidated: all 31 per-file sections, all 23 proposal blocks (21 unique IDs:
T-13, T-14, C-04, P-04, T-15, E-01, E-02, X-01, C-05, S-06, S-08, S-07, T-12,
T-17, T-06, X-06, T-16, E-03, T-08, S-04, C-06), all 8 No-proposal sections, and
the cross-cutting finding. **Counts: fully IMPLEMENTED 0; PARTIALLY IMPLEMENTED —
STILL OPEN 6 blocks (§10 X-01, §17 T-17, §20 X-06, §22 X-06, §28 T-08+S-04,
§31 C-06); STILL OPEN with no material change 17 blocks; fully SUPERSEDED/OBSOLETE
0 proposals; NO-PROPOSAL CONFIRMED 8/8.** The 21 `src/core` files with zero
commits since the baseline are the reason most markers are untouched: the
19 implementation / 17 arbitration batches since the baseline landed almost
entirely outside `src/core` (algebra/calculus/solver/internal) or in the 10
changed `src/core` files only in adjacent concerns (see the header note).

**Still-open proposals with current `file:line` evidence** (partial blocks first,
residual = what is still missing):

- §10 X-01 (partial): signed face landed `gaussian_value.cpp:77-85` (`3809eea5`);
  generated property test still missing — `tests/gaussian_foundation_test.cpp:127-137`
  are fixed examples only.
- §17 T-17 (partial): `kPowExponentCap` at `interval.cpp:96-99`; no `IntervalResult`,
  `div` still `value_or(Rational{})` at `interval.cpp:118-119`, all operations still
  bare `std::optional` (`interval.cpp:98, 113, 125, 143`).
- §20 X-06 (partial): descriptor coverage at `tests/core_node_descriptor_test.cpp`
  (`4027c47d`, pre-baseline); format/serialize agreement and the
  `Evaluatable * 2u - 1u` mask at `node/node_descriptor.cpp:63` still open.
- §22 X-06 (partial): exhaustive `hasProperty` agreement for every flag still only
  spot-checked at `tests/core_node_descriptor_test.cpp:100-129`.
- §28 T-08+S-04 (partial): depth guard `serialization.cpp:278-281` and escaping
  `serialization.cpp:87, 109` landed; duplicated `array<FnKind, 37>` at
  `serialization.cpp:24, 38`, direct `Identifier(...)` at `serialization.cpp:272`,
  unguarded `push_operand` at `serialization.cpp:500` still open.
- §31 C-06 (partial): `FunctionOf` crash closed (`format.cpp:539, 577-581`); string-split
  dedup at `format.cpp:874-903`, unbounded `dump` recursion at `format.cpp:299`, and
  `factor()` in `try_format_nonzero_inequality` at `format.cpp:13, 815` still open.
- §1 T-14: `complexity.cpp:20-36` alias/sentinels, recursive footprint
  `complexity.cpp:74-170` — no `CostVerdict`/`FootprintReport`.
- §2 T-13: `bool` queries `assumptions.cpp:72-110`, bare `greater`/`less`/`equal`
  `assumptions.cpp:3180-3205` — no `AssumptionVerdict`.
- §3 C-04: constructors `attributes.cpp:48-52` store as given — no normalize.
- §5 P-04: `bool equivalent` `equivalence.cpp:250-276`, shared `CanonBudget`
  `equivalence.cpp:203-210` — no `EquivalenceVerdict`.
- §6 T-15: aborting `*_ref()` `expression.cpp:413-471`, defaults
  `expression.cpp:684-697` — no `try_*` payload accessors.
- §7 E-01: four-value `FailureKind` `include/symmath/core/failure.hpp:38-43`,
  `"?"` at `failure.cpp:13` — no `BudgetExhausted`/`NotProven`/`Incomplete`.
- §8 E-02: string lookup `failure_matrix.cpp:60-65`, 256-byte `line_of`
  `failure_matrix.cpp:37-50` — no typed key.
- §11 T-15+C-05 (head): `reject` on null `head.cpp:65`, fabricated defaults
  `head.cpp:30-36` — no `try_head`.
- §13 S-06: unchecked `counter_ + 1` `identifier_generator.cpp:31-33` — no `try_advance`.
- §14 S-08: `src/core/identifier.hpp` still 0 bytes — not deleted.
- §16 S-07+T-12: statics `integer.cpp:263, 666-667`, unbounded `pow`
  `integer.cpp:634-642` — no caller-owned scratch/budget.
- §18 S-07: saturating `power_table_lookup` `machine_precision.cpp:33-37`, global
  `machine_precision.cpp:49, 80-84` — no checked setter.
- §19 T-06: generic `"invariante de no violada"` `node_invariants.cpp:191-193` —
  no `InvariantReport`.
- §21 C-05: `family_subtype_count` switch `node_identity.cpp:14-29`, `uint8_t` cast
  `node_identity.cpp:36-39` — no single dispatch table.
- §23 T-16: `Rational`-encoded `HoldKind` `nodes.cpp:27-36`, `None`-masking
  `hold_kind_of` `nodes.cpp:37-47`, `reject` factories `nodes.cpp:143, 186-188` —
  no `try_*` accessors.
- §24 E-02+E-03: derived origin `numeric_core.cpp:35-37`, string refusal
  `numeric_core.cpp:164-170`, default `recognize_rational` `numeric_core.cpp:310-325`.
- §30 S-04+E-02: untyped `int kind` `trap.cpp:17-30`, `reject` overloads
  `trap.cpp:34-41` — no `TrapKind`.

No new proposal IDs were introduced by this revalidation; the 21 files with zero
commits since the baseline and the 8 confirmed No-proposal sections are unchanged
in substance from the original analysis.


