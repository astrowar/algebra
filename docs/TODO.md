# TODO universal do SymMath — fonte única

Política (registrada em docs/mission_rules.md): todo trabalho pendente é registrado AQUI.
Não criar novos marcadores `TODO(...)` inline no código — no máximo um ponteiro
`"ver docs/TODO.md <ID>"` onde o contexto local exigir. Itens concluídos são removidos
deste arquivo (o histórico vive no git log e nos relatórios de missão).

Status: `PENDENTE` = gap real não coberto · `EM ANDAMENTO` = missão ativa · `AGUARDA-DECISÃO`
= depende de decisão registrada na seção DEC· `POR-DESIGN` = contrato intencional (não é dívida).

---

## INT — Integração simbólica (fonte: integracao_roadmap.md, residual_inventory.md, parametric_audit.md)

**MÉTRICA DA AMOSTRA G&R — ÚLTIMA MEDIDA REAL REGISTRADA: 79/89 (88%)**, medida por `tools/gr_probe.exe tools/gr_sample.tsv` contra `build-f3/libsymmath.a` pós-INT-01 (`2bf3869`), registrada na fila canônica em `8ad6f23`; trig-powers 14/14, inverse-trig 5/6, quadratic 6/7, trig-exp 5/6, trig-rational 2/4. Meta da casa ≥80% ALCANÇADA E EXCEDIDA. Rotulagem de higiene obrigatória: esta medida é PRÉ-lotes posteriores (TRG-04 `7cb0773`, CPL-07 `75dafb1`, NUM-03 `ae7b030`, COR-02 `4ce016c`, ALG-BUDGET `21b3463`) e portanto vale como "incremental-suposto" para eles até re-medição — nenhum deles toca o pipeline de integração exceto ALG-BUDGET (que protege ef::factorize sem alterar forma produzida), então espera-se neutro mas NÃO está re-médido. SR-14 permanece MISSING na amostra apenas por ROTEAMENTO (split_reciprocal só aceita Pow(base,−1); motor pronto desde `84af878`). Próxima re-medição agendada quando abrir ciclo de roadmap.

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| INT-01 | Retails da fila U7 — ENTREGUE em `2bf3869`: classificação LIATE "Radicate" (genérica sobre expoente racional não-inteiro de qualquer base) fecha **SR-86** G&R 2.837-1 = x−√(1−x²)·arcsin(x); piragórica circular tan²→cos⁻²−1 + row_sech_squared estendida para base Cos fecha **SR-61** G&R 2.527-3 = tan(x)−x; flip documentado do pin :1454 (ausência DEC-11A → provado COM guard de fabricação vivo). Métrica REAL medida por três caminhos independentes: **79/89 (88%)**, trig-powers 14/14, inverse-trig 5/6 (`8ad6f23` gravou na fila canônica). Ausências honestas: ∫tan³x (peel ímpar só cobre Sin/Cos/Sinh/Cosh), tan²≢sec²−1 no equivalent() público (contrato DEC-06 intacto), SR-70 eˣ·sen²x (normalizador ângulo-duplo global quebraria recorrências U5 — candidata própria registrada). Gr_sample NÃO tem coluna de status: RESOLVED/MISSING é computado por tools/gr_probe.cpp | tools/gr_probe.exe vs build-f3 pós-lote; residual_inventory.md 'MEDIDO REAL pós-U7' | CONCLUÍDO |
| INT-02 | Múltiplas quadráticas IRREDUTÍVEIS simultâneas em parciais (hoje só UMA com √(4AC−B²) racional — G&R 2.103-5) | integ_detail.cpp plan_proper_rational; commit `765fec2` | CONCLUÍDO |
| INT-03 | Potências p≥2 de quadrática no denominador (parciais com multiplicidade em fator irreduzível) — EM ANDAMENTO: estrutura preparada pelo INT-02 (`simple_roots_in_u` recusa raiz repetida正是 a fronteira); alvo mínimo SR-14 `1/((x²+4x+5)²)`; gap pré-existente documentado: arctan(−x)/normalização de sinal G&R 2.143-5 — ENTREGUE em `84af878`: motor de multiplicidade p≥2 por recorrência derivada do fator + fix de sonoridade na rama legada de fold_sum (acumulação de multiplicidade); forma enrutable 1/(q·q) fecha SR-14 medido; ausência honesta pinada para Pow(q,−2) pelado (roteamento = dono externo) | integ_detail cover_up; INT-02 handoff; residual_inventory SR-14; commit `84af878` | CONCLUÍDO |
| INT-05 | Substituição de WEIERSTRASS para racionais de sen/cos (SR-66/67) — framework novo de substituição simbólica; sessão dedicada | residual_inventory.md classe ESFORÇO-alto | AGUARDA-ESCOPO |

| INT-08 | L6-COMPLETA: recorrências trig/hiperbólicas restantes + sub-stituições combinadas (amostra já em 85% ≥ meta 80%; isto é extensão além da meta) | gr_sample / notes_unit7_design | PENDENTE (baixa prioridade pós-meta) |
| INT-09 | L10 Euler/substituições algébricas racionais — ENCERRADO COMO EXPLORAÇÃO MEDIDA: a classe está COBERTA na amostra pelo machinery U2/U3/U6 + row_power/row_sqrt_quadratic (torres/leis de expoentes, expoente racional afim, potências puras de radical, raízes quadráticas em denominador incluindo dx/√(4+x²) vizinho direto do SR-33; algebraic-sqrt 9-resolvidos de 11) e NÃO existe fatia nó-local sound entre as pendências — todas exigem framework de substituição simbólica com jacobiano EM EXPRESSÃO. Entregue: goldens de AUSÊNCIA HONESTA da família racionalizadora u=√x (SR-29/G&R 2.211 ∫dx/((1+x)√x) + vizinhas 2.21x) pinando contrato atual com dono apontado + CONTROLE POSITIVO de fronteira provando que pow(x,−3/2) fecha sem substituição (ausência é de RACIONALIZAÇÃO, não de expoente fracionário). Gaps com donos vigentes: INT-05/N2·SR-29 (subst+jacobiano), INT-11·SR-33/SR-85 (IBP/Hermite para potencias positivas de √Q), INT-12·Euler/multi-radical, elípticas SR-87/88/89 FORA permanente por Liouville | roadmap #10; gr_sample 79/89 SEM FLIPS medido antes/depois | CONCLUÍDO (exploração; zero código de integração novo por arbitragem) |
| INT-11 | Candidatos de esforço-médio da amostra G&R (pós-meta): precedências baratas SR-27/SR-86; recorrências sobre quadrática/√Q SR-14/SR-33; substituição racionalizadora u=√x (família 2.21x) SR-29 | docs/residual_inventory.md classe ESFORÇO-médio | PENDENTE |

## ALG — Álgebra estrutural

| ID | Item | Origem | Status |
|----|------|--------|--------|

| INT-12 | Normalização MULTI-RADICAL: duas bases sqrt distintas no mesmo denominador (gap nomeado nas notas U6; ex.: 1/(√(1+x)·(1+x)) e formas Hermite-parciais com radicais) | docs/archive/notes_unit6_design.md linha 44-46 | PENDENTE |
| ALG-05 | `polynomial_quotient/remainder` paramétricos: divide_full gateia com poly_univariate_in ("só x aparece") e devolve null até em divisão exata (x²−a²)/(x−a); machinery de canon já suporta átomos livres (prova: gcd ALG-02) — relaxar o gate exige cuidado c/ semântica compartilhada | verificação ALG-04; commit `0b6d459` | CONCLUÍDO |

## TRG — Trigonométricas/inversas/especiais

| ID | Item | Origem | Status |
|----|------|--------|--------|
| TRG-02 | Ramos de inversas sob hypotheses de intervalo + BranchLimited real — ENTREGUE por DEC-04=B (`16a3444`): intervalos principais ABERTOS via Greater/Less; endpoints fechados seguem gap declarado; TRG-03 (π/valores especiais) continua pendente | INVERSE_TRIG_VALIDATION.md; decisiones.md DEC-04 | CONCLUÍDO (DEC-04=B) |
| TRG-03 | Valores especiais π-opaco — ENTREGUE em `a955f3e` (sub-lote A da fila Solve Engine F1+F2, coordenada pelo lead solver-engine-run): tabela estrutural sen/cos/tan nos quartos com aritmética de Constant SEM valor fabricado e AUSÊNCIA HONESTA nos polos e fora-da-tabela; +85/+4 trig_identities + 67 goldens; include/ intacto; ctest FULL 37/37 nos dois ambientes; fl rc=0 sem --update. Fecha o gap documentado no relatório transcendentes | relatório transcendentes; commit `a955f3e` | CONCLUÍDO |
| TRG-04 | `trig_factor` real — ENTREGUE: fatoração AlgéBRICA de anel sobre átomos trig (gate has_trig_surface → ef::normalize → monomial_content GCD coordenado-a-coordenado → strip_monomial → ef::factorize); CAPACIDADE NOVA `monomial_content` (não existia nem em factor()); contraste pinado sin²−cos² sai como PRODUTO de anel, NÂO como −cos(2x) nesta porta; regressão provada por zero-deleção (+206/−0) | relatório transcendentes; arbitragem A/B do orquestrador | CONCLUÍDO |
| TRG-04b (`trig_factor_aggressive`) | Extensão ADITIVA reservada: regras inversas de ângulo-duplo incondicionais sobre o MESMO pipeline de fatoração (cos²−sen²→cos(2x); 1−cos(2x)→2sen²x; s·c→½sen(2x)). Custe baixo-médio sem infra nova, benefício = formas compactas. REJEITADA na primeira onda por criar PORTA DUPLA para identidade já establishhed em simplify/trig_reduce (drift futuro + bytes embarcados) — precisa decisão humana ou coordenação explícita com a porta de colapso antes de codar | arbitragem TRG-04 (revisor + orquestrador); comentário de fronteira em src/algebra/trigonometric.cpp ~:355-362 | AGUARDA-DECISÃO (extensão aditiva registrada) |

## SLD — Solver/álgebra linear

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SLD-01 | eigen ≥3 via charpoly geral + Cardano — EM REVISÃO: charpoly Lagrange/Bareiss → deflação Ruffini → resíduos cardano_detail (bicustrata/Ferrari); publicação só com prova dupla (p(λ)≡0 por canonicalização modular s²=disc + multiplicidade por divisão exata pelo polinômio mínimo; DESVIO motivado do "teste de derivadas" — não é sound com átomos opacos). STURM registrado como gap formal (casa com SLD-03/RootOf grau≥5) | conformance #8; linalg_test pins; commit `a5ee9d4` | CONCLUÍDO |
| SLD-03 | RootOf coerente end-to-end — ENTREGUE em `dfc3d4a`: root_object_set armazena o MÔNICO CANÔNICO (normalize_monic ×(1/líder) exato em ℚ/Bareiss) com dedup de famílias escaladas PROVADO (2x⁵−2x−2 ≡ x⁵−x−1); índice k = enumeração formal 0..grau−1 determinística com ATRIBUIÇÃO SEMÂNTICA declarada gap até isolamento/STURM (nunca overclaim); parts internas root_of_parts/root_of_degree/rational_residual_status (Horner exato)/compare_root_of_families — ZERO símbolos públicos novos; certify_polynomial_structure prova irreducibilidade (graus 2–3 por argumento de grau; quártico por escalonamento LCM+Gauss + busca EXAUSTIVA com as três relações completas; teto ⇒ Capped honesto; grau≥5 UnprovenAtThisDegree sem suprimir emissão); redutível publica raízes NUNCA RootOf; regressão provada por zero-deleção (184 inserções, 0 remoções). Gaps remanescentes: impressão polar/arg = CPL-03; ordenação real/isolamento = STURM; famílias periódicas = solver-engine Bloco 2 | conformance #8; commit `dfc3d4a` | CONCLUÍDO |
| SLD-04 | Tag de origem na ponte Matrix↔Expression + encoding 0×0 (gap F9) — a fase 2 da DEC-05 entregou MAT-03, mas a tag F9 exige REPRESENTAÇÃO no nó e foi ADIADA pelo usuário para DES-01/LONG-03; replace_part/Index tipado segue adiado junto | module_interaction_findings F9; decisiones.md DEC-05 (nota transversal) | AGUARDA-DECISÃO (F9→DES-01) |
| SLD-05 | Sistemas lineares multi-incógnita NÃO-racionais (símbolos livres nas entradas de rat_detail) | parametric_audit.md matmul/linear | PENDENTE |

## MAT — Matrizes/álgebra linear (fonte: src/linalg/*.cpp escopos fechados)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| MAT-01 | LP com VARIÁVEIS LIMITADAS (`VariableBounds`) — ENTREGUE em `4e79e2d`: substituição bounded-variable no driver (shift x=l+y, linha AtMost para ub, split p−q coberto por Bland), lp_detail permanece agnóstico; certificados Farkas-type/ray sonoros; pin api_shape ~l.1904 virou Infeasible PROVADO com contradição exata documentada | lp_detail.hpp contrato de escopo; decisiones/relatório MAT-01 | CONCLUÍDO (advisory pendente: merge de bounds duplicados usuário→INTERSEÇÃO na próxima janela) |
| MAT-02 | LP com coeficientes racionais-em-expressões-simbólicas — ENTREGUE em `888765e`: certificado Farkas-racional por rowspace das igualdades + guarda conservadora `sound_parametric_key` (chave vazia ou UM átomo expoente 1; motivo posicional-slot) + adversarial A5/A5b repro `min x·y s.a. x==3`; símbolos em constraints/rhs/bounds seguem NotSupported (R1) | linear_programming.cpp; decisiones/relatório MAT-02 | CONCLUÍDO |
| MAT-03 | Inversa PARAMÉTRICA com ConditionallyInvertible PROVADO (`5667a53`): det por cofatores sobre o kernel canônico; prova entrada-a-entrada δ_ik ⇒ Nonzero(det) characteriza exatamente o domínio; det≡0 ⇒ Singular provado; sem símbolo público novo | solve.cpp:350; decisiones.md DEC-05 fase 2 | CONCLUÍDO |
| MAT-04 | Eliminação/LU com PIVÔ SIMBÓLIKO decidível: linear_solve/lu_factor/row_reduce exigem pivô racional exato hoje (NotSupported estruturado) | solve.cpp:271,287 | PENDENTE |
| MAT-06 | Tag de origem List-solver vs List-matriz (encoding 0×0 adiado c/ DES-01; DEC-05=C fase 2) | module_interaction_findings F9 | EXECUTÁVEL na fase 2 de DEC-05(C) |
| MAT-07 | `matmul` sem canal FailureKind (design composicional registrado na auditoria) — reavaliar se um dia precisar de motivo estruturado | parametric_audit.md | POR-DESIGN |

Nota de posse: SLD-01 (eigen≥3+Sturm) e SLD-05 (entradas simbólicas em sistemas) são os itens
domínio-linear já listados na seção SLD; aqui cobrem o que ficou FORA dessa dupla.

## XDO — Domínios cruzados (fonte: docs/cross_domain_report.md)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| XDO-01 | Canal público de derivada vetor/List — entregue por N4=A: `derive_vector(Expression-List, var)` com `DerivativeVectorResult{derivatives, blocked_at, failure}` (canal escalar intacto) | cross_domain XD1d; decisiones.md N4 | CONCLUÍDO (N4=A) |
| XDO-02 | Canal público de limite componente a componente — entregue por N4=A: `limit_vector(list, point, assumptions, options)` reusando `LimitResult` por componente | cross_domain XD6a; decisiones.md N4 | CONCLUÍDO (N4=A) |
| XDO-06 | Canal genérico container-aware (OPCAO_B de N4): traversal público element-wise cobrindo List hoje e Matrix amanhã — depende da tag de origem F9/DES-01 para resolver a ambiguidade List-vs-Matrix; hoje Matrix segue loop do consumidor | decisiones.md N4 (contra da OPCAO_A); gap 1 do handoff N4=A | AGUARDA-DECISÃO (F9/DES-01) |
| XDO-03 | Motor pleno de bordas simbólicas em integrais DEFINIDAS (hoje `integrate_iterated` fecha estágios com borda externa simbólica como forma FORMAL ConditionalUnchecked; FTC plena exige ε-δ/engine de limites + verificação de convergência por faixa) | cross_domain XD4; integrate.cpp staged_bound_difference | PENDENTE |
| XDO-04 | Álgebra completa de séries compostas (reindexação de potências do ComposeSeries Wolfram); propagação atual é aproximada porém consistente pós-gr-X05 | series.cpp compose_series comentário de fase | PENDENTE (baixa prioridade) |
| XDO-05 | Unificação das representações de i: nó `Complex(0,k)` (solver/formatador) vs átomo `constant("i")` (saída canônica de complex_expand/conjugate) — duas formas coexistem para o mesmo número; unificar depende de equivalência em ℚ(i) | cross_domain report caso 3; casa com CPL-05/DEC-02 | POR-DESIGN (DEC-02=A adia; reabrir se requisito no dispositivo) |

Cross-referências (não duplicar): raízes complexas no caminho numérico → NUM-04; ilha aproximada
complexa → CPL-04/NUM-05; LP com entradas não-racionais/símbolo-livre → MAT-02; "objetivo com
integral dentro" só existe como RESULTADO de integrate (AST não tem nó Integral inerte — contrato
fixado por golden xd8).

## NUM — Numérico

| ID | Item | Origem | Status |
|----|------|--------|--------|
| NUM-01 | Trace da bisseção/nintegrate (sequência de intervalos/avaliações) ligando o record_trace declarado ao caminho real | NumericOptions.record_trace | EM ANDAMENTO (missão tracing-transversal, unidade NUMERIC em revisão) |
| NUM-02 | Somas infinitas aceleradas: Euler–Maclaurin/Wynn/AlternatingSigns com convergence_verified honesto | fila #10; sum.cpp | PENDENTE |
| NUM-03 | ODE — ENTREGUE em `ae7b030`: RK4 VETORIAL com sistemas acoplados de qualquer tamanho na forma canônica y_i'=g_i(x,y_1..y_n), pareamento equação↔unknown BIJETIVO por igualdade estrutural da cabeça da derivada (duas equações com a MESMA cabeça ⇒ NotSupported nomeado; determinismo C1 pela ordem DECLARADA de unknowns); include/ INTACTO (Interpolant.values já era vector<vector<>>); reúso integral provado contra blob HEAD. **Method-honesty**: method ∉ {Auto, ExplicitRungeKutta} ⇒ NotSupported (antes devolvia RK4 rotulado Adams/BDF = fingir integração); difference_order≠0 e accuracy_digits agora honrados; gaps documentados no front-matter para precision_digits/record_trace. Ordem>1 alcançada POR COMPOSIÇÃO (golden y''=−4y ⇒ cos(2)/−2sen(2) a 1e-7, derivação à mão independente). Gaps adiados: ordem>1 automática (sintaxe pública não expressa y'(a)), Adams/BDF/extrapolação (bootstrap + erro local honesto; F10 proíbe promover Estimated), restrições de otimização (rotação LP-sound cobriria só objetivos lineares e exigiria costurar numeric→linalg fora do orçamento de uma frente) | ode.cpp:12; commit `ae7b030` | CONCLUÍDO |
| NUM-05 | DEC-07=B em execução: conversor honesto `approximation_of(BoundedValue)` preservando BoundKind + FailureKind nos três contêineres + traps n_value(digits≤0); C (allow_approx default-off) só após avaliação com guardas ESP32 registradas | decisiones.md DEC-07 | EM ANDAMENTO (ordem 6) |

## CPL — Complexos (fontes: complex_analysis.md D1–D9)

| ID | Item | Classificação original | Status |
|----|------|------------------------|--------|
| CPL-01 (D1) | Prova de que partes de complex_number são reais (motor D11/D15) | GAP-FORMAL | PENDENTE |
| CPL-02 (D3) | Euler/De Moivre/ramos de log-arcsin complexos sob a política DEC-04=B (hypotheses de intervalo) | GAP-FORMAL | EXECUTÁVEL junto de TRG-02 |
| CPL-03 (D4) | `arg` + impressão polar (bloqueado por π+ramos) | GAP-FORMAL | PENDENTE (deps TRG-02/03) |
| CPL-04 (D5) | Ilha aproximada COMPLEXA (Numeric com parte imaginária; D29) | GAP-FORMAL | PENDENTE |
| CPL-05 (D6) | equivalent()/poly_canon com ℚ(i) — DEC-02=A mantém átomo opaco: fechado POR-DESIGN até requisito no dispositivo (reabrir via DEC-02=B) | decisiones.md | POR-DESIGN (adiado por escolha) |
| CPL-06 (D7/D8) | Limites em direction Complex + predicado domínio Complex em Assumptions | GAP-FORMAL | PENDENTE |
| CPL-07 (D9) | Parser de literal complexo — FECHADO COM EVIDÊNCIA em `75dafb1` SEM construir parser: a AST não carrega strings (contrato expression.hpp:7-9); grep parse/parser/from_string/to_ast = ZERO símbolos; fn_kind_of(std::string_view) é ponte nome→enumerador, não leitor; único parser do repo está FORA do build (tools/gr_probe.cpp:33). Entregue: 14 checks de AUSÊNCIA honesta em core_format_test.cpp definindo a RECUSA a preservar quando parser existir + fix de sonoridade adjacente (denominador da parte imaginária racional negativa agora impresso: "1/2-3/4i", antes lossy "1/2-3i"). O ITEM EM SI vira dependência formal de DES/parser com decisão de usuário sobre a fronteira textual (reconcilia com D-complex-9 sem duplicar entrada) | GAP-FORMAL barata; commit `75dafb1`; complex_analysis.md:230 | CONCLUÍDO (gap-parser fica como DES) |
| CPL-08 (Ex3.1.4-b) | **Motor de limites — esmagamento sen(ax)/x → a** (indeterminação 0/0 resolvida por fator principal; hoje ausência honesta pinada): follow-up da onda Ex3.1.4, irmão do machinery fold_sum/N3 INT-04 + BigO já existentes em calc_detail | docs/reference/pegadinhas_limites_314.md §Ex3.1.4-b; lote `fd86277` | PENDENTE (follow-up não urgente) |
| CPL-09 (Ex3.1.4-c/d/e) | **Família exp-log de limites**: 1^∞ simbólico e^z; (e^{ax}−1)/x → a; e^{−ax}·x^p → 0 — todos pinados hoje como ausências honestas no comportamento medido do motor; exigem regra genérica de forma-exponencial (proibido lookup de fórmula famosa) com prova por oráculo/verificação independente à mão | docs/reference/pegadinhas_limites_314.md §Ex3.1.4-c/d/e; lote `fd86277` | PENDENTE (follow-up não urgente) |
| CPL-10 (Ex3.1.4-f) | **∞−∞ ordem-2 via expansão assintótica**: diferença de dois termos que divergem exige série assintótica para isolar o termo dominante restante — casa tematicamente com o irmão fold_sum/N3 INT-04 e BigO/truncate_to_order já existentes; mais caro que CPL-08/09, por isso última da faixa | docs/reference/pegadinhas_limites_314.md §Ex3.1.4-f; lote `fd86277` | PENDENTE (follow-up não urgente) |

## CONV — Suíte de conformidade "100 expressões" (pedido do usuário 2026-12-13)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| CONV-100b | Casos [R] (83–92) com domínio via `rational_equivalent` (DEC-01=B já ENTREGUE em d5ffeea — desbloqueado): golden por expressão citando condição Nonzero publicada | provas_100 §Cap.8 + DEC-01 | EXECUTÁVEL (destravado) |
| CONV-100c | Casos [√] (93–100): regras de radicais √n·√n=n + hipóteses x≥0 via canal DEC-05(C); 8^(2/3)=4 via fold_exact | provas_100 §Cap.9 + DEC-05 | BLOQUEADO por DEC-05(fase) |

## CONV-20 — Pegadinhas de soundness (pedido do usuário 2026-12-13)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| CONV-20b | Itens 11–14 (ramos): golden documentado do contrato atual + reavaliar quando DEC-04(B) executar  (mesmo lote) | BLOQUEADO por DEC-04 |
| CONV-20d | Pegadinha #9 (`2^3^2 == 512`) — FECHADA: fold de literais aninhados com expoente avaliável + correção de soundness durante auditoria (try_rational obrigatório; torres de 3+ níveis voltam a ausência honesta) | pegadinhas_20_cas.md #9; commit `3cfc55f` | CONCLUÍDO |

Concluídos nesta campanha (histórico vive no git log): **CONV-100a** (82/82 positivos [P]/[Q]
provados + 6 controles negativos; causa-raiz #19/#23/#82 fechada no canonical-kernel — `296b073`),
**CONV-20a** (20 pegadinhas com medição bidirecional: ZERO violação de soundness remanescente),
**CONV-20c** (item #20 medido host E build-embed `-DSYMMATH_NO_EXCEPTIONS`: sem divergência de
largura de inteiro) e **CONV-40a** (70 asserts D1–D20/L1–L20 + correção de soundness em
`limit_detail::eval_pow` — `f111610`).

## GAP-DEC — Achados que precisam de decisão formal do usuário

| ID | Item | Evidência | Status |
|----|------|-----------|--------|
| GAP-01 | Política de `0^0` / expoente zero simbólico — DECIDIDO E ENTREGUE: **DEC-09 = OPCAO_A** (commit `4cc3b5c`). Gate em `poly_pow` exige `has_nonzero(base)` quando expoente==0 ∧ base tem símbolo livre ⇒ ausência honesta sem hypothesis; literais intactos e `0^0` segue recusado (coerência EQU-002). Condição "medir antes" SATISFEITA: 4 goldens (todos pins do próprio GAP-01) e ZERO consumidores estratégicos, porque `diff_detail::tidy` dobra `pow(_,0)` sintaticamente antes do kernel. Gap remanescente registrado: `simplify(x^0, hyp)` ainda não colapsa pois `collect_canonical_transformation` fixa Assumptions vazias (canal DEC-05 fase 2) | pegadinhas_20_cas.md #18; decisiones.md §DEC-09; commit `4cc3b5c` | CONCLUÍDO |
| GAP-02 | Reusar raíz exata (`solver_detail::exact_sqrt`) dentro do canonical-kernel exige decidir direção de dependência (core não pode descer para solver); pré-requisito de CONV-100c (√n·√n=n) e pegadinhas #4/#5 | src/solver/solve_detail.cpp:33 vs src/internal/poly_canon.cpp:253 | AGUARDA-DECISÃO (design) |
| DEC-10-C | Limites unilaterais de ramos — ENTREGUE na opção **C (Adequada-para-ESP32)**: golden pin rotulado "[CONVENÇÃO TEMPORÁRIA DEC-10=C — muda quando DEC-04/A chega]" + nota KnownLimitation no header citando limit_detail.cpp:409/eval_pow:63 + cenário `dec10-convencao-temporaria-bilateral-ramo`; SEM mudança de comportamento. Racional registrado pelo usuário: A é agendada-AFTER junto com a onda DEC-04=B, porque C dá zero flash e preserva determinismo enquanto documenta a convenção. VARREDURA DE CONSUMIDORES FEITA (evidência da coordenação via grep): integrate.cpp NÃO chama limit() em nenhum caminho (bordas simbólicas = NotSupported l.1228/1252, gap XDO-03) e o único caller de limit( no src é limit.cpp ⇒ API pública pura; o Exists 0 bilateral NÃO propaga para consumidor interno). Escopo encerrado aqui: NÃO implementar A | decisiones.md §DEC-10 (CAL-002); include/symmath/calculus/limit.hpp + tests/modules/calculus_derivative_limit_test.cpp | CONCLUÍDO (`8f7b975`; opção A agendada-after junto da onda DEC-04=B) |
| DEC-11-A | Condições de domínio em ∫tan — ENTREGUE em `c9c48e7`: `collect_poles` generalizado por DECOMPOSICÃO definicional (tan→cos; recíproco tan→**sin** pós-auditoria fechando a lacuna x=π; log→argumento; recíprocos genuínos de Sin/Cos/Sinh) + `peel_power_base` cobrindo 1/√x + gate de variável anti-ruído; 5 vizinhos obrigatórios pinados + oráculo provando ∫tan/cot; ausência≠fabricação (∫tan² segue Unevaluated). Adendo HY-01 no mesmo lote. Gaps: BranchLimited/positive(u) = DEC-04; conditions só acompañam primitiva resolvida (gap #3 superfícies) | decisiones.md §DEC-11 (CAL-003); commit `c9c48e7` | CONCLUÍDO |
| ORDEM DE DEPENDÊNCIA registrada pelo usuário | canal nonzero(x) da DEC-05 → DEC-09(A) → DEC-11(A); DEC-09(A) funciona só com Assumptions de entrada se DEC-05 ainda não estiver pronto (COR-05 fase 1 já entregue em `8be92b2`, MAT-03 fase 2 em `5667a53`) | decisiones.md DEC-09/10/11 | REGISTRADO |
| SZ-P1 (P-LTO) | Ativar `-flto` opt-in no perfil embarcado: x86 incremental −8 192 B; proxy xtensa −92 680 B/−48% (docs/lto_report.md §§1–2, controle corrigido sem LTO com gc-sections). Precisa decisão humana porque muda toolchain/linkagem e exige re-verificação de goldens numéricos + frames de pilha | docs/size_report.md §4; docs/lto_report.md | AGUARDA-DECISÃO HUMANA |
| SZ-P2 (P-ONDAS-S) | Onda S de tamanho: S1 dump/format ~3,2 KB no consumer mínimo (melhor ganho/risco restante), S2 clones Rational ~1,7 KB, S3 vector&lt;uint&gt; temporários ~0,76 KB; S4 structural_order exige prova prévia de equivalência canônica. Moram em core/format/equivalence/rational_value — fora dos lotes atuais da fila, por isso viraram proposta. **ATUALIZAÇÃO D3 (medida, ledger §6.7)**: S1 (dedup interno de core/format.cpp com helpers dump_labeled/dump_pair/copy_out+dump_assumption) foi ESCRITO, PINADO BYTE-IDÊNTICO antes/depois (probe tools/probe_format_pins.cpp + pin reexecutável docs/reference/size_format_pins_pre_s1.txt) e **REVERTIDO** porque o símblio SUBIU nos dois proxies (objeto format.cpp text COFF 3008→3152 = +144; ELF 3223→3482 = +259) com zero redução linkada — sob -Os o GCC já faz merge/tail-merge dos corpos idênticos e o boilerplate de chamada custa mais do que economiza. **S2 tem premissa obsoleta**: os 'clones do ctor Rational ×2 (~1,7 KB)' não existem mais no embedded_min atual (nm --size-sort no binário vinculado); sobreviventes são aritmética bignum ÚNICA (Integer::operator* 840, divmod 792, operator+ 644, shift_left_bits .part 304), cujo encolhimento exigiria reescrita do core numérico (§5.4 proíbe sem ganho medido prévio) ou trocaria semântica exata. Recomendação formal do canal dono: ENCERRAR a onda de sobreviventes — alavanca remanescente medida é P-LTO (−8 192 B x86 / −92 680 B xtensa incremental), decisão humana já na mesa. Lição registrada: candidatos de dedup se MEDIM antes de escrever. MEDIDA ADJACENTE registrada pelo ciclo CPL-07 (`75dafb1`): o fix de sonoridade no caminho S1 custa +32 B exatos no objeto (.text 9.152→9.184 em -O3 isolado, dupla medição independente dono+revisor) ANTES de gc-sections e delta LINKADO ZERO no consumer mínimo (dead-strip) — portanto sonoridade não cobra flash embarcado hoje. **STATUS DA ONDA: CONCLUÍDO-DADO — encerrada por MEDIÇÃO**: S1 demonstrado dominado pelo compilador (-Os já funde corpos idênticos; dedup manual SUBIU símbolo +144 COFF/+259 ELF com zero redução linkada) e S2 sem alvo (premissa obsoleta verificada por nm --size-sort no binário vinculado); alavanca remanescente real é P-LTO Fase 2 (SZ-P1, aguarda hardware físico do usuário). Lição registrada: medir candidatos de dedup ANTES de escrevê-los. Artefato preservado: tools/probe_format_pins.cpp + docs/reference/size_format_pins_pre_s1.txt (reexecutável) | docs/size_report.md §4, ledger §6.7 e §5.1 | CONCLUÍDO-DADO (onda encerrada por medição) |
| SZ-P3 (P-HEAP-C4 / P-PILHA) | Heap: ~80% das ~14k allocs/op são temporários bignum (Integer vector&lt;unsigned int&gt;) — exige design small-buffer/arena antes de qualquer patch. Pilha: pior-caso integrate_node ~32–42 KB host-comparativo ×16 níveis vs tasks FreeRTOS 3,5–8 KB ⇒ risco de crash ortogonal ao tamanho; sugerir high-water-mark | docs/size_report.md §4; size_ledger.md §5.1/§7 | AGUARDA-DESIGN (não é patch local) |

Nota de fechamento da campanha de tamanho: missão otimizacao-tamanho ENCERRADA formalmente (standby declarado, sem resíduo; entregável §9 = docs/size_report.md em `ccfff78`, ACEITAS 8f94d36/5853732, REJEITADAS C3/C5/C6 com motivo mensurado). Aditivo-only mantido durante toda a campanha: NENHUMA proposta exigiu mudança de superfície pública.

### Higiene de portões (gerência do orquestrador — REG-01)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| HY-01 | `tests/modules/calculus_integral_series_test.cpp:1429` `register_scenario_groups#0` 31 linhas = violação NOVA do ratchet. RESOLVIDA pelo adendo HY-01 do lote DEC-11A: função dividida em TRÊS helpers temáticos ≤15 (`register_scenario_groups_policies_gr` 15, `_levels` 12, `_tail` 4+apêndice) preservando a ordem EXATA statement-a-statement dos cenários (nota de aritmética: 31 statements não cabem em duas helpers ≤15). function_length rc=0 global; baseline intocado sem --update | tools/function_length.py --check; evidencia do dono + medição própria | CONCLUÍDO |
| HY-02 | `tests/api_shape_test.cpp` — corpo de `test_numeric_axis_declarations` (rotulado imprecisamente `cos_of_x#0` pelo checker) foi de fim-em-linha 1935→1939 (+4) por comentário adicionado no hunk do pin LP ~l.1904 do lote MAT-01; RESOLVIDO: dono comprimiu o comentário a 1 linha + check mesclado (bloco net −1 vs original), corpo volta exatamente à baseline 165 grandfathered e total de violações = 36 = baseline; symmath_api_test 621/621 nos dois builds sem regressão do assert Infeasible | diff do lote MAT-01 + medição própria + evidencia do dono | CONCLUÍDO |
| HY-03 | **Comando canônico do build-embed gravado em tools/ ou docs** — IMPLEMENTADO: header de `tools/embedded_size.sh` (escolha do mantenedor-docs; docs/reference/ não tem build_profiles.md e criar seria arquivo novo só para isso) com o comando exato dos quatro flags + a linha-âncora apontando para mission_rules §'Higiene de medição de bytes', que agora também cita a causa-raiz final (configure parcial, não incremental). Causa-raiz dos "~121 KB" identificada por DUAS evidências independentes (revisor: mesmo perfil configurado SEM os flags mede 121.870 B; mantenedor-docs: medição A/B via git archive sem NO_IO/EMBEDDED_FLAGS deu exatamente 121.870 B). NÃO era artefato stale nem WIP alheio — era CONFIGURE PARCIAL DE FLAGS. Com os quatro flags canônicos (`-DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_ALLOW_EXCEPTIONS=OFF -DSYMMATH_NO_IO=ON -DSYMMATH_EMBEDDED_FLAGS=ON`) a árvore atual mede 44.046 B exatos. Entregável: script/doc com o comando exato + regra de higiene já registrada em mission_rules §'Higiene de medição de bytes', para nenhuma sessão futura reintroduzir o falso-positivo de ~78 KB | medições convergentes do revisor e do mantenedor no ciclo INT-03 (`84af878`); implementado em `8ef4395` | CONCLUÍDO |
| SZ-P4 / DEPTH-N\* (**AGUARDA-DECISÃO HUMANA**) | Teto defensivo de profundidade da AST sob PERFIL CONTRATUAL: bisseção empírica fechou **N\* = 202** (201 falha em module_algebra_trig_structural; 202 passa TODOS os sete binários sob NO_EXCEPTIONS+NO_IO: api_shape, trig_structural, engine_rewriting, engine_runtime, cross_domain, wolfram_recipes, quartic_oscillator). Conta dos DOIS mecanismos separados com frames de ledger §8@`7c424ce`: construção iterativa NÃO aninha por nível (push_operand 144 B é frame único); DESTRUIÇÃO recursiva ~32–64 B/nível ⇒ N\*=202 custa **~6,5–13 KB de pilha ⇒ INCOMPATÍVEL com task FreeRTOS 3,5–4 KB e APERTADO numa task 8 KB**. OPÇÕES: **(a)** reduzir casos legítimos profundos da biblioteca; **(b)** aumentar task stack/margem do perfil contratual; **(c)** ITERATIVIZAR a destruição (~Expression sobre owned children), eliminando o mecanismo caro e permitindo teto muito menor (casa com DES-04/LONG-03 arena/nó compacto/traversal iterativo). Estado interino seguro na tree enquanto o DEC não sai: accessor ramo embarcado no teto auditado host=512 com comentário [PROVISÓRIO-TODO] citando N\*/conta/report; bridge + leitura-do-canal mantidos (node_build.cpp lê `internal::stack_budget_max_depth()`; core_expression_test lê `depth_ceiling()` do canal, sem número duplicado); helpers frame_bytes (144 esp / 224 host medido) e reserved_bytes pinados nos dois modos. NÃO se inventa meio-termo nem se committa teto que rejeite carga legítima | bisseção empírica do canal otimizador + dossier completo; ledger §8 sub-seção 'Bisseção COMPLETA' | AGUARDA-DECISÃO HUMANA |
| HY-04 | **Contratos de teste não podem duplicar manualmente números internos da library** — descoberta do ciclo CORE-DEPTH-ABORT: `tests/modules/core_expression_test.cpp:125` declarava-se "Espelho DOCUMENTADO da constante privada" e repetia o literal 512, gerando anomalia quando o dono bissectou candidatos pós-entrega (constante 128 na lib vs goldens exigindo 512 ⇒ dupla discordante + crash 0xc0000409 no módulo). ELIMINAÇÃO ESTRUTURAL no lote posterior de unificação: o teste passa a LER DIRETAMENTE `internal::stack_budget_max_depth()` (precedente amplo de testes incluindo headers de src/internal/*: poly_canon.hpp em algebra_simplify_rational/core_integrity, calc_detail.hpp em calculus_integral_series, cardano_detail.hpp em solver_solve) com assertions RELATIVAS ao canal. Regra para futuras frentes: pinar fronteira em termos do CANAL, nunca em literais que espelham constantes privadas | auditoria CORE-DEPTH-ABORT + preparação read-only do canal stack_budget | REGISTRADO (eliminação estrutural no lote de unificação) |
| HY-05 | **Artefato stale mid-edit gera fastfail silencioso e pode ser lido como defeito de lote alheio** — incidente documentado na varredura #18: `build-int09-def/module_solver_solve` falhava com exit 0xc0000409 SEM mensagem de assert (vector::operator[] out-of-range IMPRIME mensagem; silêncio = falha de carregamento/linkagem), timestamp do exe coincidente com janela de EDIÇÃO ativa do sub-lote fam-trig-c ⇒ objetos MIXED entre versões B/C do header/unidade (dispatcher renomeado sin_family_solution→trig_family_solution) = ODR mismatch → fastfail. REGRA: antes de atribuir falha a um lote ou abrir item formal, faça rebuild limpo DO ALVO nesse build-dir e recompare; só depois classifique. Evidência de resolução: rebuild dedicado PASS 4.02s + tripla confirmação (build-f3 PASS, build-int09-embed PASS, rebuild PASS) ⇒ origin/v2 `884773c` SONORO e WIP atual também; nenhum gate global bloqueado. Complementa §'Higiene de medição de bytes' (que cobre bytes stale) estendendo-a a FALHAS de teste stale | forense do lead solver-engine-run + medição do mantenedor-docs; ciclos `21f922f`/`884773c` | REGISTRADO (regra operacional adotada pela casa) |


## COR — Core/engine

| ID | Item | Origem | Status |
|----|------|--------|--------|
| COR-01 (=T04) | Cabeçalhos Symbolic emergindo da RewriteTable distinguíveis no casamento — EM ANDAMENTO: diagnóstico sondado (P1–P8 contra build-cor01-def) mostra a maioria JÁ distinguível por canais existentes (fn_identity vazio⇔não-vacío + fábricas is_custom_function/custom_function_name com recusa de nomes reservados; Identifier::operator== incluindo Origin ⇒ regras sob User nunca casam com gerados de mesmo texto, P3/P4/P4b) ⇒ lote é goldens de distinção conferida em conteúdo + comentários-documentales zero-comportamiento em definitions.cpp[.hpp]; separação verdadeira e canal head() viraram COR-01b/COR-01c | F2b; sonda P1–P8 do dono | EM ANDAMENTO |
| COR-01b (`subject_of` symbol↔function) | **Namespace único por design vs separação por kind**: `subject_of` descarta o NodeType, logo uma definição registrada para a FUNÇÃO f é consultada e chega a DISPARAR sobre o símbolo pelado f (sonda P1 medida: rewrite(symbol("f"), tabla_f) → 7), simétrico ao revés; mesmo canal de despacho para constantes catálogo pi/e/i homónimas. Guard prático hoje = aridade (símbolo tem 0 args, padrão f(x_) exige 1 ⇒ mismatch cai em recusa honesta). Separação VERDADEIRA exigiria guardar kind por entrada = mudança de semântica pública de with_rule(Identifier) ⇒ decisão humana + regen coordenado. Pin de guard de aridade entregue no lote COR-01 | sonda P1/P4b do dono COR-01; module_interaction_findings F2b/F11 | AGUARDA-DECISÃO HUMANA |
| COR-01c (canal head()) | `head(f(x))` devolve Functional nunca Symbolic (sonda P7), logo o despacho planado via rules_for(head(e).symbolic_name()) fica CEGO para funções definidas POR USUARIO — enquanto o motor rewrite() já despacha corretamente por fn_identity (P2: f(x)→7). Correção vive em src/core/head.cpp (fora do escopo de escrita do lote COR-01); gap de coordenação registrado com dono core | sonda P7; relatório COR-01 | PENDENTE (coordenação core) |
| COR-02 (=T05) | Fronteira das APIs que devolvem Expression puro — slice sound-and-unpinned ENTREGUE (OPÇÃO_A arbitrada): collect com variável não-canonicalizável ⇒ ausência alinhando com coefficient/exponent; complex_expand truncado ⇒ ausência nos dois overloads; simplify/full_simplify/best_candidate truncados por ResourceLimits ⇒ ausência com CandidateSearch{origin,forms,truncated} separando corte-orçamento de "nada-melhor-encontrado". Sonagem A/B provou masking REAL (pilha i²·x^depth publicava nó i² não-reduzido em profundidade 140/200). ZERO símbolos públicos novos, zero regen; política PINADA intocada (apart/together/cancel/factor recusa-by-identity segue como está) | failure.cpp; T05 | PARCIAL (slice entregue; política geral = DES-12) |
| DES-12 (T05 geral) | **Política "identidade vs ausência" na fronteira algébrica** — estado atual IMPLÍCITO mas PINADO: as APIs de topo que devolvem Expression puro usam a identidade da entrada como sinal de RECUSA visível apenas em comentários/nomes de cenário (api_shape_test.cpp:225; algebra_simplify_rational_test.cpp:197/329/362), INDistinguível do caso em que identidade É a resposta correta. Consequência medida: apart((x²+1)/(x²+x)) devolve a forma intacta embora a decomposição exista. OPÇÕES medidas pelo dono do lote: **(B)** canal aditivo FrontierReport{expression,FailureKind,LimitExceeded} + funções adjuntas nomeadas (~6–10 símbolos + regen D/E + api_coverage); **(C)** campo trailing opcional nos options structs existentes (quase sem superfície, só alcança APIs que recebem options); **(D)** escrever a política em docs/reference como contrato explícito (custo zero, continua sem FailureKind). Recomendação registrada: (B) só quando Matrix/container-aware (F9/DES-01) estiver na mesa, senão (D)+campo opcional de (C) para simplify | COR-02 auditoria; engine/runtime_test pins de NÃO-nulo (fixed_point sob oscilação :291-292, nest_while, rewrite_to_stable) bloqueiam flip direto | AGUARDA-DECISÃO HUMANA |
| ALG-BUDGET-PARTIAL | ENTREGUE em `21b3463`: corte por orçamento deixa de publicar fatoração PARCIAL como COMPLETA. Thread interno `bool* truncated` (espelhando a convenção `pq` pré-existente do TU) + breakpoint separado em dois motivos distintos (`coeffs.size()<=2` converge honestamente; `!canon_budget_spend` declara corte); cotas NÃO-orçamento (kMaxRecDepth/kMaxRootCandidates/kMaxFactorDegree, coeficientes fora de long long) continuam devolvendo forma remanescente como irredutível — **OBSERVAÇÃO SEM PRIORIDADE**: são cotas declaradas do algoritmo e determinísticas, não masking; o risco real (interrupção silenciosa de budget) está fechado | auditoria COR-02; commit `21b3463` | CONCLUÍDO |
| CORE-DEPTH-ABORT | Árvores simbólicas MUITO profundas (~2500 níveis aninhados à esquerda) ABORTAVAM o processo ao construir/destruir/recursar — risco estrutural REAL de embarcado (recursão em traversal/destrutor), alheio a COR-02 (descoberto como colateral durante a sonagem A/B do lote, que usou árvores LARGAS para isolar o orçamento). ENTREGUE em `eb3c0cc`: helper privado operand_at_depth_ceiling com DFS explicitamente ITERATIVO + poda antecipada falha-fechada + fast-path O(1) de folhas; push_operand recusando via reject_overflow (canal nomeado src/core/trap.cpp:46); constante privada kMaxExpressionDepth=512 host-side PROVISÓRIA com comentário de ponte linha-única apontando internal::stack_budget_max_depth() VERSIONADO em `b311d4e` (troca por linha única em node_build.cpp:47 quando o lote posterior de unificação bytes-HWM pousar); cobertura por risco construção/destruição/traversal; ausência nomeada acima do teto sem parcial publicado. GAP bypass nodes.cpp :27/:80/:165 ≈2× teto registrado como dependente do lote posterior de unificação bytes-HWM | achado colateral COR-02; commit `eb3c0cc` | CONCLUÍDO
| COR-04 | DEC-01=B entregue: `rational_equivalent` aditiva com domínio publicado sobre canon_rat_functions_equal (commit d5ffeea); A05/A06 provados | decisiones.md DEC-01; d5ffeea | CONCLUÍDO |
| COR-05 | Canal de condições fase 1: overloads substitute/simplify recebendo GuardedExpression (quase sem bytes — DEC-05=C) | F4b; decisiones.md DEC-05 | EXECUTÁVEL (ordem 5, antes de N1-B) |
| COR-06 | Parciais mistas irrepresentíveis: Derivative canônico com variáveis no DiffVar | F6b | PENDENTE |

## LONG — Longo prazo (doc de design obrigatório antes)

| ID | Item | Condição |
|----|------|----------|
| LONG-01 | Hermite Reduction para integrais racionais | doc de design aprovado |
| LONG-02 | Algoritmo de Risch | missão dedicada; depende 1–11 maduros |
| LONG-03 | Arena/ponteiro intrusivo substituindo shared_ptr em Node (custo embarcado) | decisão de representação |

## DES — Decisões de projeto do apêndice D de API.md (pendentes/parciais)

| ID | Item | Estado registrado em API.md | Status |
|----|------|------------------------------|--------|
| DES-01 (=D11) | Internalizar `Node` + fábricas validadas | pendente — **pré-requisito** do alvo embarcado | PENDENTE (alta prioridade embarcado) |
| DES-02 (=D12) | Normalização NA CONSTRUÇÃO (escolha registrada; exceção obrigatória Hold/Inactive) | pendente | PENDENTE |
| DES-03 (=D15) | Semântica dos relacionais: faltam valor de verdade, dobra entre literais e impressão matemática | parcial | PENDENTE |
| DES-04 (=D25) | Orçamento restrito completo: arena/nó compacto/traversal iterativo (tetos de bytes já existem) | parcial | PENDENTE (casa com LONG-03) |
| DES-05 (=D27) | Identifier sem heap até o fim: `<sstream>` do formatador ainda pendente | parcial | PENDENTE |
| SM-1 / **SOLV-D1** | EM FRENTE PRÓPRIA (`fix-solvd1`, despachada pelo orquestrador — ordem 1 do pacote pós-questionário). Triado formalmente pela auditoria **retomada integralmente SE1–SE5 oficial** (NÃO restrita a SOLV-001): **S2 FALSE-COMPLETE**. A identidade de quadrática perfeita `x²+2x+1=(x+1)²` devolve solve `Complete` + `proven_empty==TRUE` alegando "vazio provado" quando TODO x é solução (o colapso de multiplicidade vira semântica-de-conjunto enganosa). ENTREGUE em `26b2416` (fix isolado autorizado pelo usuário): identity_system_set devolve SolutionSet default ⇒ status Unknown + proven_empty()==false; a tautologia sai via equal(lhs,rhs) do vocabulário Assumptions EXISTENTE (assumptions.hpp:71 PredicateKind::Equal — ZERO símbolo novo). Canal PLENO "identemente-satisfeita/todo-x" NÃO construído ad-hoc: pré-requisito nomeado do GM/Bloco 5 de docs/missao_solver_engine.md (agenda junto com a execução do solver-engine). Résíduo solve({},{x}) JÁ CORRIGIDO E TRAVADO — cenário `regression_solv_d1_followup_pins` (numstat atual pode ter deslocado a linha antiga :939-942; o pin !proven_empty && failure==None && status!=Complete && conditions.empty() está no cenário nomeado) | auditoria pré-correção `f40f496`; probe solve_deep_probe.cpp; triagem SOLV-D1 da auditoria retomada; commit `26b2416` | CONCLUÍDO
| DES-06 | Integrais impróprias GAUSSIANAS em ℝ (`∫₋∞^∞ e^(−ax²)·pol(x)dx`): pré-requisito dos elementos de matriz quânticos ⟨m|xᵏ|n⟩ do oscilador anarmônico; hoje `definite_integral` exige bordas racionais ⇒ NotSupported honesto (pinado no cenário `oscilador-anarmonico-perturbativo`) | tests/physics_scenarios_test.cpp (cenário OSC-PT); examples/quartic_oscillator.cpp etapa 2 | PENDENTE |
| DES-07 | Polinômios de HERMITE nativos (`H_n` fora do catálogo; base φₙ só entra como custom_function opaca, logo nenhuma integral de matriz fecha simbolicamente) | tests/physics_scenarios_test.cpp (pin de catálogo OSC-PT) | PENDENTE |
| DES-08 | Autovalores NUMÉRICOS iterativos (Jacobi/QR p/ matriz simétrica): `eigensystem` só conhece charpoly fechado — grau ≥5 irredutível cai em Abel-Ruffini (companheira de t⁵−t−1 → NotSupported, pinado), o que bloqueia estruturalmente a rota hamiltoniana-FD do oscilador anarmônico | tests/physics_scenarios_test.cpp (pin OSC-PT); examples/quartic_oscillator.cpp resumo | PENDENTE |
| DES-09 | Resolver equações TRIGÊMETRICAS simbólicas (`sin(kL)=0`, `cos(ax)=c`) devolvendo FAMÍLIAS n∈ℤ com condição: hoje Unknown+NotSupported honesto — bloqueia a quantização k=nπ/L do poço infinito como resposta do solver; alimenta docs/missao_solver_engine.md Bloco 2 | tests/modules/cross_domain_test.cpp (pin `peco-infinito-quantizacao`, solve-trig-ausencia); sub-lote A/TRG-03 `a955f3e`; sub-lote B `884773c` | PARCIAL — família **sin mono-termo** sin(x)=c com parâmetro n∈ℤ ENTREGUE em `884773c` (trig_solve.{hpp,cpp} novos + hook aditivo solve.cpp::refusal_solution + goldens +123/−0; DEC-S1=A porteiro Complete/BranchLimited genuíno sem overclaim). Sub-lotes B **e C** entregues (`884773c` sin mono-termo; `16a2c67` cos/tan/período π/afim concreto com veredito formal tan-sobrejetividade + DEC-09=A explícito + pins flipados rotulados 'superseded'). Sub-lote D em voo (`fam-trig-d`: família de zeros com argumento simbólico-linear ⇒ Complete {k=nπ/L} integer(n)∧nonzero(L), pegadinha racional-dependência sin(x)=sin(kx) pinada como AUSÊNCIA sonora não-resolvida por design, evolução do pin solve-trig-ausencia do test-box). Resta a composição completa para desbloquear quantização k=nπ/L do solver |
| DES-10 | Colapso de trig em pontos especiais `sin(0)→0`/`cos(0)→1` (sob hypothesis de argumento real): substitute+ simplify não dobra k·0 nem avalia sin/cos em 0 ⇒ ψ(0)=B e avaliação nos limites da normalização ∫₀ᴸψₙ²dx=1 não fecham | tests/modules/cross_domain_test.cpp (pin peco-BC(x=0) + peco-normalizacao-literal) | PENDENTE |
| DES-11 | Avaliação numérica/integração sobre o átomo π: `n_value`/`nintegrate` recusam amostrar expressões com `pi()` (src/numeric/value.cpp declara ausência) ⇒ E(n=2,L=1)=2π²≈19.74 e quadratura de ∫ψₙ² ficam sem camada decimal no produto; alimenta missao_solver_engine F3 | tests/modules/cross_domain_test.cpp (pins peco-energia-numerica + peco-quadratura-com-pi) | PENDENTE |

## DEC — Decisões RESOLVIDAS pelo usuário (incorporadas de docs/decisiones.md, foco ESP32)

| ID | Escolha marcada | O que significa para o backlog |
|----|-----------------|--------------------------------|
| DEC-01 | **B** | API aditiva equivalent-com-domínio sobre canon_rat_functions_equal (~40 linhas, não quebra D01/D04) → COR-04 vira PENDENTE executável |
| DEC-02 | **A** (B depois) | átomo i permanece opaco; ℚ(i)-com-símbolo fecha como gap formal → CPL-05/XDO-05 fechados POR-DESIGN até requisito no dispositivo |
| DEC-03 | **D** | IntegrateOverRegion congelado atrás de doc de design aprovado (custo zero de flash; A proibida por +3–6 KiB) |
| DEC-04 | **B** | Ramos publicados sob hypotheses de intervalo + BranchLimited real → TRG-02/CPL-02 viram executáveis; evitar C (Piecewise imaturo) |
| DEC-05 | **C em fases** | Canal duplo completo: COR-05 primeiro (overloads quase sem bytes), MAT-03/SLD-04 depois; tag F9 adiada para DES-01 |
| DEC-06 | **B** | Fábricas açúcar sec/csc/sech/csch sobre pow(fn,−1) + piragórica estendida, SEM enum novo → INT-06 executável |
| DEC-07 | **B agora, C depois** | Conversor BoundedValue→Approximation + FailureKind + traps; C (EvaluateNumericOptions opt-in) só após avaliação — ⚠️ quando vier: flag default-off + dead-strip sin/cos/sqrt verificado via size_budget.sh (FPU single-precision ESP32; C3 sem FPU); D evitada |
| DEC-08 | **A** | Renome poly-canon→canonical-kernel AGORA, antes de qualquer lote tocar o módulo |

### N1–N4 (novas decisões incorporadas)

| ID | Escolha marcada | O que significa |
|----|-----------------|-----------------|
| N1 (Bhaskara paramétrica) | **A agora, B depois** | Manter par formal + Unknown (status quo f1bea52); casus por sign-do-discriminant só após DEC-05(C) — ordem obrigatória |
| N2 (Weierstrass) | **A** | Diferir; INT-05 permanece backlog formal pós-meta (meta batida 85%); considerar C só pela família 2.55x |
| N3 (fold_sum) | **C** | Subset seguro: combinar só termos canonicizáveis; subir para A se goldens de série ficarem verdes |
| N4 (canais vetor públicos) | **A** | Wrappers aditivos derive_vector/limit_vector com FailureKind propagado → XDO-01/XDO-02 viram executáveis |

### Ordem de execução determinada (registrada em docs/decisiones.md)
1. DEC-08 · 2. DEC-01(B)+DEC-06(B) · 3. N3(C)+N4(A) · 4. DEC-04(B) · 5. DEC-05(C fases)→N1(B) · 6. DEC-07(B) · 7. DEC-02/N2/DEC-03 adiados/só-doc.
Guardas ESP32: size regression (size_budget.sh + module_budget --check build-embed) após todo lote que toca poly_canon/trig_identities; custos textuais do doc devem ser confirmados medindo o build real.

### PACOTE PÓS-QUESTIONÁRIO — ORDEM VINCULANTE DO USUÁRIO (registrada em docs/decisiones.md)

Ordem obrigatória; nenhum item é agendado fora desta sequência sem eco do orquestrador:

| # | Item | Condição/estado registrado pelo usuário |
|---|------|------------------------------------------|
| 1 | **SOLV-D1 isolado** | Despachado pelo orquestrador como frente própria (`fix-solvd1`) — NÃO spawna duplicata nem agenda trabalho paralelo sobre a mesma semântica `proven_empty` |
| 2 | **Auditoria solve** | ✓ CONCLUÍDA INTEGRALMENTE pela retomada oficial SE1–SE5 (NÃO apenas SOLV-001); linha anterior corrigida para refletir isso |
| 3 | **D4 high-water-mark xtensa/QEMU + SYMMATH_STACK_BUDGET** | Otimizador assumiu; **ordem acima de tudo** nesta fase. Casa tematicamente com CORE-DEPTH-ABORT — DONOS ALINHADOS via agent_send para que o mecanismo de profundidade tenha UM dono e não diverja |
| 4 | **D2 Fase 1 LTO opt-in + D3 S1** | Segue após HWM |
| 5 | **D1 F1+F2 começando por TRG-03 π não-opaco** | Lead do engine será spawnado pelo orquestrador APÓS HWM+SOLV-D1; **F1/F2 NÃO são agendados antes do eco dele** |
| 6 | **D3 S2/S3 pós-design-de-arena · D6(A) · bônus SR-14 · sampler** | Última faixa da fila |

Itens com condições explícitas do usuário:
- **SR-14 flip**: AUTORIZADO mas condicional a testes de vizinhos obrigatórios anti-SOLV-003 (Pow(base,−k) com k variável; base a·x+b) — o motor já está pronto desde `84af878`; falta roteamento em split_reciprocal (dono externo).
- **Sampler nintegrate**: AUTORIZADO só APÓS HWM, pré-avaliando a árvore UMA vez, sem mudar semântica numérica (F10 intacto).
- **D6(A)** move `exact_sqrt` a dono compartilhado: timing só após EQU-001 (✓ landed `7f74405`) E hipóteses de sinal em √ concluídas; NUNCA arquivos simultâneos com frente ativa no kernel.
- **D7 mantida REJEITADA** (= TRG-04b extensão agressiva de trig_factor permanece AGUARDA-DECISÃO, não entra na fila).
- **D5 contrato escrito DES-12**: o documento deve LISTAR quais APIs usam identidade como recusa — não pode virar doc genérica; agendar como tarefa curta quando a fila permitir.
- **D2 Fase 2**: BLOQUEADA até hardware físico do usuário + números HWM.

### Sincronização com docs/decisiones.md (registro de escolhas do usuário)
As decisões DEC-01..DEC-08 e as novas N1..N4 estão MARCADAS em docs/decisiones.md (seção
"REGISTRO DE ESCOLHAS DO USUÁRIO"). CORREÇÃO DE IDs (registrada na rodada da auditoria de
soundness): a Bhaskara paramétrica é **exclusivamente N1** — o rótulo "DEC-09" que apareceu no
briefing desta missão era um alias obsoleto e foi REMOVIDO daqui. `docs/decisiones.md` hoje usa
**DEC-09 = política `x^0` simbólico vs literais (origem EQU-002, escolhido A)**; as demais decisões
novas da mesma auditoria são **DEC-10** (limites unilaterais de ramos, C) e **DEC-11** (condições
de domínio em ∫tan, A). Nenhum ID é reutilizado: N1 ≠ DEC-09.
Ordem de execução obrigatória definida pelo usuário:
1. DEC-08 (rename) · 2. DEC-01(B) + DEC-06(B) · 3. N3(C→A exercised) + N4(A) ·
4. DEC-04(B) → destrava TRG-02 · 5. DEC-05(C em fases) e só depois N1(B) ·
6. DEC-07(B) · 7. DEC-02/N2/DEC-03 adiados (só documentação).
Concluídos por esta missão: **INT-04 (=N3, escalada C→A pela cláusula condicionada registrada;**
`2444b53`**), **COR-03 (=T02)** (`3138195`), **MAT-05** (`84ec5a2`), **DEC-08=A** (`7ba71bb`),
**DEC-01=B** (`d5ffeea`, fecha D02 e COR-04/A05/A06), **DEC-06=B / INT-06** (`5bc728d`, ∫tanh²x
por regra genérica + oráculo). Em auditoria: CONV-100a+20a e DEC-06 follow-up de limites.
O histórico vive no git log.

---

## Triagem de marcadores antigos removidos (implementados/superados)

- `composition.hpp`: map_terms (traversal REAL via rewrite_levels), fixed_point/nest_while
  (contrato de parada documentado no topo de composition.cpp com default_limits()),
  map_thread (all_lists/aligned_lengths tratam listas desiguais) — todos reais desde a Fase 2.
- `patterns.hpp`: replace_all tem traversal real por níveis (walk.cpp, Fase 2).
- `complexity.cpp`: best_candidate escolhe candidato por custo real em simplify.cpp (Fase 3).
- `engine/limits.cpp`: marcado no próprio código como "ATENDIDO na fase runtime".
- `index.cpp`: extração de partes REAL vive em algebra/structural.cpp (contrato em core/index.hpp).

## Arquivos obsoletos arquivados (não apagar histórico — mover para docs/archive/)

- docs/archive/notes_unit5_design.md — UNIDADE 5 concluída (recorrências implementadas);
  pendentes extraídos: TRG-05 (pythagorean_rule) e INT-06 (sec/sech kinds)
- docs/archive/notes_unit6_design.md — UNIDADE 6 concluída (linha √-quadrática);
  pendentes extraídos: INT-12 (multi-radical); SR-27 já coberto por INT-11
- docs/feedback.txt removido: 0 bytes desde o estágio esqueleto
- Mantido ativo: notes_unit7_design.md (retails INT-01 em aberto)