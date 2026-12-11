# Plano — Pattern matching avançado: análise da especificação externa (PM-2xx…)

> **Estado 2026-12-11 (ler antes de usar este documento como guia):** a árvore mudou desde
> que ele foi escrito — módulos moram em `src/core/<módulo>/` e a fronteira (parser, APIs que
> aceitam texto, report) em `src/frontend/<módulo>/`; o build produz `algebra_core` +
> `algebra_frontend`. O módulo de integração legado (`src/integration/`, opção
> `ALGEBRA_WITH_INTEGRATION`) foi DELETADO: só existe o Engine v2
> (`algebra::engine::integrate`). Referências antigas a esses caminhos/opção são históricas.
> Visão corrente: `README.md`, `ARCHITECTURE.md`, `TODO_PRIORITARIO.md`,
> `CORE_TEXT_INVENTORY.md`, `SIZE_PROFILER_BLOATY.md`.

Análise crítica da especificação externa "Advanced Pattern Matching Engine"
(suítes S7–S20, IDs PM-201…PM-482) contra o estado REAL da árvore. Companion
executável: `TODO_PATTERN_MATCHING_AVANCADO.md`. Princípios da casa governam:
biblioteca estática sem dependências, `-fno-exceptions -fno-rtti`, alvo ESP32,
recusa honesta em vez de fabricar, e "um limite excedido nunca é um NO_MATCH
matematicamente estabelecido".

## 1. O que a spec acerta para esta árvore

- **Backtracking finito já existe**: `matching_ac.cpp` implementa busca finita
  por partição dos operandos-alvo com snapshot/rollback de bindings (linhas
  ~170–231) — exatamente o mecanismo que S7 (PM-201…216) exige.
- **AC completo em qualquer profundidade** (`match_ac`/`find_matches_ac`):
  S8/S10 operam sobre o mesmo contrato de sacos não-vazios e cobertura total.
- **Reconstrução como witness**: `ac_equivalent` + `instantiate_bindings` já são
  o invariant de reconstrução da spec §2.2, exercitado pela suíte A1–A2.
- **Condições fora do matcher existem**: o motor de reescrita tem
  `RewriteCondition` sobre bindings; a condition language tem `parse_condition`
  + `evaluate_condition` (tri-state pronto no precedent axiom_eval `Tri`).
- **Numeração limpa**: PM-001…100 (S1–S6) já estão em uso; a spec continua em
  PM-2xx sem colisão — migração direta para `expression_match_*_tests.cpp`.

## 2. Lacunas reais registradas (antes de codar expectativas)

1. **Status de resultado (§2.1) — lacuna de honestidade JÁ VIVENCA hoje**:
   `MatchResult{matched, bindings}` não distingue NO_MATCH de orçamento
   excedido. `find_matches_ac` documenta literalmente: "Empty result: no
   position matched (or the expansion budget was exceeded)" — ambiguidade que
   a spec proíbe ("A limit … must never be reported as a mathematically
   established NO_MATCH"). Batch M1 fecha isso ANTES de portar qualquer tabela.
2. **Sem enumeração completa com flag de completude (S9/§2.2)**: hoje há hits
   individuais, não `match_all` com `complete`. Contagens exatas (PM-241…255,
   fórmulas k!·S(n,k)) viram verificação do oráculo (M4/M6).
3. **Predicados condicionais dentro do matcher (S11)**: inexistente — o gate
   vive no rewrite engine, não no matcher. Batch M3.
4. **ACU/completion de identidade (S12)**: FORA do contrato atual por decisão
   registrada ("no invented empty captures"). A spec permite status UNSUPPORTED
   — mapeamos assim, nunca implementar silenciosamente. Modo futuro opcional.
5. **Captura de operador `?F` (S13) e binders α-equivalência (S15)**: P2. Não
   existem nós Lambda/Sum/Integral-como-binder nesta árvore (integration trata
   variáveis formalmente noutra camada); `formal/` é conversões, não escopos.
   Exige interface nova — registrado como futuro, sem agenda.
6. **Teorias de matching (S14)**: mapeamento direto, sem motor novo —
   structural=`match()`, AC=`match_ac()`, algébrica=`canonicalize`+tiers de
   `equals()`, condicional=guardas. Modo NÃO-conmutativo não existe aqui
   (tudo comuta) — registrado como fora de escopo, não como FAIL.
7. **Métricas (§12.1)**: infra parcial existe (`tools/profile_*`, PROFILING.md);
   registro por-chamada (elapsed_us, states_visited, rollbacks…) é opcional —
   camada de diagnóstico, nunca condição de correção. Registrado, não agendado.

## 3. Correções matemáticas/contratuais à spec

1. **TIMEOUT/MEMORY_LIMIT (§2.1)**: relógio de parede quebra determinismo e é
   ruído no alvo embarcado. Casa: orçamento é firings/nós/partições/passadas —
   `SEARCH_LIMIT_EXCEEDED` cobre os três; TIMEOUT colapsa em contagem de
   iterações; MEMORY_LIMIT colapsa em node-cap (já existe: `max_nodes`).
   Registrado como mapeamento, não como omissão.
2. **PM-235 (`f(x+y)+f(y+x) ~ ?a+?a` → M)**: depende de AC sobre Add com
   operandos Apply — o saco atual trata isso (operandos são árvores livres);
   portar como teste antes de presumir suporte.
3. **PM-289/296 (UNKNOWN sem hipóteses)**: coerente com a filosofia da casa —
   Unknown nunca vira veredito. O tri-state de `axiom_eval_detail.hpp` (Tri) é
   o precedente interno a reusar, não reimplementar.
4. **S19 (oráculo independente)**: o oráculo NÃO pode compartilhar código com
   `matching_ac.cpp` (a spec diz bem); valida-se contra as fórmulas de S9 antes
   de julgar o produção. Test-infrastructure, zero dependência de runtime.
5. **e-graphs/equality saturation/higher-order**: permanecem REJEITADOS
   (precedente PLANO_FUNCOES_IMPLICITAS §5 — ROM/dependências). A própria spec
   os classifica P2/futuro; não reabrir.

## 4. Batches propostos (critérios de aceitação no TODO companion)

- **M1 — Honestidade de status (P0, pré-requisito)**: distinguir
  Matched / NoMatch / LimitExceeded no contrato do matcher; eliminar a
  ambiguidade documentada de `find_matches_ac`. Aceite: teste pinna que
  orçamento estourado ≠ NO_MATCH; nenhuma regressão da suíte 200.
- **M2 — Tabelas fixas S7+S8+S10 (P0)**: portar PM-201…236 e PM-261…276 como
  testes; cada falha vira issue com escopo, nunca expectativa rebaixada.
- **M3 — Matching condicional S11 (P0)**: predicados tri-state sobre bindings
  (reuse Tri + condition language); MATCH/UNKNOWN/NO_MATCH conforme §2.1.
  Aceite: PM-295 pinna que UNKNOWN no primeiro candidato não esconde match posterior.
- **M4 — Oráculo diferencial S19 + contagens S9 (P0/P1)**: matcher de referência
  exaustivo em tests/ (≤7 operandos), validado pelas fórmulas k!·S(n,k);
  conjuntos canônicos idênticos entre produção e oráculo.
- **M5 — Propriedades/metamórficos S18 (P0)**: gerador com seed reproduzível
  (RNG interno, sem dependência); PM-441…456 como propriedades com shrink simples.
- **M6 — Stress/enumeração S16 (P0/P1)**: sob `ALGEBRA_STRESS=1`; contagens
  completas onde baratas, witnesses onde não (PM-391: existência, nunca 10⁹ soluções).
- **M7 — Clientes de integração S17 + predicados diferenciais §13.1 (P1)**:
  reconhecimento PM-401…413 através do caminho real (engine_match/U_SUB);
  `diff(u,x)` já existe no módulo derivative — verificação por identidade, não divisão.

## 5. Futuro registrado (NÃO agendado)

- [ ] Captura de operador `?F` com assinatura/arity (S13) — funclib é dono das
      assinaturas built-in; funções de usuário também (define_function).
- [ ] Binders α-equivalentes (S15) — exige camada AST de escopos; De Bruijn ou
      ids de símbolo cientes de escopo; substituição capture-avoiding.
- [ ] Modo ACU (S12) — completion explícito de identidade como flag de opção.
- [ ] Teoria não-conmutativa (PM-352/353) — hoje tudo comuta; nada a provar.
- [ ] Métricas por-chamada (§12.1) — camada de diagnóstico sobre PROFILING.md.

## 6. Rejeições permanentes (motivo registrado)

- e-graphs / equality saturation / Knuth–Bendix (ROM + dependência externa).
- Higher-order matching irrestrito (a própria spec o exclui; first-order basta).
- Relógio de parede como veredito de primeira classe (determinismo > latência
  no alvo embarcado; budgets de contagem cobrem o contrato).

## Status

- [x] M1 — status honesty (MS-01…06, commit 7addd6f)
- [x] M2 — tabelas fixas S7/S8/S10 (43/48 verdes; 5 gaps documentados
      em ISSUES.md §2026-12-10 com escopo do conserto — follow-up M2-fix)
- [x] M3 — matching condicional S11 (match_ac_guarded + GuardVerdict tri-state;
      PM-281…298 pinna-verdes; bug da cadeia binária do M2-fix corrigido no caminho)
- [ ] M4 — oráculo S19 + S9
- [ ] M5 — propriedades S18
- [ ] M6 — stress S16
- [ ] M7 — clientes integração S17