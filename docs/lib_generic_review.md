# Revisão de genericidade da lib — relatório

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: adiamentos de §2 seguem sem decisão (manter/remover `leaf_count_cost`, `Frac` duplicada).

**Escopo:** `include/symmath/**` + `src/**`, fora `ui/adapter`, `ui/src` e testes.
**Princípio (dono):** funções da lib o mais genéricas possível, especializando-se
**somente no último caso** (fallback) — o genérico cobre o domínio; a especialização
nunca é atalho paralelo que diverge do genérico. Comportamento observável preservado
(goldens/corpus verdes; nenhuma mudança de semântica matemática).

**Método:** censo próprio de corpos de função idênticos (2.765 funções extraídas,
hash de corpo normalizado — 10 famílias de duplicatas exatas) + 4 auditores
independentes por área (core/internal, algebra/calculus, solver/linalg, numeric/engine;
dois rodaram em sequência por restrição de máx. duas tarefas simultâneas). Achados
"agora" implementados em fatias lógicas, cada uma verificada com `ctest` no `build`
(37/37) e, ao final, no `ui/build-adapter` (384/384).

## 1. Implementado (com commits)

### 1.1 Duplicatas exatas → fonte única (`0602937`)

| Helper | Antes | Agora |
|---|---|---|
| `flatten_add`/`flatten_mul` | 5 TUs de `internal/` | `poly_canon.hpp` (sobre `canon_flatten`) |
| `is_number`, `negated` | 5 / 5 TUs | `ast_args.hpp` |
| `decimal_unit` | 4 TUs de `numeric/` | `num_detail.hpp` |
| `rat_abs` | `linalg/solve`, `numeric/{ode,roots}` | `detail::rat_abs` em `rat_detail.hpp` |
| `pi_scaled` | `special_values.cpp`, `calc_detail.cpp` | `special_values.hpp` |
| `form_seen` | `engine/{definitions,rules}` | `walk.hpp` |
| `nonzero_item` | `algebra/{simplify,structural}` | `detail::nonzero_item` em `nonzero_canon.hpp` |
| `nth_derivative`, `integrable_step` | `ode_exact`, `ode_families` | novo `solver/ode_common.hpp` |

Também: removidos mortos `gauss_pow_negative` e `fn_catalog::kNone`;
`trace_expression` delega a `canon_rat_expr`.

### 1.2 Delegações e fusões (`7eb1b95`, `424ee78`, `b8812db`)

- `band_declared` (series/sum_product) → `calc_detail::band_declared`.
- `factor_report_impl` delega a `factor_polynomial` com canal `FactorFail`
  (OutsideDomain/Interrupted) + `abort_reason` — sem reexecutar a varredura
  (era o único `*_report` que duplicava corpo).
- `coefficient_list` em passagem única sobre o contexto canonicalizado
  (antes re-canonicalizava por potência).
- `finite_geometric`: ramos racional/simbólico compartilham
  `geometric_closed_form` (só os portões diferem).
- `subst_points` (optimize) delega a `substitute()` com guarda de símbolo;
  `n_minimize`/`n_maximize` compartilham `default_starts()`;
  `sum.cpp::abs_rational` → `detail::rat_abs`.
- `over_memory_estimate()` única em `engine/limits.hpp` (composition/rules/
  definitions tinham três cópias); `collect_pattern_matches` delega a
  `collect_matching`; `trig_zero_rule`/`special_zero_rule` fundidas em
  `zero_anchor_rule` (flag `exact_arity` preserva a diferença histórica de
  aridade — `make_fn` não valida aridade).
- `canon_rat_sub` única em `poly_canon` (`detail::rat_sub`, `densepoly::rat_sub`
  e o ramo exato de `numeric_sub` delegam); acessores não-optional de
  `Expression` delegam aos `try_*`; `format_into` (Expression/Assumptions)
  compartilham `copy_if_fits`.

### 1.3 Varreduras genéricas e delegações solver/inequalities (`c1f3d33`)

- `ast_args.hpp`: `mentions` (igualdade estrutural), `mentions_symbol`
  (identidade, estrito `Symbol`) e `has_free_symbol` (qualquer `Symbol`)
  unificam 16 varreduras locais (`mentions_index`, `mentions_unknown`,
  `occurs`, `contains_var`, `radius_mentions`, `references_unknown`,
  `has_free_identifier`, `contains_free_symbol`, …). `calc_detail::free_of`
  vira `!mentions_symbol`. Exceção deliberada mantida local:
  `ode_special::mentions_identity` (casa também `Constant` via
  `try_symbol_identity`).
- `solve_detail::poly_value`/`deflate_by_root` delegam a `densepoly`.
- `solve_values`/`find_instance` e variantes `*_report` compartilham
  `project_values`/`project_instance`.
- `multiply_both_sides`/`divide_both_sides` fundidas em `scale_both_sides`
  (`ScaleKind`; guarda `divisor_absent` antes de construir o inverso).
- `rat_shift`/`rat_midpoint` delegam a `canon_rat_*`;
  `n_value`/`n_value_complex` compartilham `exact_real_trajectory`.
- **Correção de defeito vivo:** `fold_product` (vector_geometry) devolvia
  `right_factor` quando o coeficiente dobrava para 1 com o esquerdo
  não-racional (`fold_product(1/√2, 1)` → `1`); agora devolve `left_factor`,
  simétrico ao ramo corrigido antes.
- **Recusa medida:** I3 (guard SHC-176 no nível mais interno do ndim) foi
  tentado e revertido — quebra `nint_borda_pi_rotulada`: numa fatia interna
  o integrando pode ser legitimamente idêntico a zero (`x·sin(y)` em `x=0`)
  sem subflow; o guard só é válido quando a trajetória é a função inteira (1D).

### 1.4 ODE (`79f64d6`, `83c7ca2`)

- `collect_ids` e `fresh_constants` unificados em `solver/ode_common.hpp`
  (exact/families/special). `fresh_constant_pair` fica local: contrato de
  **posição** no gerador, distinto de contagem.
- `exp_side_route`/`log_side_route` fundidas em `outer_fn_side_route`
  (kind + `log_injection` + ponteiro para a rota de valor; as rotas de valor
  têm pré-condições distintas e ficam separadas).
- `characteristic_polynomial` delega a `charpoly_dense`.
- `solve_constant_coefficients`: tentativa direta e genérica compartilham
  `publish_basis` (mesma prova de resíduo e carimbo).
- `ode_special`: `rational_negate`/`rational_plus` → `canon_rat_*`;
  `rational_square_root` delega a `detail::exact_sqrt` (rejeição de zero
  preservada). `rational_quotient` e `number_of_rational` ficam locais:
  denominador zero faz trap no construtor de `Rational` (canal de falha
  distinto de `canon_rat_div`) e o tipo de nó de inteiros é contrato local.
- `residual_zero_basic()` em `ode_common.hpp`: prefixo comum das duas
  rodadas de `families`. `proof_zero` (special) fica: expande o
  **simplificado** e tem rodadas com domínio — força de prova deliberadamente
  distinta; fortalecer `families` é decisão de dono, não refatoração.

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L.

## 3. Mantido (verificado limpo ou especialização legítima)

- `fn_catalog` (tabela única), `canon_rat_*` core, `gauss_detail`/`gaussian_value`,
  `interval.cpp`, `rat_detail` conversions, `text` boundary, fábricas de
  `expression` (`build_nary`), `assumptions.cpp`, `special_values`/
  `notable_angles`/`conditional_rules`/`trig_identities` (regras tabulares),
  `walk`/`node_build`, `dense_rat_poly` (Horner/Ruffini distintos),
  `num_detail` hub (`eval_exact`/`sample_node`/`gauss_lit` têm contratos de
  exatidão que **devem** diferir), Simpson único (`QuadKernel`/`integrate_kernel`),
  ODE adaptativo (`RkFamily`), `linear_form` (grau 1), `try_matrix`/
  `bounded_roots` delegando, camada element-wise de `matrix`, LU de
  `linalg/solve`, formas paramétricas de `eigen` (verificadas via
  `assemble_pairs`), `split_rational_form` (shallow, distinto do
  `canon_rational_form` expansivo), `diff_detail::tidy`, `parity::decompose_fraction`.

## 4. Status

- `build` (host-dev, exceções ON): **37/37** após cada fatia.
- `ui/build-adapter`: verificado ao final da revisão (lib `build/libsymmath.a`
  rebuildada; ctest do adaptador).
- Nenhum golden/corpus foi alterado; nenhuma semântica matemática mudou
  (exceto a correção do defeito de `fold_product`, que estava errada por
  construção e tinha o ramo simétrico já corrigido).
- Commits (sem push): `0602937`, `7eb1b95`, `424ee78`, `b8812db`,
  `3003ff5`, `c1f3d33`, `79f64d6`, `83c7ca2`.
