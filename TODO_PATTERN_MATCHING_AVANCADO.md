# TODO — Pattern matching avançado (executável, spec externa PM-2xx…)

Companion executável de `PLANO_PATTERN_MATCHING_AVANCADO.md` (análise/batches).
Estilo da casa: cada item com critério de aceitação verificável; fechado só com
evidência. IDs seguem a spec externa (PM-201…482) sem colisão com o PM-001…100
existente (S1–S6 em `expression_match_200_tests.cpp`).

## Batch M1 — Honestidade de status (P0, pré-requisito de tudo)

- [x] Contrato de resultado distingue MATCHED / NO_MATCH / LIMIT_EXCEEDED no
      matcher estrutural E no AC. Implementado aditivamente: `MatchOutcome`
      + campo `reason` em `MatchResult` (`.matched` histórico intocado);
      `match_ac` reporta estouro de orçamento como LimitExceeded com motivo;
      o estrutural é decisivo por construção (sem budget). Aceite:
      teste pinna que target dentro de `max_nodes` estourado reporta
      LimitExceeded, nunca NoMatch; suíte 200 + stress sem regressão.
      Evidência: MS-01…06 (`expression_match_status_tests.cpp`), suite
      1937/0, ctest 3/3, GCC -Werror + MSVC limpos (commit 7addd6f).
- [x] Callers migrados sem comportamento mudado além do status honesto:
      `find_matches_ac` mantém a assinatura legada (ambiguidade documentada
      BY DESIGN); novo `find_matches_ac_checked` devolve
      `AcSearchResult{hits, outcome, reason}` — código que não pode confundir
      limite com negativo definitivo usa o checked. Aceite: ctest completo verde.

## Batch M2 — Tabelas fixas S7+S8+S10 (P0)

- [x] Portar PM-201…216 (backtracking dependente) como testes em
      `tests/expression_match_pm_tests.cpp`; cada linha com veredito esperado da
      spec ou issue registrada quando a árvore discorda (expectativa NUNCA
      rebaixada para fazer passar — PLANO §3).
- [x] Portar PM-221…236 (multiplicidade/nonlinear AC) — fixture raw AST onde o
      parser/simplifier combinaria operandos repetidos (spec §2; o parser nunca
      combineia leaves, regra verificada na própria suíte).
- [x] Portar PM-261…276 (AC aninhado e bindings compartilhados).
- Aceite geral: todos os IDs pinna-verdes ou documentados como gap com escopo;
  reconstruction invariant (`ac_equivalent`+`instantiate_bindings`) aplicado a
  todo hit positivo, como já é contrato da casa.

**M2 concluído:** 48 linhas portadas; **43 pinna-verdes** com witness de
reconstrução verificado por linha. As 5 positivas restantes (PM-205/207/209/
211/272 — `f(<AC>,<sub>)` com capture atravessando posições irmãs) ficaram
DEFERRED com causa raiz lida no código + escopo do conserto em
`ISSUES.md` §2026-12-10 (backtracking confinado ao nó AC; falta trail entre
posições). Regra da casa honrada: expectativa da spec jamais rebaixada.

## Batch M3 — Matching condicional S11 (P0)

- [ ] Predicados tri-state sobre bindings no matcher: reuse do precedent
      `Tri` (rules/axiom_eval_detail.hpp) + condition language existente;
      predicados baratos estruturais primeiro (free_of/contains), caros depois.
- [ ] Semântica §2.1: MATCH se existe candidato plenamente válido; UNKNOWN se
      resta candidato indecidível; NO_MATCH só com refutação conclusiva de todos.
- [ ] Candidato rejeitado não aborta a busca (PM-295 é o teste crítico).
- Aceite: PM-281…298 pinna-verdes; UNKNOWN nunca masqueradeia veredito.

## Batch M4 — Oráculo diferencial S19 + contagens S9 (P0/P1)

- [ ] Matcher de referência exaustivo em tests/ (partições enumeradas por
      índice, ambiente imutável por ramo) — código INDEPENDENTE do produção.
- [ ] Validar o oráculo contra as fórmulas de S9 (k!·S(n,k); dois captures:
      ∏(m_i+1)−2) antes de julgar o produção (PM-241…255 como gate do oráculo).
- [ ] Diferencial PM-461…466: conjuntos canônicos idênticos produção×oráculo
      (≤7 operandos; sementes determinísticas).
- Aceite: divergência = falha de suíte com shrink preservando a propriedade.

## Batch M5 — Propriedades/metamórficos S18 (P0)

- [ ] Gerador interno com seed reproduzível (RNG próprio; zero dependências):
      padrões limitados + witnesses → instanciar → permutar/reagrupar AC.
- [ ] PM-441…456 como propriedades (reconstrução, rollback, imutabilidade,
      determinismo, isolamento de modo, cache de hipóteses).
- [ ] Tier default pequeno; volume maior sob `ALGEBRA_STRESS=1`.
- Aceite: seeds fixos no teste; falha imprime o caso encolhido.

## Batch M6 — Stress/enumeração S16 (P0/P1)

- [ ] PM-381…398 gerados (raw ASTs determinísticos); PM-389/390 contam soluções
      completas (4094 / 519156) sob tier dedicado; PM-391/397/398 pinna-m
      existência-vs-enumeração-incompleta com LIMIT_EXCEEDED honesto (depende
      do M1 — sem M1 este batch mente).
- [ ] PM-394…396: limites de profundidade/tamanho reportados como recurso,
      nunca crash nem NO_MATCH silencioso (stack-safe como todo passe aqui).
- Aceite: tiers default/stress/exhaustive explícitos no runner.

## Batch M7 — Clientes de integração S17 + diferenciais §13.1 (P1)

- [ ] PM-401…413: reconhecimento através do caminho REAL
      (src/integration_engine/engine_match.cpp / U_SUBSTITUTION.md), não um
      matcher paralelo — guardas free_of nos coeficientes affine/polynomial.
- [ ] §13.1: PM-421…428 via identidade `a == c*diff(u,x)` usando o módulo
      derivative existente; verificação por multiplicação (nunca divisão
      incondicional pela derivada); incerteza do solver → UNKNOWN.
- Aceite: cada caso fecha com witness OU recusa honesta com motivo.

## Future work (registrado, NÃO agendado — ver PLANO §5)

- [ ] Captura de operador `?F` (S13) — assinaturas via funclib/define_function.
- [ ] Binders α-equivalentes (S15) — camada nova de escopos; De Bruijn/ids.
- [ ] Modo ACU (S12) — completion de identidade como flag explícita.
- [ ] Teoria não-conmutativa (PM-352/353) — hoje tudo comuta.
- [ ] Métricas por-chamada (§12.1) — diagnóstico sobre PROFILING.md.

## Rejeições permanentes (motivo no PLANO §6)

e-graphs/equality saturation/Knuth–Bendix, higher-order irrestrito, relógio de
parede como veredito. Não reabrir sem mudança de alvo.