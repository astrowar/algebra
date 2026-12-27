# Inventário: `if` selecionando os novos enums → `switch/case`

**Data:** 2026-12-26 · **Baseline:** `build-passo2` (Release, `-j12`) `ctest` 45/45
antes e depois. **Escopo:** `src/**/*.cpp` (128 arquivos) + headers internos
relevantes (`src/internal/*.hpp`).

## Os "novos enums"

Criados na migração `NodeType` plano → `NodeIdentity` por famílias
(`74d75048` + `nodes-passo2`): `NodeFamily` e os 10 enums de família em
`include/symmath/core/node/types/*.hpp`:

| Família | Enumeradores (sem `Count`) |
|---|---|
| Numeric | Rational, Complex, Approximate, Extended, SpecialFunction (reservado) |
| Atomic | Symbol, Constant |
| Algebraic | Add, Mul, Pow, RootOf |
| Functional | Fn, Lambda, Apply |
| Evaluation | Hold, Inactive |
| Structural | List, Piecewise |
| Calculus | Derivative, Integral, Limit, Sum, Product, Series |
| LinearAlgebra | Matrix, Tensor (reservado) |
| Logic | Boolean, Relation, LogicalOp |
| Quantum | Commutator, AntiCommutator, Adjoint, TensorProduct (toda reservada) |

Seleção aparece como `is_kind`/`is_any_of`, `== identity_of(...)`,
`.type() == identity_of(...)`, `.family == NodeFamily::…` ou predicados
`is_numeric`/`is_atomic`/… (estes últimos: **0 ocorrências** em `src/`).

## Regras aplicadas

1. **Despacho** (`if`/`else if` ou escada de early-returns sobre a *mesma*
   expressão de identidade, com ≥2 enumeradores) → `switch` por
   `identity.family` + `switch` interno por `static_cast<FamilyEnum>(subtype)`,
   **cobrindo todos os itens da família** (tratados + não tratados;
   guardas de aridade/payload ficam dentro do `case`). Reservados e
   sentinelas `Count` recebem `break`/fallback explícito. É o idiom já
   usado em `src/core/node/node_identity.cpp` e `node_properties.cpp`.
2. **Função de um único enumerador** → o nome da função deve conter o nome
   do enumerador (ex.: `same_symbol`, `flatten_algebraic_add`).
3. Guardas únicas (`if (is_kind(X))` sem alternativa) e predicados
   `is_any_of` de uma só condição não são despacho: **não convertidos**.
   Cadeias sobre *expressões diferentes* também não são despacho sobre
   um enum: deixadas.

## Conversões feitas (despacho → switch)

- `src/core/expression.cpp` — `node_category`, `node_construct_payload`,
  `node_destroy_payload`, `Node(const Node&)`, `Node(Node&&)`, `expr_equal`.
- `src/core/equivalence.cpp` — `fold_principal_powers`, `compare_payload`,
  `hash_expression_impl`, `payload_alpha_equal`, `alpha_impl`.
- `src/core/format.cpp` — `dump`, `collect_nonzero_roots`.
- `src/core/head.cpp` — `head`; `src/core/numeric_core.cpp` —
  `numeric_from_expression`; `src/core/complexity.cpp` —
  `estimate_footprint`; `src/core/node_invariants.cpp` —
  `invariants_hold`; `src/core/serialization.cpp` — `append_payload`,
  `parse_node` (payload).
- `src/numeric/num_detail.cpp` — `eval_node`, `sample_node`, `gauss_lit`.
- `src/numeric/transcendent.cpp` — `numv_leaf`, `numv_evaluate_node`.
- `src/inequalities/analysis.cpp` — `eval_exact`, `eval_double`, `classify`.
- `src/linalg/vector_geometry.cpp` — `rational_tree_value`.
- `src/algebra/expand.cpp` — `expand_children`, `expand_node`,
  `combine_powers`, `piecewise_expand_node`.
- `src/algebra/arith_fold.cpp` — `normalize_container`, `fold_exact`.
- `src/algebra/complex.cpp` — `reduce_node`; `src/algebra/structural.cpp` —
  `eval_numeric_node`; `src/algebra/simplify_detail.cpp` — `rf_from_expr`.
- `src/algebra/rational_reduce.cpp` — `collect_product_factors`,
  `distribute_sums`; `src/algebra/groebner.cpp` — `parse_poly`.
- `src/algebra/trigonometric.cpp` — guardas Evaluation de `expand_tree`,
  `reduce_tree`, `to_exp_tree`, `to_trig_tree`, `power_tree`.
- `src/calculus/integ_detail.cpp` — `read_poly`; `src/calculus/integ_trigpow.cpp`
  — `hyperbolic_definition_pass`; `src/calculus/limit_detail.cpp` — `eval_at`,
  `parse_expr`; `src/calculus/diff_detail.cpp` — `classify_node`;
  `src/calculus/series.cpp` — `collect_window_ok`;
  `src/calculus/calc_detail.cpp` — `combine_same_base_powers`.
- `src/internal/ast_args.cpp` — `binder_of`, `is_finite_real_term`,
  `finite_real_sign`; `src/internal/rat_z.cpp` — `leaf_atom_key`, `rat_of`;
  `src/internal/walk.cpp` — `rebuild_levels`, `rebuild_post`;
  `src/internal/poly_canon.cpp` — `append_leaf_key`, `canon_polynomial`,
  `rat_of`; `src/internal/complex_rules.cpp` — `complex_candidate`;
  `src/internal/power_rules.cpp` — `power_candidate`;
  `src/internal/rat_detail.cpp` — `literal_rational_of`;
  `src/internal/positivity.hpp` — `provably_positive_core`;
  `src/internal/free_symbols.hpp` — `collect_free_into`;
  `src/internal/binders.hpp` — `calculus_binder`.
- `src/engine/definitions.cpp` — `subject_of`; `src/engine/rules.cpp` —
  `folded_constant_value`.

## Renames feitos (regra 2 — um único enumerador)

| Arquivo | Antes → Depois | Enumerador |
|---|---|---|
| `src/numeric/num_detail.cpp` | `same_var` → `same_symbol` | Atomic::Symbol |
| `src/algebra/groebner.cpp` | `validate_vars` → `validate_symbol_vars`, `var_position` → `symbol_position`, `max/min_var_position` → `max/min_symbol_position` | Atomic::Symbol |
| `src/solver/ode_exact.cpp` | `flatten_sum` → `flatten_algebraic_add` | Algebraic::Add |
| `src/solver/ode_special.cpp` | `monomial_factor` → `monomial_mul_factor`, `monomial_of` → `monomial_mul_of` | Algebraic::Mul |
| `src/solver/solve_detail.cpp` | `read_product_monomials` → `read_algebraic_mul_monomials`, `is_structural_zero` → `is_rational_zero` | Algebraic::Mul / Numeric::Rational |

## Inventário completo (leitura dos 128 `.cpp`)

Cadeias de despacho encontradas pela varredura por módulo (contagem de
cadeias `if`/`else-if` + escadas early-return sobre a mesma identidade):

| Módulo | Cadeias | Convertidas nesta passada |
|---|---|---|
| algebra | 22 | 17 |
| calculus | 29 | 7 |
| core + internal + engine | 48 | 37 |
| numeric + solver | 34 | 5 |
| inequalities + linalg | 8 | 4 |
| **Total** | **141** | **70** |

Arquivos sem nenhuma seleção dos novos enums (sem ação): `expand_factor_detail`,
`factor` (algebra); `rational_shape`, `vector_ops` (calculus); 64 de 103
em core/internal/engine (predominantemente headers e arquivos só de
`FnKind`); `ode_advanced`, `result`, `roots`, `ode_common`, `ode_families`,
`recurrence`, `root_isolation` (numeric/solver);
`linear_programming`, `lp_detail` (linalg).

## Pendente (não convertido, com motivo)

1. **Cadeias em arquivos grandes de pipeline** (71 cadeias restantes) —
   `src/calculus/integrate.cpp` (92 condições), `src/calculus/sum_product.cpp`,
   `src/solver/ode_classify.cpp`, `src/solver/ode_exact.cpp`,
   `src/solver/ode_special.cpp`, `src/solver/solve*.cpp`,
   `src/calculus/series_extensions.cpp`: cadeias mistas (guarda de
   payload/`fn_kind`/`expr_equal` intercalada, ramificação sobre
   expressões diferentes ou fallthrough `!= Mul` com código compartilhado
   logo abaixo). Converter exige revisar função a função o contrato de
   ordem/fallthrough; não é transformação mecânica segura em lote.
2. **Escadas early-return sobre receptores diferentes** e guardas
   Evaluation/Hold fora das já convertidas — mesma razão do item 1.
3. **Renames de enum único restantes** (~150 helpers listados na
   varredura, ex.: `integ_detail::collect_poles` → Pow,
   `integrate::row_sqrt_circle` → Pow, `numv_*` já nomeados corretamente,
   `engine::zero_anchor_rule` → Fn). Muitos já têm o enumerador no nome
   (`*_pow`, `*_fn`, `*_mul`, `*_add`); os restantes são renames
   mecânicos de namespace anônimo, seguros de fazer arquivo a arquivo
   com build+ctest, mas com custo alto e benefício apenas nominal.
   Recomendado como campanha própria, com a lista da varredura como
   checklist.

## Verificação

- `cmake --build build-passo2 -j12` limpo (0 warnings novos;
  `-Wswitch-enum` ativo).
- `ctest -j12` em `build-passo2`: **45/45**.
- Estado pós-conversão (grep em `src/` + `include/`): 826 ocorrências de
  `switch (`, 575 linhas `static_cast<*NodeType>` (switches família/subtipo)
  em 36 arquivos, e 100 linhas `if`/`else if` com `is_kind`/`is_any_of`
  restantes (guardas únicas e cadeias pendentes do item 1).
