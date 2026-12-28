# Module: `src/internal/`

HEAD `59689ed4` — 2026-12-28 (branch `v2`). 40 still-open proposal blocks.

Implemented items removed: the move-only `BudgetLease` owning `CanonBudget` slices and the `node_build` depth guard landed in `f9c40e04`; only the still-open remainder below remains.

### §1 — `src/internal/ast_args.cpp`

- **Proposal:** T-21 + C-07
- **Evidence:** `ast_args.cpp:153`, `ast_args.cpp:343`, `ast_args.cpp:471`, `ast_args.cpp:516`; `power_rules.cpp:111-114`.
- **Before:** `std::optional<int> finite_real_sign(...)` under an unchecked precondition, beside `bool is_finite_real_term(...)`; duplicate `binder_of`.
- **After:** `struct RealSignVerdict { enum Kind { ProvenZero, ProvenNegative, ProvenPositive, Unknown } kind; };` `RealSignVerdict real_sign(const Expression&);` with `is_finite_real_term` kept thin; binder lookup delegated to `binders.hpp` (C-07 visitor replaces the per-file switches).
- **Priority / effort:** P1 / M

### §2 — `src/internal/ast_args.hpp`

- **Proposal:** T-21
- **Evidence:** `ast_args.hpp:154-156`.
- **Before:** `std::optional<int> finite_real_sign(...)` with a precondition note.
- **After:** Declare `RealSignVerdict real_sign(const Expression&)` alongside the retained `is_finite_real_term`; `finite_real_sign` becomes a deprecated forwarding wrapper for one release.
- **Priority / effort:** P1 / M

### §3 — `src/internal/atom_intern.hpp`

- **Proposal:** T-19
- **Evidence:** `atom_intern.hpp:52-58`, `atom_intern.hpp:99`; `poly_canon.cpp:1804-1805`.
- **Before:** `AtomId atom_intern(std::string_view)` → `AtomInterner::global()`.
- **After:** `struct AtomRegistry { ... };` owned by the caller (typically a `CanonBudget` scope or a test fixture); free functions take `AtomRegistry&`. The global becomes a thin `process_registry()` shim for the embedder profile, deleted once callers migrate.
- **Priority / effort:** P1 / L

### §4 — `src/internal/binders.hpp`

- **Proposal:** C-07
- **Evidence:** `binders.hpp:21`, `binders.hpp:152`; `ast_args.cpp:343`.
- **Before:** Exhaustive switch, `BinderInfo& out` out-parameter.
- **After:** A `KindVisitor` table keyed by `NodeIdentity` with one entry per binder shape; `calculus_binder` returns `std::optional<BinderInfo>`; `ast_args.cpp`'s `binder_of` is deleted and calls it.
- **Priority / effort:** P1 / M

### §5 — `src/internal/canon_flat_map.hpp`

- **Proposal:** S-04 + X-07
- **Evidence:** `canon_flat_map.hpp:292-304`, `canon_flat_map.hpp:372`.
- **Before:** `Value& at(...) { if (found == end()) reject(...); }`.
- **After:** `std::optional<const Value&> try_at(...)` for lookups and a fallible builder path for `CanonPoly` construction; `raw()` becomes `const`-only, with a named `insert_sorted` as the only mutator.
- **Priority / effort:** P1 / M

### §6 — `src/internal/complex_rules.cpp`

- **Proposal:** T-20 + C-07
- **Evidence:** `complex_rules.cpp:129-132`, `complex_rules.cpp:121-122`.
- **Before:** `complex_factor->args()` / `gauss_of(*complex_factors[0])` via the `gauss_rat` pair API; family/subtype switch at `:41-225`.
- **After:** `GaussianRational::from_expression(...)` from the single T-20 owner, arity via `ast_arg_count`, and the family/subtype switch replaced by a C-07 dispatch on `Add` / `Mul` only.
- **Priority / effort:** P1 / M

### §8 — `src/internal/conditional_rules.cpp`

- **Proposal:** T-06 + E-02
- **Evidence:** `conditional_rules.cpp:245`, `conditional_rules.cpp:185-242`.
- **Before:** Empty `case` arms falling to `default: return inverse_composition_rule(...)`.
- **After:** Exhaustive `switch` over the five kinds actually handled (`Log`, `Exp`, `Sin`, `Cos`, plus the three inverse compositions via table lookup by `fn_kind()`), with `default: return std::nullopt` and a `GateReport` recording which hypothesis gate failed.
- **Priority / effort:** P1 / M

### §10 — `src/internal/dense_rat_poly.cpp`

- **Proposal:** T-04 + P-05
- **Evidence:** `dense_rat_poly.cpp:57`, `dense_rat_poly.cpp:144-197`; `dense_rat_poly.hpp:61-63`.
- **Before:** Unchecked `ruffini_deflate`, and `:84-94` setting `result.aborted = true` with no reason.
- **After:** `Polynomial<Rational>` (T-04) makes "non-empty => leading != 0" structural and `deflate(root)` returns `CanonResult<Polynomial>` with `CanonRefusal::NotARoot` / `BudgetExhausted` (P-05); `poly_gcd_monic` is rewritten on `poly_divrem_dense`.
- **Priority / effort:** P1 / M

### §11 — `src/internal/dense_rat_poly.hpp`

- **Proposal:** T-04
- **Evidence:** `dense_rat_poly.hpp:23`.
- **Before:** `using Dense = std::vector<Rational>;`
- **After:** `class Polynomial { std::vector<Rational> coeffs_; ... }` with `degree()`, `leading()`, `deflate() -> CanonResult<Polynomial>`, keeping `Dense` as the storage type at the boundary.
- **Priority / effort:** P1 / M

### §13 — `src/internal/exp_rules.cpp`

- **Proposal:** T-03
- **Evidence:** `exp_rules.cpp:58`, `exp_rules.cpp:35-37`, `exp_rules.cpp:28`.
- **Before:** Pairwise `expr_equal` fusion loop at `:44-82`.
- **After:** Collect into a `DistinctSet<ExpTerm>` keyed by `CanonicalKey` (T-03); budget spend per term added, not per factor.
- **Priority / effort:** P2 / M

### §17 — `src/internal/fn_catalog.cpp`

- **Proposal:** T-08
- **Evidence:** `fn_catalog.cpp:19`, `fn_catalog.cpp:75-78`.
- **Before:** `const FnSpec kTable[] = { ... };` scanned linearly, no size assertion.
- **After:** `constexpr auto kFnCatalog = std::to_array<FnSpec>({...})` with `static_assert(kFnCatalog.size() == kFnKindCount)` and a derived `fn_kind_index()`; a test asserts every row's `derivative != None` implies a builder case exists.
- **Priority / effort:** P0 / S

### §18 — `src/internal/fn_catalog.hpp`

- **Proposal:** T-08
- **Evidence:** `fn_catalog.hpp:80`, `fn_catalog.hpp:111`.
- **Before:** Flat `FnSpec` + `std::optional<FnSpec> fn_spec(FnKind)`.
- **After:** Keep `FnSpec` for compatibility, add `static_assert`-checked registry (§17) and a `FnSpec` validation function used by tests (X-07); `fn_spec` gains a `FnKind` completeness query.
- **Priority / effort:** P0 / S

### §19 — `src/internal/free_symbols.hpp`

- **Proposal:** C-07 + X-01
- **Evidence:** `free_symbols.hpp:22`, `free_symbols.hpp:40-140`, `free_symbols.hpp:142-159`.
- **Before:** `id_in` linear scans inside `collect_free_into`.
- **After:** A C-07 dispatch table (only Symbol/Lambda/RootOf/calculus cases listed) with a `BoundSet` (T-03 `DistinctSet<Identifier>`); binder handling moves into the same dispatch via `binders.hpp`.
- **Priority / effort:** P1 / M

### §20 — `src/internal/gauss_detail.cpp`

- **Proposal:** T-20
- **Evidence:** `gauss_detail.cpp:82-91`, `gauss_detail.cpp:59-67`.
- **Before:** `std::optional<Gauss> gauss_pow(...)` that always succeeds.
- **After:** One `GaussianRational` owner (T-20) with `pow(unsigned)` returning `GaussianRational` directly and `inv()` returning `CanonResult<...>` (`CanonRefusal::ZeroDivisor`); `gauss_detail` becomes a thin alias during migration.
- **Priority / effort:** P1 / M

### §21 — `src/internal/gauss_detail.hpp`

- **Proposal:** T-20
- **Evidence:** `gauss_detail.hpp:24-27`.
- **Before:** `struct Gauss { Rational re; Rational im; };` with public fields.
- **After:** `GaussianRational` with private fields, factories `from_pair` / `from_rational` / `imaginary`, and value semantics; `Gauss` remains as a using-alias for one migration step.
- **Priority / effort:** P1 / M

### §22 — `src/internal/gauss_rat.hpp`

- **Proposal:** T-20
- **Evidence:** `gauss_rat.hpp:53`, `gauss_rat.hpp:48-56`.
- **Before:** Depth-8 magic cap, `expr.args()` walk at `:32-68`.
- **After:** `GaussianRational::try_from_expression(expr, CanonBudget&)` over the single owner; `GaussRat` / `gauss_of` become forwarding wrappers, then are deleted.
- **Priority / effort:** P1 / M

### §24 — `src/internal/input_guards.cpp`

- **Proposal:** E-02 + S-04
- **Evidence:** `input_guards.cpp:40-51`, `input_guards.cpp:24-34`.
- **Before:** `if (expression.is_null()) reject(what);`
- **After:** Fallible `try_non_null` / `try_symbol` returning `CanonResult<...>` with a typed `InputRefusal`; `require_*` remain as internal-invariant-only wrappers that assert the input came from the library, not the caller.
- **Priority / effort:** P1 / S

### §26 — `src/internal/iterate.hpp`

- **Proposal:** E-03 + T-03
- **Evidence:** `iterate.hpp:68-82`.
- **Before:** Linear `seen` scan, `IterateStatus` only at `:74-89`.
- **After:** `DistinctSet<Expression>` (CanonicalKey) for cycle history and an `AttemptResult<Expression>` (E-03) carrying `GateReport` for the ceiling that fired.
- **Priority / effort:** P2 / M

### §27 — `src/internal/linear_form.cpp`

- **Proposal:** T-12
- **Evidence:** `linear_form.cpp:35`.
- **Before:** `if (depth > 32u) return std::nullopt;`
- **After:** A named `kLinearFormDepthBudget` (or a `CanonBudget&` parameter matching `poly_canon`); `decompose` returns a typed refusal for degree-overflow vs depth-overflow.
- **Priority / effort:** P2 / S

### §29 — `src/internal/node_build.cpp`

- **Proposal:** S-04
- **Evidence:** `node_build.cpp:55-65`, `node_build.cpp:73-75`, `node_build.cpp:107`.
- **Before:** `void push_operand(...)` that `reject()`s / `reject_overflow()`s and mutates `node->depth`.
- **After:** A `NodeBuilder` owning depth, recomputed in `commit()`, returning `CanonResult<NodePtr, BuildRefusal>` (`DepthExceeded`, `NullOperand`); `push_operand` becomes a checked internal helper that the builder calls.
- **Priority / effort:** P0 / M

### §30 — `src/internal/node_build.hpp`

- **Proposal:** S-04
- **Evidence:** `node_build.hpp:27-28`.
- **Before:** `void note_child_depth(MutableNode, const Expression&);` as a public-to-`src/` helper.
- **After:** `NodeBuilder` declared here (S-04); `note_child_depth` becomes a private builder method, and `rebuild_node` returns `CanonResult<NodePtr>`.
- **Priority / effort:** P0 / M

### §31 — `src/internal/nonzero_canon.cpp`

- **Proposal:** T-18 + E-06
- **Evidence:** `nonzero_canon.cpp:19`, `nonzero_canon.cpp:63-67`.
- **Before:** `return full_simplify(exponent).try_rational();`
- **After:** `exact_rational_exponent` takes a `CanonBudget&` and returns `CanonResult<Rational, CanonRefusal>`; `nonzero_item` is removed in favour of `nonzero_canonical`, or marked internal-only with a comment stating the only callers that may bypass.
- **Priority / effort:** P1 / M

### §33 — `src/internal/notable_angles.cpp`

- **Proposal:** X-07
- **Evidence:** `notable_angles.cpp:132`, `notable_angles.cpp:155`, `notable_angles.cpp:40`.
- **Before:** Linear scans over `kMagRows` / `kRawRows`, no completeness test.
- **After:** Property test enumerating every `MagRow` / `RawRow` / mark and asserting `inverse_value_rule` / `pi_special_value_rule` round-trips it; a `NotableCompleteness` test pinning the deliberate absences (radical sixths) as named refusals.
- **Priority / effort:** P2 / S

### §35 — `src/internal/poly_canon.cpp`

- **Proposal:** T-18 + E-06 + T-19
- **Evidence:** `poly_canon.cpp:671`; `poly_canon.cpp:58`, `poly_canon.cpp:357`, `poly_canon.cpp:123`.
- **Before:** `std::optional<CanonPoly> canon_polynomial(...)` returning `std::nullopt` for domain, budget, and depth failures alike.
- **After:** `CanonResult<T> { std::optional<T> value; CanonRefusal refusal; }` with `CanonRefusal { None, NonPolynomializable, BudgetExhausted, DepthExceeded, ExponentCap, HypothesisMissing }` (E-06); atom derivation takes an `AtomRegistry&` (T-19) and `merge_scratch` becomes a parameter-local buffer; the private `rat_*` names are deleted in favour of `canon_rat_*`.
- **Priority / effort:** P0 / L

### §36 — `src/internal/poly_canon.hpp`

- **Proposal:** T-18
- **Evidence:** `poly_canon.hpp:490-494`.
- **Before:** `struct CanonRatForm { CanonPoly num; CanonPoly den; };` with public fields.
- **After:** Declare `CanonResult` here (T-18); `CanonRatForm` gains a factory `CanonRatForm::from(num, den)` that rejects a zero denominator (or a `den` invariant asserted in the constructor).
- **Priority / effort:** P1 / M

### §37 — `src/internal/poly_divrem.hpp`

- **Proposal:** S-09
- **Evidence:** `poly_divrem.hpp:40-44`, `poly_divrem.hpp:50`, `poly_divrem.hpp:56`, `poly_divrem.hpp:60`, `poly_divrem.hpp:62`.
- **Before:** `std::optional<std::pair<...>> poly_divrem_dense(a, b, div, sub, mul, is_zero, zero)`.
- **After:** Add an optional budget callback parameter (`std::function<bool()> spend` or a `CanonBudget*`), returning `CanonRefusal::BudgetExhausted` instead of bare `nullopt`.
- **Priority / effort:** P2 / S

### §38 — `src/internal/positivity.hpp`

- **Proposal:** T-21
- **Evidence:** `positivity.hpp:32`, `positivity.hpp:46-49`.
- **Before:** `inline bool provably_positive_core(const Expression&)`.
- **After:** `RealSignVerdict provably_positive(const Expression&, const Assumptions&)` (T-21) returning `ProvenPositive` / `ProvenNegative` / `ProvenZero` / `Unknown`, with the `exp(u)` extension as an explicit `SignPolicy` parameter instead of a caller-side add-on.
- **Priority / effort:** P1 / M

### §39 — `src/internal/power_rules.cpp`

- **Proposal:** T-09 + T-21 + C-07
- **Evidence:** `power_rules.cpp:102-107`, `power_rules.cpp:111-114`, `power_rules.cpp:33-185`.
- **Before:** `if (exp_zero && !base_rat->is_zero()) return number(1);`
- **After:** `PowerClass classify_power(base, exponent)` (T-09) returning `ZeroBaseZeroExponent` / `NonZeroBaseZeroExponent` / ...; the `a^0` fold fires only for `NonZeroBaseZeroExponent` under a `Nonzero` hypothesis, and the finite-real check is one `real_sign` call (T-21).
- **Priority / effort:** P1 / M

### §41 — `src/internal/rat_detail.cpp`

- **Proposal:** E-02 + T-12 + X-01
- **Evidence:** `rat_detail.cpp:296-298`, `rat_detail.cpp:352`, `rat_detail.cpp:353`, `rat_detail.cpp:367`, `rat_detail.cpp:208`.
- **Before:** `return canon_rat_div(value, Rational(2)).value_or(value);`
- **After:** `rat_half` uses the (infallible-for-2) division directly; `ExactGauss` carries a typed `GaussVerdict` (`ProvenConsistent` / `ProvenInconsistent` / `Undecided`) instead of `decided`/`consistent` bools; root budgets become named `ResourceBudget` caps (T-12).
- **Priority / effort:** P1 / M

### §42 — `src/internal/rat_detail.hpp`

- **Proposal:** T-04 + P-05
- **Evidence:** `rat_detail.hpp:34-35`, `rat_detail.hpp:121-122`.
- **Before:** `using RatVec = std::vector<Rational>;` / `bool consistent; bool decided;`
- **After:** `RatGrid` becomes a rectangularity-checked wrapper (T-04 family) and `ExactGauss` gains a `GaussVerdict` (P-05) with the bools derived from it.
- **Priority / effort:** P1 / M

### §43 — `src/internal/rat_z.cpp`

- **Proposal:** C-01 + P-05 + T-18
- **Evidence:** `rat_z.cpp:429-436`, `rat_z.cpp:432-433`, `rat_z.cpp:236-256`, `rat_z.cpp:37`, `rat_z.cpp:71`.
- **Before:** `bool rational_difference_zero(...) { if (!cross_left || !cross_right) return false; ... }`
- **After:** Extract a shared `AtomKeyScheme` interface (C-01) with two registered schemes (poly_canon's, RatZ's) so the difference is data, not two implementations; `rational_difference_zero` returns `PolynomialZeroVerdict` (P-05: `ProvenZero` / `ProvenNonZero` / `BudgetExhausted` / `NonPolynomializable`), backed by `CanonResult` (T-18).
- **Priority / effort:** P1 / L

### §44 — `src/internal/rat_z.hpp`

- **Proposal:** P-05 + T-04
- **Evidence:** `rat_z.hpp:25-28`, `rat_z.hpp:39`.
- **Before:** `struct RatZ { PolyZ numerator{}; PolyZ denominator{poly_one()}; };`
- **After:** `RatZ` gains a factory `RatZ::from(num, den)` that rejects an empty denominator, and `rational_difference_zero` returns `PolynomialZeroVerdict`.
- **Priority / effort:** P1 / M

### §45 — `src/internal/simplify_candidate.cpp`

- **Proposal:** S-02
- **Evidence:** `simplify_candidate.cpp:975`, `simplify_candidate.cpp:989`.
- **Before:** `exp_power_rule(base, Assumptions{}, budget)`; `conditional_rule(base, Assumptions{})`.
- **After:** `candidate_impl` takes an `Assumptions&` and passes it to `exp_power_rule` / `conditional_rule` instead of `Assumptions{}`.
- **Priority / effort:** P1 / M

### §48 — `src/internal/special_values.cpp`

- **Proposal:** T-12 + E-06 + X-01
- **Evidence:** `special_values.cpp:56`, `special_values.cpp:100`, `special_values.cpp:160`, `special_values.cpp:202`, `special_values.cpp:479`, `special_values.cpp:646-653`, `special_values.cpp:20-21`, `special_values.cpp:677-678`.
- **Before:** `if (value < -50 || value > 50) return std::nullopt;` and other magic caps; `canonically_is` uses a fresh `CanonBudget{256}`; duplicate `rational_integer_power` call.
- **After:** A named `SpecialValueBudget` (or `ResourceBudget` fields) for each family, `canonically_is` takes a `CanonBudget&`, and the duplicate `rational_integer_power` call is hoisted.
- **Priority / effort:** P1 / M

### §52 — `src/internal/square_collapse.cpp`

- **Proposal:** T-03 + X-01
- **Evidence:** `square_collapse.cpp:154-159`, `square_collapse.cpp:156-158`.
- **Before:** Double loop, budget spend after match.
- **After:** Index terms once by `(FnKind, angle-key)` via `DistinctSet` (T-03), spend budget per pair examined.
- **Priority / effort:** P2 / M

### §56 — `src/internal/text.cpp`

- **Proposal:** E-02
- **Evidence:** `text.cpp:174`, `text.cpp:252-257`.
- **Before:** `bool format_fixed(double, unsigned, std::string& out)`.
- **After:** `FixedOutcome { Ok, NotANumber, Infinite, OutOfRange }` (or a `std::variant<std::string, FixedRefusal>`) and `write_unsigned` returning `std::optional<std::size_t>`; `"?"` stays only at the `Buffer::fixed` presentation layer.
- **Priority / effort:** P2 / S

### §60 — `src/internal/trig_identities.cpp`

- **Proposal:** P-05 + T-06 + S-09
- **Evidence:** `trig_identities.cpp:203-215`, `trig_identities.cpp:207`, `trig_identities.cpp:215`.
- **Before:** `bool trig_id_equal(...)` with `if (!lhs && !rhs) return false;` and the `expr_equal` fallback.
- **After:** `EqualityVerdict { ProvenEqual, ProvenNotEqual, Unproven(UnprovenStage) }` (P-05), with each side normalized under a `BudgetLease` (S-09) so exhaustion is attributed, and a `GateReport` (T-06) recording which stage failed; the fallback becomes a named stage, not a `bool`.
- **Priority / effort:** P1 / M

### §61 — `src/internal/trig_identities.hpp`

- **Proposal:** P-05
- **Evidence:** `trig_identities.hpp:57-58`.
- **Before:** `bool trig_id_equal(...)`.
- **After:** `EqualityVerdict trig_id_equal(...)` (P-05), with the `bool` retained as a forwarding wrapper for one release.
- **Priority / effort:** P1 / M

### §63 — `src/internal/walk.cpp`

- **Proposal:** C-07 + T-10 + T-03
- **Evidence:** `walk.cpp:51-57`, `walk.cpp:123-131`, `walk.cpp:168-175`, `walk.cpp:186-189`.
- **Before:** `std::vector<const Node*> linear_index(...)`.
- **After:** A shared `HoldChildren` iterator used by both rebuilders (C-07); `linear_index` returns `std::vector<Expression>` handles (T-10, no dangling pointers); `form_seen` consults a `DistinctSet` (T-03) when the caller already has one.
- **Priority / effort:** P2 / M

### §64 — `src/internal/walk.hpp`

- **Proposal:** T-10
- **Evidence:** `walk.hpp:52`, `walk.hpp:58`.
- **Before:** `std::vector<const Node*> linear_index(const Expression&);`
- **After:** `std::vector<Expression> linear_index(const Expression&)` returning owning handles; the raw-pointer variant is deleted.
- **Priority / effort:** P2 / S
