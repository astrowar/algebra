# Mutation Testing Baseline (Phase 1)

> **Registro histórico (congelado):** baseline medido em HEAD `13debc84`
> (2026-12-23) — os números abaixo descrevem o estado *daquela* campanha
> (Fases 1–9 concluídas em `778149b3`), não o HEAD atual (`32b52bad`).
> Não usar como estado vigente.

Established after the consolidation TODO was completed. All numbers below are
measured on this host, not quoted from history. Mutation campaigns (Phases 2–5)
must classify a mutant as detected only when the same failure does **not**
occur on this unmodified baseline.

## 1. Revision and working tree

- HEAD: `13debc84` (`add correcction prompt`, on top of `ea43dac7`).
- Working tree: **44 changed/untracked paths** at baseline time, all from the
  consolidation work (`TODO_CONSOLIDATION.md`): 20 DONE batches + 19 evidence-backed
  NO-ACTION items. Production changes include `src/internal/iterate.hpp` (new),
  `src/internal/poly_divrem.hpp` (new), `Assumptions::has_negative`,
  `numeric_core` delegation, `poly_div`/`pv_divrem` unification, ESP32 UI
  regeneration, and the `pattern_match` module deletion. The baseline is
  therefore the *post-consolidation* tree; the pre-consolidation baseline is
  recoverable at `ea43dac7`.
- No mutated production code is committed by this mission (mutation.md §29).

## 2. Execution environment

| Item | Value |
|---|---|
| Host | Linux x86_64, 1 CPU (cgroup), 125 GiB RAM |
| C++ compiler (primary) | GCC 11.4.0 (`/usr/bin/g++`) |
| C++ compiler (embed) | Clang 14.0.0, built against libstdc++-11 headers (`-nostdinc++ -I/usr/include/c++/11 …`) — clang 14 + libstdc++ 13 headers are incompatible |
| Build system | CMake 3.30.2, Ninja 1.11.1 |
| Coverage tools | `gcovr`, `lcov`, `genhtml`, `llvm-cov` (installed) |
| Linkers | GNU `ld` only — **no `ld.lld` / `mold`** (wsl-embed LTO+mold recipe not exercised) |
| `arduino-cli` | not installed (ESP32 sketches unbuildable here) |

## 3. Build configurations used

| Config | Preset / flags | Result |
|---|---|---|
| `host-dev` | Release, `SYMMATH_DEV_OPT=ON` (`build/`) | `libsymmath.a` 5.7 MB |
| `host-embed` (clang) | MinSizeRel, `SYMMATH_EMBEDDED_PROFILE=ON` (`build-embed-clang/`) | `embedded_min` stripped **162,248 B**; `symmath_api_tour` stripped **961,192 B** |
| `host-embed` (GCC) | MinSizeRel + profile | **Not buildable**: `-Oz` rejected by GCC 11.4.0 (`CMakeLists.txt` — pre-existing) |
| `wsl-embed` | MinSizeRel + `SYMMATH_EMBEDDED_FLAGS/PROFILE/LTO/MOLD` | Not attempted (no mold/lld) |
| Coverage | Debug `-O0 --coverage` (`build-cov/`) | 216 `.gcda` files |

## 4. Test results (unmodified baseline)

| Suite | Build | Result | Time |
|---|---|---|---|
| Root `ctest` (39 tests) | `host-dev` Release | **39/39 passed** | 7.9 s |
| Root `ctest` (39 tests) | `build-cov` Debug `-O0 --coverage` | **39/39 passed** | 33.4 s |
| UI C unit tests (10) | `ui/build` (no adapter) | **10/10 passed** | 0.11 s |
| REPL corpus (394) | `ui/build-adapter` (`SMU_BUILD_ADAPTER=ON`, `build/libsymmath.a`) | **393/394** | 5.4 s |

### Known baseline failure (pre-existing, platform-dependent)

`repl_corpus_359_bigint_recusa_nomeada`: input `2147483648` (2³¹) is accepted
as exact on Linux (`long` is 64-bit) but refused with `integer_fora_do_alcance`
on the golden's Windows host (`long` is 32-bit) in
`ui/adapter/adapter_convert.cpp::number_from_text`. Unrelated to consolidation
changes. A mutant that only flips this case must not be scored as detected by
the corpus alone; the corpus run for mutation scoring should record this as a
known-failing case and exclude it from kill attribution.

### Known baseline warnings

- `CanonBudget` missing `atom_memo` initializer (`roots.cpp:147`,
  `ode_exact.cpp:482`) — pre-existing.

## 5. Coverage baseline (fresh, `build-cov`)

Method: `cmake -S . -B build-cov -G Ninja -DCMAKE_BUILD_TYPE=Debug
-DCMAKE_CXX_FLAGS='--coverage -O0' -DCMAKE_EXE_LINKER_FLAGS='--coverage'`,
full `ctest -j12`, then `gcovr --filter '.*/src/.*'`. Only the 128 `src/`
files with `.gcda` data are counted (header-only internals without a TU are
not in the denominator — see limitation 3 below).

| Area | Covered / Total | % |
|---|---|---|
| `src/core` | 2,128 / 2,276 | 93.5% |
| `src/internal` | 2,319 / 2,536 | 91.4% |
| `src/calculus` | 7,708 / 9,175 | 84.0% |
| `src/algebra` | 3,922 / 4,893 | 80.2% |
| `src/numeric` | 2,420 / 2,978 | 81.3% |
| `src/inequalities` | 1,031 / 1,327 | 77.7% |
| `src/solver` | 4,578 / 6,313 | 72.5% |
| `src/engine` | 949 / 1,397 | 67.9% |
| `src/linalg` | 1,196 / 2,311 | **51.8%** |
| **Total** | **26,251 / 33,206** | **79.1%** (branches 61.0%) |

Lowest files (< 70%): `src/linalg/eigen.cpp` 16.9% (95/561), `src/algebra/factor.cpp`
33.3%, `src/linalg/linear_programming.cpp` 46.5%, `src/engine/rules.cpp` 41.3%,
`src/solver/solve.cpp` 55.1%, `src/linalg/solve.cpp` 56.6%,
`src/algebra/polynomial.cpp` 56.7%, `src/solver/cardano_detail.cpp` 60.2%,
`src/solver/ode_special.cpp` 61.4%. The dated `docs/coverage_solver_calculus_numeric_inequalities_core.md`
(38/38 + 390/390 at that time) is superseded by this measurement; note
`src/linalg` was excluded there by owner decision and is the largest blind spot.

## 6. Existing mutation infrastructure (to extend, not duplicate)

| Tool | Target | Status at baseline |
|---|---|---|
| `tools/mutation_expand_simplify.py` | `src/algebra/expand.cpp`, `simplify.cpp` — semantic mutants, per-mutant rebuild + targeted suite | **Live** |
| `tools/mutation_patterns.py` | engine patterns | Live (verify in Phase 2) |
| `tools/mutation_probe.py` | probe harness | Live (verify in Phase 2) |
| `tools/mutation_match.py`, `tools/mutation_match_harness.cpp`, `tools/mutation_runner.py` | `src/internal/pattern_match.cpp` | **Orphaned by Batch 2** — the target module was deleted as dead-by-default; `mutation_runner.py` now points at a non-existent file. Must be retired or retargeted in Phase 2 |
| `tools/mutation/` (`.txt` results, `run_mutation.sh`, Wolfram `.wls` goldens) | historical campaigns | Historical data only |
| `tools/cov_report.py` | gcov JSON summarizer (expects `C:/dev/algebra`) | Needs path fix for Linux use |

Shared design of the live tools (adopted as the Phase 2 template): apply a
single mutant as an exact-text replacement with backup/restore in `finally`,
rebuild only the affected target, run the targeted suite, classify
killed / survived / invalid (build broken ≠ killed), never leave a mutant in
the tree. `mutation_runner.py` documents the X18 equivalent-mutant precedent
(occurs-check / rebind defense-in-depth).

## 7. Mutation score definitions (per mutation.md §25)

- **Raw mutation score** = killed / (all valid executable mutants), uncovered
  included in the denominator.
- **Covered-code mutation score** = killed / mutants at executed locations
  only (locations per §5 coverage).
- **Adjusted mutation score** = raw score excluding only *proven* equivalent
  or *proven* unreachable mutants, with the exclusion list published in
  `SURVIVING_MUTANTS_ANALYSIS.md`. Suspected equivalents stay in the denominator.
- **REPL mutation score** = corpus (394 cases, minus known-failing 359) kill
  rate, measured independently of the internal suites.
- **Semantic mutation score** = kill rate restricted to mathematical
  (domain-aware) operators, reported separately from syntactic operators.
- **Deletion mutation survival rate** = fraction of deletion mutants that
  survive; reported as a redundancy signal, not as a quality score.

## 8. Known baseline limitations

1. **No mold/lld** — the `wsl-embed` ROM recipe (LTO + mold) is unmeasured;
   embed numbers are clang `-Oz` only.
2. **GCC embed preset broken** (`-Oz`) — pre-existing; clang baseline is the
   only embed measurement.
3. **Coverage denominator** counts only files with `.gcda` data (128 `src/`
   files); header-only internals and `ui/`/`examples/` are not in the
   percentage. UI corpus coverage was not measured.
4. **One known corpus failure** (359) — platform-dependent `long` width.
5. **Mutation tools are per-module** (expand/simplify, patterns) with exact
   text anchors; there is no general operator framework yet — that is Phase 2.
6. **Working tree uncommitted** — the baseline includes consolidation changes
   not yet committed; campaigns must record the exact `git status` snapshot.
