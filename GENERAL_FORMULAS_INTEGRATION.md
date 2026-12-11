# §2.02 General Formulas — Strategy Map & Verification

Where each formula of the general-integration table lives inside the Integration
Engine v2 technique hub, what has been measured, and where the honest limits are.

> Hub design: `src/integration_engine/engine.cpp` (tier banner above `solve()`).
> Decomposition substrate: `PRODUCT_PAIR_DECOMPOSITION.md`.
> Acceptance tests: `tests/integration_engine_tests.cpp` sections **IE**, **GF**;
> `tests/hyperbolic_inverse_trig_tests.cpp` sections **HB/HR/HX/RG/IP/ID**
> (the family-parity matrix below); every acceptance runs through the
> derivative oracle — never by printed form.
> The whole table is also executable as a data file: see §6
> (`tests/data/formulas_gerais_2_02.tsv` + `tools/gen_formula_matrix.py`).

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
        + quotient_coeff_rule              #11 by undetermined coefficients (§8)
Tier 4   poly_exp_rule                     P(x)·e^(ax+b) by triangular system (§8),
                                           ahead of by_parts on purpose
        by_parts                          LIATE-guided recursion
Tier 5   shape rules                      powers, reciprocals, affine composites
Tier 6   registry direct rows             per-function primitives
        + log_affine_rule                 ∫log(ax+b) (§8)
        + scaled_chain_rule               c·u′·g(u) with exp() folding (§8)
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
- ~~Affine inner hyperbolics~~ — **closed**: `scaled_chain_rule` integrates
  `sinh(3x)`/`cosh(3x)` through the registry's `anti_composed` row; HB-03/HB-04
  flipped from refusal to integration (§8).
- Radical normalisation of nested roots (#10 factored / rational_combined rows)
  and log-quotient pairs whose denominator arrives fully expanded (#12) still
  decline — measured in §6, listed again in §9.
- `acot` has a derivative row but no integration row; pinned as refusal IP-06.
- Candidate recognisers (#11/#12) demand decisive evidence (structural,
  algebraic zero-difference, or engine `Equal`) — a match the equality engine
  can only answer Unknown for stays a refusal, by design (§2).
## 6. The §2.02 acceptance matrix (data-driven)

The formula table is now executable. One row per case lives in
`tests/data/formulas_gerais_2_02.tsv` — repo expression syntax (`^` for powers,
exact rationals, no SymPy AST notation) — and the C++ suite is generated from it:

```
python tools/gen_formula_matrix.py tests/data/formulas_gerais_2_02.tsv \
    tests/integration_formula_matrix_tests.cpp      # regenerates the test file
./build-gcc/tmp/iprobe tools/integ_matrix_probe.cpp # see below for the probe build
```

| artefact | papel |
| --- | --- |
| `tests/data/formulas_gerais_2_02.tsv` | source of truth: 431 rows (386 `integrate`, 15 `reject_binding`, 30 `formal_reference`) |
| `tools/gen_formula_matrix.py` | TSV → `tests/integration_formula_matrix_tests.cpp` (never hand-edit the generated file) |
| `tests/integration_formula_matrix_tests.cpp` | the acceptance run (`run_formula_matrix`, section *FG matrix*) |
| `tools/integ_matrix_probe.cpp` | offline probe: status + primitive + oracle per row, optional `ALGEBRA_PROFILE=1` stage timings, `ALGEBRA_SKIP=<ids>` to hop over a known-bad row |

Gate per kind — the criterion is always the derivative oracle, never printed form:

- `integrate`: `Status::Success` **and** d/dx(F) re-checks against the integrand;
  the matrix's own expected form is checked by the same oracle, so a broken row is
  reported as a row, not as an engine bug.
- `reject_binding`: the mis-bound formula must not ship a primitive that fails the
  oracle (an honest refusal counts).
- `formal_reference`: stated for arbitrary f/φ with unevaluated `Integral()`/
  `Derivative()` nodes. This grammar has no such node, so the rows are reported
  through `defer()` — visible, counted, never silently dropped.

### Measured state (gcc/MinGW release, seed 20261209 corpus)

`solved=313 declined=88 formal_deferred=30 wrong=0`
(73 declined are `integrate` rows the hub honestly refuses; 15 are the
`reject_binding` rows behaving as specified; **no fabricated primitive anywhere**).

| §2.02 # | solved | declined | total |
| --- | --- | --- | --- |
| 1 | 22 | 6 | 28 |
| 2 | 14 | 14 | 28 |
| 3 | 22 | 6 | 28 |
| 4 | 24 | 6 | 30 |
| 5 | 29 | 0 | 29 |
| 6 | 29 | 1 | 30 |
| 7 | 22 | 6 | 28 |
| 8 | 24 | 4 | 28 |
| 9 | 24 | 4 | 28 |
| 10 | 21 | 6 | 27 |
| 11 | 22 | 6 | 28 |
| 12 | 22 | 6 | 28 |
| 13 | 26 | 0 | 26 |
| 14 | 2 | 4 | 6 |
| 15 | 4 | 0 | 4 |
| 16 | 2 | 2 | 4 |
| 17 | 4 | 2 | 6 |
| **total** | **313** | **73** | **386** |

Profile (per-stage wall clock over all 386 rows): integrate ≈ 1.5 s total
(mean ≈ 4 ms/row), engine oracle ≈ 0.14 s, expected-row oracle ≈ 0.35 s. No row
exceeds ~150 ms after the fixes below; nothing hangs.

## 7. Engine bugs this matrix exposed (and their fixes)

1. **Infinite loop in polynomial GCD** — `poly_ops::divide` returned a *partial*
   quotient together with an unreduced dividend when the coefficient arithmetic
   refused mid-step (`sub_map`/`mul_map` overflow). Euclid's algorithm read the
   non-empty quotient as progress, the remainder never lost degree, and
   `gcd()` spun forever. Reproduced on `x^4 + 86x^3 + x^2 + x + 1` vs its
   derivative, where huge rational coefficients overflow; every `apart()` call on
   such a denominator hung (the four cases R07-024, R12-008/024/028 and friends).
   Fix: an aborted step now reports "nothing proved" — empty quotient, dividend
   untouched — exactly as the header already promised for `add_term` overflow;
   `gcd()` additionally carries a hard step cap (§12 discipline). Polynomial
   integrals stayed cheap throughout: the hang was never search, it was a loop.
2. **Constant monomial key** — `{var:0}` is not the constant monomial; the empty
   map is. A map keyed `{x:0}` has degree 0 but size 1, so coefficient lookups
   keyed on size missed it and the whole column came back zero (silent wrong
   algebra rather than a crash). Helper `mono_pow(var, e)` owns the convention.

## 8. New kernels added for the matrix

| kernel | formula | idea |
| --- | --- | --- |
| `quotient_coeff_rule` | #11 | `f'·φ − φ'·f ≟ P` is LINEAR in f: write f = Σcᵢxⁱ and solve the rational system — no candidate guessing. Denominator may be `φ²` or an expanded perfect square (`poly_square_root`, verified by multiplication). The system is singular by construction (f = c·φ is the kernel: it only shifts F by a constant), so `solve_particular` does rank-revealing elimination and verifies the residual before returning. |
| `log_affine_rule` | #5 | ∫log(ax+b)dx = ((ax+b)/a)·log(ax+b) − x |
| `poly_exp_rule` | #6 | ∫P(x)e^(ax+b)dx = Q(x)e^(ax+b) with (r+1)q_{r+1} + a·q_r = p_r — a triangular system instead of deep by-parts recursion. Placed BEFORE `by_parts`: the recursive tabular route burns the entire firing budget on these and never returns. |
| `scaled_chain_rule` | #8/#9/#14 shapes | ∫c·u′·g(u)dx = c·G(u), with the cofactor ratio probed by `constant_ratio`; exponentials in a product fold into one first (`exp(a)·exp(b) = exp(a+b)`), which is what the hand-expanded rows need. |

Behavior change worth naming: `sinh(3x)` and `cosh(3x)` were pinned as honest
refusals (HB-03/HB-04, "affine inner hyperbolics have no row"). The scaled-chain
kernel closes them correctly (∫sinh(3x) = cosh(3x)/3), so those two rows are now
`check_integrates`. The gap is gone; the tests say so.

## 9. What still declines (honest, unchanged in spirit)

- Symbolic parameters (`n`, `a`, `b`, `p`, `q` as free symbols): #8-004, #9-004,
  #17-005 and similar stay refusals — the pipeline is exact-rational only.
- Radical normalisation of nested roots (#10 factored/rational_combined rows).
- Log-quotient pairs whose denominator arrives fully expanded (#12: the factor
  pairs are not visible structurally).
- Atan families whose denominator is `(f)² + a` expanded out (#7/#17 stress rows).
- Domain-restricted inverse-hyperbolic branches (#14 rows needing asinh/acosh).

## 10. Stress tier vs quick run

Heavy rows are no longer paid for on every run:

| modo | comando | suíte | matriz §2.02 |
| --- | --- | --- | --- |
| rápido (padrão) | `ALGEBRA_STRESS` ausente | 142 resolvidos, 46 recusados, **213 pesados adiados** |
| com stress | `ALGEBRA_STRESS=1` | 313 resolvidos, 88 recusados |

- `test::level_enabled(level)` (`tests/framework.hpp`) decide: os níveis `stress`
  e `combined` só rodam sob `ALGEBRA_STRESS=1`; fora disso a linha passa por
  `defer()` — visível e contada, nunca some em silêncio.
- Mesma porta vale para as suítes de stress inteiras
  (`run_match_stress_50`, `run_integration_adversarial_80`): elas são registradas
  na tabela `SEC(...)` do driver com tier `stress`.
- O nível pesado é uma entrada ctest própria, não uma segunda passada no binário:
  `ctest -L stress` roda apenas essas entradas (nomes `<suíte>.stress.<id>`, com
  `ENVIRONMENT ALGEBRA_STRESS=1`). Selecionar uma delas sem a variável **falha** em
  vez de passar sem executar nada (`tests/test_sections.hpp`).

## 11. Perfil de CPU (como medir, e o que apareceu)

`gprof` existe no toolchain MinGW mas **não atribui amostras** aqui (perfil plano
vazio, "no time propagated"), e ASan/UBSan não têm runtime instalado
(`cannot find -lasan`/`-lubsan`). Então a medição foi feita de duas outras formas:

1. **`tools/api_bench.cpp`** — custo por operação nas APIs centrais (Release, -O2):

   | operação | entrada representativa | ms/op |
   | --- | --- | --- |
   | `derivative`+`simplify` | `x^x`, `(sin x)^(cos x)`, `exp(x²)` | 0.01 – 0.13 |
   | `parse` | produto/quociente aninhado grande | ~0.016 |
   | `apart` | denominador quártico irreducível | 0.23 – 0.57 |
   | `engine::integrate` | `(35x⁴+5)·cos(7x⁵+5x+8)` | 0.36 |
   | `engine::integrate` | `x⁸·e^{11x}` | ~10.4 |
   | `engine::integrate` | quociente racional grau 4/4 expandido | ~9.0 |

2. **`tools/integ_matrix_probe.cpp` com `ALGEBRA_PROFILE=1`** — soma sobre as 386
   linhas da matriz: integrate ≈ 1.47 s total (~3.8 ms/linha), oráculo do motor
   ≈ 0.14 s, oráculo das linhas esperadas ≈ 0.35 s. Depois das correções do §7,
   nenhuma linha passa de ~150 ms e nada trava.

Leitura honesta: o custo está concentrado em duas famíliass —integrais com
expoente/expansão de grau alto (`x^n·e^{kx}`, quocientes de grau 4+) — e nos
auxiliares que elas usam (`apart`, `confirmed()` via `simplify`/`equals`). A
medição por seção de stdout **não é confiável** nesse binário (stdout é
block-buffered, então o tempo cai na fronteira de flush); para atribuição por
seção seria preciso `unitbuf` ou temporização interna.
