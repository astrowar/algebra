# Auditoria de duplicidade e unificação — `symmath` (CAS)

Data: 2026-12-19. Escopo: `include/` + `src/` (~55k LOC). Método: 4 agentes de leitura
(`core-algebra`, `calculus`, `solver-numeric`, `linalg-api-crosscutting`), máximo 2 simultâneos,
consolidados abaixo. Nenhuma conclusão depende de um único relatório: os clusters centrais
(polinômios densos, walkers, avaliadores) aparecem em 2–3 relatórios independentes.

## Veredito

A camada de dados já está centralizada (`fn_catalog`, `notable_angles`, `canon_rat_*`,
`densepoly`, `rat_gauss_solve`, `internal/text`). A duplicidade restante está na
**mecânica**: caminhar, aritmética polinomial densa, dobrar constantes, avaliar,
eliminar, detectar ciclos — reimplementada por módulo. Estimativa consolidada,
deduplicada: **~2.500–3.500 LOC removíveis**, sem contar corpos legítimos distintos
(Cardano/Ferrari, RK/Adams, Simpson, auditoria de `ode_special`).

## 1. Denominadores comuns (primitivas genéricas que faltam)

| # | Primitiva | Dono atual (parcial) | Duplicada em |
|---|---|---|---|
| 1 | Walker pós-ordem com contexto/pre-check | `internal/walk.hpp:39,58` | 7 walkers manuais (`expand.cpp:23,48`, `trigonometric.cpp:93,147,224,377,600`, `integ_radical.cpp:106,265`, `integ_trigpow.cpp:233`, `limit_detail.cpp:101`, `diff_detail.cpp:58`) |
| 2 | Polinômio denso `Q[x]` único, ascending, template por anel | `internal/dense_rat_poly.*` | `polynomial.cpp:730-995`, `expand_factor_detail.cpp:222-520`, `integ_detail.cpp:294-318`, `integrate.cpp:2372-2561` (descending), `numeric/roots.cpp:207-304`, `limit_detail.cpp:127-286` |
| 3 | Fold exato de constantes + `integer_exponent` | `engine/rules.cpp:47-95` | 4 folds; 6 loops de potência |
| 4 | Avaliador genérico `eval<Domain>` | `numeric/num_detail.cpp:184-445` | ≥5 (`inequalities/analysis.cpp:78-224`, `linalg/vector_geometry.cpp:43-121`, `numeric/integrate.cpp:712`) |
| 5 | Eliminação genérica `rref<Grid, is_zero, normalize>` | `internal/rat_detail.cpp:126-176` | 4–5 (`linalg/solve.cpp:81,445,782`, `lp_detail.cpp:75`) |
| 6 | Fixpoint/ciclo `run_fixpoint(pass, budget_check, max)` | — | `definitions.cpp:89`, `rules.cpp:440`, `composition.cpp:92`, `patterns.cpp:343` |

Corolários baratos: predicados literais (`is_zero`/`is_number` divergem em
`add(1,-1)`); `rebuild_with`/`replace_children` pulando o depth-guard de
`rebuild_node` (correção, não só LOC); `small_sort+unique+find` ×6;
`decimal_unit`/`effective_digits`/`rat_abs` ×3–4 por TU.

## 2. Por domínio

### Álgebra/núcleo
- 3 polinômios densos com GCD Euclidiano, Horner, Ruffini, conteúdo (inclusive
  `rat_derivative` duplicado no mesmo TU, `polynomial.cpp:749` e `:951`).
- Terceiro normalizador racional `RatZ` (`trig_identities.cpp:356-570`) paralelo a
  `CanonRatForm` e `RatFn`. Unificar aritmética; **preservar** a chave EQ-23.
- 7 walkers `has_free_*`/`has_fn_node`/`mentions_var` → `any_descendant(pred)`.

### Cálculo
- U-sub: 7 mecanismos (afim, `composite_kernel`, paramétrico, trig-power, radical,
  closure, série) repetindo detectar-inner → derivar → testar `leftover ≡ scale·jacobian`
  → verificar via `confirms_antiderivative`. Proposta: `match_substitution`.
- `integrate_node` (`integrate.cpp:1470-1540`): duas cadeias `if` de 12 ramos
  quase idênticas para `Mul` e `Pow` → vetor ordenado de regras com máscara.
- `pythagorean_node` + `mirrored_pythagorean_node` são espelhos puros; idiom
  `circular`/`hyperbolic` ×3 → campos no `FnSpec`.
- Splitters de quociente ×3 (`integrate.cpp:453`, `limit_detail.cpp:594,714`).

### Solvers/numérico
- Raízes polinomiais: 5 implementações (varredura racional + Horner + deflação +
  multiplicidade). Unificar em `densepoly` template (`Rational`/`GaussianValue`),
  preservando o contrato `tried/trial_limit/capped` de `probe_rational_root`.
  O bug de sinal em `numeric/roots.cpp:186` (Cauchy) é o sintoma clássico.
- Bisseção/seed/Newton repetidos → `bisect<F>(eval, bracket, tol, budget)`.
- ODE: 3 tabelas de dispatch independentes. Unificar **classificação + validação**
  (`classify_ode`/`ode_detail`); manter solvers exatos e numéricos separados.
- `angle_family(base, period, count)` compartilhado por `trig_solve.cpp:258` e
  `cardano_detail.cpp:235` (casus irreducibilis).
- `rat_gauss_solve` já é único — não refazer; só extrair projeções.

### Linear/API transversal
- `fold_product`/`dot` divergentes: `matrix.cpp:23` dobra só folhas,
  `vector_geometry.cpp:127` dobra árvores; `dot` usa `operator*` cru, `norm_sq`
  usa `folded_dot` → resultados estruturalmente diferentes. Um `expr_fold.hpp`.
- Umbrella `include/symmath/symmath.hpp` omite `vector_geometry`, todo
  `inequalities/`, `numeric/result`, `numeric/ode_advanced`, vários `core/`.
- ~45 structs `*Result/*Outcome/*Report`, defaults de `failure` inconsistentes
  (`NotSupported` em linalg vs `None` em engine), ~40 switches `*_name()`.
  Proposta: `TaggedResult<T>` para código novo + tabela `ENUM_NAME`; migração
  gradual dos legados.
- 5 carriers numéricos com `to_double` duplicado (uma sem guarda de BigInt).

## 3. Ordem recomendada

1. Correção: `rebuild_node` (depth-guard), `expr_fold`/`dot`, predicados literais.
2. Mecânico: helpers numéricos por TU → `num_detail`; `rat_sub`/`isqrt` →
   `poly_canon`/`sqrt_detail`; `*_name()` → tabela; umbrella completo.
3. Genérico: `walk_postorder` com contexto, `run_fixpoint`, `eval<Domain>`, `rref` template.
4. Polinômios densos em `dense_rat_poly` (ascending, template) — maior gerador de defeitos.
5. Matemática, com oráculo: `match_substitution`, dispatch por tabela,
   `RatZ` sobre `CanonRatForm`.

## 4. Explicitamente NÃO unificar

- `numeric/integrate.cpp` (Simpson/tolerância) × `integrate_definite` (FTC/verificado).
- `series_sum` exata × `numeric/sum` (Wynn com limites medidos).
- Solver exato × numérico de ODE; auditoria por buckets de `ode_special`;
  `Frac` de `transcendent.cpp` × `sum.cpp`; `fold_exact` × `tidy`.

## 5. Correções aplicadas nesta rodada (2026-12-19)

Validação: `cmake --build --preset host-dev` limpo; `ctest --preset host-dev` —
**30/30 passaram**. Escopo: apenas correção/baixo risco; clusters 2, 3 (parcial),
5 e `match_substitution`/`RatZ` ficaram como trabalho futuro documentado acima.

1. **Depth-guard (correção):** `rebuild_with` (`algebra/trigonometric.cpp`) e
   `replace_children` (`internal/trig_identities.cpp`) — que copiavam o `Node`
   à mão, sem null-check nem teto de profundidade — agora delegam a
   `internal/node_build::rebuild_node` (cópia fiel do payload + `push_operand`).
2. **Helpers numéricos por TU → dono único:** `decimal_unit`, `clamp_digits`,
   `effective_digits` (canal working) e `goal_digits` (canal accuracy) em
   `numeric/num_detail.{hpp,cpp}`; `rat_abs` em `internal/rat_detail.{hpp,cpp}`.
   Migrados `numeric/{roots,integrate,ode,optimize}.cpp` e `linalg/solve.cpp`
   (nomes locais `effective_digits`/`node_digits`/`value_digits` preservados como
   wrappers de 1 linha — `integrate`/`ode` usam o canal goal, `roots`/`optimize`
   o working; a diferença é semântica, não duplicidade acidental).
3. **Morto:** `internal/stack_budget.cpp` — os dois ramos do `#if` em
   `stack_budget_max_depth()` retornavam 512; colapsado em um único retorno
   (comentário consolidado).

### Rodada 2 — baixo nível (2026-12-19, também 30/30)

4. **`expand_factor_detail.cpp` delega aos donos únicos:** `isqrt_floor`/`exact_sqrt`
   → `internal/sqrt_detail` (preservando o guard `sign()<=0` de `rat_square_root`),
   `rat_div` → `canon_rat_div`; `reciprocal_of` extinto (uso inline de `1/c`).
5. **Umbrella completo (append-only, DEC-35):** `include/symmath/symmath.hpp` ganha
   as 23 faces públicas que faltavam (vector_geometry, inequalities, result,
   algebraic/recurrence/root_isolation/ode_exact, parity/continuity/rational_shape/
   vector_ops, carriers de core) — só adições ao fim.
6. **Predicados literais → `internal/literal.{hpp,cpp}` (nova):** `integer_value`,
   `is_integer_exponent`, `is_literal`, `negative_integer_exponent`,
   `even_exponent_at_least_two`, migrados de `simplify_detail`, `trigonometric`,
   `complex` e `trig_identities`. `engine/rules.cpp::integer_literal` fica de fora
   de propósito: é fold-aware, os demais são estruturais.

### Rodada 3 — baixo nível (2026-12-19, também 30/30)

7. **Conjuntos de átomos → novo `internal/atom_keys.hpp` (header-only):**
   `sorted_unique_atoms`, `union_sorted_atoms`, `shared_atoms`, `single_shared_atom`
   (antes: collect→`small_sort`→`unique`→`find` em `polynomial`, `rational` e
   `simplify_detail`).
8. **Primitivas de fixpoint → novo `internal/fixpoint.hpp` (header-only):**
   `form_seen` e `memory_budget_exceeded`, usados por `definitions`, `rules` e
   `composition`. O **laço** não foi fundido de propósito: as paradas diferem por
   contrato (ciclo = `FailureKind` em definitions/rules, mas `converged=false` sem
   failure em composition; `patterns` usa trap e não detecta ciclo; ordens próprias
   de checagem de nós/memória/iterações).

### Rodada 4 — nível médio (2026-12-19, também 30/30)

9. **`walk_postorder` genérico em `internal/walk.hpp`:** template com contexto
   mutável (`Ctx&`), regra pós-ordem e pré-checagem opcional no nó cru
   (substituição diferente encerra a ramificação). Migrados os 5 trees de
   `algebra/trigonometric.cpp` (`expand_tree`, `reduce_tree`, `to_exp_tree`,
   `to_trig_tree`, `power_tree`) e `replace_deep`/`replace_children` de
   `algebra/structural.cpp`. Ficaram de fora `expand.cpp` (reconstrução via
   `make_*` + chamada a `expand` no nó) e `complex.cpp` (orçamento/profundidade
   no próprio laço) — semânticas próprias.

### Rodada 5 — nível médio (2026-12-19, também 30/30)

10. **Esqueleto de avaliação → novo `internal/eval.hpp` (header-only):**
    `eval_tree<Domain>` com políticas por chamador (folha, Add/Mul, potência, Fn e
    valores de Add/Mul vazios). Migrados `numeric/num_detail::sample_node` e
    `inequalities/analysis::eval_double`. Ficaram de fora, por política própria:
    os dois `eval_exact` (notáveis vs π-especiais), `eval_gauss`,
    `vector_geometry::rational_tree_value` (expoente racional/perfeito + POW-POW)
    e `limit_detail::eval_at` (canal `EvVal` próprio).

### Rodada 6 — nível médio (2026-12-19, também 30/30)

11. **Folds Q-exatos → novo `internal/expr_fold.{hpp,cpp}`:** famílias **leaf**
    (`leaf_rational`, `fold_product_leaf`, `accumulate_folded_leaf`, `fold_sum_leaf`,
    `negate_entry_leaf` — antes em `matrix.cpp`) e **deep** (`rational_tree_value`,
    `fold_product_deep`, `accumulate_folded_deep`, `combine_sub`, `fold_quotient`,
    `folded_dot` — antes em `vector_geometry.cpp`). As políticas diferem de
    propósito (`dot` público = composição pura; geometria interna exige fold):
    unificou-se o mecanismo, não a política — `dot`/`matvec`/`row_dot` **não** foram
    alterados.

### Rodada 7 — nível médio (2026-12-19, também 30/30)

12. **Passo de bisseção → novo `internal/bisect.hpp` (header-only):** `midpoint`
    e `bisect_step< Eval, GoRight >`, migrados de `solver/algebraic.cpp`
    (`isolate_positive_root`, `refine_by_sign`) e `solver/root_isolation.cpp`
    (`half_of` extinto). O laço de `numeric/roots::bisect` (tolerância, orçamento,
    witness/trace, zero exato) tem política própria e ficou intocado.

### Rodada 8 — nível alto (2026-12-19, também 30/30)

13. **Kernel Gauss-Jordan → novo `internal/eliminate.hpp` (header-only):**
    `normalize_pivot_row` + `clear_column`, usados por `internal/rat_detail::rat_rref`,
    `linalg::sld05_pivot_step` (numerador do pivô registrado ANTES de normalizar,
    preservado) e `lp_detail::pivot` (simplex). Seleção de pivô e laços LU/Doolittle
    (só eliminam abaixo da diagonal) ficaram nos chamadores, como política.

### Rodada 9 — nível alto (2026-12-19, também 30/30)

14. **Polinômio denso `Q[x]` → `densepoly` (primeira metade):** novas primitivas
    `poly_degree`, `poly_derivative`, `poly_mul`, `content_and_primitive`,
    `monic_normalize` e `poly_gcd_monic_bounded` (guarda de iterações + parte
    primitiva anti-explosão portadas literalmente de `polynomial.cpp`).
    `algebra/polynomial.cpp` agora delega `rat_deg`, `rat_derivative`, `rat_divrem`
    (preservando os casos divisor-nulo/grau-menor), `rational_primitive_part`,
    `rat_gcd` e `rat_vec_mul`; `expand_factor_detail.cpp` delega `horner`/`trim`.
    **Ficam:** `find_rational_root`/`divide_linear` (budget/cap SHC-196/231),
    `simplify_detail::poly_gcd` (CanonPoly com budget), `integ_detail` (add/mul
    densos + `ExprPoly`), `integrate.cpp` (convenção descending) e
    `numeric/roots.cpp` (sparse map + Q(i)).

### Rodada 10 — nível alto (2026-12-19, também 30/30)

15. **`RatZ`: aritmética num/den delegada, domínio de chaves preservado.**
    `ratz_mul` → `canon_rat_form_product` e `ratz_add` →
    `canon_rat_form_difference` (via conversão trivial de campos), com os mesmos
    3 `canon_poly_mul` por operação e o mesmo consumo de budget. `rat_of`, `pow_rule`
    e `atom_key_of` permanecem locais de propósito: a fusão dos domínios de chaves
    (EQ-23) é decisão registrada de não-fusão, pois mudaria quais expressões casam.

### Pendente (nível alto)

- Resto do polinômio denso (itens acima); dispatch por tabela (`integrate_node`,
  `classify_ode`/`ode_detail`).

## 6. Correções de comportamento encontradas em sondagem (2026-12-19)

- **`solve(x^5 == 0, x)` devolvia 5 `rootof`** (raiz repetida `0` publicada como 5
  raízes distintas). Causa: o `tried`-set de `probe_rational_root` suprimia a
  re-sondagem da raiz recém-deflacionada, e `root_object_set` enumerava o polinômio
  original descartando as racionais já achadas. Fix: `probe_rational_root` aceita
  `allow_repeat` (a última raiz deflacionada); `find_roots` o usa e
  `stuck_dispatch` enumera o **resíduo** fundido com `found`. Agora: `x = 0` único.
- **`solve(x^3 + a == 0, x)` recusia em `NotSupported`**: o leitor paramétrico tinha
  teto de grau 2 embutido (`read_x_term`/`read_poly_monomials`). Fix:
  `parametric_cubic_roots` em `solver_detail` (depressão + Cardano genérico
  `u+v`, `omega*u + omega²*v`, `omega²*u + omega*v`, `v = -p/3u`; guard de raiz
  tripla `p=q=0`; `Nonzero(líder)` em conditions; `Unknown` sob `Real`), ligado em
  `parametric_refusal_set`. `x^3 + a·x + b` também fecha agora.

## 7. Varredura de bugs irmãos (2026-12-19, 2 agentes read-only)

### Corrigidos (verificados com sondas, 30/30)

- **`root_isolation.cpp` publicava raiz racional repetida duas vezes** (uma exata +
  uma intervalar): o laço deflacionava uma vez por distinta, deixando cópias no
  cofator. Fix: usar `scan.residual` (já totalmente deflacionado).
- **`ferrari_rational_factorization` abandonava na primeira raiz da resolvente**
  (não-quadrada) sem tentar a próxima: ex. `t^4−4t^2+4t−1` (resolvente
  `(z−2)²(z−4)`) caía em NotSupported. Fix: loop com tried-set aceitando a
  primeira raiz positiva e quadrada.
- **Cúbico paramétrico só em forma expandida**: `read_param_cubic_coeffs` usava
  só `read_x_term` (forma `coeff·x^k`). Fix: teto de grau parametrizado em
  `convolve_monomials`/`read_poly_monomials`/`read_power_monomials`/
  `read_product_monomials`/`term_monomials` e leitor via `term_monomials(..., 3)` —
  `(x−a)^3+b`, `(x−a)(x−b)(x−c)`, `a(x−b)^3+c` fecham agora.
- **Quártico par paramétrico ausente**: novo `parametric_even_quartic_roots`
  (`y = x²` + Bhaskara paramétrica em `y`; `x = ±√y`). `x^4 + a`,
  `a·x^4 + b·x^2 + c` fecham; não-pares continuam recusados.

### Concluídos seguros (auditados, não-bugs)

`eigen::deflate_rationals` (retry com tried vazio já presente),
`certify_polynomial_structure` (existencial), `numeric::multiplicity_of`,
`ode_exact::root_multiplicity`, `squarefree_classes`, `integ_detail` (deflação
completa), `expand_factor_detail::univariate_factor`, `intersect_rational_roots`.

### Restantes (gaps documentados / features, não-bugs de leitor)

- `eigensystem` paramétrico n=3 (autovetores paramétricos — feature, MAT-05);
- `closed_residual_roots` sem resíduo cúbico: avaliado e **não fixável sem relaxar
  `residual_root_entry`** (rejeita formas trig/complexo, D28), e o resíduo pós-deflação
  não tem raízes racionais por construção — o caso MultipleRational já é coberto pela
  deflação anterior;
- `integ_detail::read_poly` teto `times > 8`: avaliado e **mantido** — é guarda de
  custo sem budget no laço (potências aninhadas podem explodir); subir às cegas
  arrisca travamento;
- desigualdades só lineares (`linear_form` por contrato); grau ≥ 5 (Abel–Ruffini);
  `kMat03MaxDim = 3` (custo/flash documentado).
