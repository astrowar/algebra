# §2.02 General Formulas — Strategy Map & Verification

Where each formula of the general-integration table lives inside the Integration
Engine v2 technique hub, what has been measured, and where the honest limits are.

> Hub design: `src/integration_engine/engine.cpp` (tier banner above `solve()`).
> Decomposition substrate: `PRODUCT_PAIR_DECOMPOSITION.md`.
> Acceptance tests: `tests/integration_engine_tests.cpp` sections **IE**, **GF**;
> `tests/hyperbolic_inverse_trig_tests.cpp` sections **HB/HR/HX/RG/IP/ID**
> (the family-parity matrix below); every acceptance runs through the
> derivative oracle — never by printed form.

---

## 1. Formula → strategy map

| # | Formula | Hub home | Status / test |
| --- | --- | --- | --- |
| 1 | ∫a·f = a∫f | Tier 1 `linearity_scale` / `scale_div` | ✅ GF-01 |
| 2 | linearity over sums | Tier 1 `linearity_sum` | ✅ GF-02 |
| 3 | d/dx ∫f = f | not a strategy — the oracle every result passes (`confirmed()`, §14) | ✅ pinned implicitly by all check_ok |
| 4 | ∫f′ = f | registry rows + Tier 2 kernels recognise exact derivatives shape-wise (sec·tan closes as sec) | ✅ GF-03 |
| 5 | by parts once | Tier 4 `by_parts` (LIATE) | ✅ GF-04 |
| 6 | repeated/tabular by parts | Tier 4 recursion | ✅ GF-05 |
| 7 | change of variable | Tier 2/3 `u_subst`, `u_quotient`, `u_subst_groups` | ✅ GF-06..08, IE-96..98 |
| 8 | ∫fⁿf′ ; n=−1 → log | Tier 2 pow-family chain reversal (+ registry log row) | ✅ GF-07/08 |
| 9 | ∫(af+b)ⁿf′ | Tier 6 `affine_pow` | ✅ GF-09 |
| 10 | ∫f′/√(af+b) | Tier 6 `reciprocal_power` / `u_quotient` power mode | ✅ GF-10/10b |
| 11 | ∫(f′φ−φ′f)/φ² = f/φ | Tier 3b `quotient_rule` (§2.02 recogniser, exact-differential search) | ✅ GF-11/11b; wrong-sign variant refuses (GF-11c) |
| 12 | ∫(f′φ−φ′f)/(fφ) = ln(f/φ) | Tier 3b `log_quotient_rule` (pairs of the denominator via `product_pairs`) | ✅ GF-12/12b |
| 13 | ∫dx/(f(f±φ)) split identity | rational instances close through Tier 9 `rational_split_rule` (apart); symbolic f/φ splits out of scope | ◐ partial, documented |
| 14 | ∫f′/√(f²+a) | Tier 6 asinh/atan family rows | ✅ GF-13 |
| 15 | ∫f/((f+a)(f+b)) | Tier 9 `rational_split_rule` → apart + linearity + reciprocal rows | ✅ GF-14/14b; also closes IE-79 (was a refusal) |
| 16 | reduction f/(f+φ)ⁿ | polynomial families only: Tier 7 `recip_sq_reduction`, trig powers | ◐ partial, documented |
| 17 | ∫f′/(p²+q²f²) | unit case Tier 6 `atan_rule`; general exact-rational p,q: `atan_general_rule` | ✅ GF-15/15b; irrational scale declines (GF-15c) |

◐ = deliberately partial: the formula is stated for arbitrary f and φ; the hub
implements its polynomial/rational instantiations and refuses the rest honestly.

## 2. Candidate recognisers (#11/#12): how they search

Both recognisers turn the integral equation into an **exact differential
condition** searched over the expression's own structure:

- `quotient_rule`: denominator must present as φ²; candidate f's are collected
  from the numerator tree (Variables/Applications **and their negations** —
  (sin x − x cos x)/x² has f = −sin x); the condition f′φ − φ′f ≟ numerator must
  hold decisively; the built F = f/φ still passes `confirmed()`.
- `log_quotient_rule`: every structural pair (A,B) of the denominator (from
  `product_pairs`) is a candidate factorisation; d/dx ln(A/B) = (A′B − AB′)/(AB),
  so the numerator must BE that difference; both orientations feed the condition.

### Oracle strictness (measured, load-bearing)

The equality engine answers **Unknown** on inequalities these plain — it cannot
refute cos x·x − sin x ≟ cos x·x + sin x. Under the suite's customary
"!= NotEqual" oracle, wrong candidates would ride Unknown past `confirmed()` and
ship fabricated primitives (observed: `x/x` returned verified). Candidate
selection therefore demands DECISIVE evidence only, cheapest first:

1. structural equality;
2. algebraic zero difference — `simplify(expand(a−b))` folds to the number 0
   (this recovers genuinely-equal conditions needing distribution:
   eˣ·x − eˣ ≟ (x−1)·eˣ proves, while the wrong variant stays −2·sin x ≠ 0);
3. the engine's decisive `Equal`.

Missing a real match is an honest refusal; shipping a fabricated primitive is not.

## 3. Hyperbolic parity (registry rows, derivatives, relations)

Registry (`funclib`) now carries the full hyperbolic family alongside the
inverse-trig rows:

| Function | ∫f(x)dx (direct row) | d/dx | anti_composed (chain reversal) |
| --- | --- | --- | --- |
| sinh | cosh(x) | cosh(u)·u′ | cosh(g) |
| cosh | sinh(x) | sinh(u)·u′ | sinh(g) |
| tanh | log(cosh(x)) | u′/cosh(u)² | log(cosh(g)) |
| asinh | x·asinh(x) − √(1+x²) | u′/√(1+u²) | — |
| acosh | x·acosh(x) − √(x²−1) *(new)* | u′/√(u²−1) | — |
| atanh | x·atanh(x) + log(1−x²)/2 *(new)* | u′/(1−u²) | — |

Inverse trig: atan/asin/acos rows complete; `acot` derivative added
(−u′/(1+u²), the mirror of atan) — HD-06 pins it. Tests: HY-01..06 (integrals
incl. the relation fold as integrand), HD-01..08 (derivatives against closed
forms via zero-difference).

Relations already folded by `simplify`: the hyperbolic Pythagorean
**cosh²(u) − sinh²(u) → 1** (any argument; HD/HY measure it) and the odd/even
negation rules for the family. The identity-retry tier (10) gives these folds a
second audience at integration time: `cosh(x)^2-sinh(x)^2` integrates as the
constant 1 (HY-05) because no rule reads the unfolded difference directly.

## 4. Technique hub (current ladder)

```
Tier 1   identities & linearity            algebraic, zero search
Tier 2   direct chain-reversal kernels     O(tree), registry-backed
Tier 3   grouped u-sub + reversed quotients product_pairs enumeration,
                                           #11/#12 recognisers (strict oracle)
Tier 4   by_parts                         LIATE-guided recursion
Tier 5   shape rules                      powers, reciprocals, affine composites
Tier 6   registry direct rows             per-function primitives
Tier 7   reductions                       families at n−1
Tier 8   trigonometric machinery          identities, squares, power reductions
Tier 9   rational decomposition bridge    apart() feeding linearity (#15)
Tier 10  identity retry                   re-enter the hub on simplify(e)
```

One-directional discipline: specialised before general, at every recursion depth —
each sub-integral re-enters the same hub. The shared budget bounds all tiers;
exhaustion reports ResourceLimit, never a non-elementary claim.

## 5. Honest limits (unchanged, restated)

- Structural visibility only: constant-scale variants like ½·f·f′ outside a
  structural split remain unmatched unless a kernel reaches them.
- Fractional exponents stay atomic in the bag.
- #13/#16 with symbolic f/φ are refused, not guessed; their polynomial
  instantiations go through apart/reductions.
- `atan_general_rule` demands EXACT rational p, q (perfect squares up to 10¹²);
  an irrational scale declines rather than smuggling a Real coefficient into an
  exact pipeline.
- Affine inner hyperbolics (`sinh(3x)`, `cosh(3x)`) have no row yet — the affine
  kernels cover exp and trig only; pinned as refusals by HB-03/HB-04.
- `acot` has a derivative row but no integration row; pinned as refusal IP-06.
- Candidate recognisers (#11/#12) demand decisive evidence (structural,
  algebraic zero-difference, or engine `Equal`) — a match the equality engine
  can only answer Unknown for stays a refusal, by design (§2).