# Fragment — [D6-move] Pure relocation of exact_sqrt into shared internal code

Owner queue item 2026-12-16 round 2 ("move pure exact_sqrt"; owner decision record §plan-dispatch
item 2: "move puro exact_sqrt ⇒ ACIONÁVEL (commit próprio, goldens verificados, antes de qualquer regra
nova)"). Refactor review stays separate from rule review: NO new rules are added in this commit.

## What moved (byte-identical bodies; zero behavior change)
- New shared home: `src/internal/sqrt_detail.hpp` / `src/internal/sqrt_detail.cpp`, namespace
  `symmath::detail` (house convention of the internal detail pairs, precedent rat_detail). Contains
  `exact_sqrt(const Rational&)` and its only dependency `isqrt_floor(const Integer&)`, copied VERBATIM
  from src/solver/solve_detail.{hpp,cpp} (comments translated to formal English per the Language
  Guidelines; arithmetic identical).
- `src/solver/solve_detail.hpp`: the two declarations became inline FORWARDING aliases to
  symmath::detail with an explicit [D6-move] comment — legacy name `solver_detail::exact_sqrt` keeps
  byte-identical behavior so untouched call sites compile without edits.
- Migrated call sites (clean files only): `src/linalg/eigen.cpp:573` (radical-split guard),
  `src/numeric/roots.cpp:334` (discriminant route; include swapped to internal/sqrt_detail.hpp),
  `src/solver/cardano_detail.cpp` four sites (:124/:272/:351/:453) qualified to `detail::`.
- Registration: one additive line in CMakeLists.txt (my hunk staged alone; a foreign concurrent hunk in
  the same file was left unstaged) and tools/modules.manifest core-numbers line extended with the two
  new files (every file under src/ belongs to exactly one module — gate module_budget coverage kept).

## Blocked-with-reason (per dispatch instruction)
- `src/calculus/integ_detail.cpp` call sites (:429/:739/:940/:1348) NOT migrated: the file carries paused
  FOREIGN WIP (uncommitted modifications observed at dispatch time; house rule forbids staging or editing
  it while another front owns it). The forwarding alias above keeps those calls compiling with identical
  behavior; the migration is registered here as BLOCKED-WITH-REASON and should be completed in a follow-up
  commit once the foreign WIP lands or is released.
- `src/calculus/integrate.cpp` needs NO migration: it includes solve_detail.hpp only for DensePoly /
  univariate_coeffs, never for exact_sqrt (verified by grep pre-edit).

## Gates measured (§7 discipline; isolated pristine extraction)
Extraction tree `tmp/exec-d6move` (HEAD archive + ONLY this batch's diff applied, `-C` explicit):
- Full ctest on the patched pristine extraction: **31/31 green** (NO_EXCEPTIONS profile) and
  **31/31 green** (SYMMATH_ALLOW_EXCEPTIONS=ON profile). Golden pins D01/D04 live inside the equivalence
  suites covered by these runs and stayed green.
- Dual-library PARITY probe (`parity.cpp` linked against base-build (pre-move HEAD lib) vs build
  (post-move lib)): nroots x²+4 / x³−x completeness, eigensystem pair count/failure, integrals
  ∫dx/(x²+1)=arctan(x) and ∫dx/(2x+1)=½·log(2x+1) — output **byte-identical** (diff empty).
- function_length --check RC=0 (no violation beyond baseline). Warning-free builds in both profiles.
- Module budget delta declared (directive 6): artifact = libsymmath.a, target = symmath, toolchain =
  MinGW-UCRT/g++ 16.2, flags = Release + SYMMATH_DEV_OPT=ON, Δ = +3,172 B (3,867,724 → 3,870,896;
  +0.08%); LTO row N/A for gate builds. Expected magnitude: one extra translation unit plus symbol
  indirection; the removal of the definitions from solve_detail.cpp offsets part of it.

## Follow-ups registered (not done here, on purpose)
1. integ_detail.cpp call-site migration (blocked-with-reason above) + alias removal once no caller
   remains — single small commit when the foreign WIP clears.
2. Pre-existing DUPLICATE of isqrt_floor in src/algebra/expand_factor_detail.cpp:43 was observed but NOT
   touched (out of scope for a pure move; deduplication would be a behavior-neutral refactor deserving
   its own commit and reviewer).