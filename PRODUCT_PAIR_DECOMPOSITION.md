# Product-Pair Decomposition & the f·f′ Pattern Check

`PRODUCT_PAIR_DECOMPOSITION.md` — what the decomposition does algebraically,
the redundancy policy behind its output, and the recipe for the fast
"does this expression have the shape f(x)·f′(x)?" check built on top of it.

> Symbol-level reference: `API.md` § Manipulation → *Product-pair decomposition*.
> Acceptance tests: `tests/product_pairs_tests.cpp` (suite section **PP**).
> Evaluation tool: `build/algebra_pairs` (`tools/product_pairs_demo.cpp`).

---

## 1. Motivation

The general-formula tables (§2.02, see `Formulas`) key most of their rules on
recognising *shape*: `∫ a·f dx = a∫f dx` wants a constant times a function;
`∫ f·f′ dx = f²/2` wants a function times its own derivative; by-parts wants a
candidate split `(u, v)` of the integrand. All three questions reduce to the
same primitive: **enumerate the decompositions f = g·h that the expression's
own structure suggests**, without searching over arbitrary scalings — which
would be infinite, since `(c·f, 1/c)` is always a valid pair.

`product_pairs(f)` answers exactly that question; `only_product_pair(f)`
promotes the answer when there is only one.

## 2. API

```cpp
#include <algebra/product_pairs.hpp>   // or <algebra/manipulation/product_pairs.hpp>

struct ProductPair {
    UExpr g;               // owned
    UExpr h;               // owned; g * h == f whenever verified
    bool  verified = false;
};

[[nodiscard]] auto product_pairs(const Expr& f) -> std::vector<ProductPair>;

// nullopt when zero pairs (nothing to decompose) or two-or-more
// (genuine ambiguity); the single structural decomposition, directly.
[[nodiscard]] auto only_product_pair(const Expr& f) -> std::optional<ProductPair>;
```

Every reported pair carries `verified`: `together(simplify(g*h))` has the same
printed form as `together(simplify(f))`. The flag exists because verification
is textual-normalisation based, not a proof — an unverified pair is still
reported so the consumer can see what the structure suggested.

## 3. The positioned-bag model

An expression is flattened into a **bag of distinct factors, each carrying a
position on the fraction line** (numerator / denominator) and an integer
multiplicity:

| Node | Contribution |
| --- | --- |
| `Mul(a,b)` | the bags of `a` and `b`, position preserved |
| `Neg(a)` | `-1` as a numerator factor; `a` keeps the position |
| `Div(n,d)` | `n`'s factors in **numerator** position, `d`'s in **denominator** position |
| `Pow(b,k)`, k ≥ 2 | base `b` with count `k` (so `x³` splits as `x · x²`, `x² · x`) |
| `Pow(b,k)`, k ≤ −2 | base `b` with count `−k`, position **flipped** |
| anything else (`Add`/`Sub`/`Apply`/leaves, `x^(1/2)`, `x^y`) | one atomic factor |

Every split of the multiplicities into two non-empty sides yields one pair.
Each side is **rebuilt as a fraction** (`Expr::div(num_part, den_part)`) — the
printer then shows `x/(x²+1)`, never the redundant wrap `x·(1/(x²+1))`. Powers
split *across* the division bar: `x²/y` yields `(x) · (x/y)`, a pair that a
reciprocal-atom model cannot express.

### Passes, in order (unioned, deduplicated)

1. **Structural** — `f`'s own bag (table above).
2. **`factor(f)`** — when algebraic factoring changes the shape
   (`x²−1 → (x−1)(x+1)`), the factored tree contributes its splits.
3. **`factor_terms(f, v)`** per free variable — common-monomial extraction
   (`x³+x → x·(x²+1)`), the GCD pass `factor()` does not reach.

Deduplication is by unordered printed keys (commutativity: `(g,h)` ≡ `(h,g)`).
Enumeration is capped at `kMaxPairs` (4096); inputs deeper than
`kMaxTransformDepth` return an empty list rather than recursing.

## 4. Redundancy policy — what is deliberately NOT reported

| Form | Why dropped |
| --- | --- |
| `(1, f)` / `(f, 1)` | multiplying by 1 asserts nothing about the shape of f |
| unit sides anywhere (`verifies` rejects `"1"`) | same reason, reached through a split |
| bare reciprocals (`h = 1/k`, side with no numerator factor) | `h·(1/k)` restates f in two places; the consumer wants `h/k`, not `h·(1/k)` — the `1/(1/h)` redundancy |
| scaling search over ℝ | infinite; out of scope by construction |

Consequence worth internalising: an **irreducible fraction with nothing
splittable returns an empty list** — `(x+1)/(x²+1)` has no decomposition, and
an honest empty list beats a fabricated `(x+1)·(1/(x²+1))`. Same for atomic
expressions like `sin(x)`.

When exactly one decomposition survives all filtering, `only_product_pair`
returns it **as the answer itself** — no list-wrapping for the caller to unwrap.
Zero and ≥2 are both `nullopt`: emptiness and ambiguity are facts about the
expression, never errors, and the function never picks a favourite.

## 5. Measured output

`algebra_pairs` showcase (all pairs verified):

```
6*x^2          → (+) 6 · x²              (+) x · 6x
(x-1)*(x+1)    → (+) (x−1) · (x+1)       ← unique: this IS the answer
x^3+x          → (+) x · (x²+1)          ← via factor_terms
x*exp(x)       → (+) x · exp(x)
(x+1)/(x²+1)   → (empty list)            irreducible, nothing to split
2*x/(x²+1)     → (+) 2 · (x/(x²+1))      (+) x · (2/(x²+1))
x²/y           → (+) x · (x/y)           power crosses the bar
x^(-2)*y       → (+) x⁻² · y
sin(x)         → (empty list)            atomic
```

## 6. Fast pattern check: does e have the shape f(x)·f′(x)?

Compose the decomposition with the library's derivative and equality oracle —
no new machinery needed:

```cpp
for (const auto& p : product_pairs(*parse(src))) {
    // both orientations: (g=f, h=f′) and (h=f, g=f′)
    for (int flip = 0; flip < 2; ++flip) {
        const UExpr& f  = flip ? p.h : p.g;
        const UExpr& fp = flip ? p.g : p.h;
        auto d = derivative(UExpr(f->clone()), "x");
        if (!d) continue;
        // the suite's oracle: structural first, engine second
        if (structurally_equal(*d, *fp)) { /* MATCH: f found */ }
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::CommonDomain;
        auto st = equals(*d, *fp, opts).status;
        // Equal → match; NotEqual → discard; Unknown → neither confirms nor denies
    }
}
```

Measured behaviour (this exact recipe):

```
sin(x)*cos(x)    MATCH    f = sin(x)       [f′ = cos(x)]
(x^2+1)*2*x      MATCH    f = x² + 1       [f′ = 2x]
sec(x)*tan(x)    no match                 ← CORRECT: sec·tan is ∫f′dx = f
                                            (formula #4), not f·f′;
                                            d/dx sec = sec·tan confirms it
sin(x)^2         no match                 pair (sin, sin); sin′ ≠ sin
2*x*cos(x^2)     no match                 ← CORRECT: u-sub shape
                                            g′(x)·f(g(x)), a different pattern
x*exp(x)         no match                 neither side derives the other
tan(x)           no match                 atomic: no pairs at all
```

The two "no match" rows that could plausibly be bugs are the point of the
exercise: the checker keeps **distinct patterns distinct**. `sec·tan` integrates
by `∫f′dx = f`; `2x·cos(x²)` by substitution; neither is `f·f′` (whose integral
is `f²/2`), and conflating them would fabricate wrong antiderivatives.

### Honest limitations

- **Structural visibility only.** `exp(x²)·2x` *is* `½·f·f′` (f = exp(x²),
  up to scale) but has no structural split — `exp(x²)` is atomic in the bag.
  Recognising it needs the candidate-generation / matching stage (Integration_v2
  doc §3), not this enumeration. Constant-scale variants (`c·f·f′`) likewise.
- **Fractional exponents stay atomic**: `sqrt(u)·u′` does not split
  (`u^(1/2)` is one atom).
- **Derivative coverage bounds confirmation**: if `derivative()` does not know
  a function, the pair yields Unknown — it neither confirms nor falsifies.
- Verification is normalised-print comparison (`together∘simplify`), sound in
  practice for the shapes involved but not a certificate; the `verified` flag
  reflects exactly that.

## 7. Where this goes next — WIRED (hub tier 3)

`u_subst_groups` (`src/integration_engine/engine.cpp`) consumes the enumeration:
when the direct chain-reversal kernels decline on a `Mul`, every structural
grouping from `product_pairs` re-runs the same test `(f(g), C·g')`. The hub in
`solve()` is now an explicit technique ladder, simplest → most complex:

| Tier | Technique | Character |
| --- | --- | --- |
| 1 | identities & linearity | algebraic, zero search |
| 2 | `u_subst`, `u_quotient` | direct kernels, O(tree), registry-backed |
| 3 | `u_subst_groups` | structural enumeration fallback (`product_pairs`) |
| 4 | `by_parts` | LIATE-guided recursion |
| 5 | shape rules (`power_rule`, …) | per-shape closed forms |
| 6 | registry direct rows | per-function primitives |
| 7 | reductions (§10) | families at n−1 |
| 8 | trig machinery | identities, squares, power reductions |

The ordering discipline is one-directional: specialised before general, at every
recursion depth too — each sub-integral re-enters the SAME hub, so no deeper
technique can outrank a shallower one inside residuals. The shared budget bounds
the enumeration as well, and `confirmed()` still vets any primitive the
fallback builds, so an honest refusal stays intact (IE-98).

What remains future work: by-parts candidates ordered through the same pairs,
the f·f′ recognition strategy above, cycle detection on the active stack (the
budget already terminates; detection would just terminate smarter), and
cross-run memoisation (Integration_v2 doc §7).