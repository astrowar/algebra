# SymMath ROM reduction implementation brief

Repository [astrowar/algebra](https://github.com/astrowar/algebra) · branch studied `v2` · [reference commit f045ad6](https://github.com/astrowar/algebra/tree/f045ad60d53c34ed2952dac9dcf8dfcaebd84111)

## Assignment for the implementing agent

Implement source-level changes that minimize the final linked Flash footprint of a symbolic mathematics application on a device with approximately 1 MiB of program memory. Higher CPU time and working RAM are acceptable. The device budget also has to accommodate the application and platform runtime. The actual MCU, available application partition and firmware entry points must be recorded when known.

**Hard constraint — no ROM-to-RAM decompression.** Exclude compressed native code, compressed bytecode, overlays, runtime unpacking, executable RAM loaders and self-extracting images. Keep native code and any rule programs directly readable in Flash. An interpreter may fetch uncompressed instructions directly from read-only storage. Its operand stack, temporary expressions and other working data may live in RAM.

Start with the measured source changes in Phase 1. Implement and test them in small, independently measurable commits. Continue with the structural experiments in order of linked size opportunity. Keep a working baseline available for differential testing. Deliver code, tests and a size ledger. Do not stop at a design proposal.

### Invariants

- Preserve mathematical coverage, arbitrary precision, exact versus approximate semantics, branch and domain conditions, generated identifiers, deterministic output, named refusals and resource limits. Never claim a stronger result than the existing proof permits.
- Preserve the public API and existing consumers. Add narrower entry points where useful. Keep incompatible representation changes on an experimental branch or behind a private adapter. Read the current repository guidelines, including `agents.txt`, before editing public headers. Respect the additive-only rule. If an experiment needs a policy exception, isolate it, record the decision needed and continue independent work.
- Do not remove features, weaken tests, update goldens to hide differences, change compiler flags to claim source-level gains, or move storage to an external device. Do not add a global mutable registry.
- Treat extra RAM and CPU as tradeoffs to measure. Respect actual stack, heap, watchdog and execution limits. A timeout or an out-of-memory failure can change observable behavior.
- Treat all paths below as references to the studied revision. Recheck symbols, current implementations, tests and existing changes on the working branch. The earlier documentation PR was prepared locally. This brief is self-contained.

## 1. Evidence and measurement contract

The earlier [size ledger](https://github.com/astrowar/algebra/blob/f045ad60d53c34ed2952dac9dcf8dfcaebd84111/docs/size_ledger.md) attributed 199.84 KiB to calculus, 100.86 KiB to solver and 78.88 KiB to internal code in its MinGW calculus + solve baseline. The largest individual contributors included `integ_detail.cpp`, `integrate.cpp`, `solve.cpp`, `trig_identities.cpp` and `poly_canon.cpp`. These figures guide investigation. They use a different toolchain and consumer from the experiments below.

### Historical cumulative measurements in bytes

Linux x86-64, GCC 14.2, C++17, GNU Berkeley-format `size`, **text + data** for each linked executable. BSS is excluded. Dynamically linked library bodies are absent. The values are host proxies. Never use them as an ESP32 firmware forecast. The tour includes substantial application code.

| Variant | API tour | Calculus + solve | Integral demo | Solver demo | Limit demo | Minimal |
|---|---:|---:|---:|---:|---:|---:|
| A | 806835 | 452914 | 350633 | 257503 | 179521 | 27476 |
| B | 767655 | 430588 | 332527 | 246853 | 172115 | 26560 |
| C | 764241 | 429252 | 330988 | 246352 | 171219 | 26603 |
| D | 752205 | 421163 | 326608 | 241778 | 170307 | 26813 |
| E | 751369 | 420421 | 326100 | 241082 | 169659 | 26629 |
| F | 751189 | 420209 | 325888 | 241082 | 169659 | 26629 |
| G | 733207 | 406933 | 314938 | 227811 | 159911 | 26629 |
| H | — | 394139 | — | 194953 | — | — |

| Step | Change relative to preceding row | Interpretation |
|---|---|---|
| A | Unmodified reference | Rebuild for the actual working revision |
| B | Out-of-line special members for Expression, Integer and Rational | Largest initial gain across both main consumers |
| C | Additional out-of-line predicates, comparisons and constructors | Small gain overall, slight regression in minimal consumer |
| D | Explicit vector instantiations | Check individual specializations and portability |
| E | Shared n-ary AST builder | Small incremental gain |
| F | Table-driven integration dispatch for Mul and Pow | Only 212 bytes saved in the combined probe |
| G | Stable insertion sort at 14 source sites | 13,276 bytes saved in the combined probe |
| H | New scalar solver entry point used for the two scalar calls | 12,794 more bytes saved in the combined probe and 32,858 in the solver demo |

The combined probe fell from 452,914 B to 394,139 B, about **13.0%**. The scalar solver demo fell from 257,503 B to 194,953 B, about **24.3%**. H requires a different call site. The original general solver remains available. The combined probe still calls `linear_solve` separately. Dashes indicate untested combinations.

Five examples and the combined probe exited successfully with identical stdout for F and G. The two H consumers matched the previous output. These are smoke checks. Full regression testing, independent mathematical verification, timing, RAM use and measurements on the actual target are pending. The host variants are experiments, not production-ready patches. Do not add savings from unrelated applications.

### Establish a reproducible baseline

1. Record the commit, compiler version, architecture, linker, flags, static/dynamic runtime linkage and application entry points. Read the build manifest and current test conventions. Use isolated build directories for each variant. Keep the application and configuration fixed except for explicitly reported entry-point comparisons.
2. Build a host reference and an embedded-profile reference. Use the same commands after each source change. Adapt the generator to the platform.

```bash
cmake -S . -B build-rom-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-rom-host --parallel 6
ctest --test-dir build-rom-host --output-on-failure

cmake -S . -B build-rom-embed -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_EMBEDDED_PROFILE=ON
cmake --build build-rom-embed --parallel 6
ctest --test-dir build-rom-embed --output-on-failure
```

3. Reproduce any baseline failures before editing. The historical ledger reports an embedded `contract_core` formatting failure under `SYMMATH_NO_LIBC_FLOAT`. Compare the exact failed cases on the current revision. Report any outstanding failures explicitly.
4. For host comparisons use `size <ELF>`, `size -A <ELF>`, `nm -S --size-sort -C <ELF>` and the linker map. For the device, compare the actual application image and Flash load regions, including constants, initialization images for RAM, alignment and runtime dependencies. Avoid counting a section twice. Never use archive size or unstripped ELF file length as the primary result.
5. Compare the real firmware if available, the API tour, combined probe, individual demos and `embedded_min`. Capture exit status, stdout, result metadata and peak resources. If no MCU toolchain is present, complete host work and label all results accordingly.

## 2. Phase 1 — repeat the measured experiments

### ROM-01. Centralize value-type operations

Files under `include/symmath/core/` and `src/core/` with stems `expression`, `integer` and `rational_value`.

- Explicitly declare copy/move constructors, copy/move assignments and destructors. Define them once out-of-line with `= default`. Preserve the complete set so declaring a destructor does not silently disable moves.
- Expression contains a shared pointer. Integer owns a limb vector. Rational contains two Integers. Preserve the actual exception specifications. A copying allocation in Integer or Rational may fail. Do not mark those copies unconditionally noexcept.
- Measure B first. For C separately test moving the Expression NodePtr constructor and Rational default constructor, predicates, sign, equality and exact cross-product ordering out-of-line. C replaces inline public definitions and needs review under the header policy. A private helper for repeated internal predicates is an alternative.
- Compare type traits, initialization, exported symbols, static/shared clients, moved-from use, self-assignment and destruction of deep or shared DAGs. Rebuild dependent translation units.

### ROM-02. Reduce repeated vector code

Evaluate `extern template` declarations with one matching explicit instantiation definition for vectors of Expression, NodePtr, Integer and Rational. Add them separately and verify the linked effect on small and large consumers. Respect the one-definition rule and verify symbol visibility.

The historical D experiment also instantiated `std::vector<std::uint32_t>`. Omit this specialization in portable production code. It lacks a program-defined template argument. Check the rules for the target C++ standard and library before adopting any explicit standard-library instantiation. Prefer private out-of-line wrappers for limb operations. Do not expect exact reproduction of D after this change.

### ROM-03. Share AST construction

In `src/core/expression.cpp` factor add, multiply and function construction through a private helper accepting node type, function kind, operand pointer, operand count and diagnostic context. Pass vector data, initializer-list storage or the address of one argument. Consume the range synchronously. Never retain the pointer.

Reuse `new_node`, `push_operand` and `adopt`. Preserve null-operand rejection, depth limits, diagnostics, identity, argument ordering and zero-argument behavior. Avoid temporary vectors in unary wrappers. Compare exact AST shapes and invalid-input behavior.

### ROM-04. Compact integration dispatch

Inspect `integrate_node` in `src/calculus/integrate.cpp`. Encode Mul and Pow rule order as separate read-only arrays of byte-sized IDs. Use a shared dispatcher. Preserve the first successful match, all fallbacks, depth, trail, assumptions and resource accounting. Retain the existing derivative-based confirmation and singularity audit.

The previous tiny gain makes this optional. Skip it if readability, stack cost or target Flash gets worse. A dispatch table alone does not establish the value of a rule interpreter.

### ROM-05. Replace heavyweight sorting at selected sites

The studied revision contains 12 calls to `std::sort` and two to `std::stable_sort`. Locate them again with the following command.

```bash
git grep -nE 'std::(stable_)?sort\(' -- src
```

Start with `internal/poly_canon.cpp` and `algebra/simplify.cpp`, then test `internal/trig_identities.cpp`, `algebra/{polynomial,rational,simplify_detail,trigonometric}.cpp`, `solver/{solve,solve_detail,cardano_detail,ode_exact}.cpp` and `linalg/eigen.cpp`. Test each group separately. The G prototype replaced all 14 calls with the equivalent of this private C++17 helper.

```cpp
#pragma once
#include <functional>
#include <utility>

namespace symmath::internal {
template<class It, class Compare = std::less<>>
void small_sort(It first, It last, Compare less = {}) {
    if (first == last) return;
    for (It it = first + 1; it != last; ++it) {
        for (It pos = it; pos != first && less(*pos, *(pos - 1)); --pos) {
            using std::swap;
            swap(*pos, *(pos - 1));
        }
    }
}
}
```

Use random-access iterators and a strict weak ordering. Equal elements keep their order. Keep original comparators, including structural tie-breaks and custom costs. Check that observable ordering remains acceptable at previously unstable sites. Test empty, singleton, repeated, already sorted, reversed and large inputs. Track comparator calls, especially when a comparison invokes expensive exact arithmetic. Worst-case time is quadratic. If large inputs exceed practical limits, measure a compact alternative on affected sites. Retaining both sorting paths can erase the size gain.

### ROM-06. Add a scalar-only solver entry point

Files `include/symmath/solver/solve.hpp` and `src/solver/solve.cpp`. Add an overload with one explicit unknown. This suggested production signature improves on the experiment, which still accepted a vector of unknowns and rejected non-singleton input.

```cpp
SYMMATH_API SolutionSet solve_one(
    const std::vector<Expression>& equations,
    const Expression& unknown,
    const Assumptions& assumptions = {},
    const SolveOptions& options = {});
```

Extract shared validation without introducing a dependency on the multi-unknown solver. Match the general solver's unknown validation, equation validation, integer-domain refusal, empty-equation identity and validation order. Pass through assumptions and options. Route the scalar path directly to `solve_single_unknown`. Keep `solve()` and all existing APIs available. A wrapper that calls the general solver may retain both paths.

Create separate consumers for `solve(equations, {x}, ...)` and `solve_one(equations, x, ...)`. Keep the same equation set and output. Use a third comparison binary for correctness tests so linking both paths does not contaminate the size test. Inspect the map for `solve_linear_system`, parametric system handling and matrix dependencies. A separate direct call to `linear_solve()` can legitimately retain matrix code.

Cover an invalid unknown, invalid equations, empty equations, one unknown with multiple equations, unsupported integer domain, radical and polynomial equations, conditional roots, no solution, infinite families and resource exhaustion. Compare status, failure, conditions, order and completeness.

Then inspect opportunities for narrower finite/infinite limits, polynomial-only solving and regular/improper integration. Add an entry point only if the linker discards meaningful code and the restricted domain can be specified honestly. Never bypass pole or domain checks to make an integral appear regular. Measure every narrower consumer separately.

## 3. Phase 2 — reduce repeated infrastructure

These proposals have no measured savings yet. Start with one module per experiment. Use the linker map to check how much code actually disappears.

### ROM-07. Read AST operands without rebuilding vectors

`Expression::args()` in `src/core/expression.cpp` constructs an independent vector of owning Expression handles. The baseline has 603 textual occurrences of `.args()` under `src`. Prioritize single-child reads and arity checks in integration, trig identities, limits and solving.

- Add private `arg_count(e)` and `arg_at(e, index)` helpers or an owning read-only view. Define null and out-of-range behavior and check arity before indexing. Return an owning Expression when the child escapes the immediate read.
- Keep `args()` for mutable copies. Never reinterpret NodePtr storage as Expression storage. A view of a temporary must keep its parent alive.
- Test nested temporaries, shared subtrees, reassignment of the parent, empty and malformed nodes. Run lifetime sanitizers. Fewer allocations alone do not prove smaller Flash usage.

### ROM-08. Centralize repeated control flow and result handling

- Compare the recursive log checks in `calculus/{integrate,limit,series}.cpp` before sharing traversal. Preserve the individual stopping conditions, node budgets and failure classifications.
- Evaluate replacing private `std::function` callbacks with a function pointer and typed context, starting with `calc_detail::normalize_container`. Ensure captured state outlives the call. Preserve public callback behavior.
- Use a null Expression in place of a private optional only where an engaged null and absence have identical meaning. Keep all three states when they differ. Centralize construction of repeated result and refusal records without dropping provenance.
- Measure each change in isolation. A shared dispatcher can accidentally retain unrelated algorithms.

### ROM-09. Replace private trees and sets with simpler storage

Start in `src/internal/poly_canon.hpp` and `.cpp`. Compare the existing map against sorted contiguous polynomial terms with linear search and insertion. Evaluate deferred ordering only where intermediate order has no observable effect.

```cpp
struct PolynomialTerm {
    MonoKey monomial;
    Rational coefficient;
};
using FlatPolynomial = std::vector<PolynomialTerm>;
```

Centralize lookup, accumulation, cancellation, pruning and iteration. Preserve canonical order, leading monomial selection, rendering, coefficient exactness and budget consumption. Do not retain pointers or iterators across reallocation or erase. Check zero polynomials, cancellation, equal keys, mixed degrees, division remainders, rendering ties and budget boundaries. Repeat separately for `CanonAtoms` and sets of rational roots in solver, Cardano and eigen code.

### ROM-10. Intern atom keys inside a calculation

Use a local registry for stable IDs such as `uint32_t`. Start with an adapter that maps exact existing keys to IDs. Compare complete keys on hash collisions. Share a registry across operands participating in the same arithmetic or comparison. Never compare IDs from independent registries directly.

IDs assigned by insertion order cannot replace canonical lexical order. Provide a deterministic ordering operation. Preserve generated versus user identifiers, function identity and complete compound atoms. Keep the distinct policies of `poly_canon` and `trig_identities` separate. Differential-test randomized insertion order, deliberate collisions, structurally different functions and reconstruction after intermediate simplifications.

### ROM-11. Share dynamic storage operations

Prefer one pool of trivial handles whenever feasible. If large specialized vector bodies remain, prototype a private non-template allocation and growth implementation with thin typed wrappers. Track count, capacity, element size, alignment and checked allocation arithmetic. For nontrivial objects supply correctly typed construction, relocation and destruction operations with an explicit lifetime contract.

Never use bytewise relocation for shared pointers, vectors, Integer, Rational or other nontrivial types. Test allocation failure according to the repository's trap/failure policy, growth, self-aliasing insertion, overlapping moves, destruction and alignment. Count callback tables in read-only storage. Reject this experiment if it duplicates STL machinery that public consumers still require.

## 4. Phase 3 — aggressive internal redesign

Prototype each design behind a private boundary. Preserve the old implementation as a reference in a separate test build. Avoid linking both backends into the size benchmark. Experiments may be combined only after their individual value is established.

### ROM-12. Replace internal ownership traffic with arena indices

Current public Expression wraps `std::shared_ptr<const Node>`. Begin with one computation-heavy internal path, for example a polynomial or formula builder. Keep public Expression conversion at its boundary. An illustrative record follows.

```cpp
using NodeId = std::uint32_t;
struct CompactNode {
    std::uint8_t type;
    std::uint8_t flags;
    std::uint16_t arity;
    std::uint32_t payload;
    std::uint32_t first_child;
};
```

Store child IDs in a contiguous operand pool and payloads in context-owned symbol, exact-number and approximate-value tables. Validate representability before narrowing arity or offsets. Provide an overflow representation if the existing supported range requires it. Preserve every payload, including custom functions, generated names, signed zero and Numeric bit patterns. Keep node IDs valid across pool growth.

1. Define ownership for persistent inputs, temporary work and escaping outputs. Import a DAG once with memoization. Preserve sharing.
2. Mark a temporary arena checkpoint at the start of an operation. Promote every reachable result into independently owned persistent storage before rewinding. Include conditions, provenance and returned auxiliary expressions. Never publish a reference to a reclaimed slot.
3. Test nested operations, rollback, repeated failures, very deep DAGs, shared children, stale IDs and concurrent independent contexts. If lifetime cannot follow operation boundaries, separately compare an iterative mark-and-sweep collector with explicit root enumeration.
4. Measure both conversion cost and retained public runtime. The adapter can enlarge the image. Replacing public NodePtr or changing ABI is a separate design decision.

### ROM-13. Encode small values directly in handles

After ROM-12, test a 32-bit value with two low tag bits for node, signed small integer, symbol and special value. Reserve a unique null representation. A signed 30-bit payload covers −536870912 through 536870911. Check bounds **before** encoding. Use unsigned shifts and explicit sign reconstruction. Promote larger values to the existing arbitrary-precision path. Never truncate.

First implement storage only. Then measure whether a small arithmetic fast path is worthwhile. Validate both boundaries, adjacent out-of-range values, negative numbers, zero, huge numerators, normalized denominators, overflow promotion and equality across representations. A second arithmetic implementation can increase Flash.

### ROM-14. Share polynomial algorithms across coefficient types

Inventory `DensePoly` in `solver/solve_detail.hpp`, `ExprPoly` in `calculus/integ_detail.hpp`, and `CanonPoly` in `internal/poly_canon.hpp`. Compare duplicate loops in integration, solving, Cardano, limits and algebra. Prioritize common dense polynomial operations before attempting a sparse/dense unification.

Prototype one non-template loop over handles with explicit coefficient operations for zero, add, negate, multiply and checked division. Begin with evaluation, trimming and multiplication. Specify coefficient order, zero representation and division preconditions. Preserve exact arithmetic and distinguish unknown symbolic zero from proven zero. Sharing storage does not make every coefficient domain a field.

Check ascending versus descending layouts, quotient/remainder reconstruction, degree invariants, exact cancellation, degenerate cases and refusal propagation. Keep incompatible algorithms specialized. Avoid a global table referencing every coefficient backend, which could defeat dead-code elimination.

### ROM-15. Interpret uncompressed formula programs directly from Flash

Use `src/internal/fn_catalog.cpp` as the existing source of function facts. Target repetitive expression construction in `diff_detail.cpp`, `trig_identities.cpp`, `integrate.cpp`, `integ_trigpow.cpp`, `cardano_detail.cpp` and `limit_detail.cpp`. Begin with a small family and compare against native construction. The dispatch savings in F do not predict the savings of a formula interpreter.

- Store uncompressed, fixed-format instructions in read-only Flash. Fetch each opcode and operand directly using the platform's read-only access mechanism. No code or program image is expanded into RAM.
- Begin with argument loads, exact constants, arithmetic, function application, negation and return. Use a bounded operand stack in ordinary RAM. Validate indices, program bounds, stack effects, argument counts and instruction budgets.
- Keep expensive proof and arithmetic primitives native. Preserve the existing verification path, especially `calc_detail::confirms_antiderivative`, pole audits, branch cuts, domain assumptions and conditional outcomes.
- Evaluate pattern matching, guards, branches and subroutine calls only after a construction-only interpreter demonstrates a net saving. Keep programs and handlers grouped so a consumer of differentiation cannot accidentally retain integration and solving.
- Compare linked sizes of the interpreter, dispatch tables, programs and remaining native code together. For each family record native bytes removed versus interpreter and data bytes added. If the first family does not pay for the interpreter, measure a second representative batch before deciding whether to continue.

Illustrative program for constructing the primitive of sin(x) before the integration-constant policy is applied.

```text
LOAD_ARGUMENT 0
MAKE_FUNCTION COS
NEGATE
RETURN
```

### ROM-16. Generate rule programs offline

If ROM-15 succeeds, define a small declarative rule format with explicit guards, rule priority and failure behavior. Compile it on the development host into directly readable, uncompressed constant arrays. Keep the compiler out of the firmware. Follow the repository's current CMake and tooling conventions. Start with a hand-authored table if a new generator is outside project policy.

Validate stack depth, jump targets, constant ranges, argument binding, guard ordering and deterministic output at generation time. Share identical constants and subprograms only when semantics, evaluation order and resource accounting are preserved. Do not perform speculative calculations that could turn a guarded refusal into a trap. Keep a single authoritative rule source and test generated output against it.

### ROM-17. Evaluate algorithm consolidation and alternative public behavior separately

Investigate sharing elimination kernels, recurrence machinery and AST walks when proof obligations match. Retain independent exactness and pivoting policies where necessary. A compact polynomial root representation such as RootOf may be useful through a new opt-in API. Changing default radical output, root order, completeness or acceptance of unsupported cases is outside this assignment. Merely delaying formula construction saves no Flash if the same executable still links the complete radical expander.

## 5. Size probe and correctness checks

Use the following proposed consumer as a **new** baseline on both builds. It exercises the same major capabilities as the historical probe. It strengthens the original checks, so its absolute sizes can differ from the historical table. Build separately with and without `ROM_PROBE_ONE` after ROM-06. That macro selects the benchmark call site only. It must never control production feature availability.

```cpp
#include <symmath/symmath.hpp>
#include <cstdio>
using namespace symmath;

int main() {
    const auto x = symbol("x");
    const auto f = 3 * pow(x, 2) + 2 * x;
    IntegrateOptions opts;
    opts.constants = ConstantPolicy::None;
    const auto prim = integrate(f, x, {}, opts);
    const auto definite = integrate_definite(f, {x, number(0), number(2)}, {}, opts);
    const auto improper = integrate_definite(
        number(1) / pow(x, 2), {x, number(1), positive_infinity()}, {}, opts);
    opts.principal_value = true;
    const auto pv = integrate_definite(number(1) / x, {x, number(-1), number(1)}, {}, opts);
    const auto limit0 = limit(sin(x) / x, limit_point(x, number(0)));
    const auto limitInf = limit((pow(x, 2) + 1) / (pow(x, 2) - x),
                                limit_point(x, positive_infinity()));
    const auto second = differentiate(f, x, 2);
    const auto p = pow(x, 3) - 6 * pow(x, 2) + 11 * x - 6;
    const auto scalar = [&](const Expression& eq) {
#ifdef ROM_PROBE_ONE
        return solve_one({eq}, x);
#else
        return solve({eq}, {x});
#endif
    };
    const auto roots = scalar(cond_equal(p, number(0)));
    const auto radical = scalar(cond_equal(sqrt(x), number(2)));
    const auto linear = linear_solve(
        Matrix::from_rows({{number(2), number(1)}, {number(1), number(3)}}),
        {number(5), number(10)});
    for (const auto& a : {prim, definite, improper, pv})
        std::printf("%s %s\n", integration_status_name(a.status), format(a.value).c_str());
    std::printf("%s %s %s\n", format(limit0.value).c_str(),
                format(limitInf.value).c_str(), format(second).c_str());

    unsigned seen = 0;
    for (const auto& sol : roots.solutions) {
        if (sol.size() != 1 || sol[0].from != x) return 2;
        const auto root = full_simplify(sol[0].to);
        const auto residual = full_simplify(substitute(p, {{x, root}})).try_rational();
        if (!residual || !residual->is_zero()) return 3;
        for (int i = 1; i <= 3; ++i)
            if (root == number(i)) seen |= 1u << (i - 1);
    }
    const bool ok =
        prim.resolved() && equivalent(prim.value, pow(x, 3) + pow(x, 2)) &&
        definite.status == IntegrationStatus::Closed && definite.value == number(12) &&
        pv.status == IntegrationStatus::PrincipalValueOnly && pv.value == number(0) &&
        limit0.status == LimitStatus::Exists && limit0.value == number(1) &&
        limitInf.status == LimitStatus::Exists && limitInf.value == number(1) &&
        full_simplify(second) == number(6) &&
        roots.status == SolveStatus::Complete && roots.size() == 3 && seen == 7 &&
        radical.status == SolveStatus::Complete && radical.size() == 1 &&
        radical.solutions[0].size() == 1 && radical.solutions[0][0].from == x &&
        full_simplify(radical.solutions[0][0].to) == number(4) &&
        linear.unique() && linear.particular.size() == 2 &&
        linear.particular[0] == number(1) && linear.particular[1] == number(3);
    return ok ? 0 : 1;
}
```

The historical improper case returned Unevaluated. Compare that status and failure against the active baseline. Its mathematical value is 1, so a refusal must not be counted as a successful evaluation. The original probe used `rational_value().is_zero()` on a residual, which can accept a non-rational expression via the accessor's default value. The new probe uses `try_rational()` and checks the complete expected cubic root set.

### Verification of the stronger probe

The stronger probe above passed against the previously built Linux archives for A, F, G and H with identical stdout. For H only, its call used `solve_one({eq}, {x})` to match the prototype vector signature. The proposed single-Expression signature still needs to be implemented. The new probe measured 453,240 B, 420,589 B, 407,313 B and 394,551 B respectively. Separate these from the historical figures in section 1.

For a comparable host link, save the probe as `rom_probe.cpp` outside the repository. From the corresponding source root set `probe` to its absolute path, `archive` to the matching static library and `output` to a new executable path. Compile the archive and application with matching flags. For the scalar variant add `-DROM_PROBE_ONE` to the probe compilation only.

```bash
g++ -std=c++17 -Os -DNDEBUG -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_LIBC_FLOAT \
  -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections \
  -fno-threadsafe-statics -fno-ident -fno-asynchronous-unwind-tables \
  -fno-unwind-tables -fno-inline-functions-called-once -fno-enforce-eh-specs \
  -Iinclude -Isrc "$probe" "$archive" -Wl,--gc-sections,-u,__cxa_demangle \
  -Wl,-Map="$output.map" -o "$output"
size "$output"
"$output"
```

## 6. Completion report

For each experiment record a row like the following in the project's size ledger.

| Revision | Change | Target and consumer | Before B | After B | Saved B | Peak RAM | Time | Tests | Decision |
|---|---|---|---:|---:|---:|---:|---:|---|---|
| Fill in | ROM-ID | MCU or host proxy | | | | | | | Keep, revise or reject |

Report signed savings as before minus after. Include the final cumulative measurement from a fresh link of the retained changes. Identify any new call sites required, unsupported toolchains, baseline failures and changes that help one consumer while growing another. Include exact build commands and evidence from the map. Only mark a target saving as verified after measuring that target.

The earlier working goals of 350 KiB and 300 KiB apply to a particular host consumer and are exploratory. There is no established lower bound or guaranteed outcome. Protect mathematical behavior and rank changes by measured net Flash savings.
