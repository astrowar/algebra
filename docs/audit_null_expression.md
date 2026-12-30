# Auditoria: `Expression()` nulo — onde é contrato, onde deveria ser `optional`/`Result`

Data: auditoria arquivo por arquivo de `src/` + `include/` (59 arquivos, 237 linhas com
`Expression()` fora de `TRACE_STEP`; ~85 ocorrências de `TRACE_STEP` excluídas como
ruído diagnóstico). Módulos auditados em lotes de no máximo 2 agentes, somente leitura.

## Modelo da casa (já existe — não criar um novo)

`include/symmath/core/error.hpp`:

```cpp
template<typename T> using Result     = std::variant<T, Error>;               // valor ou erro de entrada
template<typename T> using MaybeResult = std::variant<std::optional<T>, Error>; // valor, ausência ou erro
```

A política do header proíbe `Expression()` como sentinela em faces `Result`, mas
isenta structs com canal tipado (`failure`/`status`/`refusal`, ex. `SeriesData`,
`IntegrationResult`). Consequência prática desta auditoria:

- **Ausência pura (verificação falhou, sem erro de entrada)** → `std::optional<Expression>`.
- **Entrada inválida / erro de domínio** → `Result<Expression>` / `Error`.
- **Ausência E erro distinguíveis** → `MaybeResult<Expression>` (falta só um
  `value_of(const MaybeResult<T>&)`; hoje só `Result` tem).
- **`variant<Expression, Error>`** é exatamente `Result<Expression>` — usar o alias.
- **Struct com `failure`/`status`** → manter `Expression` nulo como campo, desde
  que o guard (`resolved()`/`proven()`) confira o discriminador. É o que falta
  em `LimitResult::resolved()` (ver §1).

Categorias usadas abaixo: **A** = contrato público documentado/pinado (manter);
**B** = interno, deveria ser `optional`; **C** = sentinela que não é ausência
(zero, vazio, infinito, arg ausente); **D** = benigno (default, comentário,
`TRACE_STEP`, echo de `FrontierReport`).

## 1. Correções reais (vazamento / guard que mente) — aplicar primeiro

| # | Local | Problema | Correção |
|---|-------|----------|----------|
| 1 | `include/symmath/calculus/limit.hpp:82` — `LimitResult::resolved()` | Só `!value.is_null()`; ignora `status == Exists` e `failure`. Um `DoesNotExist`/`Bounded` com valor publicado (ou `failure` setado) lê como “resolvido”. `SeriesData::resolved()` (`series.hpp:33`) faz certo: `!is_null() && failure == None`. | `resolved()` exige `status == Exists && failure == None` (ou `value` vira `std::optional<Expression>`). |
| 2 | `src/core/format.cpp:119-121` — `dump_complex_node` | Só guarda `part_count > 2`; com `part_count < 2`, `im = ast_arg_at(...,1)` é nulo e `im.type()` dispara o trap de nulo — contradiz o comentário (“malformado devolve nulo”). | Guardar `part_count < 2` simétrico ao de `> 2`, ou usar `try_ast_arg_at`. |
| 3 | `src/core/equivalence.cpp:740` — `RootOf` em `alpha_impl` | Só exige contagens iguais; `RootOf` 0/1-arg gera dois nulos e `alpha_impl(null, null)` retorna `true`. | Exigir `ast_arg_count == 2` nos dois lados (ou `try_ast_arg_at` + `false` em `nullopt`). |
| 4 | `src/calculus/rational_shape.cpp:181` — `analyze_rational` | `hole.height` vira `Expression()` quando `canon_rat_div` falha e o `hole` é empurrado **incondicionalmente** para um `std::vector<Hole>` público, sem gate. | Gatear o push em `height.has_value()` (ou `std::optional<Expression>` no campo). |
| 5 | `src/linalg/eigen.cpp:196` — `entry_at` | `try_at(...).value_or(Expression())`; nulo confla fora-de-alcance com entrada nula guardada e alimenta aritmética (`+`, `-`) após só `is_literal_rational_zero`. Hoje inalcançável (rotas 2×2), mas é o único vazamento latente em linalg/numeric. | Retornar `std::optional<Expression>` (passar `try_at` direto). |
| 6 | `src/calculus/series.cpp:746, 758` — `strip_residual` | Nulo = “descarte este termo / corpo vazio” — sinal interno frágil: um novo chamador que trate nulo como “manter” vaza para `rebuild`/`make_add`. Guardas atuais completas (753-755, 768, 869). | `std::optional<Expression>` (`nullopt` = descartado). |
| 7 | `src/algebra/structural.cpp:700, 718, 781, 889` — `fold_linear`, `fold_rat_int_pow`, `fold_pow`, `fold_fn_trans` | Retornam `std::optional<Expression>` com **nulo engajado** (`Expression()` = erro de domínio / overflow / não-finito) vs `nullopt` (não dobrável). Tri-estado perdido. | `std::variant<NoFold, Expression, Absent>` ou `std::optional<std::optional<Expression>>`. |

## 2. Faces públicas sem canal de erro (aditivo: criar `*_report`/`Result`, manter a pura)

| Local | Problema | Proposta |
|---|---|---|
| `src/algebra/polynomial.cpp:758, 770` — `polynomial_quotient`/`polynomial_remainder` | **High.** Divisão por zero (entrada inválida) e não-polinômio (não aplicável) colapsam em `Expression()`. Internamente `divide_full` já retorna `pair<optional,optional>` — a perda é só na face. | `polynomial_quotient_report`/`_remainder_report` (`FrontierReport`) ou `Result<Expression>`; **não** só `optional`. |
| `src/algebra/structural.cpp:1108` — `n_evaluate` | Erros de domínio (5/0, log 0, arcsin 2) → `Expression()`, sem `*_report`. | `n_evaluate_report` (manter face pura). |
| `src/calculus/differentiate.cpp:249` — `differentiate(expr, var, RewriteTable)` | Única sobrecarga pública sem `Result` irmão e **sem teste** pinando o nulo. | Sobre-carga `Result<Expression>` (manter a pura p/ ABI). |
| `src/calculus/vector_ops.cpp:383` — `scalar_curl_2d` | Só retorno `Expression` num arquivo cujos irmãos (`GradientResult` etc.) têm `FailureKind`/`blocked_at`. Nulo não pinado. | `Result<Expression>` (ou `MaybeResult` se ausência ≠ entrada inválida). |
| `src/solver/ode_special.cpp:737, 742, 751` — `special_function`/`airy_function` | Fábricas públicas cujo único canal de falha é o nulo. | `std::optional<Expression>` / `Result<Expression, FailureKind>` (breaking). |
| `src/algebra/simplify.cpp:833` — `apply_rewrite` | `!functor.call` (argumento inválido) → `Expression()`. | `Result<Expression>` (functor também precisaria devolver `Result`). |
| `src/algebra/simplify.cpp:805` — `choose_searched` (via `best_candidate`) | `truncated` (recurso) e `forms.empty()` (sem melhora) colapsam. | `std::optional<Expression>` + flag de truncamento separada. |
| `src/algebra/structural.cpp:404, 414` — `numerator`/`denominator` | Nulo para entrada nula **e** para não-fração. | `MaybeResult<Expression>` (`nullopt` = não-fração, `Error` = entrada nula) ou `optional` (precedente: `coefficient`/`exponent`). |

## 3. Conversões internas → `std::optional<Expression>` (sem impacto de ABI)

| Local | Ocorrência |
|---|---|
| `src/calculus/integrate.cpp:3984, 3991, 4398, 4401, 4409, 4413` | Lambdas `single_face_f`/`build_f`: `canon_rat_div` falha → nulo; chamadores já guardam `is_null()`. |
| `src/calculus/integrate.cpp:3527` | `quadratic_reciprocal_with_parameter`: out-param `Expression*` (nulo = “forma detectada, sem menção ao parâmetro”). Precisa de struct `{found, optional<Expression>, positive}`, não de bare `optional`. |
| `src/calculus/integ_detail.cpp:1771, 1773` | `build_pv_value`: `!ratio` / `!scale_total` → nulo; chamador único guarda. |
| `src/calculus/integ_radical.cpp:115, 125` | `subst_pow_radicals`: guardas recursivas antes de `rebuild`/`make_pow`. |
| `src/calculus/sum_product.cpp:1735` | `range_part` (interno): malformado → nulo; consumidor único guarda os 4 campos. Accessors públicos (`sum_term` etc.) ficam `Expression()` (categoria A). |
| `src/calculus/sum_product.cpp:2973` | `gosper`: propagação redundante `ratio_expr.is_null() ? Expression() : …`, seguida de re-cheque. |
| `src/calculus/continuity.cpp:77, 79` | Locais em `classify_from_sides(LimitResult,…)`: conversão “sem `Exists` → nulo”. |
| `src/calculus/differentiate.cpp:26` — `or_null` | **Manter**: é a ponte legítima `optional →` contrato público; o fix é irmão `Result`, não tocar aqui. |
| `src/solver/ode_exact.cpp:1887, 3490` | `publish_basis`/`solve_parametric_coefficients`: clear de campo local descartado; o `bool`/`ResourceLimit` já carrega a falha. |
| `src/solver/ode_families.cpp:404` | `folded_product`: chamador já checa `is_null()` (452-455); zero já volta `number(0)` corretamente. |
| `src/solver/ode_special.cpp:1207` | `nth_special_power`: propaga `nullopt` de `special_derivative` via nulo. |
| `src/solver/solve.cpp:732, 735, 2592` | Lambda de `literal_rational_exponent` e `build_statement` (`ReductionResult::resolved()` é `!statement.is_null()`). |
| `src/solver/trig_solve.cpp:477, 601` | `published_data` (offset nulo) e `harmonic_numerator`. |
| `src/linalg/eigen.cpp:305` | `first_radical`/`SquareProof::radical`: nulo = “sem radical” (canal de igualdade direta). |
| `src/linalg/solve.cpp:372` | `mat03_canonicalize`: `value_or(Expression())` redundante — `mat03_allowed_entry` já rejeita nulo. |
| `src/algebra/polynomial.cpp:923` | `GcdResult.gcd` deveria ser `optional`; `value_or(Expression())` só na face pura. |
| `src/algebra/expand_factor_detail.cpp:738` | `ef::rebuild`: já envolve `optional` de `canon_render`; `factor.cpp:194` empurra sem checar. |
| `src/algebra/trigonometric.cpp:253, 876` | Sentinelas “sem fator 2/3” / “sem parte real”, discriminadas por flags. |
| `src/algebra/expand.cpp:1039` | `PwCase{false, Expression(), value}`: `optional<Expression> condition`. |
| `src/core/format.cpp:696` | `collect_nonzero_roots`: `pair<Expression, …>` com nulo = “fator constante / sem símbolo”. |
| `src/calculus/integrate.cpp:3871, 3939, …` (~27 sites) | **Manter**: `PvTransOutcome{Kind, Expression}` — `Kind` discrimina; nulo é invariante fora de `Value`. |
| `src/calculus/vector_ops.cpp:74, 86, 91` | **Manter**: `DiffComponentOutcome` com `FailureKind`+`FailureDetail`+`ComponentBlockCause`. |

## 4. Campos de struct com nulo sobrecarregado (migrar para `optional` em código novo)

Padrão-ouro já existente: `include/symmath/numeric/ode.hpp:125` (`event_function` é
`std::optional<Expression>`; `nullopt` = ausente, nulo engajado = `InvalidArgument`).

| Campo | Problema |
|---|---|
| `include/symmath/calculus/differentiate.hpp:46, 57` — `DiffVar::order` | Default via fábrica = 1, mas agregado `DiffVar{x, Expression()}` não normaliza e é rejeitado. |
| `include/symmath/calculus/series.hpp:26, 43` — `SeriesData::expansion_point` | Comentário diz `Expression() == 0`, mas default-construído é nulo, não `number(0)`; `positive_infinity()` já é nó real. |
| `include/symmath/calculus/limit.hpp:42` — `LimitPoint::target` | Nulo = infinito **e** “sem alvo”; `positive_infinity()`/`negative_infinity()` já existem. Preferir nó Extended. |
| `include/symmath/core/assumptions.hpp:62-64` — `Assumption::{subject, lhs, rhs}` | Nulo = “campo não usado pela kind” conflata com “campo ausente/inválido”. Fábricas já usam `Result<Assumption>`. |
| `include/symmath/inequalities/inequality.hpp:80, 82` — `InequalityConstraint::{lhs, rhs}` | Default nulo = lado ausente; `make_constraint` não valida (fábricas irmãs devolvem `optional`). |
| `include/symmath/linalg/linear_programming.hpp:24-25` — `VariableBounds::{lower, upper}` | Limpo (zero é `number(0)` explícito); `optional` só p/ código novo. |
| `include/symmath/calculus/sum_product.hpp:38` — `SumRange::step` | Sem inicializador; comentário “nulo (default) = 1”. |
| `include/symmath/core/expression.hpp:1109` — `piecewise(..., otherwise)` | Omitido vs nulo explícito indistinguíveis. |

**Campos legítimos que NÃO migrar:** `Replacement::{from, to}`
(`algebra/structural.hpp:69-70`) — nulo é valor de primeira classe
(`X() → Expression{}` apaga o termo, pinado); `VariableBounds` acima.

## 5. Codificação 0 → nulo (perde informação; pinado — mudar só com decisão)

- `src/solver/ode_classify.cpp:65-67` — `ode_classify_nonzero_or_null`: `OdeSpec.qx`
  nulo = homogênea (pinado em `tests/ode_classify_test.cpp:114, 161`; exceção
  documentada para `FirstOrderLinear`). Longo prazo: `bool homogeneous` ou
  `optional<Expression> qx`.
- `src/solver/ode_exact.cpp:1395, 2705, 2709, 2997` e `ode_special.cpp:2143` —
  fatores `x⁰`/`U⁰` omitidos via nulo (guardados, baixo risco).
- `src/calculus/integrate.cpp` — `PvTransOutcome` (ver §3: discriminado por `Kind`).
- `src/numeric/optimize.cpp:73, 92, 94` e `src/numeric/ode.cpp:224, 532` —
  `Expression()` como `var` para `sample_double` após substituição total
  (convenção guardada em `num_detail.cpp:1011-1015`); só um overload sem-var
  a eliminaria, custo > benefício.

## 6. `ast_arg_at`: o sentinela estrutural (2.148 call-sites)

`src/internal/ast_args.hpp:47` devolve `Expression()` em receptor nulo ou índice
fora do alcance; a disciplina é “o chamador confere `ast_arg_count` primeiro”
(header 8-11). Amostragem: quase todos os sites estão guardados por loop ou por
pré-condição `type() && ast_arg_count == N`; os 2 únicos riscos reais são os
de §1.2/§1.3. Recomendação: adicionar

```cpp
std::optional<Expression> try_ast_arg_at(const Expression&, std::size_t);
```

e migrar primeiro esses 2 sites (depois `args_range::operator[]`/`iterator::operator*`,
`ast_args.hpp:74, 102`), mantendo `ast_arg_at` legado. Não há variante `try_*`
hoje (só `try_rational`/`try_symbol_identity`/`try_fn_kind` em `Expression`).

## 7. Manter como está (verificado)

- `or_null` (`differentiate.cpp:26`); `entry_at_unchecked` (`linalg/matrix.cpp`) —
  pré-validado, nunca nulo por alcance (rename feito na correção anterior).
- Acumuladores `std::optional` em `matmul`/`matvec`/`dot`/`trace`/`folded_dot`/
  `row_dot`/`mat03_product_entry`/`polynomial_sum` (correção anterior; verificado).
- `push_operand` (`src/internal/node_build.cpp:55-59`) rejeita operando nulo —
  nulo nunca entra em árvore; `type()` sobre nulo recusa (só `is_null()` é sonda).
- `src/core/serialization.cpp:301` — `"null"` ↔ `Expression()` é round-trip
  correto (filhos nulos recusados como `NullChild`).
- `FrontierReport{Expression(), …}` sob `failed()` — `expression` é echo da
  entrada; `failure`+`reason` carregam o canal (não migrar p/ `optional`:
  quebraria inicializadores de 3 campos).
- `Head::functional_term()` (`head.cpp:39`): guardado por `kind()` nos testes;
  `std::optional` seria quebra de API — documentar pré-condição.
- `src/algebra/complex.cpp`, `expand.cpp` (exceto `split_piecewise`),
  `rational_reduce.cpp`, `ode_special.cpp:2224, 2276` (modelos de clear com
  `constants`/`conditions`): já têm `*_report` ou limpam campos irmãos.
- Campos stale após clear de `family` **são exceção**: `ode_exact.cpp:797, 1170,
  3019, 3049, 3143` e `ode_families.cpp:641` deixam `constants`/
  `derivative_values`/`order`/`terms` populados após `family = Expression()`.
  Limpar como fazem `ode_special.cpp:2224, 2276`.

## 8. Documentação obsoleta (sem mudança de código)

`differentiate.hpp:87, 218` (ordem fracionária “devolve `Expression()`” — a
assinatura já é `Result<Expression>`), `series.hpp:69`, `structural.hpp:2`
(extractors já são `Result`), `index.hpp:19-25`, `failure.hpp:5` (política que
contradiz `error.hpp:7-9`), `assumptions.cpp:3385` (`make_unary` morto — nunca
invocado).

## 9. Aplicação (executada após a auditoria)

Aplicado e verde (`math_calculus` 2475, `math_algebra` 1331, `math_solver` 343,
`math_linalg` 146, `math_quantico` 173, `inequalities` 628 verificações):

- **§1 (7/7):** `LimitResult::resolved()` exige `Exists + failure==None`;
  `dump_complex_node` recusa aridade ≠ 2; `RootOf` exige aridade 2;
  `rational_shape` só publica `hole` com altura provável; `eigen.cpp`:
  `entry_at`/`first_radical`/`SquareProof::radical` em `optional`; `series.cpp`:
  `strip_residual` em `optional`; `structural.cpp`: `FoldResult`
  (Value/Absent/NotApplicable) + cadeia `eval_*`/`eval_numeric_node` em
  `optional`, fronteira só em `n_evaluate`.
- **§3:** lambdas de `integrate.cpp`, `build_pv_value`, `subst_pow_radicals`,
  `range_part`/`gosper`, locals de `continuity.cpp`, helpers de solver
  (`folded_product`, `nth_special_power`, `build_statement`, `published_data`,
  `harmonic_numerator`, `literal_rational_exponent`), `GcdResult.gcd`,
  `ef::rebuild`, sentinelas de `trigonometric`/`PwCase`/`collect_nonzero_roots`,
  `mat03_canonicalize`.
- **§2 (aditivo, faces puras intactas):** `polynomial_quotient_report`/
  `polynomial_remainder_report` (via `divide_full_report`), `n_evaluate_report`,
  `try_numerator`/`try_denominator`, `try_special_function`/`try_airy_function`,
  `try_apply_rewrite`, `differentiate_checked`, `scalar_curl_2d_checked`.
- **§4 (viáveis):** `VariableBounds`, `SumRange::step`, `SeriesData::expansion_point`,
  `LimitPoint::target`, `InequalityConstraint::{lhs,rhs}` em `optional`.
  Campos stale após clear de `family` limpos em `ode_exact`/`ode_families`.
- **§8:** docs obsoletas corrigidas; lambda morto `make_unary` removido.

**Deferido (decisão de escopo, risco > benefício nesta rodada):** `DiffVar::order`
(270 usos em calculus), `Assumption::{subject,lhs,rhs}` (módulo de 3500 linhas),
`quadratic_reciprocal_with_parameter` (out-param → struct) e structs de prova
de `binomial_basis` em `ode_exact.cpp`; `apply_rewrite` em `Result` exigiria
migrar o tipo `RewriteFunctor::call` de todos os presets.
