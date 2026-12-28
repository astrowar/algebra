# Decisoes.md — Auditoria das decisões D-01…D-20

> **Arquivo autocontido, pronto para copiar e colar em outra IA.**
> Se você recebeu este arquivo, ele substitui o trabalho de re-auditar
> `docs/PENDENCIAS.md` e `docs/decisoes_pendentes_api.md` do zero. As linhas
> `arquivo:linha` são evidências verificadas no HEAD indicado; **linhas podem
> driftar — antes de agir, re-verifique com `grep` pelo nome da função/tipo,
> não confie cegamente no número da linha.**

---

## 0. Instruções para a IA receptora (leia antes de agir)

1. **Você NÃO decide D-DEC.** Todas as decisões D-01…D-20 abaixo são do
   **dono do projeto**. Executores/IA podem: investigar, preparar propostas,
   escrever testes, implementar apenas o que já é aditivo e reversível sem
   mudar o contrato. Se a implementação exigir alterar/remover uma declaração
   pública, mudar um default, trocar um retorno ou mudar um resultado
   matemático — **pare, registre e peça decisão ao dono**. Não tome a decisão
   por conta própria, nem mesmo quando o código "parece" já decidida (ver §5).
2. **Princípios da casa (já decididos, não são D-0x):**
   - *Ausência sobre palpite*: recusar honestamente (`nullopt`,
     `FailureKind::NotSupported`, `Expression()` nulo com motivo nomeado) é
     resultado válido; valor fabricado ou status mais forte que o provado é
     defeito, mesmo com testes verdes.
   - *Aditivo-only* em headers públicos: novas declarações entram; nada
     existente muda ou sai sem decisão de política explícita do dono.
   - *Ausência nomeada*: toda recusa carrega `FailureKind` tipado e, quando
     há literal canônico, `reason` da matriz normativa
     (`include/symmath/core/failure_matrix.hpp`, append-only).
   - `Assumptions` vem imediatamente **antes** de `options` (convenção A3).
   - `try_*` (validação defensiva sem trap) ≠ `*_report` (canal de fronteira).
   - **Golden/pin nunca é editado para fazer um teste passar.** Se um golden
     quebra por uma mudança, a mudança está errada.
3. **Perfil embarcado** (`SYMMATH_NO_IO`, sem exceções) continua compilando —
   verificar em qualquer mudança de header.
4. Ao despachar trabalho, pegue o ID daqui, verifique a evidência individual
   no código atual e, ao concluir, atualize **a linha correspondente** neste
   arquivo e em `docs/PENDENCIAS.md` no mesmo commit. Decisões fechadas não
   se re-despacham sem re-verificação individual.

---

## 1. Snapshot e método da auditoria

| Campo | Valor |
|---|---|
| Repositório | `/home/astro/dev/algebra` (SymMath — CAS em C++23) |
| HEAD auditado | `00ff144b` (`feat(nodes-passo2): consolidação, variáveis ligadas e mutação REPL`) |
| Branch | `v2` |
| Estado na auditoria | working tree **clean** |
| Baseline de comparação | `395860d0` (`feat(nodes-passo2): serialização estrutural, property tests, docs e correção de UB em fallthroughs`) |
| Commits desde a baseline | **Apenas 1**: `00ff144b` (107 arquivos, +13085/−2269) |

**Método executado:**

- `git log 395860d0..HEAD --stat` e `git diff --name-only 395860d0..HEAD`;
  o único commit desde a baseline é `00ff144b` (nodes-passo2 + docs +
  mutação REPL). **Nenhum header de contrato D-01…D-14 foi alterado** —
  `docs/decisoes_pendentes_api.md` ganhou só 2 linhas de índice
  (`+2` no diff). Mudanças de código tocaram `src/`, `ui/adapter/`, testes
  e docs (`docs/nodes_passo2.md`, `docs/nodes_audit.md`,
  `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md`, `docs/PENDENCIAS.md`).
- `grep` por defaults (`FailureKind failure = ...`), construtores,
  assinaturas, `*_report`, `SYMMATH_API using`, `NodeType`/`NodeIdentity`,
  stubs e `[[deprecated]]` em `include/`, `src/`, `tests/`, `esp32/`.
- Fontes consultadas: `docs/PENDENCIAS.md` (índice único),
  `docs/decisoes_pendentes_api.md` (D-01…D-14, verificado em 32b52bad /
  2026-12-25), `docs/nodes_passo2.md` §18 e §20,
  `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I, `docs/switch_audit.md`
  (D-17), `docs/api_map.md`, árvore `esp32/`.

**Conclusão central:** desde a baseline, **nenhuma decisão D-01…D-20 foi
tomada formalmente**. O único fechamento de fato é D-16 (docs versionados
pelo commit `00ff144b`). `docs/PENDENCIAS.md` afirma "20 abertos, 0
parciais" — **isso está errado**: a auditoria encontrou 8 parciais. Os
detalhes item a item estão em §4.

---

## 2. Legenda de status

| Status | Significado |
|---|---|
| **ABERTA** | Nada implementado/decidido; aguarda o dono. |
| **PARCIAL** | Parte já implementada (muitas vezes antes da baseline) ou pré-requisito cumprido; decisão final / restante ainda aberto. |
| **FECHADA** | Decisão efetivamente aplicada no HEAD. |
| **⚑** | Item que **parece já decidido no código** (arbitragem anterior, implementação parcial ou commit que o aplicou), mas cuja decisão **não está registrada** como fechada nos docs de pendências. Tratar como aberto até o dono confirmar — não implementar/remover com base no ⚑. |

---

## 3. Tabela-resumo (D-01…D-20)

| ID | Status | Evidência (curta e concreta) | Decisão desde a baseline? |
|---|---|---|---|
| D-01 | **ABERTA** | `include/symmath/numeric/roots.hpp:37,69` e `linalg/solve.hpp:58` default `NotSupported` vs `solver/solve.hpp:114,156`, `solver/ode_exact.hpp:171` default `None` | Não — headers intocados |
| D-02 | **ABERTA** ⚑ | `include/symmath/core/numeric_facade.hpp:48,53,58,63` construtores implícitos, sem `explicit` | Não — intocado desde baseline |
| D-03 | **PARCIAL** | União F6 feita: `include/symmath/core/expression.hpp:429` guarda `NumericValue`; mas `core/numeric_value.hpp:30` `class Numeric` ainda pública, `expression.hpp:687` `numeric_value_of` | Não (F6 anterior à baseline) |
| D-04 | **ABERTA** | `include/symmath/core/gaussian_value.hpp:157` `gaussian_pow(..., unsigned long long)`; `src/internal/gauss_detail.hpp:80` `gauss_pow_negative` removido | Não |
| D-05 | **PARCIAL** | `transform(..., options, assumptions)` existe `include/symmath/engine/rules.hpp:237`; mas `series_sum` hipóteses por último `calculus/series.hpp:156`; sentinelas intactas | Não |
| D-06 | **PARCIAL** | Muitos `*_report` existem (expand/factor/simplify/polynomial/composition); `factor_list` `algebra/factor.hpp:51` sem report; `SquareFreeResult` `algebra/polynomial.hpp:204` sem `reason` | Não (sweep incompleto) |
| D-07 | **ABERTA** | `match_q` idêntico a `match` (`engine/patterns.hpp:320`, `src/engine/patterns.cpp:558-560`); nenhum `[[deprecated]]`; enums paralelos `OdeClass`/`OdeFamily` | Não |
| D-08 | **PARCIAL** | `power_expand(Assumptions)` consulta `power_tree` (`src/algebra/trigonometric.cpp:1176`); overload `bool` passa `Assumptions{}` (`:1186`); `limit`/`complex_expand` ignoram o parâmetro | Não |
| D-09 | **ABERTA** | `grep BUILD_SHARED_LIBS\|install(\|export(` em `CMakeLists.txt`: vazio; `SYMMATH_API using` em `core/complexity.hpp:16`, `engine/composition.hpp:31` | Não |
| D-10 | **ABERTA** | `CMakeLists.txt:215` `target_include_directories(symmath PUBLIC ... ${CMAKE_CURRENT_SOURCE_DIR}/src)`; `src/core/identifier.hpp` ainda 0 bytes | Não |
| D-11 | **PARCIAL** | Pontes só em `include/symmath/numeric/result.hpp:86-111` (5 witnesses; `results_from_roots` só 1ª raiz); nenhum retorno migrado; `OdeSolution` sem ponte | Não |
| D-12 | **ABERTA** | `src/calculus/limit.cpp:245-253` `limit_multivariate` stub `NotSupported`; `src/algebra/factor.cpp:254-259` `factor_complete` → `factor()` | Não |
| D-13 | **PARCIAL** ⚑ | `numv_eval` recursivo digitiza compostos (`numeric/transcendent.hpp:72-157`); `transcendental_digits()` ainda π/e isolados; docs dizem `[ADIADO]` | Não (HEAD só refatorou `transcendent.cpp` para switches) |
| D-14 | **PARCIAL** | `Matrix::at` 1-based documentado `linalg/matrix.hpp:11,92-100`; `interpolate` `numeric/ode.hpp:132`, `BvpCondition::component` `numeric/ode_advanced.hpp:127`, `OdeCrossing::event_index` `:88` sem base declarada | Não |
| D-15 | **ABERTA** | `esp32/repl_cardputer_slim/src/lib/inc/symmath/core/expression.hpp:29` ainda `enum class NodeType`; `esp32/` ausente do diff `395860d0..HEAD` | Não |
| D-16 | **FECHADA** ⚑ | `git ls-files` inclui `docs/nodes_passo2.md` e `docs/nodes_audit.md`, adicionados por `00ff144b` | **Sim** — de fato, pelo commit |
| D-17 | **ABERTA** | `docs/switch_audit.md:91-94` "fica pendente por decisão"; `src/calculus/integrate.cpp:4262-4310` gates extraídos, sem testes de ordem por gate | Não (HEAD: só +10 linhas) |
| D-18 | **PARCIAL** | Pins feitos no `00ff144b`: `tests/node_identity_intrafamiliar_test.cpp:259-272`; `integrate`/`differentiate` de `Piecewise`/`Apply` ainda não implementados | Pré-requisito (pin) sim; decisão não |
| D-19 | **ABERTA** | `docs/nodes_passo2.md` §18 (linhas 1409-1480): expandir só após auditoria completa; enums reservados (`quantum_node.hpp:12`, `linear_algebra_node.hpp:14`, `numeric_node.hpp:18`) | Não — "Nenhum `NodeType` novo criado" |
| D-20 | **ABERTA** | Só a matriz manual `docs/architecture/algorithm_support_matrix.md`; recomendação em `docs/nodes_passo2.md:1554-1577`; nenhum gerador | Não |

**Contagem auditada: 11 ABERTA · 8 PARCIAL · 1 FECHADA (de fato).**
`docs/PENDENCIAS.md` (Resumo) diz "20 abertos / 0 parciais" — **atualizar**.

---

## 4. Detalhamento item a item

### D-01 — Polaridade default de `FailureKind` (contrato, quebra)
- **Estado:** dois defaults opostos coexistem. Numéricos/linalg:
  `FindRootResult`/`RootsResult` (`numeric/roots.hpp:37,69`),
  `linalg/solve.hpp:58`, `numeric/ode.hpp:95` nascem `NotSupported`.
  Simbólicos: `SolutionSet` (`solver/solve.hpp:114,156`) e
  `SymbolicOdeResult` (`solver/ode_exact.hpp:171`) nascem `None`.
  `numeric/result.hpp:63` (`NumericalResult`) também é `None`.
  `failure == None` **não** pode ser usado uniformemente como "intocado".
- **Desde a baseline:** nenhum desses headers mudou.
- **Risco de mexer sem cuidado:** `identity_system_set`
  (`src/solver/solve.cpp:140`) devolve `SolutionSet{}` com `failure`
  deliberadamente `None` ("processável, mas não fecha"). Se o default
  virar `NotSupported`, esse caminho passa a parecer falha. **Pré-condição
  de qualquer aprovação:** grep por retornos default-construídos
  (`SolutionSet result;`, `X result;` sem atribuição de `failure`) e
  atribuição explícita em cada um.
- **Opções (recomendação do auditor, não vinculante):** (a) manter
  divergência documentada; (b) padronizar `NotSupported` ("não calculado")
  — recomendado; (c) padronizar `None` — perigoso (default vira "sucesso"
  silencioso). Pode ser feito a qualquer momento; desbloqueia D-11.
- **Ação:** nenhuma até decisão do dono.

### D-02 — Construtores implícitos de `NumericValue` (contrato, quebra)
- **Estado:** `NumericValue(int/long long/Rational/double)` implícitos em
  `include/symmath/core/numeric_facade.hpp:48,53,58,63` (sem `explicit`);
  fábricas nomeadas `integer/rational/machine` também existem. Assim
  `NumericValue a = 3;` (exato) e `NumericValue b = 3.0;` (aproximado)
  são sintaticamente indistinguíveis.
- **⚑ De fato possivelmente já decidido (pré-baseline):** o comentário do
  header e `docs/api_map.md:21` dizem "construtores IMPLÍCITOS (arbitragem
  do dono: 'use recursos do C++; projeto em C++23')", commit `17ba6b1a`
  (17/dez). Mas `docs/decisoes_pendentes_api.md` (verificado 25/dez) e
  `PENDENCIAS.md` ainda listam D-02 como aberto. **Não fechar nem
  alterar sem confirmação do dono** — a arbitragem pode ter sido sobre o
  armazenamento `variant`, não sobre `explicit`.
- **Desde a baseline:** intocado.
- **Ordem:** só depois de D-03 (não pagar migração duas vezes).
- **Ação:** nenhuma até decisão do dono.

### D-03 — Superfície de folhas `Numeric` / união de `Node` (representação, quebra)
- **Estado:** a primeira metade (F6) **já foi feita antes da baseline**:
  `Node` guarda um único `NumericValue` na união
  (`include/symmath/core/expression.hpp:429`). Mas `Numeric` (double-only)
  continua tipo público visível (`include/symmath/core/numeric_value.hpp:30`)
  com pontes paralelas: `numeric_value_of` (`expression.hpp:687`),
  `try_numeric_payload` (`expression.hpp:605`), `NumericValue::to_double()`.
- **Desde a baseline:** nenhuma mudança nessas pontes (só comentário de
  escape-hatch em `rebuild`, `expression.hpp` no diff do HEAD).
- **Ação:** aposentar `Numeric` visível exige auditoria de todos os
  consumidores internos. D-03 precede D-02 e D-13. Awaiting owner.

### D-04 — Tipos de expoente de `pow` (assinatura, quebra)
- **Estado:** cinco grafias: `gaussian_pow(..., unsigned long long)`
  (`include/symmath/core/gaussian_value.hpp:157`) — o doc promete
  negativos, mas a assinatura não permite expressá-los e `std::optional`
  nunca é `nullopt` por essa via; `Integer::pow(unsigned)`
  (`src/core/integer.cpp:571`); `RationalInterval::pow(long long)`
  (`src/core/interval.cpp:92`); `pow(Expression, long long)` e
  `pow(Expression, Expression)`.
- **Desde a baseline:** `src/internal/gauss_detail.hpp:80` confirma
  "(`gauss_pow_negative` removido: sem chamador — `gaussian_pow` só expõe
  expoente unsigned)". Não há overload assinado.
- **⚠ Armadilha:** adicionar `long long` ao lado de `unsigned long long`
  torna `gaussian_pow(z, 2)` **ambíguo** (literal `int` converte igual
  para ambos) e quebra a compilação. Saídas que respeitam aditivo-only:
  (i) nome novo (`gaussian_pow_signed`), ou (ii) template restrito a
  inteiros com sinal. Recomendação do auditor: (i), sem tocar
  `Integer::pow` (teto `unsigned` ali é invariante).
- **Ação:** nenhuma até decisão do dono.

### D-05 — Ordem de parâmetros / sentinelas "off" (assinatura, parcial)
- **Estado:** regra A3: `Assumptions` imediatamente antes de `options`.
  Exceções vivas: `series_sum` (hipóteses por último)
  `include/symmath/calculus/series.hpp:156-158`; `polynomial_quotient`
  (variável por último) `include/symmath/algebra/polynomial.hpp:134-136`.
  Sentinelas "desligado" codificadas de 4 jeitos: `0`
  (`OdeOptions::max_steps`, `include/symmath/numeric/ode.hpp:54`),
  `-1` (`LevelSpec::depth`, `include/symmath/engine/traversal.hpp:13`),
  `Expression()` (ponto de expansão = 0, ordem = 1, ou "ausência") e
  `std::nullopt` (`Goals`).
- **Parcial:** `transform` ganhou overload
  `transform(..., options, assumptions)` (`include/symmath/engine/rules.hpp:237`,
  pré-baseline), mas os outros dois desvios e as sentinelas não mudaram.
- **Desde a baseline:** nenhum.
- **Ação:** tratar família por família, nunca em lote global; reordenar
  parâmetros é quebra. Awaiting owner.

### D-06 — Canal de recusa: `*_report` vs campo tipado (contrato, aditivo)
- **Estado:** `FrontierReport` cobre algebra/calculus em parte. Existem
  reports para `expand`, `expand_all`, `factor`, `simplify`,
  `full_simplify`, `collect`, `polynomial_gcd/resultant/discriminant`,
  `complex_conjugate/abs`, `together/apart/cancel`, `trig_factor`,
  `compose/nest_list/apply_term` etc. (grep `_report` em `include/`).
  Lacunas conhecidas: `factor_list` (`include/symmath/algebra/factor.hpp:51`)
  sem report; `SquareFreeResult` (`include/symmath/algebra/polynomial.hpp:204-221`)
  tem `failure` mas **sem `reason`**; `coefficient*` e `trig_*` incompletos;
  `differentiate_with_reason` é out-param único.
- **Desde a baseline:** nenhum sweep novo (o diff do HEAD tocou só
  `expand.hpp` em comentário de round-trip, não reports).
- **Regra sugerida (não vinculante):** operações que devolvem
  `Expression`/vetor puro ganham `*_report`; operações que já devolvem
  struct ganham `failure` + `resolved()`/`failed()`.
- **Ação:** aditivo — pode ser feito por família **sem decisão de quebra**,
  mas a política (quantas faces ganham irmão `*_report`) é D-DEC. D-06
  precede D-11.

### D-07 — Faces duplicadas: alias / deprecate / implementar (política)
- **Estado:** `match`/`match_q` são duplicatas exatas:
  `include/symmath/engine/patterns.hpp:320` e
  `src/engine/patterns.cpp:558-560` (ambos delegam a
  `match_with_bindings(...).matched()`). `series`/`taylor` é alias literal
  (`include/symmath/calculus/series.hpp:50`). `simplify`/`full_simplify`
  idênticos com `transformations` explícitas; `expand`/`expand_all`.
  Taxonomias paralelas de EDO: `OdeClass` (`solver/ode_exact.hpp:31`) vs
  `OdeFamily` (`solver/ode_families.hpp:42`); `OdeMethod`
  (`numeric/ode.hpp:42`) vs `OdeSolutionMethod`
  (`solver/ode_families.hpp:73`). **Nenhum `[[deprecated]]` existe** em
  nenhum desses headers (grep confirmado).
- **Desde a baseline:** nenhuma unificação/depreciação (só nota sobre
  `headed` em `patterns.hpp`).
- **Regra única (resolve contradição com D-12):** deprecate apenas
  duplicatas **exatas e sem futuro** (`match_q`); faces com capacidade
  pendente (`factor_complete`) **nunca** são deprecadas — ficam na
  superfície com recusa nomeada.
- **⚠ Custo oculto:** `[[deprecated]]` gera warning em todo chamador; se
  o CI adotar `-Werror`, vira quebra. Verificar chamadores antes.
- **Ação:** nenhuma até decisão do dono. D-08 precede D-07 (não deprecate
  face que ainda pode ganhar comportamento, ex. `power_expand(bool)`).

### D-08 — `Assumptions` efetivamente consultadas (comportamento, quebra de resultados)
- **Estado (parcial):**
  - `power_expand(expr, Assumptions)` **consulta**: delega a
    `power_tree(expression, assumptions)` (`src/algebra/trigonometric.cpp:1176-1178`).
    Mas `power_expand(expr, bool allow_conditional)`
    (`:1186-1189`) chama `power_tree(expression, Assumptions{})` — ou
    seja, `true` **não muda nada** hoje.
  - `limit(..., Assumptions, ...)` **não consulta**: o header admite
    explicitamente `include/symmath/calculus/limit.hpp:111-114`
    ("hoje as regras escalares de limit() não o consultam").
  - `complex_expand(expr, Assumptions)` é no-op:
    `src/algebra/complex.cpp:476` (parâmetro sem nome, "hoje não alteram
    o resultado").
- **Desde a baseline:** nenhum (a mudança em `trigonometric.cpp` no HEAD
  é de outros caminhos, não de `power_expand`).
- **Ação:** implementar por família, começando por `power_expand(bool)`.
  Mudar resultados pode quebrar goldens — pin antes, golden nunca se edita.
  D-08 precede D-07.

### D-09 — Build compartilhado `SYMMATH_BUILD_SHARED` (não quebra)
- **Estado:** a macro nunca é definida: `grep BUILD_SHARED_LIBS\|install(\|export(`
  em `CMakeLists.txt` retorna vazio. `include/symmath/core/api.hpp:36-40`
  define `SYMMATH_EXPORT` só se `SYMMATH_BUILD_SHARED` estiver definido;
  hoje `SYMMATH_API` expande para nada. Definir a macro quebra a compilação
  porque `SYMMATH_API` foi posto sobre `using` aliases e campos, onde
  visibility não faz sentido: `core/complexity.hpp:16`,
  `engine/composition.hpp:31,34,37,40`, `engine/rules.hpp:56`,
  `engine/patterns.hpp:54`, `linalg/solve.hpp:35` (grep confirmado).
- **Desde a baseline:** intocado.
- **Ação:** ou corrigir a macro (marcador separado para aliases/campos) e
  adicionar alvo compartilhado ao ctest, ou remover a promessa e
  documentar "estático/header-only". Awaiting owner. D-09 precede D-10.

### D-10 — `src/` no include path público (build, quebra consumidores internos)
- **Estado:** `CMakeLists.txt:215`:
  `target_include_directories(symmath PUBLIC ... ${CMAKE_CURRENT_SOURCE_DIR}/src)`
  expõe `src/internal/*` e `*_detail.hpp` a consumidores externos.
  `src/core/identifier.hpp` é um arquivo de **0 bytes** que sombreia
  `include/symmath/core/identifier.hpp` (4.411 bytes) quando `src/` vem
  antes de `include/` na ordem de `-I` (risco condicional, não garantia).
- **Desde a baseline:** intocado; 15+ arquivos de `tests/` incluem
  headers internos (`internal/stack_budget.hpp`, `internal/poly_canon.hpp`,
  `internal/nonzero_canon.hpp`, `calculus/calc_detail.hpp`,
  `solver/solve_detail.hpp`, …) — são pins deliberados de comportamento
  interno, e `PRIVATE` quebra a compilação deles sem dar include próprio
  aos alvos de teste.
- **Recomendação do auditor:** `PRIVATE` na biblioteca + `target_include_directories(... PRIVATE src)`
  nos alvos de teste. Apagar o `identifier.hpp` vazio é higiene.
- **Ação:** nenhuma até decisão do dono. D-09 precede D-10.

### D-11 — Faces numéricas → `NumericalResult` (contrato, quebra)
- **Estado (parcial):** `NumericalResult` é o contrato canônico
  (`include/symmath/numeric/result.hpp:53`), mas as pontes cobrem só
  5 witnesses: `results_from_find_root`, `results_from_roots`
  (**mantém só a primeira raiz**, `result.hpp:89-92`),
  `result_from_n_integration`, `result_from_optimization`,
  `result_from_n_sum` (`result.hpp:86-111`). `OdeSolution`
  (`numeric/ode.hpp:89`) não tem ponte. Nenhum retorno foi migrado;
  `Approximation` não-opcional (zero-mágico) convive com
  `std::optional<Approximation>` em `NumericalResult`.
- **Desde a baseline:** intocado.
- **Ação:** ponte aditiva primeiro, troca de retorno só depois de um ciclo
  de testes verdes nos dois canais. D-06 precede D-11. Awaiting owner.

### D-12 — `limit_multivariate` / `factor_complete`: implementar ou aposentar
- **Estado:** `limit_multivariate` é stub permanente:
  `src/calculus/limit.cpp:245-253` devolve `LimitResult` com
  `failure = NotSupported` (comentário: existência simultânea não decorre
  dos iterados). `factor_complete` delega a `factor` sem extensão
  algébrica: `src/algebra/factor.cpp:254-259` (doc do header
  `include/symmath/algebra/factor.hpp:55-66` registra o gap de radicais,
  ex. `x²−2`).
- **Desde a baseline:** intocado.
- **Regra (ver D-07):** `factor_complete` **nunca** é deprecado — face
  com capacidade pendente fica na superfície com recusa nomeada.
  `limit_multivariate` só seria removido se o dono aceitar exceção
  aditivo-only e declarar a forma simultânea fora de escopo.
- **Ação:** nenhuma até decisão do dono.

### D-13 — Digitalização de transcendentes compostos (capacidade, aditivo)
- **Estado (parcial, ⚑):** duas camadas distintas, não confunda:
  - `transcendental_digits(expr, digits)` — digita **só π/e isolados**;
    composição é recusa nomeada (header `numeric/transcendent.hpp`).
  - `numv_eval` — avaliador recursivo estrutural
    (`numeric/transcendent.hpp:72-157`) que **já compõe**: Add/Mul/Potência
    inteira e funções de 1 argumento via `fn_double`. Testes pinados:
    `tests/transcendent_test.cpp:314-321` (`sin(π)` → 0, `exp(π)` dentro da
    cota), `ei(1)`, `si(1)`, `beta(1,1)`. Resíduo: `FunctionOutsideRoute`
    para Fn 2-arg fora da rota (`src/numeric/transcendent.cpp:1265,1330`).
  - Docs desatualizados: `docs/design_falhas.md:93-94` e
    `docs/transcendentes_digitados.md` §4 ainda dizem `[ADIADO]` para
    `numv(cos(pi/4))`, `numv(2*pi*sqrt(5)/7)`, `pi*pi`.
- **Desde a baseline:** HEAD tocou `src/numeric/transcendent.cpp`
  (+315/−93) apenas para converter dispatch em `switch` por família
  (`numv_leaf`) — **não** é decisão de D-13.
- **Ação:** antes de declarar fechada, re-verificar os exemplos originais
  (`cos(pi/4)`, `2*pi*sqrt(5)/7`, `pi*pi`) contra `numv_eval` atual e
  atualizar os dois docs `[ADIADO]` se já passarem. Awaiting owner para
  fechar formalmente. D-03 precede D-13.

### D-14 — Bases de índice (1-based vs 0-based, contrato, quebra)
- **Estado (parcial):**
  - `Matrix::at`/`block` são **1-based, declarados**: `linalg/matrix.hpp:11`
    ("indice 1-based, coerente com Index"), `:55`, `:92-100`
    ("Lê a entrada na coordenada 1-based").
  - Sem declaração: `interpolate(solution, component, point)`
    (`numeric/ode.hpp:132-133`, `long long component`),
    `BvpCondition::component` (`numeric/ode_advanced.hpp:127-128`,
    `std::size_t component = 0` — índice em `unknowns`), e
    `OdeCrossing::event_index` (`numeric/ode_advanced.hpp:88`,
    `std::size_t = 0`, 0-based só por convenção).
- **Desde a baseline:** intocado.
- **⚠ Risco máximo de mexer:** `event_index` é `std::size_t` — trocar
  0→1-based **não gera erro de compilação** em lugar nenhum e o
  consumidor lê o evento errado em silêncio. Recomendação do auditor:
  **"não fazer" a troca**; declarar a base em cada header e fixar
  `event_index` como 0-based por contrato.
- **Ação:** declaração é aditiva e pode ser feita sem decisão de quebra;
  a uniformização 1-based exige inventário completo de produtores/consumidores
  e decisão separada. Awaiting owner.

### D-15 — `esp32/` permanece em `NodeType` (cópia embarcada divergente) ou migra?
- **Fonte:** `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I (resíduo NI-22).
- **Estado:** a cópia embarcada `esp32/repl_cardputer_slim/src/lib/inc/symmath/core/expression.hpp:29`
  ainda declara `enum class NodeType` (pré-migração), e
  `esp32/repl_cardputer_slim/src/glue/symmath_adapter.cpp` usa
  `NodeType::Symbol/Fn/Mul/Pow/...` em dezenas de sítios (grep confirmado).
  O `diff` dessa cópia vs `include/symmath/core/expression.hpp` diverge
  (main já usa `NodeIdentity`, `core/node/node_identity_fwd.hpp:14`).
- **Desde a baseline:** `esp32/` **não aparece** em
  `git log 395860d0..HEAD --stat` — zero toques.
- **Ação:** decidir se a cópia embarcada congela (documentar como
  congelada) ou migra para `NodeIdentity` (sincronizar via
  `esp32/sync_nolib_ui.sh`). Awaiting owner.

### D-16 — `docs/nodes_passo2.md` e `docs/nodes_audit.md` entram no versionamento?
- **Fonte:** `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I (resíduo NI-22).
- **Estado: FECHADA de fato.** `git ls-files` inclui ambos os arquivos;
  foram adicionados pelo commit `00ff144b` (o único desde a baseline:
  `docs/nodes_passo2.md` +1578 linhas, `docs/nodes_audit.md` +432).
  `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I:607 e `docs/PENDENCIAS.md`
  ainda dizem "untracked" — **docs defasados, não o repo**.
- **Ação:** nenhuma de código. Corrigir os dois docs (remover "untracked")
  na próxima atualização de `PENDENCIAS.md`. Se o dono não pretendia
  versionar, reverter com decisão explícita — não assumir.

### D-17 — `integrate_definite`: subdivisão por gate (ordem DEC-FUT-01 exige testes de ordem)
- **Fonte:** `docs/switch_audit.md` (calculus, "parcial (gates DEC-FUT-01)").
- **Estado:** os gates já foram extraídos como helpers nomeados —
  `src/calculus/integrate.cpp:4262-4310`: `integrate_definite_named_theorems`
  → `integrate_definite_symmetric_odd` → `integrate_definite_half_lines`
  → `integrate_definite_sym_bound` → `integrate_definite_ftc_parametric`
  → `pole_gate_publication` (gate de sonoridade antes da busca por
  primitiva, contrato DEC-FUT-01). Mas `docs/switch_audit.md:91-94`
  registra: "O restante é o pipeline de gates com contrato de ordem
  DEC-FUT-01 — subdivisão por gate exige testes de ordem; fica pendente
  por decisão." Não há teste de ordem por gate dedicado.
- **Desde a baseline:** HEAD tocou `integrate.cpp` só +10 linhas (não é
  subdivisão por gate); `integ_detail.cpp` +99 linhas (outros switches).
- **Ação:** testes de ordem **primeiro**, subdivisão por gate depois.
  Awaiting owner.

### D-18 — `integrate`/`differentiate` de `Piecewise`/`Apply` em solvers: implementar ou manter recusas pinadas?
- **Fonte:** `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` NI-19 (§I).
- **Estado (parcial — pré-requisito cumprido no HEAD):** o passo
  "pin de recusas primeiro" foi executado em `00ff144b`:
  `tests/node_identity_intrafamiliar_test.cpp:259-272` pinam
  `n_value(Apply/Piecewise)` com recusas nomeadas
  `ApplyNotSupported`/`PiecewiseNotSupported` (`src/numeric/value.cpp:84-86`),
  `differentiate(Piecewise)` → ausência honesta (nullopt) e
  `integrate(Piecewise)` → `Unevaluated`. A matriz de suporte
  (`docs/architecture/algorithm_support_matrix.md`) lista `Apply`/`Piecewise`
  como `NotApplicable` em `differentiate`/`integrate`.
- **Desde a baseline:** pins **sim** (no `00ff144b`); implementação **não**.
- **Ação:** decidir implementar (por ramos de `Piecewise`, beta de `Apply`)
  ou manter as recusas pinadas como contrato permanente. Awaiting owner.

### D-19 — Expansão futura de identidades reservadas (§18: Quantum, `Tensor`, `SpecialFunction`, `Interval`, …)
- **Fonte:** `docs/nodes_passo2.md` §18 (linhas 1409-1480, Fase 16).
- **Estado:** §18 é explícita: "Somente após a conclusão da auditoria,
  avaliar novos nós" (prioridade baixa). Os enums reservados já existem
  mas são **não construtíveis**: `QuantumNodeType` (Commutator,
  AntiCommutator, Adjoint, TensorProduct) `core/node/types/quantum_node.hpp:12-16`;
  `LinearAlgebra::Tensor` `core/node/types/linear_algebra_node.hpp:14`;
  `Numeric::SpecialFunction` `core/node/types/numeric_node.hpp:18`;
  `is_constructible_identity` exclui reservados
  (`src/core/node/node_identity.cpp:201-202`); §I de
  `NODEIDENTITY_INTFAMILIAR_AUDIT.md`: "Nenhum `NodeType`/`NodeIdentity`
  novo foi criado."
- **Desde a baseline:** nenhum nó novo.
- **Ação:** proibido antes da auditoria completa (critérios §20 do
  passo2: 17/23 `[x]`, 6 `[~]` — ver `docs/PENDENCIAS.md` T-03…T-08).
  Awaiting owner.

### D-20 — Perfil de suporte auto-gerado por `NodeIdentity` (§20, recomendação final do passo2)
- **Fonte:** `docs/nodes_passo2.md` §20 (linhas 1554-1577, "Minha
  recomendação adicional").
- **Estado:** hoje existe só a matriz **manual**
  `docs/architecture/algorithm_support_matrix.md` (tabela Nó ×
  Simplify/Expand/Differentiate/Integrate/Substitute/Evaluate/Serialize)
  e spot-checks (`docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §H;
  `docs/PENDENCIAS.md` Q-04: cenário `matriz_de_suporte_pontos_chave`
  cobre pontos, não a tabela inteira). Nenhum gerador existe em
  `src/`/`tools/` (grep por "support profile" / gerador: vazio).
- **Desde a baseline:** a matriz foi atualizada (+22 linhas no HEAD) mas
  continua manual.
- **Ação:** gerar perfil por identidade (construction/validation/equality/
  hashing/cloning/printing/serialization/substitution/differentiation/
  integration/numeric_eval) como relatório de CI. Awaiting owner.
  (Mesma pendência de `docs/PENDENCIAS.md` Q-08 — não duplicar.)

---

## 5. Itens que parecem decididos no código mas NÃO estão registrados como fechados

Verifique antes de tratar qualquer um como fechado; todos aguardam
confirmação do dono:

1. **D-02 (⚑)** — `docs/api_map.md:21` registra arbitragem do dono por
   construtores implícitos, mas `decisoes_pendentes_api.md` e
   `PENDENCIAS.md` mantêm D-02 aberto. Não alterar `explicit`.
2. **D-13 (⚑)** — `numv_eval` já digita compostos que os docs dizem
   `[ADIADO]`; `transcendental_digits()` continua π/e-only. Os docs estão
   desatualizados; não declarar fechada sem re-teste dos exemplos originais.
3. **D-16 (FECHADA de fato)** — docs versionados pelo commit `00ff144b`,
   mas §I/`PENDENCIAS.md` dizem "untracked". Corrigir os docs.
4. **D-18 (pré-requisito executado)** — pins de recusa foram feitos, mas a
   decisão "implementar ou manter recusas" continua aberta.
5. **D-03 (meio-feito)** — F6 (Node guarda `NumericValue`) está feito;
   aposentar `Numeric` visível, não. Não confundir as duas metades.
6. **D-08 (meio-feito)** — `power_expand(Assumptions)` consulta;
   `power_expand(bool)` e `limit`/`complex_expand` são no-ops documentados.

---

## 6. Próximos passos seguros (verificação, sem decisão)

1. Atualizar `docs/PENDENCIAS.md`: contagem 11/8/1 (não 20/0/0) e D-16
   como versionado.
2. Re-testar os exemplos de D-13 contra `numv_eval` atual
   (`cos(pi/4)`, `2*pi*sqrt(5)/7`, `pi*pi`) e corrigir
   `docs/design_falhas.md`/`docs/transcendentes_digitados.md` se passarem.
3. Declarar bases de índice em D-14 nos três headers sem declaração
   (`numeric/ode.hpp:132`, `numeric/ode_advanced.hpp:127,88`) — aditivo,
   sem mudar valores.
4. Adicionar `*_report`/`failure+reason` em D-06 por família
   (`factor_list`, `SquareFreeResult`) — aditivo, sem mudar retornos.
5. Levantar testes de ordem de gates de `integrate_definite` (pré-requisito
   de D-17) antes de qualquer subdivisão.
6. Preparar (não decidir) propostas escritas para D-01, D-02, D-04, D-09,
   D-12 com grep de consumidores/goldens, para o dono aprovar/rejeitar.

**Decisões que exigem o dono (não executar sem aprovação explícita):**
D-01 (defaults), D-02 (`explicit`), D-03 (remover `Numeric`), D-04
(signed exponent), D-05 (reordenar parâmetros), D-07 (deprecate/unificar),
D-08 (implementar `Assumptions` em `limit`/`complex_expand`), D-09
(build compartilhado), D-10 (`PRIVATE`), D-11 (migrar retornos),
D-12 (implementar/aposentar stubs), D-14 (mudar qualquer base),
D-15 (migrar `esp32/`), D-17 (subdividir por gate), D-18 (implementar
`Piecewise`/`Apply`), D-19 (novos nós), D-20 (perfil auto-gerado).

---

## 7. Fontes

- `docs/PENDENCIAS.md` — índice único de pendências (D-01…D-20, C, T, Q, R).
- `docs/decisoes_pendentes_api.md` — detalhe, opções e recomendações
  não-vinculantes de D-01…D-14 (verificado em `32b52bad`, 2026-12-25).
- `docs/nodes_passo2.md` §18 (expansão futura, D-19) e §20 (critérios de
  conclusão + perfil de suporte, D-20).
- `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I — status pós-correção
  NI-01…NI-24 (D-15, D-16, D-18).
- `docs/switch_audit.md` — D-17 (`integrate_definite`, DEC-FUT-01).
- `docs/api_map.md` — mapa de papéis de números/resultados (D-02, D-03, D-11).
- `esp32/` — cópia embarcada divergente (D-15).
- `docs/architecture/algorithm_support_matrix.md` — matriz manual (D-20).

---

## 8. Decisões preenchidas (deliberação do dono)

> Esta seção formaliza as decisões D-01…D-20.
> Ela substitui os marcadores "Awaiting owner" do §4.
> O status de implementação continua sendo rastreado separadamente em `docs/PENDENCIAS.md`.

### D-01 — Polaridade default de `FailureKind`
- **Decisão:** padronizar defaults de resultados computacionais para `FailureKind::NotSupported` quando o cálculo não foi executado.
- **Exceção permitida:** caminhos sem falha estrutural podem manter `FailureKind::None` somente com atribuição explícita e comentário de intenção.
- **Condição de rollout:** migrar com varredura de default-construction e atribuição explícita de `failure` em todos os retornos.

### D-02 — Construtores de `NumericValue`
- **Decisão:** manter construtores implícitos (`int`, `long long`, `Rational`, `double`) como contrato oficial.
- **Diretriz:** usar fábricas nomeadas (`integer`, `rational`, `machine`) quando a legibilidade exigir explicitar exato vs aproximado.

### D-03 — Superfície `Numeric` / `NumericValue`
- **Decisão:** congelar `Numeric` público no curto prazo (sem remoção agora).
- **Plano aprovado:** transição em duas fases: (1) reduzir uso interno novo de `Numeric`; (2) preparar trilha de depreciação aditiva antes de qualquer remoção.

### D-04 — Expoente em `gaussian_pow`
- **Decisão:** preservar assinatura atual e adicionar face nova para expoente assinado, sem sobrecarga ambígua.
- **Forma aprovada:** introduzir API com nome distinto (ex.: `gaussian_pow_signed`), sem alterar `Integer::pow(unsigned)`.

### D-05 — Ordem de parâmetros e sentinelas
- **Decisão:** não reordenar assinaturas existentes.
- **Regra daqui para frente:** novos overloads públicos seguem `..., Assumptions assumptions, Options options`.
- **Sentinelas:** convergir gradualmente para opcionais tipados em APIs novas; legado permanece estável.

### D-06 — Canal de recusa (`*_report` vs struct tipada)
- **Decisão:** fixar política única.
- **Política aprovada:**
  - retornos puros (`Expression`, coleções) recebem face irmã `*_report`;
  - retornos em struct carregam `failure` tipado e `reason` quando houver literal canônico.
- **Prioridade imediata:** cobrir `factor_list` e completar `SquareFreeResult` com `reason`.

### D-07 — Faces duplicadas / depreciação
- **Decisão:** deprecar somente duplicatas exatas e sem capacidade futura.
- **Aplicação:** `match_q` entra em trilha de depreciação; `factor_complete` não é candidato a deprecação.
- **Condição:** inventário de warnings em CI antes de habilitar `[[deprecated]]` em header público.

### D-08 — Uso efetivo de `Assumptions`
- **Decisão:** priorizar implementação semântica por família, com pin de comportamento antes de cada mudança.
- **Ordem aprovada:**
  1. alinhar `power_expand(bool)` ao caminho com hipóteses;
  2. avaliar `limit`;
  3. avaliar `complex_expand`.
- **Regra:** mudanças de resultado exigem testes/pins novos; golden não é editado para forçar verde.

### D-09 — Build compartilhado
- **Decisão:** declarar suporte oficial atual como estático/header-only.
- **Desdobramento:** `shared` só retorna ao roadmap após saneamento de `SYMMATH_API` em aliases/campos e cobertura dedicada de build.

### D-10 — `src/` no include path público
- **Decisão:** remover `src/` da interface pública da biblioteca.
- **Condição de execução:** preservar testes internos com includes privados por alvo de teste.
- **Higiene aprovada:** remover/sanar sombra de `src/core/identifier.hpp` vazio durante a migração.

### D-11 — Migração para `NumericalResult`
- **Decisão:** `NumericalResult` é contrato canônico de fronteira numérica.
- **Estratégia aprovada:** ponte aditiva primeiro, migração de retornos em segundo passo, com ciclo de compatibilidade e testes verdes nos dois canais.

### D-12 — `limit_multivariate` e `factor_complete`
- **Decisão:** manter ambas as faces públicas.
- **Política:**
  - `factor_complete` permanece como face de capacidade futura com recusa nomeada quando necessário;
  - `limit_multivariate` permanece suportado como API, podendo recusar honestamente até implementação simultânea robusta.

### D-13 — Digitalização de transcendentes compostos
- **Decisão:** reconhecer `numv_eval` como rota oficial para composição estrutural.
- **Escopo fechado:** `transcendental_digits` continua escopo folha (`pi/e`) por contrato atual.
- **Ação mandatória de documentação:** atualizar documentos que ainda marcam composição como `[ADIADO]` após revalidação dos casos de referência.

### D-14 — Base de índices
- **Decisão:** não uniformizar bases por quebra silenciosa potencial.
- **Contrato aprovado:**
  - manter `Matrix::at` 1-based como está;
  - formalizar explicitamente base de `interpolate(component)`, `BvpCondition::component` e `OdeCrossing::event_index` em header;
  - `event_index` fica 0-based por contrato.

### D-15 — Cópia `esp32/`
- **Decisão:** congelar a cópia embarcada em trilha própria no curto prazo.
- **Condição para migração futura:** migração para `NodeIdentity` só por esforço dedicado, sincronizado via fluxo `esp32/sync_nolib_ui.sh`.

### D-16 — Versionamento de `docs/nodes_passo2.md` e `docs/nodes_audit.md`
- **Decisão:** confirmar como **fechada**.
- **Ação de consistência:** remover menções de "untracked" nos documentos de pendência.

### D-17 — Subdivisão de `integrate_definite` por gate
- **Decisão:** autorizar subdivisão apenas após suíte de testes de ordem por gate (DEC-FUT-01).
- **Pré-requisito obrigatório:** introduzir testes de ordem antes de qualquer refatoração estrutural adicional.

### D-18 — `Piecewise` / `Apply` em integração e diferenciação
- **Decisão:** manter recusas pinadas como contrato no ciclo atual.
- **Revisão futura:** implementação só reabre com proposta técnica dedicada e matriz de risco de regressão.

### D-19 — Novas identidades reservadas
- **Decisão:** bloquear expansão de novos nós até fechamento da auditoria completa do passo 2.
- **Condição de desbloqueio:** cumprir critérios de §20 e pendências T-03…T-08.

### D-20 — Perfil de suporte auto-gerado por `NodeIdentity`
- **Decisão:** aprovar implementação de gerador automático como meta de engenharia.
- **Escopo mínimo:** relatório em CI cobrindo construction, validation, equality, hashing, cloning, printing, serialization, substitution, differentiation, integration e numeric_eval.

---

## 9. Decisões de pendências legadas (L-*) — distintas de D-01…D-20

> Esta seção registra decisões adotadas para itens de `docs/PENDENCIAS.md` que
> **não** são D-01…D-20. Em particular, `DEC-02` (abaixo) é o item legado de
> `docs/reference/pegadinhas_20_cas.md` sobre o átomo `i` — **não** é `D-02`
> (construtores de `NumericValue`, §8). A colisão de nomes é histórica; não
> fundir as duas entradas.

### DEC-02 — `i` opaco (A) só para `symbol("i")`; fold `I² = -1` tipado; desaninhamento com prova de sinal/ramo
- **Adoção:** 2026-12-27 (`docs/PENDENCIAS.md`, L-DEC02).
- **Fontes:** `docs/reference/pegadinhas_20_cas.md:30,38` (itens 19 e 4–6);
  `src/internal/poly_canon.cpp` (`fold_imaginary_exponent`, chamado em
  `canon_poly_mul`); `tests/core_format_test.cpp` (pins CPL-07/DEC-02).
- **Decisão (A, restrita):** manter `symbol("i")` como átomo opaco. Ele
  **nunca** colapsa com o `Constant` tipado `imaginary_unit()` (`constant("I")`),
  em igualdade estrutural nem em `equivalent()`; `i²` de `symbol("i")` e
  `(x+i)(x-i)` com `i` opaco continuam recusados/ausentes, não falsos.
- **Fold tipado preservado/estendido sem colapsar tipos:** `I² = -1` vale
  apenas para o átomo tipado `imaginary_unit()` no `poly_canon`
  (`fold_imaginary_exponent`); qualquer extensão do fold permanece restrita
  a esse átomo e não altera a distinção de tipos entre `symbol("i")` e
  `constant("I")`.
- **Desaninhamento (sqrt/cbrt) só com prova de sinal/ramo:** desaninhar
  `√(a ± b√d)` e `∛(a ± b√d)` somente quando uma prova exata de sinal/ramo
  existe — radicando literal racional com `a ≥ 0`, `d > 0`, discriminante
  quadrado perfeito racional (sqrt) e, para cbrt, radicando provadamente
  positivo (comparação exata `a²` vs `b²d`, ou `positive` declarado do
  radicando). A raiz principal satisfaz `√ ≥ 0`; a escolha do sinal segue a
  ordem dos termos deninhados (`√x - √y` com `x ≥ y` quando `b < 0`).
  Identidades formais genéricas são proibidas: sem a prova, a forma
  permanece fiel (ausência honesta).
- **Fora do escopo desta decisão (residual explícito):** raiz real de
  radicando negativo (ex.: `∛(2-√5)`, `(-8)^(1/3)`), que pertence à
  convenção de ramo real distinta de DEC-04 (ramo principal); soma de
  raízes cúbicas conjugadas (`∛(2+√5) + ∛(2-√5) == 1`) só fecha sob essa
  convenção real declarada — não sob o ramo principal por default.
  Gramática `taut(...)`/conectivos do REPL (L-VALIDATE, segunda onda) também
  não é alterada por esta decisão.
- **Registro primeiro:** esta entrada foi escrita **antes** da implementação
  da fatia contida (`denest_radical`), porque a regra muda a semântica de
  `equivalent()`/simplificação apenas dentro das provas acima.

### L-CORE-DEC — Teto de stack-budget derivado de `frame_bytes × depth ≤ HWM`; escaping B-10/D17 (nomes grammar-safe)
- **Adoção:** 2026-12-27 (`docs/PENDENCIAS.md`, L-CORE-DEC; auditoria
  `/tmp/pendencias_audit/audit_legacy_2b.md` §4). Decisão adotada a partir
  dos arquivos de arquitetura — **não** é decisão de dono `D-DEC` (§8).
  Atenção à colisão de nomes: o `D-17` de §8 é a subdivisão de
  `integrate_definite` por gate (DEC-FUT-01), **não** escaping; o "D17"
  de B-10 é a questão de escaping de identificadores.
- **Stack-budget — canal único, teto derivado:** `stack_budget_max_depth()`
  (`src/internal/stack_budget.hpp`) continua a **única fonte** do teto de
  profundidade defensiva; nenhum consumidor espelha o número. O teto é
  calculado como `floor(HWM_auditado / frame_bytes)` por modo de build
  (`frame_bytes` medido: 144 no perfil embarcado
  `SYMMATH_NO_EXCEPTIONS`+`SYMMATH_NO_IO`, 224 no host), de modo que
  `frame_bytes × depth ≤ HWM` vale por construção. Recalibrar o teto é
  mudar **apenas** a constante de HWM auditado — nunca um número mágico
  espalhado. Nesta fatia os valores de HWM auditados são os já medidos
  (512 níveis × frame de cada modo), portanto o teto numérico permanece
  512 nos dois modos; uma nova medição de HWM dinâmico xtensa ainda não
  aterrissou, e a bisseção que a completaria segue residual — a fórmula
  centralizada é o que esta fatia fecha, não um novo número.
- **Escaping (B-10/D17) — só nomes grammar-safe nus:** nome é grammar-safe
  quando é um token de nome da gramática do REPL (`ui/src/parser.c`):
  primeira letra `[A-Za-z_]`, restantes `[A-Za-z0-9_]` — ou, por exceção
  documentada, um identificador **gerado** no formato da casa
  (base grammar-safe + `#` + contador decimal, ex.: `C#1`, `x#0`; o `#`
  pertence ao gerador, D18). Em `format()` (`src/core/format.cpp`), a
  impressão de nomes de `Symbol`/`Constant` e de cabeças de funções de
  usuário passa a emitir nomes grammar-safe verbatim e **cita/escapa**
  qualquer outro texto: aspas duplas com `\\`/`\"`, `\n`, `\t`, `\r`
  e `\\xNN` (hex minúsculo) para qualquer outro byte fora de
  `0x20..0x7e`. É uma apresentação do dump (DEC-50: dump não é linguagem
  reparseável) — não promete que o REPL aceite a forma citada.
  `serialize()` não é tocado: seu formato já é prefixado/rotulado e faz
  round-trip por outro canal. Pins de emissão crua de nomes não-seguros
  ficam proibidos a partir desta decisão.
- **Registro primeiro:** esta entrada foi escrita **antes** da
  implementação da fatia contida (derivação centralizada + escaping em
  `format()`), porque a regra muda a forma de saída de `format()` para
  nomes não-seguros.

---

## 10. Nota operacional pós-decisão

1. Este arquivo passa a ser a referência de decisão para D-01…D-20.
2. `docs/PENDENCIAS.md` deve refletir, no próximo commit, a distinção entre:
   - decisão formalizada;
   - implementação concluída.
3. Toda execução deve continuar obedecendo `golden/pin nunca é editado para forçar teste verde`.
4. **Versão só sobe por orientação e ordem direta do dono** (28/dez/2026): nenhuma
   execução incrementa `CMakeLists`/`symmath_version()`/`README` por conta própria —
   bump de versão exige ordem explícita com o número-alvo. Rollback para a linha
   0.4.x (0.4.3) registrado em `622b7596`; bumps 0.5.0/0.6.0 foram prematuros.
