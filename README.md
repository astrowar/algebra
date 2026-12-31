# SymMath

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: teto `stack_budget` 512 e as 5 faces stub seguem decisão aberta (L-DEC-STACK); o restante é descrição vigente.

Exact symbolic algebra and calculus as a C++23 static library — purely functional, typed, and designed so that a result it cannot prove is reported as absence instead of a guess.

## Overview

SymMath implements computer-algebra operations over an immutable expression tree: construction, pattern matching and rewriting, polynomial and rational algebra, differentiation, integration, limits and series, equation solving, linear algebra, ordinary differential equations and opt-in approximate numerics. Every operation is a plain function from `Expression` values to `Expression` values (or to a small typed result struct). There is no global symbol table, no mutable registry, no hidden cache and no output parameter; calling an operation twice yields the same value, and the argument is never consumed.

The representation carries types, not text. Symbol identity is an `Identifier` token, numbers live in an exact tower (`Integer` ⊂ arbitrary-precision `Rational` ⊂ complex over ℚ(i) ⊂ explicitly requested `Numeric`), function names are the `FnKind` enumerator, reasons for failure are `FailureKind`, and resource exhaustion is `ResourceLimit`. Text exists only in the formatter (`format`, `format_into`) and in diagnostics. Equality is structural (`expr_equal`, `operator==`); nothing compares or parses strings.

The house rule that shapes everything else: **absence over guess**. An operation that cannot prove its result answers with a null `Expression`, a named refusal (`NotSupported`, `Unevaluated`, `OverBudget`, …) and, where relevant, explicit conditions. A fabricated value, or a status stronger than the proof allows, is treated as a defect even when tests are green. Invalid input traps (`abort`, or the platform hook `SYMMATH_TRAP`) rather than throwing; exceptions exist only as an optional host diagnostic build. The intended audience is firmware and systems developers who need exact mathematics inside a tight flash budget, plus researchers and tool authors who want deterministic, verifiable symbolic results without an interpreter runtime.

## Features

Names below are the current public API in `include/symmath/`; the umbrella header is `symmath/symmath.hpp`.

| Area | Public face |
|---|---|
| Core representation | `Expression` (shared node), `NodeType`, `symbol`, `number`, `rational(n, d)`, arbitrary-precision `Integer`, opt-in `Numeric`, `list`, `hold(HoldKind::All, …)` |
| Identity and ordering | `Identifier`, `identifier_generator`, deterministic `structural_order`, `expr_equal`, `node_invariants` |
| Assumptions | immutable `Assumptions` with `positive`, `real`, `nonzero`, conjunction via `&&` / `with` |
| Addresses and structural reads | `Index` family (`position`, `from_end`, `all`, `span`), `part`, `part_path`, `first`, `last`, `numerator`, `denominator` |
| Algebraic expansion and factoring | `expand`, `expand_all`, `factor`, `factor_terms`, `factor_list`, `factor_complete`, `factor_details` (partial factorization with residual cofactor), `factor_complex` (factorization over ℚ(i)) |
| Simplification | `simplify`, `full_simplify`, injectable `ComplexityFunction`, `TransformationScope {Automatic, Extended}`, `candidate_forms`, `best_candidate`, `refine` |
| Rational layer | `together`, `apart`, `cancel`, `domain_restrictions`, `rational_equivalent` |
| Polynomials | `collect`, `coefficient`, `coefficient_list`, `monomial_list`, `terms_list`, `degree`, `exponent`, `polynomial_gcd`, `polynomial_quotient`, `polynomial_remainder` |
| Gröbner bases | `groebner`, `polynomial_reduce`, `is_groebner`, `eliminate`, `ideal_contains`, `groebner_verify` — reduced monic bases over ℚ/GF(p), LEX/GRLEX/GREVLEX, with named resource-limit statuses |
| Trigonometry and complex | `trig_expand`, `trig_reduce`, `trig_factor`, `trig_to_exp`, `complex_expand`, `complex_conjugate`, `complex_abs` (exact arithmetic in ℚ(i)) |
| Rewriting engine | `match`, `match_with_bindings`, immutable `RewriteTable` (`rule_immediate`, `rule_delayed`, `with_rule`, `rules_for`), iterative `rewrite` with `EvaluationStrategy` and `ResourceLimits` |
| Functional composition | `map_terms`, `map_at_levels`, `apply_at_levels`, `replace_all`, `replace_part`, `replace_at_levels`, `select_subexpressions`, `nest`, `nest_list`, `nest_while`, `fold_left`, `compose`, `compose_functions`, `fixed_point`, `lambda`, `apply_function`, `substitute` |
| Differentiation | `differentiate` (single variable, orders, initializer-list variables, mixed partials), `derive_vector`, `operator_form`, `is_derivative_operator` |
| Integration | `integrate` with `ConstantPolicy`, `integrate_definite` over `IteratedRange`, `integrate_iterated`, Cauchy principal value via `IntegrateOptions`, typed `IntegrationResult` |
| Limits and series | `limit` with `LimitPoint` and `LimitStatus` distinguishing nonexistence, boundedness and unknown; `series`, `taylor`, `normal_series`, `compose_series`, `big_o`, `has_residual_term`, `truncate_to_order`, `series_sum` |
| Equation solving | `solve`, `solve_one` (scalar unknown), `solve_values`, `reduce_equations`, `find_instance`; Cardano/Ferrari closed forms plus typed `root_of(polynomial, k)` above degree four |
| Linear algebra | `Matrix`/`Vector`, Gauss–RREF, `linear_solve` with rank-based consistency proof, `inverse`, `determinant` (Bareiss over unbounded integers), `lu_factor`, `characteristic_polynomial`, `eigensystem`, `linear_programming` (simplex) |
| Ordinary differential equations | symbolic families `ode_solve_exact`, `ode_solve_ivp`, `ode_solve_homogeneous`, `ode_solve_bernoulli`, `ode_solve_power_series`, `ode_solve_ivp_laplace`; numeric `n_ode_solve` (tracked RK4); advanced faces `locate_ode_events`, `bvp_shooting`, `stiffness_diagnosis`, `ode_jacobian`, each guarded by `ode_advanced_available` |
| Opt-in numerics (`n_` prefix) | `n_value`, `n_roots`, `n_roots_system`, `find_root`, `find_root_bracketed` (the only proven root path: sign change plus continuity), `n_integrate`, `n_integrate_black_box`, `n_integrate_contour`, `n_sum`, `n_minimize`, `n_maximize` |
| Result discipline | `Approximation` with `BoundKind {Rigorous, Estimated, Unknown}`, `approximation_of`, `*_report` channels for provenance, normative `failure_matrix`, runtime truth table `declared_operations()` / `operation_is_stub()` |

## Quick start

Requirements: CMake ≥ 3.20 (presets), Ninja, um compilador C++23 no PATH (validado em MinGW-w64 GCC 16.2; em Windows adicione o `bin` do MinGW ao PATH antes). A biblioteca compila como alvo `symmath`. Todo preset exporta `compile_commands.json`.

```sh
cmake --preset normal                   # configure da build normal (build/)
cmake --build --preset normal           # compila a lib + todas as suítes
ctest --preset normal                   # suítes + demos (labels functional/stress)
./build/symmath_api_tour.exe            # tour executável da superfície pública

# verificação completa em um comando (lib + REPL + guard strings):
bash tools/full_check.sh
```

Duas configurações de build, sem diretórios ad-hoc (tudo ignorado pelo git, regenerável):

| Diretório | Preset | Papel |
|---|---|---|
| `build/` | `normal` | Build normal de host: Release + lib -O2, exception-free, testes |
| `build-esp32s3/` | `esp32s3` | Cross Xtensa (toolchain Expressif): MinSizeRel + `SYMMATH_OPTIMIZE_SIZE` — gera `ui/firmware.bin` flashável (bootloader + partições + app via esptool). MinGW **nunca** gera código ESP32 |

A UI (`ui/`, camada de texto C99 + adaptador REPL) é uma configuração ligada à build da lib: o preset `normal` compila lib + UI juntas (`SYMMATH_BUILD_UI=ON`); o preset `esp32s3` também inclui a UI (sem testes/exemplos).

Instalar a biblioteca (padrão open-source): `cmake --install build --prefix <dir>` (instala `libsymmath.a` + headers de `include/`).

Build options (all off unless stated):

| Option | Effect |
|---|---|
| (exceptions) | always off: `-fno-exceptions -fno-rtti` in every profile; invalid input traps via `SYMMATH_TRAP` |
| `SYMMATH_EMBEDDED_FLAGS` | `-ffunction-sections -fdata-sections` plus `--gc-sections` on every executable |
| `SYMMATH_NO_IO` | removes `operator<<` overloads from the headers; output only through `format_into` |
| `SYMMATH_OPTIMIZE_SIZE` | full size profile (cross ESP32-S3 only): `-Os`/`-Oz`, gc-sections, LTO on non-MinGW |
| `SYMMATH_TRACE` | diagnostic build collecting derivation steps through `trace_drain()` |
| `SYMMATH_DEV_OPT` | compiles only library translation units with `-O2` to speed up test runs (ignored in the embedded profile) |
| `SYMMATH_CCACHE` | use `ccache` as compiler launcher when found; degrades silently otherwise |
| `SYMMATH_LTO` | LTO in the embedded profile on non-MinGW GNU/Clang toolchains only (see Known limitations) |

A minimal consumer, written the way firmware writes it — no iostream, fixed buffers, `fwrite`:

```cpp
#include <symmath/symmath.hpp>

#include <cstdio>
#include <string>

using namespace symmath;

namespace {
void emit(const std::string& text) { std::fwrite(text.data(), 1, text.size(), stdout); }
// Presentation helper only: every verification uses the original tree, not this string.
std::string show(const Expression& value) { return format(simplify(value)); }
}  // namespace

int main() {
  const Expression x = symbol("x");

  emit(std::string("format       : ") + format(pow(x + number(1), 3)) + "\n");
  emit(std::string("expand       : ") + format(expand(pow(x + number(1), 3))) + "\n");
  emit(std::string("factor       : ") + format(factor(pow(x, 3) - 6 * pow(x, 2) + 11 * x - 6)) + "\n");
  emit(std::string("differentiate: ") + show(differentiate(sin(x) * x, x)) + "\n");

  // Integration returns a typed status; absence is named, never thrown.
  const IntegrationResult primitive = integrate(x * sin(x), x);
  emit(std::string("integrate    : resolved=") + std::to_string(primitive.resolved()) +
       " status=" + integration_status_name(primitive.status) + "\n");

  // Symbolic solve: each root is a Replacement that substitutes back exactly.
  const SolutionSet roots = solve_one({cond_equal(pow(x, 2) - number(2), number(0))}, x);
  emit(std::string("solve        : status=") + solve_status_name(roots.status) +
       " count=" + std::to_string(roots.size()) + "\n");
  for (const auto& solution : roots.solutions)
    for (const Replacement& replacement : solution)
      emit(std::string("            x = ") + show(replacement.to) + "\n");

  return 0;
}
```

Verified output at tag `v0.4.0` (host Release, linked against `libsymmath.a`):

```text
format       : pow(add(x,1),3)
expand       : add(1,mul(3,x),mul(3,pow(x,2)),pow(x,3))
factor       : mul(add(-1,x),add(-2,x),add(-3,x))
differentiate: add(mul(cos(x),x),sin(x))
integrate    : resolved=1 status=closed
solve        : status=complete count=2
            x = mul(-1,pow(2,1/2))
            x = pow(2,1/2)
```

Working examples live in `examples/`: `embedded_min.cpp` (smallest possible consumer, used as the flash meter), `demo_solve_verify.cpp` (solve, then re-verify each root by exact substitution), `demo_integral_quadrature.cpp`, `demo_limit_two_routes.cpp`, `demo_ode_adaptive.cpp`, `wolfram_recipes.cpp`, `quartic_oscillator.cpp`, `physics_throw.cpp`, `api_tour.cpp`. All of them are registered in ctest, so their output is part of the contract.

## Interactive REPL

The text layer lives under `ui/` and is built together with the library: the `normal` preset includes it (`SYMMATH_BUILD_UI=ON`, `add_subdirectory(ui)`), so lib + UI + REPL corpus come from a single build in `build/`. Its core is pure C99 (no malloc, no stdio, no C++ headers); only the adapter links the library.

```sh
cmake --preset normal && cmake --build --preset normal   # lib + UI (build/smu_adapter.exe)
ctest --preset normal                                     # lib + UI suites
./build/smu_adapter.exe --selftest                        # integration check
```
```

`smu_adapter` modes and session features:

| Feature | Behaviour |
|---|---|
| interactive REPL | startup banner with version, repository revision and confirmed-catalog counts (suppressed in `--script` and `--selftest`) |
| multiline continuation | unclosed `(`/`[` switches to a `... ` prompt; EOF with open delimiters reports a named delimiter error, accumulated source capped at `SYM_UI_CONT_MAX_LEN` (1024 B by default) |
| session variables | `a = x^2` binds; `eval(a*3)` resolves the whole chain; `:vars` lists bindings; collisions with catalog names are named refusals |
| `_` slot | holds the last evaluable result (`_ + 1`) |
| one-shot code | `smu_adapter -c "a=x^2; b=a*3; eval(b)"` runs `;`-separated instructions, results to stdout, errors to stderr, exit codes documented; mutually exclusive with `--script` (exit 2) |
| session commands | `:help`, `:vars`, `:hist`, `:banner`, `:clear`, `:quit`; `:help` lists families with examples drawn from the confirmed catalog |
| history and line editing | arrow-key history, Ctrl+C clears the line without exiting, `hist` numbers entries |
| suggestions | near-miss names produce `did you mean 'X'?` (short edit distance); with no nearby candidate nothing is suggested |

The parser accepts a closed catalog: 16 functions (`sin cos tan exp log gamma abs arcsin arccos arctan sinh cosh tanh erf floor sign`) and 3 constants (`pi e i`). Names outside it become symbols or named errors, never guesses. Documentation: `ui/docs/cli_extensions.md` (feature register), `grammar.md`, `interface_contract.md`, `discovery.md`, `limits.md`, `measurements.md`, `porting.md`.

## Embedded / device profile

Target class: ESP32-S3 (Xtensa, ~1 MiB program memory). The flashable image is built only with the Expressif cross toolchain (`esp32s3` preset) — MinGW never generates ESP32 code; host measurements are only size proxies, never firmware forecasts.

Canonical recipe (the flags below are what `SYMMATH_OPTIMIZE_SIZE` adds on top of `MinSizeRel`):

```sh
cmake --preset esp32s3                  # MinSizeRel + SYMMATH_OPTIMIZE_SIZE (cross Xtensa)
cmake --build --preset esp32s3          # gera ui/firmware.bin flashável
```

The profile applies `-Os` then `-Oz`, `-fno-threadsafe-statics`, `-fno-ident`, no unwind tables, `-fno-inline-functions-called-once`, LTO (cross only), and links with `-T esp32/esp32s3.ld`; `esptool elf2image` then produces `ui/firmware.bin`. Link the whole `libsymmath.a`: `--gc-sections` already prunes to the exercised surface, so unused subsystems contribute zero bytes.

Measured stripped sizes at HEAD artifacts (bytes):

| Consumer | Stripped | Note |
|---|---:|---|
| `embedded_min` | 48,654 | node building plus formatting; the smallest reachable image |
| `demo_ode_adaptive` | 106,510 | ODE subset |
| `wolfram_recipes` | 157,198 | recipe corpus |
| `demo_limit_two_routes` | 210,446 | limit faces |
| `demo_solve_verify` | 259,086 | solver subset |
| `physics_throw` | 275,470 | physics scenario |
| `quartic_oscillator` | 297,486 | quartic solver path |
| `symmath_math_calculus` | 335,886 | calculus suite binary |
| `demo_integral_quadrature` | 349,198 | integration subset |
| pinned `app_cs` consumer | **451,598** | integration + derivative + limit + symbolic solve + `linear_solve` |
| `symmath_math_ode_families` | 493,582 | symbolic ODE families |
| `symmath_api_tour` | 784,398 | exercises the whole surface |

Two application-side rules matter more than any compiler flag:

1. Keep iostream out of the consumer. Writing through `fputs`/`fwrite`/`std::string` instead of `printf` saved 26,112 stripped bytes (24,256 section bytes) on the pinned probe with byte-identical output — more than every library-side experiment of the API-slimming round combined.
2. Budget by composition, not by library. The integration engine dominates the ladder (~383 KiB of the pinned consumer before the latest size rounds); a consumer that never calls symbolic `solve` stays far below one that does. Drop the symbolic `solve()` call and about 102 KiB leaves the link; drop `linear_solve()` and roughly 1 KiB remains saved.

Full measurement setup, per-intervention deltas, refusals with data and capability-tiering analysis: `docs/size_ledger.md`.

## Architecture

```text
include/symmath/     public headers, one directory per module (umbrella: symmath.hpp)
src/core/            Expression nodes, Identifier, Integer/Rational/Numeric, assumptions,
                     attributes, format, index kinds, equivalence, complexity, failure channels,
                     trap, node invariants
src/engine/          patterns and bindings, rewrite rules and definitions, immutable tables,
                     composition, level traversal, resource limits, status/diagnostics
src/algebra/         expand/factor/simplify, exact rational layer, polynomials, trigonometric
                     identities, complex arithmetic over Q(i), structural reads
src/calculus/        differentiation, integration engine, limits, series with typed residuals
src/solver/          equation solving, Cardano/Ferrari detail, trigonometric solve, exact ODE
                     classes and special-function faces
src/linalg/          matrices, exact linear solve, eigen decomposition, linear programming
src/numeric/         opt-in approximate evaluation, root finding, quadrature, sums, ODE stepping,
                     optimization
src/internal/        shared machinery, not part of the public surface: poly_canon (canonical
                     polynomial kernel), fn_catalog (table-driven function metadata),
                     trig_identities, text (the single formatting boundary), node_build, walk,
                     stack_budget, canon_flat_map, small_sort, rat_detail, sqrt_detail
tests/               three-runner layout, one file per area, self-registering suites
examples/            consumers that double as regression tests
ui/                  standalone C99 text layer + optional C++ adapter (unidirectional dependency)
esp32/               Arduino sketches: SymMath REPL for M5Stack Cardputer ADV (ESP32-S3); self-contained copies of lib/ui sources + measured port notes (NOTES.md/README.md)
```

Dependency direction is strictly outward: modules may depend on `internal`, never the reverse, and `ui/` includes library headers while the library never includes anything from `ui/`.

## Testing

Four consolidated binaries carry the suite registrations; the examples run as tests too. Measured at HEAD on the host profile:

| ctest name | Contents | Suites | Checks | Failures |
|---|---|---:|---:|---:|
| `contract_core` | core representation, symbols, numbers, context, format, integrity, domain contracts, stack budget, foundation and failure-matrix pins, output serialization | 12 | 1,076 | 0 |
| `math_calculus` | definite-integral pole audit (soundness gate of the integration regressions) | 1 | 54 | 0 |
| `math_ode_families` | symbolic ODE family contracts | 1 | 74 | 0 |
| `math_ode_advanced` | advanced ODE face contracts (events, shooting, stiffness, Jacobian) | 1 | 61 | 0 |
| `api_tour`, `embedded_min`, `physics_example`, `wolfram_recipes`, `quartic_oscillator`, `demo_*` | examples and demos as executable specifications | 9 binaries | — | 0 |

Measured at HEAD: the host build passes **41/41 ctest entries**. The UI core build (`ui/build`) passes 9/10 — `test_session` still expects the old "86 funcs" banner (catalog is now 123 functions). The adapter build (`ui/build-adapter`) passes 383/394; the 11 remaining failures are pre-existing golden drift, listed in `ui/README.md` ("Estado medido") and confirmed on a clean tree — they are not regressions of the motor, which improved after the goldens were recorded.

Both profiles are expected to pass, and now do: the decimal-digit publication policy was unified so that host and embedded behaviour is identical. Earlier revisions carried a genuine tension here — the embedded profile compiled out the libc float conversion, which made 16 digit-related assertions fail there while passing on host. Those pins were re-anchored once (never loosened), and the libc fallback was removed from the library entirely. See `docs/size_ledger.md` §13.

Test conventions, naming rules (R1–R6), methodology (M1–M5) and API usage rules (A1–A5) are specified in `tests/CONVENTIONS.md`; the golden sources are cited per assertion (Gradshteyn & Ryzhik tables under `docs/reference/integral_tables/`, plus the transcribed cycle corpora).

## Documentation index

Only files present in the tree are listed here.

| Path | Content |
|---|---|
| `agents.txt` | language and communication policy, house rules, mission protocol |
| `SYMMATH_ROM_IMPLEMENTATION.md` | brief and measurement contract for the flash-reduction programme (~1 MiB device class, no ROM-to-RAM decompression) |
| `docs/size_ledger.md` | size ledger: baseline, every intervention with signed deltas, refusals with data, capability-tiering analysis, digit-publication policy (§13) |
| `docs/archive/MIGRATION.md` | old-name → new-name table for the API-consistency refactor |
| `docs/design_review.md` | design review that produced the rename classes A/B |
| `docs/consulta_wolfram_decisoes.md` | Wolfram-language reference decisions and how they map onto this API |
| `docs/audit_ode_cycle.md` | audit record of the ODE cycle |
| `docs/bugfix_shc248.md` | case record for the SHC-248 fix |
| `docs/tests/*.md` | per-area test guides: `core`, `algebra`, `engine`, `calculus`, `solver`, `linalg`, `adversarial`, `cross_domain`, `corpus`, `regressions`, `scenarios`, `ode_familias_simbolicas`, `ode_avancado_numerico`, `runner_schema` |
| `docs/reference/integral_tables/` | Gradshteyn & Ryzhik integral tables transcribed page by page (265 pages), the golden source for integration |
| `docs/reference/*.md`, `*.jsonl` | proof corpora, gap analyses and pinned measurement evidence (kept verbatim, including historical names) |
| `docs/mathScript/*.md` | one page per Wolfram function considered, used as the coverage checklist |
| `docs/archive/**` | retired designs and questionnaires, kept for history |
| `tests/CONVENTIONS.md` | naming, methodology and API-usage conventions |
| `ui/README.md`, `ui/docs/*.md` | text-layer contract, grammar, CLI extensions, limits, measurements, porting notes |
| `esp32/NOTES.md`, `esp32/README.md` | measured ESP32-S3 port pitfalls (-Oz boot break, 8KB loop-stack, pre-scheduler TLS) + portable build/flash commands |

## Known limitations

Stated plainly, because the absence channel is part of the product:

- **Operations that report absence today.** `operation_is_stub()` currently names five: `ExpToTrig`, `FunctionExpand`, `ComplexExpand`, `LimitMultivariate` and `IntegrateOverRegion` (the last has no public API at all — a formal gap). Everything else in `declared_operations()` is implemented; runtime truth is authoritative over documentation.
- **Beta reduction does not exist.** `lambda` and `apply_function` build trees; there is no user-head dispatch, so replacing an operator head works only for structural `NodeType` operators.
- **Decimal digits are a frontend responsibility.** The library publishes exact digits inside integer-arithmetic reach (about `1.8446744073709e13` at six decimals) and honest absence outside it — the dump face emits `<numeric-fora-de-range>` and `Numeric::to_string()` returns an empty string. Behaviour is identical in every build profile; no false zero is ever published.
- **Recursion depth is bounded and the bound is a pending decision.** `stack_budget_max_depth()` returns 512. Under the contractual embedded profile the audited working ceiling was bisected to N\* = 202, costing roughly 6.5–13 KB of stack for recursive destruction, which does not fit a 3.5–4 KB task stack. Choosing between reducing deep cases, enlarging the stack or iterativizing destruction is an owner decision, not an implementation detail.
- **LTO is unavailable on MinGW/COFF.** Relaxed-guard rebuilds fail with an internal compiler error during link-time optimization (`binds_to_current_def_p`, `lto1.exe`); the `SYMMATH_LTO` option is therefore guarded to non-MinGW GNU/Clang toolchains.
- **No linker-level folding on COFF.** GNU ld does not deduplicate identical template bodies across objects, so container instantiations are centralised by explicit instantiation and `extern template` declarations instead. Consequence: header-only consumers must link `libsymmath.a` for those shapes. A host Release build also grows by roughly 35 KB relative to the embedded recipe, recorded as a proxy tradeoff.
- **Arena/pool ownership was refused with measurement.** Every public result escapes as an independently owned node (conditions, provenance, auxiliary expressions), so a slab backend would carry two representations through the heaviest path while the entire `shared_ptr` machinery measures under 2 KB in the image. The lifetime contract cannot be stated at operation boundaries without a collector.
- **Further flash reduction requires a capability decision.** Removing one heavy integration family (principal-value path, trigonometric solve families, trigonometric identity engine, or integral families) lands the pinned consumer under 500 KiB; removing none keeps it at 451,598 bytes. That tiering is an owner decision (INT-SZ-5 / R3 in the ledger).
- **Approximate numerics are opt-in and bounded.** Only `find_root_bracketed` carries a genuine proof path (sign change plus continuity). Other approximate faces report how their error bound was obtained (`Rigorous` requires exact or proven arithmetic; `Estimated` marks classical adaptive estimation); an estimate is not reported as a proof.
- **Version string lag — reconciled, and the rule keeps it that way.** `symmath_version()`, the CMake `project(symmath VERSION …)` and the release tag move together in the same commit; at this release all three read **0.6.0 / v0.6.0**. The lag recorded here earlier (`0.3.0` against `0.4.0`) was closed in code rather than papered over.

## Versioning

Current release tag: **v0.5.0** (ordem direta do dono, 28/dez/2026). Measurement history, per-intervention deltas and the reasoning behind each size or behaviour decision live in `docs/size_ledger.md`; API renames are tabulated in `docs/archive/MIGRATION.md`. House rules for contributors — additive-only public headers, golden data never loosened, pending decisions never taken by an executor, measure before claiming — are in `agents.txt`.