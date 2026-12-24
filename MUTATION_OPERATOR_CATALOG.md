# Mutation Operator Catalog

Framework: `tools/mutation/mutate.py` (Phase 2). Two mutant sources:
hand-authored semantic mutants (catalog) and generated conventional mutants
(`--generate`). Every mutant is applied as an exact-text replacement with a
unique-occurrence check, built incrementally (`-j12`), tested against a
targeted suite, and restored in `finally` + clean rebuild. Classification:
KILLED / SURVIVED / INVALID (anchor not unique or build broken — never
counted as killed).

## A. Hand-authored semantic operators

### A1. Guard removal (`if (guard) return ...` → `(void)guard;` / `if (false)`)
- **IDs:** E04, E07, E08, E11, R02, R03, R04, R05, RD01–RD03, RD08.
- **Responsibility:** domain guards (integer exponent, unit product,
  `positive(x)`, pivot nonzero, zero filter, splice condition).
- **Semantics:** removes the precondition check while keeping the body.
- **Validity:** anchor must be unique; mutant must compile.
- **Defect class:** unsound publication (accepting inputs that must be
  refused) — the highest-priority class in this codebase (absence-over-guess).
- **Known limitation:** only where a hand-authored anchor exists; not
  generated automatically yet.

### A2. Discard / ignore operand
- **IDs:** E01, E02, E06, E10, E12, E13.
- **Responsibility:** distribution over `Piecewise`, cartesian products,
  recursion into generic nodes, otherwise-case preservation.
- **Semantics:** replaces a computed sub-value with an empty/identity value
  or drops a term.
- **Defect class:** silently dropped mathematical content.

### A3. Operator / constant substitution in a named rule
- **IDs:** R01 (sign inversion in `literal_rational`), E05 (`cond_and`→`cond_or`),
  RD02 (divide→multiply by pivot), RD04 (nullspace sign), RD05 (half divisor),
  RD06 (lcm without gcd).
- **Responsibility:** arithmetic identities and sign conventions.
- **Defect class:** wrong values that still type-check and often still
  "look plausible" — exactly what exact-arithmetic oracles must catch.

## B. Generated conventional operators

Applied per unique source line (first matching operator wins), `--generate`:

| ID | Pattern | Replacement | Defect class |
|---|---|---|---|
| `eq0/ne0`, `eq1/ne1` | `== 0` / `!= 0` / `== 1` / `!= 1` | flip equality | boundary / zero-test |
| `lt0/le0`, `gt0/ge0` | `< 0` / `> 0` / `<= 0` / `>= 0` | flip strictness | boundary |
| `and_to_or`, `or_to_and` | `&&` / `\|\|` | flip connective | precondition |
| `true/false_to_*` | `return true;` / `return false;` | flip verdict | decision |
| `rat1/rat0_to_*` | `Rational{1}` / `Rational{0}` / `Rational(1)` | flip constant | identity element |
| `plus1/minus1_to_*2` | `+ 1` / `- 1` | off-by-one | loop bound / index |

- **Validity constraints:** anchor line must occur exactly once in the file;
  lines starting with `//` or `*` are skipped; build failure → INVALID.
- **Known limitations:** no loop-bound (`++`→`+=2`), assignment, or
  return-value operators yet; string literals containing the pattern are not
  excluded (build catches syntax errors only); first-match-per-line caps
  density. These are Phase 4/10 extensions.
- **Duplicate prevention:** each line yields at most one generated mutant;
  catalog IDs and generated IDs (`Gnn_…_L<line>`) are disjoint namespaces.

## C. Not yet implemented (Phase 4 backlog)

Mathematical semantic operators beyond the catalog: sign/nonzero decision
flips (`has_positive` ↔ `has_negative`), budget-ceiling weakening
(`limits.exceeds` → always false), dispatch/fallback swaps (family solver
order in `ode_families`), representation mutations (ascending ↔ descending
coefficient order in `DensePoly`), deletion mutations (remove a whole
normalization pass — survival rate per mutation.md §25). The consolidation
audit (`SEMANTIC_CONSOLIDATION_AUDIT.md`) is the discovery source for these:
each SC finding names an invariant whose mutation should be detected.

## D. Existing tools (retained, not duplicated)

- `tools/mutation_expand_simplify.py` — superseded by the catalog in
  `mutate.py` (17 mutants ported verbatim, anchors refreshed for E10/R04).
- `tools/mutation_patterns.py`, `tools/mutation_probe.py` — engine-patterns
  campaigns; not yet ported to the framework (Phase 10 candidate).
- `tools/mutation_runner.py` — **retired**: its target
  `src/internal/pattern_match.cpp` was deleted in consolidation Batch 2.
- `tools/mutation/` — historical results (`.txt`) and Wolfram goldens.
