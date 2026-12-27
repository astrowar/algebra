# Triagem de `duplicates.md` (Q-06)

Companion de triagem — **não é gerado** por `tools/function_census.py` (o
inventário gerado continua em `duplicates.md`, regenerado, nunca editado à
mão). Registra a decisão grupo a grupo, com evidência do corpo inspecionado.

Estado medido: censo regenerado antes da triagem — 5.054 funções,
**0** grupos de corpo idêntico (§1), **13** grupos de mesmo esqueleto
estrutural (§2), **23** grupos de mesma assinatura (§3). Após a única
unificação feita (abaixo): 5.055 funções, **0 / 12 / 23** — §3 inalterado,
porque são falsos positivos de declaração+definição, não duplicação de
código (ver §3.2).

Critério usado: unificar só quando os corpos são idênticos **modulo uma
única chamada combinadora** (sem identidade, ramos ou semântica extra) e a
unificação fica no mesmo TU, sem mudar assinatura pública. Semântica
diferente, enum/tipo diferente ou face pública sobre dono único = manter.

## §2 — Mesmo esqueleto estrutural

### Unificado nesta triagem

| Grupo | Membros | Decisão |
|---|---|---|
| `add_terms` / `mul_factors` (`src/algebra/simplify_detail.cpp`) | Laço de conversão com `rf_from_expr` + dobra, idêntico exceto `rf_add` vs `rf_mul`; sem identidade neutra | **UNIFICADO** — novo `fold_rat_fn<Combine>` (mesmo TU, namespace anônimo) é o único dono do laço; `add_terms`/`mul_factors` viram delegações de 1 linha, mantendo nomes, docs e chamadas em `:327`/`:332`. O grupo some na regeneração (corpos < 10 linhas). Build + `math_algebra`/`sympy_parity`/`math_calculus` verdes. |

### Mantidos — padrão legítimo de tabela `*_name`

Switch exaustivo `enum -> literal` + fallback. Unificar exigiria registro
genérico por enum para ganho nulo: enums, literais (alguns com teto de 32
bytes do canal de presentation) e fallbacks diferem (`"?"`,
`"unknown"`, `"unclassified_definite_refusal"`).

| Grupo | Membros | Evidência |
|---|---|---|
| `groebner_status_name` / `proof_origin_name` | `src/algebra/groebner.cpp:1067`, `src/core/proof_origin.cpp:8` | Fallbacks `"unknown"` vs `"?"`; enums distintos. |
| `groebner_verification_name` / `integration_refusal_name` / `node_family_name` | `groebner.cpp:1485`, `src/calculus/integrate.cpp:3362`, `src/core/node/node_identity.cpp:59` | `integration_refusal_name` (27 linhas) tem fallbacks nomeados e tetos de literal; `node_family_name` inclui a sentinela `Count`. |
| `continuity_class_name` / `critical_point_class_name` / `definiteness_name` / `numeric_warning_name` / `recurrence_verdict_name` | `src/calculus/continuity.cpp:43`, `src/calculus/vector_ops.cpp:390`, `:565`, `src/numeric/value.cpp:40`, `src/solver/recurrence.cpp:36` | Mesma forma, enums e literais próprios. |
| `integration_status_name` / `convergence_test_name` / `stop_reason_name` / `ode_method_name` / `numeric_status_name` | `src/calculus/integrate.cpp:3407`, `src/calculus/sum_product.cpp:1865`, `src/engine/rules.cpp:617`, `src/numeric/ode.cpp:61`, `src/numeric/value.cpp:26` | Idem. |
| `laplace_refusal_name` / `attribute_name` / `numv_refusal_name` | `src/calculus/integrate.cpp:5517`, `src/core/attributes.cpp:8`, `src/numeric/transcendent.cpp:267` | Idem (a face pública `laplace_refusal_name` em `integrate.hpp` é a mesma função). |
| `direction_kind_name` / `horizontal_asymptote_case_name` / `real_root_completeness_name` / `node_category_name` / `limit_exceeded_name` / `sum_method_name` | `src/calculus/limit.cpp:145`, `src/calculus/rational_shape.cpp:40`, `:51`, `src/core/expression.cpp:118`, `src/engine/limits.cpp:14`, `src/numeric/sum.cpp:40` | Idem. |

### Mantidos — pares paralelos, não cópias

| Grupo | Decisão | Por quê |
|---|---|---|
| `eval_add` / `eval_mul` (`src/calculus/limit_detail.cpp:73,92`) | MANTER | Forma igual, mas identidade e combinador diferem (`Rational(0)`+`canon_rat_add` vs `Rational(1)`+`canon_rat_mul`) e o valor parcial publicado em falha é soma vs produto. Template com identidade+combinador economizaria ~8 linhas e esconderia a intenção Add/Mul no despacho de `eval_at` — ganho marginal, fora do critério acima. |
| `sum_node` / `product_node` (`src/calculus/sum_product.cpp:1075,1086`) | MANTER | Diferença é a fábrica (`make_sum` vs `make_product`); o restante (checagem de nulos, ponteiro de função tipado) é o contrato compartilhado de erro, não duplicação acidental. |
| `injective` / `function_of` (`src/core/assumptions.cpp:246,296`) | MANTER | Mesma disciplina de escopo obrigatório, mas `PredicateKind`, campo de escopo e literais de recusa diferem (`Injective`/domínio vs `FunctionOf`/variável). |
| `relation_reverse` / `relation_negate` (`src/inequalities/inequality.cpp:57,70`) | MANTER | Mapas diferentes: inverter os lados preserva `=`/`!=`; negar troca cada relação pelo complemento. |
| `vector_add` / `vector_sub` (`src/linalg/vector_geometry.cpp:424,436`) | MANTER | Combinadores de elemento têm semântica distinta: `accumulate_folded` (soma com fold racional) vs `combine_sub` (atalhos para zero). Um template de dobra os esconderia. |
| `airy_token` / `airy_prime_token` (`src/solver/ode_special.cpp:98,121`) | MANTER | Tabelas de tokens diferentes (`"AiryAi"` vs `"AiryAiPrime"` etc.), mesmo padrão `*_name`. |

## §3 — Mesma assinatura em arquivos diferentes

### §3.1 Mantidos — acessores/operadores por tipo distinto

| Grupo | Decisão | Por quê |
|---|---|---|
| `complete()` ×5 (`DerivativeVectorResult`, `LimitVectorResult`, `GradientResult`, `JacobianResult`, `JacobianOutcome`) | MANTER | Um predicado por tipo de resultado; tipos e campos (`complete`/`failure`/`status`) não compartilham base. |
| `converged()` ×7 (`NIntegrationResult`, `OdeSolution`, `OptimizationResult`, `NumericalResult`, `RootsResult`, `FindRootResult`, `NSumResult`) | MANTER | Idem — contrato por tipo de resultado numérico. |
| `operator==` ×8, `operator!=` ×3, `operator<` ×4 | MANTER | Overloads por tipo distinto (`IntrusivePtr`, `PowerPair`, `GaussianValue`, `Identifier`, `Rational`, `InequalityConstraint`, `flat_ordered_map`, `MonoKey`); corpos comparam campos próprios. |
| `calc_detail::scale_by` / `solver_detail::scale_by` | MANTER | Semântica diferente: o primeiro dobra racional quando o corpo é racional; o segundo só faz o atalho coeficiente `1`. |
| `ef::rebuild` / `rebuild` | MANTER | Domínios diferentes: `CanonPoly`+`CanonAtoms` vs `NodeIdentity`+argumentos. |
| `calc_integ::division_step` / `division_step` | MANTER | Representações diferentes (`ExprPoly` vs `CanonPoly`), ordem de parâmetros e orçamento (`den_degree` vs `CanonBudget`). |
| `SymbolAttributes::has` / `MatchResult::has` | MANTER | Contêineres e critérios diferentes (`Attribute` em vetor vs `Identifier` em bindings). |

### §3.2 Falso positivo do gerador — declaração + definição da mesma função

12 grupos: `integrate`, `integrate_definite`, `integrate_iterated`,
`laplace_transform`, `limit_nested`, `limit_multivariate`, `limit_vector`,
`convergence_analysis`, `find_minimum`, `n_minimize`, `find_maximum`,
`n_maximize` — cada um é a declaração em `include/symmath/**` e a definição
em `src/**` da **mesma** função (o gerador gera `qualified_name` com e sem
prefixo `symmath::` conforme o TU, então a regra de "qualified_name
diferente" não os exclui). **Nada a unificar.** Residual: normalizar
`qualified_name` no gerador para que §3 pare de listar pares decl/def —
mudança no parser, fora do escopo desta triagem.

### §3.3 Já unificados — faces sobre dono único

| Grupo | Decisão | Evidência |
|---|---|---|
| `free_symbols_of` (`src/core/free_symbols.cpp:10` / `src/internal/free_symbols.hpp:162`) | MANTER (já único) | A face pública só delega a `internal::free_symbols_of` (dono único binder-aware, comentado no `.cpp`). |
| `exact_sqrt` (`src/internal/sqrt_detail.cpp:31` / `src/solver/solve_detail.cpp:1033`) | MANTER (já único) | `solver_detail::exact_sqrt` só delega a `detail::exact_sqrt` (migração D6-move registrada no header). |

## Resultado

- Unificado: 1 grupo (§2 `add_terms`/`mul_factors`) — §2 13 → 12 na
  regeneração; §1 segue 0; §3 segue 23 (falsos positivos decl/def +
  acessores por tipo + 2 já unificados).
- Não unificado: todos os demais, com motivo registrado acima. Nenhuma
  assinatura pública, nenhum teste novo, nenhum `.cpp` novo.
