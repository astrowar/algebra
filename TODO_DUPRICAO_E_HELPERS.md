# Duplication and internal helpers (measured 2026-10-23)

Code-hygiene backlog: places where the engine reimplements something it already
has, and repeated guards that deserve one internal helper instead of fifteen
hand-written copies. Nothing here is implemented yet; every line reference below
was read, not remembered.

**Method.** A clone detector over `src/` and `include/`: 6-line normalized
windows, dropped when they were mostly `#include` / `namespace` / braces, kept
when they spanned two or more files. Every surviving family was then read by
hand; the include-block clones and the parameter-list echoes (three tier
functions with the same six parameters) are deliberately *not* listed below —
they are not worth a helper.

```
saldo estimado se os lotes 1 e 2 forem feitos: ~140 linhas a menos em src/,
e uma classe de defeito (expoente estreitado, R24) fechada por construção
em ~15 call sites.
```

---

## 1. The one that is a defect risk, not cosmetics: exponent and degree guards

Exponents in the tree are `int64`. Every place that reads one writes its own
guard, and the guards disagree. This is the family that produced ISSUES **R24**
(`simplify(x^2147483647 * x)` → `x^-2147483648`, signed overflow, UB).

### 1a. `Pow(Variable, Number)` destructuring — 10 sites, no helper

| file:line | how it reads the exponent |
|---|---|
| `src/simplify/simplify_combine_1.cpp:60` | `auto p = t.rhs->num.as_int();` then **checked** int64 add (fixed in R24) |
| `src/simplify/simplify_term.cpp:82` | `if (e) return static_cast<int>(*e);` — **no range check: still narrows** |
| `src/simplify/simplify_fractions.cpp:40` | int64 map, ok |
| `src/manipulation/coefficient.cpp:76` | int64, compared against 0/1 |
| `src/elementary/elementary_sign.cpp:72` | int64, parity test |
| `src/manipulation/collect.cpp:35` | returns `-1` sentinel when it does not fit (fixed in R24) |
| `src/manipulation/expand.cpp:41` | rejects `< 0` or `> 64`, ok |
| `src/eliminate/eliminate_resultant.cpp:76` | `kMaxResultantVarDegree` bound added in R24 |
| `src/eliminate/eliminate_1.cpp:54` | int64 |
| `src/solve/solve_2.cpp:100` | int64 |

**Still open:** `src/simplify/simplify_term.cpp:83`. `degree_of` keeps the
exponent in an `int` with no guard. Effect measured: ordering, not value —
`collect(x^2147483648*x + x^2, "x")` prints `x^2 + x^2147483649`, i.e. the term
with the largest degree sorts last, because its degree wrapped. A wrong value is
one code change away from that line.

### 1b. Monomial degree — four walkers, no shared helper

| site | what it computes |
|---|---|
| `src/rational/rational_form.cpp:15` | `monomial_degree(Monomial) -> int64_t` (file-local) |
| `src/equality/equality_poly_tier.cpp:69-71` | same sum, inline, inside the tier |
| `src/manipulation/apart_2.cpp:56` | `factor_degree` — max exponent of one var (public `detail::apart`) |
| `src/manipulation/apart_1.cpp:24,29` | `mon.find(var)` → `it->second` idiom |
| `src/manipulation/apart_2.cpp:65` | idem |
| `src/manipulation/apart_3.cpp:142,152,173` | idem, three more copies, each `static_cast<int>(it->second)` |

The `static_cast<int>` in `apart_3` is guarded in practice by a bound checked
above it (`deg >= num_eqs` refuses), but the guard and the cast live three lines
apart in three different functions.

### 1c. Proposed helpers (lot 1)

```cpp
// include/algebra/expr/expr_shape.hpp  (novo; ou expr.hpp)
// true quando o nó é Pow(Variable, Number) com expoente utilizável;
// devolve o expoente em int64 e deixa o chamador decidir o teto de índice.
[[nodiscard]] auto as_var_power(const Expr& e, std::string& var,
                                std::int64_t& exponent) -> bool;

// include/algebra/polynomial/polynomial_ops.hpp
[[nodiscard]] auto degree_of_var(const Monomial& m, std::string_view var)
    -> std::int64_t;
[[nodiscard]] auto monomial_degree(const Monomial& m) -> std::int64_t;
[[nodiscard]] auto max_total_degree(const CoefficientMap& m) -> std::int64_t;
struct  MonomialLess { auto operator()(const Monomial&, const Monomial&) const -> bool; };
```

Why this is the first lot: it deletes the *shape* the R24 defect lived in. One
place decides what "fits an index" means.

Gate: `DEF-08` already pins the exponent contract. Falsification for the
refactor: put the narrowing back inside `as_var_power` and watch `DEF-08` fail
with `x^-2147483648` in the message — that proves the helper is on the path used
by `simplify`, `expand` and `collect`, not a parallel implementation.

---

## 2. Reimplementations of things the library already has

| duplicated thing | sites | what should exist / already exists |
|---|---|---|
| text key for a `NumValue` (`ostringstream`, `max_digits10` for reals) — byte-identical bodies, different names, and both feed **term ordering and equality keys** | `src/canonicalize/canonicalize_detail.cpp:16` (`format_number`), `src/simplify/simplify_term.cpp:93` (`to_key_str`) | one `detail::expr::num_key(NumValue)`. Two independent oracles of "same number" that can drift silently is a defect risk, not style |
| rational gcd, three versions | `src/simplify/simplify_fractions.cpp:75` (`gcd_of_two`, `__int128`-guarded, refuses when the result leaves int64), `src/manipulation/factor_terms.cpp:35` (local `gcd_int` lambda), `include/algebra/numeric/rational_number.hpp:17` (`Rational::gcd`) | keep the `gcd_of_two` semantics (it is the only one that refuses instead of overflowing) as `detail::numeric::gcd_exact`, point the others at it |
| `f^k` as a manual `mul_map` loop with overflow handled in the caller | `src/manipulation/apart_3.cpp:163` and `:198` | `detail::polynomial::pow_map(const CoefficientMap&, std::int64_t)` (does not exist) with the refusal inside |
| `tan(u)` recognition, written twice | `src/trig/trig_reduce_1.cpp:70`, `src/elementary/elementary_trig.cpp:347` | one recognizer in `detail::trig_rewrite`; the two copies already differ in how they treat nested `tan` |

---

## 3. Support code copied between tiers and witnesses

| block | sites | identical lines |
|---|---|---|
| "exact tiers require exact (Int/Rational) constants; a Real leaf gates them off" — diagnostic string + `UnknownReason` + `rec.record` + return | `src/equality/equality_rational_tier.cpp:36`, `src/equality/equality_poly_tier.cpp:34`, `src/elementary/elementary_tier.cpp:28` | 6× |
| build the per-symbol sign-region mask from the context | `src/equality/equality_rational_tier.cpp:99`, `src/equality/equality_poly_tier.cpp:95`, `src/elementary/elementary_tier.cpp:94` | 5× |
| Cartesian-product odometer over witness grids | `src/rational/rational_witness.cpp:75`, `:130`, `src/domain/domain_witness.cpp:86` | 5× |
| Gaussian elimination over rationals | `src/manipulation/apart_2.cpp:15` (`solve_linear_system`, 40 linhas), `src/eliminate/eliminate_resultant.cpp:200` (`determinant_of`, 33 linhas) | esqueleto de pivô/eliminação; representaçōes diferentes (`Rational` vs `UExpr`) —ganho menor, risco maior: deixar por último |

Proposed helpers:

```cpp
// equality tiers
[[nodiscard]] auto exact_leaf_gate(const Expr& a, const Expr& b,
                                   EqualityResult& r,
                                   detail::proof::ProofRecorder& rec) -> bool;
[[nodiscard]] auto symbol_regions(const EqualityContext& context)
    -> std::map<std::string, unsigned>;
// witnesses
auto advance_odometer(std::vector<std::size_t>& idx,
                      const std::vector<std::string_view>& values) -> bool;
```

The exact-leaf gate carries a user-visible diagnostic string in three copies
today; if one is reworded, the three tiers stop explaining themselves the same
way. That is the argument for the helper.

---

## 4. Reuse that is already correct — do not "fix" it

Recorded so a future pass does not undo it:

- `detail::canonicalize::has_division` is used by `simplify` (3 sites) instead of
  a second division walker.
- `polynomial::add_term` (7 files), `mul_map` / `div_map`, `divide`: overflow
  refusal already flows through them, and the callers check the return.
- `RationalForm::{zero, one, constant, from}` used by 6 files; no caller
  reconstructs an empty-map form by hand.
- `Expr::too_deep()` at 12 entry points. The refusal *shape* differs per return
  type (`UExpr` unchanged, `nullopt`, `changed = false`); unifying it would need
  a macro and is not a win.
- `Expr::free_variables()`, `depth()`, `clone()` are the only walkers; no file
  rolls its own version of them.

---

## 5. Execution order, and how each step proves itself

1. **Lote 1 — `as_var_power` + `degree_of_var`/`monomial_degree`/`max_total_degree`,
   and fix the `static_cast<int>` at `src/simplify/simplify_term.cpp:83`.**
   Closes the R24 shape. Prove: `DEF-08` green, and falsified when the helper is
   given the narrowing back. Measure `simplify` / `collect` / `apart` before and
   after — `x^2 + x^2147483649` should become `x^2147483649 + x^2` once `degree_of`
   stops wrapping.
2. **Lote 2 — `num_key`, `gcd_exact`, `pow_map`, `tan` recognizer.**
   Prove: `DEF-04` (printing/keys), `VP/AP` (values through `cancel`, `together`,
   factorization), `TR` suite for `tan`. Falsification: make `gcd_exact` skip the
   int64 guard and watch the overflow tests in `expression_overflow_tests.cpp`.
3. **Lote 3 — `exact_leaf_gate`, `symbol_regions`, `advance_odometer`.**
   Prove: `algebra_equality_tests` (380 assertions) and the witness paths; the
   gate text appearing three times disappears from `grep`.
4. **Lote 4 — unify the Gaussian skeleton.** Only after `AP` and `EL` both have
   regression tables pinned; this one touches two subsystems at once.

After each lot: `cmake --build --preset gcc` (0 warnings, `-Wshadow` on),
`ctest --test-dir build-gcc` (2/2), `ctest --preset sanitize`, `clang-tidy` with
the include args documented in `.clang-tidy`, and `sh tests/check_ownership.sh`.

Related: ISSUES.md R24 (the defect this family produced),
`TODO_ROBUSTEZ_E_HIGIENE.md` §6b (defense by construction),
`ALL_TESTS_CATALOG.md` (DEF/VP/ROB counts to re-measure after each lot).

---

## 6. Progresso (2026-10-23)

**Feito — Lotes 1 e 2 inteiros**, mais o reconhecimento de `Apply` que estava fora de escala:

| Lote | Entregue | Chamadas substituídas |
|---|---|---|
| 1 — int64 shape readers | `include/algebra/expr/expr_shape.hpp` (+ shim `expr_shape.hpp`, `src/expr/expr_shape.cpp`): `as_int_power`, `as_var_power` (shape e por-variável), `VarPower` | 32 em `simplify_term`, `simplify_combine_1`, `simplify_fractions`, `simplify`, `expand`, `collect`, `coefficient`, `parts`, `apart_1/2/3`, `eliminate_1`, `eliminate_resultant`, `equality_poly_tier`, `rational_form` |
| 2 — numeric key | `detail::expr::num_key(const NumValue&)` em `expr/expr_print.hpp` | os dois corpos duplicados (`format_number` em canonicalize, `to_key_str` em simplify_term) |
| 2 — GCD | `detail::numeric::gcd_exact` / `rational_gcd` em `numeric/numeric_detail.hpp` (+ shim) | `gcd_of_two` de `simplify_fractions` (era o `Rational::gcd` privado duplicado); `factor_terms` |
| 2 — polinômio | `degree_of_var`, `monomial_degree`, `max_total_degree`, `degree_in_var`, `pow_map` em `polynomial/polynomial_detail.hpp` | `monomial_total_degree` (`rational_form`), `max_total_degree` (`apart_2`), três loops de `mul_map` repetido em `apart_3` |
| extra — apply | `detail::expr::as_apply` | ~20 reconhecimentos de `Apply(name, x)` em `trig_reduce_1`, `elementary_trig`, `simplify_elementary` |

**Correções ao plano** (o que a leitura atenta mudou):

- §2 pedia para *criar* `degree_of` em `expr_shape.hpp`; ele **já existia** como `static`
  em `simplify_term.cpp:91`. O trabalho real foi torná-lo `int64` com saturação (a ordem de
  termos embrulhava grau) e dar ao `exponent()` público o sentinel `-1` para expoente fora
  do `int` — o mesmo padrão de `detail::collect::degree_in`, que já era correto.
- §3 decidia se `pow_map` limitaria o grau: **não limita.** `mul_map` já recusa o que não
  consegue representar; um segundo número na frente seria um segundo teto para desencontrar —
  `apart_3` tinha um literal `2147483647` exatamente nesse lugar.
- `Rational::gcd` público continua `constexpr` e não pode chamar `gcd_exact`. A duplicação
  permanece **por motivo declarado**; quem precisa recusar em vez de estourar usa
  `detail::numeric::rational_gcd`.
- `num_key` ficou em `expr/expr_print.hpp`, não `expr_shape.hpp`: é formatação de número, e as
  gates do DEF-04 já olham essa impressão. A regra "chave ≠ forma de exibição" está comentada
  na função — `print()` de um `Rational` continua `p / q` porque o parser precisa reler a saída.

**O que a extração expôs** (que era o ponto):

- `ISSUES.md R25` — `solve` lia o grau do termo como `int` e usava esse valor para dimensionar
  *e* indexar um vetor denso de coeficientes: `solve(1073741824 * x^2147483648)` → SIGSEGV.
  Gate `DEF-09` (3 checagens), refalsificado ao reintroduzir o narrowing (`algebra_tests SEGFAULT`).
- `ISSUES.md R26` — `factor_terms` re-sementava o GCD de coeficientes sempre que ele chegava a
  1, fatorando polinômios primitivos (`3x²+5x+7` → `3*(x²+5/3x+7/3)`). Gate `A04b` (2 checagens).
- Gate novo de não-regressão: `tools/diff_probe.cpp` — uma fonte, duas bibliotecas (pré e pós
  refactor via `git worktree`), corpus de 61 expressões × ~30 APIs. Sobre o corpus compartilhado,
  a **única** diferença de comportamento é a correção de `R26`; as duas entradas que derrubavam a
  biblioteca pré-refactor estão sob `#ifndef PROBE_LEGACY` para a comparação fechar inteira.
- `ISSUES.md R27` (2026-10-23) — o mesmo par de leitores divergente apareceu em `simplify`:
  `term_coeff` contava o `Neg` aninhado dentro de um `Mul` como coeficiente e `shape_of`/`mul_non_num_parts`
  deixavam-no dentro do termo, então o sinal era reaplicado ao recombinar. `expand((x+1)^2*(x-1)^2)`
  voltou `x⁴+18x³−62x²+1` (valor −87 em x=2 onde a entrada é 9) e quatro strings de `derivative`
  estavam pinando o resultado errado (`d/dx sin x·cos x` = 1). O corpus do probe ganhou 10 dessas
  formas: 122 linhas de 1706 diferem entre HEAD e a correção (`expand`, `collect`, `horner_form`,
  `factor_terms`, quatro `derivative`), cada uma conferida por diferença finita.

**Resta.** Lote 3: `try_to_poly` triplicado (`coefficient.cpp`, `collect.cpp`, `horner_form.cpp`),
`build_coefficients` ≡ `map_to_sorted_coeffs`, `coefficient_list` ≈ `to_coefficient_list`. É o
único lote com mudança de comportamento plausível (o teto de 512 monomiais embutido em dois dos
três `try_to_poly`), por isso entra com o diff probe já montado. Lote 4 (esqueleto de Gauss
`AP`/`EL`) segue atrás.

Lote 5 (aberto por `R27`, fechado em classe por `R29` e `R30`, 2026-10-23): **cinco**
leitores independentes da mesma travessia de monômio — `detail::simplify::term_coeff`
(coeficiente), `shape_of` (lambda dentro de `combine_add_terms`), `mul_non_num_parts` (o termo
sem coeficiente), `term_key` (chave de agrupamento) e `strip_var` em
`src/manipulation/collect.cpp` (o resto do termo depois de consumir as potências de `var`) —
cada um descendo `Mul`/`Neg`/`Pow` por conta própria. `R27` foi justamente a
divergência entre o primeiro e o segundo: os dois precisam concordar sobre onde mora um `Neg`
aninhado, e nada no código diz que precisam. Unificar em uma travessia só
(`split_term(const Expr&) -> { NumValue coeff; std::vector<const Expr*> rest; std::string key; }`)
fecha a classe; é lote com mudança de comportamento plausível, então entra com o diff probe
rodando antes e depois. A classe não é hipótese: os três defeitos do lote de 2026-10-23 são a
mesma divergência alcançada por caminhos distintos — `R27` (`term_coeff` conta o `Neg`,
`shape_of` o deixa dentro), `R29` (`flatten_add` distribui o menos um nível e o termo opaco
volvia a ser lido pelos mesmos dois leitores) e `R30` (`strip_var` devolvia `nullptr` para o
`Neg` consumido e o chamador lia `1`). Medido: 156 de 1497 comparações de valor corrompidas no
corpus do diff probe antes do lote, 0 depois. `simplify_low` (`src/simplify/simplify_low.cpp`)
foi escrito de propósito sobre os leitores que já existem — `flatten_negated`, `build_sum`,
`combine_mul_terms`, `combine_add_terms` — para não acrescentar um sexto. `build_sum` também
substituiu a dobra `Add`/`Sub` que estava inlinhada em `combine_add_terms`: agora há uma só.
