# Phase 6 — Proof Traces, Verification, and Resource Budgets

**Project:** `algebra` — C++20 symbolic algebra library  
**Document type:** Technical design and acceptance specification  
**Status:** Proposed Phase 6; not a claim that these interfaces are implemented  
**Prerequisites:** Equality Engine Phases 1–5, `Expr`, `NumValue`, `canonicalize`, domain analysis, exact polynomial and rational forms, elementary normalizer  
**Primary objective:** Make equality decisions explainable, reproducible, auditable, and resource-bounded without changing their mathematical meaning.

---

## 1. Executive summary

The current equality engine answers whether two expressions are equivalent under a mathematical context and a domain policy. It has three outcomes:

- **`Equal`** — the engine has established the required equivalence.
- **`NotEqual`** — the engine has established a mismatch, possibly using a verified valuation.
- **`Unknown`** — no sound conclusion was reached with the available methods and resources.

Phases 1–5 cover structural and canonical comparison, original-domain analysis, exact polynomial equality, exact rational-function equality, and bounded elementary-function rewriting. Phase 6 adds two closely related capabilities:

1. **Proof traces and proof evidence:** explain *why* a decision was reached, identify the exact method used, and optionally produce a replayable certificate checked independently of the decision path.
2. **Resource budgets:** bound the work performed by every proof tier, record what was consumed, and distinguish mathematical uncertainty from resource exhaustion.

Phase 6 is **not** a new theorem prover. It does not require e-graphs, AC-pattern matching, automated rule derivation, unrestricted trig identities, general equation solving, or symbolic integration.

### Central design principle

> A proof trace must record evidence that actually justified a result. It must never invent a sequence of rewrites after the fact simply because the engine returned `Equal`.

---

## 2. Current library architecture and compatibility

The README describes a **non-templated** move-only `algebra::Expr` tree. Each `Number` leaf holds a `NumValue`, which may be `Int` (`int64_t`), exact `Rational`, or `Real` (`double`). The parser, canonicalizer, and equality API operate on this common representation.

Relevant existing components:

| Existing area | Current role | Phase 6 integration |
|---|---|---|
| `expr.hpp` | Owns expression nodes, evaluation, and printing | Stable expression snapshots / references |
| `parser.hpp` | Parses the input expressions | Original query provenance |
| `canonicalize.hpp` | Deterministic, idempotent AC structural normalization | Canonicalization evidence |
| `matching.hpp` | Strict structural matching with metavariables | May identify local rule bindings; no new matcher required |
| `domain.hpp` | Original-domain guards and verified domain witnesses | Domain claims and witness evidence |
| `polynomial.hpp` | Exact polynomial representation and value witnesses | Polynomial certificates |
| `rational.hpp` | Exact rational-function extraction and value witnesses | Cross-product certificates |
| `elementary.hpp` | Sign-aware rules with a bounded normalizer | Rule applications and their side conditions |
| `equality.hpp` | Context, policies, tiers, result, and decision pipeline | Recorder + shared budgets + result metadata |
| `derivative.hpp` | Symbolic differentiation | Not part of Phase 6 equality proofs |

Preserve the existing public behavior of `check_equality(a, b, context, options)`, `equals(...)`, `EqualityStatus`, `ProofMethod`, `DomainPolicy`, and `ProofTier`. Add optional evidence rather than forcing all clients to allocate full traces.

The README already mentions elementary limits such as `max_rewrite_steps` and `max_ast_nodes`. Phase 6 should **unify and document** this behavior across tiers instead of introducing unrelated limits with inconsistent accounting.

### Compatibility invariants

1. Existing results without tracing enabled must retain their semantics.
2. A disabled proof tier must remain disabled even if a recorded certificate would have used it.
3. `max_tier` remains an **upper bound** on enabled reasoning methods.
4. A diagnostic, a method label, or a successful numerical experiment is **not** automatically a proof certificate.
5. New tracing must not turn a previously `Unknown` case into `Equal` unless a supported proof method genuinely proves it.
6. Original-domain constraints must survive every normalization, extraction, and replay step.

---

## 3. Definitions: explanation, trace, certificate, and verification

These concepts should be kept distinct.

| Concept | Meaning | Guarantees |
|---|---|---|
| **Diagnostic** | Human-readable reason for an outcome | Informational only |
| **Explanation** | Concise, human-oriented summary of the decisive method | Useful for users; may omit internal steps |
| **Execution trace** | Ordered log of the operations actually performed | Audit/debugging; not inherently a formal proof |
| **Proof certificate** | Structured evidence sufficient to check a stated conclusion | Can be independently validated when a checker supports its rule set |
| **Certificate verification** | Replay or checking of the certificate against the original query | Produces a separate verified/rejected/unsupported outcome |

A detailed execution trace is *not necessarily* a valid certificate. For example, logging that the polynomial tier returned `Equal` does not establish that the extracted coefficient map was correct.

### Recommended evidence modes

- **Off:** do not retain a trace; keep the current result and compact diagnostics.
- **Summary:** method, assumptions, domain policy, key conditions, counts, and optional witness.
- **Detailed:** ordered events suitable for debugging and a readable explanation.
- **Certified:** a replayable artifact must be produced and verified for decisive outcomes.

In **Certified** mode, define the requested guarantee explicitly. If a proof method has no certificate checker yet, it must not be presented as *certified*. Either return `Unknown` with a `verification_unsupported` reason (strict certified contract) or return the decision with evidence explicitly marked *unverified* (non-strict contract). Do not silently relabel a summary as a verified proof.

---

## 4. Mathematical contract of the equality engine

Let the context define an admissible universe of variable assignments `U`. Let `Dom(A)` and `Dom(B)` mean the domains of the **original** input expression trees, restricted to `U`.

### 4.1 `SameDomain` (default)

`Equal` means:

1. `Dom(A)` and `Dom(B)` are the same within `U`.
2. The two expressions evaluate to the same value at every assignment in that domain.

A *verified domain mismatch* is enough for `NotEqual` even when the expressions agree wherever both are defined.

### 4.2 `CommonDomain`

`Equal` means that values agree at every assignment in `Dom(A) ∩ Dom(B) ∩ U`, subject to the existing library policy for an empty or unproven-nonempty intersection.

The proof should state the common-domain conditions, not merely print `Equal`.

### 4.3 Consequence for proof traces

A useful equality proof has **at least two potentially independent obligations**:

```text
Value obligation:  prove A(v) = B(v) on the relevant comparison domain
Domain obligation: prove the necessary domain relationship for the chosen policy
```

A value identity alone is insufficient under `SameDomain` when domains differ.

### 4.4 Examples

| Query | Policy/context | Correct conclusion | Evidence |
|---|---|---|---|
| `x+y` vs `y+x` | Exact | `Equal` | AC canonicalization |
| `(x+1)^2` vs `x^2+2*x+1` | Exact | `Equal` | Exact polynomial identity |
| `(x^2-1)/(x-1)` vs `x+1` | `SameDomain`, unrestricted | `NotEqual` | `x=1` belongs to right domain but not left |
| Same pair | `CommonDomain` | `Equal` | Rational identity, condition `x != 1` |
| `x/x` vs `1` | `SameDomain`, unrestricted | `NotEqual` | Domain witness `x=0` |
| Same pair | `SameDomain`, `x != 0` | `Equal` | Rational identity and justified domain equality |
| `log(x*y)` vs `log(x)+log(y)` | Real log, unrestricted, `SameDomain` | `NotEqual` | Negative `x,y` domain witness |
| `f(x)` vs `g(x)` | Uninterpreted functions | `Unknown` | No valid proof or counterexample |

The trace should say **which obligation failed or succeeded** and under which context/policy.

---

## 5. Proposed proof-evidence model

This is a **conceptual data model**, not a required C++ layout or implementation.

### 5.1 Query header

Every detailed or certified trace should capture:

```text
ProofQuery:
    input_left
    input_right
    context_snapshot_or_stable_reference
    context_id
    domain_policy
    arithmetic_semantics
    max_tier
    evidence_mode
    engine_version
    rule_set_version
    canonicalization_version
```

A context identifier is useful for cache keys, but the identifier alone is **not sufficient** to verify a proof on another machine. A certificate must include or securely reference the precise assumptions, symbol constraints, function semantics, and relevant conventions.

### 5.2 Decision record

```text
Decision:
    status: Equal | NotEqual | Unknown
    method: Structural | Canonical | DomainWitness | Polynomial | Rational | ElementaryIdentity | ...
    comparison_domain
    required_assumptions
    diagnostic
    evidence_status
    resource_usage
```

The method enumeration above is illustrative: preserve the library's current `ProofMethod` values and extend them only if needed.

### 5.3 Proof step

```text
ProofStep:
    step_id
    kind
    input_references
    output_references
    justification_id
    bindings                 # for matched rewrite patterns
    discharged_conditions     # proven preconditions
    outstanding_conditions    # must not be hidden
    domain_effect
    dependencies              # earlier step IDs
```

Use a **DAG of steps** if different calculations reuse shared subexpressions. A linear view can be generated for display, but the underlying certificate should not duplicate large trees unnecessarily.

### 5.4 Step categories

Recommended categories:

| Step kind | Meaning | Required justification |
|---|---|---|
| `StructuralComparison` | Same original tree shape | Structural-equality replay |
| `CanonicalTransform` | AC reorder, identity removal, or sign normalization | Named canonical rule with preconditions |
| `DomainExtract` | Original expression imposes a domain guard | Domain-extraction rule / function contract |
| `DomainImplication` | Context entails a guard or equality of domain predicates | Supported implication derivation |
| `PolynomialExtract` | Expression maps to exact polynomial coefficients | Extractor correctness / replayable transformations |
| `PolynomialIdentity` | Difference polynomial is zero | Exact coefficient-map check |
| `RationalExtract` | Expression maps to numerator/denominator | Exact rational-form derivation plus original guards |
| `CrossMultiply` | Rational equality reduces to a polynomial identity | Proven nonzero-denominator preconditions |
| `ElementaryRewrite` | Safe local rule changes an expression | Rule ID, binding, sign/domain justification |
| `ValueWitness` | A valid valuation makes values unequal | Exact evaluation of both expressions |
| `DomainWitness` | A valid valuation defines exactly one side | Exact domain evaluation of original expressions |
| `ResourceStop` | A limit prevents further reasoning | Limit ID, consumed amount, rejected action |

`ResourceStop` is an **execution event**, not a proof of mathematical inequality or equality.

---

## 6. Proof methods: evidence obligations

### 6.1 Structural proof

Example:

```text
A = f(x+y)
B = f(x+y)
```

Required evidence:

1. Context passed validation.
2. Both trees match structurally under the same interpretation.
3. The input/domain semantics are compatible with structural reflexivity.

No algebraic rewrite is required. Under the current project contract, structural identity may decide `Equal` even when later exact-arithmetic tiers are gated off, provided the function model is pure and deterministic and the equality relation is defined accordingly.

**IEEE 754 note:** structural sameness is not a claim that arbitrary IEEE `==` comparisons return true for NaNs. State the equality relation being proved: equivalence of the same expression computation / partial function, rather than unqualified IEEE numeric comparison.

### 6.2 Canonical proof

Example:

```text
A = x+y
B = y+x
```

Suggested explanation:

```text
1. Canonicalize A -> x+y
2. Canonicalize B -> x+y
3. Compare canonical trees -> identical
4. Equal under exact arithmetic
```

A **certified** canonical proof needs replayable rule steps or an independently checked normalization procedure. Merely storing the final canonical text is a summary, not a standalone certificate.

Do not invoke exact AC proofs under IEEE 754 arithmetic unless a separate semantics-aware proof justifies them.

### 6.3 Polynomial proof

Example:

\[
(x+1)^2=x^2+2x+1.
\]

Suggested evidence:

```text
Polynomial(A) = { x^2: 1, x: 2, 1: 1 }
Polynomial(B) = { x^2: 1, x: 2, 1: 1 }
Difference   = empty / all-zero coefficient map
Conclusion   = Equal, provided the domain obligations are discharged
```

For a replayable certificate, record enough data to validate **both** polynomial extraction and map equality. Rechecking only equality of two untrusted maps is insufficient.

A nonzero difference map, by itself, does **not** imply `NotEqual` under arbitrary context assumptions. The existing engine's verified value-witness strategy should remain the basis for decisive `NotEqual` claims.

### 6.4 Rational-function proof

Example:

\[
\frac{x^2-1}{x-1}=x+1\quad(x\neq1).
\]

The trace should retain these as separate facts:

```text
Original left guard:  x-1 != 0
Original right guard: none
Left rational form:   (x^2-1)/(x-1)
Right rational form:  (x+1)/1
Cross-product delta: (x^2-1) - (x+1)*(x-1) = 0
Value identity:       proven on common domain
```

**`CommonDomain`:** `Equal`, with `x != 1` clearly attached.

**`SameDomain`, unrestricted:** `NotEqual`, with verified domain witness `x=1`.

**`SameDomain`, `x != 1` context:** `Equal`, provided domain equivalence is proven in that context.

The proof must not erase the `x=1` hole merely because the quotient reduces to `x+1`.

### 6.5 Elementary-identity proof

Example that is compatible with the README's sign-guarded Phase 5 approach:

```text
Context: x > 0
A: abs(x)
B: x
```

Suggested explanation:

```text
1. Context establishes Positive(x)
2. Positive(x) entails NonNegative(x)
3. Apply abs(u) -> u with u=x
4. Obtain the same expression on both sides
5. Domains are compatible
6. Equal by ElementaryIdentity
```

A proof step must include:

- the exact rule identifier;
- the substitution or metavariable bindings;
- which side condition was needed;
- how that condition was established;
- the before/after expression or stable expression references.

A rule that fired during normalization without a recorded justification must not later be described as a verified elementary identity.

### 6.6 `NotEqual` via a value witness

Example:

\[
x^2\ne x\quad\text{at }x=2.
\]

```text
Valuation: x = 2 (exact Rational or Int)
Context check: satisfied
Domain(A): defined
Domain(B): defined
A(2) = 4
B(2) = 2
Conclusion: NotEqual
```

Never claim that a sampled point is a proof unless it satisfies the assumptions and its evaluation is certified for the required arithmetic semantics.

### 6.7 `NotEqual` via a domain witness

Example:

```text
A = x/x
B = 1
Policy = SameDomain
Valuation = {x=0}
A: undefined (division by zero)
B: defined (value 1)
Conclusion: NotEqual as partial functions
```

For `CommonDomain`, the same valuation is **not** a valid inequality witness because it is outside the intersection.

### 6.8 Honest `Unknown`

Example:

```text
A = f(x)
B = g(x)
Status = Unknown
Reason = No supported tier can prove either equality or inequality
```

The trace may report attempted tiers and their reasons for declining, but it must not present this as a proof of either conclusion.

---

## 7. A replayable certificate versus a readable explanation

A certificate should be checked using a smaller trusted component, not by rerunning the exact same heuristic decision routine and trusting its return value.

### 7.1 Suggested verifier contract

```text
VerifyCertificate(certificate, original_query):
    Verify supported schema + compatible semantic versions
    Verify the context snapshot and query inputs
    Verify no required assumptions are omitted
    For every step in dependency order:
        Verify the named rule and exact bindings
        Verify all required preconditions
        Verify the step preserves the claimed values/domains
        Verify its intermediate result
    Verify final value/domain obligations
    Verify the certificate's conclusion
    Return Verified | Rejected | Unsupported | ResourceLimited
```

`Unsupported` means the checker does not recognize the rule or semantics version. `Rejected` means a supported certificate fails checking. These results must not be merged.

### 7.2 Trusted computing base

The checker should rely on a deliberately small set of trusted operations:

- structural tree comparisons and exact typed literal inspection;
- checked exact integer/rational arithmetic;
- a defined expression/domain semantics contract;
- a finite registry of sound transformation rules;
- direct verification of context assumptions and exact witnesses;
- polynomial/rational certificate checks whose input-extraction evidence is verifiable.

**Do not** treat the complete heuristic normalizer, randomized search, or human-readable `print()` output as trusted proofs.

### 7.3 Typed expression serialization

For certified traces, serializing only an expression string may be ambiguous (`1/2`, unary minus, implicit multiplication, or `Real` promotion). Prefer typed AST snapshots or a canonical unambiguous expression encoding.

The encoding should retain:

- operation kind and child order;
- `Apply` name and arity;
- exact `Int` / `Rational` leaf values;
- explicit distinction between exact and inexact `Real` leaves;
- reserved constants such as `pi` and `e` according to the actual library convention.

### 7.4 Versioning

Certificates should identify the interpretation under which they were produced:

```text
certificate_schema_version
math_semantics_version
arithmetic_semantics
canonical_rules_version
function_registry_version
rule_set_version
```

A mismatch should cause `Unsupported`, not an assumption that old and new mathematical contracts are interchangeable.

---

## 8. Example complete trace: a polynomial identity

**Query:**

\[
\operatorname{Equal}((x+1)^2,\;x^2+2x+1).
\]

**Human-readable trace:**

```text
Query:
    left:        (x+1)^2
    right:       x^2+2*x+1
    arithmetic:  Exact
    policy:      SameDomain

Context:
    Consistent
    No additional assumptions

Domain analysis:
    Left domain:  all real x
    Right domain: all real x
    SameDomain obligation: satisfied

Structural tier:
    Not structurally identical

Canonical tier:
    Canonical trees differ
    No negative conclusion

Polynomial tier:
    Extract left  -> {x^2: 1, x: 2, 1: 1}
    Extract right -> {x^2: 1, x: 2, 1: 1}
    Exact map comparison -> equal

Result:
    Equal
    ProofMethod: Polynomial
    Value obligation: satisfied
    Domain obligation: satisfied
    Trace status: Complete (verification status reported separately)
```

The trace deliberately does **not** claim that the canonicalizer expanded `(x+1)^2`. The README states that canonicalization does not expand; polynomial extraction is the appropriate proof tier.

---

## 9. Example complete trace: domain-sensitive equality

**Query:** `(x^2-1)/(x-1)` versus `x+1`.

### 9.1 Under `SameDomain` without assumptions

```text
Context: consistent; unrestricted x
Policy: SameDomain
Original domains:
    left:  x != 1
    right: all x
Domain witness:
    x = 1
    left:  undefined (x-1 == 0)
    right: defined, value 2
Result: NotEqual
Method: DomainWitness
```

### 9.2 Under `CommonDomain`

```text
Policy: CommonDomain
Comparison domain: x != 1
Rational forms:
    left:  (x^2-1)/(x-1)
    right: (x+1)/1
Cross-product difference: 0 (exact polynomial)
Result: Equal
Method: Rational
Conditions: x != 1
```

### 9.3 Under `SameDomain`, with `x != 1` assumed

```text
Context: NonZero(x-1)
Policy: SameDomain
Left and right domains coincide inside the context
Exact rational-value identity established
Result: Equal
Method: Rational
Assumption used: x-1 != 0
```

These are three different **certificates** or explanations for the same pair of input strings. The query context is therefore part of the proof's identity.

---

## 10. Resource budgets: goals and terminology

The engine already has bounded elementary rewriting. Phase 6 should extend resource governance to the **entire decision pipeline**.

A budget bounds the effort the engine may spend proving or disproving a statement. It does **not** change the underlying mathematical truth.

Goals:

1. Prevent runaway expression growth and recursive computation.
2. Bound expensive polynomial and rational operations.
3. Bound attempts to find value/domain witnesses.
4. Bound elementary normalizer passes and rule applications.
5. Bound trace size and replay/checker cost.
6. Make failures diagnosable and predictable.
7. Preserve `Equal`/`NotEqual` when already established by complete, valid evidence.

### 10.1 Proposed budget dimensions

All names below are **proposed additions or unified controls**, except where an equivalent limit already exists.

| Budget | Purpose | Example failure |
|---|---|---|
| `max_total_work` | Aggregate deterministic work across all tiers | Pipeline exhausted its total allowance |
| `max_ast_nodes` | Maximum intermediate expression size (already described in README) | Rewrite would create an oversized AST |
| `max_expression_depth` | Parser/traversal/transform recursion depth | Deeply nested power or function calls |
| `max_rewrite_steps` | Elementary rule applications (already described in README) | Fixed point not reached in allotted steps |
| `max_polynomial_terms` | Maximum monomials in exact coefficient maps | Expansion creates too many monomials |
| `max_polynomial_operations` | Exact coefficient-map combination work | Dense multiplication is too expensive |
| `max_coefficient_bits` | Bound exact numerator/denominator growth | Huge rational coefficients |
| `max_rational_operations` | Rational extraction and cross-product work | Large nested quotients |
| `max_witness_candidates` | Tested valuations across witness searches | No certified witness within search budget |
| `max_trace_events` | Detailed execution events retained | Trace truncation |
| `max_certificate_nodes` | Replayable proof DAG size | Certificate would be oversized |
| `max_verifier_work` | Replay/checking operations | Verifier unable to finish |
| `max_elapsed_time` (optional) | Operational timeout or cancellation | Wall-clock deadline reached |

The actual public option surface may expose a smaller number of aggregate limits and keep some counters internal.

### 10.2 Deterministic versus wall-clock budgets

Prefer **deterministic work units** for tests and reproducibility. For example, count one candidate valuation each time the witness engine attempts a complete assignment.

Wall-clock timeouts are useful operationally, but their exact trigger point depends on machine load and scheduling. Tests should avoid asserting a specific number of steps under a wall-clock timeout.

### 10.3 Aggregate accounting

Budget consumption should be **shared** across the entire equality request. Otherwise the polynomial, rational, and elementary tiers could each independently consume a nominal total budget, causing the whole query to exceed the user's limit.

Use a single request-local budget object, optionally with named sub-budgets for predictable allocation.

### 10.4 Preflight and admission control

Before a potentially large transform:

```text
cost = EstimateCost(next_operation)
if cost exceeds remaining budget:
    refuse the operation
    record ResourceStop
else:
    reserve sufficient capacity
    execute using checked arithmetic and bounded allocations
    charge the actual cost according to the accounting contract
```

If the estimate is optimistic, execution must still check incremental limits. A preflight check is not permission to perform unbounded work.

Avoid consuming a budget through overflowed counters: all budget arithmetic should be checked or saturating.

---

## 11. Budget exhaustion and decision semantics

This is a critical policy choice.

### 11.1 No proof was completed

```text
Polynomial extraction reaches max_polynomial_terms
No earlier tier proved equality or inequality
=> Unknown
=> reason: ResourceLimit(PolynomialTerms)
```

Never infer `NotEqual` from an exhausted budget.

### 11.2 A valid decisive result was already established

```text
Structural equality proved
Detailed trace retention reaches max_trace_events
=> Mathematical result remains Equal
=> Trace status: Truncated
```

This is acceptable in `Off`, `Summary`, or non-strict `Detailed` modes **if** trace completion is not part of the requested contract.

### 11.3 Strict certified mode

If the caller explicitly requires a complete, verified certificate:

```text
Equality decision found
Certificate exceeds max_certificate_nodes
=> Do not claim Certified
=> Strict result: Unknown (or a separately surfaced provisional decision)
=> reason: CertificateBudgetExceeded
```

A richer API may expose the underlying mathematical decision as **provisional / uncertified** while keeping the public certified result `Unknown`. This distinction must be explicit.

### 11.4 A witness is found on the final permitted attempt

If the final candidate is fully validated before the budget is exhausted, the verified `NotEqual` can be returned. If checking that candidate cannot finish, the engine must return `Unknown`.

### 11.5 Diagnostics and exhaustion metadata

Suggested fields:

```text
stopped_due_to: None | WorkLimit | NodeLimit | RewriteLimit | ...
limit: N
consumed: M
attempted: K
last_completed_tier
last_completed_step
trace_truncated: bool
```

These are proposed metadata fields; they need not be copied verbatim into the public API.

---

## 12. Proof recorder architecture

A lightweight `ProofRecorder` can be attached to the pipeline without requiring each tier to know about presentation formats.

```text
                        check_equality
                              |
                    Context validation
                              |
                    Shared work budget
                              |
        +---------------------+---------------------+
        |                     |                     |
   Structural/AC        Domain/Polynomial     Rational/Elementary
        |                     |                     |
        +---------------------+---------------------+
                              |
                       ProofRecorder
                              |
                  +-----------+-----------+
                  |           |           |
                Summary    Detailed    Certificate
                  |           |           |
                  +-----------+-----------+
                              |
                     EqualityResult
```

### 12.1 Recorder responsibilities

- Receive **actual events** from proof tiers.
- Assign stable step IDs and record dependencies.
- Retain only the level of detail requested by the caller.
- Attach rule versions, assumptions, and domain facts where necessary.
- Apply separate event/certificate budgets.
- Produce a human-readable explanation from the recorded events.

### 12.2 Responsibilities that must stay outside the recorder

- Choosing which proof tier to execute.
- Deciding whether mathematical side conditions hold.
- Rewriting expressions on its own to fabricate a nicer-looking proof.
- Turning failed attempts into `NotEqual`.
- Changing domain policy or arithmetic semantics.

### 12.3 Stable expression references

Since `Expr` is move-only, a trace must not store raw pointers into temporary nodes that may be destroyed or moved. Suitable strategies include:

1. Immutable AST snapshots for selected steps.
2. An interned expression table keyed by content and verified for collisions.
3. A serializable typed AST per certificate node.

The choice is an implementation detail, but **lifetime safety** and **replayability** are acceptance requirements.

### 12.4 Optional event granularity

`Detailed` mode may record some attempted steps that did **not** contribute to a final proof, but it must clearly distinguish:

- **Decisive evidence** — steps actually supporting the conclusion.
- **Exploration** — tiers tried, rules skipped, failed witness candidates.
- **Diagnostics** — why a tier declined or was stopped.

A display should never render exploration as a mathematically valid deduction.

---

## 13. High-level decision and recording algorithm

The following is **pseudocode**, not a C++ implementation.

```text
FUNCTION CheckEqualityWithEvidence(A, B, Context, Options):

    budget   := CreateSharedBudget(Options)
    recorder := CreateRecorder(Options.evidence_mode, budget)

    recorder.RecordQuery(A, B, Context, Options)

    validation := ValidateContext(Context)
    IF validation is invalid:
        recorder.RecordDiagnostic("inconsistent or unsupported context")
        RETURN Unknown(reason = InvalidContext, evidence = recorder.Finalize())

    # Reflexivity of an identical pure expression is a special case:
    # the two original domain predicates are identical by construction.
    # It must remain available even for identical unregistered calls.
    IF StructuralTierEnabled(Options):
        structural := TryStructuralEquality(A, B, Context, budget, recorder)
        IF structural is a valid decisive proof:
            RETURN FinalizeAccordingToEvidenceContract(
                BuildResult(structural, recorder, budget), Options)
        IF structural exhausted a required budget:
            RETURN Unknown(reason = ResourceLimit,
                           evidence = recorder.Finalize())

    domain_left  := AnalyzeOriginalDomain(A, Context, budget, recorder)
    domain_right := AnalyzeOriginalDomain(B, Context, budget, recorder)

    IF a required analysis exhausted its budget:
        RETURN Unknown(reason = ResourceLimit, evidence = recorder.Finalize())

    FOR tier IN EnabledRemainingTiersInDefinedOrder(Options.max_tier):

        recorder.BeginTier(tier)
        outcome := RunTier(tier, A, B, Context, Options,
                           domain_left, domain_right,
                           budget, recorder)
        recorder.EndTier(tier, outcome)

        IF outcome is a valid decisive proof/refutation:
            result := BuildResult(outcome, recorder, budget)
            RETURN FinalizeAccordingToEvidenceContract(result, Options)

        IF outcome indicates budget exhaustion:
            RETURN Unknown(reason = ResourceLimit,
                           evidence = recorder.Finalize())

    RETURN Unknown(reason = InsufficientProofMethods,
                   evidence = recorder.Finalize())
```

**Ordering note:** Context consistency validation must precede even structural success. The structural fast path is safe for identical pure trees because both original expressions have identical domains, even when the shared function domain is uninterpreted. For nonidentical trees, the exact current tier order should be preserved unless deliberately changed; value-only success must never hide an unresolved `SameDomain` obligation or a verified original-domain mismatch. Existing Phase 1–5 behavior is authoritative where the README provides a narrower description.

### 13.1 Tier result contract

```text
TierOutcome:
    decision: Equal | NotEqual | Undecided
    proof_method: optional method
    value_obligation: Proven | Refuted | Unresolved
    domain_obligation: Proven | Refuted | Unresolved | NotRequired
    decisive_evidence: optional certificate/trace references
    stop_reason: optional resource/semantic reason
```

This internal distinction prevents value and domain conclusions from being accidentally merged.

---

## 14. Budget-aware elementary normalizer

The README documents a sign-aware, bounded Phase 5 normalizer. Phase 6 should make that procedure observable and consistent with global limits.

```text
FUNCTION NormalizeElementaryWithTrace(expr, context, shared_budget, recorder):

    current := expr
    seen := OptionalCycleDetectionSet()

    LOOP:
        IF current already seen:
            recorder.RecordDiagnostic("rewrite cycle detected")
            RETURN Incomplete(current)

        candidate := SelectSupportedOrientedRule(current, context)

        IF no candidate:
            RETURN Complete(current)

        IF required side condition is not proven:
            recorder.RecordSkippedRule(candidate, "condition unproven")
            continue to next applicable candidate

        IF shared_budget cannot admit candidate:
            recorder.RecordResourceStop("rewrite or AST limit")
            RETURN Incomplete(current)

        next := ApplyRule(candidate)

        recorder.RecordElementaryRewrite(
            rule_id, bindings, condition_proof, current, next)

        current := next
```

Additional requirements:

- Use a deterministic rule priority when determinism is requested.
- Record whether the normalizer reached a fixed point or stopped early.
- Never claim a normal form was fully obtained if the process stopped due to budget or cycle detection.
- Cache sign facts only under the same context and semantics.
- Preserve original-domain obligations independently of any simplified expression.

---

## 15. Counterexample recorder and verifier

Witness checking should be explicit and auditable.

```text
FUNCTION VerifyWitness(A, B, valuation, context, policy):

    IF valuation does not satisfy context:
        RETURN Rejected("witness violates assumptions")

    defined_A := EvaluateOriginalDomainExactly(A, valuation, context)
    defined_B := EvaluateOriginalDomainExactly(B, valuation, context)

    IF either domain evaluation is unresolved:
        RETURN Unsupported

    IF policy == SameDomain AND defined_A != defined_B:
        RETURN VerifiedDomainCounterexample

    IF NOT (defined_A AND defined_B):
        RETURN Rejected("outside comparison domain")

    value_A := EvaluateExactly(A, valuation)
    value_B := EvaluateExactly(B, valuation)

    IF either value cannot be checked exactly:
        RETURN Unsupported

    IF value_A != value_B:
        RETURN VerifiedValueCounterexample

    RETURN Rejected("values coincide at this valuation")
```

**Important:** an exact rational valuation does not make an evaluation exact if it passes through an unsupported transcendental function. In such a case, do not report a certified value mismatch without a sound interval/certified numerical method. Existing heuristic grid checks can remain diagnostic or serve methods whose evaluators provide a valid guarantee.

### 15.1 Witness provenance

The evidence should include:

```text
witness_values
context_assumptions_checked
original_left_domain_result
original_right_domain_result
left_exact_value_if_defined
right_exact_value_if_defined
witness_kind: Value | Domain
verification_status
```

This allows tests to assert **properties of a valid witness** instead of depending on the first point discovered by a particular search grid.

---

## 16. Trace serialization and output formats

Provide at least two distinct outputs:

1. **Human-readable explanation:** suitable for console debugging and future UI display.
2. **Machine-readable evidence:** structured, stable, and optionally independently checkable.

Illustrative JSON-like structure (schema proposal, not an implementation):

```json
{
  "schema_version": 1,
  "query": {
    "left": "(x+1)^2",
    "right": "x^2+2*x+1",
    "arithmetic": "Exact",
    "domain_policy": "SameDomain"
  },
  "result": {
    "status": "Equal",
    "method": "Polynomial"
  },
  "evidence": {
    "kind": "PolynomialIdentity",
    "left_coefficients": {"x^2": "1", "x": "2", "1": "1"},
    "right_coefficients": {"x^2": "1", "x": "2", "1": "1"},
    "domain_obligation": "all real x"
  },
  "verification": "NotRun",
  "resources": {
    "budget_stop": null
  }
}
```

**Caution:** This illustration is a **summary**, not yet a standalone replayable certificate. A real certificate needs typed AST references and verifiable evidence that the coefficient maps were correctly extracted.

### Presentation requirements

- Use readable step numbers and mathematical input/output expressions.
- Report domain conditions even when they are not prominent in the printed result.
- Distinguish a **mathematical result** from a **verification status**.
- Show the exact assumption used by every conditional rewrite.
- Label incomplete/truncated traces explicitly.
- Do not fabricate intermediate transformations for prettier output.

---

## 17. API evolution — conceptual only

Do not require callers to change existing code just to obtain the same `EqualityStatus`.

Suggested optional capabilities:

```text
EqualityOptions:
    existing: max_tier, domain_policy, ...
    proposed: evidence_mode, budget_policy, certificate_policy

EqualityResult:
    existing: status, method, diagnostic, domain_note,
              counterexample, context_id, ...
    proposed: explanation, proof_evidence, verification_status,
              resource_usage, stop_reason

Additional operations (optional):
    ExplainEquality(result) -> human-readable explanation
    ExportEvidence(result)  -> stable serialization
    VerifyEvidence(query, certificate, limits) -> verification report
```

Some applications may prefer to keep heavy evidence in a separate object rather than growing `EqualityResult`. That is acceptable if ownership, lifetime, and thread-safety are explicit.

### 17.1 Suggested storage policies

| Mode | Overhead target | Output |
|---|---|---|
| `Off` | Minimal | Existing result |
| `Summary` | Small and bounded | Proof method and concise facts |
| `Detailed` | Configurable | Events and intermediate expressions |
| `Certified` | Highest, bounded | Recheckable certificate plus verification result |

A request for high detail must never disable safety limits.

---

## 18. Error taxonomy

`Unknown` should ideally carry a machine-readable reason in addition to a descriptive message.

| Reason | Typical cause | Recommended treatment |
|---|---|---|
| `InvalidContext` | Contradictory assumptions | `Unknown` and explanatory diagnostic |
| `UnsupportedSemantics` | IEEE/exact tier conflict or undefined function contract | `Unknown` |
| `UnsupportedExpression` | Out of polynomial/rational grammar | Try later tiers or `Unknown` |
| `UnprovenDomain` | Guard equivalence cannot be established | `Unknown` |
| `UnprovenSideCondition` | Cannot prove positivity/nonzero property | Skip rewrite; possibly `Unknown` |
| `InsufficientProofMethods` | No enabled tier decides | `Unknown` |
| `ResourceLimit` | Work, memory, node, or witness budget | `Unknown` if no complete proof |
| `ArithmeticLimit` | Exact coefficient overflow or bound | `Unknown` |
| `TraceTruncated` | Optional trace budget reached | Keep a valid decision; mark trace incomplete |
| `CertificateUnavailable` | Method has no replayable evidence implementation | Do not mark certified |
| `CertificateRejected` | Independent checker rejects a certificate | Never return a certified success |
| `CertificateUnsupported` | Verifier version/rule is unknown | Preserve distinction from rejection |

Avoid relying on substring matching of free-form diagnostics for all tests. Prefer stable reason codes alongside readable text.

---

## 19. Acceptance tests — proof records

The following are **new Phase 6 targets**, not claims about tests already in the README.

| ID | Scenario | Expected decision | Required evidence |
|---|---|---|---|
| PT-01 | `x+1` vs `x+1` | `Equal` | Structural method and context validation |
| PT-02 | `x+y` vs `y+x` | `Equal` | Canonical comparison under exact arithmetic |
| PT-03 | `(x+y)+z` vs `z+x+y` | `Equal` | AC normalization, no polynomial claim |
| PT-04 | `(x+1)^2` vs `x^2+2*x+1` | `Equal` | Polynomial coefficient identity |
| PT-05 | `(x+y)*(x-y)` vs `x^2-y^2` | `Equal` | Multivariate polynomial identity |
| PT-06 | `x^2+1` vs `x^2+2` | `NotEqual` | Exact verified value witness |
| PT-07 | `x^2` vs `x` | `NotEqual` | Witness not equal to 0 or 1 |
| PT-08 | `(x^2-1)/(x-1)` vs `x+1`, `SameDomain` | `NotEqual` | Original-domain witness at `x=1` |
| PT-09 | Same pair, `CommonDomain` | `Equal` | Rational delta zero, condition `x!=1` |
| PT-10 | Same pair, context `x!=1`, `SameDomain` | `Equal` | Context implication + rational identity |
| PT-11 | `x/x` vs `1`, `SameDomain` | `NotEqual` | Witness at `x=0` |
| PT-12 | `x/x` vs `1`, `CommonDomain` | `Equal` | Identity on `x!=0` |
| PT-13 | `abs(x)` vs `x`, context `x>0` | `Equal` | Elementary rule with positive-sign justification |
| PT-14 | `sqrt(x)^2` vs `x`, valid nonnegative context | `Equal` if supported by Phase 5 | Rule with preserved domain condition |
| PT-15 | `log(x*y)` vs `log(x)+log(y)`, unrestricted `SameDomain` | `NotEqual` if an exact domain witness is found | Both-negative valuation and original-domain results |
| PT-16 | `f(x)` vs `g(x)`, unknown functions | `Unknown` | Unavailable proof reason, no false proof |
| PT-17 | `1/x^2` vs `x^-2`, unsupported guard equivalence | `Unknown` | Unproven-domain explanation |
| PT-18 | `x+y` vs `y+x`, IEEE 754 policy | `Unknown` per present policy | Explicit exact-tier gating reason |
| PT-19 | Same AST vs itself under permitted structural semantics | `Equal` | Structural method without unauthorized AC rewrite |
| PT-20 | Inconsistent context, identical trees | `Unknown` | Context validation precedes successful proof |

### 19.1 A distinction from future trigonometric reasoning

The Phase 6 tests should **not** require:

```text
Equal(sin(x)^2, 1-cos(x)^2) -> Equal
```

unless the implementation already has a sound, applicable Pythagorean identity rule. Phase 6 can record and verify such a step **if** a later/local rule produces it; it does not itself invent the missing rule or search strategy.

---

## 20. Acceptance tests — budgets, failure modes, and security

| ID | Scenario | Expected behavior |
|---|---|---|
| RB-01 | Re-run same query with same deterministic limits | Same status, method, stop reason, and deterministic trace core |
| RB-02 | Structural equality with extremely small nonzero budget | Decides if the structural check fits; otherwise `Unknown` |
| RB-03 | Polynomial expansion exceeds `max_polynomial_terms` | `Unknown`, never unsound `NotEqual` |
| RB-04 | Large exact coefficient arithmetic exceeds bound | `Unknown`, no float fallback or wrapped integer |
| RB-05 | Elementary rewrite step limit reached | No claim that fixed-point normalization completed |
| RB-06 | Proposed rewrite would exceed `max_ast_nodes` | Reject step safely; record budget stop |
| RB-07 | Witness search exhausted before finding a certified witness | `Unknown` unless another proof tier decides |
| RB-08 | Validated witness found on final allowed attempt | Keep decisive `NotEqual` |
| RB-09 | Witness candidate found but value check cannot finish | `Unknown`, witness not certified |
| RB-10 | Domain witness lies outside context universe | Reject candidate |
| RB-11 | Domain-only witness used under `CommonDomain` | Reject as `NotEqual` evidence |
| RB-12 | Detailed trace limit reached after a valid proof | Keep status; mark trace truncated |
| RB-13 | Certified-mode certificate limit reached | No `Verified` claim; follow strict contract |
| RB-14 | Certificate references unsupported rule ID | Verifier returns `Unsupported` |
| RB-15 | Certificate contains incorrect arithmetic | Verifier returns `Rejected` |
| RB-16 | Certificate omits an elementary side condition | Verifier returns `Rejected` |
| RB-17 | Certificate omits original rational denominator guard | Verifier returns `Rejected` |
| RB-18 | Certificate changes query context ID/snapshot | Verifier returns `Rejected` or `Unsupported`, not `Verified` |
| RB-19 | Typed serialization distinguishes exact rational from Real | No accidental exact-proof admission |
| RB-20 | Very deep expression tree | Bounded traversal; no uncontrolled stack overflow |
| RB-21 | Multiple equality queries in parallel | Budgets and recorders remain request-local |
| RB-22 | Repeated shared subexpressions | Certificate size respects DAG/node budget |
| RB-23 | Trace disabled | No large trace allocation; same mathematical outcome |
| RB-24 | Disabled tier would have provided a proof | Remains `Unknown` unless another enabled tier decides |
| RB-25 | Trace events include failed search attempts | Not presented as proof steps |
| RB-26 | Wall-clock cancellation occurs | Safe termination with distinct cancellation/budget reason |

### 20.1 Property-based invariants

- **Soundness:** every decisive certified result passes its checker.
- **Context soundness:** every witness and conditional rewrite satisfies its declared assumptions.
- **Domain soundness:** no original singularity disappears from a `SameDomain` certificate.
- **Budget monotonicity (one-sided):** increasing limits can enable a proof, but must not make a previously valid proof mathematically false; heuristic order may change which method is reported.
- **Tier monotonicity (one-sided):** enabling more sound methods may resolve `Unknown`; it must not cause a sound `Equal` and a sound `NotEqual` for the same context and semantics.
- **Trace-mode independence:** `Off` / `Summary` / `Detailed` produce the same mathematical conclusion when tracing does not change applicable work limits.
- **Serialization safety:** serialize → deserialize → verify preserves the certificate's checked meaning.
- **Overflow safety:** no unchecked `int64_t` overflow can create an equality or witness claim.
- **Determinism:** under deterministic work budgets and fixed versions, recorded decisive evidence is stable.

---

## 21. Recommended implementation milestones

### Milestone 6A — Result metadata and budget unification

**Goal:** Observe outcomes and limit usage without changing proof algorithms.

- Define stable stop/reason codes.
- Provide one shared per-request budget.
- Connect existing elementary limits to common accounting.
- Record total and per-tier counters.
- Preserve current equality behavior when tracing is off.

**Done when:** existing Phase 1–5 tests still pass, and a deliberately exhausted tier returns `Unknown` with a useful reason.

### Milestone 6B — Minimal method-specific explanations

**Goal:** Explain existing decisions, especially domains and witnesses.

- Add short result summaries for all current proof methods.
- Record original-domain guards and policy assumptions.
- Retain exact witness evaluations where available.
- Keep explanation output distinct from formal verification.

**Done when:** `PT-01` through `PT-12` produce trustworthy explanations of existing decisions.

### Milestone 6C — Detailed recording

**Goal:** Capture how the engine actually arrived at a result.

- Add recorder hooks to canonical, polynomial, rational, and elementary tiers.
- Record named rules, intermediate results, and context side conditions.
- Mark truncated traces and unsupported recording paths.
- Use snapshots or stable IDs rather than temporary `Expr*` references.

**Done when:** one can diagnose a wrong/blocked transformation from the trace without reconstructing speculative steps.

### Milestone 6D — Replayable certificate subset

**Goal:** Verify a deliberately narrow, valuable proof subset independently.

Recommended order:

1. Structural equality and exact value/domain witnesses.
2. AC canonical steps with a small canonicalization rule checker.
3. Polynomial coefficient identities with replayable extraction evidence.
4. Rational cross-product proofs with original guards.
5. Elementary rewrites with checked side-condition derivations.

**Done when:** certificates are rejected after tampering, and checker results distinguish `Verified`, `Rejected`, and `Unsupported`.

### Milestone 6E — Resource robustness and regression suite

**Goal:** Make budget behavior operationally reliable.

- Test large-degree expressions and overflow boundaries.
- Test deep trees, cancellation, trace truncation, and multithreading.
- Add deterministic metering and performance baselines.
- Confirm strict certified mode never silently downgrades assurance.

**Done when:** limits prevent uncontrolled computation and no budget failure produces a false mathematical conclusion.

---

## 22. Proposed module boundaries (not mandatory file layout)

Keep the existing header-only / umbrella-header style if practical. The README describes small, single-concern headers; Phase 6 should fit that convention.

```text
Equality engine
    equality.hpp                 existing public entry point
    equality_types               existing context/options/result types
    equality_check               existing tier orchestration

New logical components (names illustrative):
    proof_types                  evidence steps, certificate types, reason codes
    proof_recorder               optional event collection
    proof_explain                human-readable explanation formatter
    proof_verify                 independent replay / checker subset
    proof_serialize              versioned, typed evidence export
    resource_budget              shared counters, limits, cancellation
```

Avoid circular dependencies: proof recording should observe domain, polynomial, rational, and elementary operations; those operations should not depend on a full explanation renderer.

---

## 23. Out of scope for Phase 6

- General mathematical proof search and bidirectional identity exploration.
- E-graphs and equality saturation.
- Deriving new trig/log identities automatically.
- General AC-unification or a new expression tree representation.
- Full symbolic integration or transcendental equation solving.
- Proving arbitrary context predicates by SMT/SAT integration.
- A formally verified C++ compiler/runtime.
- Treating approximate floating-point equality as a proof of an exact identity.

Phase 6 prepares the architecture for future proof-search work **without requiring it**.

---

## 24. Completion criteria

Phase 6 is ready to ship when the following are true:

- [ ] Existing Phase 1–5 equality behavior is preserved when evidence is disabled.
- [ ] Every equality result reports a reliable method or a specific `Unknown` reason.
- [ ] Domain conditions and original-expression guards are visible in relevant explanations.
- [ ] Certified witnesses include a context check and exact/sound evaluation.
- [ ] Polynomial and rational summaries never misrepresent value equality as same-domain equality.
- [ ] Elementary explanations name the rule and prove its side conditions.
- [ ] `Real` leaves and IEEE semantics cannot accidentally enter exact certificates.
- [ ] Budget usage is bounded across all tiers, not just elementary normalization.
- [ ] Resource exhaustion yields `Unknown` unless a complete valid conclusion already exists.
- [ ] Optional trace truncation does not silently turn a partial record into a verified proof.
- [ ] The certified subset has a separate checker with explicit version handling.
- [ ] Tampered or incomplete certificates fail verification.
- [ ] Traces are deterministic under fixed deterministic budgets and engine versions.
- [ ] Deep and oversized inputs terminate safely.
- [ ] Acceptance tests `PT-*` and `RB-*` pass for the supported milestone subset.

---

## 25. What Phase 6 enables afterward

Phase 6 creates the foundation needed for **auditable symbolic reasoning**. Future components — additional elementary identities, factorization, partial fractions, AC matching, rule derivation, or proof search — will be able to:

1. Emit justified transformation steps into one shared evidence format.
2. State and discharge domain preconditions explicitly.
3. Reuse consistent resource limits.
4. Distinguish a complete proof from a best-effort heuristic exploration.
5. Generate mathematical explanations without fabricating derivations.

For example, a future engine may prove

\[
\operatorname{Equal}(\sin^2 x,1-\cos^2 x)=\mathrm{True}
\]

by logging the Pythagorean identity as a **checked rule application**. But Phase 6 alone should not claim this capability unless a valid identity rule and matching strategy have already been implemented.

The recommended delivery order is therefore:

```text
Phase 6A  Shared budgets and stable reason codes
    -> 6B  Method-specific explanations
    -> 6C  Detailed traces
    -> 6D  Verifiable certificate subset
    -> 6E  Robustness and regression testing
```

**Definition of success:** the library can say not just *what* it concluded, but *under which assumptions*, *by which justified method*, *with what replayable evidence when requested*, and *within what bounded computational effort*.

---

## Appendix A — Trace review checklist

For any reported `Equal` or `NotEqual`, reviewers should be able to answer:

1. What exactly were the original ASTs?
2. Which arithmetic semantics were in force?
3. Was the context valid, and which constraints were used?
4. Was the required domain relation established?
5. Which proof tier was decisive?
6. Which exact algebraic operation or rule justified the result?
7. If a witness was used, was it inside the admissible universe?
8. Was the witness evaluated on **original** expressions/guards?
9. Did any step use unchecked overflow or approximate evaluation?
10. Was the trace complete, partial, truncated, or independently verified?
11. Which budgets were applied and how much was consumed?
12. Could a smaller independent checker replay the decisive argument?

## Appendix B — Suggested future-document boundary

A later **Phase 7: Mathematical Identity Rules and Targeted Proof Search** can define the identity-rule registry, index patterns, provide safe directional rules, and search for transformations such as `sin(u)^2 + cos(u)^2 -> 1`. The Phase 6 evidence model should be designed to accommodate that extension without depending on it.
