# Pattern Matching — 200 Implementation Tests for `algebra` (C++20)

> **Status:** Specification / implementation roadmap, **not** a record of passing tests.  
> **Scope:** 200 **new** acceptance cases beyond the 30 structural tests supplied by the project author.  
> **Design target:** Preserve `match()` as a strict structural matcher; add opt-in algebraic/variadic/context-aware matching rather than silently changing existing semantics.

## 1. Goals and compatibility contract

Your current 30 tests capture repeated, complex subtrees and require *structural* matching: for example `(x+y)` differs from `(y+x)`. **Keep all 30 tests unchanged.** This document adds 200 independent cases grouped into ten suites of 20. In this plan, the expected outcome is a **match/no-match result**, not necessarily a claim that a mathematical simplification is valid globally.

### Semantics (critical)

- `structural`: compare ASTs exactly, modulo only the parser's already-documented construction rules; metavariables match a single complete subtree; repeated occurrences must bind to structurally identical subtrees. **No** simplification, associativity, commutativity or mathematical identities.
- `ac`: opt-in associative/commutative matching for `Add` and `Mul` only, including *nonempty operand grouping*. Do not reorder function arguments or treat `Sub`, `Div`, `Pow` as AC. Distinct solution bindings may be valid; do not require a unique one unless expressly specified.
- `sequence`: proposed future API with `name...` as a sequence metavariable in **function argument lists**, supporting empty sequences. This is *not currently supported* by the ordinary expression parser; implement a dedicated `Pattern` parser or AST.
- `conditional`: match a structural pattern and accept only when an explicitly supplied type or mathematical predicate is proven from the context. Lack of proof means **no match**; do not guess using numeric sampling.
- `egraph`: match against expressions represented as equal within a particular e-class after running explicitly chosen rewrites under a stated domain policy. Do not treat mathematical equality as structural equality.

### Domain policy

Default correctness target: real-valued **exact** arithmetic and `SameDomain` for equivalence claims. Rules such as `x/x -> 1`, `sqrt(x^2)->x`, `log(x*y)->log(x)+log(y)` and `2*tan(x)/(1+tan(x)^2)->sin(2*x)` require guards. Assumptions in tests must be checked for consistency and must entail every guard used. `x/x` is defined only for `x != 0`.

### Expected failure rules

- Ordinary negative tests must return `matched == false` with no partial bindings exposed.
- If parsing or a resource budget fails, return a **distinct error status** (`ParseError`, `ResourceLimit`, etc.), not `matched=false` as if a normal comparison completed.
- E-graph and AC tests with multiple solutions should validate a witness by instantiating the pattern and comparing under the chosen equivalence relation; do not assert a specific arbitrary traversal order.
- Unless otherwise stated, identifiers such as `x`, `y`, `z` inside the pattern are **literal symbols**; only names in the metavariable column bind. Expressions use the project's usual arithmetic syntax.

## 2. Suggested test interfaces

The current helper stays usable:

```cpp
// Already available in the project:
test::expect_match(target, pattern, {"a"}, expected_bool);
```

For the new suites, consider adding these *proposed* helpers (not existing APIs):

```cpp
struct MatchCase {
    std::string_view target;
    std::string_view pattern;
    std::vector<std::string> metavariables;
    bool expected;
};

// Returns the entire binding map for positive matches.
test::expect_match_bindings(target, pattern, {"a", "b"},
                            {{"a", "x+1"}, {"b", "y"}});

// Optional future engines, separate from structural `match`.
test::expect_match_ac(target, pattern, {"a"}, expected);
test::expect_match_sequence(target, pattern, {"rest..."}, expected);
test::expect_match_conditional(target, pattern, {"a"},
                               assumptions, predicate, expected);
test::expect_ematch(target, pattern, {"a"}, assumptions,
                    enabled_rules, expected);
```

**Fixture rules:** preserve original AST construction for structural tests; no automatic `simplify()` on inputs. Use `expect_match_bindings()` for every positive case with a uniquely specified capture. For AC, use a witness validator instead of string equality. The string `f()` in Q1 requires zero-arity calls; if the current parser does not support that syntax, construct the AST directly or mark the parser dependency.

### Implementation milestones

| Stage | Suites | Cases | Gate |
|---|---|---:|---|
| P0 | S1–S3, S5–S6 | 100 | Existing matcher / parser; no semantic rewrites |
| P2 | A1–A2 | 40 | AC matcher with finite grouping/backtracking |
| P3 | Q1 + C1 | 40 | Dedicated sequence Pattern AST, predicates and assumptions |
| P4 | E1 | 20 | E-matching, bounded rewrites, domain proofs |
| **Total** | **10 suites** | **200** | All prior stages green |

> The original 30 tests are a separate, mandatory baseline and are **not counted** in these 200.


## S1 — Structural fundamentals (P0, structural, 20 cases)

Baseline AST comparison: no rewriting, simplification, AC normalization or numeric evaluation.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-001 | `x` | `x` | `-` | **YES** | exact symbol |
| PM-002 | `x` | `y` | `-` | **NO** | distinct symbols |
| PM-003 | `0` | `0` | `-` | **YES** | integer zero |
| PM-004 | `1` | `2` | `-` | **NO** | distinct integers |
| PM-005 | `-1` | `-1` | `-` | **YES** | signed constant |
| PM-006 | `2+3` | `2+3` | `-` | **YES** | identical addition AST |
| PM-007 | `2+3` | `3+2` | `-` | **NO** | no commutative matching |
| PM-008 | `x+y` | `x+y` | `-` | **YES** | exact operands |
| PM-009 | `x+y` | `y+x` | `-` | **NO** | operand order matters |
| PM-010 | `x*y` | `x*y` | `-` | **YES** | exact operands |
| PM-011 | `x*y` | `y*x` | `-` | **NO** | operand order matters |
| PM-012 | `x^2` | `x^2` | `-` | **YES** | equal power structure |
| PM-013 | `x^2` | `x^3` | `-` | **NO** | differing exponent |
| PM-014 | `x/y` | `x/y` | `-` | **YES** | exact division |
| PM-015 | `x/y` | `y/x` | `-` | **NO** | direction of division |
| PM-016 | `sin(x)` | `sin(x)` | `-` | **YES** | exact function name |
| PM-017 | `sin(x)` | `cos(x)` | `-` | **NO** | differing function name |
| PM-018 | `f(x)` | `g(x)` | `-` | **NO** | uninterpreted function mismatch |
| PM-019 | `f(x,y)` | `f(x,y)` | `-` | **YES** | argument order unchanged |
| PM-020 | `f(x,y)` | `f(y,x)` | `-` | **NO** | function argument order unchanged |

## S2 — Capture bindings and repeated metavariables (P0, structural, 20 cases)

Successful cases must verify the complete binding map, not just matched=true. Unused metavariables remain unbound.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-021 | `x+1` | `a` | `a` | **YES** | a=x+1 |
| PM-022 | `sin(x+1)` | `sin(a)` | `a` | **YES** | a=x+1 |
| PM-023 | `x+1` | `a+1` | `a` | **YES** | a=x |
| PM-024 | `1+x` | `a+1` | `a` | **NO** | structural operand order |
| PM-025 | `x+x` | `a+a` | `a` | **YES** | a=x |
| PM-026 | `x+y` | `a+a` | `a` | **NO** | repeated capture conflict |
| PM-027 | `f(x,x)` | `f(a,a)` | `a` | **YES** | a=x |
| PM-028 | `f(x,y)` | `f(a,a)` | `a` | **NO** | repeated capture conflict |
| PM-029 | `f(x,y)` | `f(a,b)` | `a,b` | **YES** | a=x; b=y |
| PM-030 | `f(y,x)` | `f(a,b)` | `a,b` | **YES** | a=y; b=x |
| PM-031 | `f(x,x)` | `f(a,b)` | `a,b` | **YES** | a=x; b=x |
| PM-032 | `f(x,y,x)` | `f(a,b,a)` | `a,b` | **YES** | a=x; b=y |
| PM-033 | `f(x,y,z)` | `f(a,b,a)` | `a,b` | **NO** | a conflicts |
| PM-034 | `sin(x)+cos(x)` | `sin(a)+cos(a)` | `a` | **YES** | a=x |
| PM-035 | `sin(x)+cos(y)` | `sin(a)+cos(a)` | `a` | **NO** | x differs from y |
| PM-036 | `f(x,2)` | `f(a,b)` | `a,b` | **YES** | a=x; b=2 |
| PM-037 | `f(x,y)` | `f(x,a)` | `a` | **YES** | x literal; a=y |
| PM-038 | `f(z,y)` | `f(x,a)` | `a` | **NO** | literal x must match |
| PM-039 | `x` | `a` | `a,b` | **YES** | a=x; b unbound |
| PM-040 | `f(x)` | `a` | `a` | **YES** | a=f(x), entire subtree |

## S3 — Nested structures and subtree consistency (P0, structural, 20 cases)

Repeated captures use structural expression equality; caches/hashes must always confirm structural equality on collisions.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-041 | `sin(exp(x))` | `sin(a)` | `a` | **YES** | a=exp(x) |
| PM-042 | `sin(exp(x))` | `sin(exp(a))` | `a` | **YES** | a=x |
| PM-043 | `sin(exp(x))` | `cos(exp(a))` | `a` | **NO** | outer function differs |
| PM-044 | `(x+1)^2` | `a^2` | `a` | **YES** | a=x+1 |
| PM-045 | `(x+1)^2` | `a^3` | `a` | **NO** | exponent differs |
| PM-046 | `f(g(x),g(x))` | `f(a,a)` | `a` | **YES** | a=g(x) |
| PM-047 | `f(g(x),g(y))` | `f(a,a)` | `a` | **NO** | captures disagree |
| PM-048 | `f(g(x),h(g(x)))` | `f(a,h(a))` | `a` | **YES** | a=g(x) |
| PM-049 | `f(g(x),h(g(y)))` | `f(a,h(a))` | `a` | **NO** | captures disagree |
| PM-050 | `sin(x^2)+cos(x^2)` | `sin(a)+cos(a)` | `a` | **YES** | a=x^2 |
| PM-051 | `sin(x^2)+cos(x^3)` | `sin(a)+cos(a)` | `a` | **NO** | captures disagree |
| PM-052 | `(x+y)^(x+y)` | `a^a` | `a` | **YES** | a=x+y |
| PM-053 | `(x+y)^(y+x)` | `a^a` | `a` | **NO** | syntactic mismatch |
| PM-054 | `f(x+1,x+1,x+1)` | `f(a,a,a)` | `a` | **YES** | a=x+1 |
| PM-055 | `f(x+1,x+1,x+2)` | `f(a,a,a)` | `a` | **NO** | conflict in last arg |
| PM-056 | `f(g(h(x)))` | `f(g(h(a)))` | `a` | **YES** | a=x |
| PM-057 | `f(g(h(x)))` | `f(g(k(a)))` | `a` | **NO** | h != k |
| PM-058 | `(x+y)*(x+y)` | `a*a` | `a` | **YES** | a=x+y |
| PM-059 | `(x+y)*(y+x)` | `a*a` | `a` | **NO** | no AC semantics |
| PM-060 | `f(x,g(x),h(g(x)))` | `f(a,g(a),h(g(a)))` | `a` | **YES** | a=x |

## S5 — Unary signs, powers and numerical syntax (P0, structural, 20 cases)

Structural assertions must target the parsed AST representation. If parser canonicalizes unary signs, test the resulting AST rather than raw spelling.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-061 | `-x` | `-a` | `a` | **YES** | a=x |
| PM-062 | `-x` | `a` | `a` | **YES** | a=-x |
| PM-063 | `-x` | `x` | `-` | **NO** | unary sign differs |
| PM-064 | `-(-x)` | `-(-a)` | `a` | **YES** | a=x |
| PM-065 | `x-1` | `a-1` | `a` | **YES** | a=x |
| PM-066 | `1-x` | `1-a` | `a` | **YES** | a=x |
| PM-067 | `x-1` | `1-a` | `a` | **NO** | subtraction ordered |
| PM-068 | `x/2` | `a/2` | `a` | **YES** | a=x |
| PM-069 | `2/x` | `2/a` | `a` | **YES** | a=x |
| PM-070 | `x/2` | `2/a` | `a` | **NO** | division ordered |
| PM-071 | `x^y` | `a^b` | `a,b` | **YES** | a=x; b=y |
| PM-072 | `x^x` | `a^a` | `a` | **YES** | a=x |
| PM-073 | `x^y` | `a^a` | `a` | **NO** | exponent conflict |
| PM-074 | `(x+1)^y` | `a^b` | `a,b` | **YES** | a=x+1; b=y |
| PM-075 | `x^(y+1)` | `a^(b+1)` | `a,b` | **YES** | a=x; b=y |
| PM-076 | `(x+y)^2` | `a^2` | `a` | **YES** | a=x+y |
| PM-077 | `(x+y)^2` | `a^3` | `a` | **NO** | literal exponent mismatch |
| PM-078 | `-2*x` | `-2*a` | `a` | **YES** | a=x |
| PM-079 | `-2*x` | `-3*a` | `a` | **NO** | numeric coefficient mismatch |
| PM-080 | `x^(-1)` | `a^(-1)` | `a` | **YES** | a=x |

## S6 — Failures, binding rollback and resource limits (P0, structural, 20 cases)

On failure bindings must be empty (or caller-supplied bindings unchanged). Exercise repeated invocations and prohibit stale state. Add separate generated depth/size budget tests defined below.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-081 | `f(x,y,x)` | `f(a,b,a)` | `a,b` | **YES** | a=x; b=y |
| PM-082 | `f(x,y,z)` | `f(a,b,a)` | `a,b` | **NO** | failure after provisional captures |
| PM-083 | `f(x,y,y)` | `f(a,b,b)` | `a,b` | **YES** | a=x; b=y |
| PM-084 | `f(x,y,z)` | `f(a,b,b)` | `a,b` | **NO** | last capture conflict |
| PM-085 | `f(x,x,y)` | `f(a,a,b)` | `a,b` | **YES** | a=x; b=y |
| PM-086 | `f(x,y,y)` | `f(a,a,b)` | `a,b` | **NO** | first repeat mismatch |
| PM-087 | `f(g(x),h(x))` | `f(g(a),h(a))` | `a` | **YES** | a=x |
| PM-088 | `f(g(x),h(y))` | `f(g(a),h(a))` | `a` | **NO** | capture conflict deep in branch |
| PM-089 | `x+x+x` | `a+a+a` | `a` | **YES** | a=x |
| PM-090 | `x+x+y` | `a+a+a` | `a` | **NO** | final branch differs |
| PM-091 | `f(x,g(x),h(x))` | `f(a,g(a),h(a))` | `a` | **YES** | a=x |
| PM-092 | `f(x,g(y),h(x))` | `f(a,g(a),h(a))` | `a` | **NO** | middle branch conflicts |
| PM-093 | `(x+y)^2+(x+y)^3` | `a^2+a^3` | `a` | **YES** | a=x+y |
| PM-094 | `(x+y)^2+(y+x)^3` | `a^2+a^3` | `a` | **NO** | syntactic mismatch |
| PM-095 | `f(x,x,x,x,x)` | `f(a,a,a,a,a)` | `a` | **YES** | a=x |
| PM-096 | `f(x,x,x,y,x)` | `f(a,a,a,a,a)` | `a` | **NO** | late mismatch |
| PM-097 | `f(g(x,y),g(x,y))` | `f(a,a)` | `a` | **YES** | a=g(x,y) |
| PM-098 | `f(g(x,y),g(y,x))` | `f(a,a)` | `a` | **NO** | argument order mismatch |
| PM-099 | `sin(x)+sin(x)` | `a+a` | `a` | **YES** | a=sin(x) |
| PM-100 | `sin(x)+cos(x)` | `a+a` | `a` | **NO** | different subtree |

## A1 — AC addition and multiplication (P2, ac, 20 cases)

AC matching returns existence; for ambiguous bindings accept any valid substitution that re-instantiates to an AC-equivalent target. A few entries show one permitted witness, not necessarily a unique result.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-101 | `x+y` | `y+x` | `-` | **YES** | commutativity of addition |
| PM-102 | `x*y` | `y*x` | `-` | **YES** | commutativity of multiplication |
| PM-103 | `(x+y)+z` | `x+(y+z)` | `-` | **YES** | associativity of addition |
| PM-104 | `(x*y)*z` | `x*(y*z)` | `-` | **YES** | associativity of multiplication |
| PM-105 | `x+y+z` | `z+y+x` | `-` | **YES** | 3-way permutation |
| PM-106 | `x*y*z` | `z*x*y` | `-` | **YES** | 3-way permutation |
| PM-107 | `x+y` | `x*y` | `-` | **NO** | operation differs |
| PM-108 | `x-y` | `y-x` | `-` | **NO** | subtraction not AC |
| PM-109 | `x/y` | `y/x` | `-` | **NO** | division not AC |
| PM-110 | `x^y` | `y^x` | `-` | **NO** | exponentiation not AC |
| PM-111 | `f(x,y)` | `f(y,x)` | `-` | **NO** | ordinary functions not AC |
| PM-112 | `x+y` | `a+x` | `a` | **YES** | a=y |
| PM-113 | `x*y` | `a*x` | `a` | **YES** | a=y |
| PM-114 | `x+y+z` | `a+(y+z)` | `a` | **YES** | a=x is valid solution |
| PM-115 | `x*y*z` | `a*(y*z)` | `a` | **YES** | a=x is valid solution |
| PM-116 | `x+x` | `a+a` | `a` | **YES** | a=x |
| PM-117 | `x+y` | `a+a` | `a` | **NO** | repeated capture fails |
| PM-118 | `x+x+y` | `a+a+y` | `a` | **YES** | a=x |
| PM-119 | `x+y+z` | `a+a+z` | `a` | **NO** | x and y distinct |
| PM-120 | `(x+y)*(z+w)` | `(w+z)*(y+x)` | `-` | **YES** | nested AC |

## A2 — AC grouping, multiplicity and search (P2, ac, 20 cases)

Variadic grouping is opt-in AC behavior; no empty groups unless an explicit identity-aware matching mode exists. If AC syntax matches atoms only, mark grouping tests as future AC+partition.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-121 | `x+y+z` | `a+b` | `a,b` | **YES** | a=x; b=y+z is one grouping |
| PM-122 | `x*y*z` | `a*b` | `a,b` | **YES** | a=x; b=y*z is one grouping |
| PM-123 | `x+y+z+w` | `a+b` | `a,b` | **YES** | grouping permitted |
| PM-124 | `x*y*z*w` | `a*b` | `a,b` | **YES** | grouping permitted |
| PM-125 | `x+x+y` | `a+a+b` | `a,b` | **YES** | a=x; b=y |
| PM-126 | `x+y+z` | `a+a+b` | `a,b` | **NO** | no duplicate multiset element |
| PM-127 | `x*x*y` | `a*a*b` | `a,b` | **YES** | a=x; b=y |
| PM-128 | `x*y*z` | `a*a*b` | `a,b` | **NO** | no duplicate multiset element |
| PM-129 | `x+x` | `a+b` | `a,b` | **YES** | a=x; b=x |
| PM-130 | `x+y` | `a+b` | `a,b` | **YES** | either ordering valid |
| PM-131 | `(x+y)+z` | `a+z` | `a` | **YES** | a=x+y |
| PM-132 | `(x*y)*z` | `a*z` | `a` | **YES** | a=x*y |
| PM-133 | `x+y+z` | `x+a` | `a` | **YES** | a=y+z |
| PM-134 | `x*y*z` | `x*a` | `a` | **YES** | a=y*z |
| PM-135 | `x+y+z` | `x+a+b` | `a,b` | **YES** | a=y; b=z one solution |
| PM-136 | `x*y*z` | `x*a*b` | `a,b` | **YES** | a=y; b=z one solution |
| PM-137 | `x+y` | `x+a+b` | `a,b` | **NO** | do not invent empty additive capture |
| PM-138 | `x*y` | `x*a*b` | `a,b` | **NO** | do not invent empty multiplicative capture |
| PM-139 | `x+x+y+y` | `a+a+b+b` | `a,b` | **YES** | a=x; b=y |
| PM-140 | `x+x+y+z` | `a+a+b+b` | `a,b` | **NO** | multiplicity mismatch |

## Q1 — Sequence variables and variadic argument lists (P3, sequence, 20 cases)

Proposed future syntax: identifier ending in `...` denotes an ordered sequence metavariable, NOT a mathematical variable; parser/Pattern AST must distinguish it. Zero-arity requires parser support. Ambiguous sequence matching returns one valid capture with bounded backtracking.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-141 | `f(x,y,z)` | `f(seq...)` | `seq...` | **YES** | seq=[x,y,z] |
| PM-142 | `f()` | `f(seq...)` | `seq...` | **YES** | seq=[] (only if zero-arity supported) |
| PM-143 | `f(x)` | `f(seq...)` | `seq...` | **YES** | seq=[x] |
| PM-144 | `f(x,y)` | `f(a,rest...)` | `a,rest...` | **YES** | a=x; rest=[y] |
| PM-145 | `f(x)` | `f(a,rest...)` | `a,rest...` | **YES** | a=x; rest=[] |
| PM-146 | `f(x,y,z)` | `f(a,rest...)` | `a,rest...` | **YES** | a=x; rest=[y,z] |
| PM-147 | `f(x,y,z)` | `f(front...,z)` | `front...` | **YES** | front=[x,y] |
| PM-148 | `f(x,y,z)` | `f(x,middle...,z)` | `middle...` | **YES** | middle=[y] |
| PM-149 | `f(x,z)` | `f(x,middle...,z)` | `middle...` | **YES** | middle=[] |
| PM-150 | `f(x,y,z)` | `f(x,middle...,w)` | `middle...` | **NO** | literal w mismatches |
| PM-151 | `f(x,x)` | `f(a,a)` | `a` | **YES** | a=x |
| PM-152 | `f(x,y)` | `f(a,a)` | `a` | **NO** | scalar capture conflict |
| PM-153 | `f(x,y,x,y)` | `f(seq...,seq...)` | `seq...` | **YES** | seq=[x,y] |
| PM-154 | `f(x,y,x,z)` | `f(seq...,seq...)` | `seq...` | **NO** | no identical halves |
| PM-155 | `f(x)` | `f(seq...,seq...)` | `seq...` | **NO** | odd length |
| PM-156 | `f(x,y,z)` | `f(x,rest...)` | `rest...` | **YES** | rest=[y,z] |
| PM-157 | `f(x,y,z)` | `f(rest...,z)` | `rest...` | **YES** | rest=[x,y] |
| PM-158 | `f(x,y,z)` | `g(seq...)` | `seq...` | **NO** | function name differs |
| PM-159 | `f(x,y,z)` | `f(a,rest...,z)` | `a,rest...` | **YES** | a=x; rest=[y] |
| PM-160 | `f(x,y,z)` | `f(a,rest...,w)` | `a,rest...` | **NO** | trailing literal mismatch |

## C1 — Conditional, typed and semantic matching (P3, conditional, 20 cases)

The conditional API takes explicit predicates and an assumptions context; absence of proof => no match (not numeric sampling). Inconsistent assumptions should be rejected independently, not treated as a successful match.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-161 | `x^2` | `a^2` | `a` | **YES** | predicate: a is_symbol; a=x |
| PM-162 | `(x+1)^2` | `a^2` | `a` | **NO** | predicate: a is_symbol |
| PM-163 | `4^2` | `a^2` | `a` | **YES** | predicate: a is_integer_literal; a=4 |
| PM-164 | `x^2` | `a^2` | `a` | **NO** | predicate: a is_integer_literal |
| PM-165 | `sqrt(x^2)` | `sqrt(a^2)` | `a` | **YES** | assumption x>=0 and condition a>=0 |
| PM-166 | `sqrt(x^2)` | `sqrt(a^2)` | `a` | **NO** | no assumptions and condition a>=0 |
| PM-167 | `sqrt(x^2)` | `sqrt(a^2)` | `a` | **NO** | assumption x<0 and condition a>=0 |
| PM-168 | `sqrt(x^2)` | `sqrt(a^2)` | `a` | **YES** | assumption x<0 and condition a<0 |
| PM-169 | `x/x` | `a/a` | `a` | **YES** | assumption x!=0 and condition a!=0 |
| PM-170 | `x/x` | `a/a` | `a` | **NO** | no assumptions and condition a!=0 |
| PM-171 | `1/x` | `1/a` | `a` | **YES** | assumption x>0 and condition a!=0 |
| PM-172 | `1/x` | `1/a` | `a` | **NO** | assumption x==0 and condition a!=0; original undefined |
| PM-173 | `sin(x)` | `sin(a)` | `a` | **YES** | predicate: a is_symbol; a=x |
| PM-174 | `sin(x+1)` | `sin(a)` | `a` | **NO** | predicate: a is_symbol |
| PM-175 | `f(2,3)` | `f(a,b)` | `a,b` | **YES** | predicate: a,b are integer literals |
| PM-176 | `f(2,x)` | `f(a,b)` | `a,b` | **NO** | predicate: a,b are integer literals |
| PM-177 | `x^2` | `a^2` | `a` | **YES** | assumption x!=0 and condition a^2>0 |
| PM-178 | `x^2` | `a^2` | `a` | **NO** | without assumptions condition a^2>0 |
| PM-179 | `sqrt(4)` | `sqrt(a)` | `a` | **YES** | predicate: a is_nonnegative_literal; a=4 |
| PM-180 | `sqrt(-4)` | `sqrt(a)` | `a` | **NO** | predicate: a is_nonnegative_literal |

## E1 — E-matching, rewrites and proof obligations (P4, egraph, 20 cases)

E-matching is relative to the e-graph populated by an explicit, bounded rule set. Conditions cannot be erased by merging under SameDomain. Test outcomes mean pattern exists in root equivalence class; pattern variables must bind to compatible e-classes.


| ID | Target expression | Pattern | Metavariables | Match? | Required binding / rationale |
|---|---|---|---|---|---|
| PM-181 | `x+x` | `a+a` | `a` | **YES** | e-class contains 2*x; a=x |
| PM-182 | `2*x` | `a+a` | `a` | **YES** | after rewrite x+x <=> 2*x; a=x |
| PM-183 | `x*(y+z)` | `x*y+x*z` | `-` | **YES** | distributivity equality added |
| PM-184 | `x*y+x*z` | `x*(y+z)` | `-` | **YES** | factorization equality added |
| PM-185 | `sin(x)^2+cos(x)^2` | `1` | `-` | **YES** | pythagorean rewrite activated |
| PM-186 | `1` | `sin(x)^2+cos(x)^2` | `-` | **NO** | no fresh arbitrary x generation from 1 |
| PM-187 | `2*sin(x)*cos(x)` | `sin(2*a)` | `a` | **YES** | angle-double rewrite; a=x |
| PM-188 | `sin(2*x)` | `2*sin(a)*cos(a)` | `a` | **YES** | angle-double rewrite; a=x |
| PM-189 | `x^2+x` | `x*(x+1)` | `-` | **YES** | distributivity rewrite |
| PM-190 | `x*(x+1)` | `x^2+x` | `-` | **YES** | reverse distributivity |
| PM-191 | `(x+y)^2` | `x^2+2*x*y+y^2` | `-` | **YES** | binomial expansion enabled |
| PM-192 | `x^2+2*x*y+y^2` | `(x+y)^2` | `-` | **YES** | polynomial factorization enabled |
| PM-193 | `x/x` | `1` | `-` | **NO** | no assumption x!=0; strict-domain semantics |
| PM-194 | `x/x` | `1` | `-` | **YES** | assumption x!=0; strict-domain semantics |
| PM-195 | `sqrt(x^2)` | `x` | `-` | **NO** | no assumption x>=0 |
| PM-196 | `sqrt(x^2)` | `x` | `-` | **YES** | assumption x>=0 |
| PM-197 | `log(x*y)` | `log(x)+log(y)` | `-` | **NO** | no positivity assumptions (real principal log) |
| PM-198 | `log(x*y)` | `log(x)+log(y)` | `-` | **YES** | assumptions x>0,y>0 |
| PM-199 | `2*tan(x)/(1+tan(x)^2)` | `sin(2*x)` | `-` | **NO** | strict domain equivalence absent assumptions |
| PM-200 | `2*tan(x)/(1+tan(x)^2)` | `sin(2*x)` | `-` | **YES** | assumption cos(x)!=0 and trig rewrite pipeline |

## 3. Practical test runner examples

### 3.1 Existing structural API (P0)

```cpp
// PM-025: repeated metavariable must bind consistently.
test::expect_match("x+x", "a+a", {"a"}, true);

// PM-026: mismatch must reject, not replace existing a binding.
test::expect_match("x+y", "a+a", {"a"}, false);

// Inspect the actual capture, not only the returned `bool`.
test::expect_match_bindings(
    "sin(x+1)", "sin(a)", {"a"}, {{"a", "x+1"}});
```

### 3.2 AC witness validation (P2)

```cpp
// Commutativity, previously rejected by structural matching:
test::expect_match_ac("x+y", "y+x", {}, true);

// Nonempty grouping: a can bind x, b can bind (y+z).
test::expect_match_ac("x+y+z", "a+b", {"a", "b"}, true);

// Do not require a == x; multiple consistent solutions exist.
// Instead: substitute bindings into pattern and verify
// AC-equivalence to target.
```

### 3.3 Conditional matching (P3)

```cpp
// Conceptual test API; implement using the existing EqualityContext
// and sign prover rather than evaluating random sample points.
test::expect_match_conditional(
    "sqrt(x^2)", "sqrt(a^2)", {"a"},
    "x >= 0", "a >= 0", true);

test::expect_match_conditional(
    "sqrt(x^2)", "sqrt(a^2)", {"a"},
    "", "a >= 0", false);
```

### 3.4 E-matching with explicit rule set (P4)

```cpp
// Conceptual: insert target into an e-graph, saturate with only
// {distributivity} and use the root e-class for matching.
test::expect_ematch(
    "x*(y+z)", "x*y+x*z", {},
    "", {"distributivity"}, true);
```

## 4. Additional cross-cutting properties (do not count toward 200)

1. **Consistency:** on success, instantiating the pattern with returned bindings must reconstruct the target (structurally for S; modulo AC for A; via the root e-class for E).
2. **Determinism:** repeating the same structural match must return identical bindings; AC may return different *valid* bindings if the implementation does not promise a deterministic selection policy.
3. **No binding leaks:** a failed comparison leaves the caller-visible bindings empty or unchanged.
4. **No AST mutation:** the matcher must not modify the input AST or the pattern AST.
5. **No aliasing surprises:** captures referring to shared AST subtrees remain valid after the match result is moved or copied.
6. **Hash collisions:** forced hash collisions must not make structurally different trees match.
7. **Depth budget:** generated chains at 128, 256 and 512 levels must either match or stop with an explicit `ResourceLimit`, never stack-overflow or hang.
8. **Size budget:** generated trees of 1k, 10k and 100k nodes must have bounded behavior; record allocations, match duration and peak RSS.
9. **AC worst cases:** match `a+b+...` against repetitive/multi-metavariable patterns with budgets to limit combinatorial partitioning.
10. **Fuzzing:** mutate one random subtree of a known positive example; most mutations should invalidate repeated-capture matching (unless the mutation preserves structural identity).
11. **Parser precedence:** ensure `-x^2` and `(-x)^2` build their documented, distinct ASTs before matching.
12. **Original suite:** run the user's 30 existing structural tests in the same CI job as PM-001–PM-200.
13. **Domain guards:** never mark a conditional rule proven only because randomized numerical checks succeeded.
14. **No proof laundering:** e-graph union operations must not silently drop guards, particularly under `SameDomain`.
15. **Replayability:** if proof certificates are supported, replay each e-graph rule justification against the original context.

## 5. CI and tracking recommendations

Treat each case as `PASS`, `FAIL`, `XFAIL` (known missing feature), or `SKIP` (dependency unavailable). An unexpected pass (`XPASS`) should trigger review and removal of the XFAIL marker. Do not silently consider unimplemented cases to be successes.

Minimal metadata schema for tracking:

```text
id,stage,suite,engine,target,pattern,metavariables,expected,implementation_status
PM-001,P0,S1,structural,x,x,,yes,TODO
...
PM-200,P4,E1,egraph,2*tan(x)/(1+tan(x)^2),sin(2*x),,yes,TODO
```

Suggested promotion order: **P0 (100) → P2 (40) → P3 (40) → P4 (20)**. Do not expose `match_ac`, conditional matching, or e-matching through the existing structural `match()` without an explicit mode flag or separate entry point.

