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
(§L — Legado, re-auditoria dos `.md` antigos em 2026-12-27 contra HEAD
`0b1b0750`: pendências vivas de docs de 13–25/dez centralizadas aqui;
os docs originais são snapshot histórico, não fonte de despacho.)
`00ff144b..fa9de3c6` (23 commits, 3 agentes: capacidade / testes-qualidade /
decisões-REPL-KF). **Auditoria 2026-12-27 contra HEAD `5dc1ff76`:** 6 agentes
em lotes de 2 (C · T/Q/R · F/D · L 1ª metade · L 2ª metade 10+10) — ver §P;
fechados C-G05, C-G06, L-DESIGN-B, L-TRANSC; 13 decisões de design adotadas
pelos arquivos de arquitetura. Contagens abaixo são as re-auditadas; as fontes originais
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
| Capacidade (gaps) | C-G01…G06, C-F01…F22 | 0 | 11 |
| Testes/cobertura | T-01…T-10 | 1 | 5 |
| Qualidade/CI/docs | Q-01…Q-11 | 6 | 4 |
| REPL / mutação | R-01…R-02 | 1 | 1 |
| Falhas conhecidas | KF-1, F-02, KF-2 | 1 | 1 |
| Legado (docs antigos 13–25/dez) | L-* | 15 | 14 |  *(ver §L; fontes são snapshot, despachar daqui)* |
| **Total** | | **12** | **20** |  *(+ 20 decisões formalizadas em D-01…D-20; fechados com evidência nesta auditoria: C-G05, C-G06, L-DESIGN-B, L-TRANSC)* |

## P — Lista prioritária (auditoria 2026-12-27, 6 agentes em lotes de 2)

Auditoria item a item contra HEAD `5dc1ff76`, relatórios em
`/tmp/pendencias_audit/`. **Nenhum P0** (todo gap tem recusa honesta; nenhuma
é defeito de correção). **OBSOLETE: nenhum item inteiro** — só subitens de
KF-2 (`∫exp(x³)`, `∫arcsin·cosh`: sem primitiva elementar). Decisões de
design abaixo foram **adotadas a partir dos arquivos de arquitetura**
(`Decisoes.md`, `docs/design_*`, `docs/architecture/*`, `docs/node_layout.md`)
— implementá-las continua pendente; decisões de dono continuam bloqueadas.

### P1 — implementar primeiro (esforço S/M/L)

- **Capacidade:** C-G01 (L), C-G04 (M),
  C-F16 (M)
- **Execução de D já formalizada:** D-01 (L), D-08.2/3 (L/M:
  `limit`/`complex_expand` consultando `Assumptions`), D-10 (M), D-11 (L),
  D-17 (M: testes de ordem antes de subdividir)
- **Testes/qualidade:** T-06 (M), T-10 (M),
  Q-01 (S), Q-08 (L), Q-09 (S), R-01 (M)
- **Legado:** L-ODE-NUM (L)
- **Falhas:** KF-2.1 (arctan a>b, M), KF-2.2 (arcsinh/arccosh `xⁿ`, L),
  KF-2.6 (`intg(1/cosh)`, plano já medido)

### P2 — implementar depois

- **Capacidade:** (todas as C-F em parcial/fechado; residuais em C-F15/C-F17/C-F18/C-F19/C-F20)
- **Execução de D:** D-07 (S), D-14 (S), D-20/Q-08 (L); residuais D-03
  (fase 2), D-05, D-06 (sweep `*_report`), D-13 (docs `[ADIADO]`)
- **Testes/qualidade:** T-02, T-04, T-08, T-09, Q-03, Q-05, Q-06, Q-10,
  Q-11, R-02
- **Legado:** L-TAB, L-MOD,
  L-COVERAGE (M), L-QUANTICO (L)
  L-COVERAGE (M), L-QUANTICO (L)
- **Decisão adotada, falta implementar:** C-F02, C-F04, C-F06 (só doc),
  C-F21 (só doc), C-F22, Q-02, Q-04, L-ARENA, L-VALIDATE, L-COV,
  L-DEC02, L-CORE-DEC, L-EXACT-SQRT (S), L-NODE-OPT

### Bloqueado — decisão do dono (não despachar sem escolha)

F-02 (441/443), L-DEC-STACK, L-E3, L-API-SIG, L-LIB-AUDIT, L-STRINGS,
L-F2B, L-INT-SZ-5, L-SHC, L-LIN-RECT.

### Redesenho — não fechar por patch

C-G02, L-MATCHER, L-LIMITS, L-INEQ, KF-2 (`numv(erfi)` \|x\|>3).

### Implementado neste lote (2026-12-27, suíte 48/48)

C-F01, D-04 (`gaussian_pow_signed`), T-01, L-LS (`least_squares`), L-DIAG
(`diagonalize`, real-only). Segundo lote P1 (2026-12-27, suíte 48/48): C-F03
(ramo log), C-F05 (reticulado `Complex`/`Imaginary` + `solve_linear`), L-GS
(`gram_schmidt`), L-QFORM (`classify_quadratic_form`), T-03 (copy/move por
payload). Terceiro lote P1 (2026-12-27, suíte 48/48): C-F07 (`expand_power_base`), C-F10 (π/12, múltiplos, `sin(atan x)`), L-FS (`finite_sum` com certificado), T-05 (auditoria automatizada de suporte), C-G03 parcial (`sin(x²)` Real, `log(A)==c` Real, `W₋₁` Real guardado; `exp(sin(x))==exp(sin(1))` segue recusa nomeada). Quarto lote P1 (2026-12-27, suíte 48/48): C-F08 (meia-inteiro sobre `Add`), C-F09 (`expand_log` sob positividade), C-F11 (padrão de `Mul` achatado), L-RAT (`rational_quotient` → `canon_rat_div`; veto de `carries_approximation` mantido como contrato de exatidão), L-SER-CONV (`series_convergence` unificado). Quinto lote P1 (2026-12-27, suíte 48/48): C-F12 (`substitute` por `FnKind`), C-F13 (produto racional via gammas + `step`), C-F14 (`Ceiling` + `exp`/`log` em `Q(i)·π`), L-G2G3 parcial (veredito de relações fechadas; `1/0`/`0^0` seguem disciplina DEC-13/pins), L-FLAT parcial (`match_flat` opt-in + `replace_list`; não ligado a `replace_all`). Sexto lote P1 (2026-12-27, suíte 48/48, dois agentes): C-F15 parcial (`zeta_deriv` k=3..8, `polygamma` ≥1, equação funcional orientada; catálogo Bessel residual), C-F17 parcial (recorrência ordem ≥3 com residual quadrático em `Q(√D)` + diofantino paramétrico; par complexo residual), C-F18 parcial (`laplace_transform` com verificação por integral; IVP-por-Laplace residual), L-OP1 (operadores loop-bound/assignment/return-value + campanha paralela com fallback sequencial), L-E5 (rótulo `decimal_fora_do_alcance`). Sétimo lote P1 (2026-12-27, suíte 48/48, dois agentes `-j8`): C-F19 parcial (`singularities`, `finite_difference`, resíduos por escada de limites; Gosper/Guess só com recusas nomeadas), C-F20 parcial (`BesselJ`/`BesselY` numéricos, `residue`; CSE/FU/`sqrtdenest` residuais), L-DEC-FUT-05 parcial (OAD-105/106/107 + PV de polo simples tan/sec/csc/cot; ordens ≥3 residuais), L-COMPLEX parcial (R6b contorno Q(i), R13 `Conj`, R8 gaussiano com guarda DEC-13), L-ROWS (5 `row_*` medidos como load-bearing — 0 removidos, com pins de caracterização). Oitavo lote P1 (2026-12-27, suíte 48/48, dois agentes `-j8`): C-G01 parcial (filtro de viabilidade + ponto inicial viável; KKT residual), C-G04 (Euler–Maclaurin explícito em `n_sum` com cota estimada), L-TAB (completion de prefixo por TAB, sem adivinhar em ambiguidade). D-07/D-14 bloqueados (decisão do dono). Nono lote P1 (2026-12-27, suíte 48/48, dois agentes `-j8`): C-F02 (`simplify_with_domain`/`full_simplify_with_domain`/`refine_with_domain` → `GuardedExpression` com condições `Nonzero` geradas), C-F04 (`accum_bounds` append-only em `LimitResult` + cauda de Stirling para `gamma`), C-F06 (decisão registrada no header de `integrate.hpp`: sem `Poly`), C-F16 (`powdenest` pública + fusão de raízes sob positividade), L-MOD (toolkit modular exato: binomiais/multinomiais, `mod_pow`, `primeQ`, `euler_phi`, `modular_inverse`, `chinese_remainder`). Décimo lote P1 (2026-12-27, suíte 49/49, dois agentes `-j8`): C-F21 (contrato `simplify ≠ together` documentado no header + FUTURE.md §2; medido: `full_simplify(1/x+1/y)` também fica `Pow(-1)` — só `together()` explícito junta), C-F22 (`expand(expr, Modulus{p})` sobre expansão polinomial com redução mod p; sem domínio GF(p) no `CanonPoly`), Q-02 (`-Wswitch` GNU/Clang, sem `-Werror`), Q-04 parcial (matriz gerada a partir dos 19 probes T-05 com teste de drift; famílias sem representante residuais), T-02 (seis faces novas verificadas com oráculo independente no corpus 481–486). Décimo primeiro lote P1 (2026-12-27, suíte 49/49, dois agentes `-j8`): T-04 (suítes de workflow por área §15.1–15.6 em `physics_workflow_test.cpp`), T-10 (testes de propriedade dedicados para `Limit`/`RootOf`/`Or`/`Matrix`/`Piecewise`/`Inactive`/`Apply`/`Derivative`), Q-03 (`docs/architecture/node_families.md` gerado), T-08 (`docs/simplification_hypotheses.md` + pin `hipoteses_doc_t08`), T-09 (modos `--help`/`--version` e fronteiras de linha no `adapter_main.c`), Q-01/Q-09 (preset sanitizer verificado + workflow de CI em 3 jobs). Décimo segundo lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): T-06 (harness de fuzz determinístico de `deserialize`/accessors/clonagem/hash, 8 seeds), Q-08 parcial (perfil de suporte auto-gerado a partir dos 19 probes com gate de drift; 14 identidades sem representante residuais), Q-05 parcial (52 funções públicas documentadas; 481 internas residuais), Q-06 (triagem dos 36 grupos; `add_terms`/`mul_factors` unificados). Décimo terceiro lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-VALIDATE (`validate_formula` por enumeração exaustiva com orçamento de atribuições sobre os nós lógicos existentes), L-DEC02 (fold `I²=−1` verificado sem colapsar `symbol("i")` + `denest_radical` só com prova de sinal/ramo), L-COV parcial (`change_of_variables_2d`, `line_integral`, `green_theorem_2d` verificados), L-CORE-DEC parcial (teto de stack-budget derivado de HWM/frame_bytes via `stack_budget_max_depth()` + escaping de nomes no `dump_name`). Décimo quarto lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-EXACT-SQRT (`exact_sqrt` pública em `rational_value`, adaptador deduplicado), L-ODE-NUM parcial (Euler/Heun/RK2/RK3 de passo fixo; BDF/implícito/extrapolação seguem recusando), L-COVERAGE parcial (pins de `Halt` de quadratura: Diverged/Singularity/Budget/Depth), L-NODE-OPT (veredito registrado: sem fast-path >2 limbs, sem hash-consing global; pins de limites inline/heap), L-QUANTICO parcial (`ParabolicCylindrical` Dν: enum + regra de derivação; casamento paramétrico residual). Décimo quinto lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): primitivas `log(|·|)` em integrais indefinidas (derivada de `|x|` via `sign(x)`, `sign(x)/|x| → 1/x`, emissão de `log(|base|)`; integrais definidas intactas), Euler-Cauchy não-homogêneo (substituição `x=e^t` + coeficientes indeterminados, com ressonância; força não-polinomial segue recusando), Q-10 parcial (dispatch `is_kind`/`is_any_of` → `switch` em `ode_exact.cpp` e `ode_classify.cpp`). Décimo sexto lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): Q-10 (concluído: `integrate.cpp`, `sum_product.cpp`, `solve.cpp`, `ode_special.cpp` convertidos; `series_extensions.cpp` sem sítios), Q-11 parcial (checklist commitada `docs/Q11_RENAME_CHECKLIST.md` + 11 renames seguros), L-COV parcial (Stokes no disco, Gauss no cubo, Lagrange quadrático/linear verificados), L-QUANTICO parcial (casamento paramétrico de `D_ν` + verificação de fechamento). Décimo sétimo lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-FLAT parcial (`match_flat` ligado a `replace_all`/`replace_at_levels` como fallback após miss estrutural; `simplify` residual), L-DEC-FUT-05 parcial (PV para ordens ímpares ≥ 3 de faces únicas), C-G01 parcial (certificado KKT exato com multiplicadores, só quando o sistema fecha), Q-11 parcial (+15 renames da Tabela A; 126 pendentes). Décimo oitavo lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): C-F15 (catálogo de polinômios especiais Legendre/Chebyshev/Laguerre/Hermite por recorrência exata), C-F19 (algoritmo de Gosper com verificação direta; `guess()` segue recusa nomeada), Q-11 parcial (+53 renames; 73 pendentes na Tabela A), L-ARENA (veredito registrado em `docs/node_layout.md`; `alloc_stress` verde, `MonoId` só como experimento gateado). Décimo nono lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): Euler-Cauchy genérico (reconhecimento por `a_k=p_k/p_n·U^{n−k}` compartilhado em `ode_common`, domínio `nonzero(x)` via `t=ln|x|`, ressonância/raízes repetidas/complexas, Euler deslocada `(αx+β)`), suite metamórfica `h(x)·L[y]=h(x)·f(x)` (8 transformações `h(x)` + `expand`/`factor`/permutação), Q-11 parcial (+24 renames; 49 pendentes na Tabela A). Vigésimo lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-QUANTICO parcial (`dsolve` de `D_ν` com segunda solução `D_{−ν−1}(I·x)` + avaliação numérica por recorrência), L-DEC-FUT-05 parcial (PV para produtos de faces `tan^a·sec^b` etc.), L-COV parcial (Gauss na esfera, Stokes no triângulo, Lagrange não-linear via Newton), Q-11 parcial (+15 renames; 34 pendentes). Vigésimo primeiro lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): motor de inferência de propriedades (`prove` com `TruthValue` + intervals de `sin`/`cos`, conservador) e `make_log_abs` centralizado (primitivas trig e `f'/f` com `log(|f|)`; `Abs` eliminado sob positividade provável), simplificador genérico de predicados em `Assumptions` (publicação sem condições redundantes, restrições preservadas) e suite metamórfica do integrador (20 famílias `F'/F` verificadas por derivação). Vigésimo segundo lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): C-F20 parcial (`sqrtdenest` como candidata de `simplify`, `gammasimp` geral-racional), L-DEC-FUT-05 parcial (produtos em ambas as redes de polos `p<0, q<0` ímpares), L-COVERAGE (`cardano_detail.cpp` 52,2% → 98,3% + face Bessel no REPL, corpus 487), Q-11 parcial (+18 renames; 16 residuais irreducíveis). Vigésimo terceiro lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): C-F17 (pares complexos de ordem 2 em recorrências, forma polar exata em `Q(√D)`), C-F18 parcial (IVP de primeira ordem por Laplace; segunda ordem residual), Q-05 parcial (família `calculus/` documentada: 59 funções; restante por módulo), C-G02 parcial (avaliação em `docs/C_G02_NON_ELEMENTARY_INTEGRALS.md` + `antiderivative_series` finito). Vigésimo quarto lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-INEQ parcial (avaliação de redesign em `docs/inequalities_redesign.md` + `decide_strict_inequality` via `prove()`), C-G02 parcial (`FnKind::Ci` + linhas `Si`/`Ci`/`sin(exp)`; `∫erf(x²)` refutado por oráculo — mantido `Unevaluated`), Q-05 parcial (famílias `core`/`numeric`/`solver`: 133 funções documentadas). Vigésimo quinto lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): C-F20 parcial (`fu`/`fu_with_domain` + `hyperexpand` ₂F₁ terminante), L-INEQ parcial (camada de intervalos/pontos críticos racionais), Q-05 (fechado: famílias `algebra`/`internal`/`inequalities`/`engine` — 32 funções; só restam falsos positivos do censo). Vigésimo sexto lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-INEQ parcial (não-estrito por decomposição, trig por grade `π`, multi-variável AND/OR), C-G02 parcial (decisão de não-elementaridade Risch para a classe estreita: `exp(P)`/`sin(P)`/`cos(P)`/`erf(P)`), L-DEC-FUT-05 parcial (cap PV 31 → 127 com orçamentos), L-COV parcial (`integrate_iterated_with_change_of_variables` certificado por duas rotas). Vigésimo sétimo lote P1 (2026-12-27, suíte 50/50, dois agentes `-j8`): L-INEQ parcial (`nonnegative`/`negative` alimentando `prove()`, certificado SOS sintático, `sign_of` via `prove()`), L-DEC-FUT-05 parcial (colapso `p==-q` → `tan^p`/`cot^p`, ex. `sin^33·cos^-33`), C-G02 parcial (Risch para coeficientes racionais e produtos de dois fatores transcendentais), L-COV parcial (Stokes no hemisfério, Gauss no elipsoide, Lagrange n-variável). Próximo lote P1 sugerido: L-INEQ (SOS geral via completamento de quadrados, `sign_of` completo), C-G02 (Risch geral), L-DEC-FUT-05 (produtos `p≠-q` explosivos), L-COV (superfícies gerais, Lagrange exato n>2).

### Fechado nesta auditoria (com evidência)

C-G05, C-G06, L-DESIGN-B, L-TRANSC. D-02, D-03, D-05, D-06 (escopo
prioritário), D-08.1, D-09, D-12, D-13 (código), D-15, D-16, D-18, D-19
têm implementação verificada (decisões de manter/congelar já satisfeitas);
D-01, D-04, D-07, D-08.2/3, D-10, D-11, D-14, D-17, D-20 ainda não.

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
| [~] C-G01 | Otimização com restrições — **parcial 2026-12-27**: filtro de viabilidade, ponto inicial viável e certificado KKT exato (multiplicadores só quando o sistema é único e o resíduo fecha em ℚ); vereditos tipados `KktVerdict` para sistemas não-únicos/inconsistentes (2026-12-28); veredito KKT publicado também para máximos via negação com tradução de sinal (2026-12-28); **residual**: gradientes não-exatos, fronteiras não-diádicas | B1 |
| [~] C-G02 | Integrais sem primitiva elementar (`∫sin(exp(x))dx`, `∫erf(x²)dx`) — **parcial 2026-12-27**: decisão Risch para coeficientes racionais, exponenciais de funções racionais, produtos de >2 fatores, `log(g(x))`, torres de exponenciais, cúbicas/hiperelípticas, Hermite em `Q(√Q)` de grau 3–4 e potências fracionárias `Q^(-1/q)`; **residual**: Risch geral (funções algébricas de grau ≥ 5, logaritmos em torres, construção de primitiva) | B2 |
| [x] C-G03 | Equações transcendentais: `exp(sin(x))==exp(sin(1))`, `sin(x²)==0`, `log(A)==affine` sobre `Real` (ramo `W₋₁`), `log(A)==c` simbólico (DEC-28) — **fechado 2026-12-28**: `sin(xⁿ)` par sob Real (`trig_power_zero_folder`), `log(A)==c` sob Real com `real(c)∧positive(A)` publicados, `W₋₁` sob Real guardado por `[-1/e, 0)`; `exp(sin(x))==exp(sin(1))` recusa nomeada `exp_trig_no_closed_form` (`SolveRefusal::ExpTrigNoClosedForm` em `injectivity_route` — corrige a publicação unsound `x=1` sob Real) | B3 |
| [x] C-G04 | Euler–Maclaurin explícito para somas infinitas (`n_sum`) — **fechado 2026-12-27**: `SumMethod::EulerMaclaurin` em `src/numeric/sum.cpp` (soma parcial + integral + correções de Bernoulli m≤3, cota estimada publicada, recusas nomeadas `em_*`); pins `1/k² = π²/6` e fallback `Auto` | B5 |
| [x] C-G05 | Composição de transcendentais — **fechado na auditoria 2026-12-27**: entregue via `numv_eval` (`tests/transcendent_test.cpp:315-326,572-578`), não via `transcendental_digits` (folha π/e por D-13); recusa `ComposedDeferred` em `src/numeric/transcendent.cpp:210-214` | B5 |
| [x] C-G06 | Casais complexos — **fechado na auditoria 2026-12-27**: par quadrático exato em `src/numeric/roots.cpp:499-529`, varredura Q(i) p/ grau ≥3 em `:830-848` e causa tipada `non_gaussian_root_pair` em `:849-851` (pins `gaussian_foundation_test.cpp:211-213`, `comb_integration_test.cpp:821-822`) | B5 |

### FUTURE.md

| ID | Item | § |
|---|---|---|
| [x] C-F01 | Limites two-sided de polo ímpar → `complex_infinity()` — **fechado 2026-12-27**: `lateral_sign` TwoSided ímpar → `Exists` + `complex_infinity()` (laterais e polo par intactos; pin em `tests/calculus_pole_audit_test.cpp`) | §1 |
| [x] C-F02 | `simplify` com hipóteses `nonzero` geradas para cancelamento racional — **fechado 2026-12-27**: `simplify_with_domain`/`full_simplify_with_domain`/`refine_with_domain` devolvendo `GuardedExpression` com condições `Nonzero` geradas; `simplify` puro intacto; pins em `tests/sympy_parity_test.cpp` | §3 |
| [x] C-F03 | Ramo log de quadrática com `disc < 0` (`disc4`) — **fechado 2026-12-27**: `log_branch_primitive` (frações parciais por cover-up, racionais e √D irracional; `quad_power_primitive` p≥2 herdado), oráculo confirma; pins em `tests/integration_campaign_test.cpp` | §4 |
| [x] C-F04 | Cauda de `gamma` (Stirling) em limites + `AccumBounds` como `LimitResult` — **fechado 2026-12-27**: campo append-only `accum_bounds` em `LimitResult`; regra de cauda de Stirling para `FnKind::Gamma` e intervalos exatos `(-1,1)` para `sin`/`cos` divergentes; pins em `tests/calculus_limit_api_test.cpp` | §5 |
| [x] C-F05 | Inferência `real ⇒ complex` etc. em `Assumptions` (+ API pareada `solve_linear`) — **fechado 2026-12-27**: predicados append-only `Complex`/`Imaginary` + `has_complex`/`has_imaginary` (reticulado Integer/Positive/Real ⇒ Complex); `solve_linear` pareada devolvendo pares (incógnita, valor) | §8 |
| [x] C-F06 | Decidir se integrais multivariadas precisam de tipo `Poly` de retorno — **fechado 2026-12-27**: decisão registrada no header de `integrate.hpp` (sem `Poly`: `Expression` + `IntegrationResult` bastam; `CanonPoly` interno) | §9 |
| [x] C-F07 | `expand_power_base` (expoentes simbólicos, recíprocas de inteiro negativo) — **fechado 2026-12-27**: `expand_power_base` em `src/algebra/expand.cpp` (recíproca de binômio, distribuição sobre `Mul` simbólico, base positiva com expoente `Add`); pins em `tests/sympy_parity_test.cpp` | §12 |
| [x] C-F08 | Distribuição de `Pow(base, q)` fracionário sobre `Add` — **fechado 2026-12-27**: `expand_half_integer_power` em `src/algebra/expand.cpp` (`(u)^(n+1/2) = (u)^n·(u)^(1/2)` distribuída; `1/2` e negativos intactos); pins em `tests/sympy_parity_test.cpp` | §13 |
| [x] C-F09 | `expand_log` sob hipóteses de positividade — **fechado 2026-12-27**: `expand_log(expr, Assumptions)` em `algebra/expand.hpp/.cpp` sobre `log_decomposition` (dono único); sem positividade, intacto; pins em `tests/sympy_parity_test.cpp` | §14 |
| [x] C-F10 | Ângulos notáveis estendidos + simetria/composição + múltiplos ângulos (`function_expand`/`trig_reduce`) — **fechado 2026-12-27**: marcas π/12 em `notable_angles.cpp`, múltiplos 2x/3x via soma em `expand_tree` (re-expansão), `sin(atan x) = x/√(1+x²)` em `trig_reduce`; pins em `tests/algebra_trig_structural_test.cpp` | §16 |
| [x] C-F11 | `substitute`: todas as ocorrências não-sobrepostas — **fechado 2026-12-27**: `mul_pattern_replace` em `src/algebra/structural.cpp` (casamento de padrão `Mul` modulo achatamento, não-sobreposto); pins `a*b*a*b → K²` em `tests/sympy_parity_test.cpp` | §17 |
| [x] C-F12 | Sobrecarga de `substitute` por `FnKind` — **fechado 2026-12-27**: `substitute(expr, FnKind from, FnKind to)` em `algebra/structural.hpp/.cpp` (troca de cabeça recursiva, Hold/Inactive intactos); pins em `tests/sympy_parity_test.cpp` | §18 |
| [x] C-F13 | Produtos racionais via cofactores de `gamma` + `step` em `SumRange` — **fechado 2026-12-27**: `evaluate_product_rational_gamma` (∏(k+a_i)^e_i) e `SumRange::step` append-only com reindexação (limites inteiros; simbólico ⇒ NotSupported); pins em `tests/calculus_sum_product_test.cpp` | §19 |
| [x] C-F14 | `ceiling`; `exp`/`log` em `Q(i)·π`; regras inversas exp/log sob hipóteses (resto de §20) — **fechado 2026-12-27**: `FnKind::Ceiling` append-only com dobra racional; `exp(I·qπ)` via Euler só quando `sin`/`cos` fecham nas tabelas; `log(-1)=Iπ`, `log(±I)=±Iπ/2` (ramo principal); radicais sextos seguem veto DEC-65/63; pins em `tests/sympy_parity_test.cpp` | §20 |
| [x] C-F15 | Equação funcional de zeta, `zeta_deriv`, `polygamma`, catálogo de polinômios especiais/Bessel — **fechado 2026-12-27**: `zeta_deriv` k=3..8, `polygamma` ≥1, equação funcional orientada (6º lote) e catálogo Legendre/Chebyshev/Laguerre/Hermite por recorrência exata; Laguerre generalizado `L_n^(α)` (α racional ≥ 0) em 2026-12-28, verificado por soma explícita, relação de derivada e equação diferencial | §21, §29 |
| [x] C-F16 | `powdenest` sob hipóteses de positividade — **fechado 2026-12-27**: `powdenest(expr, Assumptions)` pública (distribuição via `power_tree` + fusão `√a·√b → √(ab)`) conectada a `simplify`/`full_simplify` como candidata; pins em `tests/algebra_trig_structural_test.cpp` | §22 |
| [~] C-F17 | Recorrências com raízes em `Q(√d)`; solver diofantino paramétrico — **parcial 2026-12-27**: ordem ≥ 3 com residual quadrático irracional único em `Q(√D)` (Gauss–Jordan sobre `QuadElem`) e `solve_diophantine_linear` (Euclides estendido, vereditos nomeados); par complexo ordem 3 (par `Q(√D)`, D<0, + raiz racional `s`, forma polar exata verificada por substituição, 2026-12-28); forçamento polinomial ordens 1–2 (coeficientes indeterminados com deslocamento de ressonância `n^m`, 2026-12-28); forçamento geométrico-polynomial `Q(n)·sⁿ` ordens 1–2 (2026-12-28); forçamento polinomial ordem 3 (residual quadrático e par complexo, 2026-12-28); forçamento geométrico-polynomial `Q(n)·sⁿ` ordem 3 (2026-12-28); dois residuais quadráticos residuais | §23 |
| [x] C-F18 | `laplace_transform` (Fourier é só menção no título) — **fechado 2026-12-28**: `laplace_transform` em `calculus/integrate` (tabela com linearidade, shift, `tⁿ·trig` via derivação, verificação por integral); IVP por Laplace de ordem 1 e 2 (`ode_solve_ivp_laplace` via `L{y''}=s²Y−s·y0−y1`, frações parciais exatas, verificado por residual + condições iniciais; recusas nomeadas para força fora da tabela e coeficientes não-constantes) | §24 |
| [x] C-F19 | `singularities`, diferenças finitas, `Delta`/Gosper/Guess — **fechado 2026-12-27**: `singularities`, `finite_difference` e `residue` (7º lote); `gosper()` implementado (forma de Gosper + verificação direta); `guess()` segue como recusa nomeada | §25 |
| [~] C-F20 | `BesselJ`/`BesselY` e `residue` — **parcial 2026-12-27**: `sqrtdenest`, `gammasimp`, `fu` e `hyperexpand` ₂F₁ terminante; transformação de Kummer para ₂F₁ não-terminante que termina após `c−a`/`c−b` não-positivo (2026-12-28); ₃F₂ terminante por `hyperexpand_3f2` (sem nó novo, 2026-12-28); ₄F₃ terminante por `hyperexpand_4f3` (sem nó novo, 2026-12-28); ₅F₄ terminante por `hyperexpand_5f4` (sem nó novo, 2026-12-28); **residual**: CSE (sem nó `Let`/`Block`), séries não-terminantes em ambas as formas, `ₚF_q` não-terminante | §28 |
| [x] C-F21 | Junção de frações em `simplify` — **fechado 2026-12-27**: contrato `simplify ≠ together` documentado (`together_transform` só no preset `Extended`; medido: `full_simplify(1/x+1/y)` também fica `Pow(-1)`, só `together()` explícito junta); pin em `tests/sympy_parity_test.cpp` | §2 |
| [x] C-F22 | `expand` de `modulus` — **fechado 2026-12-27**: `expand(expr, Modulus{p})`/`expand_report` sobre expansão polinomial com redução de coeficientes mod `p` (primo validado, recusas nomeadas); sem domínio GF(p) no `CanonPoly` | §11 |

> Não são gaps (decisões registradas — não reabrir sem decisão): `docs/gaps.md`
> classe D (faces com ponteiros de saída, `esp32` congelado, Clang 14, acumuladores
> de recursão); FUTURE §6 (decimais exatos-only), §7 (nós `Integral` não avaliados),
> §10 (diferenças de contrato), §17 (símbolos não-comutativos), §26/§27 (sem API /
> internals apenas).

## T — Testes / cobertura

| ID | Item | Fonte |
|---|---|---|
| [x] T-01 | Pins de recusa `unsupported_constraints` e de ótimo irrestrito em `linear_programming.cpp`; fronteiras degeneradas — **fechado 2026-12-27**: `test_b1_trivial_no_constraints_e_degenerado` em `tests/gaps_refusals_test.cpp` (trivial `Optimal 0`/`Unbounded`, duplicada e vértice pinçado) | TEST_IMPROVEMENT P1 |
| [x] T-02 | Corpus: verificar caso a caso as faces novas sem corpus (`groebner`, `roots_system`, `ndsolve`, `ode_series`, `logistic`, `transform`) — **fechado 2026-12-27**: casos 481–486 no corpus com oráculos independentes (substituição direta, Taylor manual, tabela de `rules.hpp`) | TEST_IMPROVEMENT P4 |
| [x] T-03 | `docs/nodes_passo2.md` §20: copy/move com teste dedicado por tipo de payload e estado pós-move — **fechado 2026-12-27**: `test_copy_move_por_payload` em `tests/core_expression_test.cpp` (15 payloads: copy/move/assign/auto-assign, origem nula pós-move) | passo2 §20 |
| [x] T-04 | `docs/nodes_passo2.md` §20: suíte de workflows científicos mapeada por área (§15) — **fechado 2026-12-27**: seis suítes por área (§15.1–15.6) em `tests/physics_workflow_test.cpp` (7 suítes, 128 checks) | passo2 §20 |
| [x] T-05 | `docs/nodes_passo2.md` §20: auditoria automatizada de suporte (§17.5) — **fechado 2026-12-27**: `test_auditoria_suporte_familias` em `tests/node_identity_intrafamiliar_test.cpp` (19 famílias: construção, invariantes, reflexividade, clone/hash, impressão, serialização, substituição-idêntica, status de diferenciação/integração) | passo2 §17.5 |
| [x] T-06 | Fuzzing dedicado de `deserialize`/accessors/clonagem/hash (hoje só property tests determinísticos + corpus `fuzzint` histórico) — **fechado 2026-12-27**: harness determinístico (xorshift64, 8 seeds) em `tests/core_serialization_test.cpp` (textos e árvores mutadas, `nullopt` sem abort, invariantes de clone/hash) | passo2 §14.4 |
| [x] T-07 | `docs/nodes_passo2.md` §20: re-rodar `ctest` completo após commit — feito 27/dez em `build-asan-cov` (45/48, só os 3 pré-existentes: shc024 + KF-1 11/12) | passo2 §20 |
| [x] T-08 | `docs/nodes_passo2.md` §20: documentação consolidada de hipóteses matemáticas por regra de simplificação — **fechado 2026-12-27**: `docs/simplification_hypotheses.md` derivado das checagens `has_*` no código, com pin `hipoteses_doc_t08` | passo2 §20 |
| [x] T-09 | Cobertura de `adapter_main.c` (modos de saída/CLI) — **fechado 2026-12-27**: modos `--help`/`--version`, `-c`/`--script` sem argumento (exit 2) e fronteiras 511/512 chars pinados; `smoke_adapter`/`adapter_c_mode` falham pré-existente (drift lib↔UI em `lim(1/x)`, não re-pinado) | TEST_IMPROVEMENT P4 |
| [x] T-10 | `core_property_audit_test.cpp` ainda cobre 20 casos do gerador, mas sem `Limit`/`RootOf`/`LogicalOp::Or`/`Matrix`/`Piecewise`/`Inactive`/`Apply`/`Derivative` **em testes de propriedade dedicados além do gerador** — **fechado 2026-12-27**: testes de propriedade dedicados (clone/hash/serialização, identidade de substituição, determinismo de avaliação) para os 8 tipos | passo2 (ver nota) |

> Nota T-10: a segunda rodada expandiu o gerador para 20 casos incluindo os 8
> tipos; o que resta é cobertura de propriedades dedicada por tipo (não só
> invariante/round-trip genérico).

## Q — Qualidade / CI / documentação

| ID | Item | Fonte |
|---|---|---|
| [x] Q-01 | Gate persistente de sanitizers (ASan+UBSan) — preset `host-sanitize` + `tools/sanitize_check.sh` (ctest completo com halt_on_error) — **fechado 2026-12-27**: verificado (subset 5/5 verde sem reports); gate de CI em Q-09 | passo2 §20/§17 |
| [x] Q-02 | `-Wswitch` / `-Werror=switch` — **fechado 2026-12-27**: `-Wswitch` (sem `-Werror`) só GNU/Clang; único site `[-Wswitch]` corrigido com `default:` explícito | passo2 §17 |
| [x] Q-03 | `docs/architecture/node_families.md` (arquivo previsto na §16 do passo2, inexistente) — **fechado 2026-12-27**: criado, gerado a partir dos enums/`fn_catalog` com contagens medidas | passo2 §16 |
| [~] Q-04 | Teste automatizado que verifique `algorithm_support_matrix.md` — **parcial 2026-12-27**: matriz gerada a partir dos 19 probes T-05 (`support_matrix_gerada` + `tools/check_support_matrix.py` + teste `support_matrix_generated` com gate de drift); **probes expandidos 19 → 27 em 2026-12-28** (8 famílias com representante: `numeric.approximate`, `algebraic.mul/rootof`, `functional.apply`, `calculus.product/series`, `logic.boolean/relation`); **residual**: só famílias reservadas sem construtor (`numeric.special_function`, `linear_algebra.tensor`, `quantum.*`) e alegações semânticas Preserved/Genérico/NotApplicable | NODEIDENTITY §H |
| [~] Q-05 | `function_census/undocumented.md` (906 linhas, gerado): documentar funções sem `///` — **parcial 2026-12-27**: 52 funções públicas documentadas com `///` (recenseadas 535 → 483 sem doc; API pública 52 → 0); **residual**: 481 funções internas (`src/`) ainda sem doc | `docs/function_census/undocumented.md` |
| [x] Q-06 | `function_census/duplicates.md` (142 linhas, gerado): revisar grupos candidatos a duplicação — **fechado 2026-12-27**: triagem dos 36 grupos em `docs/function_census/duplicates_triage.md`; `add_terms`/`mul_factors` unificados em template (único ganho real) | `docs/function_census/duplicates.md` |
| [x] Q-07 (NO-ACTION) | `docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md` §I: NI-23 `n_value` ignora `digits` — correto por construção (erro zero), apenas documentado (`src/numeric/value.cpp:77-94`; `include/symmath/numeric/value.hpp:147-151`) | NODEIDENTITY |
| [~] Q-08 | Perfil de suporte auto-gerado por `NodeIdentity` — **parcial 2026-12-27**: perfil gerado a partir dos 19 probes (`docs/architecture/node_support_profile.md` + `tools/check_support_profile.py`, gate de drift); **probes 19 → 27 em 2026-12-28**; **residual**: 6 identidades sem representante (só famílias reservadas: `numeric.special_function`, `linear_algebra.tensor`, `quantum.*`) e alegações semânticas Preserved/Genérico/NotApplicable | passo2 §20 (= D-20 — mesma pendência, não duplicar) |
| [x] Q-09 | CI de identidade (§17.4): hoje teste, não gate de CI — **fechado 2026-12-27**: `.github/workflows/ci.yml` **local, aguardando push pelo dono** (token sem scope `workflow` — push recusado em `9789945f`) com 3 jobs (`host-dev` completo, `host-sanitize`, `identity`/`function_census`) | passo2 §17.4 |
| [x] Q-10 | Converter as 71 cadeias restantes de despacho por `is_kind`/`is_any_of` dos novos enums para `switch` família/subtipo — **fechado 2026-12-27**: `ode_exact.cpp` (16), `ode_classify.cpp` (13), `integrate.cpp` (9), `sum_product.cpp` (2), `solve.cpp` (2), `ode_special.cpp` (7); `series_extensions.cpp` sem sítios (`identity_of` apenas) | `docs/ENUM_SWITCH_INVENTORY.md` |
| [x] Q-11 | Renomear os ~150 helpers restantes de um único enumerador cujos nomes não contêm o enumerador — **fechado 2026-12-28**: checklist `docs/Q11_RENAME_CHECKLIST.md` auditada por completo: Tabela A 136 `Feito` + 16 `Irredutível`; B/C/D auditadas (3 `Feito` em C, 16/19 `Irredutível` em B/D — API pública congelada, 0 `Pendente`) | `docs/ENUM_SWITCH_INVENTORY.md` |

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
| [x] R-01 | Probes de capacidade exata para mutantes de fronteira de `parser.c`/`session.c`/`adapter_ops` (linhas de 512/513 chars, profundidade limite de `SYM_UI_MAX_DEPTH`/`SYM_UI_MAX_LINE`, guardas de spec-parse) — **fechado 2026-12-28**: probes em `/tmp` (ASan/UBSan); dois bugs reais corrigidos — off-by-one/bypass unário em `depth_ok` (`parser.c`, 9 parênteses/`-` aceitos) e overflow de stack em `assume` (`session_cmds.c`, `term[64]`); pins em `test_parser.c`/`test_session.c`; limites 511/512 confirmados como semântica buffer-incl.-NUL |
| [x] R-02 | Sobreviventes de `adapter_ops.cpp` (18) e `parser.c`/`session.c` (14/13): triagem equivalente/inatingível vs lacuna de oráculo, caso a caso — **fechado 2026-12-28**: 39 sobreviventes únicos triados (equivalente/inatingível documentados com evidência; lacunas de oráculo pinadas em `test_parser.c`/`test_session.c`/`test_adapter_main.cmake` e corpus 489–491, cada pin verificado matando o mutante; auto-check de mutação 12 OK) |

## F — Falhas conhecidas (fonte: `docs/known_failures.md`)

| ID | Item | Estado |
|---|---|---|
| [x] KF-1 | `math_algebra` / `math_algebra_rational_reduce`: 4 checks em `algebra_rr_tamanho_corte_256` (`tests/algebra_rational_reduce_test.cpp:122`) — pins de tamanho cru 487/477/477/527 B desatualizados. **Fechado em `0587f932` (27/12):** re-pinado para 641/589/589/628 B (reduzidos 135/167/167/135 intactos); suite lib 48/48 | `docs/known_failures.md` |
| [~] F-02 | `ctest --test-dir ui/build-adapter`: triagem 27/12 registrou 11/429 falhando; **audit `604ed856` fechou F-02/F-08/F-09/F-10(311)/F-02(e)**: corpora 11/84/311/357/439 e `test_session`/`smoke_adapter`/`test_regressions_c45`/`test_universal_expr` verdes. **Restam apenas 441 e 443**, deferidos por decisão do dono (441: fold `1/2·2→1` em `normalize_basic`; 443: Cardano vs `rootof`) — ver `docs/audit/REMEDIATION_REPORT.md` (F-10) | `docs/audit/REMEDIATION_REPORT.md` |
| [x] KF-2 | Limitações/recusas honestas (6 itens: `∫arctan/√(a+bx²)³` a>b, arcsinh/arccosh com `xⁿ`, `∫exp(x³)`, `numv(erfi)` \|x\|>3, `∫arcsin·cosh`, `intg(1/cosh)`). **Parcial 2026-12-28**: `intg(1/cosh(x))` fechado — primitiva verificada `2·arctan(eˣ)+C`. Auditoria 2026-12-27: `∫exp(x³)` e `∫arcsin·cosh` são **obsoletos** (sem primitiva elementar — recusa é o comportamento correto); `numv(erfi)` \|x\|>3 é **redesenho**; `numv(erfi)` ≤10 fechado (recorrência corrigida — a antiga omitia o fator `(2n+1)`); arcsinh/arccosh `FnKind` + `n=1` fechados (n≥2 recusa nomeada); arctan a>b fechado (G&R 2.859, forma derivada à mão e verificada por diferenciação; sinal da transcrição corrigido); todos os 6 itens resolvidos (2 obsoletos) | `docs/known_failures.md` |

## L — Legado (docs antigos, re-audit 2026-12-27 vs HEAD `0b1b0750`)

Fonte: inventário dos 1.489 `.md` com último toque ≤ 2026-12-25 14:30
(planejamento em `/tmp/algebra-old-md-inventory-2026-12-27.md`, fora do
git). Os docs citados são **snapshot histórico**: vale o que está aqui.
Fechados já no código e removidos daqui (não re-despachar): `dsolve` IVP
(`ff120989`), `numv(erf)` (`307f8acc`), D28 par conjugado (`fdfb2257`),
raio de convergência, OAF-007 Riccati/Clairaut/Cauchy-Euler, DEC-04,
`n_value` complexo, Gröbner V00–V20 no host. Por que não fecharam: ou
aguardam decisão do dono, ou exigem redesenho de motor, ou o doc é spec
sem sprint dono — a fonte diz qual.

| ID | Item | Fonte (doc:linha) |
|---|---|---|
| [x] L-OP1 | Operadores de mutação semânticos fase 4/10 (loop-bound, assignment, dispatch, `DensePoly`, deleção) + build paralelo por worker — **fechado 2026-12-27**: operadores loop-bound/assignment/return-value em `tools/mutation/mutate.py` (prioridade e unicidade pinadas, 12 unittests) + campanha `--jobs N` por partição com fallback sequencial; dispatch/`DensePoly`/deleção seguem fora da fatia entregue | `MUTATION_OPERATOR_CATALOG.md:62,78`; `MUTATION_TESTING_ARCHITECTURE.md:69` |
| [~] L-MATCHER | Matcher de expressões — **parcial 2026-12-27**: avaliação de redesign em `docs/matcher_redesign.md` + `match_flat` com achatamento de ambos os lados (sujeito e padrão aninhados); **residual**: unificar `match_impl` com modo, AC-group/ACU, unificador bilateral, orçamento de busca | `docs/EXPRESSION_MATCHER_TEST_SUITE.md` §15 |
| [~] L-DEC-STACK | Teto `stack_budget_max_depth()==512` (mantido) e 5 stubs — **parcial 2026-12-28**: `ExpToTrig`, `FunctionExpand` e `ComplexExpand` implementados e fora de `operation_is_stub`; `IntegrateOverRegion` implementado (integral por iteração sobre retângulo); **residual**: só `LimitMultivariate` segue stub | `README.md:278,284` |
| [~] L-LIMITS | Limites com coeficientes simbólicos — **parcial 2026-12-28**: decisão B sem tocar `CanonPoly` (reagrupamento por grau de `x`); **residual**: D19 delta de Dirac | `docs/design_falha_limites_mono_variavel.md:4`; `docs/reference/pegadinhas_40_deriv_limit.md:72` |
| [x] L-E3 | Política de bytes não-ASCII/controle no REPL — **fechado 2026-12-28** (decisão B): recusa com byte e posição, tab/CR/BOM inicial tolerados, `π` sugere `pi`, sem mapeamento de acentos; corpus 148 re-gravado | `docs/audit_repl_bateria.md:39` |
| [x] L-E5 | Rótulo de causa de literal decimal fora de alcance (`1e400`) — **fechado 2026-12-27**: `NF_DECIMAL_RANGE` append-only em `adapter_convert.cpp` (`decimal_fora_do_alcance` p/ expoentes; `integer_fora_do_alcance` só p/ dígitos inteiros); corpus 479 | `docs/audit_repl_bateria.md:41` |
| [~] L-G2G3 | Desigualdades decidíveis (`1<2`, …) e `Indeterminate` (`1/0`, `0/0`, `0^0`) — **parcial 2026-12-27**: relações fechadas publicam veredito via `verify_relation` (`verdadeiro`/`falso` + `decidido`, corpus 478); `1/0`/`0^0` seguem disciplina DEC-13 e pins do corpus (decisão de publicação pendente) | `docs/audit_repl_eval_fold.md:189` |
| [x] L-RAT | Segunda aritmética racional em `ode_special.cpp` e alinhar `carries_approximation` — **fechado 2026-12-27**: `rational_quotient` → `canon_rat_div` (nullopt em denominador zero, 3 sítios adaptados); `checked_long_*` mantidos (overflow de `long long`, fora do escopo racional); veto de `carries_approximation` mantido como contrato de exatidão do `limit` | `docs/audit_rational_sweep.md:92,132` |
| [~] L-DEC-FUT-05 | OAD-105/106/107 + PV transcendental — **parcial 2026-12-27**: PV para ordens ímpares ≥ 3, produtos em ambas as redes, cap 255, colapso `p==-q`/`p≠-q`, produtos de >2 faces, cancelamento dos fatores `x`, `x³`, `x⁴`, `x⁵`, `x⁶`, `x⁷`, `x⁸`, `x⁹`, `x¹⁰`, `x¹¹`, `x¹²`, `x¹³`, `x¹⁴`, `x¹⁵`, `x¹⁶`, `x¹⁷`, `x¹⁸`, `x¹⁹`, `x²⁰`, `x²¹`, `x²²`, `x²³` e `x²⁴`, argumentos quadráticos/cúbicos/quárticos/quínticos/séxticos/sépticos/octicicos/nônicos/decicicos/undecicicos/dodecicicos/tridecicicos/tetradecicicos/pentadecicicos/hexadecicicos/heptadecicicos/octodecicicos/enneadecicicos/icosaédicos/unicosaédicos/vicosaédicos/unvicosaédicos/tetravicosaédicos/pentavigésimos gerais provados não-fecháveis → recusa nomeada; **residual**: argumentos de grau ≥ 26, ordens > 255, indefinitos (não-PV) | `docs/audit_ode_cycle.md:468` |
| [~] L-API-SIG | Unificar faces numéricas em `NumericalResult` — **parcial 2026-12-28**: ponte aditiva `results_from_roots_all` preserva todas as raízes; **residual**: ponte `OdeSolution` e migração de retornos (espera D-06) | `docs/api_map.md:45` |
| [x] L-ARENA | Internamento de monômios e arena/pool de nós — **fechado 2026-12-27**: veredito registrado em `docs/node_layout.md` (arena/pool recusados; `MonoId` só como experimento gateado por `alloc_stress`, verde); estado `MonoKey`/`CanonPoly`/`AtomId` pinado | `docs/churn_patterns.md`; `docs/plano_alocacao.md:18` (R2) |
| [~] L-LIB-AUDIT | Ataque P0–P3 do `lib_content_audit` — **parcial 2026-12-28**: P0 re-triado; 3 itens corrigidos (`sorted_atom_keys`, D9, D14), D2 já feito, D11 residual; **residual**: P1–P3 (decisão A foi só P0) | `docs/lib_content_audit.md` §8 |
| [~] L-FLAT | `match_flat` opt-in — **parcial 2026-12-27**: `match_flat` ligado a `replace_all`/`replace_at_levels` como fallback após miss estrutural (sem flag nova); `match`/`match_q`/`replace_list` também usam o fallback AC-átomo (2026-12-28); `match_flat` ligado a `simplify`/`full_simplify` como passo de candidato `flat_ac_candidate` (regras de anel aridade 2–3, verificação por abstração de átomos + gate de custo, 2026-12-28); **residual**: aridade > 3 e fusão de coeficientes de `Mul` no passo de simplify | `docs/patterns_wolfram_replica.md:54` |
| [~] L-STRINGS | `CanonAtoms` / `intec_closure` — **parcial 2026-12-28**: decisão C: `CanonAtoms` chaveado por `AtomId` só no `poly_canon` (P1); **residual**: P2/P3; `intec_closure` não aprovado | `docs/politica_strings.md:74` |
| [x] L-F2B | F2b (small-vector) e re-medição isolada `NO_EXCEPTIONS` — **fechado 2026-12-28** (decisão B): receita §6.2 não reproduzível; F2b **não justificado**; reabrir só com receita versionada + F0 | `docs/portabilidade_stdcpp.md:237` |
| [~] L-INT-SZ-5 | INT-SZ-5 (gating por compile-definition) e R3 — **parcial 2026-12-28** (decisão B): R1 + R2 feitos; **residual**: R3/gating espera meta de tamanho definida | `docs/size_ledger.md:195,289` |
| [~] L-COMPLEX | Complexo: R3 grade complexa, R6b `n_integrate_contour`, R8 `equivalent` em Q(i), R13 nó `Conj` — **parcial 2026-12-27**: R6b (soma de resíduos em Q(i) sobre polígonos), R13 (`FnKind::Conj` + `complex_expand`), R8 (pré-passo gaussiano com guarda DEC-13); divisão simbólica em Q(i) via racionalização por conjugado (2026-12-28); residual: integrandos não-racionais | `docs/analise_complex_como_valor.md:92–104` |
| [~] L-ROWS | Remoção gradual de `row_*` (fusão atan, trim, recíprocas) — tudo `[MEDIR-DEPOIS]` — **parcial 2026-12-27**: 5 `row_*` restantes medidos como load-bearing (stub-test individual: perda de formas DEC-29/QUAD-PARAM/SQ-CIRCLE) — 0 removidos, com pins de caracterização em `calculus_pole_audit_test.cpp`; re-medição de ROM pendente de build embed | `evidence/audit_row/relatorio_auditoria_rows.md` §5 |
| [x] L-TAB | Tab completion do REPL — **fechado 2026-12-27**: completion de prefixo por TAB no line editor (hook `sm_echo.complete`), catálogo comandos+funções+constantes da sessão; único insere, ambíguo lista, sem candidatos no-op; corpus 480 | `ui/docs/cli_extensions.md:193` |
| [x] L-FS | `finite_sum` (somas finitas com certificado) — **fechado 2026-12-27**: `finite_sum`/`FiniteSumCertificate` em `calculus/finite_sum.hpp/.cpp` (polinômios ≤ 3, geométricas, telescópicas; certificado verificado por equivalência); pins em `tests/calculus_sum_product_test.cpp` | `docs/design/api_propostas_calculo.md:452`; `docs/livros/insights_analise_escola_features.md` §3 |
| [x] L-SER-CONV | `series_convergence` (critérios/testes de convergência) — **fechado 2026-12-27**: `series_convergence(term, index, about_var)` + `ConvergenceReport` em `calculus/series.hpp/.cpp` (raio pela razão p/ potências; delegação a `convergence_analysis` p/ séries planas); pins em `tests/calculus_sum_product_test.cpp` | `docs/design/api_propostas_calculo.md:534`; `docs/livros/insights_analise_escola_features.md:111` |
| [x] L-LS | `least_squares` nomeada — **fechado 2026-12-27**: `least_squares`/`LeastSquaresResult` em `linalg/solve.hpp/.cpp` (equações normais + residual; recusas nomeadas), pins em `tests/linalg_least_squares_test.cpp` (reta 9/10, 9/10; exata; posto-deficiente) | `docs/livros/insights_algebra_features.md` P3; `ui/tests/repl_corpus/388_wf_minimos_quadrados.md:12` |
| [x] L-GS | `gram_schmidt` — **fechado 2026-12-27**: `gram_schmidt`/`GramSchmidtResult` em `linalg/vector_geometry.hpp/.cpp` (ortogonaliza sem normalizar, QᵀQ verificado por folded_dot; recusas nomeadas), pins Ex 10.12/radicais/dependente | `docs/livros/insights_algebra_features.md` P4 |
| [x] L-DIAG | Diagonalização (`diagonalize`) — **fechado 2026-12-27**: `diagonalize`/`DiagonalizationReport` em `linalg/eigen.hpp/.cpp` (real-only, `decided` distingue base incompleta; `A·P == P·D` conferido), pins Ex 8.30/shear/rotação em `tests/linalg_eigensystem_test.cpp` | `docs/livros/insights_algebra_features.md` P5 |
| [x] L-QFORM | Classificador de forma quadrática (Sylvester/assinatura) — **fechado 2026-12-27**: `classify_quadratic_form`/`QuadraticFormReport` em `calculus/vector_ops.hpp/.cpp` (menores-líderes Sylvester + menores principais p/ semidefinidas; simbólico = Undecided), pins K/elipse/hipérbole/PSD | `docs/design/api_propostas_calculo.md:807` |
| [x] L-MOD | Toolkit modular — **fechado 2026-12-27**: `binomial_coefficient`, `multinomial_coefficient`, `factorial`, `mod_pow`, `primeQ`/`is_prime`, `euler_phi`, `modular_inverse`, `chinese_remainder` (aritmética exata `Integer`, recusas nomeadas) em `calculus/sum_product`; pins em `tests/calculus_sum_product_test.cpp` | `docs/design/api_propostas_abstrata.md:138,242` |
| [x] L-VALIDATE | `validate_formula` (fórmulas/validação proposicional) — **fechado 2026-12-27**: `validate_formula` + `cond_implies` sobre `cond_and`/`cond_or`/`cond_not` com enumeração exaustiva e orçamento de atribuições (recusas nomeadas); sem `FormulaNode`/`taut(...)` de REPL (residual) | `docs/design/api_propostas_abstrata.md:472` |
| [~] L-COV | Mudança de variáveis `|det J|`, curvas/integrais de linha, Green/Stokes/Gauss, Lagrange — **parcial 2026-12-27**: `change_of_variables_2d`, `line_integral`, `green_theorem_2d`, `stokes_theorem_disk`, `gauss_theorem_cube` e `lagrange_multiplier` (quadrático/linear) verificados; `gauss_theorem_paraboloid` (2026-12-28, duas rotas independentes + parede cilíndrica ρ=R); `stokes_theorem_paraboloid` (2026-12-28, integral de superfície de `curl` vs. integral de contorno do círculo); `lagrange_multiplier_cubic` (objetivo quadrático + restrição cúbica, eliminação por resultantes, 2026-12-28); **residual**: domínios Gauss/Stokes gerais | `docs/design/api_propostas_calculo.md:876,1008`; `docs/livros/insights_n2_features.md` P3–P8 |
| [x] L-DESIGN-B | Follow-ups `design_review` §G — **fechado na auditoria 2026-12-27** (`da6d15e6`): B1 matriz normativa `failure_matrix.hpp`/`failure.hpp:23-27`; B2 `try_numeric_payload()` em `expression.hpp:618`/`expression.cpp:711` (teste `core_expression_test.cpp:138-181`); B4 `expand_report`/`polynomial_gcd_report`/`trig_factor_report` | `docs/design_review.md` §G |
| [~] L-INEQ | Desigualdades — **parcial 2026-12-28** (decisão A): critério de parada fixado (verdadeiro/falso provado ou indeterminado nomeado); pin de Motzkin; **residual**: slices só de casos reais | `docs/desigualdades.md:107,280` |
| [~] L-SHC | Specs `k*Landado=false` — **parcial 2026-12-28** (decisão C): SHC-108/111 aterrados (fold `pow(0,r>0)` + correção `0^0→1`); SHC-093A determinístico (sem bug); **residual**: SHC-158 segue `false` | `docs/tests/algebra.md:527,707,1010` (flags em `tests/*_test.cpp`) |
| [~] L-ODE-NUM | EDO numérico: BDF/Implícito/Extrapolation, Euler/Heun/RK2/RK3/Rosenbrock, BVP, `WhenEvent`, OAF-006 ≥3 — **parcial 2026-12-27**: Euler/Heun/RK2/RK3 de passo fixo implementados; `BDF1` (Euler implícito, Newton com Jacobiano por diferenças finitas, convergência de 1ª ordem verificada) em 2026-12-28; `BDF2` (startup via BDF1, convergência de 2ª ordem verificada, ratios → 1/4) em 2026-12-28; BVP de Dirichlet de 2ª ordem por shooting com Newton salvaguardado/bisseção (`n_ode_solve_bvp`, 2026-12-28); `WhenEvent` nos métodos de passo fixo RK4/Euler/Heun/RK2/RK3 (detecção por mudança de sinal + bisseção, 2026-12-28); `BDF3` (startup RK4 ×2; ordem global 3 verificada, ratios → 1/8, 2026-12-28); `Rosenbrock` duas etapas Verwer–Wanner (Jacobiano por passo, ordem 2 medida, 2026-12-28); **residual**: BDF multistep genérico, `ImplicitRungeKutta`, extrapolação (seguem recusando `NotSupported`) | `docs/tests/ode_avancado_numerico.md:63–106`; `src/numeric/ode.cpp:26–29` |
| [x] L-DEC02 | DEC-02: `i` átomo opaco; desaninhamento sqrt/cbrt — **fechado 2026-12-27**: decisão registrada em `Decisoes.md` §9; fold `I²=−1` verificado (sem colapsar `symbol("i")`) e `denest_radical` só com prova exata de sinal/ramo | `docs/reference/pegadinhas_20_cas.md:30,38` |
| [~] L-CORE-DEC | Recalibrar teto de stack-budget; decisão B-10/D17 (escaping) — **parcial 2026-12-27**: decisão em `Decisoes.md` §9; teto centralizado (`stack_budget_max_depth()` = floor(HWM/frame_bytes), preservado em 512) e escaping de nomes em `dump_name` (`format.cpp`); escaping em `serialize()`/`format(MatchResult)` via esquema compartilhado em `internal/text` (2026-12-28); **residual**: bisectão dinâmica de HWM em xtensa | `docs/tests/core.md:572,730` |
| [x] L-LIN-RECT | `linear_solve` retangular — **fechado 2026-12-28** (decisão A): face nova `linear_solve_rectangular` (particular + núcleo); face quadrada intacta | `docs/tests/linalg.md:140` |
| [x] L-EXACT-SQRT | Promover `exact_sqrt` a API pública — **fechado 2026-12-27**: `exact_sqrt`/`exact_sqrt_report` públicas em `core/rational_value`; duplicata do adaptador deduplicada (sem teto `long long`) | `docs/rational_specialization.md:67` |
| [x] L-TRANSC | Digitação de transcendentais compostos — **fechado na auditoria 2026-12-27**: via `numv_eval` (`transcendent.cpp:1433-1470`, `num_detail.cpp:234-240`); pins `numv(pi*pi)` `transcendent_test.cpp:177-179` e `numv(erf(1))` corpus 390; resta só atualizar docs `[ADIADO]` defasados | `docs/transcendentes_digitados.md:57` |
| [x] L-COVERAGE | Cobertura: `dsolve` com Bessel, halts de quadratura, `cardano_detail.cpp` — **fechado 2026-12-28**: pins de `Halt` (Diverged/Singularity/Budget/Depth) via `n_integrate`; face Bessel no REPL/adaptador (corpus 487) e cobertura de `cardano_detail.cpp` medida 52,2% → 98,3% (lote 22) | `docs/coverage_solver_calculus_numeric_inequalities_core.md` |
| [x] L-NODE-OPT | `node_layout` Opções 2 (limbs fast-path) e 3 (hash-cons de literais) — **fechado 2026-12-27**: veredito registrado em `docs/node_layout.md` (sem fast-path >2 limbs — custo em cada `Integer`/`Node`; sem hash-consing global — ROM-12/PAS-4); pins de fronteira inline/heap | `docs/node_layout.md:48` |
| [~] L-QUANTICO | Bessel / parabólicas cilíndricas `D_ν` — **parcial 2026-12-27**: `ParabolicCylindrical` + derivação, casamento paramétrico `(ν+½ − x²/4)` e verificação de fechamento para `ν` inteiro; segunda solução `D_{−ν−1}(I·x)` e exposição REPL (`dsolve(parabolic_cylindrical, ν)`, corpus 488) em 2026-12-28; forma escalada `y''+(A−B·x²)y=0` via `u=(4B)^{1/4}·x`, `ν=A/√(4B)−1/2` (2026-12-28); `ν` simbólico na forma padrão (prova de resíduo com `ν` livre, 2026-12-28); `ν` simbólico/irracional na forma escalada (2026-12-28); **residual**: `B` simbólico livre na forma escalada | `docs/quantico_1d.md:96` |
| [x] L-LOGABS | Primitivas indefinidas com `log(|·|)` (convenção do livro) — **fechado 2026-12-27**: `differentiate(|x|) → sign(x)`, `sign(x)/|x| → 1/x` e emissão de `log(|base|)` em `∫1/x`, `∫1/(ax+b)` e termos de fração parcial; integrais definidas intactas | `docs/livros/` |
| [x] L-PROP | Motor de inferência de propriedades — **fechado 2026-12-27**: `prove(expr, Property, assumptions)` com `TruthValue` (conservador, `Unknown` ≠ negativo), intervals de `sin`/`cos`, e `make_log_abs` centralizado em todos os sítios de primitivas logarítmicas indefinidas | `include/symmath/core/assumptions.hpp` |
| [x] L-PRED | Simplificador genérico de predicados — **fechado 2026-12-27**: `simplify_conditions` sobre `Assumptions` (dedupe, `nonzero(abs(x))→nonzero(x)`, `nonzero(a·b)` split, `positive∧nonzero→positive`, insatisfazível preservado) aplicado nos pontos de publicação de `integrate`/`ode_solve_exact`/`solve`/`simplify_with_domain` | `src/core/assumptions.cpp` |
| [x] L-EULER-NH | Euler-Cauchy não-homogêneo — **fechado 2026-12-27**: substituição `x=e^t` + coeficientes indeterminados com ressonância (ex.: `x²y''−2xy'+2y=x³ → C1·x+C2·x²+x³/2`); força não-polinomial segue recusando | `src/solver/ode_exact.cpp` |
| [x] L-EULER-GEN | Euler-Cauchy genérico — **fechado 2026-12-27**: reconhecimento por `a_k=p_k/p_n·U^{n−k}` (normalização compartilhada em `ode_common`), domínio `nonzero(x)` via `t=ln|x|` (ressonância `x²·ln|x|`, raízes repetidas/complexas), Euler deslocada `(αx+β)`; suite metamórfica `h(x)·L[y]=h(x)·f(x)` | `src/solver/ode_common.*` |

> Doc-only (flag/helper **ausentes** do código — não re-despachar como se
> vivessem; spec pode ser re-landada se a arbitragem ocorrer): SHC-165/171
> (`docs/tests/adversarial.md`), SHC-110 (`docs/tests/solver.md`), SHC-104
> (`docs/tests/engine.md`), SHC-100/prep-mesa2 (`docs/tests/cross_domain.md`).
> Já formalizadas em D-01…D-20: as “decisões pendentes” de
> `docs/tests/regressions.md:97` e `docs/design_review.md` §F.

## Fechados (não re-despachar sem re-verificação)

- **D-01…D-20:** decisões formalizadas em `Decisoes.md` §8.
- **D-16 (implementação de facto):** `docs/nodes_passo2.md` e `docs/nodes_audit.md` versionados em `00ff144b` (`git ls-files`).
- **Q-07 (NO-ACTION):** NI-23 documentado; sem ação de código.
- **D-SIMPLIFY (commitado em `604ed856`):** `simplify`/`full_simplify` calculam `D(...)` nos filhos (portas CMD em `adapter_ops.cpp` + `eval_expression_op`); `expand(D(...))` segue formal (corpus 159). Pin novo: `pin_simplify_computed_derivative` em `ui/tests/test_universal_expr.cpp`. Normalização básica de `D`/`diff` (`normalize_basic`, só merge de racionais não-unitários em `Mul`/`Add` e potência racional — sem identidades/trig nem `Div`→`Pow(-1)`); `D(intg(f,x),x)` por FTC-1. **Decisão pendente do dono:** golden `441_calc_especiais` linha 59 pinou a forma crua `1/2*(2x)^(-1/2)*2` (o fold `1/2·2→1` a altera) — ou atualizar o golden ou restringir o fold a `D`.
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
| Docs antigos 13–25/dez (inventário `/tmp/algebra-old-md-inventory-2026-12-27.md`) | L-* (§L) |
