# Registro unificado de pendências

**Função:** índice único de tudo o que está pendente no repo — decisões do dono,
gaps de capacidade, testes e qualidade. As fontes originais (`docs/gaps.md`,
`FUTURE.md`, `docs/nodes_passo2.md`, `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md`,
`CONSOLIDATION_ROADMAP.md`, `TODO_CONSOLIDATION.md`, `docs/switch_audit.md`,
`docs/REPL_MUTATION_TESTING.md`, `docs/decisoes_pendentes_api.md`, …) guardam o
detalhe; **este doc guarda o estado**. Ao despachar trabalho, pegue daqui e
atualize a linha no mesmo commit.

**Baseline:** HEAD `fa9de3c6` (26/12 19:17, branch `v2`, 2 commits à frente de
`origin/v2`). Última conferência: 2026-12-26 — re-auditoria item a item de
`00ff144b..fa9de3c6` (23 commits, 3 agentes: capacidade / testes-qualidade /
decisões-REPL-KF). Contagens abaixo são as re-auditadas; as fontes originais
podem estar desatualizadas (ex.: `FUTURE.md §23` ainda diz que
`solve_linear_recurrence` recusa Fibonacci — fecha em `Q(√D)` desde `ff120989`;
`docs/gaps.md` B5 ainda diz que casais complexos são invisíveis “sem motivo
declarado” — `src/numeric/roots.cpp:848` já publica `non_gaussian_root_pair`).

**Worktree NÃO limpo nesta conferência:** fix `D-SIMPLIFY` em `ui/adapter/`
(`adapter_ops.cpp`/`adapter_expr_ops.cpp` + pin em `ui/tests/test_universal_expr.cpp`,
**não commitado**) — `simplify`/`full_simplify` agora calculam `D(...)` nos
filhos (antes publicavam o dump formal `derivative(...)`, que não guarda a
variável independente); `expand(D(...))` segue formal (corpus 159). Idem 3
artefatos sem rastrear: `coverage-asan/` e `tools/mutation/repl_results_*.json`
(re-runs de mutação não commitados — ver R-02).

**Regras:** `[ ]` = pendente · `[~]` = parcial · `[x]`/`NO-ACTION` = fechado com
evidência (não re-despachar sem re-verificação individual). Decisões marcadas
`D-DEC` **não** podem ser tomadas por executor — só pelo dono.

## Resumo

| Classe | IDs | Aberto | Parcial |
|---|---|---|---|
| Decisões do dono | D-01…D-20 | 0 | 0 |
| Capacidade (gaps) | C-G01…G06, C-F01…F22 | 16 | 12 |
| Testes/cobertura | T-01…T-10 | 1 | 8 |
| Qualidade/CI/docs | Q-01…Q-11 | 8 | 2 |
| REPL / mutação | R-01…R-02 | 1 | 1 |
| Falhas conhecidas | KF-1, F-02, KF-2 (6 limitações) | 3 | 0 |
| **Total** | | **29** | **23** |  *(+ 20 decisões formalizadas em D-01…D-20; + Q-07 fechado NO-ACTION)* |

## D — Decisões do dono (`D-DEC`)

Fonte normativa atual: `Decisoes.md` §8 (`Decisões preenchidas (deliberação do dono)`).
`docs/decisoes_pendentes_api.md` permanece como histórico técnico de opções/evidências.

**Regra desta seção:** `[x]` indica **decisão formalizada**. Isso não implica
implementação concluída; execução técnica continua rastreada em C/T/Q/R.
Em `00ff144b..HEAD` só duas decisões ganharam commit de implementação:
D-06 (`e8d45e75`: `factor_list_report`/`SquareFreeResult::reason`) e D-08.1
(`06b40444`: `power_expand(bool)` alinhado às hipóteses) — o restante de
D-08 (overloads de `limit`, `complex_expand` ignorando `Assumptions`) segue
não implementado.

| ID | Decisão | Fonte | Dependência |
|---|---|---|---|
| [x] D-01 | Polaridade default de `FailureKind` (contrato, quebra) | Decisoes.md §8 | nenhuma |
| [x] D-02 | Construtores implícitos de `NumericValue` (contrato, quebra) | Decisoes.md §8 | D-03 antes |
| [x] D-03 | Superfície de folhas `Numeric` / união de `Node` (representação, quebra) | Decisoes.md §8 | antes de D-02, D-13 |
| [x] D-04 | Tipos de expoente de `pow` (assinatura, quebra) | Decisoes.md §8 | — |
| [x] D-05 | Ordem de parâmetros / sentinelas “off” (assinatura, parcial) | Decisoes.md §8 | — |
| [x] D-06 | Canal de recusa: `*_report` vs campo tipado (contrato, aditivo) | Decisoes.md §8 | antes de D-11 |
| [x] D-07 | Faces duplicadas: alias / deprecate / implementar (política, quebra se remover) | Decisoes.md §8 | D-08 antes |
| [x] D-08 | `Assumptions` efetivamente consultadas (comportamento, quebra resultados) | Decisoes.md §8 | antes de D-07 |
| [x] D-09 | Build compartilhado `SYMMATH_BUILD_SHARED` (não quebra) | Decisoes.md §8 | antes de D-10 |
| [x] D-10 | `src/` no include path público (build, quebra consumidores internos) | Decisoes.md §8 | D-09 antes |
| [x] D-11 | Faces numéricas → `NumericalResult` (contrato, quebra) | Decisoes.md §8 | D-06 antes |
| [x] D-12 | `limit_multivariate` / `factor_complete`: implementar ou aposentar (capacidade, quebra se aposentar) | Decisoes.md §8 | — |
| [x] D-13 | Digitalização de transcendentais compostos (capacidade, aditivo) | Decisoes.md §8 | D-03 antes |
| [x] D-14 | Bases de índice (1-based vs 0-based, contrato, quebra) | Decisoes.md §8 | — |
| [x] D-15 | `esp32/` permanece em `NodeType` (cópia embarcada divergente) ou migra? | Decisoes.md §8 | — |
| [x] D-16 | `docs/nodes_passo2.md` e `docs/nodes_audit.md` entram no versionamento? | NODEIDENTITY §I | — |
| [x] D-17 | `integrate_definite`: subdivisão por gate (ordem DEC-FUT-01 exige testes de ordem) | Decisoes.md §8 | testes de ordem primeiro |
| [x] D-18 | `integrate`/`differentiate` de `Piecewise`/`Apply` em solvers: implementar ou manter recusas pinadas? | Decisoes.md §8 | pinar recusas primeiro |
| [x] D-19 | Expansão futura de identidades reservadas (§18 do passo2: Quantum, `Tensor`, `SpecialFunction`, `Interval`, …) — só após auditoria completa | Decisoes.md §8 | proibido antes da auditoria |
| [x] D-20 | Perfil de suporte auto-gerado por `NodeIdentity` (§20, recomendação final do passo2) | Decisoes.md §8 | — |

## C — Gaps de capacidade

Fonte: `docs/gaps.md` (B = ausência honesta) e `FUTURE.md` (não-equivalências
com SymPy; `Futuro:` = ainda desejado). Não são bugs: são capacidades ausentes
com recusa honesta hoje.

### docs/gaps.md

| ID | Item | Natureza |
|---|---|---|
| [ ] C-G01 | Otimização com restrições (`n_minimize`/`find_minimize`): filtro de viabilidade (desigualdades) / KKT (igualdades) + critério de otimalidade | B1 |
| [ ] C-G02 | Integrais não-elementares: `∫sin(exp(x))dx`, `∫erf(x²)dx` | B2 |
| [~] C-G03 | Equações transcendentais: `exp(sin(x))==exp(sin(1))`, `sin(x²)==0`, `log(A)==affine` sobre `Real` (ramo `W₋₁`), `log(A)==c` simbólico (DEC-28) | B3 |
| [ ] C-G04 | Euler–Maclaurin explícito para somas infinitas (`n_sum`) | B5 |
| [ ] C-G05 | Composição de transcendentais `[ADIADO R6]` | B5 |
| [~] C-G06 | Casais complexos invisíveis à grade real em `find_roots` | B5 |

### FUTURE.md

| ID | Item | § |
|---|---|---|
| [ ] C-F01 | Limites two-sided de polo ímpar → `complex_infinity()` | §1 |
| [~] C-F02 | `simplify` com hipóteses `nonzero` geradas para cancelamento racional | §3 |
| [ ] C-F03 | Ramo log de quadrática com `disc < 0` (`disc4`) | §4 |
| [ ] C-F04 | Cauda de `gamma` (Stirling) em limites + `AccumBounds` como `LimitResult` | §5 |
| [ ] C-F05 | Inferência `real ⇒ complex` etc. em `Assumptions` (+ API pareada `solve_linear`) | §8 |
| [ ] C-F06 | Decidir se integrais multivariadas precisam de tipo `Poly` de retorno | §9 |
| [ ] C-F07 | `expand_power_base` (expoentes simbólicos, recíprocas de inteiro negativo) | §12 |
| [ ] C-F08 | Distribuição de `Pow(base, q)` fracionário sobre `Add` | §13 |
| [~] C-F09 | `expand_log` sob hipóteses de positividade | §14 |
| [~] C-F10 | Ângulos notáveis estendidos + simetria/composição + múltiplos ângulos (`function_expand`/`trig_reduce`) | §16 |
| [~] C-F11 | `substitute`: todas as ocorrências não-sobrepostas | §17 |
| [ ] C-F12 | Sobrecarga de `substitute` por `FnKind` | §18 |
| [~] C-F13 | Produtos racionais via cofactores de `gamma` + `step` em `SumRange` | §19 |
| [~] C-F14 | `ceiling`; `exp`/`log` em `Q(i)·π`; regras inversas exp/log sob hipóteses (resto de §20) | §20 |
| [~] C-F15 | Equação funcional orientada de zeta, `zeta_deriv(k≥3)`, `polygamma` ordem ≥ 1, catálogo de polinômios especiais/Bessel (resto de §21/§29) | §21, §29 |
| [~] C-F16 | `powdenest` sob hipóteses de positividade | §22 |
| [~] C-F17 | Recorrências com raízes em `Q(√d)`; solver diofantino paramétrico — `ff120989`: quadráticas com discriminante irracional fecham em `Q(√D)`; restam ordem ≠ 2 e solver diofantino | §23 |
| [ ] C-F18 | `laplace_transform` (Fourier é só menção no título) | §24 |
| [ ] C-F19 | `singularities`, diferenças finitas, `Delta`/Gosper/Guess (Euler–Maclaurin = C-G04) | §25 |
| [ ] C-F20 | Catálogo: Bessel, resíduos, CSE, FU, `gammasimp`, `hyperexpand`, `sqrtdenest`, … (prioridade: Bessel/resíduos) | §28 |
| [~] C-F21 | Investigar por que `rational_canonical_transform` não propõe junção de frações em `simplify` | §2 |
| [ ] C-F22 | `expand` de `modulus` (capacidade; profundidade única é decisão de arquitetura) | §11 |

> Não são gaps (decisões registradas — não reabrir sem decisão): `docs/gaps.md`
> classe D (faces com ponteiros de saída, `esp32` congelado, Clang 14, acumuladores
> de recursão); FUTURE §6 (decimais exatos-only), §7 (nós `Integral` não avaliados),
> §10 (diferenças de contrato), §17 (símbolos não-comutativos), §26/§27 (sem API /
> internals apenas).

## T — Testes / cobertura

| ID | Item | Fonte |
|---|---|---|
| [~] T-01 | Pins de recusa `unsupported_constraints` (B1/C-G01) e de ótimo irrestrito em `linear_programming.cpp`; fronteiras degeneradas | TEST_IMPROVEMENT P1 |
| [~] T-02 | Corpus: verificar caso a caso as faces novas sem corpus (`groebner`, `roots_system`, `ndsolve`, `ode_series`, `logistic`, `transform`) | TEST_IMPROVEMENT P4 |
| [~] T-03 | `docs/nodes_passo2.md` §20: copy/move com teste dedicado por tipo de payload e estado pós-move | passo2 §20 |
| [~] T-04 | `docs/nodes_passo2.md` §20: suíte de workflows científicos mapeada por área (§15) — `5e0fdad3` adicionou `physics_workflow` (6 estágios, 18 checks verdes); ainda sem suíte por área (§15.1–15.6) | passo2 §20 |
| [~] T-05 | `docs/nodes_passo2.md` §20: auditoria automatizada de suporte (§17.5) — hoje só spot-test de 5 pontos | passo2 §17.5 |
| [ ] T-06 | Fuzzing dedicado de `deserialize`/accessors/clonagem/hash (hoje só property tests determinísticos + corpus `fuzzint` histórico) | passo2 §14.4 |
| [x] T-07 | `docs/nodes_passo2.md` §20: re-rodar `ctest` completo após commit — feito 27/dez em `build-asan-cov` (45/48, só os 3 pré-existentes: shc024 + KF-1 11/12) | passo2 §20 |
| [~] T-08 | `docs/nodes_passo2.md` §20: documentação consolidada de hipóteses matemáticas por regra de simplificação | passo2 §20 |
| [~] T-09 | Cobertura de `adapter_main.c` (modos de saída/CLI) | TEST_IMPROVEMENT P4 |
| [~] T-10 | `core_property_audit_test.cpp` ainda cobre 20 casos do gerador, mas sem `Limit`/`RootOf`/`LogicalOp::Or`/`Matrix`/`Piecewise`/`Inactive`/`Apply`/`Derivative` **em testes de propriedade dedicados além do gerador** | passo2 (ver nota) |

> Nota T-10: a segunda rodada expandiu o gerador para 20 casos incluindo os 8
> tipos; o que resta é cobertura de propriedades dedicada por tipo (não só
> invariante/round-trip genérico).

## Q — Qualidade / CI / documentação

| ID | Item | Fonte |
|---|---|---|
| [~] Q-01 | Gate persistente de sanitizers (ASan+UBSan) — preset `host-sanitize` + `tools/sanitize_check.sh` (ctest completo com halt_on_error, verde exceto os 3 pré-existentes); falta só gate de CI (Q-09) | passo2 §20/§17 |
| [ ] Q-02 | `-Wswitch` / `-Werror=switch` (hoje só `-Wswitch-enum`) | passo2 §17 |
| [ ] Q-03 | `docs/architecture/node_families.md` (arquivo previsto na §16 do passo2, inexistente) | passo2 §16 |
| [ ] Q-04 | Teste automatizado que verifique `algorithm_support_matrix.md` (hoje spot-check manual; cenário `matriz_de_suporte_pontos_chave` cobre pontos, não a tabela inteira) | NODEIDENTITY §H |
| [ ] Q-05 | `function_census/undocumented.md` (906 linhas, gerado): documentar funções sem `///` (regenerar com `tools/function_census.py`, nunca editar à mão) | function_census |
| [ ] Q-06 | `function_census/duplicates.md` (142 linhas, gerado): revisar grupos candidatos a duplicação (é sintático, não prova) | function_census |
| [x] Q-07 (NO-ACTION) | `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I: NI-23 `n_value` ignora `digits` — correto por construção (erro zero), apenas documentado (`src/numeric/value.cpp:77-94`; `include/symmath/numeric/value.hpp:147-151`) | NODEIDENTITY |
| [ ] Q-08 | Perfil de suporte auto-gerado por `NodeIdentity` | passo2 §20 (= D-20 — mesma pendência, não duplicar) |
| [~] Q-09 | CI de identidade (§17.4): hoje teste, não gate de CI | passo2 §17.4 |
| [ ] Q-10 | Converter as 71 cadeias restantes de despacho por `is_kind`/`is_any_of` dos novos enums para `switch` família/subtipo (arquivos de pipeline: `integrate.cpp`, `sum_product.cpp`, `ode_classify`/`ode_exact`/`ode_special`, `solve*`, `series_extensions`) — re-medido: 103 linhas `is_kind`/`is_any_of` em `src/`+`include/`; subconjunto pipeline idêntico ao baseline | ENUM_SWITCH_INVENTORY |
| [ ] Q-11 | Renomear os ~150 helpers restantes de um único enumerador cujos nomes não contêm o enumerador (10 renames já feitos) | ENUM_SWITCH_INVENTORY |

## R — REPL / mutação

Fonte: `docs/REPL_MUTATION_TESTING.md` (baseline lib 45/45, UI 404/404;
scores: `adapter_expr_ops` 86,7%, `adapter_ops` 60,0%, `parser.c` 67,4%,
`session.c` 69,8%). Registro commitado inalterado desde `00ff144b`; há dois
re-runs **não commitados** (untracked): `repl_results_catalog.json` 86,7%
(13K/2S, n=15 — sobram R12/R14, já classificados) e
`repl_results_adapter_ops.json` 60,0% (45K/30S, n=75 — não comparável ao
commitado n=45). Até commitarem, valem os números commitados acima.

| ID | Item |
|---|---|
| [ ] R-01 | Probes de capacidade exata para mutantes de fronteira de `parser.c`/`session.c`/`adapter_ops` (linhas de 512/513 chars, profundidade limite de `SYM_UI_MAX_DEPTH`/`SYM_UI_MAX_LINE`, guardas de spec-parse) — fora do escopo da campanha |
| [~] R-02 | Sobreviventes de `adapter_ops.cpp` (18) e `parser.c`/`session.c` (14/13): triagem equivalente/inatingível vs lacuna de oráculo, caso a caso |

## F — Falhas conhecidas (fonte: `docs/known_failures.md`)

| ID | Item | Estado |
|---|---|---|
| [ ] KF-1 | `math_algebra` / `math_algebra_rational_reduce`: 4 checks em `algebra_rr_tamanho_corte_256` (`tests/algebra_rational_reduce_test.cpp:122`) — pins de tamanho cru 487/477/477/527 B desatualizados. Confirmado em `fa9de3c6`. Fix pendente: re-medir e re-pinar (ou remover o pin de tamanho cru) | `docs/known_failures.md` |
| [ ] F-02 | `ctest --test-dir ui/build-adapter`: **11/429 falham no HEAD limpo** (`test_session`, `smoke_adapter`, `test_regressions_c45`, `test_universal_expr`, corpus 11/84/311/357/414/439/443). **Triagem 27/12 (sem re-ancoragem):** (a) *capacidade legítima, golden obsoleto* — 11/84, `smoke_adapter`, `test_regressions_c45`, `test_universal_expr` (`intg(exp(x²))` fecha via `erfi`; d/dx[√π/2·erfi]=e^{x²} ✓), `test_session` (banner `86 funcs` defasado; catálogo=123); (b) *forma equivalente verificada* — 311 (Hessiana avaliada nos 2 pontos = SymPy, mesmo `reported_unverified`); (c) *recusa preservada, motivo refinado* — 357 (`critical_points_not_complete`→`critical_root_not_verified`); (d) *decisão pendente* — 443 (Cardano residual 2,2e-16, raiz de x³−x−1 ✓; golden esperava `rootof`); 441 linha 59 (fold `1/2·2→1` em `normalize_basic` — NÃO absorver automaticamente); (e) *regressão de disciplina* — 414/439: `eval(0·x⁻¹)`→0 e `eval(0/0)`→0 via fold `literal→0` em `arith_fold.cpp:589` (pré-perf, 2f104d17) viola DEC-09 (0·(1/x) e 0/0 indeterminados devem permanecer) — fix ou decisão explícita, nunca re-ancorar cego | triado 27/12 |
| [ ] KF-2 | Limitações/recusas honestas (6 itens: `∫arctan/√(a+bx²)³` a>b, arcsinh/arccosh com `xⁿ`, `∫exp(x³)`, `numv(erfi)` \|x\|>3, `∫arcsin·cosh`, `intg(1/cosh)`). Nenhum fechado em `00ff144b..HEAD`; `5e0fdad3` fechou só o hang de `arcsin·cosh` (a recusa permanece) | `docs/known_failures.md` |

## Fechados (não re-despachar sem re-verificação)

- **D-01…D-20:** decisões formalizadas em `Decisoes.md` §8.
- **D-16 (implementação de facto):** `docs/nodes_passo2.md` e `docs/nodes_audit.md` versionados em `00ff144b` (`git ls-files`).
- **Q-07 (NO-ACTION):** NI-23 documentado; sem ação de código.
- **D-SIMPLIFY (worktree, não commitado):** `simplify`/`full_simplify` calculam `D(...)` nos filhos (portas CMD em `adapter_ops.cpp` + `eval_expression_op`); `expand(D(...))` segue formal (corpus 159). Pin novo: `pin_simplify_computed_derivative` em `ui/tests/test_universal_expr.cpp`. Normalização básica de `D`/`diff` (`normalize_basic`, só merge de racionais não-unitários em `Mul`/`Add` e potência racional — sem identidades/trig nem `Div`→`Pow(-1)`); `D(intg(f,x),x)` por FTC-1. **Decisão pendente do dono:** golden `441_calc_especiais` linha 59 pinou a forma crua `1/2*(2x)^(-1/2)*2` (o fold `1/2·2→1` a altera) — ou atualizar o golden ou restringir o fold a `D`.
- **Nodes-passo2 (§20):** 17 de 23 critérios marcados `[x]` no doc
  (identidade, descritores, payload, switches, suporte, igualdade/ordem,
  serialização, binders, testes por nó). Restam os 6 `[~]` acima (T-03…T-08).
- **Intrafamiliar NI-01…NI-24:** todos ✅ no §I da auditoria (binders
  unificados, UBs, `Hold`/`Limit`/`RootOf`, `node_category`, `diff_core`,
  `linear_form`, `groebner`, `integrate_definite`, `Sum`/`Or`, docs).
  Suíte `node_identity_intrafamiliar_test.cpp`: 19 cenários.
- **Consolidação R1–R6 e T0–T11:** executados/DONE/NO-ACTION
  (`CONSOLIDATION_ROADMAP.md`, `TODO_CONSOLIDATION.md` — os 13 `[ ]` ali
  são todos `NO-ACTION` com evidência de leitura).
- **Dead code:** `pv_trim` removido; demais itens justificados como
  não-execução (`DEAD_CODE_AND_SIMPLIFICATION_PLAN.md`).
- **Testes (TEST_IMPROVEMENT):** Prioridades 1–3 e `adapter_main.c`
  executados; só restam T-01/T-02/T-09.
- **Gaps resolvidos:** `docs/gaps.md` classe C (goldens) e A1–A6/B4;
  FUTURE §15 (`Permanent`), §20 `floor`/`sign` racionais, §21/§29
  (zeta/β/binomial/HarmonicNumber, `zeta_deriv` k=1–2, budget 20→50).

## Mapa fonte → registro

| Fonte | Pendências vivem em |
|---|---|
| `Decisoes.md` §8 | D-01…D-20 (estado decisório formal) |
| `docs/decisoes_pendentes_api.md` | D-01…D-14 (histórico técnico de opções/evidências) |
| `docs/gaps.md` | C-G01…G06 |
| `FUTURE.md` | C-F01…F22 |
| `docs/nodes_passo2.md` §20/§14.4/§16/§17/§18 | T-03…T-08, Q-01…Q-03, Q-09, D-19, D-20 |
| `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §H/§I | Q-04, Q-07, D-15, D-16, D-18 |
| `CONSOLIDATION_ROADMAP.md` / `TODO_CONSOLIDATION.md` | fechados (acima) |
| `DEAD_CODE_AND_SIMPLIFICATION_PLAN.md` | fechado (acima) |
| `TEST_IMPROVEMENT_PLAN.md` | T-01, T-02, T-09 |
| `docs/switch_audit.md` | D-17 |
| `docs/REPL_MUTATION_TESTING.md` | R-01, R-02 |
| `docs/known_failures.md` | KF-1, KF-2, F-02 |
| `docs/function_census/*` | Q-05, Q-06 |
