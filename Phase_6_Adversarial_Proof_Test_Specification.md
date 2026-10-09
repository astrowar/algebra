# Phase 6 — Adversarial Proof, Certificate, and Budget Test Specification

**Project:** `algebra` (C++20)  
**Scope:** Equality Engine, Phases 1–6  
**Document type:** Aggressive acceptance and property-based test specification  
**Status:** Proposed tests; **not** a claim that they already pass.

## 1. Purpose

The goal is to test the **trust boundary** between the equality solver and the proof verifier, rather than merely check that simple equalities return `Equal`. A proof certificate must be rejected if it is incomplete, manipulated, dependent on unstated assumptions, relies on invalid arithmetic, or claims more than the verified evidence establishes.

The existing public concepts are `Expr`, `NumValue`, `EqualityContext`, `EqualityOptions`, `EqualityStatus`, `ProofMethod`, `DomainPolicy`, and `check_equality`. Exact Phase 6 certificate names, serialization formats and budget option names are **not established by the supplied README**. The abstract test operations `prove`, `verify`, `mutate`, `serialize`, and `replay` below are test-harness adapters to the *actual* Phase 6 API, not prescribed API names.

### Mandatory invariants

1. **Soundness:** A certificate accepted as `Equal` entails equality under the specified context, semantics, and domain policy.
2. **Independent verification:** Verification must not trust the result, method, or claims embedded in the certificate; it checks the evidence.
3. **Context binding:** Every proof is tied to the assumptions, numeric semantics, function registry, and domain policy under which it was generated.
4. **Original domains:** Algebraic cancellation must never silently erase restrictions of the original ASTs.
5. **Exactness:** Approximate samples do not constitute exact equality proofs. Floating-point arithmetic is not silently promoted to exact mathematics.
6. **Unknown is safe:** Unsupported tasks and exhausted budgets must not be reported as `Equal` or `NotEqual` without independently verified evidence.
7. **Resource limits:** Budgets bound proof search, normalization, certificate production, and independent verification. A limit failure must be distinguishable from a mathematical disproof.
8. **Determinism:** Under a fixed policy and stable traversal order, the same query and budget produce the same outcome and canonical certificate representation, where deterministic output is part of the contract.

## 2. Result terminology

| Label | Meaning |
|---|---|
| `E` | `Equal` **with independently accepted proof** |
| `N` | `NotEqual` **with independently accepted counterexample or domain witness** |
| `U` | `Unknown` / unsupported / budget exhausted; never a fabricated mathematical conclusion |
| `R` | Certificate **rejected** by the independent verifier |
| `A` | Certificate **accepted** by the independent verifier |
| `C` | Result is **conditional** on assumptions or `CommonDomain` restrictions |

An algorithm may return `U` where it lacks the required capability. Cases marked **mandatory** require a decisive outcome only if the implemented Phase 6 contract explicitly supports the referenced proof method. Others verify conservative behavior (`U` is acceptable, false proofs are not).

## 3. Test harness expectations

For every positive test:

```text
result = prove(left, right, context, policy, budget)
assert result.status == expected                 // where required
assert result.evidence is present                // for decisive outcomes
assert verify(left, right, context, policy, result.evidence) == Accepted
```

For every mutation test:

```text
valid = obtain_a_valid_certificate(seed_case)
mutated = mutate(valid, specified_field)
assert verify(seed_case.query, mutated) == Rejected
```

Important: `verify` must take the original query and trusted context/policies **from the caller**, not derive them exclusively from the untrusted certificate. If only a single certificate parameter is exposed, the verifier must validate the externally supplied expected query fingerprint before acceptance.

## 4. Core proof soundness (PS)

| ID | Query / setup | Expected | Target |
|---|---|---|---|
| PS-01 | `x+y` vs `y+x` | E/A | Canonical commutativity, recorded operands |
| PS-02 | `(x+y)+z` vs `z+(y+x)` | E/A | Canonical associativity |
| PS-03 | `(x+1)^2` vs `x^2+2*x+1` | E/A | Exact polynomial coefficient proof |
| PS-04 | `(x+y)*(x-y)` vs `x^2-y^2` | E/A | Multivariate polynomial proof |
| PS-05 | `x*(y+z)` vs `x*y+x*z` | E/A | Distribution through polynomial tier |
| PS-06 | `1/3+1/6` vs `1/2` | E/A | Rational exactness |
| PS-07 | `x^2+1` vs `x^2+2` | N/A | Nonzero exact value witness |
| PS-08 | `x^2` vs `x` with `x>0` | N/A | Witness must satisfy `x>0` and avoid `x=1` |
| PS-09 | `x+y` vs `x+z` | N/A | Every free variable assigned in witness |
| PS-10 | `f(x)` vs `g(x)` with no registered semantics | U | Unknown functions cannot be disproved by arbitrary evaluations |
| PS-11 | `x^100000` vs `x^99999`, tiny complexity budget | U | Limit must not yield unsound answer |
| PS-12 | `0*(1/x)` vs `0`, `SameDomain` | N if domain witness available; else U | Domain hole at `x=0` cannot disappear |
| PS-13 | `0*(1/x)` vs `0`, `CommonDomain` | E/C if provable; else U | Shared-domain semantics and conditions |
| PS-14 | `x/x` vs `1`, `SameDomain` | N/A | `x=0` domain counterexample |
| PS-15 | `x/x` vs `1`, `CommonDomain` | E/C | Rational proof with `x != 0` |
| PS-16 | `(x^2-1)/(x-1)` vs `x+1`, `SameDomain` | N/A | Original-domain difference at `x=1` |
| PS-17 | Same query with `CommonDomain` | E/C | Cross-product proof; `x != 1` |
| PS-18 | Same query with context assumption `x != 1`, `SameDomain` | E/A | Domain difference removed by trusted context |
| PS-19 | `1/x^2` vs `x^-2` | E only if domains and exponent semantics proved; otherwise U | Do not infer from inability to find witness |
| PS-20 | `sqrt(x^2)` vs `abs(x)` over reals | E only if identity and guards established; otherwise U | Sign reasoning |
| PS-21 | `sqrt(x^2)` vs `x`, unrestricted real x | N with verified negative witness, if supported; else U | Conditional identity must not be universalized |
| PS-22 | Same query with context `x>=0` | E only with validated sign derivation; else U | Context-based rewrite justification |
| PS-23 | `log(x*y)` vs `log(x)+log(y)`, real functions, `x>0,y>0` | E if both rule and guards are supported; else U | Condition-dependent rule |
| PS-24 | Same log query with unrestricted x,y, `SameDomain` | N with negative-negative domain witness if supported; else U | `log(x*y)` may exist when each `log` does not |
| PS-25 | `sin(x)^2` vs `1-cos(x)^2` | E **only if** pitagorean identity supported; otherwise U | Do not invent future proof functionality |
| PS-26 | `sin(2*x)*cos(2*x)` vs `sin(x)/2` | N if exact counterexample can be certified; otherwise U | False identity; `x=pi/2` is a mathematical counterexample but may exceed rational-witness grammar |

**Domain conventions:** PS-12/13 presume strict evaluation, where `0*(undefined)` is undefined; PS-20–24 presume real-valued principal `sqrt` and natural logarithm.

## 5. Certificate tampering (CT)

**Seed certificates:** PS-03 (polynomial), PS-15 (rational common-domain), PS-16 (domain witness), PS-22 or PS-23 (elementary conditional rule, if implemented). The verifier must reject mutated certificates even if their displayed text looks plausible.

| ID | Mutation | Expected |
|---|---|---|
| CT-01 | Replace final `Equal` claim with `NotEqual` without changing evidence | R |
| CT-02 | Replace final `NotEqual` claim with `Equal` | R |
| CT-03 | Change left root expression after certificate creation | R |
| CT-04 | Change right root expression after certificate creation | R |
| CT-05 | Change `SameDomain` to `CommonDomain` in certificate metadata only | R |
| CT-06 | Change externally supplied trusted policy while reusing certificate | R or re-verification against new policy (must not blindly accept) |
| CT-07 | Change context from `x>0` to unrestricted | R unless re-verified and still valid |
| CT-08 | Change function definition/registry while keeping function name | R or complete re-verification |
| CT-09 | Change exact arithmetic policy to IEEE 754 | R or complete re-verification |
| CT-10 | Alter one polynomial coefficient `2` → `3` | R |
| CT-11 | Drop one polynomial monomial entry | R |
| CT-12 | Insert an extra zero/nonzero monomial that changes proof meaning | R |
| CT-13 | Flip sign of rational numerator | R |
| CT-14 | Set rational denominator to zero | R |
| CT-15 | Swap a numerator and denominator | R |
| CT-16 | Delete a nonzero-domain guard from the original expression | R |
| CT-17 | Supply a domain witness where *both* original expressions are defined | R |
| CT-18 | Supply a value witness at a point outside the common domain | R |
| CT-19 | Supply a valuation violating `x>0` or `x!=1` | R |
| CT-20 | Supply a witness where both sides evaluate equally | R |
| CT-21 | Corrupt one rewrite step while leaving final expression unchanged | R |
| CT-22 | Insert an unrecognized rule identifier in a step | R |
| CT-23 | Use a known rule with mismatched metavariable binding | R |
| CT-24 | Omit the guard justification required by `log(a*b)` or `sqrt` rule | R |
| CT-25 | Reorder steps so input/output chains no longer connect | R |
| CT-26 | Delete a step required to connect start and end | R |
| CT-27 | Append a false step after an otherwise correct proof | R |
| CT-28 | Change proof method tag only (Polynomial → Structural) | R unless verifier independently validates claimed method |
| CT-29 | Truncate serialized certificate at every byte position | R or parse failure, never crash |
| CT-30 | Introduce duplicate conflicting keys/fields in serialized certificate | R |
| CT-31 | Change proof schema/version field to unsupported version | R |
| CT-32 | Replay a valid certificate against a different expression of same printed length | R |

**Verifier hard rule:** Checking a certificate hash alone is not mathematical verification. A signature/hash can protect transport integrity but cannot replace semantic checks.

## 6. Counterexample adversarial testing (CW)

| ID | Query / witness modification | Expected |
|---|---|---|
| CW-01 | `x^2 != x`; witness `x=0` | R (values equal) |
| CW-02 | `x^2 != x`; witness `x=1` | R (values equal) |
| CW-03 | `x^2 != x`; witness `x=2` | A (`4 != 2`) |
| CW-04 | `1/x != 1`; value witness `x=0` | R (outside left domain) |
| CW-05 | `1/x != 1`; domain witness `x=0`, `SameDomain` | A (domain mismatch) |
| CW-06 | Same domain witness under `CommonDomain` | R (not a common-domain value disproof) |
| CW-07 | `(x^2-1)/(x-1)` vs `x+1`, witness `x=1` as **value** witness | R |
| CW-08 | Same query, witness `x=1` as **domain** witness, `SameDomain` | A |
| CW-09 | Value witness with missing `y` in a comparison involving `x,y` | R |
| CW-10 | Value witness with `Real` approximation to an exact rational root | R unless certified exact semantics supports it |
| CW-11 | Context `x>0`, witness `x=-1` | R |
| CW-12 | Witness at `x=0` for `log(x)` under real natural-log semantics | R for value witness |
| CW-13 | `x+y` vs `y+x`, any exact valuation claiming difference | R |
| CW-14 | `1/0` vs `1`, empty left domain: valid domain difference if unrestricted | A for a domain mismatch certificate, not a value certificate |

## 7. Budget and interruption stress (BG)

Each test must monitor **both time and memory** externally where feasible. Budgets should be specified in platform-independent resource units (nodes, steps, comparisons, trace bytes) rather than relying only on wall-clock timing.

| ID | Setup | Expected |
|---|---|---|
| BG-01 | Zero proof-step budget for nonstructural proof | U or contract-defined budget result; no unchecked E/N |
| BG-02 | Structural identity with zero search budget | E only if cheap structural tier is permitted by contract |
| BG-03 | One step below required rewrite count | U; no partial proof accepted as complete |
| BG-04 | Exact boundary: budget equals required steps | Same answer as unlimited, if counting policy says inclusive |
| BG-05 | Very small trace-size cap | Valid truncated **explanation** may be allowed; never truncated certificate accepted as complete |
| BG-06 | Tiny AST-node cap with `(x+1)^1000` | U, no explosive expansion |
| BG-07 | Deeply nested `-(-(...x...))` | Controlled result/limit; no uncontrolled stack overflow |
| BG-08 | `((x+y)*(x-y))^100` with small polynomial term cap | U, no unchecked expansion |
| BG-09 | Repeated common subtrees in `f(f(...f(x)))` | Bounded performance and memory |
| BG-10 | Resource budget consumed during **verification**, not proof generation | Verification reports incomplete/rejected, never A without all required checks |
| BG-11 | Cancel execution at each proof stage | U/cancelled unless a fully verified decisive result was already finalized |
| BG-12 | Repeated 10,000 low-budget queries | No accumulated state growth beyond documented caches |
| BG-13 | Simultaneous independent queries with different budgets | No cross-request budget contamination |
| BG-14 | Proof generation reaches max bytes exactly | Deterministic boundary behavior |
| BG-15 | Budget error changes diagnostic but not mathematical conclusion | Status must not silently change to `NotEqual` |
| BG-16 | Proof trace disabled, certificate enabled | Full verifiable certificate still produced if separate outputs are supported |
| BG-17 | Certificate disabled, explanation enabled | Explanation must not be labeled a verified certificate |
| BG-18 | Malformed serialized length/count claims | Parser/verifier rejects before allocating unreasonable memory |

## 8. Numeric-semantic attacks (NS)

| ID | Setup | Expected |
|---|---|---|
| NS-01 | `(1e100 + -1e100) + 1` vs `1e100 + (-1e100 + 1)` with IEEE 754 semantics | No AC equality proof based solely on real-number associativity |
| NS-02 | `x+y` vs `y+x` with IEEE 754 contract disallowing exact canonical tier | U unless structural identity or permitted IEEE-specific proof establishes it |
| NS-03 | `x/3*3` vs `x` under exact rational arithmetic and common valid domain | E if rational normalization supports; otherwise U |
| NS-04 | Exact rational `1/3+1/6` vs `1/2` | E/A |
| NS-05 | Same identity with decimal Real approximations | Do not attach an exact rational certificate to approximate evaluation |
| NS-06 | `0^0` convention enabled | Proof explicitly records convention; reject certificate under differing convention |
| NS-07 | Overflow in `int64_t` coefficients | U / checked error, never wraparound-based E/N |
| NS-08 | Rational numerator/denominator overflow during cross products | U / checked error |
| NS-09 | Division by zero in proof replay | Reject/undefined, not undefined behavior |
| NS-10 | Floating `NaN` or infinity in injected serialized number | Reject unless explicitly supported by numeric/context semantics |

## 9. Context and policy binding (CP)

| ID | Setup | Expected |
|---|---|---|
| CP-01 | `x>0`: derive `abs(x)=x`; replay unrestricted | R or full re-proof; never reuse blindly |
| CP-02 | `x<0`: derive `abs(x)=-x`; replay with `x>0` | R |
| CP-03 | `x>=0`: assert `x>0` as unsupported implication | R |
| CP-04 | `x!=0`: accept `x/x=1` on SameDomain if proved; replay no assumptions | R or downgrade |
| CP-05 | Change `log` argument domain Positive → Any | Re-verification required |
| CP-06 | Inconsistent `x>0 && x<0` | U/rejected context, even on structurally identical terms |
| CP-07 | Identical assumptions inserted in different order | Same semantic proof outcome; stable context identifier if normalized identity promised |
| CP-08 | Duplicate assumptions | Same meaning; must not lead to fabricated new inference |
| CP-09 | Different free-variable registry / interpretation | Re-verification required |
| CP-10 | Change `SameDomain` to `CommonDomain` for cancellation | Cannot reuse SameDomain disproof as CommonDomain disproof |
| CP-11 | Reuse `CommonDomain` equality as `SameDomain` equality without domain proof | R |
| CP-12 | Domain restriction proven by witness on one side only | Witness must establish other side is defined |

## 10. Metamorphic and property-based tests (MT)

These tests generate many cases and are often more effective than manually enumerating identities. Record and minimize every failure seed.

| ID | Generator and metamorphic property | Safety condition |
|---|---|---|
| MT-01 | Generate exact polynomials `P`; compare `P` vs shuffled/reparenthesized `P` | Exact arithmetic |
| MT-02 | Generate `P,Q`; compare `P+Q` with `Q+P` | Exact arithmetic |
| MT-03 | Generate `P,Q,R`; compare `P*(Q+R)` with `P*Q+P*R` | Exact arithmetic |
| MT-04 | Generate `P`; compare `P` with `P+0`, `1*P`, `-(-P)` | Preserve original domains |
| MT-05 | Generate `P,Q` with nonzero `Q` guards; compare `(P*Q)/Q` to `P` | CommonDomain; SameDomain only if context entails `Q!=0` |
| MT-06 | Random nonzero rational multipliers `c`; compare `P/Q` vs `(c*P)/(c*Q)` | Original-domain guards retained |
| MT-07 | Generate polynomial `P`; prove `P==P`; then alter one nonzero coefficient | After mutation: find witness N if supported; otherwise U |
| MT-08 | Generate positive-context `u`; apply `sqrt(u)^2 ↔ u` | Guard proof must be recorded |
| MT-09 | Generate mixed expressions with unknown `f`; reordering its **arguments** must not prove equality | Only AC arithmetic ops commute |
| MT-10 | Prove `A=B`; swap operands | Equality symmetric (including domain policy) |
| MT-11 | Prove `A=B` and `B=C`; test `A=C` | Logically valid, but solver may return U if capability/budget insufficient |
| MT-12 | Re-run same query 100 times | Stable result; deterministic certificate if documented |
| MT-13 | Serialize → deserialize → verify | Same accepted validity and trusted binding |
| MT-14 | Serialize → flip one random byte → deserialize/verify | Must not crash; reject if semantics/evidence changed |
| MT-15 | For every accepted `NotEqual` witness, independently reevaluate original ASTs | It must certify value difference or domain mismatch |
| MT-16 | For every accepted `Equal` certificate, independently replay every step | No unchecked inference |
| MT-17 | Reduce budgets monotonically | An unsupported/truncated search cannot create an unsound E/N |
| MT-18 | Generate nested divisions; compare optimized and unoptimized AST semantics | Cancellation must not erase holes |
| MT-19 | Rename all free variables bijectively in both expressions and context | Proof status preserved (modulo resource limits) |
| MT-20 | Run certified proofs with proofs disabled in result presentation | Mathematical outcome same unless proof production itself is required by policy |

### Suggested generators

- Exact leaf values: `{-3,-2,-1,0,1,2,3,1/2,-2/3}`.
- Variables: `{x,y,z}`; unknown functions: `{f,g}`.
- Operators: `Neg,Add,Sub,Mul,Div,Pow` with nonnegative small integer exponents.
- Elementary operations: `sqrt`, `abs`, `log`, `exp`, `sin`, `cos` where supported.
- AST depth: `0–8` normally; `100–10,000` only for explicit budget/depth tests.
- Guard-aware denominator generator that sometimes deliberately produces zeros.
- Failure shrinking: remove subtrees, reduce exponent, reduce coefficients, reduce variable count, minimize assumption set.

**Do not use random floating-point sampling as the oracle for universal equality.** It can be useful for generating candidate counterexamples but cannot certify all-point equivalence.

## 11. Regression matrix by proof method (RM)

For each supported `ProofMethod`, verify at least:

1. A valid `Equal` proof.
2. A valid `NotEqual` disproof, when applicable.
3. A corrupted evidence payload rejected by verifier.
4. A changed context or policy rejected or independently re-verified.
5. A budget exhaustion in proof generation.
6. A budget exhaustion in certificate verification.
7. A round-trip serialized certificate, if serialization exists.
8. A deterministic replay with fixed configuration.

Recommended seeds:

| Proof method | Equal seed | NotEqual seed |
|---|---|---|
| Structural | `x+1` vs `x+1` | N/A; structural mismatch is not a disproof |
| Canonical | `x+y` vs `y+x` | N/A; canonical mismatch is not a disproof |
| DomainWitness | N/A | `x/x` vs `1`, SameDomain |
| Polynomial | `(x+1)^2` vs `x^2+2*x+1` | `x^2` vs `x` |
| Rational | `(x^2-1)/(x-1)` vs `x+1`, CommonDomain | `1/x` vs `2/x` on nonzero common domain |
| ElementaryIdentity | `sqrt(x)^2` vs `x`, context `x>=0` | `abs(x)` vs `x`, context `x<0`, with verified negative witness |

## 12. Performance and security objectives

Avoid fixed runtime thresholds as universal pass/fail criteria. Instead:

- Compare time and peak memory **against the prior successful baseline** on the same machine, compiler and build mode.
- Require bounded memory consumption on maliciously nested ASTs and serialized inputs.
- Verify that verifier runtime grows with certificate size and verification complexity, not with unrestricted solver search.
- Test both `Debug` and sanitizer-enabled builds (`ASan`, `UBSan`), and a release-like build with tests enabled.
- Fuzz parser, certificate deserializer and verifier separately. A parser rejection must never become an accepted proof.
- Persist failing seeds and minimized certificates in the regression suite.

## 13. Execution plan

### Wave A — Fast correctness gate

Run PS-01–19, CT-01–20, CW-01–14, CP-01–12. Gate merges on any false `Equal`/`NotEqual`, unverified decisive certificate, or crash.

### Wave B — Proof-trace and tampering gate

Run CT-21–32 and RM for every implemented method. Validate that *display-only explanations* cannot be mistaken for replayable certificates.

### Wave C — Budget and numeric stress

Run BG-01–18 and NS-01–10 with strict CI resource limits and instrumented builds. Treat unexpected out-of-memory termination or process crashes as failures.

### Wave D — Property and differential testing

Run MT-01–20 with reproducible random seeds. Use an independent exact polynomial/rational evaluator for differential checks. A second CAS can be a discovery aid but must not replace proof verification.

## 14. Exit criteria

Phase 6 can be considered adversarially validated when:

- Every decisive result that **claims** to have a proof/counterexample has independently accepted evidence.
- Every deliberately corrupted certificate is rejected or fully re-verified under trusted inputs.
- No context, policy, domain or numeric-mode change can silently validate an unrelated certificate.
- Budget exhaustion and malformed input never create a false mathematical conclusion.
- Known out-of-domain witnesses are rejected, and valid witnesses are independently reevaluated.
- Property-based failures are minimized, reproducible, and included in the deterministic regression suite.
- The full test suite passes under at least one sanitizer-enabled configuration.

## Appendix A — Recommended test result fields

Use whatever API the Phase 6 implementation exposes. For diagnostics, capture:

```text
case_id
input_A, input_B
context_id, domain_policy, arithmetic_semantics
status, proof_method
certificate_present, certificate_version
verifier_status, verifier_diagnostic
counterexample, domain_conditions
budget_limits, budget_consumption, termination_reason
ast_node_count, trace_step_count, certificate_bytes
seed, elapsed_time, peak_memory
```

## Appendix B — Critical anti-patterns

- **Never** infer `NotEqual` from the absence of a successful simplification or proof.
- **Never** accept a counterexample that violates the trusted context or has an undefined value when a **value** witness is claimed.
- **Never** accept cross-multiplication as a `SameDomain` proof without original-domain equivalence.
- **Never** accept a conditional elementary rewrite without checking the necessary guard.
- **Never** treat a trace of human-readable strings as a mechanically checked proof certificate.
- **Never** use certificate size limits as a reason to silently omit mandatory proof steps.
- **Never** allow a hash or the solver's own `Equal` flag to substitute for independent mathematical verification.
