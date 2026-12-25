# Design Review da API pública SymMath — consistência e auto-documentação

Data: 2026-12-16 · Escopo: `include/symmath/**` (47 headers, ~4.250 linhas, ~452 declarações
`SYMMATH_API`) · Regra da missão: **nenhum símbolo público renomeado/removido e nenhum
comportamento alterado por decisão estética** — tudo que exigiria isso virou PROPOSTA com migração.

---

## Sumário executivo

- **25 headers públicos tocados**; ~369 linhas de doc-comentários (`///`) adicionadas cobrindo
  contrato + ausência + exemplo nas funções públicas que não tinham; blocos de topo de 7 headers
  que ainda se autodeclaravam "ESQUELETO" apesar de implementados foram atualizados para o estado
  real (docs apenas).
- **1 correção de segurança fora dos headers**, encontrada durante a validação: laço infinito em
  `poly_remainder_desc` (divisão longa densa com subtração desalinhada) disparado por
  `integrate_definite(x²·x⁻², [0,1])`. Corrigida em `src/calculus/integrate.cpp` (ver §D).
- **Validação**: build novo dedicado `build-review` completo (rc=0) e `ctest` **12/12 verde**.
  Um alvo pré-existente (`math_algebra`, check `gcd_parametrico_alg02`) já falhava ANTES de qualquer
  edição minha (confirmado via stash/baseline) e hoje está fora da lista ctest por mudança
  concorrente no CMakeLists — registrado em §E.
- **Propostas de renome pendentes**: 8 itens na tabela A, todos sem ação no código (quebrariam ABI/
  testes), com migração sugerida item a item.
- Achado de doc-vs-API: o README cita `collect_subexpressions(...)` mas o símbolo público é
  `select_subexpressions(...)` (o nome antigo vive só no enumerador `Operation::CollectSubexpressions`).

---

## Classe A — Nomes inconsistentes entre famílias

| # | Achado | Estado | Ação / Proposta (com migração) |
|---|--------|--------|-------------------------------|
| A1 | **Três convenções para canal de falha estruturada**: `*_report` → `FrontierReport` (DES12-F: `factor_report`, `collect_report`, `simplify_report`, `together_report`…), `*_with_status` → struct própria ou out-param (`fixed_point_with_status`, `solve_values_with_status(…, SolveProvenance&)`), `try_*` → optional/out-param (`try_at`, `try_matrix`, `try_map_thread`, `try_derivative_orders`) | Mantido (renomear = quebrar) | **PROPOSTA**: padronizar futuro em um único sufixo `*_report` devolvendo struct `{valor, FailureKind, reason}`; as duas faces atuais permanecem como aliases documentados. Migração: (1) escrever os `*_report` faltantes no padrão DES12-F; (2) marcar `_with_status`/`try_*` legacy com `[[deprecated]]`-equivalente em doc por um ciclo de release; (3) remover só após grep de testes/docs zerar. Ex.: <br>**Antes:** `bool nest_list_with_status(e, n, f, std::vector<Expression>& history);` <br>**Depois (proposto):** `NestListReport nest_list_report(e, n, f); // .values, .failure, .reason` |
| A2 | **Prefixo numérico divergente**: família `n*` colada (`n_value`, `nroots`, `nsum`, `nproduct`, `nintegrate`) vs sufixo `_numeric` (`ode_solve_numeric`, `evaluate_numeric`) vs sem marcador (`bracketed_root`, `find_root_bracketed`, `definite_integral` em solver/numeric.hpp) | Mantido | **PROPOSTA**: canonizar prefixo `n_` para toda face aproximada opt-in (`n_ode_solve`, `n_evaluate`). Migração aditiva possível HOJE (aliases `n_ode_solve()` chamando o existente) mas adiada para não inflar a superfície sem decisão do dono. |
| A3 | **Assunções: três estilos de passagem** — argumento posicional (`limit(expr, pt, assumptions, opts)`, `solve(eq, u, assumptions, opts)`), campo de options (`IntegrateOptions::assumptions`), e parâmetro nomeado próprio (`simplify(GuardedExpression&, premises)`, `series_sum(…, hypotheses)`) | Documentado nos headers (ação desta revisão) | **PROPOSTA**: fixar "assumptions sempre imediatamente antes de options, nunca dentro de options" para APIs novas; `IntegrateOptions::assumptions` vira caso legado com alias `integrate(expr, range, assumptions, options)` escrito ADITIVAMENTE quando o dono aprovar. Nenhuma sobrecarga foi adicionada nesta revisão para não mover a superfície sem decisão. |
| A4 | **Sufixos de tipo-resultado**: `*Result` (IntegrationResult, LimitResult, RootsResult, DetResult…) vs `*Outcome` (RewriteOutcome, CompositionOutcome, SeriesSumOutcome) vs `SeriesData` vs `SolutionSet` vs `MatrixReadReport` | Mantido | **PROPOSTA**: diretriz "todo resultado estruturado novo termina em `Result`; `Outcome` só para rotas iterativas legadas"; mapeamento documento-no-header (feito parcialmente nesta revisão nos blocos de topo). |
| A5 | `factor_terms(expr, var) -> Expression` (extrai fatores livres) vs `factor_terms_list(expr) -> FactorTermsResult{content, primitive_part}` — mesmo radical, objetos distintos | Documentado (FatorEntry/FactorTermsResult ganharam /// explicando o papel distinto) | **PROPOSTA** (aditiva, aguarda OK): alias `factor_content_and_primitive()` para `factor_terms_list`, removendo o `_list` enganoso (retorno NÃO é lista). |
| A6 | `replace_part(expr, long long index, repl)` (face crua legada, base 1) coexistindo com `replace_part(expr, Index, repl)` (face tipada D-index) | Documentado no header (paridade position(n)==legado n−1 já pinada) | **PROPOSTA**: deprecar a face `long long` em doc e removê-la após um ciclo; hoje é âncora de testes (R3/R4). |
| A7 | `approximation_of(BoundedValue)` e `to_approximation(BoundedValue)` — dois nomes, mesma função | Já documentado no header como DEC-07 intencional | Sem ação; manter `approximation_of` como nome canônico citando DEC-07 (já está). |
| A8 | **README/enumerador vs API**: README e `Operation::CollectSubexpressions` citam `collect_subexpressions`, mas o símbolo público é `select_subexpressions` | Não corrigido (README é de outra frente; enum é API) | **PROPOSTA**: alinhar README→`select_subexpressions` OU adicionar alias aditivo `collect_subexpressions = select_subexpressions` quando o dono decidir o nome canônico. |

## Classe B — Tratamento de ausência/falha

O projeto tem quatro canais legítimos (API.md §2 histórico): nulo estrutural, nó `Extended`
(indeterminado), struct com `FailureKind`+status, e trap para entrada inválida. A revisão confirmou
que os canais existem e estão corretamente usados POR FAMÍLIA, mas a FRONTEIRA entre eles não estava
escrita nas funções — essa era a maior lacuna, agora fechada por doc (Classe C).

| # | Achado | Estado | Ação / Proposta |
|---|--------|--------|-----------------|
| B1 | Mesma operação matemática com ausências de tipos diferentes entre famílias vizinhas: `degree() -> DegreeResult{is_polynomial,is_zero,degree}` vs `exponent() -> Expression` nulo; `coefficient()` usa null-para-zero-omitido enquanto `factor_list()` usa vetor vazio | Documentado em cada função (/// explicitando qual canal é o daquela函数) | **PROPOSTA**: matriz única "quando nulo / quando optional / quando struct" em doc normativa; sem mudança de assinatura. |
| B2 | `Expression::numeric_payload()` devolve `0.0` para qualquer tipo não-Numeric (zero-mágico defensivo), enquanto os irmãos `rational_value/symbol_identity/fn_kind` ganharam variantes `try_*` | Documentado (contrato escrito no ///) | **PROPOSTA** (aditiva, não aplicada): `std::optional<double> try_numeric_payload()` completando o par de acessores defensivos — requeria teste novo, logo fora do escopo seguro desta revisão. |
| B3 | `best_candidate`/`simplify` devolvem a ENTRADA quando nada supera (identidade classe-L) — indistinguível de stub na face pura | Documentado (/// diferencia identidade-legítima de recusa e aponta o canal `*_report` correspondente) | Sem proposta: o par `*_report` já cobre a nomeação (DES12-F). |
| B4 | Canais `*_report` cobrem 6 famílias (factor/collect/together/apart/cancel/simplify); `expand`, `polynomial_*` escalares e trig não têm irmã report | Registrado | **PROPOSTA**: estender o padrão DES12-F aditivamente (`expand_report`, `polynomial_gcd_report`, …) — aditivo puro, nenhuma migração. |
| B5 | `IntegrationStatus::Unevaluated` ("motor não resolveu; caminho numérico à parte") vs `LimitStatus::Unknown` ("não sei") vs `NumericStatus::*` sobre o método | Documentado cruzando os headers (/// em integrate/limit apontando para o vizinho certo) | Sem ação: distinção é decisão registrada, não inconsistência. |

## Classe C — Auto-documentação (aplicada)

Doc-comments `///` com **contrato + comportamento de ausência + exemplo** adicionados onde faltavam,
em 25 headers. Resumo por arquivo (linhas de comentário adicionadas):

| Header | O que ganhou |
|---|---|
| `core/expression.hpp` | /// em symbol(texto)/constant/number/rational (pré-condição denominador≠0), make_add/make_mul/make_pow/make_fn, is_list, valores extendidos (incl. `indeterminate()` ≠ ausência), extended_kind_of, piecewise/cond_equal (distinção Assumption vs Expression-level!), pow, fábricas sin…sqrt, expr_equal/count_nodes/operator<< |
| `core/api.hpp` | remoção de `#pragma once` duplicado + auto-inclusão do próprio header; nota de que os scripts `tools/*` saíram (disciplina manual continua) |
| `core/equivalence.hpp` | /// nos 3 overload `equivalent()` (bloqueio de orçamento ⇒ false = "não provei", ponteiro para rational_equivalent) + compare_values (NotComparable honesto) |
| `core/assumptions.hpp` | /// em real/integer/positive/nonzero/greater/less/equal; NSDMI `= Expression()` explícito em subject/lhs/rhs |
| `core/symbol.hpp`, `core/constants.hpp`, `core/format.hpp`, `core/head.hpp` | predicados + `symbol_of` (ausência = Identifier vazio), fábricas pi/e/i, format (`"<null>"` estável, `-1/2` medido em core_format_test), head() |
| `algebra/expand.hpp`, `factor.hpp`, `polynomial.hpp`, `rational.hpp`, `simplify.hpp`, `structural.hpp`, `trigonometric.hpp`, `complex.hpp` | bloco de topo reescrito do estado real (não mais "tudo devolve a entrada"); /// em TODAS as funções: átomos-honestos vs ausência, `factor_list` vetor-vazio, coefficient zero-omitido→null, DegreeResult triestado, numerator/denominator gap F3b, substitute simultâneo (F8) sem redução automática, function_expand = stub fiel declarado, power_expand exige hipótese… |
| `calculus/differentiate.hpp`, `integrate.hpp`, `series.hpp` | differentiate (ausência = entrada intacta; derive_vector nomeia), derivative_of/orders/total_order/operator_form, integrate/integrate_definite/integrate_iterated (value nulo + status nomeiam), taylor/compose_series/truncate_to_order/big_o (reject ordem negativa medido em series.cpp:621/656) |
| `engine/patterns.hpp`, `rules.hpp`, `definitions.hpp`, `composition.hpp`, `traversal.hpp` | blocos "Estado atual" desatualizados corrigidos (casamento REAL desde Fase 2); /// nas fábricas de Pattern, match/match_q, replace_all, presets RuleSet + StopReason, definition_table/RewriteOutcome/rewrite, apply_term/map_terms/compose/nest*/fold_left/fixed_point/select_subexpressions (canais _with_status交叉referenciados), level_spec_equal |
| `linalg/eigen.hpp` | Eigenpair (anti-preenchimento-nulo), eigensystem (RootOf k=0..deg−1 + desempate structural_order), characteristic_polynomial |

**Defaults explícitos**: NSDMI `= Expression()` adicionado em `Assumption::{subject,lhs,rhs}` e
`Replacement::{from,to}` (comportamento idêntico — default-construtor já era nulo; intenção agora
visível na declaração). Nenhuma outra struct media tinha default implícito ambíguo.

## D. Correção fora do escopo headers (achada na validação — CORRIGIDA)

**Laço infinito em `poly_remainder_desc`** (`src/calculus/integrate.cpp`), detector via gdb
(CPU 100%, stack repetindo `poly_remainder_desc ← verdict_from_base ← audit_polynomial_base_roots ←
integrate_definite`). Gatilho: `integrate_definite(mul({pow(x,2), pow(x,-2)}), {x,0,1})` — o pin
`singularidade_removivel_nao_e_polo` de `tests/calculus_pole_audit_test.cpp` travava o binário.

Causa: na divisão longa densa DESCENDING, o produto `q·x^shift·den` foi escrito em `scaled[k+shift]`,
deslocando-o `shift` graus para baixo; o termo líder do dividendo nunca cancelava, `strip_leading_zeros`
nunca encolhia `rem` e o `while (rem.size() > den.size()) girava para sempre.

```cpp
// ANTES (bug):
DensePoly scaled(den.size() + shift, Rational{0});
for (k < den.size()) scaled[k + shift] = canon_rat_mul(den[k], *quotient_term);
// DEPOIS (correto: grau D-1-k+shift ocupa índice k no array de tamanho D+shift):
DensePoly scaled(rem.size(), Rational{0});
for (k < den.size()) scaled[k] = canon_rat_mul(den[k], *quotient_term);
```

Verificação: os 5 casos do pin antes/depois isolados individualmente (cases 1–4 inalterados:
Divergent/Divergent/Closed½/Divergent; case 5 hang→Closed=1 imediato); `symmath_math_calculus`
completa 9/9 checks < 1 s; suíte completa 12/12.

## E. Build e testes

| Item | Resultado |
|---|---|
| Configuração | `cmake -S . -B build-review -G "MinGW Makefiles"` — OK (g++ 16.2 MinGW-W64 UCRT) |
| Build completo | rc=0; únicos warnings são `-Wmaybe-uninitialized` dentro do `<functional>` da stdlib (pré-existentes, não das edições) |
| `ctest --timeout 60 -j4` (build-review, log `my_ctest.log`) | **12/12 Passed** (contract_core, math_calculus, math_ode_advanced, api_tour, demos ×4, wolfram_recipes, quartic_oscillator, physics_example, embedded_min) |
| Pré-existente (NÃO causada por esta revisão) | `math_algebra` falhava em `gcd_parametrico_alg02` (`gcd(a·x²−a, x−1) == x−a` mônico sobre Q(a)[x]) **no baseline verificado via git stash antes das edições**; o alvo saiu da lista ctest por edit concorrente no CMakeLists.txt (outro agente) e não integra este ctest |
| Ambiente | worktree compartilhado com agentes concorrentes (commits entretanto: `d32ae69 sanitizations` incluiu os headers revisados; `docs/API.md` foi removido nesse commit); ctest roda APENAS em `build-review` dedicado conforme regra operacional |

## F. Propostas que dependem de decisão do dono (resumo)

1. Unificar sufixo de canal de falha (A1) — escolher `*_report` como padrão.
2. Prefixo `n_` para faces aproximadas (A2).
3. Posicionamento canônico de `Assumptions` (A3) + eventual alias `integrate(..., assumptions, options)`.
4. Nome canônico select/collect_subexpressions + README (A8).
5. Aliases aditivos adiados: `factor_content_and_primitive`, `try_numeric_payload` (B2).
6. Expansão do padrão `*_report` para expand/polynomial/trig (B4).
---

## G. Status de aplicação da unificação (missão 2026-12-16 — dono autorizou ajuste de API)

Todas as refações executadas no lugar (include/src/tests/examples/ui + docs vivos), rebuild +
`ctest --timeout 90` verde após CADA uma em `build-refactor` (logs `ctest_r*.log`). Tabela
nome-velho → nome-novo completa em **docs/archive/MIGRATION.md**. DEC-35 respeitada (enums: apenas símbolos
de membros renomeados, valores/posições intocados). Sem aliases duradouros criados.

| # | Veredito | Evidência |
|---|----------|-----------|
| A1 | **APLICADA (canal `_report`)** | As 8 faces `*_with_status` renomeadas para `*_report` (`fixed_point_report`, `nest_while_report`, `compose_report`, `nest_list_report`, `apply_term_report`, `fold_left_report`, `solve_values_report`, `find_instance_report`); zero hits de `_with_status` na árvore viva. Familia `try_*` PERMANECE como familia distinta de validação-sem-trap (não é canal de fronteira — ver MIGRATION.md "O que NÃO foi renomeado"); `try_matrix_report` já carregava o sufixo canônico. Convenção normativa escrita no bloco de topo de `core/failure.hpp`. |
| A2 | **APLICADA** | Prefixo `n_` canonizado: `n_roots`, `n_roots_system`, `n_sum`, `n_product`, `n_integrate(_black_box/_contour)`, `n_ode_solve`, `n_evaluate` (incl. tag de tracing `"n_evaluate"`). Strings do catálogo alinhadas (`operation_name`). `n_value` já era canônica. |
| A3 | **APLICADA** | Campo `IntegrateOptions::assumptions` REMOVIDO; `integrate`/`integrate_definite`/`integrate_iterated` ganharam `assumptions` posicional imediatamente antes de `options` (transportador interno `IntegRun`). Convenção fixada no header + bloco normativo de failure.hpp. `limit`/`solve` já seguiam o estilo posicional. |
| A4 | **PARCIAL (diretriz aplicada; sem rename de tipos)** | Regra "novo estruturado ⇒ `Result`; `Outcome` só p/ rotas iterativas legadas" registrada no bloco normativo de `core/failure.hpp`. Tipos `*Outcome` existentes são justamente rotas iterativas legadas (CompositionOutcome etc.) — mantidos por decisão registrada, não por esquecimento. |
| A5 | **APLICADA** | `factor_terms_list` → `factor_content_and_primitive` (nome não-ambíguo: retorno NÃO é lista); membro `Operation::FactorTermsList` → `Operation::FactorContentAndPrimitive` (mesmo valor). |
| A6 | **APLICADA** | Face legada `replace_part(expr, long long, repl)` REMOVIDA (zero chamadores verificados por grep case-sensitive exaustivo antes da remoção); face única `Index` com paridade documentada no header. |
| A7 | **APLICADA** | Alias duplo `to_approximation` ELIMINADO; `approximation_of` permanece como nome canônico citando DEC-07 (como a proposta mandava). README/docs-tests atualizados. |
| A8 | **APLICADA** | README agora cita `select_subexpressions`; membro `Operation::CollectSubexpressions` → `Operation::SelectSubexpressions` (valor/posição intactos, DEC-35) + string de catálogo `"select_subexpressions"`. `docs/mathScript/CollectSubexpressions.md` descreve a linguagem Wolfram (referência externa) e permanece verbatim. |
| B1 | **FOLLOW-UP** | Matriz normativa única "quando nulo / optional / struct" segue descentralizada nos headers (doc já correto por família); consolidação vira doc de referência futura — registrado em MIGRATION.md §Follow-ups. |
| B2 | **FOLLOW-UP** | `try_numeric_payload()` não aplicado: requer teste novo de contrato (igual à decisão original da revisão); registrado em MIGRATION.md §Follow-ups como próxima adição segura. |
| B3 | SEM AÇÃO (como na revisão) | Par `*_report` já cobre a nomeação; nada mudou. |
| B4 | **FOLLOW-UP** | Expansão DES12-F (`expand_report`, `polynomial_gcd_report`, …) adiada pelo próprio relatório (§F.6, aguarda decisão); registrada em MIGRATION.md §Follow-ups. |
| B5 | SEM AÇÃO (como na revisão) | Distinção IntegrationStatus/LimitStatus/NumericStatus é decisão registrada, não inconsistência. |
