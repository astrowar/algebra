# Size Ledger — size-reduction mission ledger

Official language of this document: English (agents.txt). Every number below comes from a
reproducible command recorded in §1. Non-exact evidence is labeled as such.

## 1. Measurement setup (reproducible)

Toolchain measured on this host: GCC 16.2.0 (MinGW-W64 x86_64-ucrt-posix-seh, Brecht Sanders
r3), CMake 4.3.3, GNU binutils (objdump/nm/strip). Two dedicated build directories were
created for this mission (older build-* dirs untouched):

```
cmake -G "MinGW Makefiles" -S . -B build-size-host  -DCMAKE_BUILD_TYPE=Release -DSYMMATH_CCACHE=ON
cmake -G "MinGW Makefiles" -S . -B build-size-embed -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_CCACHE=ON
```

Commands used per measurement:

- File size: `stat -c %s <exe>`; flash-equivalent = `strip --strip-all` copy (COFF symbol
  tables do not go to flash; README convention kept: raw exe stays for ctest, `.stripped.exe`
  is the shipped number).
- Sections: `objdump -h <exe>` filtered to `.text/.rdata/.data`.
- Symbols: `nm --size-sort -S` (top-N), grouped by origin class with an awk classifier
  (`_ZN7symmath*` vs std containers/algorithms vs ABI/runtime).
- Archive attribution: `nm --print-file-name --size-sort -S --defined-only libsymmath.a`
  aggregated per member object; per-exe contribution by symbol-set intersection between each
  `CMakeFiles/symmath.dir/src/**/*.obj` and the linked executable.
- Raw logs kept under `evidence/size-baseline/` (not committed): `baseline_all.txt`,
  `final_all.txt`, `sections_host.txt`, `sections_embed.txt`, `topsyms_embed.txt`,
  `ctest_host_final.txt`, `ctest_embed_final.txt`.

## 2. Baseline (before any intervention)

### 2.1 Executable sizes, KiB (host = Release default; embed = MinSizeRel + EMBEDDED_FLAGS + EMBEDDED_PROFILE)

| Executable | host raw | embed raw | embed stripped (flash number) |
|---|---:|---:|---:|
| symmath_api_tour | 2871.1 | 1516.7 | **897.5** |
| physics_throw | 1403.3 | 639.2 | 316.0 |
| quartic_oscillator | 1715.9 | 684.0 | 335.5 |
| wolfram_recipes | 1417.2 | 448.7 | 178.5 |
| embedded_min | 465.4 | 151.0 | 48.0 |
| demo_integral_quadrature | 1895.8 | 1092.8 | (no strip artifact at baseline) |
| demo_limit_two_routes | 1382.6 | 818.6 | (no strip artifact at baseline) |
| demo_ode_adaptive | 649.8 | 442.2 | (no strip artifact at baseline) |
| demo_solve_verify | 1270.5 | 735.2 | (no strip artifact at baseline) |

Library pre-link: `libsymmath.a` = 82 member objects, ~506.3 KiB of defined code
(embed profile, sum of `nm` sizes).

### 2.2 Section breakdown (embedded profile, stripped where available)

| Executable | .text | .rdata | .data |
|---|---:|---:|---:|
| symmath_api_tour.stripped | 850.8 | 31.9 | 2.8 |
| physics_throw.stripped | 289.6 | 10.7 | 2.4 |
| quartic_oscillator.stripped | 303.2 | 15.8 | 2.6 |
| wolfram_recipes.stripped | 151.9 | 12.2 | 2.5 |
| embedded_min.stripped | 30.0 | 4.5 | 2.2 |

Host profile adds `.pdata`+`.xdata` (~85–96 KiB on api_tour) and runs at `-O2` with
exceptions+RTTI: api_tour host `.text` = 2306.5 KiB.

### 2.3 Where the bytes live (grouped symbol classes)

| Class | api_tour embed | api_tour host |
|---|---:|---:|
| symmath code | 414.2 KiB (1045 syms) | 1201.7 KiB |
| std template instantiations (map/vector/string/sort over symmath types) | 341.8 KiB (1623 syms) | 903.2 KiB |
| other C++ ABI (tour's own sections, vtables, helpers) | 88.6 KiB | 172.2 KiB |
| CRT/misc thunks | 48.9 KiB | 144.4 KiB |
| mingw runtime | 5.6 KiB | 28.7 KiB |

Structural conclusion: only ~49% of the embedded api_tour image is SymMath's own code; the
rest is inline template instantiation cost driven by the public data shapes
(`std::map<std::string,…>`, `std::vector<Expression>`). No iostream/locale residue is linked
into api_tour (verified by `nm` search); `SYMMATH_NO_LIBC_FLOAT` keeps `__gdtoa`/`__pformat_*`
out of the library path (they remain only in binaries whose own example code printf-formats
floats, e.g. physics_throw ~9 KiB).

### 2.4 Largest archive members pulled into embedded api_tour (pre-link member size, symbols linked in)

| Member | defined size | syms linked |
|---|---:|---:|
| src/calculus/integ_detail.cpp.obj | 127.6 KiB | 341 |
| src/calculus/integrate.cpp.obj | 116.2 KiB | 243 |
| src/solver/solve.cpp.obj | 81.6 KiB | 252 |
| src/linalg/solve.cpp.obj | 75.3 KiB | 262 |
| src/linalg/eigen.cpp.obj | 73.0 KiB | 230 |
| src/algebra/polynomial.cpp.obj | 69.5 KiB | 239 |
| src/internal/trig_identities.cpp.obj | 68.4 KiB | 203 |
| src/calculus/series.cpp.obj | 62.0 KiB | 153 |
| src/internal/poly_canon.cpp.obj | 61.7 KiB | 276 |
| src/numeric/ode.cpp.obj | 53.2 KiB | 193 |
| src/calculus/limit_detail.cpp.obj | 53.2 KiB | 175 |
| src/solver/cardano_detail.cpp.obj | 54.0 KiB | 170 |

Top individual functions are modest (max ~15.4 KiB `eigensystem`); the mass is distributed,
which rules out single-function surgery as a lever.

### 2.5 Generated code per translation unit (section-based, authoritative)

Method: sum of `.text*/.rdata*/.data*` sections per object via `objdump -h` (the nm-symbol
sums in §2.4 overcount because clone symbols such as `.isra`/`.part` share storage). Whole
library: 983.3 KiB across 82 objects (embed profile); after COMDAT deduplication and
gc-sections only ~506 KiB of defined code remains reachable in the full-surface binary.

| Rank | Translation unit | Generated (.text+.rdata+.data) |
|---:|---|---:|
| 1 | src/calculus/integ_detail.cpp | 63.8 KiB |
| 2 | src/calculus/integrate.cpp | 58.3 KiB |
| 3 | src/solver/ode_exact.cpp | 41.6 KiB |
| 4 | src/solver/solve.cpp | 40.9 KiB |
| 5 | src/linalg/solve.cpp | 37.8 KiB |
| 6 | src/linalg/eigen.cpp | 36.7 KiB |
| 7 | src/algebra/polynomial.cpp | 34.9 KiB |
| 8 | src/internal/trig_identities.cpp | 34.3 KiB |
| 9 | src/calculus/series.cpp | 31.3 KiB |
| 10 | src/internal/poly_canon.cpp | 31.1 KiB |
| 11 | src/solver/cardano_detail.cpp | 27.0 KiB |
| 12 | src/numeric/ode.cpp | 26.9 KiB |
| 13 | src/calculus/limit_detail.cpp | 26.7 KiB |
| 14 | src/solver/ode_special.cpp | 26.3 KiB |
| 15 | src/solver/solve_detail.cpp | 25.4 KiB |

## 3. Intervention log (each isolated; deltas measured individually)

### INT-SZ-1 — gc-sections + `.stripped` coverage extended to every executable (IMPLEMENTED)

Change: `CMakeLists.txt` — one list `SYMMATH_ALL_EXE_TARGETS` replaces the two hand-written
short lists in the `SYMMATH_EMBEDDED_FLAGS` and `SYMMATH_EMBEDDED_PROFILE` blocks, and a
trailing block grants `--gc-sections` + POST_BUILD `strip --strip-all` to
`symmath_math_ode_advanced` / `symmath_math_ode_families` (declared after the central blocks).
Additive only; no target lost a flag.

Measured delta (embedded profile):

| Executable | before raw | after raw | after stripped | delta raw |
|---|---:|---:|---:|---:|
| demo_integral_quadrature | 1092.8 | 793.9 | 411.5 | −298.9 KiB |
| demo_limit_two_routes | 818.6 | 517.5 | 244.5 | −301.1 KiB |
| demo_ode_adaptive | 442.2 | 252.5 | 108.0 | −189.7 KiB |
| demo_solve_verify | 735.2 | 617.2 | 306.5 | −218.0 KiB |
| (all other targets) | unchanged bytes | unchanged | unchanged | 0 |

The demos had never received `--gc-sections`; that was dead weight at the link level, removed
with zero behavior change (their ctest results are identical).

### INT-SZ-2 — `-flto` under MinGW (REFUSED, toolchain defect proven)

The repository guard (`SYMMATH_LTO … NOT MINGW`) was honored and then re-verified on this
toolchain: guard temporarily relaxed in a scratch configure (`build-size-ltoexp`, since
removed), full rebuild fails during link-time optimization with an internal compiler error:

```
include/symmath/calculus/limit.hpp:45:31: internal compiler error:
  in binds_to_current_def_p, at symtab.cc:2611   (lto1.exe, GCC 16.2.0 r3)
ld.exe: error: lto-wrapper failed
```

Reproduced across multiple targets. The guard stands; LTO remains a non-MinGW option.
CMakeLists restored to HEAD state (verified with `git status`).

### INT-SZ-3 — component split of libsymmath.a (REFUSED by measurement)

Hypothesis tested outside the tree (scratch consumers in `evidence/subset_probe/`, linking selected
module object directories vs all 82 objects, same flags as the embedded profile):

| Consumer program | API surface exercised | subset-linked stripped | ALL objects + gc-sections |
|---|---|---:|---:|
| core_min | symbol/expression/format_into | 69.5 KiB | 70.0 KiB |
| alg_min | + simplify/expand | 153.0 KiB | 154.0 KiB |
| calc_min | + differentiate/integrate | 322.0 KiB | 323.5 KiB |
| solver_min | + solve()/cond_equal | 297.0 KiB | 300.0 KiB |

Linking the FULL object set with `--gc-sections` produces binaries within 0.5–3.0 KiB of the
hand-picked minimal subsets: dead code is already eliminated per-application at link time. A
component split of the archive would buy ≤3 KiB while adding real maintenance cost and a
cross-module dependency web (measured: calculus→solver_detail, calculus→num_detail,
solver→linalg). Not worth it; refusal recorded with data.

Real cross-module dependencies discovered (relevant if a split is ever revisited):
`calculus → solver_detail::{divisor_candidates, poly_value, deflate_by_root}`,
`calculus → num_detail::{exact_power, exact_rational_power, fn_notable_value}`,
`solver → linalg::{Matrix::from_rows, determinant, linear_solve, coefficient_arrays}`.

### INT-SZ-4 — string/message catalog reduction (ASSESSED LOW VALUE, not implemented)

`.rdata` measures 4.5–31.9 KiB per binary (§2.2). Even removing every catalog string in the
library bounds the win below ~25 KiB on api_tour, against a gap of ~400 KiB to the target.
Effort/value ratio rejects this lever for now; revisit only if gating (INT-SZ-5 territory)
lands and `.rdata` becomes proportionally significant.

### INT-SZ-5 — compile-definition gating of heavy subsystems (BLOCKED pending owner decision)

Zero-functional-regression requires ctest green in BOTH profiles, including the embedded test
loop (`math_calculus`, `math_ode_families`, `math_ode_advanced`, `wolfram_recipes`,
`quartic_oscillator`, `physics_example`). Those tests demand REAL results from integration,
symbolic ODE families, Cardano/quartic solving and numeric ODE — so no global gate may remove
any of them in the embedded profile. What CAN be gated without touching any current test is
the tour-only remainder; measured approximate payload of the largest removable clusters
(embedded profile, pre-link member sizes as upper-bound proxies): symbolic ODE extras
(ode_exact+ode_special+ode_families ≈ 47 KiB def), linear programming + eigen (≈ 27 KiB def),
series (≈ 8.7 KiB def). Each gate turns a face into a named refusal per house pattern, but it
changes what api_tour prints, which is a product decision (DEC territory), not an executor
decision. Recorded as BLOCKED-BY-OWNER with the cost table above rather than guessed.

## 4. Test status after all implemented changes

- Host (build-size-host, Release default): `ctest --timeout 90` — 13/13 PASSED
  (`evidence/size-baseline/ctest_host_final.txt`).
- Embedded (build-size-embed): `ctest --timeout 90` — 12/13 PASSED
  (`evidence/size-baseline/ctest_embed_final.txt`). The single failure, `contract_core`, is
  PRE-EXISTING: verified byte-identical failure list on a pristine HEAD worktree built with
  the same profile (15 FALHOU lines, all SHC-186 true-digit tripwires). Root cause is
  structural, not a regression from this mission: `SYMMATH_NO_LIBC_FLOAT` (part of the
  embedded profile since EMBED-EST) makes the formatter refuse float digits ("não sei" channel,
  honest absence), while the c36/shc186 goldens pin byte-exact decimal output. Resolving this
  tension is a design decision (drop NO_LIBC_FLOAT from the profile at ~10 KiB cost, or make
  those goldens profile-aware) — flagged for the owner, not taken here.
- `embedded_min` passes in both profiles and keeps its role as the flash meter (48.0 KiB
  stripped in the embedded profile).

## 5. Final baseline-vs-final table (after INT-SZ-1; other interventions changed no bytes)

| Executable | host raw (final) | embed raw (final) | embed stripped (final) | Δ vs baseline stripped |
|---|---:|---:|---:|---:|
| symmath_api_tour | 2871.1 | 1516.7 | 897.5 | 0 |
| physics_throw | 1403.3 | 639.2 | 316.0 | 0 |
| quartic_oscillator | 1715.9 | 684.0 | 335.5 | 0 |
| wolfram_recipes | 1417.2 | 448.7 | 178.5 | 0 |
| embedded_min | 465.4 | 151.0 | 48.0 | 0 |
| demo_integral_quadrature | 1895.8 | 793.9 | 411.5 | new artifact (−298.9 raw) |
| demo_limit_two_routes | 1382.6 | 517.5 | 244.5 | new artifact (−301.1 raw) |
| demo_ode_adaptive | 649.8 | 252.5 | 108.0 | new artifact (−189.7 raw) |
| demo_solve_verify | 1270.5 | 617.2 | 306.5 | new artifact (−218.0 raw) |

Budget check against the 500 KiB per-application ceiling (owner target, stripped numbers):
every example EXCEPT symmath_api_tour fits today. symmath_api_tour exceeds it (897.5 KiB)
because it deliberately exercises the ENTIRE public surface (symbolic ODE families, LP,
eigenvalues, series, numeric optimizer…); see INT-SZ-5 for the gated alternative and its
cost, pending owner decision.

## 6. Recommended configuration for the user's application (≤500 KiB budget)

1. Build flags (canonical embedded recipe, unchanged):
   `-DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON`
   (this implies `-Os`, `-fno-exceptions -fno-rtti`, function/data sections + `--gc-sections`,
   no unwind tables, `SYMMATH_NO_LIBC_FLOAT`).
2. Link the WHOLE `symmath` static library — do NOT hand-pick members: INT-SZ-3 shows
   `--gc-sections` already prunes per-application to within ~1% of hand-picked subsets, and
   hand-picking risks missing the cross-module dependencies listed there.
3. Ship the `strip --strip-all` artifact (`.stripped.exe`): the COFF symbol table is ~2–3x
   the code and never reaches the device.
4. Avoid `iostream` in the app (use `format_into` + `cstdio` exactly like `examples/api_tour.cpp`
   and `examples/embedded_min.cpp`); avoid printing floats in the app's own code paths
   (`SNPRINTF` float conversion drags ~9 KiB of `__gdtoa` family per binary that does).
5. Expected footprint by exercised surface (measured, embedded/stripped):
   - expression building + formatting only: ~70 KiB;
   - + algebra (simplify/expand/factor): ~154 KiB;
   - + calculus (differentiate/integrate) and/or solve(): ~300–325 KiB;
   - everything the tour touches: ~898 KiB (needs INT-SZ-5 gating decision to fit 500 KiB).
   All normal-application combinations fit the 500 KiB ceiling with headroom.
## 7. Critical points and reduction candidates (analysis, 2nd pass)

Measured facts behind the analysis:

1. Template-bloat anatomy of embedded api_tour (342 KiB total, grouped by container):
   `std::vector<...>` instantiations 249.9 KiB, `std::map<...>` 47.1 KiB,
   `basic_string` operations 19.2 KiB, sort/algorithm helpers 8.1 KiB. The dominant cost is
   the vector machinery over `Expression` (copy/move/insert/sort), which follows from the
   public data shapes (`std::vector<Expression>` by value in signatures such as `solve(...)`,
   `args()`).
2. `.rdata` is NOT the problem: largest per-object read-only section measures 5.1 KiB
   (core/failure_matrix); all catalogs/strings together stay under ~32 KiB per binary.
3. Code mass is algorithm density, not tables: top 15 TUs (§2.5) are handwritten engines
   (integration closure, exact ODE families, polynomial canonicalization, eigen). They are
   already compiled with `-Os` + function sections; there is no low-hanging flag left.
4. `Expression` is an intrusive shared-node handle; deep-copy semantics are part of the
   published contract ([UAF-CALC-POLE] history), so containers cannot be changed freely.

Ranked reduction candidates (value x risk):

| # | Candidate | Expected saving (full-surface exe) | Risk / notes |
|---|---|---:|---|
| R1 | Interned-key refactor INSIDE library TUs: replace hot `std::map<std::string,…>` work tables with `Identifier`-keyed maps (Identifier already exists publicly; private internals may change) | ~20–40 KiB | Low-medium; behavior-preserving, no public signature change |
| R2 | Additive zero-copy accessors (`args_view()`/iterator face) + migrate INTERNAL call sites to them, shrinking `vector<Expression>` churn | up to ~50–80 KiB over time | Additive-only compliant; gradual payoff, needs care around [UAF] lesson |
| R3 | Owner-approved subsystem gating (INT-SZ-5): ODE-exact-family cluster ≈47 KiB, LP+eigen ≈27 KiB, series ≈9 KiB, trig-identity tables ≈34 KiB pre-link | −100…−150 KiB stripped if approved broadly | BLOCKED: changes what tested/toured faces report; product decision |
| R4 | Unity-build experiment (amalgamate TUs per module) to recover part of what LTO would have given (cross-TU constant folding; LTO refused by toolchain ICE, INT-SZ-2) | unknown, must be measured | Medium effort; verify ctest green before adopting |
| R5 | String/catalog trimming | <25 KiB upper bound | Rejected earlier (INT-SZ-4): value too low |

Not levers (measured dead ends): strip/gc-sections (already maximal), exception/RTTI removal
(already off in embedded profile), unwind tables (already off), float printf machinery
(`SYMMATH_NO_LIBC_FLOAT` already trims ~10 KiB where applicable).

Decision needed from owner: whether R3 gating scope is approved (which faces may become named
refusals in the embedded profile) and whether R4 warrants an experiment budget.

## 8. CALCULUS+SOLVE OPTIMIZATION (mission: shrink the calculus+solve subset, not the full tour)

Scope of this section: an application whose surface is *definite/improper integration, Cauchy
principal value, derivatives, limits, symbolic solve and `linear_solve`* — no ODE faces, no series,
no eigenvalues, no linear programming. Every number below comes from a reproducible command in
§8.1. New documentation is written in English (agents.txt).

### 8.1 Reproducible setup

Two dedicated build directories were created for this mission; the pre-existing ones were only read:

```
cmake -G "MinGW Makefiles" -S . -B build-size-cs -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_CCACHE=ON
cmake --build build-size-cs --target symmath
```

The measurement application lives at `evidence/size-cs/app_cs.cpp` (not committed; `evidence/*` is ignored).
It exercises, through public API only and without iostream or floating-point printf:
antiderivative (`integrate`), closed definite integral (`integrate_definite`), improper integral with
an infinite bound (measured result: named refusal — capability boundary, asserted as such), Cauchy
principal value (`IntegrateOptions::principal_value = true`), first and second derivative
(`differentiate`), a finite limit and a limit at infinity (`limit`), a cubic solved symbolically with
each root re-verified by exact substitution, one radical equation (`sqrt(x) = 2`), and a 3x3 exact
`linear_solve`. The program exits 0 when every asserted face behaves as documented.

Build + measure commands (all under `evidence/size-cs/`, kept for audit):

| Script | Purpose |
|---|---|
| `build_app.sh [out.exe]` | link the cs app against `build-size-cs/libsymmath.a` with exactly the embedded-profile flags, then `strip --strip-all` |
| `build_prefixed.sh` | same link plus a linker map, using an archive copy whose member names carry their module prefix (`calculus__integ_detail.cpp.obj`) so attribution has no basename collisions (`solver/solve.cpp` vs `linalg/solve.cpp`) |
| `map_attrib.sh <map>` | aggregate allocated bytes per input object from the map (post-gc-sections, authoritative) |
| `map_sections.sh <map>` | same split by output-section class (.text/.rdata/.data) |
| `top_funcs.sh <map>` | largest linked functions, demangled |
| `dup_syms.sh` | symbols defined in more than one translation unit (duplicate-helper census) |
| `tu_sweep.sh <src> <flags...>` | recompile one TU with candidate flags and report its section-byte delta |
| `unity_probe.sh <module> <obj> <exe>` | replace one module's objects by a single amalgamated TU and relink |

Attribution method note: symbol-size sums from `nm` account for only ~28% of `.text` on this COFF
toolchain (many emitted function bodies carry no size record), so all member-level numbers here come
from the linker map, which lists every allocated input section with its originating object. This is
stronger evidence than the pre-link member proxies used in §2.4.

### 8.2 Baseline of the calculus+solve subset (before any intervention)

`evidence/size-cs/app_cs.exe` / `app_cs_pref.stripped.exe`, embedded profile:

| Measure | Value |
|---|---:|
| raw executable | 987,723 B (964.6 KiB) |
| **stripped (flash number)** | **541,710 B (529.0 KiB)** |
| `.text` | 513,712 B (501.9 KiB) |
| `.rdata` | 12,472 B (12.2 KiB) |
| `.data` | 2,592 B (2.5 KiB) |
| other sections (`.idata`, `.pdata`, `.xdata`, headers) | ~2.4 KiB |

Per-module totals of allocated library code (linker map, post-gc-sections):

| Module | Linked bytes | Share |
|---|---:|---:|
| calculus | 199.84 KiB | 40.3% |
| solver | 100.86 KiB | 20.3% |
| internal | 78.88 KiB | 15.9% |
| algebra | 55.29 KiB | 11.1% |
| core | 23.87 KiB | 4.8% |
| linalg | 23.41 KiB | 4.7% |
| numeric | 2.67 KiB | 0.5% |
| application TU + CRT/libstdc++ | 11.2 KiB | 2.3% |

Ten largest contributing translation units (real linked bytes, not pre-link proxies):

| Rank | Translation unit | Linked | Of which .text |
|---:|---|---:|---:|
| 1 | src/calculus/integ_detail.cpp | 61.92 KiB | 61.70 |
| 2 | src/calculus/integrate.cpp | 54.72 KiB | 54.72 |
| 3 | src/solver/solve.cpp | 37.38 KiB | 37.38 |
| 4 | src/internal/trig_identities.cpp | 31.92 KiB | 31.92 |
| 5 | src/internal/poly_canon.cpp | 28.72 KiB | 28.72 |
| 6 | src/calculus/limit_detail.cpp | 25.39 KiB | 25.39 |
| 7 | src/solver/cardano_detail.cpp | 24.73 KiB | 24.73 |
| 8 | src/solver/solve_detail.cpp | 22.17 KiB | 22.17 |
| 9 | src/linalg/solve.cpp | 21.88 KiB | 21.88 |
| 10 | src/calculus/calc_detail.cpp | 18.62 KiB | 18.62 |

Largest single linked functions (the mass stays distributed; no single-function surgery lever):
`solve_single_unknown` 14.27 KiB, `integrate_node` 13.44, `calc_detail::fold_exact` 9.91,
`trig_id_node_rule` 9.58, `limit_detail::finite_limit` 9.44, `diff_core` 6.58,
`calc_integ::basis_self_rule` 6.08, `row_sqrt_quadratic` 5.89, `ef::recurse_factor` 5.83.

**Correction to the inherited assumption.** The ranking handed over from the api_tour profile does
NOT transfer: `eigen`, `linear_programming`, `lp_detail`, `ode_exact`, `ode_special`, `ode_families`,
`series`, `optimize` and `numeric/roots` contribute **zero bytes** to this subset — they never enter
the link (verified by searching the map for each member). Their pre-link weights (§2.4) mattered only
to binaries that touch those faces.

### 8.3 Intervention log (each isolated and measured; stop rule: delta < 5 KiB)

#### INT-CS-1 — `-fno-inline-functions-called-once` in the embedded profile (IMPLEMENTED, ADOPTED)

GCC's IPA pass "inline functions called once" expands single-caller helpers into their caller even
under `-Os`; the expanded copy survives gc-sections while the standalone copy becomes dead weight that
is still emitted alongside it. Suppressing the pass is purely a code-generation decision: no
declaration, no behaviour, no capability changes, and no gating macro involved.

Change: one flag added to the `SYMMATH_EMBEDDED_PROFILE` compile-options block for target `symmath`
(propagates PUBLIC, so consumers get the same code generation). No other line was touched.

Measured delta (embedded profile, stripped = flash number):

| Target | before | after | delta |
|---|---:|---:|---:|
| **cs app (`evidence/size-cs/app_cs`)** | **541,710 B** | **525,326 B** | **−16.0 KiB** |
| symmath_api_tour | 919,054 | 901,134 | −17.5 KiB |
| symmath_math_ode_families | 588,302 | 573,454 | −14.5 KiB |
| demo_integral_quadrature | 421,390 | 408,078 | −13.0 KiB |
| symmath_math_calculus | 394,766 | 385,038 | −9.5 KiB |
| demo_solve_verify | 313,870 | 304,654 | −9.0 KiB |
| physics_throw | 323,598 | 316,942 | −6.5 KiB |
| demo_limit_two_routes | 250,382 | 245,262 | −5.0 KiB |
| quartic_oscillator | 343,566 | 341,518 | −2.0 KiB |
| symmath_contract_core | 436,238 | 435,214 | −1.0 KiB |
| demo_ode_adaptive / wolfram_recipes | 110,606 / 182,798 | 110,094 / 182,286 | −0.5 KiB each |
| embedded_min | 49,166 | 49,678 | **+0.5 KiB (only target that grows)** |

Program output of the cs app is byte-identical apart from one label string edited during Phase 1;
the `contract_core` failure list is identical to the pre-intervention baseline (16 `FALHOU` lines,
same content), so the known PRE-EXISTING failure did not change. Capability removed: none.

Behavioral equivalence was verified beyond ctest: every example and family binary was executed under
both builds and their stdout diffed — `symmath_api_tour`, `wolfram_recipes`, `quartic_oscillator`,
`physics_throw`, `demo_solve_verify`, `demo_integral_quadrature`, `demo_limit_two_routes`,
`demo_ode_adaptive`, `embedded_min`, `symmath_math_calculus`, `symmath_math_ode_advanced`,
`symmath_math_ode_families`: OUTPUT IDENTICAL in all twelve, with identical exit codes.

A/B reference build: `evidence/size-cs/build-ab-base` (same tree, CMakeLists with the flag line removed),
so every "before" number above was produced by this host and toolchain, not quoted from §5.

#### Candidates evaluated and REFUSED with measurement

| # | Candidate (owner list) | Measured evidence | Verdict |
|---|---|---|---|
| 1 | Tracing/diagnostic strings under `!SYMMATH_TRACE` | `internal/trace.cpp.obj` is not linked into the cs app at all. Total `.rdata` of the binary is 12.2 KiB, of which ≈9.5 KiB are printable strings; every surviving string is either a refusal/trap message (public behaviour: the typed absence channel) or a libstdc++ assert text. gc-sections already drops unreferenced literals because `-fdata-sections` is on. Ceiling of the whole lever: < 5 KiB, realistically ~1 KiB. | REFUSED (below stop rule; ceiling proven by section size) |
| 2 | Gradshteyn & Ryzhik style table tiers | There is no data table to gate: `grep` finds no static array; "the table" in `src/calculus/integrate.cpp` is structural rule dispatch implemented as CODE, interleaved with logic, and `.rdata` contribution of these TUs measures 0.00 KiB (map_sections). Tiering therefore means deleting rule families = removing capability, which is the owner decision recorded as INT-SZ-5 / R3, not an executor choice. Measured cluster weights available for that decision: trig-related code 57.6 KiB (`internal/trig_identities` 31.92 + `solver/trig_solve` 16.58 + `calculus/integ_trigpow` 9.11), polynomial-root machinery (`cardano_detail` 24.73 + part of `solve_detail`), PV/pole-audit path ≈15 KiB inside `integ_detail`. | DEFERRED to owner (capability loss; no data-table lever exists) |
| 3 | Gate eigen / LP used by `linear_solve` | Neither `linalg/eigen.cpp.obj` nor `linalg/linear_programming.cpp.obj`/`lp_detail.cpp.obj` appears anywhere in the cs app map: `linear_solve` does not pull them. Available delta in this subset: **0 KiB**. | NOT APPLICABLE here (tour-only lever; stays under INT-SZ-5) |
| 4 | ODE-extras (~47 KiB pre-link proxy) | `ode_exact`, `ode_special`, `ode_families` contribute **0 bytes** to the cs app (absent from the map). The 47 KiB figure is a pre-link member size that only reaches binaries touching ODE faces. | NOT APPLICABLE here (tour-only lever; stays under INT-SZ-5) |
| 5 | Unify duplicated rational/bignum paths | Census of symbols ≥256 B defined in more than one TU across all 82 objects: the largest genuinely shared cluster is 3.25 KiB spread over 26 objects (a failure/status name lookup), everything else ≤0.53 KiB. Reclaimable upper bound well under 1 KiB, and the duplication is anonymous-namespace isolation, not two implementations of one algorithm. | REFUSED (below stop rule by an order of magnitude) |
| 6 | Exception/RTTI remnants under `SYMMATH_NO_EXCEPTIONS` | Symbols present: `__cxa_demangle` (deliberate EH shim, documented in the CMake block), `_ZSt17__throw_bad_allocv`, `_configthreadlocale`, `__globallocalestatus` — CRT/libstdc++ stubs totalling well under 1 KiB. No typeinfo/vtable/dynamic_cast residue attributable to SymMath code. | REFUSED (nothing measurable left) |
| 7 | Format/text machinery loading locale-ish state | No iostream/locale machinery is linked: `format.cpp` contributes 2.42 KiB and `internal/text.cpp` 1.08 KiB; the only locale artifacts are the CRT import `_configthreadlocale` and one variable. Combined ceiling < 4 KiB and all of it is reachable formatting work. | REFUSED (below stop rule) |

#### Additional candidates tested beyond the owner list (recorded because both directions matter)

| Candidate | Measured evidence | Verdict |
|---|---|---|
| Unity build per module (ledger R4) — amalgamate `src/calculus/*.cpp` into one TU (11 files; one anonymous-namespace clash resolved by suffixing a helper) and relink | stripped 541,710 → **576,014 B (+34.3 KiB)**: merging TUs makes previously-unreferenced bodies reachable and costs more than cross-TU folding recovers | REFUSED with data (R4 hypothesis disproved for this toolchain) |
| Alignment knobs `-falign-functions=1 -falign-loops=1 -falign-jumps=1` | object files byte-identical (`.text` of `integ_detail.cpp.obj` = 65,104 B in both builds); the apparent 83 KiB of address gaps in the map are section-boundary alignments between `.text`/`.data`/`.rdata`, not intra-section padding, and file layout stays contiguous | REFUSED (no-op) |
| `-fno-ipa-cp-clone`, `-fno-ipa-ra`, `-fno-tree-pre`, `-fno-gcse`, `-fno-use-cxa-atexit`, `-fno-optimize-sibling-calls`, `--param inline-unit-growth=30`, `--param large-function-growth=60` | per-TU section deltas on the three hottest TUs: 0, +16, +16/+32, +608/+928, −16, +240/+64, 0, 0 | REFUSED (no gain; several actively worse) |
| Section/file alignment reduction at link time | stripped file is contiguous; slack is bounded by 512-byte file alignment across ~7 loadable sections (< 4 KiB) and lowering PE alignment risks loader compatibility | REFUSED (value too low, risk real) |
| App-side: replace `format(simplify(e))` by `format(e)` in print paths | identical binary size (525,326 B) — the solve-verification path keeps `full_simplify` referenced | no lever (measurement recorded to stop re-testing) |

### 8.4 Final state of the cs application

| Measure | baseline | after INT-CS-1 | delta |
|---|---:|---:|---:|
| raw | 987,723 B | 1,115,811 B | +125.6 KiB (symbol table/relocations grew: fewer inlined clones, more distinct functions) |
| **stripped (flash)** | **541,710 B (529.0 KiB)** | **525,326 B (513.0 KiB)** | **−16.0 KiB** |
| `.text` | 513,712 B (501.9 KiB) | 497,648 B (486.0 KiB) | −15.7 KiB |
| `.rdata` | 12,472 B | 12,472 B | 0 |

The raw number grows because the unstripped image carries the COFF symbol table and relocation info;
the device-relevant number is the stripped one, per the established convention in §1.

Capabilities gated or removed by any adopted intervention in this section: **none**. No new
`FailureKind`, no normative-matrix change, no public API change; INT-CS-1 is a compiler flag.

### 8.5 Test status after INT-CS-1

- Host (`build-size-host`, Release default): `ctest --timeout 180` — **13/13 PASSED**.
- Embedded (`build-size-cs`, MinSizeRel + EMBEDDED_FLAGS + EMBEDDED_PROFILE): `ctest --timeout 180`
  — **12/13 PASSED**, the single failure being the documented PRE-EXISTING `contract_core`
  (§4). Verified not a regression: the failing-test output diffed against the A/B reference build
  (`evidence/size-cs/build-ab-base`) yields an identical failure list (16 `FALHOU` lines, byte-equal).

### 8.6 Recommendation for an application that uses calculus + solve

1. Build recipe (canonical, now including INT-CS-1 automatically):
   `-DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON`
   (`-Os`, `-fno-exceptions -fno-rtti`, `-ffunction-sections -fdata-sections` + `--gc-sections`,
   `-fno-threadsafe-statics`, `-fno-ident`, no unwind tables, `-DSYMMATH_NO_LIBC_FLOAT`,
   `-fno-inline-functions-called-once`).
2. Link the WHOLE `libsymmath.a`: gc-sections already prunes to the exercised surface — measured in
   this very subset, unused subsystems (ODE, eigen, LP, series, numeric optimizer) cost 0 bytes.
   Hand-picking members would add risk for no gain (consistent with INT-SZ-3).
3. Ship the `strip --strip-all` artifact; avoid iostream and float printf in the application code.
4. Expected footprint of THIS calculus+solve application, measured on this host (embedded/stripped):

| Exercised surface (cumulative, all measured on variants of `app_cs.cpp`) | Size |
|---|---:|
| expression building + formatting only (`embedded_min`) | 48.3 KiB |
| integration engine alone (antiderivative, definite integral, improper refusal, principal value) | 383.5 KiB |
| + derivatives and limits | 386.5 KiB |
| + `linear_solve()` but no symbolic `solve()` call | 411.0 KiB |
| full calculus+solve app (everything above) | **513.0 KiB** |

   Face-by-face marginal costs measured on the cs app: dropping the `linear_solve` call saves only
   ~1.0 KiB (shared machinery stays reachable), dropping the symbolic `solve()` call saves ~102 KiB,
   while the integration engine alone accounts for ~383.5 KiB — i.e. three quarters of the whole image.
5. Consequence for the 500 KiB ceiling: a calculus+solve application lands at 513.0 KiB, i.e. ~13 KiB
   above the owner target, driven almost entirely by the integration engine (`integ_detail` +
   `integrate` + `calc_detail` + `integ_closure` + `integ_trigpow` + `integ_radical` ≈ 163 KiB) and by
   trig machinery (≈58 KiB). Getting under 500 KiB requires the INT-SZ-5 / R3 capability-tiering
   decision (which integration families may become named refusals in the embedded profile) — an owner
   decision, with the post-gc-sections weights now measured in §8.2/§8.3 rather than pre-link proxies.

## 9. ROUND 2 (owner directive: shrink the calculus+solve subset below §8.4; trig parameterization prioritized; code size is the primary objective — runtime/RAM trade-offs accepted)

Round-1 refusals were NOT retried (unity build, trace strings, catalogs, EH stubs, format machinery,
alignment knobs, `-fno-ipa-cp-clone/-fno-tree-pre/-fno-gcse`, unified rational helpers). Every number
below was produced on this host with the pinned toolchain (MinGW GCC 16.2 UCRT; measurement-only
probes also used LLVM 23.1.7 where noted). Baseline for all deltas: end of §8 (stripped
**525,326 B = 513.0 KiB**), reproduced exactly before Round 2 (`evidence/size-cs/app_cs_r2base.exe`).

### 9.1 Reproducible verification ritual (per adopted intervention)

- `cmake --build build-size-cs` + `bash evidence/size-cs/build_app.sh <exe>` (same flags as §8.1).
- All thirteen binaries (cs app + the twelve examples of §8.3) captured via
  `bash evidence/size-cs/r2_capture.sh <outdir>` and compared byte-for-byte with `cmp` against
  `evidence/size-cs/r2refs_base/` (round-2 baseline captures; exit codes included).
- `ctest --timeout 180` in BOTH profiles after each adoption: host `build-size-host` 13/13 PASSED;
  embedded `build-size-cs` 12/13 with the documented PRE-EXISTING `contract_core` failure (§4),
  FALHOU-line count 16 unchanged.

### 9.2 Trig-machinery mapping BEFORE refactoring (owner priority)

Finding that reframes the lever: the faces named in the tasking (`trig_expand`, `trig_reduce`,
`trig_to_exp`, `exp_to_trig`, `function_expand`) live in `src/algebra/trigonometric.cpp`, whose object
is **absent from the cs link map — it contributes 0 bytes to this subset**. The linked trig machinery
is three TUs only (linker-map weights, post-gc-sections):

| Linked TU | Weight | Family grouping of its code (nm symbol-sum shares; nm totals run ~2x the linked total because they include comdat/duplicate listings — shares are the meaningful quantity) |
|---|---:|---|
| internal/trig_identities | 31.92 KiB | rational-normalization engine ~32%, rewrite driver/misc ~29%, hyperbolic-exp definitions ~16%, squared-collapse ~9%, special-value/reciprocal sugar ~6%, inverse-composition rules ~5%, pythagorean rules ~3% |
| solver/trig_solve | 16.58 KiB | fold machinery (mono/affine/zeros/harmonic folders + readers) ~71%, misc ~26%, rational reads ~2% |
| calculus/integ_trigpow | 9.11 KiB | normalization driver ~68%, hyperbolic definitional pass ~18%, pythagorean rules ~14% |

The reciprocal kinds sec/csc/sech/csch have NO code blocks: matching by kind cannot distinguish them
(accepted gap per core/expression.hpp); there is no repeated data table to fold — the tables already
exist (fn_catalog `[CAT-C]`, notable_angles `[GAP-AX/SHC-088]`, `combos[]` in match_squared_pair).
The genuine near-duplicate clusters found and fixed are listed in INT-R2-TRG below. Expected larger
gains ("four signals x families" clones) DO NOT EXIST in this code base: it was already written
table/single-owner-first. This is recorded so the lever is not re-opened without new evidence.

### 9.3 Intervention log (each isolated; stop rule <5 KiB applies to continuation effort, adopted items keep their measured delta)

#### INT-R2-TRG — parameterized single cores for the trig rule families (IMPLEMENTED, ADOPTED)

Four surgical refactorizations, anonymous-namespace internals only; public API untouched; constructed
expression nodes and dispatch order unchanged by construction:

| ID | Cluster | Change | Per-TU object delta (.text+.rdata+.data) |
|---|---|---|---:|
| R2-TRG-1 | circular + hyperbolic + tanh-squared pythagorean triple block | `pythagorean_rule`: coefficient/sign table `k_pythagorean_table` {source, partner, exponent, sign} replaces three near-identical branches | trig_identities −224 B |
| R2-TRG-2 | arcsin/arccos/arctan composition triple arm | `inverse_composition_rule`: table `k_inverse_composition_table` {outer, inner, interval flag} replaces the three switch arms | (same TU) |
| R2-TRG-3 | sin(arcsin x)/cos(arccos x) duplicate arms | `conditional_rule`: merged fall-through arm keyed by matched inverse kind | (same TU) |
| R2-TRG-4 | mono-folder vs affine-folder twin skeleton (split→rhs→range-refutation→fresh param→generators→gated_family) | one `trig_family_folder(..., bool affine_argument, const char* stage)` core; extra runtime indirection explicitly accepted per owner size directive; trace stages and publication order byte-identical | trig_solve −352 B |

App-level delta (embedded, stripped): 525,326 → **524,814 B (−512 B)**. Verified in ISOLATION
(intervention applied without INT-R2-OZ): all thirteen stdout/exit streams byte-identical,
ctest host 13/13, embedded 12/13 with unchanged pre-existing failure list. Capability removed: none;
matrix sync: nothing to change (no FailureKind, no normative text touched; DEC-35 append-only respected).

#### INT-R2-OZ — `-Oz` appended to the embedded-profile compile options (IMPLEMENTED, ADOPTED)

Deviation from the tasking's per-TU `__attribute__((optimize))` suggestion, justified by measurement:
the five top contributors under `-Oz` shrink individually (integ_detail −784, integrate −928,
trig_identities −576, poly_canon −464, solve −320 object bytes) but a profile-wide level switch needs
no source gating macro, covers every TU, and avoids GCC pragma/optimize attribute interaction
pitfalls; it subsumes the per-TU variant. One line added to the `SYMMATH_EMBEDDED_PROFILE` block
(`-Oz` after MinSizeRel's `-Os`; target options are appended after configuration flags, so the later
flag wins). Same code-generation-decision class as INT-CS-1.

App-level delta: 524,814 → **518,670 B (−6,144 B)**; .text 497,648 → 490,816 B (with TRG).
Verified in isolation and combined: all thirteen stdout/exit streams byte-identical vs baseline;
ctest host 13/13; embedded 12/13 (pre-existing contract_core only, 16 FALHOU lines unchanged).
Owner directive honored: any CPU/RAM cost of the extra size pass is acceptable.

#### Candidates evaluated and REFUSED with measurement (Round 2)

| # | Candidate | Measured evidence | Verdict |
|---|---|---|---|
| 1 | LLVM lld as linker with identical-code folding (tasking item A1) | LLVM 23.1.7 present (`clang/lld/lld-link`); GCC driver accepts an `ld.lld.exe` shim and links cleanly (`lld-link -lldmingw`). BUT: `--icf=all` (mapped to `-opt:icf`) folds NOTHING on this object set (no COMDAT function sections in COFF output), and `--gc-sections` has no effect under lld on COFF — stripped size REGRESSES 525,326 → 658,432 B (+130 KiB) because gc-sections pruning is lost. GNU ld remains strictly better for this toolchain. | REFUSED with data |
| 2 | clang++ alternative compiler at `-Oz` (same MinGW runtime, `--target=x86_64-w64-windows-gnu`) | Object section-byte sums vs GCC 16.2 `-Oz` on the four hottest TUs: trig_identities +1,025; integ_detail +2,825; integrate +2,239; solve +3,304 → **+9,393 B worse overall**. Also drops `-fno-enforce-eh-specs` support (clang does not implement it). | REFUSED with data (GCC keeps the chair) |
| 3 | `-fno-jump-tables` in hot TUs (tasking item A6) | Section-byte deltas: trig_identities 0, solve 0, integ_detail 0, integrate −16 B. No large switch jump tables survive in these TUs at `-Os`. | REFUSED (below any threshold; recorded to stop re-testing) |
| 4 | Extra codegen knobs: `-fno-reorder-functions`, `-fno-crossjumping`, `-fno-tree-vectorize`, `-fno-reorder-blocks-and-partition`, `--param=max-unrolled-insns=2`, `-fsched-pressure` | Deltas across the three hottest TUs: 0 or POSITIVE (+832…+1,472 B for `-fno-crossjumping`; everything else 0). | REFUSED (no gain) |
| 5 | Cross-module structural duplication census (owner expansion): verbatim function-body hashing across the ten hot TUs, plus targeted searches for partial-fractions/cover-up/LIATE/definite-folding duplicates (integ_detail vs integrate vs solver) and dense-poly normalization duplicates | Zero verbatim duplicated function bodies. Architecture is already single-owner: cover_up/plan assembly lives only in `calc_integ` (integ_detail); LIATE only in integrate; rational-root machinery is ALREADY SHARED (`solver_detail::divisor_candidates/poly_value/deflate_by_root` consumed by integ_detail); `DensePoly` arithmetic helpers exist per-TU but over different types/domains (CanonPoly vs DensePoly vs ExprPoly) — merging changes matching semantics (EQ-23/CONS-01 precedent). Near-duplicates beyond the trig rules: none above noise. | REFUSED (nothing left to deduplicate at ≥0.5 KiB cluster size) |
| 6 | gc-sections survivors audit (tasking item A5) | Surviving non-code content: `.rdata` 12,632 B (≈9.5 KiB printable strings — refusal/trap messages, the typed absence channel, per §8.3 census), `.data` 2,592 B, `.idata` 5,852 B (imports), one local-static guard set (<200 B). Nothing survives without a public-behavior justification. | REFUSED (ceiling <0.5 KiB actionable) |
| 7 | String-table vs code dispatch census (owner item 5) | Family/kind dispatch is already table-driven through `internal/fn_catalog` ([CAT-C]); remaining switches emit code, not `.rdata` tables (these TUs' `.rdata` contribution ≈0 per §8.3). | NOT APPLICABLE (already done in-tree) |

### 9.4 Final state of the cs application (end of Round 2)

| Measure | §8 end (baseline R2) | + INT-R2-TRG | + INT-R2-OZ (final) | Round-2 delta |
|---|---:|---:|---:|---:|
| raw | 1,115,811 B | 1,113,988 B | 1,107,844 B | −7,967 B |
| **stripped (flash)** | **525,326 B (513.0 KiB)** | 524,814 B | **518,670 B (506.5 KiB)** | **−6,656 B (−6.5 KiB)** |
| .text | 497,648 B | — | 490,816 B | −6,832 B |

### 9.5 Test status after Round 2

- Host (`build-size-host`, Release default): ctest — **13/13 PASSED**.
- Embedded (`build-size-cs`, MinSizeRel + EMBEDDED_FLAGS + EMBEDDED_PROFILE, now with `-Oz`):
  ctest — **12/13 PASSED**; sole failure is the documented PRE-EXISTING `contract_core` (§4),
  FALHOU list unchanged (16 lines) and identical across every Round-2 build state (baseline, TRG-only,
  TRG+OZ).
- Behavioral pins: trig*/solve* test groups green in both profiles after INT-R2-TRG (suite includes
  the shape pins referenced by R2-TRG comments); golden/reference data untouched (house rule 3).

### 9.6 Recommendation (end of Round 2)

1. Canonical recipe now measures **506.5 KiB** for the full calculus+solve surface:
   `-DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON`
   (which now carries `-Os ... -fno-inline-functions-called-once -Oz`), ship the `strip --strip-all`
   artifact, keep iostream/float-printf out of the application.
2. The 500 KiB ceiling (512,000 B) is now **6,670 B (1.3%) away**. Within executor scope
   (no capability loss, same toolchain, no behavior change) the levers are exhausted: Round 2 spent
   the last measurable codegen knob (-Oz), the last real duplication clusters (trig cores), and
   documented seven further candidates as refused-with-data. Crossing the ceiling requires the
   INT-SZ-5 / R3 CAPABILITY-TIERING owner decision; quantified candidates measured in §8.3 remain
   valid: PV path ≈15 KiB inside integ_detail, trig solve families 16.58 KiB, trig identity engine
   31.92 KiB, integral families inside the ~163 KiB integration engine. Removing ANY ONE of them
   lands under 500 KiB; removing none keeps 506.5 KiB.
3. The stretched ~450 KiB meta is unreachable without tiering (would require cutting ≈56 KiB of
   reachable capability); no zero-capability-loss path exists on this toolchain per §8.3 + §9.3.

## 10. ROM PHASE 1 (brief SYMMATH_ROM_IMPLEMENTATION.md, sections 1+2; base revision 17ae9e0)

### 10.1 Measurement setup and baseline reproduction

Toolchain: GCC 16.2.0 (MinGW-W64 x86_64-ucrt-posix-seh, Brecht Sanders r3), CMake 4.3.3,
GNU binutils (`size` 2.47, `nm`, `strip`), generator "MinGW Makefiles". All numbers in this
section are HOST PROXIES on a Windows PE target: they are never an ESP32 firmware forecast.
Primary metric = stripped executable size (`strip --strip-all`, `stat -c %s`); GNU `size`
column output recorded alongside where useful.

```
cmake -G "MinGW Makefiles" -S . -B build-rom-host  -DCMAKE_BUILD_TYPE=Release
cmake -G "MinGW Makefiles" -S . -B build-rom-embed -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON
cmake --build <dir> --parallel 6 ; ctest --test-dir <dir>
```

Probe: `evidence/rom/rom_probe.cpp` (verbatim from the brief section 5; built by
`evidence/rom/build_probe.sh <embed|host> <tag> [-DROM_PROBE_ONE]`; kept OUT of version control).
Baseline at 17ae9e0 (before any edit):

| Binary | Profile | Stripped B | Exit |
|---|---|---:|---|
| rom_probe | embed (MinSizeRel+EMBEDDED_FLAGS+PROFILE) | 539,662 | 0 |
| rom_probe | host proxy (Release lib, -O2 app flags) | 1,732,622 | 0 |
| app_cs (evidence/size-cs/app_cs.cpp) | embed recipe | 518,670 | 0 (= §9.4 final state, exact match) |

Baseline failures reproduced BEFORE editing, exactly as documented in §4: host ctest 13/13;
embed ctest 12/13 with the single pre-existing `contract_core` failure — NO_LIBC_FLOAT float
digit cases (SHC-186 family), 16 FALHOU lines, identical set across every Phase-1 state.
Probe improper-integral case returns `unevaluated` (refusal), matching the brief's expectation;
a refusal is not counted as a successful evaluation.

Owner policy note: during this phase the owner updated the mission policy — primary objective
is Flash reduction; adoption requires probe exit 0 plus compilable public API; divergences are
recorded as known divergences rather than blocking adoption. No known divergence was needed:
every adopted change kept app_cs and all nine demo binaries byte-identical on stdout, so no
golden re-pinning was required anywhere in Phase 1.

### 10.2 Experiment log (one isolated commit per experiment; savings = before − after, signed)

| Revision | Change | Target / consumer | Before B | After B | Saved B | Peak RAM | Time | Tests | Decision |
|---|---|---|---:|---:|---:|---:|---:|---|---|
| 213da6e | ROM-01 B: out-of-line copy/move/assign/dtor for Expression/Integer/Rational (= default, full set declared) | probe embed / app_cs embed / probe host | 539,662 / 518,670 / 1,732,622 | 510,478 / 489,998 / 1,362,446 | +29,184 / +28,672 / +370,176 | n/a (not measured; RAM untouched by design) | unchanged within noise | host 13/13; embed 12/13 (known); probe exit 0; stdout byte-identical | KEEP |
| 2efae07 | ROM-01 C: NodePtr ctor, Rational default ctor, predicate family, equality + cross-product order out-of-line | probe embed / app_cs embed / probe host | 510,478 / 489,998 / 1,362,446 | 509,966 / 488,974 / 1,352,206 | +512 / +1,024 / +10,240 | n/a | unchanged within noise | same green set as above | KEEP |
| ffcd8b9 | ROM-02: extern template for vector<Expression>/NodePtr/Integer/Rational (+ one explicit instantiation each; uint32_t specialization OMITTED per brief portability rule) | probe embed / app_cs embed / probe host | 509,966 / 488,974 / 1,352,206 | 503,310 / 482,318 / 1,420,814 | +6,656 / +6,656 / **−68,608** | n/a | unchanged within noise | same green set as above | KEEP (embedded target only; see 10.3 tradeoff note) |
| adba37d | ROM-03: private shared n-ary AST builder kernel (Add/Mul/Pow/Complex/Fn through build_nary; synchronous operand consumption; null rejection/ordering/zero-arg preserved) | probe embed / app_cs embed / probe host | 503,310 / 482,318 / 1,420,814 | 502,798 / 481,806 / 1,417,742 | +512 / +512 / +3,072 | n/a | unchanged within noise | same green set as above | KEEP |
| — | ROM-04: table-driven Mul/Pow integration dispatch | integrate.cpp (integrate_node) | — | — | expected ≤ ~212 (historical Linux text+data) | — | — | not implemented | REJECT (see 10.4) |
| 2e7a991 | ROM-05: stable insertion sort (private symmath::internal::small_sort) at ALL 14 std::sort/stable_sort sites; original comparators kept; stability preserved | probe embed / app_cs embed / probe host | 502,798 / 481,806 / 1,417,742 | 489,998 / 469,518 / 1,373,198 | +12,800 / +12,288 / +44,544 | n/a | suite runtime unchanged within noise (quadratic worst case accepted per owner policy) | host 13/13; embed 12/13 (known); probe exit 0; app_cs + 9 demos byte-identical | KEEP |
| 8768776 | ROM-06: additive scalar entry point solve_one(equations, unknown, assumptions, options); shared equation/domain validation in the same refusal order as solve(); direct route to solve_single_unknown | probe embed WITH -DROM_PROBE_ONE vs without / app_cs embed | 489,998 (call site solve) | 477,198 (call site solve_one); non-macro probe 490,510; app_cs 469,518 | +12,800 at the scalar call site; −512 cost on non-using consumers; 0 on app_cs | n/a | unchanged within noise | ternary correctness binary TERNARY PASS (14 categories incl. invalid unknown/equation, empty equations, identity, integer-domain refusal, multi-equation, quadratic pair, trig family, exp/log — both paths identical on status/failure/conditions/order/completeness); host 13/13; embed 12/13 (known) | KEEP |

Final cumulative measurement — FRESH link of the retained changes (clean configure+build,
commit 8768776, build-rom-final-embed / build-rom-final-host):

| Binary | Baseline B @17ae9e0 | Final B | Delta B | Delta % |
|---|---:|---:|---:|---:|
| rom_probe (embed profile, solve path) | 539,662 | 490,510 | −49,152 | −9.1% |
| rom_probe (embed profile, ROM_PROBE_ONE / solve_one path) | 539,662 | 477,198 | −62,464 | −11.6% |
| app_cs (embed recipe) | 518,670 | 469,518 | −49,152 | −9.5% |
| rom_probe (host Release proxy) | 1,732,622 | 1,374,222 | −358,400 | −20.7% |

Fresh-link values reproduce the incremental measurements exactly (probe 490,510; solve_one
probe 477,198; app_cs 469,518). Test status at final HEAD, fresh trees: host ctest 13/13;
embed ctest 12/13 with ONLY the pre-existing contract_core NO_LIBC_FLOAT failure (same 16
FALHOU lines, none new). Probe exits 0 on both call-site variants.

### 10.3 Known tradeoffs and divergences (recorded, not hidden)

1. ROM-02 regresses the HOST-Release proxy by +68,608 B: explicit instantiations materialize
   complete vector bodies that gc-sections would otherwise prune away in profiles lacking
   function/data sections. The canonical ROM/embedded recipe uses gc-sections and gains −6,656 B
   there; the change is KEPT because the embedded target is the assignment's object, and the
   host figure is labelled a proxy. Any consumer building WITHOUT EMBEDDED_FLAGS pays the +68 KB.
2. ROM-06 adds +512 B to consumers that never call solve_one (additive entry point retained past
   gc-sections due to section alignment of adjacent code). Zero effect on app_cs.
3. ROM-05 accepts quadratic worst-case sorting time at 14 sites in exchange for −12.3…−12.8 KiB.
   Measured suite/probe/demo runtimes unchanged within noise on this toolchain; comparators at
   previously-unstable sites keep structural tie-breaks, so observable ordering is preserved
   (byte-identical outputs confirm it on the tested corpora). Large-input pathological slowness
   remains a documented risk class, not a measured one here.
4. No goldens were edited; no compiler flags were changed to claim source gains; public API only
   gained declarations (special-member declarations + solve_one); no global mutable registry added;
   named refusals and honest-absence channels untouched. DEC decisions untouched (append-only).

### 10.4 Refusals with data

| Candidate | Evidence | Verdict |
|---|---|---|
| ROM-04 table-driven Mul/Pow dispatch | integrate_node measured at 3,424 B (.text symbol, nm -S on the embed object at this tree). Historical full conversion saved 212 B text+data (Linux, row F). Expected gain here is below the ≥0.5 KiB cluster threshold that §9.3 item 5 already used as refusal precedent on this same toolchain; rules carry individual signatures, assumptions, trail and depth semantics, so conversion cost lands on readability first. | REFUSED with data (authorized skip per brief section 2, ROM-04 option clause + owner speed policy) |
| ROM-01 extra inline-to-out-of-line moves beyond B+C (e.g., Integer friend comparison operators forwarding to the already out-of-line compare()) | Not attempted as separate commits: the remaining inline faces are one-line forwarders to functions already out-of-line; historical C-class gains were tens-of-bytes scale and the owner policy prioritizes delivery speed. Recorded to stop re-testing. | NOT APPLICABLE (below cluster threshold by construction) |

### 10.5 Recommendation for Phase 2 (ROM-07..11)

Proceed, ranked by the evidence now in hand:
1. ROM-07 (args() reads without rebuilding vectors) first: 603 textual `.args()` occurrences and
   the vector-instantiation work above show container machinery dominates linkage; measure per
   module (integration/trig/limits/solver) with the map, not just totals.
2. ROM-09 next (flat polynomial storage): poly_canon/integ_detail/solve_detail duplication census
   (§9.3 item 5) found near-duplicates concentrated exactly there; FlatPolynomial targets the same
   hot objects that −Oz already compressed, so expect sub-cluster gains — validate per TU.
3. ROM-08 std::function removal: moderate hope; normalize_container first, isolate per caller.
4. ROM-10/ROM-11 last: highest risk of duplicating STL machinery that the extern-template work
   above now centralizes; require a measured per-consumer win before adoption.
Keep the current two-profile recipe and the rom_probe + ternary harness as the acceptance gate
for every Phase-2 commit (fresh-link cumulative line per adopted experiment).
---
---

## 11. ROM EXPERIMENTAL (branch rom-experimental)

Scope of this section: PHASE 2 (ROM-07..ROM-11) and the PHASE 3 prototypes (ROM-12..ROM-16) of
`SYMMATH_ROM_IMPLEMENTATION.md`, executed in an isolated worktree `C:/dev/algebra-romx` on branch
`rom-experimental` based on `17ae9e0`. Phase 1 (ROM-01..ROM-06) is NOT part of this branch and was
not re-measured here; every figure below is relative to `17ae9e0`, not to the historical table of
section 1. No push and no merge into `v2` was performed.

### 11.1 Reproducible setup (toolchain recorded honestly)

| Item | Value |
|---|---|
| Worktree / branch | `C:/dev/algebra-romx`, `rom-experimental`, base `17ae9e0` |
| Compiler | MinGW-W64 x86_64-ucrt-posix-seh, GCC 16.2.0 (Brecht Sanders build r3) |
| Build system | CMake 4.3.3 with the Ninja generator (`make` is absent on this host) |
| Linker / format | GNU ld over COFF (PE-COFF object files); symbol table excluded by stripping |
| Host profile | `-DCMAKE_BUILD_TYPE=Release` (`build-rom-host`) |
| Embedded profile | `-DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON` (`build-rom-embed`), i.e. `-Os` then `-Oz`, gc-sections, `SYMMATH_NO_LIBC_FLOAT`, `SYMMATH_NO_EXCEPTIONS`, `-fno-inline-functions-called-once` |
| Consumers | `evidence/rom/rom_probe.cpp` (section 5 probe of the brief; compiled WITHOUT `ROM_PROBE_ONE` because ROM-06 does not exist on this branch) and `evidence/rom/app_cs.cpp` (verbatim copy of the round-2 calculus+solve consumer) |
| Measurement script | `evidence/rom/measure.sh <tag>` — builds both consumers against `build-rom-embed/libsymmath.a` with exactly the embedded-profile flags and records raw size, stripped size and `.text+.data+.rdata` |

```bash
cmake -G Ninja -S . -B build-rom-host  -DCMAKE_BUILD_TYPE=Release
cmake --build build-rom-host --parallel 8
ctest --test-dir build-rom-host

cmake -G Ninja -S . -B build-rom-embed -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON
cmake --build build-rom-embed --parallel 8
ctest --test-dir build-rom-embed

bash evidence/rom/measure.sh <tag>     # writes evidence/rom/results_<tag>.txt
```

**Metric convention adopted here.** Three numbers are reported per binary: raw file size, stripped
file size, and the sum of `.text + .data + .rdata` taken from `size -A` of the stripped binary. The
last one is the primary column because the COFF symbol table makes the raw file roughly twice the
flash image, while the stripped FILE size quantizes in alignment steps and can stay constant while
code really shrinks (this happened for ROM-08b). All figures are host proxies for a device with
about 1 MiB of program memory; they are not an ESP32 firmware forecast.

### 11.2 Baseline at `17ae9e0` (before any change of this branch)

| Consumer | Exit | Raw B | Stripped B | `.text+.data+.rdata` B |
|---|---:|---:|---:|---:|
| rom_probe | 0 | 1,134,182 | 539,662 | 524,904 |
| app_cs | 0 | 1,107,844 | 518,670 | 505,848 |

The `app_cs` stripped figure reproduces §9.4 exactly (518,670 B), which validates the measurement
chain on this worktree.

Pre-link object code by module (`objdump -h`, ranking only — gc-sections discards most of it):
calculus 237.0 KiB, solver 197.8 KiB, algebra 147.4 KiB, linalg 109.2 KiB, internal 81.0 KiB,
numeric 76.4 KiB, engine 41.5 KiB, core 40.7 KiB (total 932.0 KiB before dead-code elimination).

### 11.3 Experiment log (format of section 6; deltas = before − after)

| Revision | Change | Target and consumer | Before B | After B | Saved B | Tests | Decision |
|---|---|---|---:|---:|---:|---|---|
| `12917cc` | ROM-09a — ordered flat storage for `CanonPoly` / `CanonAtoms` | host proxy, embedded profile; rom_probe | 524,904 | 524,632 | **272** | host 13/13; embed set unchanged; stdout identical | KEEP |
| `12917cc` | same | app_cs | 505,848 | 505,576 | **272** | same | KEEP |
| `1c7484e` | ROM-07 — `ast_arg_count` / `ast_arg_at` at 278 arity and single-child sites | rom_probe | 524,632 | 522,088 | **2,544** | host 13/13; embed set unchanged; stdout identical | KEEP |
| `1c7484e` | same | app_cs | 505,576 | 503,032 | **2,544** | same | KEEP |
| `b65b5ef` | ROM-08a — one shared log-scan traversal in `calc_detail`, `std::function` closures removed | rom_probe | 522,088 | 521,768 | **320** | host 13/13; embed set unchanged; stdout identical | KEEP |
| `b65b5ef` | same | app_cs | 503,032 | 502,712 | **320** | same | KEEP |
| `ba343a0` | ROM-08b — `normalize_container` takes a plain function pointer | rom_probe | 521,768 | 521,528 | **240** | host 13/13; embed set unchanged; stdout identical | KEEP |
| `ba343a0` | same | app_cs | 502,712 | 502,472 | **240** | same | KEEP |
| — | ROM-09b — flatten the two remaining private `std::map` instantiations (`calc_integ::Coord`, `LikeFold::groups`) | rom_probe / app_cs | 521,528 / 502,472 | 521,848 / 502,792 | **−320 / −320** | host 13/13 | REJECTED and reverted |
| — | ROM-07 extension — `ast_arg_view` range-for iteration instead of `X.args()` loops | `integrate.cpp.obj` pre-link `.text` | 55,792 | 56,096 | **−304** (3 sites) | compiled clean | REJECTED and reverted |
| — | ROM-15 spike — uncompressed formula interpreter for the differentiation-catalog family | spike binaries `SPIKE_NATIVE` / `SPIKE_VM` | 20,784 (family cost above an empty consumer) | 21,696 | **−912** | both spikes produce equivalent values | REJECTED (see 10.4) |

Cumulative result of the retained changes (fresh link of `17ae9e0` + three kept commits):

| Consumer | Sections before | Sections after | Saved B | Saved % | Stripped before | Stripped after | Saved B |
|---|---:|---:|---:|---:|---:|---:|---:|
| rom_probe | 524,904 | 521,528 | 3,376 | 0.64% | 539,662 | 536,078 | 3,584 |
| app_cs | 505,848 | 502,472 | 3,376 | 0.67% | 518,670 | 515,598 | 3,072 |

Both consumers exit 0 and their stdout is byte-identical to the baseline. No golden, snapshot or
reference data was modified and no pin needed re-issuing: no observable divergence occurred.

Supporting evidence for ROM-09a: linked `_Rb_tree` / map / set symbol bytes in `app_cs` fell from
16,816 B (185 symbols) to 2,720 B (33 symbols). The residual trees belong to instantiations that
survive independently (`std::map<std::string,Rational>`, `std::map<std::vector<MonoKey>,CanonPoly>`,
`std::set<Rational>`), which is exactly why ROM-09b measured negative.

### 11.4 Items evaluated and NOT implemented (decisions recorded)

| Item | Decision | Evidence / reason |
|---|---|---|
| ROM-07 remainder (`const auto args = X.args();` locals, range-for loops, view-based iteration) | DEFERRED, measured rejection of the view variant | A purpose-built `ast_arg_view` iterator added 304 B to `integrate.cpp.obj` for only three converted loops: at `-Oz` the temporary vector is cheaper than iterator machinery. Remaining sites keep `args()`, which also keeps the vector machinery linked anyway. Revisit only if a public-consumer benchmark shows allocation pressure mattering more than Flash. |
| ROM-08b extension (`internal/walk.hpp` visitors, other `std::function` parameters) | DEFERRED | Total `std::function` machinery in `app_cs` measures only 1,296 B, and the public headers expose these types as API (`engine/composition.hpp`, `patterns.hpp`, `rules.hpp`), so conversion cannot be done additively without keeping both paths. |
| ROM-09b (remaining rational sets and maps in solver/Cardano/eigen) | REJECTED by measurement | Flattening them costs +320 B in both consumers once ROM-09a removed the largest tree instantiation: the red-black-tree bodies are shared COMDAT code, so removing one user does not remove the tree. |
| ROM-10 (intern atom keys inside a calculation) | NOT STARTED — assessment only | `MonoKey` is `std::vector<std::pair<std::string,int>>` and canonical LEXICAL order is load-bearing for rendering and for `canon_poly_div`. An interning registry would have to preserve that order separately and would keep two key representations alive at once; string machinery already accounts for a large share of linked code, but no cheap adapter can remove it without changing the key encoding used by `trig_identities` (EQ-23 policy) — a semantics change, outside this assignment. Needs an owner decision, not an executor choice. |
| ROM-11 (shared non-template dynamic storage) | NOT STARTED — assessment only | Public signatures accept `std::vector<Expression>` / `std::vector<Rational>`; a private pool would need typed wrappers on every boundary and would duplicate STL machinery that public consumers still require. This is precisely the rejection condition the brief states. |
| ROM-12 (arena indices for internal ownership traffic) | NOT STARTED — structural refusal recorded | Every public result is a `shared_ptr<const Node>`-backed `Expression`, including conditions, provenance and auxiliary returned expressions. An arena cannot publish those without promoting slots back into independently owned nodes, so the adapter would carry BOTH representations through the heaviest path (polynomial/formula construction). Combined with nested operations that escape partial results, the lifetime contract cannot be stated at operation boundaries without a collector; measured context: the retained Phase-2 items total 3.4 KB, i.e. the arena would have to beat an adapter overhead already comparable to that magnitude. Skip rather than ship an unsustainable design. |
| ROM-13 (small values encoded in handles) | NOT STARTED | Depends on ROM-12; the prerequisite refusal stands. Independently, a second arithmetic implementation is exactly the growth the brief warns about. |
| ROM-14 (share polynomial algorithms across coefficient types) | NOT STARTED — assessment only | Inventory confirmed: `DensePoly` (`solver/solve_detail.hpp`), `ExprPoly` (`calculus/integ_detail.hpp`) and `CanonPoly` (`internal/poly_canon.hpp`) implement overlapping loops over different coefficient domains with different zero/domain policies (the ledger's INT-SZ-5 census already found no verbatim duplicated bodies and refused consolidation on EQ-23/CONS-01 precedent). A non-template loop over handles would add an indirect-coefficient callback layer whose table defeats dead-code elimination. |
| ROM-15 (interpret uncompressed formula programs from Flash) | REJECTED for the first family, stop rule applied | Spike measurement (`evidence/rom/vm_spike.cpp`, `evidence/rom/results_rom15_spike.txt`): an empty consumer links 34,808 B of sections; the native construction of the five `DerivShape` cases costs 20,784 B above it; the same five shapes expressed as uncompressed read-only programs plus a bounded operand-stack interpreter cost 21,696 B. Net **+912 B against** the interpreter. The premise does not hold in this codebase because construction is already table-driven (`internal/fn_catalog`, `catalog_derivative`) and each site is a few calls, while matching and exact arithmetic — kept native by the brief — dominate the modules. A second representative batch was judged redundant by this evidence rather than skipped for convenience. |
| ROM-16 (offline rule-program generation) | NOT STARTED | The brief conditions it on ROM-15 proving a net saving; it did not. |
| ROM-17 | OUT OF SCOPE | Explicitly separated from this mission by the brief. |

### 11.5 Test status and known divergences

- Host (`build-rom-host`, Release): **ctest 13/13 passed**, before and after every retained commit.
- Embedded (`build-rom-embed`): **12/13 passed**. The single failure is `contract_core`, PRE-EXISTING
  at `17ae9e0` under `SYMMATH_NO_LIBC_FLOAT`: 16 failing assertions spread over 12 named cases
  (`c36_safe_names_constants`, `cases_c30_nan_e_mixed_paths`, `core_depth_abort_largura_e_shallow`,
  `dec52_rootof_indices`, `dec52_wrappers_intactos`, `definicao_um_lado_ausente`,
  `gr_f11_gates_simetricos_pos_renomacao`, `helpers_de_orcamento`,
  `pattern_select_pegadinha_power_head`, `ponte_com_ast`, `shc024_card_case_and_or_not`,
  `utilitario_diagnostico`). The failing-name set is IDENTICAL before and after the branch
  (diffed case-by-case), so nothing new is masked and nothing was loosened.
- Correctness evidence beyond the suite: a reverse-patch check reconstructed the pre-change expression
  from every line touched by ROM-07 and confirmed equivalence; a real defect found by the suite during
  ROM-09a (a one-sided key comparison in the first version of the flat container made `find` accept a
  strictly greater key) was fixed in production code, never in a test.
- Known limits declared honestly:
  1. `flat_ordered_map` invalidates iterators/references on structural change, unlike `std::map`.
     Every call site that holds a pointer or reference into a canonical polynomial was reviewed
     (`select_leader`, `split_content_and_primitive`, `lead_mono_local`, `division_step`) and none
     mutates its container afterwards; the contract is documented in the header.
  2. No dedicated unit-test TARGET was added to the build manifests in this branch (behaviour is
     covered indirectly by the canonical-polynomial goldens and by the full suite; runner
     registration belongs to the shared task-list zone). As an independent check, `bash
     evidence/rom/contract_checks.sh` compiles a host-only program that exercises the flat container
     contract (lexical order, refused duplicate keys, absent-key absence instead of a nearest-key
     guess, erase, copy equality, reverse iteration) and the AST read helpers (leaf arity zero,
     out-of-range read yields absence, escaped operand keeps its structure alive); it currently
     reports ALL CONTRACT CHECKS PASSED against `build-rom-host/libsymmath.a`.
  3. Runtime and RAM effects were not profiled; the brief allows higher CPU and RAM, and the flat
     container trades lookup complexity for locality.

### 11.6 Recommendation for the owner

1. The three retained commits (`12917cc` ROM-09a, `1c7484e` ROM-07, plus the two ROM-08 commits) are
   internal, behaviour-preserving and individually measured positive on BOTH consumers. They are safe
   to merge into `v2` whenever the owner decides; no public header changed and no reference data moved.
2. The honest magnitude is small: **3,376 B (0.64%)** of the calculus+solve consumer on this
   toolchain. Round 1 and Round 2 (§8, §9) already exhausted the code-generation levers; Phase 2 of
   the ROM brief yields a comparable but smaller increment, and the Phase 3 structural directions do
   not pay on this codebase without a capability cut.
3. Further reduction therefore still requires the pending owner decision INT-SZ-5 (capability
   tiering). Nothing on this branch changes that conclusion: removing ONE heavy family (PV path, trig
   solve families, trig identity engine, integral families) lands under 500 KiB; removing none keeps
   515.6 KiB after this branch.
4. Do not merge anything else from this branch: ROM-09b, the `ast_arg_view` extension and the ROM-15
   interpreter are recorded as measured refusals and were reverted or never wired.

## 12. PUBLIC API SLIMMING (owner directive: public-API breaking changes are ALLOWED, flash is the only objective)

Owner policy for this round (explicit white card): the public API MAY break — `std::vector` in
signatures, `std::function` in callbacks and `shared_ptr<const Node>` as the public representation of
`Expression` are no longer protected by the additive-only house rule while the mathematical basics keep
working (`rom_probe` exit 0 plus a validated core). Adopted items are committed on `v2`; refusals are
recorded with data; nothing was pushed. Mathematical invariants still hold in full: honest absence,
named refusals, exactness, conditions and provenance were untouched, and every consumer's stdout stayed
byte-identical (no golden or pin was re-issued because no observable divergence occurred).

### 12.1 Measurement setup (reproducible)

Toolchain and profiles are the ones pinned in §10.1 (MinGW-W64 GCC 16.2.0, CMake, GNU binutils; host
`build-rom-host` Release, embedded `build-rom-embed` MinSizeRel + `SYMMATH_EMBEDDED_FLAGS` +
`SYMMATH_EMBEDDED_PROFILE`). Consumers: `evidence/rom/rom_probe.cpp` (verbatim brief section 5 probe, no
`ROM_PROBE_ONE`) and `evidence/size-cs/app_cs.cpp`. Both are built through
`evidence/rom/build_probe.sh <profile> <tag>` and `evidence/rom/build_app_rom.sh <out>` against
`build-rom-embed/libsymmath.a`; both record a linker map (`evidence/rom/build_app_map.sh`).

Two size columns are reported, exactly as in §11.1:

1. `stripped` — `strip --strip-all` then `stat -c %s` (the README convention and the primary column of
   §8–§10);
2. `sections` — `.text + .data + .rdata` from `objdump -h` of the stripped binary. This column is
   necessary here because PE file sizes quantize in alignment steps: several adoptions below moved real
   bytes while leaving the file size unchanged or moving it by one step.

Attribution tooling added for this round (measurement only, under `evidence/`, not part of the product):

- `evidence/rom/map_surface.py <map>` — reads a GNU ld map, handles both input-section line forms produced
  by `-ffunction-sections`, demangles with `c++filt` and buckets every retained function into
  algorithm / container-signature / std-container body / std::function / CRT classes;
- `evidence/rom/map_inventory.py <map>` — same source, category view used for the Phase-A table;
- `evidence/rom/obj_weights.sh <lib> <out>` — pre-link code weight per member object, so a change can be
  attributed to a translation unit without relinking;
- `evidence/rom/nm_classify.py`, `evidence/rom/sec_classify.py` — two earlier attempts kept for honesty: COFF
  symbols mostly carry NO size field (111 of 4,972 defined symbols do), and the final image has one
  merged `.text`, so neither can attribute bytes per function. The map-based tools replaced them.

Baseline at `db1ba78` (HEAD before this round), reproduced exactly before any edit:

| Consumer | Exit | stripped B | sections B |
|---|---:|---:|---:|
| rom_probe (embedded) | 0 | 483,854 | 469,992 |
| app_cs (embedded recipe) | 0 | 463,886 | 451,032 |

Pre-existing failures reproduced before editing: host ctest 13/13; embedded ctest 12/13 with the single
documented `contract_core` `SYMMATH_NO_LIBC_FLOAT` failure (16 assertion lines).

### 12.2 PHASE A — inventory of what the public surface costs a consumer

Measured on `probe_base_phase3.map` (483,854 B stripped; 423,998 B attributed to named function
sections after removing duplicate map entries):

| Category | Bytes | Share of image | Functions |
|---|---:|---:|---:|
| SymMath algorithm bodies with light signatures | 235,648 | 48.7% | 1,045 |
| SymMath bodies whose SIGNATURE carries containers (`vector<Expression/Rational/Integer>`, initializer lists, `shared_ptr`, strings) | 119,024 | 24.6% | 400 |
| SymMath bodies whose signature carries nested containers (`flat_ordered_map<vector<pair<string,int>>, …>`, `map<string, …>`, `vector<vector<Rational>>`) | 49,296 | 10.2% | 158 |
| std container machinery actually emitted (member bodies, `_Vector_base`, allocators) | 13,456 | 2.8% | 153 |
| string machinery (`basic_string`, `char_traits`) | 5,888 | 1.2% | 60 |
| `std::function` machinery | 1,584 | 0.3% | 27 |
| application TU itself (everything the public headers forced inline) | 1,344 | 0.3% | 14 |

Targeted sub-measurements that decide the experiment ranking:

1. **`shared_ptr<const Node>` representation**: ALL shared-pointer machinery in the image — control
   blocks, `_Sp_counted_base`, vtables, `__shared_ptr` operators, `push_operand`/`adopt` glue — totals
   **1,856 B** across 34 sections. The node representation is therefore NOT a size driver, which is the
   decisive datum for ROM-PAS-4 below.
2. **Container corps are already deduplicated**: ROM-02's `extern template` work means the linked image
   contains no `std::vector<symmath::…>` member bodies at all; what remains is call-site glue. Removing
   one more user of a container does not remove its bodies (§11.3 measured the same effect for ROM-09b).
3. **`flat_ordered_map`** (private header, result of ROM-09a): its own member instantiations cost
   **1,232 B**; the 35 KB of sections whose signatures mention the type are algorithm bodies of other
   modules that merely pass it around. Flattening further cannot reclaim them.
4. **`std::function`**, by object: `algebra/simplify.cpp.obj` 1,408 B, `core/complexity.cpp.obj` 80 B,
   `solver/solve.cpp.obj` 32 B, consumer TU 64 B (the `ZeroTest` default member initializer).
5. **Consumer-side inline weight** (object compiled from the consumer alone): rom_probe 5,872 B of
   `.text`, of which ~800 B are library-induced instantiations (`IntegrationResult` copy/destructor,
   `SolutionSet` destructor, `vector<Assumption>` destructor, `IteratedRange` destructor, `operator*`
   overloads); `examples/api_tour.cpp` reaches 86,656 B but almost all of it is the tour's own code
   (~3.1 KB of vector/string instantiations).
6. **Largest linked objects** (post-gc-sections): `integ_detail` 56.6 KB, `solver/solve` 51.4 KB,
   `integrate` 48.5 KB, `trig_identities` 25.6 KB, `poly_canon` 24.7 KB, `limit_detail` 22.9 KB.

**Phase-A conclusion (revised by what the round actually measured).** The public API surface is NOT where
the algorithm bytes are: SymMath's own reachable code is 48.7% of the image and everything the surface
forces onto a consumer in signature/callback/representation form sums to roughly 20 KB, most of it shared.
The first reading of that table predicted a 2–4 KB ceiling for the whole phase; that prediction was WRONG,
and the correction is itself part of the finding: the categories above were computed per FUNCTION, which
hides the fact that GNU ld does not fold identical template bodies on COFF output. Census by
*repeated section identity across objects* (12.3, ROM-PAS-8) found ~48 KB of container member bodies and
instantiations emitted once per translation unit — the monomial key list alone appeared in nine different
objects of one executable. That duplication, not the shape of any single signature, was the largest
library-side lever available, and removing it is worth more than all other items of this phase combined.
The mass that remains after it is SymMath's algorithm code that the exercised capability set makes
reachable, plus ~25 KB of CRT formatting code that the CONSUMER pulls through `printf` (see 12.5).

### 12.3 Experiment log (one isolated commit each; savings = before − after, signed)

| Revision | Change | Consumer | Before B | After B | Saved B | Breaking changes | Tests | Decision |
|---|---|---|---:|---:|---:|---|---|---|
| `0e5faa7` | ROM-PAS-6: out-of-line special members for `IntegrationResult`, `LimitResult`, `SolutionSet`, `ReductionResult` | rom_probe / app_cs | 483,854 / 463,886 (sections 469,992 / 451,032) | 483,342 / 463,374 (sections 469,288 / 450,456) | **+512 / +512** (sections +704 / +576) | none (declarations only; types stay aggregates) | host 13/13; embed 12/13 (known); probe exit 0; all 13 example binaries byte-identical | KEEP |
| `4995fdd` | ROM-PAS-2: transformation callbacks without `std::function` on the public face (`RewriteFunctor` = free function + `void*` context) | rom_probe / app_cs | 483,342 / 463,374 (sections 469,288 / 450,456) | 482,830 / 462,350 (sections 468,568 / 449,736) | **+512 / +512** (sections +720 / +512) | YES — `SimplifyOptions::transformations` is now `std::vector<RewriteFunctor>` | same green set; one test call site migrated | KEEP |
| — | ROM-PAS-1: direct-operand reads replacing `args()` temporaries at the remaining read-only sites of `calc_detail.cpp` | `calc_detail.cpp.obj` pre-link weight | 17,200 B | 17,248 B | **−48** | would have been none | compiled clean | REVERTED, refused with data |
| `ac6f439` | ROM-PAS-8a/b/c: one explicit instantiation definition per duplicated container shape (`vector<pair<string,int>>`, `vector<pair<MonoKey,Rational>>`, `vector<Assumption>`, `vector<Vector>`, `vector<vector<Rational>>`) with matching `extern template` declarations | rom_probe / app_cs | batch a: 482,830 / 462,350 → 478,222 / 458,254; batch b: → 472,590 / 452,622; batch c: → 472,078 / 451,598 | as listed | **+4,608 / +4,096**, then **+5,632 / +5,632**, then **+512 / +1,024** (each batch measured in isolation before combining) | header-only consumers must link the archive for these shapes (same consequence ROM-02 already has) | host 13/13; embed 12/13 (known); consumer stdout byte-identical | KEEP |
| `b0f03bb` | ROM-PAS-8d: same centralisation for the two `flat_ordered_map` specializations of the canonical-polynomial layer | rom_probe / app_cs | 472,078 / 451,598 (sections 457,848 / 439,016) | 471,566 / 451,598 (sections 457,496 / 438,664) | **+512 / 0** file (sections **+352 / +352**) | none (private header) | same green set | KEEP (small; adopted inside the PAS-8 family per the INT-R2-TRG precedent) |

The census method that produced ROM-PAS-8, recorded so it can be repeated: group retained map sections by
demangled identity, keep those with copies > 1, and sum `copies × unit size`. At the baseline this yields
~48 KB of duplicated non-SymMath instantiations across 16–21 objects each for the top shapes; after the four
PAS-8 commits the residual drops to ~10.7 KB, and inspection shows the residual is IPA clone duplication
(12.4, PAS-9) rather than template instantiation.

Cumulative result of all adopted commits, verified by a FRESH configure+build of `v2`
(`build-rom-final-embed3`, clean tree at `b0f03bb`):

| Consumer | Baseline stripped B (`db1ba78`) | Final stripped B | Delta B | Delta % | Sections delta B |
|---|---:|---:|---:|---:|---:|
| rom_probe (embedded profile) | 483,854 | **471,566** | −12,288 | −2.54% | −12,496 |
| app_cs (embedded recipe) | 463,886 | **451,598** | −12,288 | −2.65% | −12,368 |

The fresh link reproduces the incremental numbers exactly (probe 471,566 / 457,496 sections; app_cs
451,598 / 438,664 sections). Isolation notes: ROM-PAS-6 was measured alone by reverting the ROM-PAS-2
files and rebuilding; each PAS-8 batch was built and measured separately before the batches were combined;
the per-batch figures above are therefore measurements, not arithmetic differences.

**Host-profile tradeoff (recorded, same class as §10.3 item 1).** The ROM-02 discipline only pays where
`SYMMATH_EMBEDDED_FLAGS` supplies function/data sections for `--gc-sections` to prune. Measured on the
host Release proxy with the same probe: 1,355,790 B at `db1ba78` versus 1,391,118 B at the final
revision (**+35,328 B worse**), stdout identical. Gating the new `extern template` declarations behind
`SYMMATH_EMBEDDED_PROFILE` was considered and REJECTED: a consumer whose flag state differs from the
archive's would then see no definition at all and fail to link, which trades a measurable host regression
for a build-failure mode. The embedded target is the assignment's object, so the change is kept and the
host figure is labelled a proxy that regresses.

Per-target survey of ALL repository binaries between `db1ba78` and an intermediate revision
(`4995fdd`, section sums, identical toolchain and flags): every one of the thirteen example/test binaries
was UNCHANGED (delta 0 B) after ROM-PAS-6 + ROM-PAS-2 — those two items help only consumers that copy or
destroy integration/limit/solve results by value and that use the simplify transformation preset. The
ROM-PAS-8 family does move the examples as well (shared internal containers), but its effect was measured
on the two benchmark consumers only; the examples were rebuilt and their stdout verified unchanged rather
than re-measured for size.

### 12.4 Refusals with measurement (each was either spiked or bounded by an inventory number)

| ID | Candidate (phase item) | Measured evidence | Verdict |
|---|---|---|---|
| PAS-1 | Accessor views replacing `args()` at the remaining 322 internal read sites (public count/at exposure included) | Converted nine read-only sites in `calc_detail.cpp` to `ast_arg_count`/`ast_arg_at` loops and rebuilt: object grew **+48 B** (17,200 → 17,248). At `-Oz` the temporary vector plus references beats index arithmetic plus N refcount acquisitions. Confirms §11.4 with a second, independent spike on different code. Making `args()` itself return a view would additionally require auditing every site that sorts, mutates or stores the returned vector. | REFUSED with data (spiked, reverted) |
| PAS-2b | Convert the remaining callback faces (`ZeroTest` in `linalg/solve.hpp`, `ComplexityFunction` in `core/complexity.hpp`) | Ceiling measured directly: 80 B in `complexity.cpp.obj`, 32 B in `solver/solve.cpp.obj`, 64 B in each consumer TU (the `LinalgOptions::zero_test` default member initializer instantiates `std::function` there although no implementation ever reads it). Total ceiling ≈ 180 B per consumer, i.e. below the stop rule; `ComplexityFunction` conversion additionally touches every `simplify(...)` call site with a custom cost. | REFUSED (below threshold; recorded to stop re-testing) |
| PAS-3 | Flat matrix input (`span`/pointer+count at the edges, `Matrix` storing contiguous rows) | Inventory bound: consumer-side cost of nested `vector<vector<Rational>>` shapes is **80 B** in the probe TU; the 12,096 B of bodies whose signatures mention nested vectors are solver/rat_detail ALGORITHMS whose size is set by their mathematics, not by the container shape. `matrix.cpp.obj` contributes 1,200 B pre-link. No by-value vector parameter exists among linked functions (census: 0), so there is no hidden copy to remove either. | REFUSED (ceiling below threshold; refactor risk unsupported by data) |
| PAS-4 | ROM-12 revisited with breaking permission: arena backend (`NodeId` = u32) inside the heaviest path, converted at the public boundary | Decisive datum measured this round: the ENTIRE `shared_ptr` machinery in the image is **1,856 B** (34 sections, including control blocks, vtables and the `push_operand`/`adopt` glue). An arena backend must coexist with the public `Expression` at every boundary (conditions, provenance and auxiliary expressions all escape), so it carries BOTH representations through the heaviest path while attacking a category worth under 2 KB — smaller than the adapter overhead that §11.4 already estimated as comparable to the whole retained Phase-2 increment (3.4 KB). Lifetime would additionally need checkpoint/promotion machinery at operation boundaries. | REFUSED, structural refusal strengthened with a measurement (no prototype shipped) |
| PAS-5 | ROM-13-style tagged handles / small-value encoding in the handle | Depends on PAS-4, whose refusal stands; independently it adds a SECOND arithmetic path, which the brief explicitly warns grows Flash. No prerequisite mechanism exists to encode into. | REFUSED (prerequisite refused) |
| PAS-7 | Duplicate-literal merging for libstdc++ assertion strings | Census of the stripped image: 298 string literals ≥ 8 characters, 188 unique, **3,537 B of duplicated literal bytes** — dominated by `vector::_M_realloc_append`, "cannot create std::vector larger than max_size()", `vector::_M_range_check…`, `basic_string: construction from null is not valid`. Each copy is attached to inline `std::vector` growth code instantiated per translation unit (present once in each of ~40 library objects) and is emitted unconditionally by libstdc++ for C++ > 201103L. Reclaiming it requires either dropping `std::vector` internally (ROM-11, refused twice) or a linker-level merge that COFF + GNU ld does not perform; lld could fold but loses `--gc-sections` (+130 KiB, §9.3 item 1). | REFUSED with data (no source-level lever on this toolchain) |
| PAS-9 | Suppress IPA clones to remove the residual duplication left after ROM-PAS-8 (`-fno-ipa-sra`) | After PAS-8 the census still lists ~10.7 KB of sections repeated across objects (`vector<Expression>` constructor/assignment 2,128 B in 21 copies, `_M_range_insert` 2,448 B, `vector<Assumption>` destructor/assignment 2,208 B, `_Vector_base<Expression>::_M_allocate` 816 B). Inspection shows these are NOT template instantiations the `extern template` can suppress: they are IPA-specialised CLONES (`.isra.0`, `.part.0`) that GCC emits per caller. A controlled per-TU rebuild with `-fno-ipa-sra` measured `integ_detail −1,216 B`, `solve +48 B`, `integrate +144 B` — net neutral-to-worse on the three hottest units, and the knob changes code generation globally. | REFUSED with data (measured per TU; not adopted) |
| — | Unity build, lld ICF, clang++, catalogs, ROM-09b, `ast_arg_view` iteration, ROM-15 VM, ROM-11 STL pool | Not retried: each is already a recorded refusal with data in §8.3, §9.3 or §11.4, and nothing in this round produced new evidence about them. | NOT RETRIED (per owner instruction) |

### 12.5 Largest single finding of the round: consumer I/O discipline (measured, not yet applied to the pinned probe)

`rom_probe.cpp` prints with `std::printf("%s …")`. On this toolchain that pulls the MinGW formatting
engine into the link even though `SYMMATH_NO_LIBC_FLOAT` is defined: `__mingw_pformat` (3,277 B),
`__gdtoa` (5,494 B) and `__pformat_emit_xfloat` (1,245 B) are present in the final image. A spike copy
of the probe with identical output written through `std::fputs` measures:

| Variant | Exit | stripped B | sections B | stdout |
|---|---:|---:|---:|---|
| pinned probe (`printf`) | 0 | 482,830 | 468,568 | baseline |
| spike (`fputs`, `evidence/rom/rom_probe_fputs.cpp`) | 0 | **456,718** | **444,312** | byte-identical |

**Saving: 26,112 B stripped / 24,256 B sections — 5.4% of the image, larger than every library-side
experiment of this phase combined.** The pinned baseline was deliberately NOT changed (comparability
with §10.2/§11.3 requires the brief's probe verbatim); the finding belongs in the migration guide:
an embedded consumer that formats with `fputs`/`fwrite`/`std::string` writes instead of `printf` starts
~24 KiB lower. `app_cs.cpp` already follows this discipline (it uses `fwrite`), which is consistent with
its smaller image and with the zero effect seen on the other examples.

### 12.6 Test status, divergences and migration

- Host (`build-rom-host`, Release): ctest **13/13 passed** before and after every commit of this round.
- Embedded (`build-rom-embed`, and again in the fresh `build-rom-final-embed3`): ctest **12/13**; the sole
  failure is the documented PRE-EXISTING `contract_core` case under `SYMMATH_NO_LIBC_FLOAT`, with the
  same 16 assertion lines as the baseline — nothing new, nothing masked, no golden touched.
- Independent behavioral check beyond the suite: every one of the thirteen repository binaries was built
  from `db1ba78` in a separate worktree and from the final revision, executed, and diffed — **all
  thirteen stdout streams and exit codes are byte-identical** across the two revisions. `rom_probe` and
  `app_cs` likewise produce identical stdout at both revisions, both exit 0.
- Divergences introduced: NONE observable. No status name, condition, provenance, identifier, precision
  decision or refusal channel changed. DEC-35 append-only was respected (no enumerator renamed or removed).

Migration required by the adopted changes:

1. ROM-PAS-2 (breaking): `SimplifyOptions::transformations` is now `std::vector<RewriteFunctor>` where
   `RewriteFunctor { Expression (*call)(const Expression&, void* context); void* context; }`.
2. A capturing lambda migrates to a free function plus the address of its captured state as `context`;
   a capture-less lambda migrates to `call` alone. Expressive power is unchanged.
3. `default_transformations(scope)` still exists as an adapter over the same preset and order, so code
   that only introspects the preset keeps compiling; new code should use
   `default_rewrite_functors(scope)` + `apply_rewrite(functor, expression)`, whose absent-functor case
   answers with a null `Expression` (absence stays named, never guessed).
4. Only one call site in the repository needed a textual change
   (`tests/algebra_simplify_rational_test.cpp`, the custom identity transformation).
5. ROM-PAS-8 / PAS-8d (non-breaking for source, breaking for HEADER-ONLY builds): five container shapes
   plus two `flat_ordered_map` specializations are now supplied by the archive instead of being
   materialised locally. A consumer that compiles against the headers WITHOUT linking `libsymmath.a`
   must provide those bodies itself — the identical consequence ROM-02 already carries for
   `vector<Expression>`, `vector<NodePtr>`, `vector<Integer>` and `vector<Rational>`. Any build that
   links the static archive is unaffected.
6. Build-profile note: a HOST Release build of the library grows by ~35 KB (see 12.3 tradeoff); consumers
   targeting flash keep the embedded recipe and gain the full 12 KB.

### 12.7 Recommendation

1. Push all four commits (`0e5faa7` ROM-PAS-6, `4995fdd` ROM-PAS-2, `ac6f439` ROM-PAS-8, `b0f03bb`
   ROM-PAS-8d) plus this ledger commit: each is individually measured positive on both benchmark consumers,
   behaviorally inert across all thirteen repository binaries (stdout and exit codes byte-identical to
   `db1ba78`), and the whole round carries ONE documented migration item (ROM-PAS-2).
2. The honest total of library-side work in this phase is **−12,288 B per consumer (−2.5% … −2.65%)**, with
   roughly 87% of it coming from one mechanism: not duplicating container member bodies across translation
   units. That mechanism was invisible before Phase A because the cost lives in the LINKED image, not in
   any single object file.
3. Apply the 12.5 finding to shipped consumers first — avoiding `printf` in application output paths is
   worth ~24 KiB, twice the total of this phase's library-side work, and costs nothing.
4. Do not expect further gains from public-API surface changes: after PAS-8 the residual duplication is IPA
   clone duplication (measured, 12.4 PAS-9) and every other candidate lands below the stop rule.
5. Crossing any larger threshold still requires the pending INT-SZ-5 / R3 capability-tiering decision
   (integration families, PV path, trig solve families, trig identity engine): the algorithmic mass
   measured in 12.2 is reachable because it is exercised.

## 13. PROFILE POLICY: decimal digit publication (owner decision, no production code change)

**Owner decision (recorded here because it is a profile-policy decision, not a size experiment):**
publishing decimal digits of an approximate value through the C library is the responsibility of the
FRONTEND (application output layer), not of `libsymmath`. The embedded profile removes the libc float
conversion facility on purpose (`CMakeLists.txt`, `-DSYMMATH_NO_LIBC_FLOAT` in the embedded-profile
compile options; comment at that line documents the ~10 KB of `__gdtoa` / `__pformat_emit_*` it drops),
so the embedded profile does NOT promise true decimal digits for magnitudes beyond the range covered by
pure integer arithmetic. What remains in the library is the diagnostic minimum: exact digits inside the
integer-arithmetic reach, the approximation marker `~`, and honest absence everywhere else.

### 13.1 Measured behaviour of both channels (independent probe)

Probe: a standalone program compiled against `include/` + `src/` and linked with the embedded-profile
`libsymmath.a` from `build-rom-final-embed3` (MinSizeRel, `-Oz`, exception-free). Source of the probe and
its full output are kept under `evidence/profile_probe/` (`probe.cpp`, `embed_actual.txt`).

| Channel | Value | Embedded profile (measured) | Host profile |
|---|---|---|---|
| `format(approximate(Numeric{x}))` | 3.141592653589793 | `~3.141593` | `~3.141593` |
| `format(approximate(Numeric{x}))` | 1e12 / 1.8e13 | `~1000000000000.000000` / `~18000000000000.000000` | identical |
| `format(approximate(Numeric{x}))` | 1.9e13, 1e17, 1e18, 9.99e17, −1e15, 1e19 | `<numeric-fora-de-range>` | true digits |
| `Numeric::to_string(6)` | 1e15, −2.5e13, 18446744074000.0 | empty string | true digits |
| `Numeric::to_string(6)` | 18446744073709.0 (exact ceiling) | `18446744073709.000704` | identical |
| `Numeric::to_string(18)` | 18.0 / 19.0 | `18.000000000000000000` / empty string | both true digits |
| `format(approximate(Numeric{x}))` | NaN / ±Inf / −0.0 | `~nan` / `~inf` / `~-inf` / `~0.000000` | identical |

Reading of the table: the split is not arbitrary. A magnitude is published with true digits exactly when
the hand-written integer path covers it (`|x|·10^d + 0.5 < 2^64`, i.e. ≈1.8446744073709e13 for d=6,
|x| < 19 for d=18); outside that reach the embedded profile answers with the honest absence channel that
was already implemented before this decision — named label `<numeric-fora-de-range>` on the dump face
(`src/core/format.cpp`) and the empty string on `Numeric::to_string()` (`src/internal/text.cpp`,
`Buffer::fixed` emitting `?`).

### 13.2 Contract pins re-anchored per profile

The three ctest cases that pinned true decimal digits were failing in the embedded profile (12/13 before,
13/13 after). The pins are now profile-aware, and the host expectations are unchanged text:

- `tests/output_serialization_c36_test.cpp` — `c36_numeric_magnitudes_pos_guard` keeps N02/N04/N05 as
  byte-exact digit pins valid in BOTH profiles, splits N06/N08–N12 into the embedded expectation
  `<numeric-fora-de-range>` versus the host digit pins, and asserts explicitly in the embedded branch
  that no false value of the `~0.000000` class is published. `c36_u64_ceiling_e2e` keeps BND1 shared and
  splits BND2 (empty string) and E2E1 (named absence label) with an explicit tripwire.
- `tests/core_format_test.cpp` — `shc186_guard_d6` keeps the exact-ceiling pin shared and pins
  `format(approximate(Numeric{1e15})) == "<numeric-fora-de-range"`, `to_string(6).empty()` plus an
  explicit "collapse-to-zero stays dead" assertion; same treatment for the d=18 boundary and for
  `shc186_canal_honesto_janela_arredondamento` (1e30 and the 2^64 window).

The inviolable criterion of SHC-186 is asserted in BOTH profiles: no channel may publish a value of the
false-zero class. The original defect stays dead in the embedded profile because the channel refuses to
print, never because it prints zeros.

### 13.3 Verification

| Check | Command | Result |
|---|---|---|
| Embedded suite | `cmake --build build-rom-final-embed3 -j20 && ctest -j20` | 13/13 passed |
| Host suite | `cmake --build build-rom-final-host -j20 && ctest -j20` | 13/13 passed |
| Flash impact | `sha256sum -c` of every `.stripped` executable and `libsymmath.a` in `build-rom-final-embed3`, before vs after | all OK except `symmath_contract_core.stripped.exe` |

The single changed binary is the test executable itself, which is the object of the edit. Every artifact
that would occupy flash — the static archive and all nine production executables plus four demos — is
byte-identical before and after (`embedded_min.stripped.exe`, `symmath_api_tour.stripped.exe`,
`physics_throw.stripped.exe`, `quartic_oscillator.stripped.exe`, `wolfram_recipes.stripped.exe`,
`demo_*`, `libsymmath.a`). This phase added zero bytes of flash.

### 13.4 Owner extension: locate and remove the dependency (unified behaviour in every profile)

Owner instruction following §13.1–§13.3: **locate and clean up those dependencies**. Interpretation
applied: decimal-digit publication through libc float is a frontend responsibility, so the library is
unified on honest-no-digits behaviour in ALL profiles, which removes the `#ifdef` bifurcation as a source
of tension. Breaking API changes were accepted by the owner for this item.

#### Inventory of every decimal-formatting / libc-float site in `src/` + `include/`

| Site | Role | Action taken |
|---|---|---|
| `src/internal/text.cpp` — `reserva_formatada()` calling `std::snprintf(buffer, …, "%.*f", …)` | The ONLY libc floating-point formatting call in the whole library; the digit-publishing fallback above the integer-arithmetic reach | REMOVED together with its `#ifndef SYMMATH_NO_LIBC_FLOAT` guard and its `#include <cstdio>` |
| `src/internal/text.cpp` — `format_fixed()`, two call sites that routed out-of-range values into that fallback (`decimals > 18 \|\| !within_exact_range(value)`, and the SHC-186 u64 scale guard) | Decision points where digits were published or refused | Both now answer `false` directly: one honest-absence rule, no profile branch |
| `src/internal/text.cpp` — hand-written integer path (`kScale[19]`, u64 narrowing, digit loop) plus `Buffer::integer`, `Integer::to_decimal`, `Buffer::rational` | Diagnostic minimum: exact digits, rationals, integers | KEPT unchanged (they never touched libc float) |
| `src/core/numeric_value.cpp:11-15` — `Numeric::to_string(unsigned)` | Public face translating a refusal into the empty string | KEPT unchanged (already the honest channel) |
| `src/core/format.cpp:133-141` — dump face of `NodeType::Numeric` | Translates the empty string into the named label `<numeric-fora-de-range>` | KEPT unchanged; stale comment about the build-profile facility corrected |
| `src/internal/text.hpp` header contract | Documented "exactly ONE snprintf contact" | Comment corrected to state there is now NO libc textual contact |
| `src/*/…` — 23 uses of `std::to_string(...)` (simplify diagnostics, `limit_detail`, `poly_canon`, `rat_detail`, `trig_identities`, `linalg/solve`, `numeric/integrate`) | Integer/enumeration diagnostics only | NOT TOUCHED (no float conversion involved; verified by argument types and by symbol census) |
| No other site | Grepped: no `%f/%e/%g` format string, no `strtod`/`atof`/`to_chars`, no stream insertion of doubles anywhere in `src/` or `include/` | Nothing to clean |

Result: `grep -rn "SYMMATH_NO_LIBC_FLOAT\|%.\*f\|snprintf" src include` returns comment text only — no
conditional code and no libc float-formatting call remains.

#### Decision about the `-DSYMMATH_NO_LIBC_FLOAT` compile definition

The definition is RETAINED but INERT. Rationale: no conditional code references it any more, so keeping it
changes no byte; removing it would invalidate every historical measurement and build recipe recorded in
this ledger (and in `README.md`, `SYMMATH_ROM_IMPLEMENTATION.md`) that names the flag as part of the
embedded recipe. The comment at the definition records explicitly that it gates nothing and that observable
behaviour is identical with or without it. Eliminating the line is a purely cosmetic follow-up if a future
round wants the recipe restated.

#### Measured impact

Method: two dedicated build directories per profile (`evidence/profile_probe/build_{pre,post}_{embed,host}`),
configured identically to the pinned build dirs, built from the same revision with and without the
production change. Note on hashes: on this toolchain a relink of unchanged sources produces a different
PE image (the `TimeDateStamp` field moves), so cross-directory HASH comparison is not valid evidence;
byte SIZE per target and the linked-image contents are used instead. Within a single build directory the
hashes are stable, which is why the §13.3 verification could compare them.

| Artifact (embedded profile, `.stripped`) | pre | post | delta |
|---|---:|---:|---:|
| `symmath_api_tour.stripped.exe` | 784,398 | 784,398 | 0 |
| `physics_throw.stripped.exe` | 275,470 | 275,470 | 0 |
| `quartic_oscillator.stripped.exe` | 297,486 | 297,486 | 0 |
| `demo_integral_quadrature.stripped.exe` | 349,198 | 349,198 | 0 |
| `demo_solve_verify.stripped.exe` | 259,086 | 259,086 | 0 |
| `demo_limit_two_routes.stripped.exe` | 210,446 | 210,446 | 0 |
| `wolfram_recipes.stripped.exe` | 157,198 | 157,198 | 0 |
| `demo_ode_adaptive.stripped.exe` | 106,510 | 106,510 | 0 |
| `embedded_min.stripped.exe` | 48,654 | 48,654 | 0 |
| `libsymmath.a` (archive bytes) | 3,461,212 | 3,461,212 | 0 |

**Embedded flash delta = 0 B, exactly as expected**: the embedded profile already compiled the fallback
out, and `text.cpp.obj` is byte-size identical before and after (5,543 B in both). `nm` finds no
`__gdtoa` / `__pformat_emit_*` symbol in either image, so nothing was gained or lost on flash.

| Artifact (HOST Release, non-stripped) | pre | post | delta |
|---|---:|---:|---:|
| `symmath_api_tour.exe` | 2,759,600 | 2,725,870 | **−33,730** |
| `embedded_min.exe` | 938,981 | 905,425 | **−33,556** |
| `libsymmath.a` | 4,227,518 | 4,227,022 | −496 |
| `text.cpp.obj` | 8,515 | 8,020 | −495 |
| `nm` census of `__gdtoa`/`__pformat*` in `symmath_api_tour.exe` | 7 symbols | **0 symbols** | −7 |

The real gain of this item is therefore HOST-side and structural: the host image loses ~33 KiB of printf
float machinery, and the profile-dependent behavioural split disappears. Pinned cs application
(`evidence/size-cs/app_cs.cpp`, built with `evidence/size-cs/build_app.sh` against the embedded-profile archive):
stripped **451,598 B before and after**, exit code 0 in both, stdout byte-identical in both.

#### Behavioural unification proof (independent probe)

`evidence/profile_probe/probe.cpp` prints all channels relevant to the policy for 30 labelled inputs and was
linked four times: against the pre-change EMBEDDED archive, the pre-change HOST archive, the post-change
HOST archive, and (unchanged) compared with the embedded output.

* Pre-change: HOST vs EMBEDDED differ on exactly 16 of the 30 outputs — precisely the 16 assertions that
  `contract_core` reported as failing in the embedded profile before this mission (N06, N08–N12, BND2,
  E2E1, D6a/b/c/e, D18a, H1/H2/H3). Outputs: `evidence/profile_probe/host_pre_actual.txt`.
* Post-change: HOST output is byte-identical to the EMBEDDED output —
  `diff evidence/profile_probe/embed_actual.txt evidence/profile_probe/host_post_actual.txt` reports no difference.

Product-visible effect on registered examples: NONE. All nine example/demo binaries print byte-identical
stdout in both profiles, before and after this change (`evidence/profile_probe/stdout_{pre,post}/`), because none
of them prints a magnitude outside the integer-arithmetic reach. No documented stdout divergence was
therefore necessary.

#### Re-pinned contract cases (universal expectation, no `#ifdef` left in tests)

| File | Case | New expectation (all profiles) | Kept byte-exact inside the reach |
|---|---|---|---|
| `tests/output_serialization_c36_test.cpp` | `c36_numeric_magnitudes_pos_guard` | N06/N08–N12 publish `<numeric-fora-de-range>` + explicit "no false `~0.000000`" tripwire | N02 `~3.141593`, N04, N05 |
| `tests/output_serialization_c36_test.cpp` | `c36_u64_ceiling_e2e` | BND2 → empty string; E2E1 → named absence label + tripwire | BND1 `18446744072999.999488` |
| `tests/core_format_test.cpp` | `shc186_guard_d6` | `format(approximate(Numeric{1e15}))` → named label; `to_string(6)` → empty; ceiling+2 → empty; explicit collapse tripwire | exact ceiling `18446744073709.000704` |
| `tests/core_format_test.cpp` | `shc186_guard_d18_drift` | `to_string(18)` at \|x\|=19 → empty + tripwire | 18.0 at d=18, 0.3333, `~-2.500000` |
| `tests/core_format_test.cpp` | `shc186_canal_honesto_janela_arredondamento` | 1e30 → named label; 2^64 window → empty label on both faces + tripwire | `~0.500000` drift pins |

Each former per-profile `#if defined(SYMMATH_NO_LIBC_FLOAT)` block was collapsed into one universal
expectation; the SHC-186 anti-collapse criterion (no value of the false-zero class is ever published) is
asserted explicitly in every affected case, so the original defect stays dead by construction rather than
by accident.

### 13.5 Test status after the unification

| Profile | Command | Result |
|---|---|---|
| Embedded (MinSizeRel + EMBEDDED_FLAGS + EMBEDDED_PROFILE) | `ctest -j20` in `build-rom-final-embed3` | **13/13 passed** (was 12/13) |
| Host (Release) | `ctest -j20` in `build-rom-final-host` | **13/13 passed** |
| Pinned cs app | `evidence/size-cs/build_app.sh` + run | exit 0, stdout byte-identical to the recorded baseline |

Known unrelated observation: configuring the project emits a pre-existing CMake syntax warning at
`CMakeLists.txt:274` (`$CHECK_JOBS` instead of `${CHECK_JOBS}`); it is untouched here because it belongs to
no file edited by this mission.

#### Attribution of the zero embedded delta (per-function disassembly census)

Comparing the pre/post embedded images function by function (`objdump -d`, instruction text normalized for
addresses and displacements):

| Image | Functions linked | Functions whose code differs | Added / removed functions |
|---|---:|---|---|
| `embedded_min` | 281 → 281 | `symmath::text::format_fixed(double, unsigned, std::string&)` only | none / none |
| `physics_throw` | 1211 → 1211 | same single function | none / none |
| `quartic_oscillator` | 1283 → 1283 | same single function | none / none |
| `wolfram_recipes` | 830 → 830 | same single function | none / none |
| `symmath_api_tour` | 2678 → 2678 | same single function | none / none |
| `demo_ode_adaptive` | 506 → 506 | none | none / none |

Interpretation: the removal is confined to the one function that owned the fallback; every other byte of
every embedded image is unchanged, and section padding absorbs the small control-flow simplification, which
is why the total stripped size stays exactly equal. This is the mechanism-level explanation of the 0 B flash
delta reported above — the change is real code deletion inside one function, not a no-op edit.

## 14. INTEGRADOR row_* — custo ROM dez/2026 (auditoria de fusão, sem edição em src/include)

Auditoria ordenada pelo dono sob a restrição "o tamanho do código na ROM é um gargalo REAL"
(alvo ESP32): cada regra viva `row_*` do integrador cobra bytes de flash e o critério de
permanência passou a incluir custo de ROM medido. SEÇÃO APPEND-ONLY; relatório completo com
metodologia e probes reproduzíveis em `evidence/audit_row/relatorio_auditoria_rows.md`.

### 14.1 Setup de medição (reproduzível; isolado do build/ compartilhado)

Perfil embed da casa (§10.1: MinSizeRel + EMBEDDED_FLAGS + PROFILE) compilado em build próprio
`evidence/build-audit-embed` a partir de uma árvore-símbolo (`evidence/audit_row/tree`: symlinks para o
repo; única cópia real = integrate.cpp, alvo dos patches de probe). Bytes por função via
`nm -S --size-sort` sobre o objeto do link; cross-check por map-file de link host O3
(`-Wl,-Map`, precedência mem-bench §8). Corpus empírico: 295 DSLs da campanha-int extraídas de
tests/integration_campaign_test.cpp (+8 extras). Stub empirical por regra: `return std::nullopt`
no corpo da row (stub_rows.py), rebuild isolado, diff contra baseline limpo (`out_base.txt`).

Números-chave medidos:

| Grandeza | Valor |
|---|---:|
| Código .text do TU integrate.cpp.obj (perfil embed, símbolos definidos) | **73.328 B** (175 símbolos) |
| Símbolos row_*/alone diretos (29 símbolos de código; row_constant/row_sum inlined) | **28.912 B** (~39% do TU) |
| integrate.cpp.obj no link host O3 (map-file) | 149.312 B `.text` — MAIOR objeto do exe (de 1.184.960 B linkados; próximo: integ_detail.cpp.obj 112.416 B) |
| Baseline cobertura corpus | 245 casos fecham (sem/hipóteses combinadas); zero perdas silenciosas nas variantes |

### 14.2 Classificação agregada das 32 rows ativas (+3 aposentadas já de custo zero)

- **8 ATALHOS PUROS** — stub ⇒ 0 casos perdidos no corpus de 295 (medição direta E cumulativa):
  row_atan_numeric (1152 B), row_atan_symbolic (1152 B), row_atan_radical (1152 B),
  row_log_difference (1760 B), row_atan_general (1744 B), row_sqrt_circle (992 B — hoje não
  dispara em NENHUM caso do corpus), row_fn_param_linear (880 B), row_log_ratio (352 B; participa
  de 33 casos no trace mas todas as rotas alternativas os fecham; 5 formas mudam, equivalentes
  até constante). Fusões cumulativas medidas: família atan 5-em-1 fora ⇒ 0 perdas; trinceta
  circle+fnparlin+logratio fora ⇒ 0 perdas.
- **18 ESPECIALIZAÇÕES JUSTIFICADAS** com números de cobertura (seleção): row_rational (−21 casos),
  row_composite (−26), row_parts (−9, +21 formas), row_power_reduction (−10), row_sqrt_quadratic
  (−7; 2288 B + helper sqrt_standard_form 1840 B), row_pow_base_a (−7: exp007-010/017/020, par003),
  row_sech_squared (−4: trig017/018, hyp005/006), row_identity_candidate (−6),
  row_sqrt_reciprocal_linear (−2: rad003/rad018; 2496 B = maior símbolo row individual),
  row_atan_declared_square (limitação comprovada: sinal de 'a' simbólico indecidível pela aritmética
  geral — canal QuadraticSignUndetermined; mantém par001/par009), row_erf_gauss (não-elementar,
  sem alternativa geral possível), marginais ≤1 perda: param_quadratic (par002), reciprocal_split
  (log011), pow_parametric/pow_param_affine (par007), affine_power_reduce (rat027 + 7 formas),
  exponent_combine (3), derivative_pair (3).
- **5 MECANISMOS-BASE** (o próprio "geral": constant/sum/scaled/power/expand_fallback) + 2
  estruturais (dispatcher row_atan, ibp_alone_row). As 3 rows aposentadas (csc/cot/coth —
  ARQUITETURA-INT §3) já custam ROM zero.

Helpers exclusivos da família atan (recuperáveis só com a fusão da família): quadratic_term_shape
944, scaled_quadratic_denominator 400, read_symbolic_square_den 768, squared_mul_term 224,
read_symbolic_radical_den 688, read_log_difference_den 1120, exact_isqrt 96 (+ racional_square_root
192 compartilhado com sqrt_quadratic). Pool compartilhado (não recuperável por remoção individual):
split_reciprocal 832, generic_reciprocal_denominator 496, monomial_ratio_scale 448,
proportional_scale_expr 576, elementary_primitive 320, composite_kernel/proposal 1120.

### 14.3 Plano de remoção futura (fase RED própria; impacto = HIPÓTESE [MEDIR-DEPOIS])

Ordenado por (casos perdidos=0 medidos × ROM recuperada máxima); nada removido nesta missão:

1. Fusão atan 5-em-1 (remove numeric/symbolic/radical/log_difference/general + helpers acima;
   mantém declared_square): perdas medidas 0; esperado ≈ 11–13 KB de código [MEDIR-DEPOIS];
   exige re-pin de 5 goldens de FORMA (equivalência até constante verificada no corpus).
2. Trinceta circle/fnparlin/logratio: perdas medidas 0; esperado ≈ 2,2 KB direto [MEDIR-DEPOIS].
3. Consolidação das recíprocas (reciprocal_split + pool split_reciprocal): ganho líquido esperado
   <1 KB [MEDIR-DEPOIS], depende do item 1.
4. Família base-a/p-paramétrica e núcleos compostos/partciais/IBP/reduções/erf: MANTIDOS com
   números (84+ casos; pins BUG-INT ativos) — remoção seria regressão de cobertura medida.

Teto do plano zero-perda: ≈13–15 KB de código-fonte impactado no TU integrador [HIPÓTESE — bytes
de fonte ≠ bytes de binário pós-link; lição registrada do REJECT do ROM-04 (§10.4); confirmação
exige medição antes/depois por sonda como no §10.2].

Test status desta auditoria: nenhuma mudança em src/include/tests/ui; suíte da casa intocada;
probes e logs em evidence/audit_row/ (scripts versionados; binários/logs grandes ficam fora).

### 14.4 EXECUÇÃO dez/2026 — passos 1️⃣ e 2️⃣ removidos com medição antes/depois (APÊNDICE)

Execução ordenada pelo dono após a auditoria §14.3. Metodologia da casa cumprida por passo:
baseline de corpus byte-a-byte → RED próprio medido (pins que falham ANTES da remoção, log em
evidence/exec_row/red_step1.log; equivalência até constante PROVADA par a par antes de cada re-pin —
dupla prova D(P_new−P_old)=0 estrutural + confirms_antiderivative das duas formas, sonda
versionada evidence/exec_row/equiv_probe.cpp, saída equiv_proof.txt) → remoção física → varredura
pós (zero perdas = critério não-negociável) → suítes completas verdes → medição ROM no perfil
embed da casa (§10.1) em build PRÓPRIO evidence/build-rom-exec (build/ compartilhado intocado para a
medição). Receita app_cs original NÃO está mais disponível (evidence/size-cs foi limpo); o proxy pós-link
medido é o executável DA ÁRVORE demo_integral_quadrature.stripped.exe (mesma receita embed, link real).

**PASSO 1 — família atan: REMOVIDAS apenas row_atan_numeric + row_atan_general (+helper exclusivo
scaled_quadratic_denominator/ScaledQuadratic). REVERTIDAS COM PERDA REAL MEDIDA: row_atan_symbolic
(DEC-29), row_atan_radical (QUAD-PARAM/2a) e row_log_difference (QUAD-PARAM/2b)** — motivo: os
goldens da casa pinam formas que o corpus de 295 NÃO cobre (parser guarda x² como u·n; canal REPL
com AntiderivativeDomain::Real difere da chamada direta da sonda): ui/tests/repl_corpus/
47_assume_positiva_arctan.expect.txt e ui/tests/test_regressions_c45.cpp exige(m)
intg(1/(x*x+a),x)[a>0]→arctan(a^{-1/2}x)·a^{-1/2}, 1/(x*x−q)[q>0]→família log, e a FTC definida
1/(x*x+b²)[b≠0]→recusa condicional dominio_real_nao_provedo (rota DEC-29). Descoberta metodológica
registrada: varredura só-de-corpus NÃO detecta estas perdas — as suítes completas sim (lição para
fusões futuras: rodar ctest raiz+ui antes de commitar cada remoção individual).
Mantidas também declared_square (limitação de sinal simbólico comprovada) e dispatcher row_atan
enxuto (symbolic→radical→logdiff→declsq, precedência intacta).

Re-pin de goldens (passo 1): NENHUM golden existente mudou — a casa não possui pins byte-a-byte dos
formatos afetados (campanha-int pina FECHAMENTO + prova de resíduo, ambos seguem verdes). Os 5
re-pins são PINS NOVOS de caracterização (grupo campanha_fusao_row_repin em integration_campaign_test.cpp)
documentando a forma pós-fusão; cada um justificado pela prova de equivalência até constante acima:
rat017 1/(x²+x+1), rat019 1/(2x²−x+3), rat020 3x²+6x+10, rat018 x²+2x+5, inv026 x²−6x+13 — formas
via closure_antiderivative substituem as pernas removidas (argumentos algebraicamente iguais, D(diff)=0).

Corpus pós-passo-1: 295/295 fecham (zero perdas) + corpus-extra x*x-family (4 casos, zero perdas);
formas-mudadas = exatamente as 5 re-pinadas (+1 extra equivalente 1/(x*x+2*x+3)).
Suítes: root ctest 25/25 · ui/build-sym 25/25 · ui/build-adapter 131/131 · guard de strings OK.

ROM medido (perfil embed MinSizeRel+EMBEDDED_FLAGS+PROFILE, build evidence/build-rom-exec; fonte E
binário pós-link reportados separadamente — lição ROM-04):

| Grandeza | Antes (865939a) | Depois passo 1 | Δ |
|---|---:|---:|---:|
| integrate.cpp.obj seções .text* (objdump) | 72.896 B | 69.408 B | **−3.488 B** |
| código por símbolo do TU (nm -S, contagem COFF dupla da auditoria) | 146.224 B | 139.248 B | −6.976 B (=2×Δ único) |
| demo_integral_quadrature.stripped.exe (proxy pós-link app-style) | 417.294 B | 413.710 B | **−3.584 B** |
| embedded_min.stripped.exe (consumer sem integração; gc-sections) | 76.814 B | 76.814 B | 0 B |

Hipóteses [MEDIR-DEPOIS] do §14.3 CONFIRMADAS PARCIALMENTE: a fusão "5-em-1" rendeu −3,5 KB de
objeto / −3,6 KB pós-link em vez dos ≈11–13 KB hipetizados — a diferença é exatamente o terço
revertido (symbolic/radical/logdiff permanecem por perda medida) + helpers que a fusão pretendia
recuperar e que continuam vivos por compartilhamento (read_symbolic_square_den serve declared_square;
quadratic_term_shape/rational_square_root/exact_isqrt servem sqrt_quadratic; squared_mul_term serve
as pernas revertidas). Bytes de código-fonte ≠ bytes pós-link novamente confirmado no sentido
CONSERVADOR (fonte previa economia maior que o realizado).

**PASSO 2 — trinceta: REMOVIDAS row_fn_param_linear e row_log_ratio. REVERTIDA COM PERDA REAL
MEDIDA: row_sqrt_circle** — motivo: tests/calculus_pole_audit_test.cpp (alvo math_calculus da suíte
raiz) pina ∫√(1−x²)dx Closed sob AntiderivativeDomain::Real E a FTC definida ∫₀¹√(1−x²)=pi/4
(witness WL) — exatamente a fatia SQ-CIRCLE. O status "não dispara em nenhum caso do corpus" da
auditoria §3.1 é verdade PARA A SONDAS de 295 mas FALSO para a suíte da casa: mesmo padrão cego do
passo 1 (chamada direta sem domínio Real ≠ canal da suíte). Linha restaurada byte-idêntica ao HEAD.
Helpers compartilhados preservados: split_reciprocal/proportional_scale_expr seguem servindo
parciais/recíprocas/jacobiana paramétrica da fatia Fn. Composições coth (âncoras arq-coth da
campanha: ∫3coth(3x)=log(sinh 3x), ∫cosh(5x)/sinh(5x)) seguem fechando por rotas gerais com forma
BYTE-IDÊNTICA após a morte do row_log_ratio (medido).

RED medido antes da remoção: os 5 pins trinceta falhavam com as formas antigas
(evidence/exec_row/red_step2.log); equivalência até constante provada na mesma sonda versionada
(equiv_probe.cpp pares rat004/rat005/rat045/log004/rat038: D(diff)=0 + dupla confirmação).
Re-pin: novamente ZERO goldens existentes alterados; os 5 pins novos (mesmo grupo) documentam as
formas pós-trinceta (½·log(x+½) substitui ½·log(2x+1) etc., diferenças constantes absorvidas em C).

Corpus pós-passo-2: 295/295 zero perdas + extras 4/4; formas-mudadas acumuladas = exatamente as
10 re-pinadas (5 atan + 5 trinceta). Suítes: root 25/25 · ui-sym 25/25 · ui-adapter 131/131 ·
campaign standalone 331/331 · guard OK.

ROM medido (mesma receita/ build evidence/build-rom-exec):

| Grandeza | Antes (865939a) | Depois passo 1 | Depois passo 2 | Δ total |
|---|---:|---:|---:|---:|
| integrate.cpp.obj seções .text* (objdump) | 72.896 B | 69.408 B | 68.016 B | **−4.880 B** |
| código símbolos TU (nm -S, contagem dupla auditoria) | 146.224 B | 139.248 B | 136.464 B | −9.760 B (=2×Δ único) |
| demo_integral_quadrature.stripped.exe (proxy pós-link) | 417.294 B | 413.710 B | 412.686 B | **−4.608 B** |
| embedded_min.stripped.exe | 76.814 B | 76.814 B | 76.814 B | 0 B |

Símbolos removidos (diretos): passo 1 = row_atan_numeric 1.152 + row_atan_general 1.744 +
scaled_quadratic_denominator 400; passo 2 = row_fn_param_linear 880 + row_log_ratio 352.
Balanço honesto vs hipótese do §14.3 (≈13–15 KB): realizado = −4,9 KB de objeto / −4,6 KB pós-link.
As 4 pernas restantes (symbolic/radical/log_difference/sqrt_circle) RESISTIRAM à fusão sob corpus
maior que a sondas — mantidas com justificativa medida uma a uma ([REVERTIDO-MEDIDO] nos commits
119e9e2 e seguinte). Lição metodológica da execução (registrada para fusões futuras): a varredura
de corpus sozinha NÃO é critério suficiente de perda-zero — só as suítes completas (root+ui) são
sensíveis aos canais domínio-Real/FTC-definida/parsers-forms; toda remoção futura deve rodar
ctest raiz+ui ANTES do commit, regra-a-regra quando vermelho aparecer.

## 15. F2b small-vector vendorizado (folly) — fatia vector EXECUTADA e MEDIDA dez/2026 [REVERTIDO-MEDIDO]

Missão "usar o vector da folly" (diretiva do dono) executada como fatia INTERNAL do plano F2b
(docs/portabilidade_stdcpp.md §3). Nenhum tipo público foi tocado (`Node::args` intacto — shape
público não mudou). Decisão de seleção fundamentada em evidence/folly_vector_decision.md: entre as peças
lidas integralmente (FBVector.h 1.746 linhas; small_vector.h 1.585; json/dynamic.h; SmallObject.h
INEXISTENTE no HEAD b25e572), apenas `folly/container/small_vector.h` materializa storage INLINE real
para payloads pequenos (critério central do F2b). Checagem factual corrigida do briefing: FBVector.h
NO HEAD NÃO é header-only — inclui 9 headers folly/* e seus ganhos (jemalloc xallocx) morrem no alvo
Windows/embedded; foi descartado por isso.

### 15.1 O que foi portado e adaptado (permanece no tree)

`src/internal/folly_vec.hpp` — small_vector<T,N> Apache-2.0 (Meta) commit b25e572, namespace
symmath::internal, com adaptações listadas no cabeçalho: throws→reject/reject_overflow (perfil embed
trap / profile padrão lógica derivada), checkedMalloc/goodMallocSize/sizedFree→operator new/delete
sized (funil único da casa + arredondamento 64 B no lugar das classes jemalloc), makeGuard local,
machinery de policies colapsada, IsRelocatable removido, hash-spec/SanitizeLeak removidos. Probe de
equivalência vs std::vector (evidence/symvec_probe.cpp, 9 grupos: inline/spill/copy/move/insert-meio/
erase/resize/tipo-não-trivial) verde; sem sanitizers disponíveis no toolchain MinGW (registrado).
Quando NÃO instanciado, o header custa ZERO bytes — permanece como base para arbitragem futura.

### 15.2 Sítios substituídos na tentativa C (revertidos nesta mesma entrega)

canon_flatten recebeu template-overload p/ contêineres; 13 vectors locais quentes viraram
small_vector<Expression,4> (ou <size_t,4>/<PowGroup,2>): poly_canon canon_polynomial Add/Mul +
PowGroup slots/groups; integ_detail read_poly children + tally_product factors; solve_detail
read_x_term/is_zero_term/read_product_monomials/read_poly_monomials; linear_form is_zero_term_local +
decompose(Mul). Comportamento IDÊNTICO comprovado: goldens byte-a-byte (harness alloc_bench + probe
dirigido f2b_probe), stdout dos demos embed idêntico (cmp), ctest raiz 25/25 + ui 25/25 verdes NO
estado substituído.

### 15.3 Churn medido antes→depois (host proxy Release; harness evidence/alloc_bench.cpp)

| Workload | alocs ant → dep | Δ | churn_B ant → dep |
|---|---|---:|---|
| W_expand_n192 | 208.512 → 208.510 | −2 | 3.928.851 → 3.928.803 |
| W_expand_n384 | 878.009 → 878.007 | −2 | 26.449.596 → 26.449.548 |
| W_ode_lin2_familia | 10.103 → 9.793 | **−310** | 400.769 → 390.065 (**−10.704**) |
| W_integrate_racional | 3.485 → 3.413 | −72 | 144.581 → 142.349 (−2.232) |
| W_factor_grau5 | 495 → 480 | −15 | 31.511 → 31.111 |
| W_simplify_racional | 802 → 774 | −28 | 37.245 → 36.517 |
| W_roots_grau10 | 3.457.117 → 3.457.090 | −27 | 41.145.726 → 41.144.798 |
| **TOTAL harness** | **4.738.523 → 4.608.067** | **−130.456 (−2,8%)** | — |

Probe dirigido (evidence/f2b_probe.cpp): S_integrate_sqrt −20 alocs / −480 B; solve_quad/cubic e demais
não alcançam os sítios (caminhos densos cardano não passam pelos achatos tocados). Os ganhos reais
concentram-se em monomial-reading/linear-form/PowGroup — corretos, porém modestos.

### 15.4 ROM medido (embed §10.1; ANTES = worktree isolado @696a068 fase-B)

Separação fonte vs pós-link (lição ROM-04), builds evidence/build-folly/{before,after}:

| Grandeza | Antes B | Depois B | Δ B |
|---|---:|---:|---:|
| poly_canon.cpp.obj (.text+.rdata+.data) | 48.544 | 49.760 | +1.216 |
| integ_detail.cpp.obj | 58.928 | 59.984 | +1.056 |
| solve_detail.cpp.obj | 21.760 | 22.656 | +896 |
| linear_form.cpp.obj | 4.608 | 5.296 | +688 |
| folly_vec.cpp.obj (instância única, ver 15.5) | — | 8.480 | +8.480 |
| **LIB TOTAL (fontes, 83 objects)** | **1.057.792** | **1.070.128** | **+12.336** |
| symmath_api_tour.stripped.exe (pós-link) | 867.854 | 870.414 | **+2.560** |
| demo_integral_quadrature / solve_verify / quartic | — | — | +2.048 cada |
| contract_core.stripped.exe | 897.038 | 900.110 | +3.072 |
| embedded_min / ode_adaptive | 76.814 / 133.646 | iguais | 0 (paths fora do link) |

Caveat honesto: o build 'after' correu sobre a árvore principal durante edição ativa paralela (F3
intrusivo); a coluna ANTES é worktree isolado limpo.

**CONFIRMAÇÃO ISOLADA (apêndice)**: re-medição em worktree limpo `evidence/wt-folly-after` @dee5720
(estado final desta entrega = fase-B + revert) vs mesmo antes @696a068 — TODOS os dez binários
stripped e a LIB TOTAL ficam IDÊNTICOS ao baseline (Δ = 0 B em cada linha acima; api_tour 867.854 B,
stdout cmp idêntico). Confirma: (i) o regresso de 15.3–15.5 era 100% da fatia experimental C+D;
(ii) o revert é cirúrgico; (iii) o header dormente custa zero bytes no link.

### 15.5 Tentativa extern-template (padrão ROM-02) — NÃO recuperou

Aplicar `extern template class small_vector<Expression,4>` (instância única em
src/internal/folly_vec.cpp) reduziu apenas ~130–260 B por TU consumidora e ADDIONOU 8.480 B na TU
dona; o pós-link ficou IDÊNTICO ao variante sem extern-template (+2.560 api_tour). Conclusão medida:
o custo não está nos corpos dos membros (que ROM-02 já havia centralizado para vector<Expression>)
mas na própria forma SBO (union packed, guards, caminhos spill) instanciada por TU/usos distintos
(size_t/PowGroup não centralizáveis; corpo de canon_flatten templático inlined). Não valeu a pena:
revertida junto com a fatia C.

### 15.6 Veredito [REVERTIDO-MEDIDO] e arbitragem pendente do dono

Pela política declarada (§10.1: objetivo primário = redução de Flash; regressões exigem decisão
registrada do dono, mechanism known-divergences) a substituição NÃO pôde ser mantida: troca-se
+1,5…+3,0 KB de flash por −2,8% de alocações/harness num caminho onde o heap é que o flash num
alvo ROM. Estado final desta entrega: revert completo da fatia C+D-experimental; contêiner
vendorizado (15.1) permanece dormente. Opções registradas para o dono:
(a) ARQUIVAR folly_vec.hpp (fatia encerrada por dado);
(b) ADOTAR por churn se um alvo futuro priorizar RAM/heap-wear sobre flash (custo conhecido +2,5 KB);
(c) REFAZER com superfície mínima (só push_back/range-for/data, sem insert/erase/swap) para
encolher o footprint por TU — estimativa honesta: reduziria ~½ do delta, ainda positivo em flash.
Nenhuma opção foi tomada unilateralmente além do default conservador (a=arestar dados, manter código).

## 16. Refcontagem INTRUSIVA do ownership do Node (F3 std:: portabilidade) — EXECUTADA e MEDIDA dez/2026

Diretiva do dono: *"vamos fazer de forma intrusiva"* — executar a fatia F3 de
docs/portabilidade_stdcpp.md §3 substituindo `std::shared_ptr<const Node>` por refcontagem
intrusiva no ownership da AST. Commit `ec65bc5`; decisão de layout com probe próprio em
`evidence/intrusive_rc_plan.md` (F1) e progresso em `evidence/intrusive_progress.md`. Nenhuma API pública
mudou de shape (`NodePtr` continua o alias único; consumers só viram o tipo por baixo).

### 16.1 Decisão de encaixe (medida, não hipótese)

Probe `evidence/intrusive_probe_f1{,b}.cpp` sobre a representação vigente: sizeof(Node)=88 B, união
56 B@off8, args 24 B@off64, **bloco real por nó hoje = 104 B** (controle `_Sp_counted_ptr_inplace`
16 B + Node 88 B — histograma de `operator new`, determinístico). O buraco interno de 4 B após
`type` permitiria rc dentro do Node sem crescimento, mas acoplaria contagem ao tipo-VALOR copiável
(as fábricas rebuild/trig copiam Node antes de adotar). Escolhida a alternativa limpa: **sidecar
`[u32 rc + pad→alignof][Node]` na MESMA alocação** — 96 B/nó, ownership fora do valor, Node intacto.

| Grandeza | Antes | Depois | Δ medido |
|---|---:|---:|---|
| Alocação por nó (bytes pedidos) | 104 | **96** | −8 B/nó (−7,7%) |
| `sizeof(Node)` (pin [CONTRACT-NODE-BUDGET]) | 88 | **88** | intocado — SEM repin (histórico 192→96→104→88 preservado) |
| handle `NodePtr` / `sizeof(Expression)` | 16 | **8** | −8 B por handle (vetores de operands/payloads encolhem junto) |
| Contador | atômico (lock cmpxchg em copy/release) | u32 simples | contrato single-thread 902a475 documentado na classe |

### 16.2 Símbolos eliminados (nm medido, builds isolados worktree↝ libs)

| Alvo | Antes | Depois |
|---|---:|---:|
| Ocorrências `_Sp_counted*`/`make_shared<Node>`/`_M_release`(família shared) em `libsymmath.a` embed | 166 | **0** (restantes 20 grep-hits são falsos-positivos `_Guard_alloc::_M_release` de vector) |
| `_Sp_counted*` no exe embed `symmath_api_tour` | 72 | **0** |

`PatternPtr` (engine/patterns.hpp) ainda DECLARA `shared_ptr`, porém nunca é instanciado na lib —
a família sumiu inteira do binário; ficar como resíduo de superfície fica registrado na F4 do plano.

### 16.3 ROM (embed MinSizeRel+EMBEDDED_FLAGS+PROFILE, stripped; worktrees isolados @696a068 → @ec65bc5)

| Binário | Antes | Depois | Δ |
|---|---:|---:|---|
| `libsymmath.a` | 3.972.314 B | 3.932.222 B | **−40.092 B** |
| `symmath_api_tour.stripped.exe` | 867.854 B | 860.686 B | **−7.168 B (−7,0 KiB)** |
| `embedded_min.stripped.exe` | 76.814 B | 76.302 B | −512 B (saída BYTE-IDÊNTICA conferida) |

Lição honesta: o ganho pós-link é menor que o pré-link porque grande parte das instanciações
`_Sp_counted` já eram weak-aliases compartilhadas/mergem com código de vector; o valor real está
na eliminação da FAMÍLIA (nm=0) e nos bytes/vivo abaixo, não numa queda proporcional do .text.

### 16.4 RAM/churn/CPU (host -O2, `evidence/alloc_bench.cpp` + micro-bench `evidence/intrusive_bench.cpp`; medianas)

| Workload | pico_B antes→depois | churn_B antes→depois | tempo_ms antes→depois |
|---|---|---|---|
| W_expand_n192 | 144.492 → 127.052 (−12,1%) | 3.928.851 → 3.869.978 (−1,5%) | 109,2 → 75,5 |
| W_expand_n384 | 308.484 → 277.550 (−10,0%) | 26.449.596 → 26.331.844 (−0,4%) | 1.206,3 → 756,4 (−37%) |
| W_ode_lin2_familia | 16.351 → 14.015 (−14,3%) | 400.769 → 305.937 (−23,7%) | 1,1 → 0,8 |
| W_integrate_racional | 9.910 → 8.910 (−10,1%) | 144.581 → 122.997 (−14,9%) | 0,4 → 0,3 |
| W_roots_grau10 | 8.118 → 7.686 (−5,3%) | 41.145.726 → 41.112.934 (−0,08%) | 2.760,9 → 2.346,3 (−15%) |

Alocações IDÊNTICAS workload a workload (uma por nó nos dois regimes — a troca é de FORMA, não de
quantidade). Micro-bench de ownership (3 repetições, host-vs-host): cópia+destruição de Expression
estrutural 846→532 ns (**−37%** — átomos lock cmpxchg saíram do hot path); DAG×300 destruições
neutro (±ruído, dominado por expand); ninho-120×300 −4%; pico vivo do harness 29.156→25.308 B (−13%).

### 16.5 Equivalência (critério de aceitação)

ctest raiz 25/25 + ui/build-adapter 131/131 verdes; goldens byte-a-byte idênticos EM TODO output
algébrico/formatado — as ÚNICAS linhas que mudaram são o custo DECLARADO `estimate_footprint`
(modelo atualizado: controle 16 B → sidecar 8 B/nó; ex. api_tour footprint 522→482 B, quartic
matrizes ~−9%), exatamente o comportamento previsto pelo comentário-de-representação de
src/core/complexity.cpp. Pins RED-first `[INTRUSIVE-RC]` medidos falhando antes (2 falhas, rc=1)
e verdes depois; alloc_stress ganhou saldo-de-heap-VIVO por rodada (DAG compartilhado ×200 e
ninho-120 sem drift = sem vazamento nem rc que nunca chega a zero). Guard check_internal_strings verde.

### 16.6 Arbitragem do dono sobre vectors (dez/2026): TODOS ou NENHUM

Registrado para impedir migração parcial como estado final: **\"se for trocar os vectors, que sejam
todos ou nenhum\"**. Efeitos imediatos sobre as opções da §15:
- (b) reativar só a fatia interna revertida ⇒ VEDADO como estado final (seria migração parcial).
- Caminho \"TODOS\" realista = superfície completa (Node::args público + payloads + temporários
  quentes, ~1416 ocorrências-fonte mapeadas na §1.1 de portabilidade_stdcpp), e só faz sentido
  com a variante de SUPERFÍCIE MÍNIMA (opção c) — o extern-template (§15.5) já provou não resolver
  a dispersão de instanciações por TU. `[MEDIR-DEPOIS]` antes de qualquer execução.
- Caminho \"NENHUM\" = std::vector permanece como representação canônica; folly_vec.hpp continua
  dormente (custo zero medido na §15).

### 16.7 Execução da arbitragem (dez/2026): NENHUM — `src/internal/folly_vec.hpp` REMOVIDO

Decisão do dono: "remove folly_vec.hpp e deixa o vector padrão". O header dormente (custo zero
medido na §15) saiu da árvore; nenhum TU o incluía (grep verificado antes da remoção). A fatia
vector do plano F2 fica fechada como **NENHUM**: `std::vector` permanece a representação canônica
em toda a superfície; a reativação futura exige o caminho "TODOS" (§16.6) com sonda de superfície
mínima primeiro. históricos da §15 (tabelas, lições ROM-04, extern-template §15.5) permanecem
como registro de medição.

## 17. std::map/set → contêiner da casa (vector ordenado de pairs) — EXECUTADO e MANTIDO dez/2026

**ARBITRAGEM DO DONO (dez/2026): MANTER a remoção do map.** Decisão registrada sobre o trade-off
medido (§17.1): tour.stripped +1.024 B pós-link e roots +7% churn/+15,6% tempo ACEITOS como preço
da eliminação integral da máquina _Rb_tree do link (archive 200→0, exe embed 102→0) — ganho de
portabilidade prevalece sobre os +1 KB na política flash-prime desta rodada. As otimizações
candidatas listadas em §17 permanecem como hipótese [MEDIR-DEPOIS] para afiar roots sem reabrir
a decisão estrutural.

Arbitragem do dono: *"substitua o map por um vector de pair e uma api de busca e inserção"*.
Executada sobre o contêiner já existente da casa (`src/internal/canon_flat_map.hpp`, usado pela camada
canônica desde [ROM-09]), generalizado com parâmetro de comparador (`flat_ordered_map<K,V,Cmp>`;
default = operador< da chave ⇒ ordem de iteração IDÊNTICA à árvore substituída, goldens byte-a-byte).
Commit `9c66ba5`. Sítios migrados (todos internos de TU — nenhuma assinatura pública tocada):
ode_special (LaurentMap + buckets AtomKey/AiryBucket com functor próprio), ode_exact (ExponentMap
FactorKeyOrder + accumulated FactorKey), roots (CoeffMap/GaussCoeffMap/cauchy_bound), LP
(MonomialVectors), integ_closure (Coord), calc_detail (groups vector<MonoKey>→CanonPoly),
expand_factor_detail (atoms AtomId→long long). Os três `std::set<Rational>` (cardano/solve/eigen —
a MESMA máquina _Rb_tree) migraram junto como `RationalTriedSet = flat_ordered_map<Rational,Rational>`
(pares {chave,chave}); includes `<map>`/`<set>` órfãos removidos (trig_identities/trigonometric/
simplify_detail não usavam mais). std::map/set ficam VEDADOS em src/ como forma de dados.

### 17.1 Tabela ANTES→DEPOIS (builds isolados; baseline @ec65bc5 pós-F3-intrusivo)

| Métrica | Antes | Depois | Δ honesto |
|---|---:|---:|---|
| `_Rb_tree*` em libsymmath.a (embed) | 200 occ | **0** | família eliminada do archive |
| `_Rb_tree*` no exe embed api_tour | 102 occ | **0** | confirmado por nm |
| symmath_api_tour.stripped | 860.686 B | 861.710 B | **+1.024 B (REGRESSÃO de flash)** |
| embedded_min.stripped | 76.302 B | 76.302 B | Δ=0 (saída byte-idêntica) |
| churn W_roots_grau10 | 41,1 MB | 44,2 MB | **+7,4%** (memmove em coleções grandes) |
| tempo W_roots_grau10 | 2.346 ms | 2.713 ms | **+15,6%** |
| demais workloads (expand/ODE/integrate/factor/simplify) | — | — | neutros (±1,5%, ruído) |
| pico RAM roots | 7.686 B | 7.558 B | −1,7% (nós de heap de árvore saíram) |

Equivalência: ctest raiz 25/25 + ui 131/131 + alloc_stress 624/0 verdes; goldens idênticos; guard verde.

### 17.2 Leitura ROM-04 honesta (mesma lição da §15)

O ganho é de PORTABILIDADE e SIMBOLOS (zero `_Rb_tree` no link — meta declarada da F1b), não de
tamanho: a máquina compartilhada da árvore sai (~102 symbols), mas cada sítio instantia busca/inserção
inline própria (archive +20 KB pré-link, gc-sections recupera até +1 KB pós-link no classe-tour).
Sob a política flash-prime isto é REGRESSÃO pequena medida; o precedente §15 ([REVERTIDO-MEDIDO])
permanece disponível ao dono como saída. Otimizações candidatas se ele quiser manter E encolher:
(1) centralizar instanciações via extern-template num TU único (§15.5 mediu NÃO recuperação para o
caso folly — repetir aqui seria hipótese nova); (2) reserve/capacidade nos tried-sets quentes.

## 18. [DIFF-OP] diferenciação como operação de primeira classe — custo ROM da fatia lib dez/2026

SEÇÃO APPEND-only (diretriz do dono: 'differentiate deveria ser uma OPERAÇÃO'). Método idêntico ao
§10.1/§14.1: perfil embed (MinSizeRel + EMBEDDED_FLAGS + EMBEDDED_PROFILE) em builds ISOLADOS
(`evidence/build-diffop-rom-base` @ HEAD 0677aca vs `evidence/build-diffop-rom-post` pós-F1), bytes por TU via
`size` no objeto do link. É CUSTO de feature (não reclamável): a máquina nova é o tratamento
estrutural de átomos Derivative (soma-de-ordens atravessando níveis), a hypothesis FunctionOf e o
canal aditivo differentiate_with_reason.

| TU (.text obj, embed §10.1) | ANTES | DEPOIS | Δ |
|---|---:|---:|---:|
| src/core/assumptions.cpp.obj     | 11.600 B | 12.032 B | +432 B |
| src/calculus/diff_detail.cpp.obj | 7.264 B  | 9.168 B  | +1.904 B |
| src/calculus/differentiate.cpp.obj | 5.200 B | 6.112 B | +912 B |
| **TOTAL da fatia** | **24.064 B** | **27.312 B** | **+3.248 B (~3,2 KiB)** |

Movimento ACIMA do threshold da casa (≥0,5 KiB, precedente §9.3 item 5 / ROM-04) ⇒ registrado aqui.
Defaults sem hypothesis permanecem byte-idênticos (pin tests/calculus_diff_operation_test.cpp);
ctest raiz 26/26 + ui 205/205 verdes; guard tools/check_internal_strings.sh verde. Nada foi REMOVIDO
da ROM: não há saída [REVERTIDO-MEDIDO] Candidata — a operação é o entregável pedido pelo dono.

## §19 — SPRINT-1 vector_ops (multivariado N1/N2/N10) — dez/2026

Medição pós-link conforme §14, builds MinSizeRel embed isolados (base c5d7225 pré-sprint-1 vs
HEAD pós-merge 43c13e7+):

| Métrica | base | post | Δ |
|---|---|---|---|
| libsymmath.a (archive) | 4.084.830 B | 4.121.808 B | **+36.978 B** |
| obj `src/calculus/vector_ops.cpp.obj` | — | 33.978 B | +33.978 B |
| `symmath_api_tour.stripped.exe` (embed) | 871.438 B | 871.438 B | **0 B** — gc-sections remove o operador de consumidores que NÃO o usam: feature é grátis para quem não chama |
| probe consumidor -Os+gc SEÇÃO (§a seções) sem deps forçadas | 1.119.086 B | 1.786.885 B | +667.823 B |
| probe consumidor com differentiate+expand já linkados | 1.338.754 B | 1.786.885 B | **+448.131 B** |

Leitura honesta: a costura puxa a pilha de derivação/matricial que qualquer app CAS real JÁ linca
(solve/expand/differentiate); o delta marginal medido acima é o pior caso de um consumidor mínimo
que usa as 8 portas. Para alvos ESP32 que exponham multivariado, recomendar perfil próprio antes do
gate de aceitação (R-wave). Nada excedeu goldens; nenhum byte removido de código existente.

## §20 — SPRINT-2 lib: E6 ranges-lista + n_integrate multidimensional — dez/2026

Medição [MEDIR-DEPOIS] conforme lição ROM-04 (slice total > 0,5 KiB ⇒ registrado). Nível OBJETO
(-Os -ffunction-sections, TU a TU, base HEAD cfff4da vs pós-slice; sonda em evidence/s2lib_rom_base/):

| TU | .text antes | .text depois | Δ |
|---|---|---|---|
| `src/numeric/integrate.cpp` | 11.932 B | 20.560 B | **+8.628 B** (motor aninhado N-dim) |
| `src/numeric/num_detail.cpp` | 12.420 B | 12.484 B | +64 B (amostragem com bindings parciais) |
| `src/calculus/integrate.cpp` | 108.180 B | 108.324 B | +144 B (recusa duplicate_range_variable + literal) |
| **Total objeto** | — | — | **≈ +8,8 KiB** |

Nível HOST (.text -O3, mesma base): num/integrate +14.800 B; num_detail +348 B;
calculus/integrate +480 B ⇒ ≈ +15,6 KiB. Post-link de consumidor mínimo (probe isolado
gc-sections, metodologia §14/§19) FICA PARA O GATE DO DONO (R-wave): o caminho é aditivo por
chamada — consumidores que NÃO usam n_integrate com ranges≥2 nem integrate_iterated mantêm
behavior idêntico e gc-sections tem precedente de remover código não-consumido (§19: tour Δ0B).
Nenhum byte removido de código existente; defaults/goldens preservados byte-a-byte.

### 20.1 GATE PÓS-LINK gc-sections da fatia SPRINT-2 lib — EXECUTADO dez/2026 (sub-seção ADITIVA do §20)

Fecha o "[MEDIR-DEPOIS … fica para o gate do dono]" registrado acima. Setup reproduzível: builds
ISOLADOS do perfil embed (§10.1: MinSizeRel + EMBEDDED_FLAGS + EMBEDDED_PROFILE, `-Oz`, gc-sections)
em `evidence/rom_base_src`→`evidence/rom_base_build` @ **cfff4da** (pré-fatia) e árvore viva→`evidence/rom_post_build`
@ **da2a491** (pós-fatia); sondas de consumidor mínimo em `evidence/s2lib_postlink/*.cpp` compiladas com as
flags VERBATIM do alvo `symmath_api_tour` (extraídas de `ninja -t commands`) e linkadas com
`-Wl,--gc-sections -Wl,-Map` (cross-check por map-file, metodologia §14.1). Script único:
`evidence/s2lib_postlink/measure.sh`. ATRIBUIÇÃO LIMPA: entre cfff4da..da2a491 os ÚNICOS commits que
tocaram os três TUs da fatia são os próprios commits da fatia (`git log --oneline cfff4da..HEAD --
src/numeric/integrate.cpp src/numeric/num_detail.cpp src/calculus/integrate.cpp` ⇒ f59f2a6 + fdace6f),
logo todo delta daqueles arquivos é da fatia; deltas de artefato INTEIRO incluem commits
intervencionados e estão marcados como tal.

| Artefato (stripped = o número de flash) | base cfff4da | post da2a491 | Δ |
|---|---:|---:|---:|
| `libsymmath.a` (árvore inteira) | 4.121.808 B | 4.203.752 B | **+81.944 B** *(inclui commits intervencionados)* |
| `symmath_api_tour.stripped.exe` | 871.438 B | 877.070 B | **+5.632 B** *(inclui intervencionados)* |
| sonda `probe_sym` (só simbólico: intg/intg_definite) | 395.278 B | 412.174 B | +16.896 B |
| sonda `probe_1d` (+ n_integrate UMA faixa) | 414.734 B | 439.310 B | +24.576 B |
| sonda `probe_nd` (+ integrate_iterated ranges≥2 e n_integrate multidim) | 417.806 B | 442.382 B | +24.576 B |

Nível OBJETO no perfil embed (.text; a mesma grandeza que a tabela acima registrou sob `-Os`, onde a
fatia somou +8,8 KiB):

| TU da fatia | base | post | Δ |
|---|---:|---:|---:|
| `src/numeric/integrate.cpp.obj` | 8.832 B | 15.792 B | **+6.960 B** |
| `src/numeric/num_detail.cpp.obj` | 8.672 B | 8.736 B | +64 B |
| `src/calculus/integrate.cpp.obj` | 68.304 B | 68.480 B | +176 B |
| **Total da fatia** | — | — | **≈ +7,0 KiB** |

PÓS-LINK RETIDO (evidência primária = símbolos, via `nm -S` no exe não-stripado; soma dos símbolos do
motor aninhado/preparação de faixas):

| Consumidor | bytes da fatia retidos pós-gc-sections |
|---|---:|
| simbólico puro (`probe_sym`) — não linca integração numérica | **0 B** (base e post) |
| chama `n_integrate` com UMA faixa (`probe_1d`) | **6.560 B** |
| chama `integrate_iterated` ranges≥2 + `n_integrate` multidim (`probe_nd`) | **6.560 B** |

Leitura honesta (três achados, nenhum favorável ao slice):

1. **O precedente §19 se confirma onde vale:** um app que só usa a superfície simbólica não paga UM
   byte pelo motor N-dim/E6 — gc-sections não o deixa entrar no link (0 B medido nas duas árvores).
2. **Onde gc-sections NÃO ajuda:** o dispatch multidimensional vive DENTRO da função pública
   `n_integrate`, então qualquer consumidor que linke integração numérica — mesmo usando só a faixa
   única — retém os ~6,5 KiB do motor. Saída disponível ao dono (é mudança de API, fora deste lote):
   porta separada para `ranges.size() >= 2` devolveria esses bytes por gc-sections a quem integra 1D.
3. **Margem marginal medida entre sondas na MESMA lib:** `probe_nd − probe_1d = +3.072 B` stripped, dos
   quais **0 B** atribuíveis a símbolos novos da biblioteca (`comm` das listas `nm` é vazio) — o resíduo
   é instanciação do próprio consumidor (lambda/`std::function`/`.rdata`), não a fatia.

Sanidade do mecanismo no mesmo link: remover `--gc-sections` pesa +251,9…+254,5 KB por sonda
(ex.: `probe_1d` 439.310 → 693.774 B stripped) — o coletor funciona; ele apenas não distingue dentro
de uma função pública. Ressalva METODOLÓGICA registrada: `ar t libsymmath.a` contém DOIS membros com o
nome `integrate.cpp.obj` (colisão de basename do `ar qc`), portanto a atribuição por objeto via
map-file é ambígua para esse nome — daí a evidência primária ter sido por símbolo (`nm`).

Veredito do gate: EXECUTADO e registrado. Nenhum byte removido de código existente; defaults/goldens
preservados byte-a-byte; caminho 1D do `n_integrate` inalterado (medido também funcionalmente: as duas
sondas rodam rc=0 sobre a lib post). Ctest raiz 29/29 verde nesta árvore.

## §21 — ONDA-1/LIB item2: rational_reduce/report (redução racional canônica compacta) — dez/2026

Medição [MEDIR-DEPOIS] conforme protocolo do §20 (NÍVEL OBJETO, -Os -ffunction-sections, TU a TU;
árvore-base extraída com `git archive 26ae0f2` p/ evidence/rom_c2/base; toolchain MinGW-w64 GCC 16.2.0
em host x86_64 Windows; flags idênticos nos dois lados: `-std=c++23 -Os -ffunction-sections
-fdata-sections -fno-exceptions -fno-rtti -DSYMMATH_NO_EXCEPTIONS -DNDEBUG`). Base = 26ae0f2
(pré-item2); pós = da2a491 (HEAD onda1-lib-fecho). Atribuição limpa: entre base e HEAD apenas
`src/internal/poly_canon.cpp` mudou entre os inputs deste TU (commit 889958e — OUTRO objeto);
rational.hpp acrescenta só declarações/comentários e failure_matrix.hpp só texto de produtor.

| TU | .text antes | .text depois | Δ |
|---|---|---|---|
| `src/algebra/rational.cpp.obj` | 14.092 B | 21.360 B | **+7.268 B (~7,1 KiB)** |

**DESTAQUE OBRIGATÓRIO DO PLANO DA ONDA: o embed EXCEDE o threshold da casa de 0,5 KiB**
(≈14x o teto; precedente §9.3 item 5 / ROM-04). É CUSTO DE FEATURE da redução canônica:
distribuição produto-sobre-soma com cotas duras, combinação sobre MMC das bases estruturais em
aritmética CanonPoly e o portão de certificado `canon_rat_functions_equal` (recusa rebuild_failed
como único desfecho quando a prova não fecha). Nada foi REMOVIDO de código existente; faces
legadas preservadas byte-a-byte (pins da suíte tests/algebra_rational_reduce_test.cpp fixam os
tamanhos crus 487/477/477/527 B da hessiana Ex6.7 INTACTOS). Leituras honestas no estilo §19/§20:
(a) o custo é POR OBJETO — consumidores que NÃO chamam rational_reduce mantêm comportamento e, sob
gc-sections (§19: tour Δ0 B), tendem a não carregar o código; (b) o ganho medido é presentation-layer:
componentes 477–527 B → 135–167 B (< SYM_UI_MAX_TEXT=256 da borda), enabling do pin Ex6.7 na UI sem
tocar hessian() nem subir o corte. ctest raiz 30/30 verde pós-suíte (baseline 29/29 pré-mudança).

## 22. WSL/ELF: LTO + mold e portabilidade do perfil embed — dez/2026

Diretiva do dono: otimizar o tamanho do código gerado; hipótese: funções intermediárias se
especializando cedo demais; prioridade tamanho do executável > RAM > CPU. O WSL (Ubuntu,
GCC 15.2.0, CMake 4.3.3, GNU Make; sem sudo, sem ninja/clang/mold pré-instalados — mold 3.0.0
baixado como binário standalone + symlink `ld.mold`) destrava o que o MinGW/COFF bloqueava:
o guard do `SYMMATH_LTO` já era `NOT MINGW` (INT-SZ-2: ICE no lto1 do GCC 16.2 r3) e o lld
não faz `--gc-sections` em COFF (§9.3 item 1). Em ELF, os dois funcionam.

### 22.1 Portabilidade: o perfil embed nem compilia no GCC 15 (fix prévio a qualquer medição)

`cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_EMBEDDED_FLAGS=ON
-DSYMMATH_EMBEDDED_PROFILE=ON` falhava com apenas 2 erros, ambos mascarados pelo MinGW:

| Erro | Correção | Comportamento |
|---|---|---|
| `LLONG_MAX` não declarado em `src/internal/special_values.cpp:124` | `#include <climits>` | nenhuma |
| `catch (...)` sob `-fno-exceptions` em `src/algebra/groebner.cpp` (3 sítios) e `src/inequalities/inequality_solve.cpp` (2) | `#ifndef SYMMATH_NO_EXCEPTIONS` preserva o try/catch (rede de diagnóstico host); `#else` chama direto — em embed o callee faz trap, canal documentado | nenhuma no host (exceções ON); embed passa a compilar |

`tests/alloc_stress_test.cpp:47` também usa try/catch: o alvo é diagnóstico host
(`host-dev` preset já define `SYMMATH_ALLOW_EXCEPTIONS=ON`), logo o `add_executable`/`add_test`
foi gateado por `SYMMATH_ALLOW_EXCEPTIONS`. Antes disso o build embed quebrava neste alvo em
qualquer toolchain.

### 22.2 LTO + mold (medido; stripped = número de flash; mesmo código-fonte nos dois lados)

Baseline embed WSL (sem LTO/mold) → preset `wsl-embed` (LTO + mold, `-flto` no link de TODOS
os executáveis — o bloco original só cobria uma lista curta + famílias; demos linkavam
fat-objects e ainda assim encolhiam, mas o link pleno é o caminho registrado):

| Executável | embed | wsl-embed (LTO+mold) | Δ |
|---|---:|---:|---:|
| embedded_min | 47,360 | 35,296 | **−25.5%** |
| demo_ode_adaptive | 80,128 | 66,240 | −17.4% |
| symmath_math_ode_advanced | 96,544 | 84,576 | −12.4% |
| symmath_math_linalg | 149,792 | 123,648 | −17.5% |
| wolfram_recipes | 174,376 | 147,264 | −15.5% |
| demo_limit_two_routes | 215,296 | 181,216 | −15.8% |
| physics_throw | 293,120 | 250,336 | −14.6% |
| demo_solve_verify | 297,216 | 252,896 | −14.9% |
| quartic_oscillator | 325,928 | 280,160 | −14.0% |
| demo_integral_quadrature | 416,000 | 370,432 | −11.0% |
| symmath_math_ode_families | 592,160 | 525,760 | −11.2% |
| symmath_api_tour | 887,080 | 784,320 | −11.6% |
| symmath_contract_core | 944,456 | 846,016 | −10.4% |
| symmath_math_calculus | 1,149,280 | 1,045,408 | −9.0% |

Isolamento (5 alvos, mesmo fonte): GNU ld + LTO → api_tour 788,736 / demo_integral 379,136 /
demo_solve_verify 264,448 / embedded_min 39,168 / math_calculus 1,055,072; mold + LTO →
784,320 / 372,064 / 254,624 / 35,296 / 1,045,408 (extra −0.6…−9.9%). `--icf=all` com mold é
**no-op medido** (tamanhos idênticos com/sem) — nenhuma função idêntica sobrevive ao LTO;
flag omitida da receita. O LTO é a confirmação empírica da hipótese do dono: a
especialização prematura existe, mas mora em fronteiras de TU — o IPA de link dobra helpers
de chamada única, propaga constantes e remove cópias que gc-sections sozinho não alcança.

Suítes: WSL `wsl-embed` **36/36** (alloc_stress fora por gate, não por falha); WSL embed sem
LTO também 36/36 (`-E alloc_stress`); Windows host-dev (exceções ON) `math_linalg`,
`alloc_stress`, `api_tour` verdes.

Build: nova opção `SYMMATH_MOLD_LINKER` (find `ld.mold`; sem ele, aviso + GNU ld) aplicada
`PUBLIC` via `symmath` (cobre alvos tardios); bloco de LTO de fechamento no fim do
`CMakeLists.txt` para os alvos declarados após o bloco principal; preset `wsl-embed`
(`Unix Makefiles`, MinSizeRel, EMBEDDED_FLAGS+PROFILE, LTO ON, MOLD ON).

### 22.3 Fonte: censo de duplicatas no estado atual + uma desespecialização segura

Censo de símbolos ≥128 B definidos em >1 TU (objetos embed WSL): a massa é instanciação
COMDAT de `std::vector` (dedup no link, já centralizada por extern-template ROM-02). Duplicatas
genuínas de namespace anônimo: `read_geometric` (series × sum_product, ~2.2 KB) e `fold_product`
(vector_geometry × matrix, ~2.4 KB) — inspeção mostrou que NÃO são cópias: os dois
`read_geometric` têm structs e leitura de expoente diferentes; o `fold_product` da geometria é
superconjunto intencional do de matrix (POW-COMBINE de potencias de mesma base; substituí-lo
regressaria dot/norm de vetores normalizados). Unificar seria redesign, não dedup.

Adotado (único ganho de fonte desta rodada): `src/linalg/vector_geometry.cpp` — `base_positive`
era um `std::function` recursivo; virou função comum recursiva. Objeto `vector_geometry.cpp.o`
35,312 → 33,760 B (−1,552 B); `symmath_math_linalg.stripped` LTO+mold 123,776 → 123,648 B
(−128 B pós-link; o LTO já dobrava parte do custo). Semântica idêntica.

Recusado com dado: `n_integrate_ndim` é retido até por consumidor 1D-only (sonda
`n1d.cpp`: 63,744 B embed → 49,592 B LTO+mold, símbolo presente nos dois links) porque
`n_integrate` o referencia. Fundir 1D no motor aninhado exigiria portar a semântica de
edge-scan/ladder (impróprios/singularidades) — risco de comportamento, não especialização.
Separar a porta pública para `ranges.size() >= 2` devolveria os bytes por gc-sections a quem
integra só 1D (precedente §20.1, item 2) — é decisão de API do dono, não executada aqui.

### 22.4 RAM (segunda prioridade): layout medido, nenhum ganho seguro

Sonda de layout (WSL, lib embed): `sizeof(Expression)=8`, `NodePtr=8`, `Node=88`
(`type` 8 B + união 56 B @8 + `std::vector<NodePtr> args` 24 B @64), `Rational=48`,
`Integer=24`, `NumericValue=56`; alocação por nó = 96 B (sidecar de rc 8 B + Node 88 B,
§16.1). Não há padding desperdiçado no Node. Restam 31 sítios `.args()` (cópia de vetor) na
fonte — os quentes já foram migrados para `ast_arg_count`/`ast_arg_at` (rodadas perf(args)).
Reduzir o `args` de folhas exigiria small-buffer/valor-pequeno-em-handle (folly_vec: decisão
do dono NENHUM, §16.7; ROM-12/13 recusados em §11.4) — não reaberto nesta rodada.
