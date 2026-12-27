# Core domain test suite — full documentation

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: recalibração de stack-budget e B-10/D17 seguem pendentes (L-CORE-DEC).

This document describes **every test** in the `core` family of the SymMath test suite: what each
file covers, every group/scenario it runs, the expected result of each case, and — most
importantly — **why the test exists**. It is the canonical specification of the family; where
documentation and code could drift, the measured behaviour of `tests/core_*_test.cpp` wins.
History: this file replaced the former Portuguese guide of the same name, which was retired as a
duplicate (every test fact it carried is recorded here; only the suite-registry table and the reading
conventions were unique to it, and both are merged below).

## Registered suites

| `SYM_MATH_REGISTER` name | Family | File | ctest target |
|---|---|---|---|
| `core_context` | core | `tests/core_context_test.cpp` | `contract_core` |
| `core_domain_contracts` | core | `tests/core_domain_contracts_test.cpp` | `contract_core` |
| `core_expression` | core | `tests/core_expression_test.cpp` | `contract_core` |
| `core_format` | core | `tests/core_format_test.cpp` | `contract_core` |
| `core_cases_c30` | core | `tests/core_foundation_c30_test.cpp` | `contract_core` |
| `core_integrity` | core | `tests/core_integrity_test.cpp` | `contract_core` |
| `core_numbers` | core | `tests/core_numbers_test.cpp` | `contract_core` |
| `core_stack_budget` | core | `tests/core_stack_budget_test.cpp` | `contract_core` |
| `memory_budget` | core | `tests/memory_budget_test.cpp` | `contract_core` |
| `core_symbols` | core | `tests/core_symbols_test.cpp` | `contract_core` |
| `output_serialization_c36` | core | `tests/output_serialization_c36_test.cpp` | `contract_core` |

Reading conventions for this document: `EXPECT_REJECT` denotes an asserted named refusal (A2: covered
in both compile modes — host with exceptions and the embedded `SYMMATH_NO_EXCEPTIONS` build).
"Honest absence" means the test asserts that the system produces NO value (null, `nullopt`, `false`,
an explicit status); that is legitimate behaviour, never a silent gap (M3). Expected literals were
extracted from, or computed independently of, the code under test.

Build/execution facts:

- All ten files compile into the binary **`symmath_contract_core`** (entry point
  `tests/runner_contract_tests.cpp`, which selects suites by argv filter).
- They run under the ctest target **`contract_core`**: `ctest -R contract_core`.
- Family label for filtering is `"core"` (`SYM_MATH_REGISTER(name, "core", fn)` at the end of
  each file — rule R2: names are historical anchors, never renamed for cosmetics).
- Current state after the rewrite: **10 suites** (9 from the rewrite + `core_domain_contracts` added by
the gate-retirement change set), all green; the rewrite itself measured **9 suites, 589 checks, 0 failures** in BOTH
  compilation modes (host-with-exceptions via `-DSYMMATH_ALLOW_EXCEPTIONS=ON`, and the default
  exception-free build where `EXPECT_REJECT` records the limitation instead of measuring a throw).

## The two contracts everything here defends

1. **Purely functional**: no global mutable state; absence is represented by a null `Expression`
   or an explicit status — never by a silently invented value.
2. **No strings in semantics**: equality is structural; text exists only in the formatter
   (`format()` / `src/internal/text.cpp`), never as a semantic key (D4).

Methodology rules applied throughout (from `tests/CONVENTIONS.md`): refusals are asserted with
`EXPECT_REJECT` (covers both compile modes); absences are *asserted explicitly* and never fail
the test (M3); expected literals were computed by an independent means, never copied from the
code under test (M1); tolerances live only in `harness.hpp` (M2); one intent per assert, form vs
value separated (M4).

---

## 1. `tests/core_context_test.cpp` — assumptions, function properties, symbol attributes, complexity

Suite name: `core_context`. Purpose: validate `Assumptions` (hypothesis values), the DEC-33/O1
batch of function-property predicates, symbol attributes, complexity functions, and the SHC-024
name↔kind bijection corpus. Everything is immutable value: `with()` returns a copy and never
mutates the original.

### Group `dec33_o1_enum_append_only`
**Why:** guarantees the `PredicateKind` enumeration was extended APPEND-ONLY (DEC-33 Q1). Golden
files and any binary output depend on old enum values keeping their exact numbers (measured PRE
dump: Real=0 … Periodic=9); new kinds must enter only at the end. A silent renumbering would
corrupt goldens without any compiler error — this is the tripwire against it.

| Case | Expected | Why |
|---|---|---|
| numeric values of old kinds | Real=0, Integer=1, Positive=2, Nonzero=3, Greater=4, Less=5, Equal=6, Even=7, Odd=8, Periodic=9 | discriminates against silent reordering/renumbering |
| Injective / Increasing / Decreasing | 10 / 11 / 12 | new kinds appended at the tail only |
| `predicate_kind_name(...)` | `"injective"`, `"increasing"`, `"decreasing"`, `"periodic"` | names follow the existing convention |

### Group `dec33_o1_escopo_recusa_nomeada`
**Why:** function-property predicates do NOT admit a GLOBAL claim (fact S1: sin is not injective
on ℝ, exp is not injective on ℂ). The scope argument is mandatory; its absence must become a
*named refusal*, never a silently accepted universal claim.

| Case | Expected | Why |
|---|---|---|
| `injective(f, Expression())` | REJECTED | implicit-null domain = forbidden global claim |
| `injective(Expression(), X())` | REJECTED | null subject refused at the factory |
| `increasing_on(f, Expression(), N(1))`, `decreasing_on(f, Expression(), N(1))` | REJECTED | lower bound (lhs) must be non-null |
| `increasing_on(f, N(0), Expression())`, `decreasing_on(f, N(0), Expression())` | REJECTED | upper bound (rhs) must be non-null |
| `increasing_on(Expression(), N(0), N(1))`, `decreasing_on(...)` | REJECTED | null subject refused |

### Group `dec33_o1_consultas_puras`
**Why:** assertion-only batch — it currently has ZERO consumers, so the contract is literally
"declare/query/immutability, no inference at this stage". These checks pin that contract so a
future contributor does not accidentally grow hidden inference inside the assumption layer.

| Case | Expected | Why |
|---|---|---|
| `has_injective(custom_function(F,{x}))` over `assumptions({injective(f,x)})` | true | applied form matches abstract declaration (same pattern as `has_even`) |
| queries for absent predicates (`X()`, f without declared increasing) | false | pure query answers false, not garbage |
| `base.with(increasing_on(f,0,x))` | active only in the NEW value | immutability: original untouched |
| `base && assumptions({decreasing_on(...)})` | both queries true | conjunction composes collections without extra inference |
| contradictory pair increasing+decreasing on the same interval | both declared and INERT | documented residual limit: with no consumer, nothing collapses or recomputes |
| `assumptions({injective(sin(x), x)}).has_injective(sin(x))` | true | native function WITH declared scope enters as a user axiom |

### Group `dec33_o1_nomes_impressos`
**Why:** hand-computed golden dumps (M1) pin the printed form of the new predicates in the
existing dump fields (scope visible in the `lhs` slot). If the printer changes shape, goldens
fail loudly instead of drifting.

| Case | Expected dump |
|---|---|
| `injective(f, x)` | `injective(F(),x)` |
| `increasing_on(f, 0, x)` | `increasing(F(),0,x)` |
| `decreasing_on(f, 1, x)` | `decreasing(F(),1,x)` |
| `injective(f, add(x,1))` | `injective(F(),add(x,1))` |

### Scenarios without an explicit group (runner scenarios)

- **`assumptions_consulta`** — a context is queryable per specific predicate; an absent predicate
  answers false (never garbage); `predicate_kind_name(Positive)=="positive"` keeps diagnostics stable.
  *Why:* queries are the only surface of the assumption value; garbage-instead-of-false would leak
  through every downstream consumer.
- **`assumptions_imutaveis`** — `with()` returns a new value (original intact); `operator&&` /
  `conjunction` produce a conjunction by value (sizes 1→2). *Why:* mutation-based assumption
  handling would make theorem proving order-dependent and non-replayable.
- **`assumptions_derivacao`** — COR-07: the ONLY sound inference is `greater(x,c)` with rational
  c ≥ 0 proving `positive(x)` (including `greater(x,3/2)`); adversarial cases: `greater(x,-1)` and
  a symbolic bound prove nothing; parameterized equality is queryable without touching positivity.
  *Why:* unsound inference (e.g., `x > -1 ⇒ x > 0`) would poison every branch decision built on
  assumptions.
- **`power_expand_inferencia`** — COR-07 golden: under `greater(x,0)&&positive(y)`,
  `power_expand((x·y)^½) = √x·√y`; with `greater(x,-1)` the expression stays faithful to input
  (adversarial). *Why:* splitting a radical is valid only under proven positive factors; the
  adversarial leg proves the guard actually gates.
- **`politicas`** — `condition_policy_name(RejectConditional)=="reject-conditional"`. *Why:*
  condition-policy names appear in reports; unstable strings break log diffing.
- **`atributos_simbolo`** — declared attributes recognized; absent = false; `without()` returns a
  new value. *Why:* symbol attributes (Orderless/Flat) drive canonicalization flags; silent
  mutation would corrupt earlier AST nodes sharing the symbol.
- **`complexidade`** — cost grows with tree size; today `node_count_cost` ≡ `leaf_count_cost`
  (declared equivalence in code); `with_penalty` composes injectively; evaluation deterministic
  (functional contract C1). *Why:* heuristics feed simplification ordering; nondeterminism there
  makes results irreproducible.

### Group `shc024_bijecao_nome_kind`
**Why:** card SHC-024/GAP-N — before the fix, `and`/`or`/`not` were emitted by the formatter but
were inert in both directions (no kind mapped back). For EVERY name emitted by
`catalog_fn_names()`, the test proves (a) exactly one `FnKind` matches and `fn_kind_of(name)`
returns that kind. Independent oracle: `fn_kind_name` is the very switch that prints — no parallel
table in the test can drift.

| Case | Expected | Why |
|---|---|---|
| every catalog-emitted name | maps to exactly ONE FnKind; `fn_kind_of(name)` returns it | kills the masking that birthed the card |
| sample corpus (24 entries) | cardinality == number of emitted names | dynamic full coverage: adding an enum entry forces updating the corpus (anti-masking gate) |
| `fn_kind_of("sec"/"cot"/"NaoExiste"/"")` | `FnKind::None` | out-of-catalog stays refused (sec/cot are sugar per DEC-06=B, not names) |

### Group `shc024_roundtrip_format_impresso`
**Why:** for each corpus entry, the PRINTED header (prefix up to `(`) produced by `format()` is
re-parsed by `fn_kind_of` and `make_fn` reconstructs the original expression structurally
(`expr_equal`). This pins that writer and reader of the public border agree byte-for-byte across
all 24 measured names — the exact failure mode SHC-024 documented.

### Group `shc024_card_case_and_or_not`
**Why:** the three literal cases of the card (cases_cycle_004.tsv c4_g1_*): `and`/`or`/`not` read
back through the SAME format that emits them (`format(and(==(x,1),not(<(x,0))))`), and
`custom_function(Identifier{"and"},…)` remains blocked — now by a NATIVE readable owner (EvAnd),
closing the dead zone.

---

## 2. `tests/core_expression_test.cpp` — AST construction, operators, special nodes, purity, depth ceiling

Suite name: `core_expression`. Purpose: build the AST, validate operators/special nodes/constructive
purity and the defensive depth ceiling. Validates the module CONTRACT (shape and immutability), not
future mathematics. Carries finding F1/F1b (discriminating payloads in equality) and the CORE-DEPTH-ABORT
batch.

### Basic scenarios (no group)

- **`builders_e_operadores`** — `check_dump(add({x,1}), "add(x,1)")`; `make_add==add`, `make_mul==mul`;
  `pow(x,3)` → `pow(x,3)`; `(x+1)*(x−1)` yields `Mul` directly; `1/x` is multiplication by negative
  power. *Why:* typed factories (A1) are the normal path; operators are sugar delegating to them —
  identity between the two is the pin.
- **`nos_estruturais`** — `type()`, `args()`, `count_nodes(pow(add(x,1),3))==5` (hand-counted, M1),
  `expression_head`, `rebuild` reconstructs the same node. *Why:* accessors are the whole traversal
  surface; rebuild-equals-original closes the constructor/destructor loop.
- **`nos_especiais`** — `list` is its own node type; `hold` preserves form and typed variant
  (`HoldKind::All`); `inactive` distinguishable from hold. *Why:* these three are easy to conflate;
  confusion would make macro-level rewrites fire in wrong places.
- **`estendidos_e_logicos`** — `positive_infinity()` is a proper Extended node; `indeterminate`
  distinguishable; `cond_and` builds a typed logical value; incomplete `piecewise({cond_greater(x,0)})`
  is REJECTED; complete pairs yield recognizable `Piecewise` not confusable with hold/inactive.
  *Why:* piecewise with a missing pair would fabricate a value where math demands refusal.
- **`funcoes_indefinidas_e_lambda`** — `custom_function` carries recoverable identity; `apply_to_args`
  uses the TARGET's arguments; `lambda` with typed parameters. *Why:* identity traveling inside the
  node is what lets the engine match without global symbol tables.
- **`pureza_construtiva`** — three rounds of consumers (`expand(simplify(factor(…)))`) leave the
  source byte-identical; `symbol("x")==symbol("x")` (deterministic, no global state). *Why:* contract
  C1 — if a consumer mutated its argument, every pipeline using it twice would depend on order.

### Group `gr_f1_estendidos_e_payloads` (+ `fn_identity`, `try_fn_kind`)
**Why:** finding F1 (CRITICAL) — `operator==`/`expr_equal` must read the discriminating payloads that
`structural_order` already used; +∞ must never conflate with Indeterminate (they are different truths,
not the same absence).

| Case | Expected | Why |
|---|---|---|
| `positive_infinity()` vs `indeterminate()`, `-inf` vs `+inf`, complex-inf vs `+inf` | all DISTINCT | payload discriminates extended kinds |
| `approx(Numeric{0.5})` vs `approx(Numeric{0.25})` | distinct; equal round-trips | Numeric payload compared inside and outside composite nodes |
| NaN with identical bits | equal to itself; ≠ zero | contractual reflexivity (equivalence.hpp) |
| `custom_function(f,{x})` vs `{g}`, vs different args | distinct; f[x]==f[x] | fn_identity is discriminating |
| `structural_order(a,b)==0` ⇔ `a==b` | over Numeric and fn_identity payloads | equality FOLLOWS structural_order on the finding's adversarial cases |
| `custom_function(f,{x}).fn_kind()` | present with explicit `FnKind::None`; non-Fn ⇒ `try_fn_kind()` empty | contract F1b: a custom fn IS an Fn with explicit None — distinguishes "unknown catalog entry" from malformed node |

### Scenarios CORE-DEPTH-ABORT (within / at-above / wide)
**Why:** the defensive ceiling is READ FROM THE SINGLE CHANNEL `internal::stack_budget_max_depth()`
(D4, no manual mirror): host exercises the audited 512. A node at depth ≥ ceiling accepts no more
children — the attempt becomes a NAMED rejection (`reject_overflow`), never a stack-overflow abort
nor a silent partial result.

| Case | Expected | Why |
|---|---|---|
| left chain of 5 additions | builds; `expand` = `6·x` EXACT against hand-assembled term (M1); pinned dump `add(add(add(add(add(x,x),x),x),x),x)` | channel (ii): canonical form verifies independently |
| tree AT depth = ceiling | builds fully (ceiling INCLUSIVE); recursive destruction survives | inclusive frontier + risk #2 (recursive destructor) |
| one level beyond ceiling | EXPECT_REJECT; previous prefix stays intact | named rejection never publishes a partial |
| WIDE tree (200 terms, depth 1) | untouched; `expand(1..200)=20100` EXACT (Gauss sum, M1); shallow `add(x,x)` byte-identical | regression of the COR-02 golden regime: width without depth did not regress |

---

## 3. `tests/core_format_test.cpp` — canonical printing, allocation-free `format_into`, diagnostic names

Suite name: `core_format`. Purpose: canonical printing. Text exists HERE and in
`src/internal/text.cpp` — semantics never compare strings (D4). Covers fix CPL-07 (denominator of
negative imaginary part), scale guard SHC-186 (silent zero-collapse killed at the source), and the
DEC-52/SHC-073 dump-guard (arity surplus never dropped silently).

### Base scenarios (no group)

- **`formas_canonicas`** — dumps `add(x,1)`, `mul(x,y)`, `pow(x,3)`, `rational(-1,2)` → `-1/2`,
  `complex_number(3,-4)` → `3-4i`. *Why:* the dump IS the shape contract (M4/D4); these five pin the
  basic vocabulary.
- **`format_into_sem_alocacao`** — 64-byte stack buffer: returned size matches `format()`, content
  identical with NUL terminator; capacity zero serves as a probe; smaller capacity does NOT produce
  silent partial output (returns the required size). *Why:* the embedded target calls exactly this
  form; a silent truncation there would ship corrupted output on hardware with no heap.
- **`join_e_hipoteses`** — `join({x,y}, ", ")=="x, y"`; hypothesis printing exists;
  `approximate(Numeric{0.5})` → `~0.500000` (approximation marked with `~`). *Why:* `~` is the
  honesty marker — approximated value must never look exact.
- **`nomes_de_diagnostico` / `ponteiros_estaveis`** — `node_type_name`, `fn_kind_name`,
  `failure_kind_name`, `index_kind_name`, `order_result_name`, `symmath_version()` available;
  `const char*` diagnostics survive the call (static storage); `fn_kind_of("NaoExiste")==None`.
  *Why:* report generators dereference these pointers later; lifetime bugs would crash far from cause.

### Groups CPL-07 (`cpl07_denominador_preservado`, `cpl07_borda_sem_leitor`, `cpl07_controles_i_opaco`)
**Why:** before the fix, `format(complex_number(1/2,−3/4))` returned `"1/2-3i"` — denominator lost,
lossy shape. Now the magnitude is exact in ℚ. The ABSENCE of a complex-literal parser is also pinned
(D-complex-9): the AST carries no strings; the writer exists, the reader does NOT — absence beats guess.

| Case | Expected | Why |
|---|---|---|
| `complex_number(1/2, -3/4)` | dump `1/2-3/4i`; ℚ round-trip of parts matches the literals | CPL-07 fix: denominator preserved, no decimal approximation |
| `complex_number(3, 3/4)` / `(3,-4)` / `(3,0)` / `(3,x)` | `3+3/4i` / `3-4i` / `3` / `3+xi` | neighboring paths INTACT: fractional-positive, historical path, im=0 collapse, non-literal im invents no shape (D28) |
| `symbol("3+4i")` | stays opaque Symbol; `equivalent()` refuses the bridge → Complex | D-complex-9: absence > guess (no textual reader in the library) |
| `symbol("3+4 i")` | opaque Symbol | malformed literal also opaque |
| `imaginary_unit()` vs `symbol("i")` | distinct types (Constant vs Symbol), different dumps | DEC-02: atom policy preserved |
| `(x+i)(x−i)` vs `x²+1` in `equivalent()` | NOT equivalent | registered negative control D-complex-6 |
| `complex_number(3,0).type()` | `NodeType::Complex` | collapsing would be a transform, not the factory |

### Groups SHC-186 (`shc186_guard_d6`, `shc186_guard_d18_drift`, `shc186_canal_honesto_janela_arredondamento`)
**Why:** defect measured pre-fix by a dedicated probe — the exact path narrowed `|x|·10^d+0.5` into
u64 WITHOUT a guard ⇒ silent ZERO-COLLAPSE above `floor((2^64−1)/10^d)` (e.g., `approximate(1e15)`
printed `~0.000000`). Post-guard, the documented reservation prints the TRUE digits under `~`.
Drift-zero pins prove small magnitudes were not touched.

| Case | Expected | Why |
|---|---|---|
| `format(approximate(1e15))` | `~1000000000000000.000000` | true digit published; collapse dead |
| `Numeric{-2.5e13}.to_string(6)` | `-25000000000000.000000` | large negative, sign preserved |
| `Numeric{18446744073709.0}.to_string(6)` | `18446744073709.000704` | exact ceiling (d=6) still takes the exact path — honest double artifact |
| `Numeric{18446744073711.0}.to_string(6)` | `18446744073711.000000` | first-u64-overflow falls to the reservation with true digits |
| `Numeric{19.0}.to_string(18)` / `Numeric{18.0}` | `19.000…0` / `18.000…0` | d=18: boundary \|x\|=19 publishes truth; interior byte-identical |
| `format(approximate(0.5))`, `Numeric{1/3}.to_string(4)`, `~-2.5` | `~0.500000`, `0.3333`, `~-2.500000` | drift-zero: the guard NEVER fires for small magnitudes |
| `format(approximate(1e30))` | `~1000000000000000019884624838656.000000` | [HARDEN F-1] exact measured expectation (probe): the previous disjunction was unfalsifiable; here ANY digit/truncation/quiet-zero fails |
| `Numeric{18446744073709.55}.to_string(6)` and dump | `18446744073709.550781` / `~18446744073709.550781` | [HARDEN F-2] rounding window exactly at 2^64 — sabotaging the guard comparison regresses HERE only |

### Groups DEC-52 (`dec52_guard_no_dump`, `dec52_wrappers_intactos`)
**Why:** arity surplus is never discarded silently — a named refusal mirrors the discipline of the
complex accessors. Expected `[exact]`: species contract fixes Pow/Derivative/RootOf/Complex = 2
operands; well-formed stays byte-identical. (The MISSING-case lives deliberately outside: a
deterministic abort would kill the runner — evidence was measured in an isolated subprocess.)

| Case | Expected dump | Why |
|---|---|---|
| `rebuild(Pow, {x,x,x})` | `<pow-fora-de-arity:3>` | before: lossy `pow(x,x)` |
| `rebuild(Derivative, {x,list(1),x})` | `<derivative-fora-de-arity:3>` | third operand must not vanish |
| `rebuild(RootOf, {x^5,2,x})` / `rebuild(Complex,{1,2,3})` | `<rootof-fora-de-arity:3>` / `<complex-fora-de-arity:3>` | same for complex (before: lossy `1+2i`) |
| well-formed wrappers | `pow(x,3)`, `rootof(pow(x,5),2)`, `derivative(x,list(1))`, `3-4i`, `sin(x)` | drift-zero: the guard only touches the malformed |
| `rebuild(Fn,{make_fn(Sin,{}),x})` / `make_fn(None,{x})` | `<fn-sem-cabecalho>` | labeled ABSENCE (before `(sin(),x)` / `(x)`); the invariant detector already reported violation |

---

## 4. `tests/core_foundation_c30_test.cpp` — cycle-30 TSV regression conversion

Suite name: `core_cases_c30` (registered name ≠ filename, per R2). Purpose: regression conversion of
the 62 core-layer verifications from `shc_cycle_030_cases.tsv`. Everything RE-MEASURED locally
pre-conversion against the PRISTINE library — pins assert the MEASURED behavior; expected values
verified by Python-int/Fraction and hand arithmetic (M1). Deduplication documented in the file header:
collisions with existing suites stay there (only deltas entered here).

### Group `cases_c30_factory_parity`
**Why:** `rational` normalizes at a single point and the SIGN lives in the numerator — a fraction
that collapses non-reduced or moves sign to the denominator breaks the header convention every
consumer relies on.

| Case | Expected | Why |
|---|---|---|
| `rational(4,2)` | ≡ `number(2)`, dump `2` | unique normalization (Python-Fraction verified in-cycle, M1) |
| `rational(-4,-2)` / `rational(0,5)` / `rational(3,-2)` | `2` / `0` / `-3/2` | sign always on the numerator (header convention) |

### Group `cases_c30_integer_roundtrip`
**Why:** `Integer::from_decimal → to_decimal` BYTE-IDENTICAL ×9 cases — edges ±2^63, 2^63+1 and
∓40-digit numbers, checked against Python-int (M1). Bignum must not lose a digit nor truncate.

### Group `cases_c30_null_e_gates`
**Why:** documents a known quirk (null masquerading as Rational in `type()` while `try_rational()`
stays empty — defensive try_* documented in the header) and the noisy symbol gates: loud refusal is
legitimate behavior, silence is not.

| Case | Expected | Why |
|---|---|---|
| `Expression{}` (null) | `type()==Rational`, value 0, BUT `try_rational()==nullopt` | header-documented quirk; observed-and-pinned state |
| `symbol("#bad")` | EXPECT_REJECT | marker belongs to the generator — named refusal |
| `symbol(40×'a')` | EXPECT_REJECT | length excess refused, never truncated silently |
| `symbol("")` | CONSTRUCTS but `node_invariants_hold` declares VIOLATION | active diagnostic gate: absence > presumption (nothing thrown at the factory) |

### Group `cases_c30_display_collision`
**Why:** reconfirms known display collisions at HEAD (SHC-112/SHC-130-A3): identity LOST BY PRINTING
is the measured risk — same dump with unequal expressions is a trap for anyone parsing output back.

| Pair | expr_equal | dump | Why |
|---|---|---|---|
| `complex_number(3,0)` vs `number(3)` | FALSE | both `3` | known collision reconfirmed |
| `symbol("pi")` vs `pi()` | FALSE | both `pi` | same class (staleness-ok measured) |

### Group `cases_c30_bignum_arith`
**Why:** exact-arithmetic-vs-Python-int (M1) on ~29-digit pairs — silent overflow in bignum would be
a soundness bug invisible at ordinary magnitudes. big_a=12345678901234567890123456789,
big_b=98765432109876543210987654321.

| Operation | Expected literal |
|---|---|
| `big_a + big_b` | `111111111011111111101111111110` |
| `big_a − big_b` | `-86419753208641975320864197532` |
| `big_a × big_b` | `1219326311370217952261850327336229233322374638011112635269` |
| `big_a < big_b` | true |

### Group `cases_c30_divmod_sinal`
**Why:** truncate-toward-zero convention — remainder FOLLOWS the sign of the DIVIDEND across all 6
sign combinations; plus the bignum delta `LLONG_MIN / −1` which lives in bignum where long-long would
overflow (conversion guard separates the named channel; division by zero stays EXPECT_REJECT, pinned
in core_numbers).

| a, b | q | r |
|---|---|---|
| −7, 2 | −3 | −1 |
| 7, −2 | −3 | 1 |
| −7, −2 | 3 | −1 |
| 7, 2 | 3 | 1 |
| 0, 5 | 0 | 0 |
| −1, 3 | 0 | −1 |

Plus: `LLONG_MIN / −1` ⇒ q=`9223372036854775808` (=2^63), r=0.

### Group `cases_c30_comparacao`
**Why:** `compare_values` decides gigantic cross-form rationals WITHOUT overflow (`10^12/3·10^12` ≡
`1/3`, matching Python Fraction); and the total order is honest: approximate and complex ⇒ typed
`NotComparable` (only rationals are orderable — a lying total order on ℂ would be worse than none).

### Group `cases_c30_parsing_bordas`
**Why:** deltas complementary to the ceiling already pinned in api_shape: conversion-boundary
truths, hostile parsing refused by name (8 entries measured in the pre-conversion probe), and gcd
deltas.

| Case | Expected | Why |
|---|---|---|
| `fits_long_long()` at 2^63−1; `to_long_long()` at −2^63 | true; OK | complementary edge of the single-channel conversion guard |
| `from_decimal("")`, `" +"`, `"-"`, `"1a"`, `" 1"`, `"--1"`, `"1 "`, `"+-1"` | EXPECT_REJECT ×8 | hostile parsing refuses by name |
| `from_decimal("+0012")` | `12` | zero-padded tolerated, documented |
| `gcd(0,5)` / `gcd(-9,6)` | 5 / 3 | contracting deltas (basics pinned in core_numbers) |

### Group `cases_c30_nan_e_mixed_paths`
**Why:** bit-wise total order consistent with the declared contract (two NaNs with different bits:
`expr_equal`=FALSE, order≠0); and a BY-DESIGN divergence of paths: `make_mul(2,3)≡6` (TRUE) but
`rational(6,4)` vs `number(6)/number(4)` gives `==` FALSE with `equivalent` TRUE — constructor-fold
vs operator diverge because "operator== never simplifies" (input SHC-100-canonical, pinned as
measured-state-today so a future unification is a deliberate act, not an accident).

---

## 5. `tests/core_integrity_test.cpp` — real canonicalization equality, total order, invariants, heads, indices, failure kinds, traps

Suite name: `core_integrity`. Purpose: equivalence by REAL CANONIZATION (goldens ported from the old
equality suite and the FORMULA_MANIPULATION_TEST_MATRIX.csv), structural total order over ALL
NodeTypes, per-species invariants, heads, indices, failure reasons and traps. Everything EXACT
(arbitrary integers/rationals) — no epsilon because the proof is algebraic, not numerical.

### Equivalence scenarios (no group)

- **`igualdade_estavel`** — `expr_equal(x^2, x*x)` stable and non-consuming; `equivalent(l,l)` accepts
  identical form. *Why:* equality is called repeatedly inside search; instability or operand consumption
  would make results position-dependent.
- **`equivalencia_canonica`** — EQ-01..04 + PL-01: commutativity `x+y≡y+x`, associativity, `x+0≡x`,
  `x·1≡x`, double negation `−(−x)≡x`, mixed AC `2x+xy≡xy+2x`, reordered triple product; PL-01:
  re-execution gives the same result (pure function, no cache/state). *Why:* these are the minimum
  ring identities the canonicalizer must prove; PL-01 pins determinism.
- **`equivalencia_polinomial`** — EQ-05..08, EQ-27: `x·x≡x²`, `(x+1)²≡x²+2x+1`, `(x+y)(x−y)≡x²−y²`,
  `2x+3x≡5x`, distributivity; `x+x≡2x`; `1/2·x≡x·1/2`; PL-11/NS-04 `1/3+1/6≡1/2` in EXACT rationals.
  Includes the DEC-09=A pins below. *Why:* polynomial tier is the workhorse of simplification proofs.
- **`nao_equivalencias`** — disequivalences DECIDED by nonzero difference (proof, not failure):
  `x²+1` vs `x²+2`, `x²` vs `x`, `x+y` vs `x+z`, `x²y` vs `xy²`, `sin(x)` vs `sin(y)`; EQ-23: function
  application is OPAQUE in the kernel — `f(x+y)` vs `f(y+x)` NOT proven. *Why:* a canonicalizer that
  proves too much is unsound; opacity at function application is the declared conservative boundary.

#### DEC-09=A pins (zero exponent) — inside `equivalencia_polinomial`
**Why:** `x^0≡1` WITHOUT hypothesis would be the empty-product convention; the policy requires
`Nonzero(base)` — at x=0, 0⁰ is indeterminate (same principle as x/x ≢ 1 unconditionally). Without
hypothesis this is honest ABSENCE.

| Case | Expected | Why |
|---|---|---|
| `equivalent(x^0, 1)` | FALSE | 0⁰ indeterminate — honest absence, not convention |
| `equivalent(x^0, 1, {nonzero(x)})` | TRUE | identity holds conditionally |
| `differentiate(x,x)` / `differentiate(x^3,x)` | `1` / `3x²` without hypotheses | adversarial: syntactic fold in `tidy` folds pow(_,0) BEFORE the kernel (distinct path from equivalent) |

### Scenario `equivalencia_dominio` + `torre_soundness_pins`
**Why:** division is not polynomializable; tower fusion `(u^r)^n → u^{r·n}` is sound only with INTEGER
EXTERNO exponent (principal log does not cross branches) — the limit is pinned on BOTH sides.

| Case | Expected | Why |
|---|---|---|
| `equivalent(x/x, 1)` | FALSE | D01/D02: DEC-01(B) keeps the BOOL contract intact; additive door `rational_equivalent` proves under Nonzero(x) publicly |
| `equivalent(log(xy), log(x)+log(y))` | FALSE | D03: breaks for x,y<0 |
| `equivalent(0·(1/x), 0)` | FALSE | D04: normalizer validates ALL factors before zero absorbs |
| `sqrt(x²)` vs `x`: no hyp / nonzero only / positive | FALSE / FALSE / TRUE | classic radix: `sqrt(x²)=|x|`; a hypothesis enables the safe rule |
| `equivalent(approx(0.5), rational(1,2))` | FALSE | NS-05: the approximate island NEVER enters exact reasoning |
| `x²·10^18·10^18` vs 0 | FALSE decided | NS-07: coefficient beyond int64 — arbitrary Integer decides without overflow |
| `equivalent(0^0, 1)` | FALSE | 0⁰ indeterminate, never disguised as 1 |
| `equivalent((x²)^{1/2}, x)` | FALSE | fractional outer exponent does NOT fuse (\|x\|≠x without hypotheses) |
| `canon_rat_functions_equal(Q^{-1/2}, (√Q)^{-1})` | TRUE | tower: proved in the canonical layer (unlocks L6 proofs) |

### Scenario `matriz_formulas`
**Why:** A01–A06 of the FORMULA_MANIPULATION matrix — plausible expansions/factorizations proven where
the BOOL contract can prove them: `(x+1)(x+2)≡x²+3x+2`, `(x+y)³≡x³+3x²y+3xy²+y³`, `x²−1≡(x−1)(x+1)`,
`6x²+9x≡3x(2x+3)`. A05/A06 (`1/x+1/y` vs `(x+y)/(xy)` etc.) remain NOT-proven in `equivalent()` BOOL
by DEC-01=B; since then they are PROVEN by the additive channel `rational_equivalent` (goldens in
`algebra_simplify_rational_test`). *Why:* pinning both sides documents the exact reach of each channel.

### Scenario `equivalencia_budget`
**Why:** graceful degradation — exhausted budget produces ABSENCE (false), never a guess. A CAS
system that guesses when short on budget is how wrong answers get trusted.

| Query | Expected | Why |
|---|---|---|
| `equivalent(x+y, y+x, budget 4 nodes)` | FALSE | internal budget exhausts → absence |
| structural equality with max_nodes=0 | TRUE | identity bypasses budget (already a proof) |
| `equivalent(x+y, y+x, max_nodes=0)` | FALSE | seal: distinct forms stay unproven |
| `x^100000` vs `x^99999` | FALSE | giant exponent decides/aborts by budget without exploding memory |

### Order scenarios

- **`ordem_de_valores`** — `compare_values`: rationals order exactly; complex → `NotComparable`
  (lying order refused), with diagnosis `"not-comparable"`. *Why:* a total order pretending ℂ is
  ordered would silently corrupt sorting/search; typed absence is the honest answer.
- **`ordem_estrutural`** — antisymmetry on symbols; Hold discriminates typed mode; RootOf
  discriminates index; Fn discriminates FnKind; Extended discriminates ExtendedKind. *Why:* payload
  blindness in structural order would equate semantically different nodes.
- **`ordem_total_node_types`** — sweep: one representative per NodeType (18 node kinds), full pairwise
  check against reflexivity (matches self), strict antisymmetry (`order(i,j)==-order(j,i)≠0`) and
  sampled transitivity at the extremes. *Why:* totality is a contract; a gap appears exactly when a
  new NodeType is added without ordering rules.

### Invariants / heads / indices / failure-reason scenarios

- **`invariantes`** — core nodes satisfy invariants; absence trivially satisfies; tightened per species
  via a declarative table: Lambda requires body (empty params OK); Apply carries applied term; Hold
  rejects out-of-enumerator or missing mode; Add/Mul require arity≥1 in the SPECIES contract (the
  canonical layer publicizes `add({})≡0`/`mul({})≡1` — see dec52 below); List accepts empty sequence;
  RootOf requires literal numeric index; Piecewise requires ≥1 pair. *Why:* detectors name violations
  for diagnostics; the species contract must stay stricter than the algebraic convenience layer.
- **`cabecalhos`** — structural/symbolic/functional Head carry type/identity/term;
  `head_kind_name(Structural)=="structural"`. *Why:* head dispatch is the entry point of rewriting;
  mislabeled heads route rules to the wrong nodes.
- **`indices_e_traps`** — `position(0)` REFUSED (base-1 indexing); `from_end(-2)` REFUSED; index
  species never confuse (`position(1)` ≠ `from_end(1)`; span distinguishable). *Why:* off-by-one
  indices are the classic silent-corruption bug; base-1 removes the ambiguous zero.
- **`motivos_de_falha`** — `FailureKind::None` is NOT a failure; NotSupported/ResourceLimit are
  explicit failures; InvalidArgument has its own name. *Why:* callers must distinguish "proved",
  "unsupported", "out of resource" and "bad input" — collapsing them destroys diagnosability (A5).
- **`gr_f2_cabeca_ausencia_e_lookup`** — gr-F2: `head(null)` is a TRAP at the factory (absence must not
  disguise as Rational); `head(7)` is legitimate Structural Rational; planned dispatch reaches the
  table; GAP F2 fixed (head of custom fn remains Functional); F11: User rules do not match Generated
  ids (Origin participates in identity). *Why:* absence-as-Rational would fabricate a value at the most
  load-bearing accessor; origin-sensitivity prevents generated tokens from capturing user rules.

### Group `dec52_convencao_aridade_vazia`
**Why:** DEC-52/GAP-AM — form-c: DOCUMENT, do not harden. Expected `[exact]` by ring algebra: empty sum
is the additive identity (0), empty product the multiplicative identity (1). The structural detector
CONTINUES reporting violation — both truths coexist; refusal is a contract for LACK-OF-SUPPORT, never
for proven algebraic identity.

| Case | Expected | Why |
|---|---|---|
| `equivalent(make_add({}), 0)` | TRUE | ring identity in canon/equivalence |
| `equivalent(make_mul({}), 1)` | TRUE | multiplicative identity |
| `expand(make_mul({make_add({}), x}))` | dump `0` | context propagates the convention |

### Group `dec52_rootof_indices`
**Why:** DEC-52/SHC-075 — gate ON the invariant, single regime: factories stay permissive (blast radius
vetoed by DEC-52); the DETECTOR now names negative index as violation. Discriminants: k=0 at the
boundary stays valid; well-formed does not narrow.

| Case | Expected | Why |
|---|---|---|
| `node_invariants_hold(root_of(p,-2))` | false | negative index violates (detection only) |
| `node_invariants_hold(root_of(p,0))` / `root_of(p,3)` | true | k=0 boundary stays valid; gate did not narrow the legitimate |

---

## 6. `tests/core_numbers_test.cpp` — Integer, Rational, Numeric

Suite name: `core_numbers`. Purpose: arbitrary Integer, normalized Rational, approximate Numeric. The
whole tower is EXACT up to the opt-in double boundary (D7/D29).

### Scenarios (no group)

- **`integer_aritmetica`** — −2^63 still fits in long long; `3·4=12`; `2^10=1024`; `gcd(12,18)=6`;
  `gcd(0,0)=0` declared in the contract; abs/sign coherent. *Why:* small-value references computed by
  hand (M1) anchor the bignum machinery before trusting edges.
- **`integer_divisao`** — `divmod(17,5)` → q=3, r=2; zero divisor is EXPECT_REJECT; overflowing
  conversion (`(2^63−1)².to_long_long()`) THROWS instead of truncating; `2^80` has bit_length > 64.
  *Why:* silent truncation on conversion is data corruption dressed as a return value; throwing (or
  trapping in embedded mode) is the honest channel.
- **`integer_ordem`** — exact order beyond double precision (−2^63 < 2^63−1); `is_zero` without false
  sign; involutive negation; deterministic hash (map contract). *Why:* double would collapse both
  endpoints to the same float; hash determinism is required for any hashed container use.
- **`racional_normalizacao`** — `Rational{2,4}` normalizes to 1/2 (gcd at construction); order by EXACT
  cross multiplication; near fractions (2^63±1) distinguishable — double would collapse both to 1.0;
  default zero and integrality; `igcd` at the boundary. *Why:* single-point normalization makes equality
  structural-safe; cross-multiplication avoids any floating point in rational comparison.
- **`numeric_aproximado`** — `0.1+0.2 != 0.3` (binary honesty kept); `approximately_equal` requires
  explicit tolerance and works; tight tolerance (1e-20) refuses; finitude is a query of the type
  itself; `to_string(4)` of 1/3 = `"0.3333"`. *Why:* hiding binary representation error behind an
  assumed epsilon is how approximate results masquerade as exact; explicit tolerance forces the caller
  to declare intent.
- **`ponte_com_ast`** — dumps `3` and `1/2`; arbitrary literal enters as exact Rational with printed
  form; `estimate_footprint` charges the surplus in the memory budget; rational payload recoverable
  without manual pattern matching. *Why:* numbers crossing into the AST must keep exactness (never
  launder through double) and be charged honestly in resource accounting.

---

## 7. `tests/core_stack_budget_test.cpp` — the single depth-ceiling channel (D4)

Suite name: `core_stack_budget`. Purpose: characterize the SINGLE depth-limit channel
(`src/internal/stack_budget.hpp`, frames sourced from `docs/size_ledger.md §8`). Pins the ACCESSOR
contract; honest absence BEFORE blowing the stack lives in the consumer (CORE-DEPTH-ABORT batch,
pinned in `core_expression_test.cpp`) — here the channel cannot diverge by construction. Covers BOTH
branches: host build expects 512; embedded build (`SYMMATH_NO_EXCEPTIONS`+`SYMMATH_NO_IO`) ALSO
expects 512 PROVISIONALLY (the bytes-HWM-derived value, 16, was measured INSUFFICIENT for legitimate
loads — bisection failed until N=128; recalibration pending).

### Scenarios (no group)

- **`contrato_do_accessor`** — stable across calls (pure function C1); positive in any mode; never
  exceeds the audited host maximum (512); expected value of the current mode fixed by `#if`. *Why:*
  two consumers mirroring the number would diverge silently; everyone reads the channel; a ceiling
  above the audit margin risks the very stack overflow it exists to prevent.
- **`helpers_de_orcamento`** — frame-per-level positive; `reserved_bytes == max_depth × frame` by
  construction (ready-made reading for HWM without redoing the arithmetic). *Why:* the high-water-mark
  budget tooling multiplies these constants; inconsistency would misreport flash usage.

---

## 8. `tests/core_symbols_test.cpp` — heap-free Identifier, alpha generator, symbols, named constants

Suite name: `core_symbols`. Purpose: heap-free Identifier, alpha generator (reserved `x#N` marker),
atomic symbols and named constants. The hard rule guarded here is the text↔semantics boundary: names
hand-written with `#` are REFUSED at both gates; the generator is the sole owner of the marker.

### Scenarios (no group)

- **`identifier_limites`** — name at the exact limit accepted whole; limit+1 REFUSED (never truncated);
  `data()` always NUL-terminated; `identifier_text` exposes text without copying. *Why:* silent
  truncation would merge two distinct identifiers into one; zero-copy exposure keeps hot loops cheap.
- **`origens_e_ordenacao`** — Origin User/Generated distinguishable in the type; deterministic textual
  ordering; equality is textual-exact, not pointer-based. *Why:* origin feeds the F11 rule-matching
  boundary (generated tokens must not capture user rules).
- **`gerador_alfa`** — first token `x#0` (documented marker); `advance` is pure; two equal generators
  produce the same token (no global state); `symbol("x#1")` HAND-WRITTEN is REFUSED — the user cannot
  write the generator's marker. *Why:* collision control — if users could mint `x#N`, renames would
  clash with future generated tokens.
- **`simbolos`** — `symbol()` creates an atomic Symbol node without operands; structural equality by
  identity; `"xy"` ≠ `x·y` (no parser ambiguity); satisfies invariants. *Why:* string-shaped symbols
  must not be mistaken for products — the parser-ambiguity guarantee keeps the AST unambiguous.
- **`constantes_e_catalogo`** — constant is its own node kind with identity; `is_constant_named` matches
  only the correct one; `fn_kind_of("sin")==Sin`, `fn_kind_name(Cos)=="cos"`; catalog exposed for tools.
  *Why:* constants keep identity through emission (no fabricated values); tools enumerate the catalog
  dynamically rather than hardcoding lists.
- **`funcao_indefinida`** — identity travels inside the node; reserved names from catalog and native
  types (`custom_function("sin"/"complex",…)`) are REFUSED. *Why:* shadowing a native name would create
  two meanings for one identifier inside the same namespace.
- **`abstract_function_fase1`** — [ABSTRACT] Phase 1 (DEC-A=A1): additive factory for abstract functions
  — Fn seat + fn_identity with NO arguments, delegating to the SAME reserved-name gate;
  `abstract_function("sin")` and `("add")` REFUSED with named reason. *Why:* abstraction must reuse the
  name-safety gate rather than open a second, weaker entrance.
- **`gr_f11_gates_simetricos_pos_renomeacao`** — F11: after alpha renaming, generated tokens (`x#0`,
  `f#0`) can continue as symbol AND receive definition (rename→define pipeline is not a dead end);
  provenance Origin survives; hand-written `#` text stays blocked at BOTH gates; a generated token over
  a catalog name does NOT collide (`f[sin#0]` ≠ `sin(x)` — identity, not text). *Why:* asymmetric gates
  would make automated renaming destructive; the collision leg proves identity-based (not string-based)
  dispatch.

---

## 9. `tests/output_serialization_c36_test.cpp` — cycle-36 output/serialization audit pins

Suite name: `output_serialization_c36`. Purpose: permanent regression pins from the cycle-36 audit of
the output/serialization layer (`format()`/`operator<</to_string/to_decimal` × all node types;
cross-type round-trip honesty). Every pin was RE-MEASURED pre-conversion against the PRISTINE library
and labelled per Directive 2: **CONTRACT** (promise of the library) or **CHARACTERIZATION** (measured
behavior without promise, carrying a TRIPWIRE comment stating what a flip would mean). Exclusions:
raw emission of identifiers owned by open bug B-10/SHC-187 is NOT pinned (encoding a disputed surface
as correct is forbidden while the fix direction is undecided); duplicates of existing suites skipped
with file:line recorded.

### Group `c36_rational_integer_exact_emission` (R01–R09, CONTRACT)
**Why:** exact Integer/Rational emission NEVER truncates; arbitrary-precision digits go out verbatim.

| Case | Expected dump |
|---|---|
| `number(0)` / `number(-7)` | `0` / `-7` |
| `rational(3,2)` / `rational(-7,3)` | `3/2` / `-7/3` |
| `rational(1,-4)` | `-1/4` (sign normalized into numerator) |
| `number(LONG_MAX)` | `2147483647` |
| `rational(9·10^17, 7)` | `900000000000000000/7` |
| `number(2^80)` / negative | `1208925819614629174706176` / `-1208925819614629174706176` (25 digits verbatim) |

### Group `c36_numeric_magnitudes_pos_guard` (N02/N04–N12, CONTRACT)
**Why:** Numeric magnitudes under the SHC-186 scale guard (fix 47ae900). The pre-fix lying band
(~0.000000 for 1.9e13..1e18) is dead at the source; TRIPWIRE: any return to `~0.000000` is a
silent-lies-about-value regression.

| Value | Expected dump |
|---|---|
| π | `~3.141593` |
| 1e12 / 1.8e13 / 1.9e13 | `~1000000000000.000000` / `~18000000000000.000000` / `~19000000000000.000000` |
| 1e17 / 1e18 / 9.99e17 | `~100000000000000000.000000` / `~1000000000000000000.000000` / `~999000000000000000.000000` |
| −1e15 / 1e19 | `~-1000000000000000.000000` / `~10000000000000000000.000000` |

### Group `c36_labels_absences_null` (N13–N17/O18, mixed)
**Why:** honest labels and absences at extreme values and on the null node — absence visibly labeled,
never an invented number.

| Case | Expected dump | Why |
|---|---|---|
| `approximate(1e60)` | `<numeric-fora-de-range>` | beyond any representation the dump publishes the NAMED absence label |
| NaN / +∞ / −∞ | `~nan` / `~inf` / `~-inf` | labels under the approximation marker |
| `approximate(-0.0)` | `~0.000000` | CHARACTERIZATION c36-OBS: negative-zero sign not preserved — registered observation, not defect; flip = revisit the OBS, not the math |
| `format(Expression())` | `<null>` | visible labeled ABSENCE, never an invented number |

### Group `c36_u64_ceiling_e2e` (BND1/BND2/E2E1, mixed)
**Why:** neighborhood of the exact u64 ceiling and end-to-end reach of the honest path through the
public API.

| Case | Expected | Why |
|---|---|---|
| `Numeric{18446744072999.999488}.to_string(6)` | `18446744072999.999488` | CHARACTERIZATION: ulp artifact (~5e-17 rel) is registered representation noise, outside any collapse band |
| `Numeric{18446744074000.0}.to_string(6)` | `18446744074000.000000` | TRIPWIRE: pre-fix this collapsed silently to `0.000000` (SHC-186 defect) |
| `n_evaluate(exp(35))` | dump `~1586013452313430.750000` | E2E through the public API; truth prefix `1586013452313430` byte-exact (mpmath .17g = …430.8; the double expands to …430.75) — M1 |

### Group `c36_internal_channel_parity` (PAR1–PAR4, CONTRACT)
**Why:** one source of numeric rules, four channels — parity byte-identical.

| Channel | Parity |
|---|---|
| PAR1 | `operator<<(Expression)` delegates `format()` byte-identically |
| PAR2 | Integer stream == `to_decimal` (single source integer.cpp) |
| PAR3 | Rational stream == node dump (single source rational_value.cpp) |
| PAR4 | `Numeric.to_string(6)` == `format(approximate)` minus the `~` marker (shared core) |

### Group `c36_defensive_depth_limit` (D100/D1000, CONTRACT)
**Why:** the defensive depth budget refuses deep construction BY NAME before any formatter runs
(stack_budget guard; stability measured at 1000/5000/…/100000 by the audit harness; here the two
flanking depths are pinned).

| Case | Expected |
|---|---|
| depth ~100 (99 wrapping) | formats successfully (byte length 694) |
| depth 1000 | EXPECT_REJECT (`std::overflow_error`, defensive limit) before the formatter |

### Group `c36_canonical_operator_dumps` (O06/O07/O10/O15/O16/O17, CHARACTERIZATION)
**Why:** canonical library-side dumps of composite operator nodes the ui text grammar cannot express;
global TRIPWIRE: these are house labels with NO reparse contract (DEC-50: dump is not a language) — a
flip means the emission vocabulary changed; update deliberately, not silently.

| Case | Expected dump |
|---|---|
| `cond_equal(x,y)` | `==(x,y)` |
| `cond_and({x,y})` | `and(x,y)` |
| `hold(HoldKind::All,{x,y})` | `hold(1,x,y)` (mode as bare numeral; obs. c21-A5-OBS) |
| piecewise with 2 pairs + default | `piecewise(>(x,0),1,<(mul(-1,x),0),-1,0)` |
| `lambda({t}, add(x,y))` | `lambda(t,add(x,y))` |
| `apply(sin(x),1,2)` | `apply(sin(x),1,2)` |

### Group `c36_complex_emission_complements` (X03/X05/X07/X11, CONTRACT)
**Why:** Complex emission shapes not yet pinned elsewhere (X01–X10 pairs duplicate the CPL-07 pins in
`core_format_test.cpp` — dedup registered).

| Case | Expected dump | Why |
|---|---|---|
| `complex(0,4)` | `0+4i` | zero real part keeps the leading zero |
| `complex(-3,4)` | `-3+4i` | negative real with positive imaginary |
| `complex(3,-3/4)` | `3-3/4i` | CPL-07 family, new byte shape |
| `complex(0, 41152263004115226300411522630/1)` | `0+41152263004115226300411522630i` | 30-digit bignum verbatim inside Complex |

### Group `c36_safe_names_constants` (S01/S05/C01/C02, CONTRACT controls)
**Why:** grammar-safe bare-name emission stays stable; the constant keeps its identity through emission
(no value fabricated). Immune to the pending B-10/D17 escaping decision, making them valid positive
controls: `symbol("x")→x`, `symbol("sin")→sin` (does not become Fn), `constant("pi")→pi`,
`constant("i")→i`.

---

## 10. `tests/core_domain_contracts_test.cpp` — domain holes D01/D04/N1 and witness sampling

**Provenance:** this file is the in-process successor of the retired EXTERNAL verifier
`tools/audit/verify_net_cases.py` (deleted together with its JSON Lines emit path by owner decision — the
project uses no JSON anywhere). It ports exactly the two portable ideas of that verifier and nothing else:
(a) DOMAIN-HOLE discrimination (D01/D04/N1) and (b) WITNESS SAMPLING over deterministic rational seeds.
Everything else in the old verifier was an ORACLE (SymPy limits, derivatives, pole-in-interval), which house
rule M5 forbids inside tests; it stays out. Public API only: `equivalent(...)` overloads and
`expr_equal(...)`.

### Group `dominio_hole_x_sobre_x` (D01/D02 + DEC-01=B)
**Why:** `x/x` carries the hole `pole-of:x` while the constant `1` is defined everywhere; per D01/D04 the two
are DISTINCT functions even though they agree on the common domain. Pinned: `equivalent(x/x,1)=false`, the
reciprocal shape `x*x^-1` refused the same way, the BOOL door still closed under `Nonzero(x)` (DEC-01=B: the
guarded channel proves elsewhere, the strict bool never unlocks), and structural identity absent too.
**Engine behaviour: REFUSED** (all four assertions are honest absences, not aspirational values).

### Group `zero_pow_base_simbolica_n1` (N1 / DEC-09=A, controls F6e/F6f)
**Why:** at x=0 the left side is 0^0, outside the contract, so `pow(x,0)=1` is conditional on x≠0. Pinned:
refusal without a declaration (**REFUSED**), proof once `Nonzero(x)` is declared (**PROVED** — the positive
control showing the refusal is a domain decision, not missing power), refusal for the composite base `x+y`
(**REFUSED**, declarations are per-base and nothing is inferred), and literal `0^0` staying indeterminate
(**REFUSED**).

### Group `signo_dominio_real_raiz_quadrada` (radix classics)
**Why:** sqrt returns the principal root, so `sqrt(x²)=|x|` on ℝ and equals x only for x≥0. Pinned:
`sqrt(x²)` vs `|x|` unproven because `abs` is an opaque atom (**GAP**, completeness), `|x|` vs `x` unproven
unconditionally (**GAP**), `sqrt(x²)` vs `x` unproven without hypotheses (**REFUSED**) and proven under
`Positive(x)` (**PROVED**).

### Group `ramo_dominio_log_do_quadrado` (D03-style branch control)
**Why:** `log(x²)=2·log|x|` for every x≠0, while `2·log(x)` needs x>0 to be meaningful; the unconditional pair
is therefore FALSE by mathematics, not merely unproven. Pinned: refusal without positivity (**decided false,
correct**), proof under `Positive(x)` (**PROVED**), and `log(x²)` vs `2·log(|x|)` unproven (**GAP**: the abs
atom blocks the branch-correct form).

### Group `carveout_polo_transcendental` (the carve-out, preserved verbatim in reasoning)
**Why:** the retired verifier counted `pole-of:` holes ONLY for POLYNOMIAL bases, precisely so that a
transcendental pole such as `cos(x)` inside `sin(x)/cos(x)` would NOT count — `tan(x)` already carries those
poles in its own atom. Without that carve-out the two sides would report different hole sets and the identity
`tan ≡ sin/cos` would be judged falsely DISTINCT. Pinned: the identity is **PROVED** in both operand orders,
and host arithmetic agrees at all three ported rationals within `tol_decimal`.

### Group `inverso_cos_quadrado_distinto_de_tan_ao_quadrado` (DEC-06 gap)
**Why:** derived independently — `sec²−tan²=1`, so at x=0 the two sides are 1 and 0: genuinely DIFFERENT
functions with a VALUE witness, not just a hole. Expected result is therefore FALSE and pinned as such; the
mathematically correct partner `sec² = tan²+1` is currently NOT proven (**GAP DEC-06**, same gap the algebra
family pins for `tan²=sec²−1`), recorded as absence and never as an aspirational value.

### Group `amostragem_testemunha_separa_tan_de_sen` (ported SAMPLE_SEEDS)
**Why:** the retirement-portable witness rule — if some sampled point separates the sides beyond the
threshold, they are distinct. The three x-seeds (`-4/9`, `7/13`, `5/7`) and the distinction threshold
(`1e-30`, named constant with justification per M2) come from the retired table unchanged; separation is
computed by HOST arithmetic (M1) and the engine's answer is asserted to AGREE (**REFUSED**, matching the
witness).

### Group `definicao_um_lado_ausente` (definedness mismatch)
**Why:** `(x²−1)/(x−1)` has the hole `pole-of:x−1` (polynomial base ⇒ counts) while `x+1` has none, so the
pair is DISTINCT as functions; at x=1 one side is undefined and the other is 2. Pinned: no proof from the
engine (**REFUSED**, the correct answer — any unconditional proof would erase the hole), the same under
`Nonzero(x−1)` on the strict BOOL door (measured ceiling), and host agreement at x=-4/9 (both sides 5/9),
which shows the distinction rests on DEFINEDNESS alone.

---

## 11. `tests/memory_budget_test.cpp` — the 256 KB memory budget (R4, roadmap step 2)

Suite name: `memory_budget`. Purpose: pin the owner-approved memory budget from
`docs/arbitragem_rodada_consolidacao.md` (item "Memory budget 256 KB — Aprovar") with its seven
tied requirements:

- `mb01_default_ligado_256kb` — requirement (5): the default is ON at exactly 256 KB;
  `LimitExceeded::MemoryBudget` / `StopReason::MemoryBudget` keep distinct canonical names
  (`"memory-budget"` vs `"node-budget"`, append-only enums); `TransformOptions`/`RewriteOptions`
  inherit the global default per operation (requirement 3).
- `mb02_nest_list_ultrapassa_recusa_nomeada` — requirements (2)(6): a doubling tree over
  `nest_list_report` crosses the budget and returns a NAMED refusal
  (`FailureKind::ResourceLimit` + reason `"nest_list_memory_budget_exceeded"`) at the first step
  whose charged estimate exceeds the ceiling (k=9, derived in the file header) — never a partial
  form published as success; the honest channel keeps the last observable form for diagnosis.
- `mb03_desligar_explicitamente_zero_ilimitado` — requirement (5): setting
  `memory_budget_bytes = 0` explicitly turns the ceiling OFF (documented unlimited) and the same
  workload completes 15/15 steps — historical desktop behaviour by caller decision.
- `mb04_config_global_reconfigura_canais` — requirement (3): the lock-free global setter
  `set_default_limits()` (single-thread contract 902a475) reconfigures `fixed_point`/`fold_left`/
  `nest_while`; each route refuses with its OWN named reason token and counts only valid steps.
- `mb05_representativos_nao_recusam` — requirement (6): measured representative peaks (≤16 KB,
  `docs/memoria_embarcada_es32.md`) stay far below the budget even with the ×2 safety factor —
  `expand((x+1)^3)`, `simplify((x²−1)/(x−1))`, an 8-step doubling nest and a 10-element fold all
  complete without refusal.
- `mb06_transform_por_operacao_vs_teto_de_nos` — requirements (3)(6): with per-operation options
  the SAME load that historically stopped at the node ceiling (i=10, `NodeLimit`) now stops
  earlier at i=8 with `StopReason::MemoryBudget` — direct proof that the byte budget catches what
  `max_nodes` cannot (wide payloads), and `memory_budget_bytes = 0` per operation restores the
  historical node-ceiling refusal.

RED evidence recorded before implementation (probe `evidence/mem_budget_probe.cpp` at commit 6814bef):
`default memory_budget_bytes=0`; the 15-step doubling nest COMPLETED with estimated footprint
6,881,176 B and no refusal — the budget was off and no pre-allocation charge existed. Green state
pinned here: refusal named at k=9 under the 256 KB default.

---

## 12. `tests/transcendent_test.cpp` — digitized transcendentals (roadmap step 3)

Mission doc: `docs/transcendentes_digitados.md` (owner approval "Digitação de transcendentes:
Aprovar com restrições" in `docs/arbitragem_rodada_consolidacao.md`). Pins per requirement:

- `td01_numeric_origin_append_only` / `td02_origin_da_facade_rotula_todo_aproximado` —
  requirement (1): `NumericOrigin{Exact, MachineApproximation, ArbitraryApproximation}` is
  append-only (ordinals pinned by `static_assert`), public canonical names are stable strings, and
  the facade derivation `numeric_origin_of` labels EVERY approximation from its stored domain
  (`is_machine()`); `ArbitraryApproximation` stays a reserved appendix member.
- `td03_pi_digitizado_binario64` / `td04_e_digitizado_binario64` — requirement (2): bare pi/e close
  into a labeled `MachineApproximation`; the published doubles equal the binary64 rounding of the
  canonical decimal literals (derived through ANOTHER channel per CONVENTIONS M1, never copied
  from the implementation); method strings declare the auditable trajectory (Machin+Leibniz /
  factorial series over exact integer arithmetic).
- `td05_precisao_solicitada_vs_efetiva` — requirement (4): `effective_digits = min(requested,
  machine_working_digits())`, provenance fields come from the LIVE config, `digits<=0` refuses with
  the named reason `digits_invalid_request` (n_value mold).
- `td06_binary32_simulada_move_a_precisao` — precision is CONSULTED, never hardcoded: declaring
  binary32 moves `effective_digits` to 6, `mantissa_bits` to 24, `decimal_digits` to 7 on the same
  call, and the real deviation still fits inside the published bound.
- `td07_semantica_de_erro_witness` — requirement (2) witness pattern (recognize_rational/R5):
  `achieved_error == truncation + representation` and CONTAINS the real deviation; the binary64
  bound stays tight (< 1e-14 against a ~4.4e-16 ulp).
- `td08_promocao_aprox_para_exato_proibida` — requirement (3), non-negotiable: re-entering the
  digit through the facade keeps `to_rational() == nullopt`, kind stays `MachineReal`, the AST
  round-trip comes back labeled `~`, and `n_value(pi)` remains Unknown (no second truth).
- `td09_composicao_fica_adiada_com_nome` — requirement (6): composed forms refuse with the named
  `composed_transcendent_deferred` ([ADIADO] documented with the reopen trigger in the mission
  doc §4).

RED evidence recorded before implementation: the suite FAILED AT COMPILATION
(`fatal error: symmath/numeric/transcendent.hpp: No such file or directory`) — the API did not
exist (same mold as the machine_precision pin (a)). REPL-side RED: corpus 110's hand-written
expect diverged line 1 against the historical `<transcendent_not_digitized>` refusal. Green state
pinned here: 40 checks, 0 failures.

---

## Verification record (rewrite commit)

- Configure + build green: CMake 4.x + Ninja + MinGW (UCRT), fresh build dir `evidence/build-rw-core`.
- `ctest -R contract_core`: PASSED — 9 suites, 589 checks, 0 failures, in BOTH modes
  (default exception-free `SYMMATH_NO_EXCEPTIONS`, and `-DSYMMATH_ALLOW_EXCEPTIONS=ON` where every
  `EXPECT_REJECT` genuinely measures a throw).
- Function-length check: recorded here as HISTORICAL evidence — the gate script (`tools/function_length.py`)
  was later deleted with the whole `tools/` tree by owner decision, so nothing enforces it any more. At that
  commit it was green (no violation in the rewritten files; the baseline-registered violations were
  pre-existing library/example items outside this module).