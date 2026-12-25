> **Status: **executado** (2026-12-25, HEAD `32b52bad`) — entregáveis na raiz (`CODE_COVERAGE_BASELINE.md` etc.). Fases 4–5 de implementação (testes novos + R1–R6) e ROM pendentes; ver `FINAL_VALIDATION_REPORT.md`.**

# Comprehensive Code Coverage, Reachability, and Dead Code Audit for a Computer Algebra System

## 1. Mission

Perform a comprehensive, repository-wide investigation and improvement of code coverage, execution reachability, test effectiveness, and production code necessity.

Act as a senior C++ software architect, computer algebra system engineer, mathematical correctness auditor, and software testing specialist.

The objective is not simply to increase coverage percentages by adding more tests.

The objective is to ensure that every piece of production code:

- Has a legitimate reason to exist.
- Implements a necessary responsibility.
- Is reachable under valid and meaningful execution conditions.
- Is exercised by appropriate tests.
- Produces mathematically and computationally correct results.
- Does not duplicate existing functionality unnecessarily.
- Contributes to the actual capabilities of the system.

Treat uncovered code as an architectural and engineering investigation opportunity, rather than automatically treating it as a missing test.

## 2. Fundamental Architectural Premise

The REPL is the primary user-facing entry point of the Computer Algebra System.

As such, the REPL should exercise a substantial portion of the production functionality under realistic mathematical usage.

Any production code that cannot be reached through the REPL must be investigated to determine whether:

- The functionality is insufficiently tested.
- The functionality is not properly integrated.
- A mathematical condition required to reach it is impossible.
- Earlier processing stages prevent the condition from occurring.
- The functionality is obsolete.
- The code duplicates another execution path.
- The functionality is intentionally exclusive to a supported public API.
- The code belongs to a specialized configuration or platform.
- The code represents necessary error handling or defensive behavior.
- The code is genuinely required by the architecture.

Do not assume that every function unreachable from the REPL is dead code.

However, require an explicit, evidence-based justification for its existence.

The burden of justification should be on keeping unnecessary production code, not on preserving it by default.

## 3. Independent Repository Discovery

Begin by independently exploring the entire repository.

Do not restrict the investigation to previously reported bugs, known problematic modules, historical findings, or familiar mathematical algorithms.

Discover the architecture directly from the implementation.

Identify:

- Production source files.
- Public and internal interfaces.
- REPL entry points.
- Parsing and evaluation pipelines.
- Expression representations.
- Mathematical processing stages.
- Dispatch mechanisms.
- Algorithm selection mechanisms.
- Normalization and canonicalization stages.
- Internal utilities.
- Compile-time configurations.
- Platform-specific implementations.
- Error-handling mechanisms.
- Existing test infrastructure.
- Existing coverage infrastructure.
- Build configurations.
- External dependencies.
- Documented architectural invariants.

Construct an initial map of how production functionality is exposed and executed.

Determine the actual behavior of each module rather than relying exclusively on its name, comments, or documentation.

Every production source file must be included in the audit.

## 4. Establish a Reproducible Coverage Baseline

Before making changes, establish a reliable baseline.

Use the repository's existing coverage infrastructure whenever possible. Extend it only when necessary.

Collect coverage at multiple levels:

- Function coverage.
- Line coverage.
- Branch coverage.
- Condition coverage, where supported.
- Region coverage.
- Basic block coverage, where available.
- Execution frequency.
- Error-path coverage.
- Entry-point-specific coverage.
- Module-level coverage.
- Cross-module execution coverage.

Record the exact:

- Repository revision.
- Compiler and compiler version.
- Build configuration.
- Compiler options.
- Coverage instrumentation options.
- Enabled features.
- Test commands.
- Test results.
- Coverage collection commands.
- Instrumentation limitations.

Keep coverage results reproducible.

Do not rely exclusively on line coverage. A line can be executed repeatedly while important conditions, return paths, or semantic alternatives remain untested.

Whenever possible, preserve raw coverage artifacts so that subsequent measurements can be compared against the original baseline.

## 5. Separate Coverage by Execution Entry Point

Collect independent coverage profiles for the following execution categories, wherever applicable:

### A. REPL-driven coverage

Execute mathematical operations through the actual REPL interface.

Measure which production code is reached through normal user interaction.

The complete execution pipeline should be exercised rather than bypassed through direct internal function calls.

### B. Public API coverage

Exercise supported public programmatic interfaces independently of the REPL.

Determine which functionality is legitimately available through the public API but not through the REPL.

### C. Internal unit-test coverage

Measure coverage obtained exclusively through direct testing of internal implementation details.

Identify whether these tests represent valid internal contracts or artificially construct states that cannot occur in production.

### D. Error and exceptional-path coverage

Measure paths involving invalid input, unsupported operations, resource exhaustion, failure propagation, algorithmic limitations, and defensive behavior.

### E. Configuration-specific coverage

Investigate production code associated with optional features, alternative build configurations, platform differences, and implementation variants.

### F. Combined coverage

Produce a merged coverage profile representing all supported execution categories.

A combined coverage percentage must never hide the differences between realistic REPL usage and artificial internal execution.

For every production function, determine which entry points can legitimately reach it and which entry points have actually exercised it.

## 6. Build a Reachability and Ownership Map

Construct a reachability map connecting production entry points to internal functions and mathematical algorithms.

Use a combination of:

- Static call graph analysis.
- Runtime execution traces.
- Coverage instrumentation.
- Symbol inspection.
- Control-flow analysis.
- Data-flow analysis.
- Source code inspection.
- Build configuration analysis.
- Mathematical precondition analysis.

Account for indirect calls, overloaded functions, templates, callbacks, dispatch tables, virtual functions, and compile-time selection mechanisms.

Distinguish between:

- Statically reachable code.
- Dynamically observed code.
- Semantically reachable code.
- Conditionally compiled code.
- Publicly exposed code.
- Internally accessible code.
- Unreferenced code.
- Provably unreachable code.
- Code whose reachability remains uncertain.

Do not interpret the absence of dynamic execution as sufficient proof that code is unreachable.

Likewise, do not interpret static call graph connectivity as proof that a particular branch can actually execute.

Reachability must consider the values and invariants that propagate through the execution pipeline.

## 7. Classify Every Uncovered Production Region

Every uncovered production function, branch, condition, or meaningful source region must receive a classification.

Do not leave uncovered regions unexplained.

Use the following classification framework, extending it if additional categories are discovered.

| Classification | Meaning | Expected action |
|---|---|---|
| Missing test | Valid and reachable functionality is not exercised | Add appropriate tests |
| Missing integration | Required functionality exists but is not reachable through its intended interface | Investigate and repair integration |
| Dead code | No legitimate execution path exists | Remove |
| Impossible condition | A branch predicate contradicts established invariants | Simplify or remove |
| Redundant branch | Equivalent behavior is already provided by another branch | Consolidate |
| Obsolete implementation | Functionality has been superseded | Remove or migrate remaining callers |
| Unnecessary fallback | A fallback duplicates guarantees provided elsewhere | Simplify after verification |
| Valid rare case | A legitimate but uncommon mathematical or computational condition exists | Add targeted tests |
| Necessary defensive code | Protects against a genuine invalid state or failure | Test or justify retention |
| Public API-only functionality | Legitimately exposed outside the REPL | Add API coverage |
| Configuration-specific functionality | Reachable under a supported alternative configuration | Validate in that configuration |
| Mathematical defect | Incorrect reasoning or implementation prevents legitimate execution | Correct and regression-test |
| Coverage instrumentation limitation | Coverage tools cannot accurately represent the execution | Document the limitation |
| Undetermined reachability | Available evidence is insufficient | Continue investigation |

Classifications must be supported by source-level evidence.

Do not create artificial tests merely to avoid classifying a region as dead or unnecessary.

## 8. Deep Semantic Analysis of Uncovered Conditions

Uncovered conditional branches require special attention.

Investigate whether their conditions can actually be satisfied under the invariants established by earlier execution stages.

For each significant uncovered condition:

1. Identify all relevant inputs.
2. Determine the origin of these inputs.
3. Identify every transformation applied before the condition.
4. Determine the possible input states at the branch.
5. Identify established preconditions and postconditions.
6. Determine whether earlier conditions exclude the branch.
7. Determine whether normalization makes the branch impossible.
8. Determine whether type constraints exclude the branch.
9. Determine whether arithmetic or mathematical properties exclude the branch.
10. Determine whether previous validation already guarantees the opposite condition.
11. Determine whether the branch can become reachable under a supported configuration.
12. Determine whether an actual REPL expression or valid API invocation can trigger it.

Consider the distinction between syntactically representable states and semantically valid states.

A state may be constructible through a direct internal unit test while still being impossible through every valid production entry point.

Use symbolic reasoning, constraint solving, data-flow analysis, abstract interpretation, or manual mathematical proofs where appropriate.

For branches proven impossible, document:

- The controlling predicate.
- The relevant invariants.
- The contradiction.
- The proposed simplification.
- The risk of removal.
- The evidence supporting the conclusion.

Do not retain impossible branches solely because they might theoretically become useful in the future.

## 9. Identify Hidden Architectural Problems Through Coverage

Use coverage gaps to discover problems that traditional test implementation may overlook.

Investigate whether uncovered code indicates:

- Incorrect algorithm dispatch.
- Inconsistent preconditions.
- Redundant normalization.
- Overlapping mathematical responsibilities.
- Excessive defensive programming.
- Duplicate validation.
- Premature returns.
- Incorrect fallback ordering.
- Inconsistent representations.
- Incomplete architectural migrations.
- Redundant intermediate calculations.
- Unnecessary conversion between representations.
- Conflicting assumptions between modules.
- Conditions that are always true or always false.
- General-purpose algorithms that have unintentionally replaced specialized implementations.
- Specialized implementations that can no longer be selected.
- Alternatives that are maintained but provide no observable benefit.

Treat coverage as a diagnostic signal for architectural complexity.

The appropriate resolution may be deleting code, consolidating implementations, changing dispatch logic, correcting an invariant, or improving tests.

Adding tests is not automatically the best solution.

## 10. Investigate Function-Level and Intra-Function Redundancy

Do not limit the analysis to entire unused functions.

Investigate unnecessary complexity within functions that already have high coverage.

Analyze:

- Repeated condition evaluation.
- Repeated mathematical calculations.
- Repeated validation.
- Redundant loops.
- Duplicated branch bodies.
- Repeated construction of equivalent intermediate states.
- Repeated transformations of expressions.
- Unnecessary intermediate representations.
- Repeated fallback mechanisms.
- Equivalent return paths.
- Mutually redundant conditions.
- Branches whose differences can be eliminated through normalization.
- Internal helpers that exist only to maintain obsolete distinctions.

A function with 100% line coverage can still contain unnecessary complexity, duplicated logic, and mathematically equivalent execution paths.

Seek the simplest correct implementation rather than preserving every existing branch.

Prefer, in order of suitability:

1. Deleting unnecessary logic.
2. Eliminating impossible states.
3. Eliminating redundant decisions.
4. Simplifying the underlying mathematical formulation.
5. Reusing an existing authoritative implementation.
6. Consolidating algorithms.
7. Extracting a common abstraction when genuinely beneficial.

Do not introduce abstractions merely to improve coverage metrics.

## 11. Design a Comprehensive REPL-Driven Test Corpus

Build a systematic and extensible test corpus that exercises the system through its primary user interface.

The corpus must be derived from the actual discovered capabilities of the repository.

Do not rely on a small collection of manually selected expressions.

Generate test inputs based on:

- Supported mathematical operations.
- Mathematical domains.
- Expression structures.
- Supported operand types.
- Supported transformations.
- Algorithmic preconditions.
- Degenerate cases.
- Boundary conditions.
- Interactions between independent capabilities.
- Representation transitions.
- Mathematical identities.
- Invalid or unsupported inputs.
- Stateful REPL behavior, if applicable.

Exercise both simple operations and compositions of multiple operations.

Include expressions that travel through multiple mathematical subsystems within a single evaluation.

Avoid testing every operation exclusively in isolation.

Each discovered REPL capability should have meaningful tests covering its normal behavior, boundaries, exceptional behavior, and interactions with other capabilities.

Use the original REPL parsing and evaluation pipeline.

Do not bypass production stages merely to obtain higher internal coverage.

## 12. Coverage-Guided Mathematical Input Generation

Develop or extend automated mathematical input generation.

The generation process should understand the supported expression grammar and mathematical structure.

Avoid relying exclusively on random character strings or malformed expressions.

Generate:

- Structurally valid expressions.
- Mathematically meaningful expressions.
- Expressions targeting specific algorithmic properties.
- Boundary inputs.
- Degenerate inputs.
- Deeply composed expressions.
- Structurally distinct but mathematically equivalent expressions.
- Invalid expressions intended to exercise legitimate error handling.

Use coverage feedback to guide subsequent generations.

The testing process should:

1. Generate candidate mathematical inputs.
2. Execute them through the REPL or appropriate public interface.
3. Collect execution coverage.
4. Identify newly reached regions.
5. Preserve interesting inputs.
6. Mutate promising inputs.
7. Minimize expressions that reveal failures.
8. Reproduce failures deterministically.
9. Convert meaningful discoveries into regression tests.

A generated input is particularly valuable when it reaches a previously unexplored, legitimate production path or exposes a mathematical inconsistency.

Maintain deterministic seeds and reproducible failure artifacts.

Use bounded execution time, expression complexity, and resource limits.

Treat crashes, hangs, incorrect results, and nontermination as first-class defects.

## 13. Mathematical Correctness and Test Oracles

Coverage without correctness verification is insufficient.

Every meaningful test must validate an observable result, mathematical property, classification, or documented failure behavior.

Design verification strategies using:

- Exact expected results.
- Mathematical invariants.
- Algebraic identities.
- Metamorphic testing.
- Property-based testing.
- Independent mathematical implementations.
- Differential testing against established systems, where practical.
- Round-trip transformations.
- Small-domain exhaustive enumeration.
- Independent numerical checks.
- Mathematical proof techniques.

Avoid circular verification.

Do not validate an algorithm exclusively by applying another operation that internally depends on the same potentially defective implementation.

Respect:

- Mathematical domains.
- Variable assumptions.
- Singularities.
- Branch choices.
- Exact arithmetic.
- Undefined expressions.
- Conditional equivalence.
- Algorithmic support boundaries.

Numerical agreement alone must not be considered proof of symbolic correctness.

A test that merely reaches a line without validating meaningful behavior does not constitute an adequate correctness test.

## 14. Measure Test Effectiveness Using Mutation Testing

Use mutation testing to determine whether existing tests actually detect implementation defects.

Coverage can demonstrate that a statement executed, but it cannot demonstrate that the statement was implemented correctly.

Introduce controlled mutations in production code, including changes to:

- Arithmetic operators.
- Comparison operators.
- Boolean expressions.
- Branch selection.
- Constants.
- Loop boundaries.
- Return values.
- Mathematical preconditions.
- Coefficient handling.
- Expression construction.
- Algorithm selection.
- Error propagation.
- Boundary handling.

Select mutation operators based on the actual semantics discovered in the repository.

For every surviving mutation, determine whether:

- The mutated code is unreachable.
- The mutation is semantically equivalent.
- Tests lack adequate assertions.
- Tests fail to exercise the affected behavior.
- The implementation contains redundant logic.
- An architectural issue prevents meaningful verification.

Do not treat all surviving mutations as missing tests.

Equivalent mutations and unreachable mutations may indicate opportunities for simplification.

Report mutation results separately from conventional coverage results.

## 15. Test Legitimate Exceptional and Defensive Paths

Investigate uncovered error handling carefully.

Determine whether failures can actually occur under supported production usage.

Where appropriate, use controlled fault injection to exercise genuine failure scenarios.

Validate:

- Error propagation.
- Failure classification.
- Unsupported-operation handling.
- Resource exhaustion behavior.
- Termination guarantees.
- Invalid external input.
- Recovery behavior.
- Partial computation behavior.

Distinguish between defensive validation at a trust boundary and redundant validation of internal invariants.

Public interfaces may legitimately need to reject invalid input.

Internal functions with strictly enforced preconditions may not require repeated recoverable-error handling for impossible states.

Where appropriate, consider replacing unnecessary runtime defensive checks with explicit internal contracts or debug assertions, provided required production safety and error-handling guarantees are preserved.

Do not deliberately invoke undefined behavior to obtain coverage.

## 16. Test Consolidation and Quality

Review the existing test suite itself.

Identify:

- Duplicate test cases.
- Tests that exercise identical semantic paths.
- Tests that provide no meaningful assertions.
- Tests coupled excessively to implementation details.
- Tests encoding obsolete behavior.
- Tests constructing invalid internal states.
- Tests that duplicate the implementation being tested.
- Tests that provide negligible additional verification.
- Tests that are expensive without providing significant coverage or correctness benefits.

Do not measure test quality by the number of test cases.

Prefer a compact, high-value regression corpus with strong assertions.

When appropriate, use parameterized tests, reusable mathematical properties, deterministic generated cases, and minimized regression inputs.

Preserve distinct mathematical behaviors even when multiple tests reach the same source lines.

Two tests with identical coverage may still validate different mathematical properties.

## 17. Embedded-System and ROM Constraints

The Computer Algebra System is intended for resource-constrained environments, where production ROM size is a critical constraint.

Code coverage improvement must support this architectural objective.

Prefer solutions that:

- Reduce unnecessary production code.
- Remove unreachable implementations.
- Consolidate duplicated algorithms.
- Reduce redundant validation.
- Simplify dispatch mechanisms.
- Reduce unnecessary template instantiations.
- Reduce duplicated mathematical infrastructure.
- Reduce obsolete fallback logic.

Increased CPU usage or RAM consumption may be acceptable when justified by a meaningful reduction in production ROM size and when operational constraints remain satisfied.

Do not use runtime decompression of ROM contents into RAM as a solution.

Keep testing infrastructure, coverage instrumentation, mutation testing, input generation, and external mathematical verification outside the production embedded binary.

Measure production ROM using comparable, non-instrumented release builds.

Do not use source line count as a substitute for actual compiled binary size.

For significant changes, report:

- Before and after ROM usage.
- Before and after executable text size.
- Relevant read-only data changes.
- RAM implications.
- CPU implications.
- Mathematical correctness implications.

## 18. Coverage Targets and Acceptance Criteria

Use coverage targets as engineering objectives rather than as metrics to manipulate.

The long-term target should be to approach complete coverage of reachable, meaningful production behavior under supported execution configurations.

Recommended initial objectives:

| Metric | Desired target |
|---|---|
| Production files audited | 100% |
| Uncovered production regions classified | 100% |
| Reachable function coverage | 100% |
| Reachable line coverage | 95–100% |
| Reachable branch coverage | 90–100% |
| Critical mathematical decision coverage | As close to 100% as demonstrably practical |
| Proven dead code | Zero remaining |
| Proven impossible branches | Zero remaining |
| Known mathematical regressions | Zero |
| Unexplained coverage gaps | Zero |

Adjust numerical thresholds according to actual instrumentation capabilities and legitimate architectural constraints.

Report both raw coverage and justified reachable-code coverage.

Every excluded region must have explicit documentation and supporting evidence.

Do not improve reported coverage by manipulating coverage filters, suppressing difficult regions, changing source formatting, disabling functionality, or excluding legitimate production code.

A reduction in total production code accompanied by stronger tests and higher meaningful coverage is preferable to retaining unnecessary code solely to maintain existing functionality counts.

## 19. Implementation Strategy

Execute the work incrementally.

### Phase 1 — Baseline

Establish reproducible test, coverage, reachability, and binary-size measurements.

### Phase 2 — Discovery

Explore the entire repository and build the execution and mathematical ownership maps.

### Phase 3 — Classification

Classify uncovered functions, branches, conditions, and meaningful production regions.

### Phase 4 — Test improvement

Create tests for legitimate reachable code that lacks verification.

Prioritize REPL-driven tests whenever the functionality is exposed through the REPL.

### Phase 5 — Semantic simplification

Remove proven dead code, impossible branches, obsolete implementations, and unnecessary execution paths.

Consolidate duplicated responsibilities when supported by evidence.

### Phase 6 — Automated exploration

Introduce or improve property-based testing, coverage-guided generation, differential testing, and mutation testing.

### Phase 7 — Regression validation

Rerun the complete test suite.

Verify mathematical correctness, supported public behavior, coverage, reachability, and production ROM size.

### Phase 8 — Iteration

Repeat the process until remaining coverage gaps are explicitly justified and further improvements require disproportionate effort or architectural changes.

Do not perform broad, unvalidated rewrites.

Prefer small, independently verifiable changes.

Every confirmed mathematical defect must receive a regression test.

Behavior-changing corrections must be distinguished from behavior-preserving refactoring.

## 20. Mandatory Deliverables

Produce the following reports.

### CODE_COVERAGE_BASELINE.md

Document:

- Baseline revision and build configuration.
- Coverage infrastructure.
- Test execution results.
- Coverage by module.
- Coverage by execution entry point.
- Initial ROM measurements.
- Known instrumentation limitations.

### REACHABILITY_ANALYSIS.md

Document:

- Production entry points.
- Call graph findings.
- REPL reachability.
- Public API reachability.
- Internal-only reachability.
- Configuration-dependent reachability.
- Unreachable functions.
- Impossible execution paths.
- Uncertain reachability findings.

### UNCOVERED_CODE_INVENTORY.md

For every uncovered production region, provide:

- File and source location.
- Function or logical region.
- Coverage status.
- Classification.
- Intended responsibility.
- Reachability evidence.
- Relevant mathematical or architectural invariants.
- Recommended action.
- Confidence level.
- Validation strategy.

### TEST_IMPROVEMENT_PLAN.md

Document:

- Missing mathematical behaviors.
- Missing REPL scenarios.
- Missing API scenarios.
- Missing exceptional-path scenarios.
- Property-based testing opportunities.
- Coverage-guided generation opportunities.
- Mutation testing opportunities.
- Existing tests requiring improvement or consolidation.

### DEAD_CODE_AND_SIMPLIFICATION_PLAN.md

Document:

- Unused functions.
- Obsolete implementations.
- Impossible conditions.
- Redundant branches.
- Redundant defensive logic.
- Duplicate mathematical responsibilities.
- Proposed removals and consolidations.
- Supporting evidence.
- Risk assessment.
- Expected ROM impact where measurable.

### COVERAGE_AUDIT_MATRIX.md

Include every production source file, including files with no discovered issues.

For each file, record:

- Function coverage.
- Line coverage.
- Branch coverage.
- REPL coverage.
- Public API coverage.
- Internal test coverage.
- Uncovered-region classifications.
- Reachability analysis status.
- Mathematical correctness analysis status.
- Recommended changes.
- Remaining uncertainties.

### FINAL_VALIDATION_REPORT.md

Provide a complete before-and-after comparison covering:

- Production code size.
- Compiled ROM size.
- Number of production functions.
- Number of conditional branches, where measurable.
- Function coverage.
- Line coverage.
- Branch coverage.
- REPL coverage.
- Mutation score.
- Test execution time.
- Dead code removed.
- Redundant logic consolidated.
- Mathematical defects corrected.
- Remaining justified coverage gaps.
- Remaining unresolved findings.

## 21. Continuous Integration and Long-Term Regression Prevention

Establish mechanisms that prevent the repository from gradually returning to its original complexity.

Where compatible with the existing infrastructure:

- Detect coverage regressions in modified code.
- Detect untested newly introduced production functions.
- Detect newly introduced uncovered branches.
- Detect newly unreachable code.
- Detect surviving mutations in critical mathematical logic.
- Track compiled production ROM size.
- Track production code growth.
- Track justified coverage exclusions.
- Track REPL-driven execution coverage independently.
- Require regression tests for confirmed defects.

Do not introduce unnecessary infrastructure complexity.

The testing and coverage mechanisms should remain maintainable, reproducible, and proportionate to the project.

## 22. Investigation Integrity and Anti-Bias Requirements

The investigation must be exhaustive and independently driven.

Do not stop after finding a predefined number of issues.

Do not focus exclusively on modules with the lowest coverage percentages.

Do not overlook highly covered modules that may contain redundant or ineffective logic.

Do not assume that existing architectural boundaries are optimal.

Do not assume that existing tests represent the intended mathematical specification.

Do not assume that existing code is necessary merely because it has been present for a long time.

Do not preserve a redundant implementation simply because tests directly reference it.

Do not add tests for impossible production states merely to achieve coverage.

Do not delete legitimate functionality merely because it is difficult to test.

Do not invent findings, measurements, mathematical proofs, or execution results.

Clearly distinguish verified findings from hypotheses.

Every production file must be examined, and the completion of the audit must be demonstrated through the coverage audit matrix.

## 23. Definition of Done

The task is complete when:

- Every production module has been audited.
- Every significant uncovered region has been classified.
- Every retained production responsibility has a legitimate justification.
- Every reachable mathematical behavior has an appropriate verification strategy.
- REPL-accessible functionality is exercised through the actual REPL pipeline.
- Public API-only functionality is independently verified.
- Proven unreachable and obsolete code has been removed.
- Proven impossible conditions have been eliminated or explicitly justified.
- Unnecessary execution paths have been consolidated.
- Confirmed mathematical defects have regression tests.
- Coverage improvements are supported by meaningful assertions.
- Existing supported functionality remains available.
- Production ROM impact has been measured.
- All remaining uncertainties and coverage gaps are documented.

The final objective is not a larger test suite.

The final objective is a smaller, simpler, mathematically reliable, thoroughly exercised, and maintainable Computer Algebra System.

**Every remaining line of production code should earn its place in the system.**
