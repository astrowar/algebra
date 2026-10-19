# Pattern Matching — Complete Test Catalog (180 cases)

All structural pattern-matching tests across the three test files, organized
by source file and suite. Use this to spot duplicates and uncovered modules.

| File | Suite | Cases |
|---|---|---|
| `tests/expression_match_tests.cpp` | 30-case benchmark | #1–#30 |
| `tests/expression_match_200_tests.cpp` | P0 (S1,S2,S3,S5,S6) | PM-001–PM-100 |
| `tests/expression_match_stress_50_tests.cpp` | Stress (A–E) | S01–S50 |

**Total: 180 cases**

---

## A. 30-Case Benchmark (`expression_match_tests.cpp`)

Complex nested structures — designed before the P0/stress suites.

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| #1 | `(((x+1)*(y-2))^3+sin((x+1)*(y-2))+exp(((x+1)*(y-2))^2))/(((x+1)*(y-2))^2+1)` | `(a^3+sin(a)+exp(a^2))/(a^2+1)` | a | true | Deep nest, single capture |
| #2 | same but `(y-3)` in denominator | same | a | false | Distant mismatch |
| #3 | `(x+y)^2*(z-w)^3+(x+y)^4*(z-w)^5+sin((x+y)*(z-w))` | `a^2*b^3+a^4*b^5+sin(a*b)` | a,b | true | Multi-capture, shared subexpr |
| #4 | same but `(y+x)*(z-w)` in sin | same | a,b | false | Order-sensitive sub |
| #5 | `f(g(h(x+1),h(x+1)),g(h(x+1),h(x+1)))` | `f(g(a,a),g(a,a))` | a | true | Repeated deep capture |
| #6 | same but `h(x+2)` at second g | same | a | false | Deep mismatch |
| #7 | `(x+1)^2+((x+1)^2+((x+1)^2+((x+1)^2+(x+1)^2)))` | `a^2+(a^2+(a^2+(a^2+a^2)))` | a | true | Right-nested Add chain |
| #8 | same but `(x+2)^2` at deepest | same | a | false | Deep leaf mismatch |
| #9 | `((a+b)*(c+d))*((a+b)*(c+d))*((a+b)*(c+d))*((a+b)*(c+d))` | `x*x*x*x` | x | true | 4-way repeated Mul |
| #10 | same but last factor is `(c+d)*(a+b)` | same | x | false | Mul order matters |
| #11 | `sin(exp(log(sqrt((x^2+y^2)^3+1))))+cos(exp(log(sqrt((x^2+y^2)^3+1))))` | `sin(a)+cos(a)` | a | true | 5-level nested capture |
| #12 | same but `(y^2+x^2)` in cos side | same | a | false | Deep order-sensitive |
| #13 | `((x+1)*(y+2))^((x+1)*(y+2))+((x+1)*(y+2))^2+2^((x+1)*(y+2))` | `a^a+a^2+2^a` | a | true | Pow base=exponent |
| #14 | same but `(y+2)*(x+1)` in 2^ | same | a | false | Mul order in exponent |
| #15 | `f(x+1,y+2,x+1,y+2,x+1,y+2,x+1,y+2)` | `f(a,b,a,b,a,b,a,b)` | a,b | true | 4-way alternation |
| #16 | same but last arg `y+3` | same | a,b | false | Late mismatch |
| #17 | `(((x+1)^2+(y+2)^2)^3+sin((x+1)^2+(y+2)^2))^2` | `((a^2+b^2)^3+sin(a^2+b^2))^2` | a,b | true | Multi-capture in Pow |
| #18 | same but `(y+3)^2` in sin | same | a,b | false | Cross-capture conflict |
| #19 | `f(g(a,b),h(g(a,b),k(g(a,b),m(g(a,b),n(g(a,b))))))` | `f(x,h(x,k(x,m(x,n(x)))))` | x | true | 5-level recursive capture |
| #20 | same but `g(a,c)` at innermost | same | x | false | Recursive mismatch |
| #21 | `((((x+1)*(y+2))+((z+3)*(w+4)))^2+sin(((x+1)*(y+2))+((z+3)*(w+4))))*exp((((x+1)*(y+2))+((z+3)*(w+4)))^3)` | `(a^2+sin(a))*exp(a^3)` | a | true | 3-capture shared subexpr |
| #22 | same but `(w+5)` in exp | same | a | false | Cross-occurrence mismatch |
| #23 | `(x+y)^(z+w)+(x+y)^(z+w)+(x+y)^(z+w)` | `a^b+a^b+a^b` | a,b | true | 3-way repeated Pow |
| #24 | same but `(w+z)` in last Pow | same | a,b | false | Mul order in exponent |
| #25 | `((x+1)/(y-1))^2+sin((x+1)/(y-1))+log((x+1)/(y-1))+exp((x+1)/(y-1))` | `a^2+sin(a)+log(a)+exp(a)` | a | true | 4-way shared Div capture |
| #26 | same but `(1-y)` in exp | same | a | false | Div order matters |
| #27 | `f(g(x,y),g(x,y),h(g(x,y),g(x,y)),k(g(x,y),h(g(x,y),g(x,y))))` | `f(a,a,h(a,a),k(a,h(a,a)))` | a | true | Recursive capture tree |
| #28 | same but `g(y,x)` at deepest | same | a | false | Order in deep leaf |
| #29 | `(sin(x+1)^2+cos(x+1)^2)^((sin(x+1)^2+cos(x+1)^2))` | `a^a` | a | true | Pow self-reference |
| #30 | same but `cos+sin` reversed in exponent | same | a | false | Add order in exponent |

---

## B. P0 S1 — Structural Fundamentals (PM-001..PM-020)

Basic identity vs non-identity, no metavarars.

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| PM-001 | `x` | `x` | — | true | Variable identity |
| PM-002 | `x` | `y` | — | false | Different variable |
| PM-003 | `0` | `0` | — | true | Number identity |
| PM-004 | `1` | `2` | — | false | Different number |
| PM-005 | `-1` | `-1` | — | true | Negative number identity |
| PM-006 | `2+3` | `2+3` | — | true | Add identity |
| PM-007 | `2+3` | `3+2` | — | false | Add order-sensitive |
| PM-008 | `x+y` | `x+y` | — | true | Var Add identity |
| PM-009 | `x+y` | `y+x` | — | false | Var Add order |
| PM-010 | `x*y` | `x*y` | — | true | Mul identity |
| PM-011 | `x*y` | `y*x` | — | false | Mul order-sensitive |
| PM-012 | `x^2` | `x^2` | — | true | Pow identity |
| PM-013 | `x^2` | `x^3` | — | false | Different exponent |
| PM-014 | `x/y` | `x/y` | — | true | Div identity |
| PM-015 | `x/y` | `y/x` | — | false | Div order-sensitive |
| PM-016 | `sin(x)` | `sin(x)` | — | true | Apply identity |
| PM-017 | `sin(x)` | `cos(x)` | — | false | Different function name |
| PM-018 | `f(x)` | `g(x)` | — | false | Different function name |
| PM-019 | `f(x,y)` | `f(x,y)` | — | true | Multi-arg identity |
| PM-020 | `f(x,y)` | `f(y,x)` | — | false | Arg order-sensitive |

---

## C. P0 S2 — Capture Bindings (PM-021..PM-040)

Metavariable binding semantics.

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| PM-021 | `x+1` | `a` | a | true | Whole-expr capture |
| PM-022 | `sin(x+1)` | `sin(a)` | a | true | Capture inside Apply |
| PM-023 | `x+1` | `a+1` | a | true | LHS capture |
| PM-024 | `1+x` | `a+1` | a | false | Order: 1+x ≠ a+1 |
| PM-025 | `x+x` | `a+a` | a | true | Repeated capture, same |
| PM-026 | `x+y` | `a+a` | a | false | Repeated capture, diff |
| PM-027 | `f(x,x)` | `f(a,a)` | a | true | Apply arg repeat |
| PM-028 | `f(x,y)` | `f(a,a)` | a | false | Apply arg mismatch |
| PM-029 | `f(x,y)` | `f(a,b)` | a,b | true | Multi-capture distinct |
| PM-030 | `f(y,x)` | `f(a,b)` | a,b | true | Multi-capture any order |
| PM-031 | `f(x,x)` | `f(a,b)` | a,b | true | Same value, two names |
| PM-032 | `f(x,y,x)` | `f(a,b,a)` | a,b | true | 3-arg repeat |
| PM-033 | `f(x,y,z)` | `f(a,b,a)` | a,b | false | 3-arg conflict |
| PM-034 | `sin(x)+cos(x)` | `sin(a)+cos(a)` | a | true | Cross-op capture |
| PM-035 | `sin(x)+cos(y)` | `sin(a)+cos(a)` | a | false | Cross-op mismatch |
| PM-036 | `f(x,2)` | `f(a,b)` | a,b | true | Mixed var/num |
| PM-037 | `f(x,y)` | `f(x,a)` | a | true | Literal + capture |
| PM-038 | `f(z,y)` | `f(x,a)` | a | false | Literal mismatch |
| PM-039 | `x` | `a` | a,b | true | Extra unused metavar |
| PM-040 | `f(x)` | `a` | a | true | Capture whole Apply |

---

## D. P0 S3 — Nested Structures (PM-041..PM-060)

Deeply nested captures and consistency.

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| PM-041 | `sin(exp(x))` | `sin(a)` | a | true | 2-level capture |
| PM-042 | `sin(exp(x))` | `sin(exp(a))` | a | true | 2-level exact |
| PM-043 | `sin(exp(x))` | `cos(exp(a))` | a | false | Top fn mismatch |
| PM-044 | `(x+1)^2` | `a^2` | a | true | Pow base capture |
| PM-045 | `(x+1)^2` | `a^3` | a | false | Pow exponent mismatch |
| PM-046 | `f(g(x),g(x))` | `f(a,a)` | a | true | Apply arg consistency |
| PM-047 | `f(g(x),g(y))` | `f(a,a)` | a | false | Apply arg inconsistency |
| PM-048 | `f(g(x),h(g(x)))` | `f(a,h(a))` | a | true | Cross-arg nested |
| PM-049 | `f(g(x),h(g(y)))` | `f(a,h(a))` | a | false | Cross-arg conflict |
| PM-050 | `sin(x^2)+cos(x^2)` | `sin(a)+cos(a)` | a | true | Add + shared Pow |
| PM-051 | `sin(x^2)+cos(x^3)` | `sin(a)+cos(a)` | a | false | Add + Pow mismatch |
| PM-052 | `(x+y)^(x+y)` | `a^a` | a | true | Self-referencing Pow |
| PM-053 | `(x+y)^(y+x)` | `a^a` | a | false | Add order in exponent |
| PM-054 | `f(x+1,x+1,x+1)` | `f(a,a,a)` | a | true | 3-arg same capture |
| PM-055 | `f(x+1,x+1,x+2)` | `f(a,a,a)` | a | false | 3-arg late mismatch |
| PM-056 | `f(g(h(x)))` | `f(g(h(a)))` | a | true | 3-level nested |
| PM-057 | `f(g(h(x)))` | `f(g(k(a)))` | a | false | 3-level fn mismatch |
| PM-058 | `(x+y)*(x+y)` | `a*a` | a | true | Mul self-capture |
| PM-059 | `(x+y)*(y+x)` | `a*a` | a | false | Mul order mismatch |
| PM-060 | `f(x,g(x),h(g(x)))` | `f(a,g(a),h(g(a)))` | a | true | 3-arg recursive |

---

## E. P0 S5 — Signs, Powers, Syntax (PM-061..PM-080)

Neg, Div, Pow syntax edge cases.

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| PM-061 | `-x` | `-a` | a | true | Neg + capture |
| PM-062 | `-x` | `a` | a | true | Neg as whole capture |
| PM-063 | `-x` | `x` | — | false | Neg ≠ bare variable |
| PM-064 | `-(-x)` | `-(-a)` | a | true | Double Neg |
| PM-065 | `x-1` | `a-1` | a | true | Sub LHS capture |
| PM-066 | `1-x` | `1-a` | a | true | Sub RHS capture |
| PM-067 | `x-1` | `1-a` | a | false | Sub order mismatch |
| PM-068 | `x/2` | `a/2` | a | true | Div numerator capture |
| PM-069 | `2/x` | `2/a` | a | true | Div denominator capture |
| PM-070 | `x/2` | `2/a` | a | false | Div order mismatch |
| PM-071 | `x^y` | `a^b` | a,b | true | Pow two-capture |
| PM-072 | `x^x` | `a^a` | a | true | Pow self-reference |
| PM-073 | `x^y` | `a^a` | a | false | Pow self mismatch |
| PM-074 | `(x+1)^y` | `a^b` | a,b | true | Compound base + exp |
| PM-075 | `x^(y+1)` | `a^(b+1)` | a,b | true | Compound exponent |
| PM-076 | `(x+y)^2` | `a^2` | a | true | Compound base, literal exp |
| PM-077 | `(x+y)^2` | `a^3` | a | false | Exponent literal mismatch |
| PM-078 | `-2*x` | `-2*a` | a | true | Neg(Mul) + capture |
| PM-079 | `-2*x` | `-3*a` | a | false | Coefficient mismatch |
| PM-080 | `x^(-1)` | `a^(-1)` | a | true | Negative exponent |

---

## F. P0 S6 — Failures and Rollback (PM-081..PM-100)

Backtracking, repeated occurrences, complex failure modes.

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| PM-081 | `f(x,y,x)` | `f(a,b,a)` | a,b | true | 3-arg first=third |
| PM-082 | `f(x,y,z)` | `f(a,b,a)` | a,b | false | 3-arg conflict |
| PM-083 | `f(x,y,y)` | `f(a,b,b)` | a,b | true | 3-arg second=third |
| PM-084 | `f(x,y,z)` | `f(a,b,b)` | a,b | false | 3-arg 2nd≠3rd |
| PM-085 | `f(x,x,y)` | `f(a,a,b)` | a,b | true | 3-arg first=second |
| PM-086 | `f(x,y,y)` | `f(a,a,b)` | a,b | false | 3-arg 1st≠2nd |
| PM-087 | `f(g(x),h(x))` | `f(g(a),h(a))` | a | true | Cross-arg same capture |
| PM-088 | `f(g(x),h(y))` | `f(g(a),h(a))` | a | false | Cross-arg mismatch |
| PM-089 | `x+x+x` | `a+a+a` | a | true | 3-way Add repeat |
| PM-090 | `x+x+y` | `a+a+a` | a | false | 3-way Add mismatch |
| PM-091 | `f(x,g(x),h(x))` | `f(a,g(a),h(a))` | a | true | 3-arg recursive |
| PM-092 | `f(x,g(y),h(x))` | `f(a,g(a),h(a))` | a | false | 3-arg conflict |
| PM-093 | `(x+y)^2+(x+y)^3` | `a^2+a^3` | a | true | Add of shared-base Pows |
| PM-094 | `(x+y)^2+(y+x)^3` | `a^2+a^3` | a | false | Add of order-flipped Pow |
| PM-095 | `f(x,x,x,x,x)` | `f(a,a,a,a,a)` | a | true | 5-arg same |
| PM-096 | `f(x,x,x,y,x)` | `f(a,a,a,a,a)` | a | false | 5-arg mid mismatch |
| PM-097 | `f(g(x,y),g(x,y))` | `f(a,a)` | a | true | 2-arg same compound |
| PM-098 | `f(g(x,y),g(y,x))` | `f(a,a)` | a | false | 2-arg order flip |
| PM-099 | `sin(x)+sin(x)` | `a+a` | a | true | 2-way same Apply |
| PM-100 | `sin(x)+cos(x)` | `a+a` | a | false | 2-way different Apply |

---

## G. Stress A — Deeply Nested Repeated Captures (S01–S10)

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| S01 | `f(g(h(k(x+1))),g(h(k(x+1))))` | `f(a,a)` | a | true | 4-level deep, 2-arg |
| S02 | `f(g(h(k(x+1))),g(h(k(x+2))))` | `f(a,a)` | a | false | 4-level deep mismatch |
| S03 | `f(g(x+1,h(y)),g(x+1,h(y)),g(x+1,h(y)))` | `f(a,a,a)` | a | true | 3-arg, 3-level |
| S04 | `f(g(x+1,h(y)),g(x+1,h(y)),g(x+1,h(z)))` | `f(a,a,a)` | a | false | 3-arg, 3-level late |
| S05 | `f(x+1,g(x+1),h(g(x+1)),k(h(g(x+1))))` | `f(a,g(a),h(g(a)),k(h(g(a))))` | a | true | 4-arg recursive chain |
| S06 | same but `k(h(g(x+2)))` | same | a | false | 4-arg deep leaf |
| S07 | `f((x+y)^2,(x+y)^3,exp(x+y),log(x+y))` | `f(a^2,a^3,exp(a),log(a))` | a | true | 4-arg, Pow+Apply mix |
| S08 | same but `log(y+x)` | same | a | false | Add order in log |
| S09 | `f(f(f(x)),f(f(x)),f(f(x)))` | `f(a,a,a)` | a | true | 3-way self-nested |
| S10 | `f(f(f(x)),f(f(x)),f(f(y)))` | `f(a,a,a)` | a | false | 3-way inner mismatch |

---

## H. Stress B — Interacting Metavars (S11– S20)

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| S11 | `f(g(x,y),h(y,x),k(x,y,x))` | `f(g(a,b),h(b,a),k(a,b,a))` | a,b | true | Swapped pair across 3 args |
| S12 | same but `k(x,y,z)` | same | a,b | false | 3rd arg breaks pattern |
| S13 | `f(x+y,x-y,(x+y)*(x-y))` | `f(a+b,a-b,(a+b)*(a-b))` | a,b | true | Add/Sub/Mul composition |
| S14 | same but `(x-y)*(x+y)` order flipped | same | a,b | false | Mul order in 3rd arg |
| S15 | `f(g(x,y,z),g(z,y,x),g(y,x,z))` | `f(g(a,b,c),g(c,b,a),g(b,a,c))` | a,b,c | true | 3-var permutation cycle |
| S16 | same but 3rd is `g(y,z,x)` | same | a,b,c | false | Permutation conflict |
| S17 | `f(x,x^2,x^3,x^4,x^5)` | `f(a,a^2,a^3,a^4,a^5)` | a | true | 5-arg power tower |
| S18 | same but last is `y^5` | same | a | false | Base mismatch in tower |
| S19 | `f(x^y,y^x,x^(y^x),y^(x^y))` | `f(a^b,b^a,a^(b^a),b^(a^b))` | a,b | true | 4-arg dual Power |
| S20 | same but last is `x^(x^y)` | same | a,b | false | Base switch in 4th |

---

## I. Stress C — Nested Rational and Unary (S21–S30)

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| S21 | `f((x+1)/(y-1),sin((x+1)/(y-1)),((x+1)/(y-1))^2)` | `f(a,sin(a),a^2)` | a | true | 3-arg shared Div |
| S22 | same but `(1-y)` in Pow | same | a | false | Div flip in 3rd |
| S23 | `f(-sin(x+1),-sin(x+1),cos(-sin(x+1)))` | `f(a,a,cos(a))` | a | true | 3-arg shared Neg(Apply) |
| S24 | same but 2nd is `sin(-(x+1))` | same | a | false | Neg position differs |
| S25 | `f(sqrt(x^2+1),log(sqrt(x^2+1)),exp(log(sqrt(x^2+1))))` | `f(a,log(a),exp(log(a)))` | a | true | 3-arg recursive chain |
| S26 | same but `sqrt(x^2+2)` in 3rd | same | a | false | Deep leaf mismatch |
| S27 | `f(g(x/y),g(x/y),h(g(x/y),x/y))` | `f(a,a,h(a,b))` | a,b | true | 3-arg, two names same val |
| S28 | same but `g(y/x)` in 2nd | same | a,b | false | Div flip breaks consistency |
| S29 | `f((x/y)^z,(x/y)^z,log((x/y)^z))` | `f(a,a,log(a))` | a | true | 3-arg Pow-App |
| S30 | same but `log((y/x)^z)` | same | a | false | Div flip in log arg |

---

## J. Stress D — Literal Symbols, Functions, Arity (S31–S40)

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| S31 | `f(x,g(y),x,g(y))` | `f(x,a,x,a)` | a | true | Literal + capture interleaved |
| S32 | `f(y,g(y),y,g(y))` | `f(x,a,x,a)` | a | false | Literal var mismatch |
| S33 | `f(sin(x),cos(x),tan(x))` | `f(sin(a),cos(a),tan(a))` | a | true | 3 trig fns, same arg |
| S34 | same but `tan(y)` | same | a | false | 3rd fn arg differs |
| S35 | `f(g(x,y),g(x,y),g(x,y))` | `f(a,a,a)` | a | true | 3-arg same Apply |
| S36 | same but `g(x)` (arity 1) in 3rd | same | a | false | Arity mismatch |
| S37 | `f(x,y,z,w,x,y,z,w)` | `f(a,b,c,d,a,b,c,d)` | a,b,c,d | true | 8-arg 4-cycle |
| S38 | same but last is `f(x,y,z,w,x,y,w,z)` | same | a,b,c,d | false | Late swap |
| S39 | `f(g(x),h(g(x)),k(h(g(x))))` | `f(a,h(a),k(h(a)))` | a | true | 3-level chain |
| S40 | same but `k(h(g(y)))` | same | a | false | Deep leaf mismatch |

---

## K. Stress E — Large Compositions & Late Failures (S41–S50)

| ID | Target | Pattern | Metavars | Expected | Focus |
|----|--------|---------|----------|----------|-------|
| S41 | `f(a+1,b+2,c+3,d+4,a+1,b+2,c+3,d+4)` | `f(p,q,r,s,p,q,r,s)` | p,q,r,s | true | 8-arg 4-cycle, offset |
| S42 | same but `d+5` at pos 8 | same | p,q,r,s | false | Late offset mismatch |
| S43 | `f(g(x,y),h(x,y),k(x,y),m(x,y),n(x,y),g(x,y))` | `f(a,b,c,d,e,a)` | a,b,c,d,e | true | 6-arg, first=last |
| S44 | same but `g(x,z)` at last | same | a,b,c,d,e | false | Last breaks consistency |
| S45 | `f((x+y)^2,sin((x+y)^2),exp(sin((x+y)^2)),log(exp(sin((x+y)^2))))` | `f(a,sin(a),exp(sin(a)),log(exp(sin(a))))` | a | true | 4-arg deep chain |
| S46 | same but `sin((x+z)^2)` at deepest | same | a | false | Deep base mismatch |
| S47 | `f((x+y)*(z+w),((x+y)*(z+w))^2,((x+y)*(z+w))^3,((x+y)*(z+w))^4)` | `f(a,a^2,a^3,a^4)` | a | true | 4-arg compound Pow |
| S48 | same but `((z+w)*(x+y))^4` | same | a | false | Mul flip in 4th |
| S49 | `f(h(x),h(x),h(x),h(x),h(x),h(x),h(x),h(x))` | `f(a,a,a,a,a,a,a,a)` | a | true | 8-arg same Apply |
| S50 | same but last is `h(y)` | same | a | false | 8-arg late mismatch |

---

## Summary / Quick Dup-Scan

Potential overlap areas to check:

| Theme | Locations | Note |
|-------|-----------|------|
| Order-sensitive Add (`x+y` vs `y+x`) | PM-009, PM-053, PM-094, S08, S14 | Multiple but different nesting depth/shape |
| Order-sensitive Mul (`x*y` vs `y*x`) | PM-011, PM-059, #10, #24, S28, S30, S48 | PM-011 is bare; others compound |
| Repeated capture `a+a` | PM-025/026, PM-099/100, PM-089/090 | PM-025/026 simple; PM-099/100 are Apply; PM-089/090 are 3-way |
| Self-referencing Pow `a^a` | PM-052/053, PM-072/073, #29/30 | PM-052/072 are 2-way; #29/30 are Pow self in Add/Pow |
| Cross-arg consistency (2 args) | PM-034/035, PM-087/088, #25/26 | PM-034 is Add+Apply; PM-087 is f(g(),h()); #25 is 4-arg |
| Cross-arg consistency (3+ args) | PM-050/051, S05/06, S21/22, S25/26 | Different fn/shape combos |
| 3-way Apply repeat | PM-027/028, PM-054/055, PM-081..086, S35/36, S49/50 | PM-027 is 2-arg; PM-054/055 is 3-arg Add; PM-081.. is f(a,b,a) family; S35/S49 are Apply |
| Deep nesting (5+ levels) | #11/12, #19/20, S01/02 | #11 is 5-level sin/exp/log/sqrt; #19 is 5-level recursive; S01 is 4-level |
| 8-arg or more | S37/38, S41/42, S49/50 | Each different structure |
| Div / rational | PM-068/069/070, #25/26, S21/22, S27/28, S29/30 | PM-068/069 are simple x/2, 2/x; others are compound |
| Neg / double-Neg | PM-061..064, S23/24 | PM-061 is bare; S23 is -sin() shared |
| Function arity | PM-018/019/020, S35/36, S37/38 | PM-018/019/020 are 1-2 arg; S35/36 is g(x,y) vs g(x); S37 is 4-var |

### Modules / shapes NOT covered by any test

| Gap | Example that would test it |
|-----|---------------------------|
| Empty expression / unit `1` as multiplicative identity | `f(1, x)` vs `f(a, x)` |
| `Neg(Neg(x))` double-neg cancellation at pattern level | `f(-(-x))` vs `f(a)` — does the matcher see the double-Neg or does the parser normalize? |
| Deeply nested `Neg` chains: `-(-(-x))` | 3-level Neg |
| `0 * x` as pattern target | `f(0*x, a)` — does 0*x parse as Mul(0,x) or get simplified? |
| `x^0` / `x^1` (identity exponents) | `f(x^1, a^1)` |
| `1^x` (base-one identity) | `f(1^x, a)` |
| Nested Div: `(x/y)/(z/w)` | `f(a/(b/c), a)` — does it match a compound Div? |
| Apply with 0 args (nullary function) | `f(f(), a)` |
| Very deep single capture chain (10+ levels) | `f(a,a)` where a = 10-level nested |
| Metavar capturing a Number | `f(3, a)` where a is in pattern_vars |
| Metavar capturing a Variable (degenerate) | `f(x, a)` — binds a to the bare Variable x |
| Same metavar appearing in both lhs and rhs of a binary op | `f(a+a, a-a)` — already partially in S13 |
| Large Apply (10+ args) | `f(x,x,x,x,x,x,x,x,x,x)` vs `f(a,a,a,a,a,a,a,a,a,a)` |

---

*Generated 2026-10-14. Total: 180 structural pattern-matching tests.*
