# Mutation Testing Architecture

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: operadores semânticos fase 4/10 e build paralelo por worker ainda não implementados (L-OP1).

Baseline and results: `MUTATION_BASELINE.md`, `SURVIVING_MUTANTS_ANALYSIS.md`.
Operators: `MUTATION_OPERATOR_CATALOG.md`. Framework: `tools/mutation/mutate.py`.

## 1. Design principles (from mutation.md)

- **Extend, don't duplicate:** the pre-existing per-module runners
  (`mutation_expand_simplify.py`, `mutation_patterns.py`) were generalized
  into one engine; their mutant sets are ported, not rewritten. The orphaned
  `mutation_runner.py` (target `pattern_match.cpp`, deleted in consolidation
  Batch 2) is retired.
- **Never leave a mutant in the tree:** backup in memory, restore in
  `finally`, plus a clean rebuild of the default target at the end.
- **INVALID ≠ killed:** anchor not unique or build broken is excluded from
  all scores (mutation.md §25).
- **Targeted oracles first:** each mutant runs only the suites that exercise
  its target (recorded per mutant); a wider oracle is used for triage only.
  This was essential: `math_linalg` covers only vector geometry, so
  `rat_detail` mutants initially "survived" against the wrong suites.
- **Absence over guess:** a mutant that turns a refusal into a value (or a
  trap) is a kill target, not a curiosity — the highest-priority defect
  class in this codebase.

## 2. Architecture

```
tools/mutation/mutate.py
  CATALOG ── hand-authored semantic mutants (file, id, desc, anchor, mutant,
             build_target, suite_regex)
  --generate FILE ── conventional operators per unique source line
  run_campaign()
    1. snapshot originals
    2. per mutant: anchor-count check → apply → incremental build (-j12)
       → ctest -R suite → classify → restore
    3. finally: restore all + clean rebuild
    4. JSON results + score summary (stdout)
```

Components map to mutation.md §4: discovery (catalog + `--generate` scan),
generation (exact-text anchors with uniqueness proof), application
(in-place with guaranteed restore), compilation (Ninja incremental),
test selection (per-mutant suite regex), execution (ctest), failure
detection (ctest exit code), classification (KILLED/SURVIVED/INVALID),
persistence (JSON under `tools/mutation/`), reporting (stdout summary).

## 3. Tool selection

- **No external mutation engine** (Stryker/Mutmut are JavaScript/Python
  ecosystems; no C++-native tool fits the exception-free, header-heavy
  codebase better than the exact-anchor approach already proven by the
  existing runners). `clang-tidy`/`llvm-cov` are available for later phases
  but not required by the framework.
- **Build:** Ninja incremental rebuild per mutant (only the mutated TU +
  relink of the test target, ~5–15 s on this 1-CPU host).
- **Coverage:** `gcovr` on a Debug `-O0 --coverage` build (`build-cov/`)
  for the covered-code mutation score (see `MUTATION_BASELINE.md` §5).

## 4. Mutation generation strategy

- **Semantic (hand-authored):** guards, discards, sign/operator substitutions
  at mathematical decision points (catalog, §A of the operator catalog).
  Anchors are exact source text; a mutant whose anchor no longer matches
  exactly once is INVALID, never silently skipped — this caught anchor rot
  in E10/R04.
- **Conventional (generated):** relational, boolean, constant, and
  arithmetic token swaps per unique line (§B). First-match-per-line caps
  density; syntax-breaking mutants classify as INVALID by construction.
- **Not yet implemented:** loop-bound, assignment, return-value, dispatch,
  representation, and deletion operators (catalog §C backlog, sourced from
  `SEMANTIC_CONSOLIDATION_AUDIT.md` invariants).

## 5. Oracle strategy

- Internal suites are the primary oracle (exact-arithmetic checks, no
  epsilon for integers/rationals — `tests/CONVENTIONS.md`).
- The REPL corpus (394 cases, each run twice with determinism comparison
  inside `corpus_runner`) is the secondary, user-facing oracle; it is not
  run per mutant (adapter rebuild cost) but is run at every Phase 9
  validation. Known-failing case 359 (platform `long` width) is excluded
  from kill attribution.
- Mutation-guided test strengthening (Phase 8): survivors that are
  uncovered paths get pins (characterization suite / expand-factor suite);
  survivors that are proven equivalent are documented, not "fixed".

## 6. Execution strategy and performance

- Campaigns are bounded (catalog: 25 mutants; generated: 15–20 per file).
  Full catalog + two generated campaigns ran in this session at ~10–20 s
  per mutant on the 1-CPU host. Repository-wide execution (Phase 5, all
  modules) requires parallelizing across build directories (one Ninja
  build dir per worker) — not yet implemented; sequential campaigns are
  the current contract.
- Mutants are never committed; results are JSON artifacts under
  `tools/mutation/` (gitignored build dirs excluded).

## 7. Reproduction instructions

```sh
# Baseline (must be green first)
cmake --preset host-dev && cmake --build build -j12 && ctest --test-dir build -j12

# Hand-authored catalog (expand/simplify + rat_detail)
python3 tools/mutation/mutate.py --results tools/mutation/catalog_results.json

# Generated conventional mutants for one file
python3 tools/mutation/mutate.py --generate src/internal/rat_detail.cpp --max 20 \
  --build-target symmath_math_algebra \
  --suite '^math_algebra_consolidation_characterization$'

# Single mutant
python3 tools/mutation/mutate.py --only RD04
```

Exit code 0 iff no valid mutant survived. After any run, `git status` must
show no production file modified by the campaign itself.
