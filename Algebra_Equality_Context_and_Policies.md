# Equality Engine — Context and Policies

**Technical design note · Symbolic algebra in C++20**  
**Scope:** semantics, assumptions, configurable equality policies, pseudocode, and acceptance tests.  
**Companion:** `Algebra_Equality_Engine_Design.md`.

## 1. Why context and policies exist

The question “Are expressions `A` and `B` equal?” is incomplete unless the engine knows **what values variables can take**, **how operators are interpreted**, and **which notion of equality the caller requests**.

For example:

- `sqrt(x^2) = x` is true for real `x >= 0`, but false as an identity for all real `x`.
- `(x^2 - 1)/(x - 1) = x + 1` holds where both expressions are defined; the two expressions have different real domains.
- `x + y = y + x` holds in exact commutative arithmetic, but reordering floating-point operations can change machine results in larger expressions.
- `f(x) = f(y)` follows from `x = y` for a pure, deterministic uninterpreted function `f`; it cannot generally be reversed.

A **context** records mathematical facts and interpretation choices. A **policy** chooses the equality proposition to prove and how the engine is allowed to reason about it.

A successful equality result should therefore mean:

> Under the reported context and policy, the engine established the stated proposition, with any required conditions.

## 2. Context versus policy

| Dimension | Context: mathematical facts | Policy: query behavior |
|---|---|---|
| Role | Describes what expressions mean and what is assumed true | Describes which statement is being tested and which reasoning procedures are permitted |
| Typical fields | Number domain, variable assumptions, symbols, function semantics, branch conventions | Same-domain vs common-domain equality, proof tiers, cost budgets, conditional results |
| Examples | `x` is real and `x > 0`; `f` is uninterpreted | Require identical domains; enable polynomial reasoning; limit rewrite steps |
| Changes the mathematical universe? | Yes, potentially | Ideally not: changes the question or available proof techniques |

**Separation rule:** A computational shortcut must never silently become a mathematical assumption. Enabling numerical sampling, for example, does not make a sampled identity a proof.

## 3. Proposed context model (conceptual)

```text
EqualityContext
  arithmetic_semantics : Exact | IEEE754 | BoundedInteger
  base_domain          : Integers | Rationals | Reals | Complex
  symbol_assumptions   : map<Symbol, Constraints>
  function_registry    : map<FunctionName, FunctionSemantics>
  branch_conventions   : LogPowerRootConventions
  global_constraints   : set<Predicate>
  consistency_status   : Consistent | Inconsistent | Unknown
```

This is a *conceptual schema*, not a required C++ data structure.

### 3.1 Arithmetic semantics

**Exact arithmetic.** Algebraic laws like associativity and commutativity can be used under a specified algebraic structure (for example, a commutative ring or field), subject to partial operations and domains.

**IEEE 754 arithmetic.** `double` calculations can be affected by rounding, NaNs, signed zero, infinities, and the evaluation order. Symbolic mathematical equality and bit-for-bit machine equality are different questions. If machine semantics are selected, do not automatically reassociate sums or use real-number identities.

**Bounded integer arithmetic.** Signed overflow in C++ can be undefined behavior; it must not serve as the basis for symbolic proofs. Specify checked integer arithmetic or explicitly modeled wraparound if such a mode is supported.

The existing library supports `Expr<int>`, `Expr<Rational>`, and `Expr<Real>`. Their template types **do not alone settle** the intended mathematical semantics: the context must do so explicitly.

### 3.2 Symbol assumptions

Examples of predicates:

```text
Real(x)
Integer(n)
Positive(x)
NonNegative(x)
NonZero(x)
x != 1
0 < x < 2
x = y
```

Useful implications:

```text
Positive(x)       => NonZero(x)
Positive(x)       => NonNegative(x)
Integer(x)        => Real(x)
0 < x < 2         => Positive(x)
```

A small, sound implication engine is sufficient initially. Do not infer `Positive(x * y)` unless the signs of *both* factors justify it, and do not infer `NonZero(x)` solely because it appears as a denominator in a parsed expression without explicitly tracking its domain.

### 3.3 Functions and interpretation

Register functions with properties, rather than assuming every `Apply(name, args...)` has familiar mathematics.

| Function | Interpretation | Relevant information |
|---|---|---|
| `sqrt` | Principal real square root in real context | Defined for real argument `>= 0`; result `>= 0` |
| `log` | Real natural logarithm | Defined for positive real argument |
| `sin`, `cos` | Real trigonometric functions | Defined on all reals; known identities if enabled |
| `abs` | Absolute value | Piecewise definition; `sqrt(x^2)=abs(x)` for real `x` |
| `f` | Uninterpreted (default for unknown functions) | Equality preserved when equal arguments are substituted; no custom algebraic laws |

Complex `sqrt`, `log`, and noninteger `pow` require explicit branch conventions. Avoid lifting real identities into the complex setting automatically.

A function must be modeled as a pure mathematical function for congruence reasoning. If calls represent side effects or non-determinism, the ordinary equality engine is not the right semantic model.

### 3.4 Consistency

Contradictory assumptions such as `x > 0` and `x < 0` must not accidentally permit arbitrary equality claims. Prefer rejecting inconsistent contexts or returning `Unknown` with an explicit diagnostic. Do not report unconditional `Equal` merely because the allowed valuation set is empty.

## 4. Domain tracking

An expression can be a **partial function**: not every input is valid.

For real arithmetic:

```text
Domain(x + y)       = Domain(x) AND Domain(y)
Domain(x / y)       = Domain(x) AND Domain(y) AND (y != 0)
Domain(sqrt(x))     = Domain(x) AND (x >= 0)
Domain(log(x))      = Domain(x) AND (x > 0)
Domain(x^n)         = dependent on exponent type, base, and conventions
Domain(f(args...))  = domains of arguments AND declared preconditions of f
```

Track **original-domain conditions** even after cancellation:

```text
Original:  (x^2 - 1)/(x - 1)
Reduced:   x + 1
Guard:     x != 1
```

The reduced expression is not a license to forget the guard. For rational expressions, keep conditions that all original denominators are nonzero. Domain constraints can be simplified, but only using sound reasoning.

## 5. Equality policies

### 5.1 Same-domain equality (recommended default)

For expressions interpreted as partial functions over the contextual universe `U`, require:

1. `Domain(A) = Domain(B)` within `U`; and
2. `A(v) = B(v)` for every valuation `v` in that domain.

Example over the reals:

```text
A = (x^2 - 1)/(x - 1)
B = x + 1
Result = NotEqual    // A undefined at 1, B defined at 1
```

If domain equivalence cannot be established, a value-equality proof alone does not justify `Equal` under this policy.

### 5.2 Common-domain equality

Require `A(v) = B(v)` for every valuation where **both** expressions are defined. Return the common-domain condition and note whether the original domains differ.

```text
A = (x^2 - 1)/(x - 1)
B = x + 1
Result = Equal
Conditions = x != 1
Domain_note = original domains differ
```

If the common domain is empty, do **not** silently present a useful identity. Mark it as empty-domain/degenerate or return `Unknown`, according to the API contract. This policy is about equality **on an explicitly described intersection**, not global interchangeability.

### 5.3 Conditional equality

Some queries cannot be proved without strengthening assumptions:

```text
sqrt(x^2) = x
Required condition (real x): x >= 0
```

Prefer a structured outcome:

```text
status            = Unknown   // original unrestricted claim not proved true
possible_condition = x >= 0
conditional_proof = Equal under x >= 0
```

Alternatively expose `ConditionalEqual` as a separate API result, but do **not** return unconditional `Equal` with a barely visible condition.

**Important distinction:** A sufficient condition is not necessarily the weakest condition. The engine should report what it established, not claim it found the most general assumptions.

### 5.4 Structural and canonical equality

Structural equality and canonical equality are **proof methods**, not substitutes for the selected domain policy. Even identical syntax requires consistent interpretation and an agreed domain model; canonical transformations must preserve the relevant semantics, or carry explicit guards.

### 5.5 Proof strength policy

A caller may permit increasingly expensive methods:

```text
STRUCTURAL_ONLY
CANONICAL
POLYNOMIAL_AND_RATIONAL
REWRITE_WITH_BUDGET
```

Turning a method off can convert an otherwise provable result to `Unknown`, but it must never convert false into true.

### 5.6 Resource policy

Specify deterministic limits:

```text
max_ast_nodes
max_polynomial_terms
max_rewrite_steps
max_search_states
max_recursion_depth
max_elapsed_time        // optional, non-deterministic across machines
```

Exhausted budgets must yield `Unknown`, not `NotEqual`.

## 6. Suggested query and result contracts

```text
EqualityOptions
  domain_policy        : SameDomain | CommonDomain
  proof_tier           : Structural | Canonical | Polynomial | Rational | Rewrite
  allow_conditional    : boolean
  enable_counterexample_search : boolean
  resource_limits      : ResourcePolicy

EqualityResult
  status               : Equal | NotEqual | Unknown
  used_context         : context identifier or immutable snapshot
  used_policy          : EqualityOptions
  proof_method         : optional method name
  proven_conditions    : conjunction of predicates
  domain_information   : domains, intersection, equivalence status
  evidence             : proof steps OR verified counterexample
  diagnostics          : assumptions inconsistent, unsupported operation, timeout...
```

**Counterexamples:** A real valuation demonstrating different defined values proves non-equivalence for both policies (provided the valuation lies in the specified universe). A valuation showing definedness on one side only disproves **same-domain** equality, not common-domain equality.

## 7. High-level algorithms (pseudocode)

### 7.1 Top-level evaluation

```text
FUNCTION CheckEquality(A, B, context, options):
    C = ValidateAndFreezeContext(context)
    IF C is inconsistent:
        RETURN Unknown("inconsistent context")

    DA = AnalyzeDomain(A, C)
    DB = AnalyzeDomain(B, C)

    IF options.domain_policy == SameDomain:
        domain_comparison = ProveEquivalentDomains(DA, DB, C)
        IF domain_comparison == ProvenDifferent:
            RETURN NotEqual(evidence = domain_witness)
        // If unknown, continue looking for value counterexamples,
        // but do not claim Equal yet.
    ELSE:
        intersection = Conjoin(DA, DB)
        IF ProveEmpty(intersection, C):
            RETURN Unknown("empty common domain")

    FOR method IN EnabledProofMethodsInOrder(options):
        candidate = method.TryProveValueEquality(A, B, C, options)
        IF candidate == ProvenDifferentWithValidSharedDomainWitness:
            RETURN NotEqual(evidence = candidate.witness)
        IF candidate == ProvenEqual:
            IF options.domain_policy == CommonDomain:
                RETURN Equal(conditions = intersection,
                             domain_information = CompareDomainsIfPossible(DA, DB))
            IF domain_comparison == ProvenSame:
                RETURN Equal(conditions = C.assumptions)

    IF options.enable_counterexample_search:
        witness = FindAndVerifyCounterexample(A, B, C, DA, DB, options)
        IF witness found:
            RETURN NotEqual(evidence = witness)

    RETURN Unknown("insufficient proof or unresolved domain")
```

**Implementation detail:** a same-domain mismatch may be found before any algebraic proof. Conversely, if domain equality remains unknown, a sound value-equality proof should be retained as intermediate evidence rather than discarded.

### 7.2 Domain analysis

```text
FUNCTION AnalyzeDomain(node, context):
    IF node is Number or Variable:
        RETURN DeclaredDomain(node, context)

    child_guards = AND(AnalyzeDomain(c, context) for c in Children(node))
    op_guard = DomainConstraintOfOperator(node, context)
    RETURN SimplifyPredicates(child_guards AND op_guard, context)
```

Unknown function semantics should be marked as **unresolved**, not assumed total.

### 7.3 Applying a rewrite safely

```text
FUNCTION TryRewrite(expr, rule, context):
    binding = StructuralMatch(expr, rule.pattern)
    IF no binding: RETURN NoChange

    required = Substitute(rule.preconditions, binding)
    obligation = Prove(required, context AND Domain(expr))
    IF obligation != Proven:
        RETURN NoChange   // or ConditionalCandidate(required)

    output = Substitute(rule.replacement, binding)
    IF NOT ProveDomainCompatible(expr, output, context, active_policy):
        RETURN NoChange   // or retain original guards explicitly

    RETURN Rewritten(output, proof_rule = rule.id)
```

Example: `sqrt(a^2) -> a` must require `a >= 0` for real-valued `a`. The rewrite `sqrt(a^2) -> abs(a)` is sound for real `a` without that positivity assumption.

### 7.4 Context-aware canonicalization

```text
FUNCTION Canonicalize(expr, context):
    canonical_children = Map(Canonicalize, Children(expr))
    node = Rebuild(expr, canonical_children)

    rules = SafeCanonicalRulesFor(context.arithmetic_semantics,
                                  context.base_domain)
    node = ApplyDeterministicRules(node, rules,
                                   preserving_original_domain = true)
    RETURN node
```

For a fixed context, canonicalization should be deterministic and idempotent. It must not perform transformations that are unsound under that context.

## 8. Examples that require different contexts

| ID | Query | Context | Policy | Expected |
|---|---|---|---|---|
| CT-01 | `x+y` vs `y+x` | Exact real arithmetic | Same-domain | Equal |
| CT-02 | `(x+y)+z` vs `x+(y+z)` | Exact real arithmetic | Same-domain | Equal |
| CT-03 | `(x+y)+z` vs `x+(y+z)` | IEEE 754 operation semantics | Same-domain | Unknown unless a machine-level equivalence proof is available |
| CT-04 | `sqrt(x^2)` vs `x` | Real `x >= 0` | Same-domain | Equal |
| CT-05 | `sqrt(x^2)` vs `x` | All real `x` | Same-domain | NotEqual; witness `x=-1` |
| CT-06 | `sqrt(x^2)` vs `abs(x)` | Real `x` | Same-domain | Equal |
| CT-07 | `log(x*y)` vs `log(x)+log(y)` | Real `x>0,y>0` | Same-domain | Equal |
| CT-08 | `log(x*y)` vs `log(x)+log(y)` | All real `x,y` | Same-domain | NotEqual; domain mismatch, e.g. `x=y=-1` |
| CT-09 | `(x^2-1)/(x-1)` vs `x+1` | Real `x` | Same-domain | NotEqual; domains differ at `x=1` |
| CT-10 | `(x^2-1)/(x-1)` vs `x+1` | Real `x` | Common-domain | Equal on `x != 1` |
| CT-11 | `(x^2-1)/(x-1)` vs `x+1` | Real `x != 1` | Same-domain | Equal |
| CT-12 | `x/x` vs `1` | Real `x` | Same-domain | NotEqual; domain mismatch at `x=0` |
| CT-13 | `x/x` vs `1` | Real `x != 0` | Same-domain | Equal |
| CT-14 | `x/x` vs `1` | Real `x` | Common-domain | Equal on `x != 0` |
| CT-15 | `sin(x)^2+cos(x)^2` vs `1` | Real `x`; trig identities enabled | Same-domain | Equal |
| CT-16 | `f(x)` vs `f(y)` | Pure uninterpreted `f`; `x=y` | Same-domain | Equal |
| CT-17 | `f(x)` vs `f(y)` | Pure uninterpreted `f`; no relationship between `x`,`y` | Same-domain | Unknown |
| CT-18 | `x^2` vs `x` | All real `x` | Same-domain | NotEqual; witness `x=2` |
| CT-19 | `x^2` vs `x` | Real `x` with `x in {0,1}` | Same-domain | Equal |
| CT-20 | `sqrt(x)` vs `sqrt(x)` | Real `x` | Same-domain | Equal, with shared domain `x>=0` |

`Unknown` means **not proved by enabled methods**, not mathematically false. In particular, CT-03 can sometimes be decided under additional machine-level modeling, but real-algebra reassociation is not a sound generic proof.

## 9. Tests for the policy infrastructure

| ID | Condition being tested | Expected behavior |
|---|---|---|
| PL-01 | Re-run query with identical context and options | Same result and proof classification, ignoring optional time metadata |
| PL-02 | Disable polynomial reasoning | An otherwise polynomial proof may become `Unknown`, never an incorrect `NotEqual` |
| PL-03 | Rewrite step limit reached | Return `Unknown` with budget diagnostic |
| PL-04 | Context contains `x>0` and `x<0` | Reject/flag inconsistent context; do not claim arbitrary identities |
| PL-05 | Rewrite `(x^2-1)/(x-1)` into `x+1` | Preserve original guard `x!=1` |
| PL-06 | Rewrite `sqrt(x^2)` into `x` without `x>=0` | Reject rewrite or produce conditional candidate |
| PL-07 | `x/y` evaluated at `y=0` in counterexample search | Reject sample as undefined; cannot use as value counterexample |
| PL-08 | Domain witness for `x/x` vs `1` at `x=0` | Valid *same-domain* counterexample, not a common-domain value witness |
| PL-09 | Arbitrary numerical samples agree | Do not return `Equal` based on samples alone |
| PL-10 | A function has no registered domain specification | Mark domain as unresolved; avoid unconditional proof relying on totality |
| PL-11 | Compare exact rational values `1/3+1/6` and `1/2` | Equal under exact rational arithmetic |
| PL-12 | Query all real valuations but assumption is `x=0` | Respect the restricted context when judging `x^2=x` |

## 10. Integration into the existing library

The current project has `Expr<N>`, `Number`, `Variable`, `Apply`, `structurally_equal`, `simplify`, `expand`, `normalize`, and structural `match`. Introduce context and policies **alongside** these APIs:

1. Keep `structurally_equal` as a strictly structural primitive.
2. Define an immutable context snapshot per equality query.
3. Implement basic assumptions and original-domain guards before introducing risky algebraic rewrites.
4. Make canonicalization accept an explicit context (or a clearly documented conservative default).
5. Add domain-policy-aware equality results and proof evidence.
6. Add polynomial and rational equality only under sound arithmetic semantics.
7. Add guarded function identities using the existing matcher.
8. Add optional verified counterexample search and explicit resource limits.

For the first milestone, support exact rational arithmetic, real-variable assumptions (`positive`, `nonzero`, `nonnegative`), division/square-root/log domains, structural and canonical checks, and the two domain policies. More advanced theorem proving can remain outside scope.

## 11. Design invariants

- **Soundness:** Never report `Equal` without proving the exact proposition selected by the policy.
- **Explicit semantics:** Exact mathematics is not interchangeable with floating-point execution semantics.
- **Domain preservation:** Simplification must not erase singularities under same-domain semantics.
- **Stable meaning:** Unknown assumptions or function semantics result in `Unknown`, not an invented identity.
- **Context reproducibility:** Every result records the context and policy used.
- **Conservative failure:** Timeouts, unsupported constructs, and inconclusive matches produce `Unknown`.
- **Conditional honesty:** A proof under `x>0` is not a global proof for every real `x`.
- **Proof traceability:** Every nontrivial result should identify the method, assumptions, and guards that justified it.

## 12. Recommended milestone acceptance criteria

A first release of context-aware equality is ready when it can: distinguish the three equality statuses; enforce both domain policies; reject inconsistent assumptions; preserve denominator guards through rational cancellation; handle `sqrt(x^2)` with and without sign assumptions; avoid reassociation under IEEE 754 semantics; report resource exhaustion honestly; and pass CT-01–CT-14 plus PL-01–PL-12 for the supported subset.

Later milestones can add trig identities, richer assumption propagation, complex branch analysis, symbolic condition synthesis, AC-matching, and e-graphs. These should extend proof capability without changing the meaning of already supported policies.
