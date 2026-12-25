> **Status: **executado** (Fases 1–9, 2026-12-23, `778149b3`) — baseline e resultados em `MUTATION_BASELINE.md`, `SURVIVING_MUTANTS_ANALYSIS.md`, `tools/mutation/*_results.json`. Registro histórico; não usar como estado vigente.**

# Comprehensive Semantic and Mathematical Mutation Testing for a Computer Algebra System

## 1. Mission

Design, implement, and execute a comprehensive mutation testing framework for the entire Computer Algebra System.

Act as a senior C++ software engineer, computational mathematics specialist, compiler engineer, software testing researcher, and mathematical correctness auditor.

The primary objective is to determine whether the existing test suite can detect meaningful defects in production code.

Do not treat conventional code coverage as sufficient evidence of correctness.

The mutation testing framework must evaluate:

- Mathematical correctness.
- Algorithmic correctness.
- Test oracle quality.
- Test assertion effectiveness.
- Boundary condition handling.
- Expression invariants.
- Internal representation consistency.
- Algorithm selection correctness.
- Error classification.
- Reachability.
- Redundant computations.
- Architectural complexity.

Mutation testing must serve both as a test-quality assessment technique and as a mechanism for discovering unnecessary or defective production code.

The ultimate goal is to increase confidence in the mathematical correctness of the system while reducing unnecessary implementation complexity.

## 2. Independent Repository Discovery

Begin with a comprehensive investigation of the repository.

Discover:

- Production modules.
- Mathematical algorithms.
- Expression representations.
- Internal mathematical invariants.
- Supported mathematical domains.
- Public interfaces.
- REPL execution pipelines.
- Algorithm dispatch mechanisms.
- Normalization mechanisms.
- Arithmetic infrastructure.
- Existing regression tests.
- Existing property-based tests.
- Existing fuzzing infrastructure.
- Existing mutation testing infrastructure.
- Build and execution constraints.

Do not restrict the investigation to previously identified functions, modules, historical defects, or existing test examples.

Derive mutation opportunities directly from the discovered implementation and its mathematical responsibilities.

Every production module must be considered.

If a mutation framework already exists, investigate whether it can be extended rather than introducing another overlapping testing infrastructure.

## 3. Establish the Unmodified Baseline

Before generating mutations, establish a reproducible baseline.

Record:

- Repository revision.
- Compiler version.
- Build configuration.
- Compiler options.
- Enabled features.
- Existing test results.
- Existing code coverage.
- Test execution times.
- Existing mathematical failures.
- Production binary characteristics.
- Existing mutation score, if available.

Verify that the unmodified system passes its expected test suite.

Identify existing nondeterministic tests and unstable execution conditions.

A mutation must not be classified as detected when its failure also occurs in the unmodified system.

Preserve the original production implementation as the reference baseline.

## 4. Mutation Testing Architecture

Design the framework as independent, composable components responsible for:

- Source code discovery.
- Mutation opportunity discovery.
- Mutation generation.
- Mutation application.
- Compilation.
- Test selection.
- Test execution.
- Coverage collection.
- Failure detection.
- Result classification.
- Counterexample extraction.
- Mathematical equivalence analysis.
- Result persistence.
- Reporting.

Prefer existing repository infrastructure and appropriate established tools when they satisfy the requirements.

Consider compiler-assisted or AST-based mutation generation where available.

Avoid relying exclusively on textual substitution.

Textually identical expressions may have different semantics, while syntactically different expressions may implement equivalent mathematical behavior.

The framework must understand enough C++ structure to avoid generating large numbers of meaningless mutations.

Keep the mutation testing infrastructure outside the production library.

## 5. General-Purpose Mutation Operators

Implement or select conventional mutation operators appropriate for the discovered code.

The operator families should include, where applicable:

### Arithmetic mutations

Alter arithmetic operations, operand usage, arithmetic identities, and intermediate calculations.

### Relational mutations

Alter comparison semantics, ordering decisions, inclusivity, equality, and inequality.

### Boolean mutations

Alter logical operators, condition composition, predicate negation, and Boolean constants.

### Control-flow mutations

Modify branch selection, early returns, iteration behavior, conditional execution, and fallback selection.

### Constant mutations

Alter numeric constants, identity elements, boundary values, sentinels, and algorithm parameters.

### Assignment and data-flow mutations

Modify assignments, omit state updates, alter value propagation, and substitute compatible operands.

### Return-value mutations

Change returned values, result classifications, and failure indicators.

### Call-site mutations

Remove, replace, bypass, or alter function calls when a semantically valid mutation can be produced.

### Loop mutations

Alter loop initialization, termination, iteration direction, update behavior, and traversal completeness.

### Structural mutations

Modify meaningful expression construction, container manipulation, indexing, and representation transitions.

These categories are starting points for independent discovery, not an exhaustive list of allowed mutations.

## 6. Mathematical Semantic Mutation Operators

Develop mutation operators that understand the mathematical responsibilities of the implementation.

Conventional source-level mutations are necessary but insufficient for a Computer Algebra System.

The framework must discover and target mathematical decisions involving:

- Algebraic identities.
- Arithmetic relationships.
- Mathematical equivalence.
- Sign relationships.
- Multiplicity.
- Degree and order.
- Coefficient relationships.
- Exponent relationships.
- Normalization requirements.
- Canonical representation.
- Mathematical domain restrictions.
- Variable dependencies.
- Symbolic assumptions.
- Exceptional mathematical states.
- Existence and uniqueness conditions.
- Exactness requirements.
- Representation invariants.
- Transformation validity.
- Algorithmic termination.
- Mathematical completeness.

Generate mutations that represent plausible mathematical programming mistakes even when the resulting code remains syntactically valid and compiles successfully.

Target errors in mathematical reasoning, not only mistakes in C++ syntax.

Derive specialized mutation operators from the semantics of each independently discovered module.

Do not force every mathematical subsystem to use the same mutation strategy.

## 7. Invariant-Directed Mutation Testing

Discover mathematical and architectural invariants throughout the repository.

For every significant invariant:

1. Identify where it is established.
2. Identify where it is preserved.
3. Identify where it is consumed.
4. Identify which tests verify it.
5. Generate mutations that violate it.
6. Determine whether the violation is detected.
7. Determine whether downstream processing masks the violation.

Investigate invariants at several levels:

- Primitive arithmetic.
- Expression representation.
- Mathematical objects.
- Individual transformations.
- Algorithm inputs and outputs.
- Module boundaries.
- Complete evaluation pipelines.

Include mutations that produce locally plausible but globally invalid results.

A mutation may preserve local type correctness while violating a mathematical contract required by subsequent processing.

Such mutations are particularly valuable.

## 8. Algorithm-Specific Semantic Mutations

For each discovered mathematical algorithm, reconstruct its intended mathematical contract independently of the implementation.

Determine:

- Preconditions.
- Postconditions.
- Supported domains.
- Mathematical guarantees.
- Intermediate invariants.
- Termination conditions.
- Failure conditions.
- Completeness boundaries.

Then generate mutations targeting the mathematical reasoning behind the algorithm.

Investigate whether the test suite can distinguish:

- A complete algorithm from an incomplete algorithm.
- An exact result from an approximate or incorrect result.
- A valid mathematical transformation from an invalid transformation.
- A necessary condition from a sufficient condition.
- A valid result from an incorrectly classified result.
- An algorithmic failure from a mathematically proven impossibility.
- A correct general solution from one that covers only special cases.

Prefer meaningful defects that could survive ordinary example-based testing.

Do not use the current implementation as the only specification of correct behavior.

## 9. Mutation of Mathematical Preconditions

Pay particular attention to conditions controlling whether mathematical transformations or algorithms are applicable.

Generate meaningful mutations that:

- Weaken required preconditions.
- Strengthen preconditions unnecessarily.
- Remove validity checks.
- Accept mathematically unsupported inputs.
- Reject mathematically valid inputs.
- Confuse necessary and sufficient conditions.
- Ignore assumptions.
- Misclassify mathematical domains.
- Misinterpret degenerate states.
- Select an inappropriate mathematical representation.

Evaluate both soundness and completeness.

A system that returns mathematically invalid results is defective.

A system that unnecessarily rejects valid supported operations may also be defective.

Tests should distinguish between these failure modes.

## 10. Mutation of Algorithm Dispatch and Fallback Logic

Investigate the selection of mathematical algorithms and execution strategies.

Generate mutations that alter:

- Applicability predicates.
- Algorithm priority.
- Dispatch decisions.
- Specialized implementation selection.
- General-purpose implementation selection.
- Fallback activation.
- Failure propagation.
- Early termination.
- Selection based on mathematical structure.

Determine whether tests can detect the selection of an inappropriate implementation.

Distinguish between changes that affect mathematical correctness and changes that affect only performance or resource consumption.

If two alternative execution paths produce equivalent results, investigate whether both are necessary.

Survival of dispatch mutations may reveal unnecessary algorithmic diversity or redundant fallback mechanisms.

Do not automatically conclude that equivalent implementations are redundant: they may have different supported domains, performance guarantees, or resource characteristics.

## 11. Mutation of Expression Representation and Transformation

Investigate the internal representation of mathematical expressions.

Generate mutations targeting:

- Expression construction.
- Operator semantics.
- Operand relationships.
- Structural equality.
- Mathematical equivalence.
- Expression ordering.
- Canonicalization.
- Normalization.
- Variable binding.
- Substitution.
- Recursive traversal.
- Scope handling.
- Intermediate representation conversion.
- Preservation of mathematical meaning.

Test transformations independently of textual formatting.

The test framework must distinguish:

- Structural equality.
- Canonical equality.
- Mathematical equivalence.
- Equivalence under assumptions.
- Equivalence over restricted domains.

Do not assume these concepts are interchangeable.

Investigate whether normalization or simplification masks defective intermediate transformations.

A mathematically valid final result does not necessarily justify an incorrect intermediate representation if that representation violates a required contract.

## 12. Deletion and Redundancy Mutations

Introduce mutations that remove existing computation.

This mutation family is essential for architectural simplification.

Generate valid deletion mutations involving:

- Statements.
- Assignments.
- Function calls.
- Conditional checks.
- Transformation stages.
- Validation stages.
- Intermediate calculations.
- Loops.
- Optional processing phases.
- Fallback mechanisms.

Investigate whether removing the operation changes any required observable behavior.

For surviving deletion mutations, determine whether:

- The operation is dead code.
- The operation is unreachable.
- The result is unused.
- The calculation is repeated elsewhere.
- A subsequent operation overwrites its effects.
- Another processing stage already guarantees the same invariant.
- The operation produces only an incidental representation change.
- The operation is an unnecessary defensive check.
- The operation is necessary but insufficiently tested.
- The operation affects only performance or resource consumption.

A surviving deletion mutation is an investigation opportunity, not automatic permission to remove code.

Require independent mathematical and architectural evidence before deleting production functionality.

Use the results to identify opportunities for reducing production ROM size.

## 13. REPL-Driven Mutation Testing

The REPL is the primary user-facing interface of the system.

Every meaningful mutation should be evaluated through the REPL whenever its affected functionality is exposed through that interface.

Generate separate mutation scores for:

- REPL-driven tests.
- Public API tests.
- Internal unit tests.
- Property-based tests.
- Fuzz-generated tests.
- Combined test execution.

Determine which testing layers detect each mutation.

Identify mutations that:

- Are detected exclusively by internal tests.
- Survive all REPL-driven tests.
- Are detected only by generated inputs.
- Are detected only by direct API calls.
- Are detected only by structural assertions.
- Are not detected by any existing test.

A mutation affecting user-visible mathematical correctness should ideally be detectable through realistic production entry points.

Investigate cases in which internal unit tests detect a mutation but no user-accessible operation can exercise the affected behavior.

Such cases may indicate missing integration, artificial internal states, obsolete functionality, or missing REPL tests.

## 14. Mutation-Guided Mathematical Fuzzing

Integrate mutation testing with mathematical input generation.

Rather than using fuzzing only to maximize source coverage, use it to actively search for inputs that distinguish the original implementation from surviving mutants.

For each surviving mutation:

1. Identify the affected operation and mathematical responsibility.
2. Determine the relevant preconditions.
3. Generate valid candidate mathematical expressions.
4. Execute them against the original and mutated implementations.
5. Compare observable behavior using an appropriate oracle.
6. Search for distinguishing inputs.
7. Minimize successful counterexamples.
8. Reproduce the counterexample deterministically.
9. Convert meaningful counterexamples into regression tests.

Use expression-aware generation and mutation strategies.

Prefer mathematically valid structured expressions over arbitrary random strings.

Explore the mathematical input space by varying:

- Expression structure.
- Parameter relationships.
- Symbolic assumptions.
- Mathematical domains.
- Boundary conditions.
- Degenerate configurations.
- Algorithmic preconditions.
- Composition depth.
- Interactions between supported operations.

Retain inputs that expose meaningful differences.

A newly discovered difference must be independently investigated to determine whether the original implementation or the mutant is correct.

Do not automatically assume that the unmodified implementation is mathematically correct.

## 15. Counterexample Discovery and Minimization

For each detected mathematical defect or surviving mutation with a discovered distinguishing input, minimize the counterexample.

Use structure-aware reduction to simplify:

- Expression size.
- Expression depth.
- Number of mathematical components.
- Number of variables.
- Numeric magnitude.
- Parameter complexity.
- Unnecessary transformations.
- Unnecessary environmental assumptions.

Preserve the property responsible for the failure.

Avoid reducing an expression into a different failure mode.

The minimized counterexample should make the underlying mathematical defect as clear as possible.

Record:

- Original generated input.
- Minimized input.
- Mutation identifier.
- Original behavior.
- Mutated behavior.
- Independently verified expected behavior.
- Relevant mathematical reasoning.
- Execution seed.
- Reproduction command.

Convert useful counterexamples into permanent regression tests.

## 16. Independent Mathematical Oracles

Evaluate the quality and independence of every test oracle.

A test must not automatically accept the output of the original implementation as mathematically correct.

Use appropriate combinations of:

- Independently derived exact results.
- Mathematical identities.
- Mathematical invariants.
- Metamorphic properties.
- Independent algorithms.
- Exhaustive small-domain verification.
- Differential testing against established mathematical systems.
- Independent numerical validation.
- Formal or symbolic reasoning.

Avoid circular verification.

Construct a dependency map between tested algorithms and the operations used to verify them.

Investigate whether the verification mechanism invokes the same defective implementation that it is supposed to validate.

Shared defects can cause incorrect expressions to appear equivalent or incorrect transformations to appear valid.

Use independent verification wherever practical.

When complete symbolic verification is unavailable, combine multiple complementary verification strategies and document their limitations.

Do not equate numerical agreement with mathematical proof.

## 17. Test Oracle Mutation

Evaluate not only production code but also the effectiveness of the mechanisms used to assert correctness.

Perform a separate investigation of test assertions and test oracles.

Identify:

- Assertions that cannot fail.
- Assertions comparing equivalent implementation paths.
- Assertions that ignore significant output components.
- Assertions that verify only structural properties.
- Assertions that verify only mathematical values while ignoring required domains or assumptions.
- Assertions that accept overly broad outcomes.
- Assertions that suppress unexpected errors.
- Assertions that use inappropriate numerical tolerances.
- Assertions that treat unsupported operations as successful computations.

Where useful, perform controlled mutations of the verification infrastructure itself.

Validate the verification infrastructure against independently established incorrect results and intentionally defective transformations.

Keep oracle-testing results separate from conventional production mutation scores.

The objective is to verify that the test framework itself is capable of rejecting mathematically incorrect behavior.

## 18. First-Order and Higher-Order Mutations

Use first-order mutations as the primary repository-wide assessment mechanism.

A first-order mutant should contain one controlled semantic change.

After establishing reliable first-order results, investigate higher-order mutations selectively.

Higher-order mutation testing should target:

- Interacting mathematical defects.
- Defects that mask each other.
- Incorrect assumptions shared across modules.
- Compensating arithmetic errors.
- Coupled algorithm and verification failures.
- Multiple duplicated implementations of the same defective logic.

Do not perform unrestricted combinatorial mutation generation.

Select higher-order mutations based on structural relationships, mathematical dependencies, and prior results.

Where multiple modules implement the same responsibility, investigate correlated mutations representing a shared conceptual defect.

Such mutations can reveal tests that incorrectly rely on agreement between duplicated implementations.

## 19. Mutant Classification

Every generated mutant must receive an explicit classification.

| Classification | Meaning |
|---|---|
| Killed | A reliable test detects a behavioral deviation |
| Survived | Executed but not detected by the test suite |
| Not covered | The mutation site is not executed |
| Compile invalid | The mutation cannot produce a valid executable |
| Proven equivalent | Mathematical or semantic evidence establishes equivalence |
| Suspected equivalent | No difference has been found, but equivalence is not proven |
| Proven unreachable | No supported execution path can reach it |
| Timeout detected | The mutation triggers a reproducible execution timeout |
| Resource failure | The mutation triggers an abnormal resource failure |
| Baseline failure | The affected test also fails without mutation |
| Unstable result | Classification cannot be reproduced reliably |
| Performance-only difference | Required behavior remains correct, but performance changes |
| Undetermined | Available evidence is insufficient |

Keep the classifications distinct.

Compilation failures are not evidence of effective runtime tests.

A mutant that was never executed must not be treated as equivalent.

A mutant that survives testing must not automatically be classified as semantically equivalent.

Equivalent mutants must be justified independently.

## 20. Equivalent Mutant Analysis

Equivalent mutations are a fundamental challenge in mutation testing.

Investigate equivalence using:

- Mathematical identities.
- Established invariants.
- Symbolic reasoning.
- Constraint solving.
- Data-flow analysis.
- Control-flow analysis.
- Independent mathematical proofs.
- Exhaustive verification over finite domains, where applicable.

Determine whether a mutation changes any required observable behavior under supported conditions.

Account for:

- Mathematical result.
- Error behavior.
- Domain assumptions.
- Representation contracts.
- Exactness.
- Termination.
- Documented API behavior.
- Required resource guarantees.

Distinguish between mathematical equivalence and full observational equivalence.

Failure to discover a counterexample is not proof of equivalence.

Classify inconclusive cases as suspected equivalent or undetermined.

Use proven equivalent mutations to identify potentially unnecessary implementation distinctions.

## 21. Root Cause Analysis of Surviving Mutants

Every significant surviving mutant must receive a root-cause investigation.

Determine whether survival is caused by:

- Missing test inputs.
- Insufficient mathematical diversity.
- Missing assertions.
- Weak expected-result verification.
- Circular test oracles.
- Incomplete domain exploration.
- Missing integration.
- Unreachable code.
- Impossible branch conditions.
- Redundant calculations.
- Duplicate processing.
- Equivalent implementations.
- Overwriting of mutated state.
- Normalization masking a defect.
- A downstream algorithm repairing an invalid intermediate state.
- Shared reasoning errors.
- Alternative valid behavior.
- Incomplete specifications.
- Genuine mathematical ambiguity.

Group surviving mutants by root cause rather than treating every survivor as an independent missing test.

Multiple surviving mutants may be resolved by a single stronger mathematical property or a single architectural simplification.

Prefer correcting the underlying test or architectural weakness.

Do not create one narrowly targeted test for every mutant when a general invariant would provide stronger protection.

## 22. Performance and Scalability

Mutation testing can become computationally expensive.

Design the framework for efficient execution without compromising classification integrity.

Investigate:

- Coverage-based test selection.
- Mutation-site indexing.
- Incremental compilation.
- Build artifact reuse.
- Parallel mutant execution.
- Test prioritization.
- Early termination after reliable detection.
- Persistent mutation result caching.
- Mutant deduplication.
- Equivalent-mutant candidate filtering.
- Deterministic mutation sampling.
- Cost-aware mutation scheduling.
- Mutation clustering.
- Incremental analysis of changed production code.

Use baseline coverage to identify tests that execute each mutation site.

Validate optimized test selection against periodic full-suite execution.

Preserve test dependencies, shared state, and process initialization semantics.

Use controlled time and resource budgets.

Do not classify an unexecuted mutant as killed or equivalent merely because the execution budget was exhausted.

Support both:

- Fast incremental mutation testing during normal development.
- Comprehensive repository-wide mutation campaigns.

## 23. Mutation Tooling Strategy

Evaluate the existing build system and compiler infrastructure before selecting implementation tools.

Consider whether conventional mutation tooling can provide:

- C++ AST access.
- Source-level mutation generation.
- Compiler compatibility.
- Coverage integration.
- Incremental execution.
- Test selection.
- Result persistence.
- Custom mutation operators.

Use existing tools where appropriate.

Develop specialized tooling only when necessary to support mathematical semantic mutation, expression-aware generation, invariant-directed mutation, or other project-specific requirements.

Avoid introducing a large custom framework that duplicates mature conventional mutation tooling.

The infrastructure should be extensible enough to support newly discovered mathematical mutation operators without major architectural changes.

## 24. Embedded-System Constraints

The production library targets environments where ROM size is a critical limitation.

Mutation testing infrastructure must not increase production ROM requirements.

Keep mutation generation, instrumentation, mathematical input generation, external reference systems, and test execution infrastructure outside production builds.

Use mutation analysis to identify simplification opportunities, especially:

- Unnecessary production calculations.
- Redundant validation.
- Dead execution paths.
- Equivalent implementations.
- Unnecessary fallback mechanisms.
- Repeated mathematical responsibilities.

Production simplification must preserve mathematical correctness and supported functionality.

Increased CPU usage or RAM consumption may be acceptable when justified by reduced ROM usage and compatible with operational constraints.

Do not use runtime ROM decompression into RAM.

Measure significant production changes using comparable, non-instrumented release builds.

## 25. Mutation Metrics

Report mutation metrics at multiple levels:

- Repository.
- Production module.
- Source file.
- Function.
- Mathematical responsibility.
- Mutation operator family.
- Execution entry point.
- Test category.
- Architectural layer.

At minimum, report:

- Total generated mutants.
- Valid executable mutants.
- Invalid mutants.
- Killed mutants.
- Surviving mutants.
- Uncovered mutants.
- Proven equivalent mutants.
- Suspected equivalent mutants.
- Proven unreachable mutants.
- Timeout mutants.
- Unresolved mutants.
- Mutation execution cost.
- Test detection distribution.

Report multiple complementary mutation scores.

### Raw mutation score

Report the proportion of valid executable mutants detected by tests, including uncovered valid mutants in the denominator.

### Covered-code mutation score

Report mutation effectiveness restricted to mutants whose locations were executed.

### Adjusted mutation score

Exclude only independently justified categories, such as proven equivalent and proven unreachable mutants.

Document the exact formula and exclusions.

Do not silently exclude suspected equivalent or unresolved mutants.

### REPL mutation score

Measure the effectiveness of user-facing mathematical tests independently of internal testing.

### Semantic mutation score

Measure the effectiveness of mathematically specialized mutation operators independently of conventional syntactic mutations.

### Deletion mutation survival rate

Measure how frequently removing existing computation fails to produce a detected behavioral change.

Do not interpret any individual metric in isolation.

## 26. Quality Targets

Use the following as initial aspirational objectives, subject to evidence and repository characteristics:

| Metric | Objective |
|---|---|
| Production modules audited | 100% |
| Significant surviving mutants investigated | 100% |
| Meaningful mutation operator families represented | 100% of discovered applicable families |
| Adjusted mutation score | Approach 95–100% |
| Critical mathematical semantic mutation score | Approach 100% |
| Legitimate uncovered mutation sites | Approach zero |
| Unexplained significant surviving mutants | Zero |
| Confirmed mathematical defects without regression tests | Zero |
| Unjustified retained production code | Zero |

Do not optimize numerical scores at the expense of honest reporting.

A lower mutation score that accurately identifies difficult mathematical weaknesses is more valuable than an artificially inflated mutation score.

## 27. Test Suite Improvement Strategy

Use mutation results to improve the test suite systematically.

Prioritize changes that:

- Verify general mathematical properties.
- Detect entire classes of defects.
- Strengthen independent mathematical oracles.
- Improve domain and boundary exploration.
- Exercise realistic REPL execution.
- Reduce reliance on implementation-specific assertions.
- Detect cross-module inconsistencies.
- Detect invalid internal states before they are masked.
- Reduce duplicative test cases.
- Improve deterministic regression coverage.

After implementing a new test, determine which previously surviving mutants it detects.

Measure the marginal verification value of new tests.

A small number of well-designed mathematical properties may be more valuable than hundreds of narrow example-based tests.

## 28. Continuous Integration

Design practical mutation testing integration for ongoing development.

Where compatible with the repository infrastructure, support:

- Mutation testing of modified production files.
- Mutation testing of affected mathematical responsibilities.
- Persistent historical mutation results.
- Detection of mutation score regressions.
- Detection of newly surviving mutants.
- Periodic comprehensive mutation campaigns.
- Regression tracking by mutation operator family.
- REPL-driven mutation testing.
- Reproducible counterexample generation.

Avoid running prohibitively expensive full-repository campaigns for every small source change.

Use fast incremental campaigns for normal development and more comprehensive campaigns at appropriate intervals.

Store mutation results in machine-readable form for automated analysis.

## 29. Execution Plan

### Phase 1 — Discovery and baseline

Explore the repository, evaluate existing infrastructure, and establish reproducible test and coverage baselines.

### Phase 2 — Conventional mutation testing

Introduce or extend conventional source-level mutation operators and establish initial mutation scores.

### Phase 3 — Semantic mutation discovery

Identify mathematical invariants, algorithm contracts, representation guarantees, and specialized mutation opportunities.

### Phase 4 — Mathematical mutation implementation

Implement domain-aware, invariant-directed, algorithm-specific, dispatch, representation, and deletion mutations.

### Phase 5 — Repository-wide execution

Execute mutation campaigns across all production modules.

Classify every mutant accurately.

### Phase 6 — Survivor investigation

Perform root-cause analysis of surviving mutants, uncovered mutants, and equivalent-mutant candidates.

### Phase 7 — Mutation-guided fuzzing

Generate and minimize distinguishing mathematical counterexamples.

### Phase 8 — Test and architectural improvement

Strengthen tests, repair mathematical defects, and simplify unnecessary production logic when justified.

### Phase 9 — Validation

Rerun mutation campaigns, conventional coverage, regression tests, and production binary-size measurements.

### Phase 10 — Iteration

Repeat until significant remaining survivors and uncovered regions are explicitly understood.

Do not modify or commit mutated production implementations as permanent changes.

Only verified defect corrections, justified simplifications, testing improvements, and testing infrastructure should become permanent repository changes.

## 30. Mandatory Deliverables

### MUTATION_TESTING_ARCHITECTURE.md

Document:

- Framework architecture.
- Tool selection.
- Mutation generation strategy.
- Mathematical semantic mutation strategy.
- Execution strategy.
- Test selection.
- Oracle strategy.
- Performance and scalability considerations.
- Reproduction instructions.

### MUTATION_OPERATOR_CATALOG.md

Document every implemented mutation operator family.

For each operator, include:

- Identifier.
- Applicable mathematical responsibilities.
- Transformation semantics.
- Validity constraints.
- Expected defect classes.
- Generation strategy.
- Known limitations.
- Duplicate-generation prevention.

### MUTATION_BASELINE.md

Document:

- Original test results.
- Original coverage.
- Initial mutation measurements.
- Mutation score definitions.
- Build configuration.
- Execution environment.
- Known baseline limitations.

### SURVIVING_MUTANTS_ANALYSIS.md

For each significant surviving mutant, document:

- Mutation identifier.
- Source location.
- Original behavior.
- Mutated behavior.
- Coverage status.
- Tests executed.
- Mathematical responsibility.
- Root-cause classification.
- Equivalence evidence, if applicable.
- Recommended action.
- Verification strategy.
- Remaining uncertainty.

### MATHEMATICAL_COUNTEREXAMPLES.md

Document:

- Original generated expressions.
- Minimized counterexamples.
- Independently verified expected results.
- Discovered mathematical defects.
- Relevant assumptions and domains.
- Reproduction commands.
- Associated regression tests.

### MUTATION_SIMPLIFICATION_OPPORTUNITIES.md

Document:

- Surviving deletion mutations.
- Equivalent execution paths.
- Unnecessary calculations.
- Redundant validation.
- Unreachable logic.
- Obsolete mathematical implementations.
- Supporting evidence.
- Proposed simplifications.
- Potential ROM impact.
- Associated risks.

### MUTATION_AUDIT_MATRIX.md

Include every production source file.

Record:

- Applicable mutation families.
- Generated mutants.
- Executable mutants.
- Killed mutants.
- Surviving mutants.
- Uncovered mutants.
- Equivalent mutants.
- REPL detection results.
- Semantic mutation results.
- Investigation status.
- Remaining uncertainties.

### Machine-readable mutation results

Provide a structured result format suitable for automated processing.

Each mutation record should include:

- Stable mutation identifier.
- Repository revision.
- Source location.
- Mutation operator.
- Original source representation.
- Mutated source representation.
- Build result.
- Executed tests.
- Detecting tests.
- Execution duration.
- Coverage status.
- Classification.
- Root-cause information.
- Counterexample references.
- Reproduction information.

### FINAL_MUTATION_VALIDATION_REPORT.md

Provide a complete before-and-after assessment of:

- Conventional coverage.
- Mutation scores.
- Mathematical semantic mutation scores.
- REPL mutation scores.
- Test oracle effectiveness.
- Significant surviving mutants.
- Newly discovered mathematical defects.
- Regression tests added.
- Dead code removed.
- Redundant logic consolidated.
- Production ROM size.
- Test execution cost.
- Remaining limitations.

## 31. Investigation Integrity and Anti-Bias Requirements

Do not limit the investigation to examples contained in existing tests or previously reported defects.

Do not assume that existing production behavior is mathematically correct.

Do not assume that existing assertions are reliable.

Do not assume that surviving mutants are equivalent.

Do not assume that all detected behavioral changes are mathematical defects.

Do not artificially improve mutation scores through unjustified exclusions.

Do not generate large quantities of trivial mutants merely to increase the number of killed mutants.

Do not prioritize mutation count over semantic diversity.

Do not stop after discovering a predetermined number of weaknesses.

Do not preserve unnecessary production code merely because it is directly tested.

Do not delete required production code merely because deletion mutations survive.

Every production source file must be investigated.

The scope of the investigation must be derived from the repository itself.

Clearly separate verified findings, mathematical proofs, experimentally supported conclusions, hypotheses, and unresolved questions.

## 32. Definition of Done

The task is complete when:

- Every production module has been evaluated.
- Conventional and mathematical mutation strategies are implemented.
- Mutation results are reproducible.
- The effectiveness of existing tests is quantified.
- REPL-driven mutation detection is independently measured.
- Significant mathematical mutation families are exercised.
- Meaningful surviving mutants are investigated.
- Equivalent and unreachable mutants are justified.
- Weak mathematical oracles are identified and improved.
- Confirmed mathematical defects have permanent regression tests.
- Unnecessary production logic discovered through mutation analysis is evaluated for simplification.
- Production behavior and ROM constraints remain satisfied.
- Remaining limitations are explicitly documented.
- The infrastructure can be used continuously as the system evolves.

The objective is not to kill the largest possible number of mutants.

The objective is to determine whether the Computer Algebra System can reliably distinguish correct mathematical computation from plausible incorrect mathematical computation.

**A mathematical implementation should not be trusted merely because it passes its tests. Its tests must demonstrate the ability to detect meaningful mathematical defects.**
