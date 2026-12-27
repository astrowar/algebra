# Tracker: `src/core/` (31 files)

Source inventory: `find src/core -type f | sort` (31 files, 7,194 LOC, verified with `wc -l`).
A row is checked `- [x]` only after the file was read completely (chunked reads for files
over 200 lines). All 31 rows are checked; no row was left unread. Pre-existing working-tree
modifications (`src/core/interval.cpp`, `src/core/serialization.cpp`, plus 28 other files)
were preserved untouched; this tracker is documentation only.

Proposal IDs: reused from `docs/architecture/TYPES_AND_STATES.md` (T-/S-/C-/P-),
`docs/architecture/ERROR_TAXONOMY.md` (E-), `docs/architecture/TEST_STRATEGY.md` (X-);
new IDs T-13, T-14, T-15, T-16, T-17, C-05, C-06, P-04, S-06, S-07, S-08, X-06 are
registered in `docs/architecture/modules/core.md` (New proposal registry) and defined in
their primary sections there.

| Read | Path | LOC | Specific concern (evidence in modules/core.md) | Proposal ID(s) or no-proposal reason | Priority | Effort | Anchor |
|---|---|---|---|---|---|---|---|
| - [x] | src/core/assumptions.cpp | 343 | `has_positive` infers via COR-07 Greater rule while `has_negative`/`has_nonzero` accept declarations only, but all return bare `bool` (61-90); factories split between `Result<Assumption>` and bare `Assumption` (178-303) | T-13, E-02, P-03 | P1 | M | [section 2](../modules/core.md) |
| - [x] | src/core/attributes.cpp | 54 | Constructors store vector as given, duplicates possible (47-52); only `with()` dedupes (29-35); `attribute_name` returns `"?"` (20) | C-04 | P2 | S | [section 3](../modules/core.md) |
| - [x] | src/core/complexity.cpp | 172 | `leaf_count_cost` is an alias for node count (20-23); `-1` overloaded for rejection/overflow, empty criterion returns 0 (25-36); `estimate_footprint` recursive, unbounded, undercounts most payloads (74-108) | T-14, T-12, X-01 | P1 | M | [section 1](../modules/core.md) |
| - [x] | src/core/constants.cpp | 11 | No proposal: single pure null-guarded predicate, no state or failure channel (see section) | No proposal: typed constant registry is a header design owned elsewhere; this predicate adds nothing by growing | n/a | n/a | [section 4](../modules/core.md) |
| - [x] | src/core/equivalence.cpp | 882 | `equivalent()` `bool` conflates null, budget, non-polynomializable, trig failure (234-250); `fold_principal_powers` re-implements PowerClass (98-199); `compare_values` `default: Equal` fallthrough; shared `CanonBudget` per side ambiguous (201-208) | P-04, T-09, T-06, X-01 | P1 | M | [section 5](../modules/core.md) |
| - [x] | src/core/expression.cpp | 1158 | Payload `*_ref()` aborts on wrong type (405-463); non-`try` accessors default-mask wrong type (677-691); payload init switch written 3 times (230-660); lazy mutable static caches (792-891) | T-15, C-05, S-04, S-07 | P1 | M | [section 6](../modules/core.md) |
| - [x] | src/core/failure.cpp | 22 | Four-value `FailureKind` (ResourceLimit catch-all); `failure_kind_name` returns `"?"` (10-15) | E-01 | P1 | L | [section 7](../modules/core.md) |
| - [x] | src/core/failure_matrix.cpp | 75 | Stringly-typed lookup by reason text (62-67); `line_of` truncates silently at 256 bytes (28-48); `kFamilyNames` size not asserted against enum | E-02, E-01 | P1 | M | [section 8](../modules/core.md) |
| - [x] | src/core/format.cpp | 938 | `PredicateKind::FunctionOf` empty case falls to `SYMMATH_UNREACHABLE` in `predicate_label` and `dump_assumption_args` (545, 600); `format(Assumptions)` dedupes by splitting rendered `", "` (880-900); `dump` recursive, unbounded | C-06, C-01, X-06 | P1 | S | [section 31](../modules/core.md) |
| - [x] | src/core/free_symbols.cpp | 14 | No proposal: pure delegation facade to `internal::free_symbols_of`, no logic or state | No proposal: wrappers would duplicate the internal implementation the facade exists to avoid | n/a | n/a | [section 9](../modules/core.md) |
| - [x] | src/core/gaussian_value.cpp | 88 | `gaussian_pow` takes unsigned exponent only (65-69); no property test pins facade `nullopt` discipline (zero divisor, non-real collapse) | X-01 | P2 | S | [section 10](../modules/core.md) |
| - [x] | src/core/head.cpp | 157 | `head()` aborts on null (61-63); `structural_type()` fabricates `Rational` identity for non-structural heads (30-32); `Apply` with zero args falls to structural fallback (75-78) | T-15, C-05 | P1 | M | [section 11](../modules/core.md) |
| - [x] | src/core/identifier.cpp | 64 | No proposal: length and `#` validated before memcpy (13-24); origin-sensitive equality/ordering deliberate; abort follows house trap rule | No proposal: fallible factory is a header redesign owned by include/symmath; boundary tests covered by X-01 | n/a | n/a | [section 12](../modules/core.md) |
| - [x] | src/core/identifier_generator.cpp | 35 | `advance()` does `counter_ + 1` unchecked, wraps at ULLONG_MAX to duplicate `base#0` (33-35) | S-06 | P2 | S | [section 13](../modules/core.md) |
| - [x] | src/core/identifier.hpp | 0 | Empty 0-byte file shadowing real header `include/symmath/core/identifier.hpp`; include-path order hazard | S-08 | P2 | S | [section 14](../modules/core.md) |
| - [x] | src/core/index.cpp | 23 | No proposal: name table plus field-wise equality only; start/stop validation belongs to extraction in `src/algebra/structural.cpp` | No proposal: no state, dispatch, or failure channel; kind validation here would duplicate the extraction contract | n/a | n/a | [section 15](../modules/core.md) |
| - [x] | src/core/integer.cpp | 783 | Mutable function-local static scratch (`accumulators` 263-264, `working`/`chunks` 666-668); `Integer::pow` unbounded, no budget (634-642) | S-07, T-12 | P2 | M | [section 16](../modules/core.md) |
| - [x] | src/core/interval.cpp | 153 | One `nullopt` conflates negative exponent, 1024 cap, zero divisor, imperfect root, empty intersection (98-144); `div` masks reciprocal failure with `value_or(Rational{})` (118-119) | T-17, T-12, E-01 | P1 | M | [section 17](../modules/core.md) |
| - [x] | src/core/machine_precision.cpp | 104 | Mutable global `g_machine_precision`, `set_machine_precision` reject-only (49, 80-84); `power_table_lookup` silently clamps exponents to [-30, 18] (33-37) | S-07 | P2 | M | [section 18](../modules/core.md) |
| - [x] | src/core/node_invariants.cpp | 196 | Post-hoc bool invariants; `invariant_violation` returns one generic string (191-193); `RootOf` reads arg 1 before arity check (60-64) | T-06, X-06 | P1 | M | [section 19](../modules/core.md) |
| - [x] | src/core/node/node_descriptor.cpp | 95 | `DescriptorStore` descriptor names are `string_view` into owned vector (22-43); `is_valid_properties` known-bits mask assumes contiguous flags (60); no conformance test | X-06, C-05 | P1 | M | [section 20](../modules/core.md) |
| - [x] | src/core/node/node_identity.cpp | 205 | Family/subtype count, name, and reserved switches duplicate each other (14-196); `family_is_valid` relies on byte-sized contiguous enum (38-41) | C-05, X-06 | P1 | L | [section 21](../modules/core.md) |
| - [x] | src/core/node/node_properties.cpp | 186 | Single-source property table, but no test pins it against `is_valid_properties`/`hasProperty` for all identities and flags; `Count` case unreachable in dispatch (150-153) | X-06, C-05 | P2 | S | [section 22](../modules/core.md) |
| - [x] | src/core/nodes.cpp | 369 | `HoldKind` encoded as `Rational` child (24-32); `hold_kind_of`/`extended_kind_of`/`bool_value_of` default-mask malformed/absent (34-46, 109-112, 290-292); `custom_function` reject instead of fallible factory | T-16, T-15, S-04 | P1 | M | [section 23](../modules/core.md) |
| - [x] | src/core/numeric_core.cpp | 393 | `numeric_origin_of` never returns `ArbitraryApproximation` (35-37); `numeric_accepts` bool + `const char*` refusal (164-170); `recognize_rational` default-constructs on all invalid paths (310-325) | E-02, E-03 | P1 | M | [section 24](../modules/core.md) |
| - [x] | src/core/numeric_value.cpp | 17 | No proposal: single delegation to `internal/text::format_fixed`, documented empty-string failure policy | No proposal: `optional` return would be a header signature change with no caller evidence in this module | n/a | n/a | [section 25](../modules/core.md) |
| - [x] | src/core/proof_origin.cpp | 20 | No proposal: exhaustive append-only name table over 7 values; proof-as-metadata defect lives in consumers (T-06/P-01) | No proposal: changing this name function alone fixes nothing; P-01/T-06 apply to result structs outside src/core | n/a | n/a | [section 26](../modules/core.md) |
| - [x] | src/core/rational_value.cpp | 97 | No proposal: normalization invariant enforced once in constructor (55-78), exact ordering/hash derived from normalized pair | No proposal: fallible factory would duplicate normalization; model value type for this module | n/a | n/a | [section 27](../modules/core.md) |
| - [x] | src/core/serialization.cpp | 484 | Two hand-synced `std::array<FnKind, 29>` tables (21-51); depth check `>` not `>=` (237); `Identifier` construction and `push_operand` can abort on untrusted input (230, 461) | T-08, S-04, T-15, X-04 | P0 | S/M | [section 28](../modules/core.md) |
| - [x] | src/core/symbol.cpp | 14 | No proposal: two pure null-guarded predicates delegating to `Expression::symbol_identity()` | No proposal: no state, dispatch, or failure channel; typed wrapper would duplicate Expression accessors | n/a | n/a | [section 29](../modules/core.md) |
| - [x] | src/core/trap.cpp | 42 | Untyped `int` kind (0/1); `reject(string_view)` hands hook a pointer to a possibly-temporary string (29-32); invariant-vs-input boundary is comment-only | S-04, E-02 | P1 | M | [section 30](../modules/core.md) |

## Verification

- Checked rows (`- [x]`): 31
- Files found by `find src/core -type f | sort`: 31
- Checked rows == files found: yes
- Rows with a placeholder concern: none (no dash placeholders used anywhere in this tracker)
- Rows with a proposal ID or an explicit no-proposal reason: 31 / 31
