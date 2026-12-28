# Q-11 checklist — helpers de um único enumerador sem o enumerador no nome

**Data da geração:** 2026-12-27 (branch `v2`, HEAD no início do lote Q-10/Q-11). **Lote feito neste passe:** 11 renames em 7 arquivos (marcados `Feito` na Tabela A: `arith_fold`, `trigonometric`, `integ_detail`, `integ_radical`, `integrate`, `limit_detail`, `engine/rules`), cada arquivo com build + ctest dos alvos afetados. Restam 141 pendentes na Tabela A (+ Tabelas B/C/D, abaixo). **Próximo lote (C-G01/Q-11):** 15 renames em 10 arquivos (`complex`, `expand`, `rational`, `simplify`, `simplify_detail`, `continuity`, `diff_detail`, `finite_sum`, `integ_closure`, `limit`), cada arquivo com build + ctest dos alvos afetados. Restam 126 pendentes na Tabela A (+ Tabelas B/C/D, abaixo). **Lote seguinte (2026-12-27):** 53 renames em 15 arquivos (`core/node_invariants`, `engine/rules`, `inequalities/analysis`, `inequalities/inequality_solve`, `algebra/arith_fold`, `algebra/structural`, `algebra/trigonometric`, `calculus/calc_detail`, `calculus/integ_trigpow`, `calculus/series_extensions`, `calculus/sum_product`, `calculus/series`, `calculus/integ_detail`, `calculus/integrate`, `calculus/limit_detail`), cada arquivo com build + ctest dos alvos afetados; só helpers file-local (único arquivo no repo, definição na linha citada, primeiro parâmetro `Expression`) foram renomeados neste lote — nomes também presentes em outros TUs/headers internos e linhas defasadas (`integrate.cpp` 65–68) ficaram residuais. Restam 73 pendentes na Tabela A (+ Tabelas B/C/D, abaixo). **Lote seguinte (2026-12-27, Euler-metamórfico/Q-11):** 24 renames em 11 arquivos (`calculus/integrate`, `internal/poly_canon`, `linalg/eigen`, `numeric/sum`, `solver/trig_solve`, `solver/solve_detail`, `internal/special_values`, `algebra/structural`, `algebra/arith_fold`, `numeric/ode`, `solver/ode_special`), cada arquivo com build + ctest dos alvos afetados; só helpers file-local (nome em um único arquivo no repo, sem declaração em header interno) foram renomeados — nomes compartilhados via headers internos e os arquivos `solver/ode_exact.cpp`/`solver/ode_classify.cpp` (em trabalho paralelo de generalização Euler) ficaram residuais. Restam 49 pendentes na Tabela A (+ Tabelas B/C/D, abaixo). **Lote seguinte (2026-12-27, L-COV/Q-11):** 15 renames em 5 arquivos (`numeric/num_detail`, `numeric/roots`, `solver/ode_classify`, `solver/ode_exact`, `solver/solve`), cada arquivo com build + ctest dos alvos afetados; só helpers em exatamente um arquivo em `src`/`include`/`tests`, primeiro parâmetro `Expression` e novo nome sem colisão foram renomeados — helpers compartilhados via headers internos, `run` (método genérico) e `publish_domain_condition` (primeiro parâmetro `Assumptions*`) ficaram residuais. Restam 34 pendentes na Tabela A (+ Tabelas B/C/D, abaixo). **Auditoria Q-11 (2026-12-28):** 0 renames novos — auditoria dos 34 `Pendente` restantes encontrou 18 já renomeados em `277e1c1a` (marcados `Feito` abaixo, com a linha atual da definição) e 16 irredutíveis (14 compartilhados via header interno, mais `run` genérico e `publish_domain_condition` com primeiro parâmetro `Assumptions*` — marcados `Irredutível` com o motivo na Tabela A). Restam 0 pendentes na Tabela A: 136 `Feito` + 16 `Irredutível` (Tabelas B/C/D intactas). **Auditoria Q-11 B/C/D (2026-12-28):** 3 renames novos, só na Tabela C (`subst_radicals` → `subst_pow_radicals`, `subst_radical_base` → `subst_radical_pow_base` em `src/calculus/integ_radical.cpp` e `nonzero_minus_one_declared` → `nonzero_minus_one_add_declared` em `src/calculus/sum_product.cpp`; cada arquivo com build + ctest `math_calculus`/`integration_campaign`), com linha de definição verificada no código vivo e demais entradas julgadas caso a caso: Tabela B 0 `Feito` + 16 `Irredutível` (API pública congelada) + 0 já feito; Tabela C 3 `Feito` + 32 `Irredutível` + 0 já feito; Tabela D 0 `Feito` + 19 `Irredutível` (API pública congelada) + 0 já feito. Tabela A intacta neste passe: 136 `Feito` + 16 `Irredutível` + 0 `Pendente`.
**Origem:** `docs/ENUM_SWITCH_INVENTORY.md` regra 2 e pendência 3 (~150 restantes; 10 renames já feitos, listados abaixo).
**Escopo:** `src/**/*.cpp` + `src/**/*.hpp` (headers internos). Não é editado à mão o conteúdo da tabela A — regenerar com o método abaixo antes de renomear lotes novos; marcar `Status` ao renomear.

## Método (reprodutível)

- Parser heurístico sobre o texto com comentários removidos: definição de função em coluna 0 (retorno + nome + parâmetros + `{`), brace-matching do corpo.
- Retém só funções cujo corpo menciona **exatamente um** enumerador distinto de `*NodeType::*` (exceto `Count`) e cujo nome **não** contém o enumerador em minúsculas.
- **Tabela A (alvo):** guarda desse enumerador sobre o primeiro parâmetro `Expression` nos primeiros 400 caracteres do corpo **e** nome não declarado em `include/` (helper interno, não superfície pública).
- **Tabela B:** idem, mas nome declarado em `include/` — renomear exige mudança de header/API; fora dos lotes de helper.
- **Tabela C/D:** menção única de enumerador sem guarda no primeiro parâmetro (geral, walker, fábrica) — **não** renomear em lote cego; julgar caso a caso.
- Exceção manual: `zero_anchor_rule` (fábrica com primeiro parâmetro `FnKind`, guarda `Fn` no corpo) — entra na Tabela A.

- Total detectado: **222** funções com um único enumerador e nome sem o enumerador.
- Tabela A (helpers internos): **152** (incl. exceção manual). Tabela B (públicas): **16**. Tabela C (sem guarda, internas): **35**. Tabela D (sem guarda, públicas): **19**.

## Já feitos (10 renames — `docs/ENUM_SWITCH_INVENTORY.md`)

| Arquivo | Antes → Depois | Enumerador |
|---|---|---|
| `src/numeric/num_detail.cpp` | `same_var` → `same_symbol` | Atomic::Symbol |
| `src/algebra/groebner.cpp` | `validate_vars` → `validate_symbol_vars`, `var_position` → `symbol_position`, `max/min_var_position` → `max/min_symbol_position` | Atomic::Symbol |
| `src/solver/ode_exact.cpp` | `flatten_sum` → `flatten_algebraic_add` | Algebraic::Add |
| `src/solver/ode_special.cpp` | `monomial_factor` → `monomial_mul_factor`, `monomial_of` → `monomial_mul_of` | Algebraic::Mul |
| `src/solver/solve_detail.cpp` | `read_product_monomials` → `read_algebraic_mul_monomials`, `is_structural_zero` → `is_rational_zero` | Algebraic::Mul / Numeric::Rational |

Padrão a seguir: inserir o token do enumerador (minúsculo) junto ao nome, preservando o sentido — ex. `monomial_factor` → `monomial_mul_factor`, `flatten_sum` → `flatten_algebraic_add` (família+enumerador quando ajuda). A coluna *Sugerido* abaixo usa a regra mecânica "enumerador antes do último `_segmento`" só como ponto de partida; conferir o nome real antes de renomear.

## Tabela A — helpers internos de um único enumerador (renomear lote a lote)

| # | Arquivo:linha | Atual | Enumerador | Sugerido | Status |
|---|---|---|---|---|---|
| 1 | `src/algebra/arith_fold.cpp:153` | `push_legacy_term` | Algebraic::Mul | `push_legacy_mul_term` | Feito |
| 2 | `src/algebra/arith_fold.cpp:292` | `exp_anchor_alive` | Functional::Fn | `fn_exp_anchor_alive` | Feito |
| 3 | `src/algebra/arith_fold.cpp:366` | `pi_angle` | Algebraic::Mul | `pi_mul_angle` | Feito |
| 4 | `src/algebra/arith_fold.cpp:419` | `inverse_trig_value` | Numeric::Rational | `inverse_trig_rational_value` | Feito |
| 5 | `src/algebra/arith_fold.cpp:871` | `rational_exponent_of` | Algebraic::Pow | `rational_exponent_pow_of` | Irredutível — compartilhado via header interno (arith_fold.hpp:91; consumidores integ_detail.cpp:1473 e integrate.cpp:2994) |
| 6 | `src/algebra/arith_fold.cpp:994` | `scale_by` | Numeric::Rational | `scale_rational_by` | Irredutível — compartilhado via header interno (arith_fold.hpp:126; 75 ocorrências no host, incl. definição anônima distinta em cardano_detail.cpp:115) |
| 7 | `src/algebra/complex.cpp:50` | `rat_atom` | Numeric::Rational | `rat_rational_atom` | Feito |
| 8 | `src/algebra/expand.cpp:32` | `expand_binomial_pow` | Algebraic::Add | `expand_binomial_add_pow` | Feito |
| 9 | `src/algebra/expand.cpp:69` | `expand_power_base_reciprocal` | Algebraic::Add | `expand_power_base_add_reciprocal` | Feito |
| 10 | `src/algebra/expand.cpp:83` | `expand_half_integer_power` | Algebraic::Add | `expand_half_integer_add_power` | Feito |
| 11 | `src/algebra/rational.cpp:180` | `linear_shape` | Algebraic::Mul | `linear_mul_shape` | Feito |
| 12 | `src/algebra/simplify.cpp:188` | `identity_transform` | Functional::Fn | `identity_fn_transform` | Feito |
| 13 | `src/algebra/simplify.cpp:322` | `absolute_rule` | Functional::Fn | `absolute_fn_rule` | Feito |
| 14 | `src/algebra/simplify.cpp:389` | `periodic_fold_rule` | Algebraic::Add | `periodic_fold_add_rule` | Feito |
| 15 | `src/algebra/simplify_detail.cpp:110` | `negative_integer_exponent` | Numeric::Rational | `negative_integer_rational_exponent` | Feito |
| 16 | `src/algebra/structural.cpp:645` | `as_double` | Numeric::Approximate | `as_approximate_double` | Feito |
| 17 | `src/algebra/structural.cpp:660` | `linear_step` | Numeric::Approximate | `linear_approximate_step` | Feito |
| 18 | `src/algebra/trigonometric.cpp:56` | `is_two_term_sum` | Algebraic::Add | `is_add_two_term_sum` | Feito |
| 19 | `src/algebra/trigonometric.cpp:174` | `addition_rule` | Functional::Fn | `addition_fn_rule` | Feito |
| 20 | `src/algebra/trigonometric.cpp:264` | `even_exponent_at_least_two` | Algebraic::Pow | `even_exponent_at_least_pow_two` | Feito |
| 21 | `src/algebra/trigonometric.cpp:280` | `half_angle_power` | Functional::Fn | `half_angle_fn_power` | Feito |
| 22 | `src/algebra/trigonometric.cpp:431` | `recombine_sums` | Algebraic::Add | `recombine_add_sums` | Feito |
| 23 | `src/algebra/trigonometric.cpp:502` | `exponential_conversion` | Functional::Fn | `exponential_fn_conversion` | Feito |
| 24 | `src/algebra/trigonometric.cpp:712` | `flatten_factors` | Algebraic::Mul | `flatten_mul_factors` | Feito |
| 25 | `src/algebra/trigonometric.cpp:724` | `peel_summand` | Algebraic::Add | `peel_add_summand` | Feito |
| 26 | `src/algebra/trigonometric.cpp:889` | `has_trig_surface` | Functional::Fn | `has_trig_fn_surface` | Feito |
| 27 | `src/algebra/trigonometric.cpp:1102` | `product_power_rule` | Algebraic::Mul | `product_power_mul_rule` | Feito |
| 28 | `src/algebra/trigonometric.cpp:1199` | `radicand_of_root` | Algebraic::Pow | `radicand_of_pow_root` | Feito |
| 29 | `src/algebra/trigonometric.cpp:1218` | `fuse_root_factors` | Algebraic::Mul | `fuse_root_mul_factors` | Feito |
| 30 | `src/calculus/calc_detail.cpp:252` | `collect_abs_bases` | Functional::Fn | `collect_abs_fn_bases` | Feito |
| 31 | `src/calculus/calc_detail.cpp:396` | `count_literal_invalid_log_nodes` | Functional::Fn | `count_literal_invalid_log_fn_nodes` | Irredutível — compartilhado via header interno (calc_detail.hpp:52; consumidores limit.cpp:176 e integrate.cpp:358) |
| 32 | `src/calculus/continuity.cpp:24` | `is_infinite_value` | Numeric::Extended | `is_infinite_extended_value` | Feito |
| 33 | `src/calculus/continuity.cpp:197` | `contains_log_node` | Functional::Fn | `contains_log_fn_node` | Feito |
| 34 | `src/calculus/diff_detail.cpp:253` | `rational_slope_of` | Algebraic::Mul | `rational_slope_mul_of` | Feito |
| 35 | `src/calculus/finite_sum.cpp:156` | `is_shifted_index` | Algebraic::Add | `is_shifted_add_index` | Feito |
| 36 | `src/calculus/integ_closure.cpp:53` | `has_exp_family` | Functional::Fn | `has_exp_fn_family` | Feito |
| 37 | `src/calculus/integ_closure.cpp:86` | `split_term` | Algebraic::Mul | `split_mul_term` | Feito |
| 38 | `src/calculus/integ_detail.cpp:1042` | `restricted_pole_source` | Functional::Fn | `restricted_pole_fn_source` | Feito |
| 39 | `src/calculus/integ_detail.cpp:1150` | `collect_poles` | Algebraic::Pow | `collect_pow_poles` | Feito |
| 40 | `src/calculus/integ_detail.cpp:1505` | `liate_rank` | Functional::Fn | `liate_fn_rank` | Irredutível — compartilhado via header interno (integ_detail.hpp:127; consumidor integrate.cpp:1713) |
| 41 | `src/calculus/integ_detail.cpp:1542` | `node_has_interior_pole` | Algebraic::Pow | `node_has_interior_pow_pole` | Feito |
| 42 | `src/calculus/integ_detail.cpp:1574` | `node_ray_scan` | Algebraic::Pow | `node_ray_pow_scan` | Feito |
| 43 | `src/calculus/integ_detail.cpp:1662` | `node_collect_poles` | Algebraic::Pow | `node_collect_pow_poles` | Feito |
| 44 | `src/calculus/integ_detail.cpp:2071` | `pv_definite_route` | Algebraic::Add | `pv_definite_add_route` | Irredutível — compartilhado via header interno (integ_detail.hpp:237; consumidor integrate.cpp:11135) |
| 45 | `src/calculus/integ_detail.cpp:2509` | `ray_pole_status_pi_impl` | Algebraic::Pow | `ray_pole_status_pi_pow_impl` | Feito |
| 46 | `src/calculus/integ_radical.cpp:53` | `collect_family` | Algebraic::Pow | `collect_pow_family` | Feito |
| 47 | `src/calculus/integ_radical.cpp:270` | `collect_radical_bases` | Algebraic::Pow | `collect_pow_radical_bases` | Feito |
| 48 | `src/calculus/integ_trigpow.cpp:164` | `product_data` | Functional::Fn | `product_fn_data` | Feito |
| 49 | `src/calculus/integ_trigpow.cpp:207` | `product_to_sum_node` | Algebraic::Mul | `product_to_sum_mul_node` | Feito |
| 50 | `src/calculus/integ_trigpow.cpp:263` | `hyperbolic_definition_node` | Functional::Fn | `hyperbolic_definition_fn_node` | Feito |
| 51 | `src/calculus/integrate.cpp:295` | `carries_div_zero_atom` | Algebraic::Pow | `carries_div_zero_pow_atom` | Feito |
| 52 | `src/calculus/integrate.cpp:342` | `carries_duplicate_literal_invalid_log` | Functional::Fn | `carries_duplicate_literal_invalid_fn_log` | Feito |
| 53 | `src/calculus/integrate.cpp:400` | `row_sum` | Algebraic::Add | `row_add_sum` | Feito |
| 54 | `src/calculus/integrate.cpp:1151` | `row_sqrt_circle` | Algebraic::Pow | `row_pow_sqrt_circle` | Feito |
| 55 | `src/calculus/integrate.cpp:1251` | `row_erfi_primitive` | Functional::Fn | `row_erfi_fn_primitive` | Feito |
| 56 | `src/calculus/integrate.cpp:1269` | `row_erf_primitive` | Functional::Fn | `row_erf_fn_primitive` | Feito |
| 57 | `src/calculus/integrate.cpp:1290` | `row_lambert` | Functional::Fn | `row_fn_lambert` | Feito |
| 58 | `src/calculus/integrate.cpp:1367` | `row_composite` | Algebraic::Mul | `row_mul_composite` | Feito |
| 59 | `src/calculus/integrate.cpp:1383` | `row_pow_parametric` | Functional::Fn | `row_pow_fn_parametric` | Feito |
| 60 | `src/calculus/integrate.cpp:1395` | `row_derivative_pair` | Algebraic::Mul | `row_derivative_mul_pair` | Feito |
| 61 | `src/calculus/integrate.cpp:2892` | `tower_self_rule` | Algebraic::Pow | `tower_self_pow_rule` | Feito |
| 62 | `src/calculus/integrate.cpp:2883` | `row_exponent_combine` | Algebraic::Mul | `row_exponent_mul_combine` | Feito |
| 63 | `src/calculus/integrate.cpp:2906` | `row_affine_power_reduce` | Algebraic::Mul | `row_affine_power_mul_reduce` | Feito |
| 64 | `src/calculus/integrate.cpp:3367` | `denominator_positive_under` | Algebraic::Add | `denominator_positive_add_under` | Feito |
| 65 | `src/calculus/integrate.cpp:3725` | `pi_coefficient_of` | Algebraic::Mul | `pi_coefficient_mul_of` | Feito |
| 66 | `src/calculus/integrate.cpp:4340` | `collect_abs_breakpoints` | Functional::Fn | `collect_abs_fn_breakpoints` | Feito |
| 67 | `src/calculus/integrate.cpp:4365` | `rewrite_abs_sign` | Functional::Fn | `rewrite_abs_fn_sign` | Feito |
| 68 | `src/calculus/integrate.cpp:4743` | `known_real_constant` | Algebraic::Mul | `known_real_mul_constant` | Feito |
| 69 | `src/calculus/limit.cpp:34` | `carries_approximation` | Numeric::Approximate | `carries_approximate_approximation` | Feito |
| 70 | `src/calculus/limit_detail.cpp:721` | `has_unbounded_factor` | Algebraic::Pow | `has_unbounded_pow_factor` | Feito |
| 71 | `src/calculus/limit_detail.cpp:759` | `is_sin_atom` | Functional::Fn | `is_fn_sin_atom` | Feito |
| 72 | `src/calculus/limit_detail.cpp:791` | `absorb_factor` | Algebraic::Mul | `absorb_mul_factor` | Feito |
| 73 | `src/calculus/limit_detail.cpp:875` | `squeeze_sin_linear` | Algebraic::Mul | `squeeze_sin_mul_linear` | Feito |
| 74 | `src/calculus/limit_detail.cpp:914` | `is_exp_atom` | Functional::Fn | `is_fn_exp_atom` | Feito |
| 75 | `src/calculus/limit_detail.cpp:928` | `as_exp_term` | Algebraic::Mul | `as_exp_mul_term` | Feito |
| 76 | `src/calculus/limit_detail.cpp:1152` | `difference_of_reciprocals` | Algebraic::Add | `difference_of_add_reciprocals` | Feito |
| 77 | `src/calculus/limit_detail.cpp:1276` | `mentions_free` | Algebraic::RootOf | `mentions_rootof_free` | Feito |
| 78 | `src/calculus/limit_detail.cpp:1322` | `provably_positive` | Functional::Fn | `provably_fn_positive` | Feito |
| 79 | `src/calculus/limit_detail.cpp:2020` | `known_positive_constant` | Algebraic::Pow | `known_positive_pow_constant` | Feito |
| 80 | `src/calculus/limit_detail.cpp:2083` | `ei_tail` | Functional::Fn | `ei_fn_tail` | Feito |
| 81 | `src/calculus/limit_detail.cpp:2100` | `si_tail` | Functional::Fn | `si_fn_tail` | Feito |
| 82 | `src/calculus/limit_detail.cpp:2446` | `is_negative_infinity_bound` | Algebraic::Mul | `is_negative_infinity_mul_bound` | Irredutível — compartilhado via header interno (limit_detail.hpp:107; consumidores limit.cpp e integrate.cpp) |
| 83 | `src/calculus/limit_detail.cpp:2467` | `constant_vs_zero_one` | Algebraic::Pow | `constant_vs_zero_pow_one` | Feito |
| 84 | `src/calculus/limit_detail.cpp:2537` | `gamma_limit_tail` | Functional::Fn | `gamma_limit_fn_tail` | Feito |
| 85 | `src/calculus/limit_detail.cpp:2579` | `trig_infinite_bounded` | Functional::Fn | `trig_infinite_fn_bounded` | Feito |
| 86 | `src/calculus/limit_detail.cpp:2799` | `log_combination_tail` | Algebraic::Add | `log_combination_add_tail` | Feito |
| 87 | `src/calculus/series.cpp:336` | `collect_powers` | Algebraic::Add | `collect_add_powers` | Feito |
| 88 | `src/calculus/series.cpp:368` | `series_point_is_constant` | Atomic::Symbol | `series_point_is_symbol_constant` | Feito |
| 89 | `src/calculus/series.cpp:385` | `series_coefficient_ok` | Functional::Fn | `series_coefficient_fn_ok` | Feito |
| 90 | `src/calculus/series.cpp:433` | `series_count_literal_invalid_log_nodes` | Functional::Fn | `series_count_literal_invalid_log_fn_nodes` | Feito |
| 91 | `src/calculus/series.cpp:455` | `carries_duplicate_invalid_log` | Functional::Fn | `carries_duplicate_invalid_fn_log` | Feito |
| 92 | `src/calculus/series.cpp:473` | `derivative_terms` | Numeric::Rational | `derivative_rational_terms` | Feito |
| 93 | `src/calculus/series.cpp:507` | `build_terms` | Numeric::Rational | `build_rational_terms` | Feito |
| 94 | `src/calculus/series.cpp:1056` | `read_scaled_exponent` | Algebraic::Mul | `read_scaled_mul_exponent` | Feito |
| 95 | `src/calculus/series.cpp:1465` | `geometric_split` | Algebraic::Add | `geometric_add_split` | Feito |
| 96 | `src/calculus/series_extensions.cpp:132` | `is_polynomial_in` | Functional::Fn | `is_polynomial_fn_in` | Feito |
| 97 | `src/calculus/sum_product.cpp:1593` | `evaluate_product_linear_gamma` | Algebraic::Add | `evaluate_product_linear_add_gamma` | Feito |
| 98 | `src/core/node_invariants.cpp:20` | `hold_mode_is_typed` | Numeric::Rational | `hold_mode_is_rational_typed` | Feito |
| 99 | `src/engine/rules.cpp:53` | `fold_rational_chain` | Algebraic::Add | `fold_rational_add_chain` | Feito |
| 100 | `src/engine/rules.cpp:448` | `zero_anchor_rule` | Functional::Fn | `zero_anchor_fn_rule` | Feito |
| 101 | `src/inequalities/analysis.cpp:48` | `angle_coefficient` | Algebraic::Mul | `angle_mul_coefficient` | Feito |
| 102 | `src/inequalities/inequality_solve.cpp:881` | `atom_bound` | Logic::Relation | `atom_relation_bound` | Feito |
| 103 | `src/internal/ast_args.cpp:561` | `contains_residual` | Functional::Fn | `contains_fn_residual` | Irredutível — compartilhado via header interno (ast_args.hpp:131; consumidores arith_fold.cpp:190 e series.cpp:923) |
| 104 | `src/internal/conditional_rules.cpp:52` | `log_factor` | Algebraic::Pow | `log_pow_factor` | Feito |
| 105 | `src/internal/conditional_rules.cpp:123` | `inverse_composition_rule` | Functional::Fn | `inverse_composition_fn_rule` | Irredutível — compartilhado via header interno (conditional_rules.hpp:30; consumidor trig_identities.cpp:182) |
| 106 | `src/internal/conditional_rules.cpp:148` | `conditional_rule` | Functional::Fn | `conditional_fn_rule` | Irredutível — compartilhado via header interno (conditional_rules.hpp:38; consumidores trig_identities.cpp:160 e simplify_candidate.cpp:100) |
| 107 | `src/internal/linear_form.cpp:92` | `linear_form` | Algebraic::Add | `linear_add_form` | Irredutível — compartilhado via header interno (linear_form.hpp:38; consumidores inequalities/transformations.cpp, solve_detail.cpp e tests) |
| 108 | `src/internal/poly_canon.cpp:254` | `append_node_key` | Functional::Fn | `append_node_fn_key` | Feito |
| 109 | `src/internal/poly_canon.cpp:510` | `pow_normalized` | Numeric::Rational | `pow_rational_normalized` | Feito |
| 110 | `src/internal/poly_canon.cpp:578` | `constant_pow` | Numeric::Rational | `constant_rational_pow` | Feito |
| 111 | `src/internal/poly_canon.cpp:1066` | `canon_tower_read` | Algebraic::Pow | `canon_tower_pow_read` | Irredutível — compartilhado via header interno (poly_canon.hpp:232; consumidores series_extensions.cpp:53, integrate.cpp:2896 e rat_z.cpp:280) |
| 112 | `src/internal/special_values.cpp:534` | `exp_imaginary_pi_value` | Algebraic::Mul | `exp_imaginary_pi_mul_value` | Feito |
| 113 | `src/internal/special_values.cpp:824` | `inverse_rule` | Functional::Fn | `inverse_fn_rule` | Irredutível — compartilhado via header interno (special_values.hpp:54; consumidores trig_identities.cpp:154 e simplify_candidate.cpp:96) |
| 114 | `src/internal/trig_identities.cpp:120` | `has_identity_surface` | Functional::Fn | `has_identity_fn_surface` | Irredutível — compartilhado via header interno (trig_identities.hpp:31; consumidor core/equivalence.cpp:222) |
| 115 | `src/linalg/eigen.cpp:169` | `is_literal_zero` | Numeric::Rational | `is_literal_rational_zero` | Feito |
| 116 | `src/linalg/eigen.cpp:724` | `classify_split_term` | Algebraic::Mul | `classify_split_mul_term` | Feito |
| 117 | `src/linalg/eigen.cpp:755` | `split_radical` | Algebraic::Add | `split_add_radical` | Feito |
| 118 | `src/numeric/integrate.cpp:569` | `digitize_bound` | Numeric::Approximate | `digitize_approximate_bound` | Feito |
| 119 | `src/numeric/num_detail.cpp:1427` | `gauss_flat_real` | Numeric::Rational | `gauss_flat_rational_real` | Feito |
| 120 | `src/numeric/ode.cpp:197` | `subst_state` | Atomic::Symbol | `subst_symbol_state` | Feito |
| 121 | `src/numeric/roots.cpp:599` | `gaussian_quadratic_view` | Algebraic::Add | `gaussian_quadratic_add_view` | Feito |
| 122 | `src/numeric/sum.cpp:256` | `validated_index_step` | Atomic::Symbol | `validated_index_symbol_step` | Feito |
| 123 | `src/numeric/sum.cpp:541` | `sum_or_accelerated` | Atomic::Symbol | `sum_or_symbol_accelerated` | Feito |
| 124 | `src/solver/cardano_detail.cpp:160` | `decide_radical_sign` | Algebraic::Add | `decide_radical_add_sign` | Feito |
| 125 | `src/solver/ode_classify.cpp:121` | `ode_classify_is_dependent` | Atomic::Symbol | `ode_classify_is_symbol_dependent` | Feito |
| 126 | `src/solver/ode_classify.cpp:131` | `ode_classify_collect_factors` | Algebraic::Mul | `ode_classify_collect_mul_factors` | Feito |
| 127 | `src/solver/ode_classify.cpp:449` | `ode_classify_reciprocal_pair` | Algebraic::Pow | `ode_classify_reciprocal_pow_pair` | Feito |
| 128 | `src/solver/ode_exact.cpp:481` | `distribute_integer_power` | Algebraic::Mul | `distribute_integer_mul_power` | Feito |
| 129 | `src/solver/ode_exact.cpp:717` | `ode_unevaluated_primitive` | Algebraic::Mul | `ode_unevaluated_mul_primitive` | Feito |
| 130 | `src/solver/ode_exact.cpp:951` | `run` | Algebraic::Mul | `run_mul` | Irredutível — método estático genérico `run` (Collector::run; há também Scanner::run na mesma TU, ode_exact.cpp:3277) |
| 131 | `src/solver/ode_exact.cpp:1221` | `collect_cube_roots` | Algebraic::Pow | `collect_cube_pow_roots` | Feito |
| 132 | `src/solver/ode_exact.cpp:2155` | `collapse_pythagorean` | Algebraic::Add | `collapse_add_pythagorean` | Feito |
| 133 | `src/solver/ode_exact.cpp:3117` | `read_symbolic_square` | Algebraic::Pow | `read_symbolic_pow_square` | Feito |
| 134 | `src/solver/ode_special.cpp:574` | `laurent_of` | Algebraic::Add | `laurent_add_of` | Feito |
| 135 | `src/solver/solve.cpp:547` | `publish_domain_condition` | Numeric::Rational | `publish_domain_rational_condition` | Irredutível — primeiro parâmetro `Assumptions*`, não `Expression` (fora do critério da Tabela A) |
| 136 | `src/solver/solve.cpp:697` | `radical_zero_set` | Algebraic::Pow | `radical_zero_pow_set` | Feito |
| 137 | `src/solver/solve.cpp:797` | `read_pure_root_case` | Algebraic::Pow | `read_pure_root_pow_case` | Feito |
| 138 | `src/solver/solve.cpp:1070` | `parametric_monomial_set` | Algebraic::Add | `parametric_monomial_add_set` | Feito |
| 139 | `src/solver/solve.cpp:1294` | `principal_trig_of` | Functional::Fn | `principal_trig_fn_of` | Feito |
| 140 | `src/solver/solve.cpp:1308` | `branch_ambiguous_equation` | Algebraic::Add | `branch_ambiguous_add_equation` | Feito |
| 141 | `src/solver/solve_detail.cpp:319` | `read_param_coeffs` | Algebraic::Add | `read_param_add_coeffs` | Feito |
| 142 | `src/solver/solve_detail.cpp:558` | `contains_numeric_leaf` | Numeric::Approximate | `contains_numeric_approximate_leaf` | Feito |
| 143 | `src/solver/solve_detail.cpp:891` | `collect_denominator_bases` | Algebraic::Pow | `collect_denominator_pow_bases` | Feito |
| 144 | `src/solver/solve_detail.cpp:960` | `root_of_parts` | Algebraic::RootOf | `root_of_rootof_parts` | Irredutível — regra 3 (nome já carrega `root_of`) + compartilhado via header interno (solve_detail.hpp:196) |
| 145 | `src/solver/trig_solve.cpp:47` | `rational_of_term` | Algebraic::Mul | `rational_of_mul_term` | Feito |
| 146 | `src/solver/trig_solve.cpp:205` | `gated_family` | Numeric::Rational | `gated_rational_family` | Feito |
| 147 | `src/solver/trig_solve.cpp:266` | `linear_coefficient` | Algebraic::Mul | `linear_mul_coefficient` | Feito |
| 148 | `src/solver/trig_solve.cpp:290` | `read_affine` | Algebraic::Add | `read_add_affine` | Feito |
| 149 | `src/solver/trig_solve.cpp:560` | `read_harmonic` | Algebraic::Add | `read_add_harmonic` | Feito |
| 150 | `src/solver/trig_solve.cpp:658` | `symbolic_slope_of` | Algebraic::Mul | `symbolic_slope_mul_of` | Feito |
| 151 | `src/solver/trig_solve.cpp:680` | `read_symbolic_linear` | Algebraic::Add | `read_symbolic_add_linear` | Feito |
| 152 | `src/solver/trig_solve.cpp:746` | `collect_factors` | Algebraic::Mul | `collect_mul_factors` | Feito |

## Tabela B — nome declarado em `include/` (não é lote de helper) — 16 `Irredutível` (API pública congelada), 0 `Feito`, 0 já feito

| Arquivo:linha | Atual | Enumerador | Status |
|---|---|---|---|
| `src/algebra/expand.cpp:558` | `expand` | Algebraic::Pow | Irredutível — API pública congelada (declarado em `include/symmath/algebra/expand.hpp:38`; checklist não autoriza renome de header/API) |
| `src/algebra/parity.cpp:137` | `parity_assumption` | Functional::Fn | Irredutível — API pública congelada (declarado em `include/symmath/algebra/parity.hpp:61`; checklist não autoriza renome de header/API) |
| `src/algebra/polynomial.cpp:717` | `terms_list` | Algebraic::Add | Irredutível — API pública congelada (declarado em `include/symmath/algebra/polynomial.hpp:102`; checklist não autoriza renome de header/API) |
| `src/calculus/series_extensions.cpp:310` | `series_convergence` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/calculus/series.hpp:259`; checklist não autoriza renome de header/API) |
| `src/calculus/sum_product.cpp:1418` | `is_binomial` | Functional::Fn | Irredutível — API pública congelada (declarado em `include/symmath/calculus/sum_product.hpp:193`; checklist não autoriza renome de header/API) |
| `src/calculus/sum_product.cpp:1921` | `evaluate_product` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/calculus/sum_product.hpp:307`; checklist não autoriza renome de header/API) |
| `src/core/expression.cpp:956` | `expression_head` | Numeric::Rational | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:1163`; checklist não autoriza renome de header/API) |
| `src/core/nodes.cpp:50` | `is_held` | Evaluation::Hold | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:856`; checklist não autoriza renome de header/API) |
| `src/core/nodes.cpp:159` | `is_custom_function` | Functional::Fn | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:935`; checklist não autoriza renome de header/API) |
| `src/core/nodes.cpp:277` | `logic_op_of` | Logic::LogicalOp | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:703`; checklist não autoriza renome de header/API) |
| `src/core/nodes.cpp:478` | `root_of` | Algebraic::RootOf | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:1025`) e nome já carrega `root_of` |
| `src/core/nodes.cpp:485` | `is_root_object` | Algebraic::RootOf | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:1031`; checklist não autoriza renome de header/API) |
| `src/inequalities/transformations.cpp:256` | `normalize_linear` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/inequalities/transformations.hpp:113`; checklist não autoriza renome de header/API) |
| `src/linalg/eigen.cpp:1088` | `characteristic_polynomial` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/linalg/eigen.hpp:82`); há ainda definição homônima distinta em `src/solver/ode_exact.cpp:1835` |
| `src/solver/algebraic.cpp:134` | `algebraic_from_expression` | Algebraic::Pow | Irredutível — API pública congelada (declarado em `include/symmath/solver/algebraic.hpp:141`; checklist não autoriza renome de header/API) |
| `src/solver/solve.cpp:2803` | `solve_one` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/solver/solve.hpp:241`; checklist não autoriza renome de header/API) |

## Tabela C — menção única sem guarda no primeiro parâmetro (julgar caso a caso) — 3 `Feito`, 32 `Irredutível`, 0 já feito

| Arquivo:linha | Atual | Enumerador | Status |
|---|---|---|---|
| `src/algebra/arith_fold.cpp:442` | `local_identity_fold` | Atomic::Constant | Irredutível — primeiro parâmetro `FnKind`, não `Expression`; `Atomic::Constant` é só uma de várias branches (Log/Exp/ArcTan) |
| `src/algebra/groebner.cpp:522` | `parse_pow` | Numeric::Rational | Irredutível — primeiro parâmetro `Ctx&`, não `Expression`; `Numeric::Rational` é só o gate de expoente; homônimo lambda distinto em `src/calculus/integrate.cpp:3750` |
| `src/algebra/structural.cpp:264` | `replace_children` | Algebraic::Mul | Irredutível — walker genérico para todo tipo de nó; `Algebraic::Mul` só no pós-passo `mul_pattern_replace` |
| `src/calculus/diff_detail.cpp:127` | `sum_terms` | Numeric::Rational | Irredutível — primeiro parâmetro `vector<Expression>`; função homônima distinta em `tests/ode_classify_test.cpp:532`; `Numeric::Rational` só filtra zero |
| `src/calculus/diff_detail.cpp:166` | `diff_product` | Numeric::Rational | Irredutível — primeiro parâmetro `vector<Expression>`; `Numeric::Rational` só é early-out de fator zero |
| `src/calculus/integ_radical.cpp:107` | `subst_pow_radicals` | Algebraic::Pow | Feito — `subst_radicals` → `subst_pow_radicals` (definição e call sites em arquivo único; `Algebraic::Pow` é o único caso especial após a recursão) |
| `src/calculus/integ_radical.cpp:290` | `subst_radical_pow_base` | Algebraic::Pow | Feito — `subst_radical_base` → `subst_radical_pow_base` (definição e call sites em arquivo único; `Algebraic::Pow` é o único caso especial após a recursão) |
| `src/calculus/integrate.cpp:1826` | `ibp_alone_row` | Algebraic::Pow | Irredutível — `Algebraic::Pow` só desembrulha o seed para o `Fn` interno; a rota é de funções (log/arco), não de potência |
| `src/calculus/integrate.cpp:3486` | `abs_wrapped_log_args` | Functional::Fn | Irredutível — nome já carrega `log` (`FnKind::Log`); `Functional::Fn` é só o gate do Log |
| `src/calculus/integrate.cpp:12405` | `laplace_verified_by_integral` | Atomic::Symbol | Irredutível — `Atomic::Symbol` só no lambda de coleta de símbolos livres; a verificação é por integral |
| `src/calculus/limit_detail.cpp:997` | `squeeze_exp_principal` | Algebraic::Add | Irredutível — `Algebraic::Add` só achata o numerador; o núcleo é a extração do termo exp |
| `src/calculus/limit_detail.cpp:1454` | `finite_limit` | Functional::Fn | Irredutível — compartilhado via header interno (`limit_detail.hpp:75`; consumidor `limit.cpp:115`) |
| `src/calculus/limit_detail.cpp:2607` | `infinite_limit` | Functional::Fn | Irredutível — compartilhado via header interno (`limit_detail.hpp:117`; consumidor `limit.cpp`) |
| `src/calculus/sum_product.cpp:334` | `nonzero_minus_one_add_declared` | Algebraic::Add | Feito — `nonzero_minus_one_declared` → `nonzero_minus_one_add_declared` (definição e call sites em arquivo único; busca a hipótese em forma `Algebraic::Add`) |
| `src/core/expression.cpp:808` | `make_number_node` | Numeric::Rational | Irredutível — fábrica; primeiro parâmetro `long long`, não `Expression` |
| `src/core/format.cpp:887` | `try_format_nonzero_inequality` | Atomic::Symbol | Irredutível — primeiro parâmetro `Assumption`; `Atomic::Symbol` é exclusão (retorna false), não guard |
| `src/core/nodes.cpp:222` | `make_logical_op` | Logic::LogicalOp | Irredutível — fábrica (primeiro parâmetro `RelationKind`) e nome já carrega `logical` |
| `src/inequalities/inequality_solve.cpp:459` | `inequality_solve_extended_boundary` | Algebraic::Mul | Irredutível — primeiro parâmetro `InequalityConstraint`; `Algebraic::Mul` só no lambda `neg_infinity_bound` |
| `src/internal/poly_canon.cpp:1419` | `rat_of_pow` | Numeric::Rational | Irredutível — nome já carrega `rat`/`pow`; `Numeric::Rational` é só o gate de expoente inteiro |
| `src/internal/trig_identities.cpp:169` | `trig_id_rewrite` | Functional::Fn | Irredutível — compartilhado via header interno (`trig_identities.hpp:39`) |
| `src/linalg/eigen.cpp:1067` | `shc097_binder_collides` | Atomic::Symbol | Irredutível — primeiro parâmetro `Matrix`; `Atomic::Symbol` só inspeciona heads na varredura de colisão de binder |
| `src/linalg/solve.cpp:271` | `is_linear_unknowns` | Atomic::Symbol | Irredutível — primeiro parâmetro `vector<Expression>`, não `Expression` (critério usado nas Tabelas A) |
| `src/numeric/ode.cpp:123` | `coupled_shape` | Atomic::Symbol | Irredutível — primeiro parâmetro `OdeSystem`; `Atomic::Symbol` é só o gate de variável/desconhecidas |
| `src/numeric/optimize.cpp:60` | `subst_points` | Atomic::Symbol | Irredutível — `Atomic::Symbol` só filtra as vars antes do `substitute()` genérico |
| `src/solver/cardano_detail.cpp:408` | `append_imaginary_pair` | Numeric::Rational | Irredutível — primeiro parâmetro `vector<Expression>&`; `Numeric::Rational` só nega o imaginário condicionalmente |
| `src/solver/ode_classify.cpp:240` | `ode_classify_expand_from_base` | Atomic::Symbol | Irredutível — `Atomic::Symbol` é só o gate terminal (núcleo igual ao dependente); o núcleo é a expansão de Leibniz |
| `src/solver/ode_classify.cpp:301` | `ode_classify_expand_deriv_node` | Algebraic::Add | Irredutível — `Algebraic::Add` é só um ramo (distributividade); a função também delega para `expand_from_base` |
| `src/solver/ode_classify.cpp:1344` | `ode_classify_peel_first_order_chain` | Atomic::Symbol | Irredutível — `Atomic::Symbol` é só o gate terminal da cadeia de derivadas |
| `src/solver/solve.cpp:77` | `valid_unknowns` | Atomic::Symbol | Irredutível — primeiro parâmetro `vector<Expression>`, não `Expression` (critério usado nas Tabelas A) |
| `src/solver/solve.cpp:927` | `radical_rhs_set` | Algebraic::Pow | Irredutível — `Algebraic::Pow` só em um ramo (rhs Pow de mesmo expoente); o núcleo é `read_pure_root_pow_case` e o nome já diz radical |
| `src/solver/solve.cpp:1958` | `exp_sum_route` | Algebraic::Add | Irredutível — `Algebraic::Add` só achata o lhs; o nome `exp_sum` já carrega a soma e o núcleo é `exp(A)+exp(-A)` |
| `src/solver/solve.cpp:2206` | `verified_partial_roots` | Atomic::Constant | Irredutível — `Atomic::Constant` só no lambda de coleta de candidatos |
| `src/solver/solve_detail.cpp:110` | `conjugate_pair` | Numeric::Rational | Irredutível — `Numeric::Rational` só nega o imaginário condicionalmente; a função constrói o par conjugado genérico |
| `src/solver/solve_detail.cpp:404` | `divide_by` | Numeric::Rational | Irredutível — `Numeric::Rational` é só atalho; a divisão genérica fica no fallback |
| `src/solver/trig_solve.cpp:938` | `trig_nested_zero_folder` | Functional::Fn | Irredutível — nome `trig` já carrega a família `Fn` (Sin/Cos/Tan); `Functional::Fn` é só o gate do inner |

## Tabela D — menção única sem guarda, nome público — 19 `Irredutível` (API pública congelada), 0 `Feito`, 0 já feito

| Arquivo:linha | Atual | Enumerador | Status |
|---|---|---|---|
| `src/algebra/expand.cpp:1168` | `expand_log` | Functional::Fn | Irredutível — API pública congelada (declarado em `include/symmath/algebra/expand.hpp:131`) |
| `src/algebra/groebner.cpp:1232` | `eliminate` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/algebra/groebner.hpp:203`) |
| `src/algebra/groebner.cpp:1772` | `groebner_solve_system` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/algebra/groebner.hpp:243`) |
| `src/calculus/continuity.cpp:209` | `residue` | Numeric::Extended | Irredutível — API pública congelada (declarado em `include/symmath/calculus/continuity.hpp:112`) |
| `src/calculus/differentiate.cpp:236` | `derivative_orders` | Numeric::Rational | Irredutível — API pública congelada (declarado em `include/symmath/calculus/differentiate.hpp:182`) |
| `src/calculus/differentiate.cpp:261` | `try_derivative_orders` | Numeric::Rational | Irredutível — API pública congelada (declarado em `include/symmath/calculus/differentiate.hpp:192`) |
| `src/calculus/differentiate.cpp:306` | `mixed_partial_of` | Calculus::Derivative | Irredutível — API pública congelada (declarado em `include/symmath/calculus/differentiate.hpp:213`) |
| `src/calculus/finite_sum.cpp:205` | `finite_sum` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/calculus/finite_sum.hpp:57`) |
| `src/calculus/integrate.cpp:12473` | `laplace_transform` | Algebraic::Add | Irredutível — API pública congelada (declarado em `include/symmath/calculus/integrate.hpp:444`) |
| `src/calculus/limit.cpp:181` | `limit` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/calculus/limit.hpp:129`) |
| `src/calculus/series.cpp:925` | `integrate_series` | Algebraic::Add | Irredutível — API pública congelada (declarado em `include/symmath/calculus/series.hpp:99`) |
| `src/calculus/series.cpp:968` | `differentiate_series` | Algebraic::Add | Irredutível — API pública congelada (declarado em `include/symmath/calculus/series.hpp:108`) |
| `src/calculus/series.cpp:1498` | `series_sum` | Atomic::Symbol | Irredutível — API pública congelada (declarado em `include/symmath/calculus/series.hpp:176`) |
| `src/core/equivalence.cpp:277` | `compare_values` | Numeric::Rational | Irredutível — API pública congelada (declarado em `include/symmath/core/equivalence.hpp:77`) |
| `src/core/expression.cpp:911` | `number` | Numeric::Rational | Irredutível — API pública congelada (sobre carga `Integer` declarada em `include/symmath/core/expression.hpp:783`; há também a sobrecarga `long long` em `:771`) |
| `src/core/nodes.cpp:151` | `custom_function` | Functional::Fn | Irredutível — API pública congelada (declarado em `include/symmath/core/expression.hpp:923`) |
| `src/inequalities/inequality.cpp:140` | `system_from_expression` | Structural::List | Irredutível — API pública congelada (declarado em `include/symmath/inequalities/inequality.hpp:150`) |
| `src/inequalities/transformations.cpp:460` | `absolute_value_expansion` | Functional::Fn | Irredutível — API pública congelada (declarado em `include/symmath/inequalities/transformations.hpp:170`) |
| `src/solver/numeric.cpp:196` | `definite_integral` | Numeric::Approximate | Irredutível — API pública congelada (declarado em `include/symmath/solver/numeric.hpp:71`) |

## Regras do lote

1. Renomear só a definição e todos os call sites (mesmo TU, salvo quando o helper vive em header interno — aí header + TUs consumidoras juntas).
2. Build com `cmake --build --preset host-dev -j8` e ctest só dos alvos afetados após **cada arquivo**.
3. Não renomear funções cuja única menção ao enumerador seja incidental (ex. `root_of_parts`: o nome já carrega `root_of` com underscore — o heurístico flagra por não casar `rootof`).
