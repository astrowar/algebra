# TODO universal do SymMath — fonte única

Política (registrada em docs/mission_rules.md): todo trabalho pendente é registrado AQUI.
Não criar novos marcadores `TODO(...)` inline no código — no máximo um ponteiro
`"ver docs/TODO.md <ID>"` onde o contexto local exigir. Itens concluídos são removidos
deste arquivo (o histórico vive no git log e nos relatórios de missão).

Status: `PENDENTE` = gap real não coberto · `EM ANDAMENTO` = missão ativa · `AGUARDA-DECISÃO`
= depende de decisão registrada na seção DEC· `POR-DESIGN` = contrato intencional (não é dívida).

---

## INT — Integração simbólica (fonte: integracao_roadmap.md, residual_inventory.md, parametric_audit.md)

**MÉTRICA DA AMOSTRA G&R — ÚLTIMA MEDIDA REAL REGISTRADA: 79/89 (88%)**, medida por `tools/gr_probe.exe tools/gr_sample.tsv` contra `build-f3/libsymmath.a` pós-INT-01 (`2bf3869`), registrada na fila canônica em `8ad6f23`; trig-powers 14/14, inverse-trig 5/6, quadratic 6/7, trig-exp 5/6, trig-rational 2/4. Meta da casa ≥80% ALCANÇADA E EXCEDIDA. RE-MEDIÇÃO REAL EXECUTADA na varredura #28 (HEAD `1fc9e46`, pós-TRG-04 `7cb0773`/CPL-07..10/engine F1F2): **79/89 (88%) CONFIRMADO por execução direta** (`tools/gr_probe.cpp` vs build-f3 rebuildado; tabela SR-a-SR por grupo idêntica ao registro: algebraic-sqrt 9/11, basic-rational 10/10, binomial 8/8, elliptic 0/3 permanente-Liouville, hyperbolic 13/13, inverse-trig 5/6, log-mix 7/7, quadratic 6/7, trig-exp 5/6, trig-powers 14/14, trig-rational 2/4) — **ZERO FLIPS em qualquer direção** (nenhum RESOLVED→MISSING: protocolo S-golden sem acionamento; nenhum MISSING→RESOLVED: os lotes não tocam o pipeline de integração da amostra) — e a neutralidade dos lotes posteriores (TRG-04/CPL-07..10/F1F2, inclusive ALG-BUDGET) está CONFIRMADA POR MEDIÇÃO de hoje: neutro, zero flips — não por expectativa. SR-14 permanece MISSING na amostra apenas por ROTEAMENTO (split_reciprocal só aceita Pow(base,−1); motor pronto desde `84af878`). Re-medição cumprida (não resta rótulo 'suposto' pendente nesta linha).

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| INT-05 | Substituição de WEIERSTRASS para racionais de sen/cos (SR-66/67) — framework novo de substituição simbólica; sessão dedicada | residual_inventory.md classe ESFORÇO-alto | AGUARDA-ESCOPO |

| INT-08 | L6-COMPLETA: recorrências trig/hiperbólicas restantes + sub-stituições combinadas (amostra em 88% ≥ meta 80%; isto é extensão além da meta) | gr_sample / docs/residual_inventory.md | PENDENTE (baixa prioridade pós-meta) |
| INT-11 | Candidatos de esforço-médio da amostra G&R (pós-meta): precedências baratas SR-27/SR-86; recorrências sobre quadrática/√Q SR-14/SR-33; substituição racionalizadora u=√x (família 2.21x) SR-29 | docs/residual_inventory.md classe ESFORÇO-médio | PENDENTE |

## ALG — Álgebra estrutural

| ID | Item | Origem | Status |
|----|------|--------|--------|

| INT-12 | Normalização MULTI-RADICAL: duas bases sqrt distintas no mesmo denominador (gap nomeado nas notas U6; ex.: 1/(√(1+x)·(1+x)) e formas Hermite-parciais com radicais) | docs/archive/notes_unit6_design.md linha 44-46 | PENDENTE |

## TRG — Trigonométricas/inversas/especiais

| ID | Item | Origem | Status |
|----|------|--------|--------|
| TRG-04b (`trig_factor_aggressive`) | Extensão ADITIVA reservada: regras inversas de ângulo-duplo incondicionais sobre o MESMO pipeline de fatoração (cos²−sen²→cos(2x); 1−cos(2x)→2sen²x; s·c→½sen(2x)). Custe baixo-médio sem infra nova, benefício = formas compactas. REJEITADA na primeira onda por criar PORTA DUPLA para identidade já establishhed em simplify/trig_reduce (drift futuro + bytes embarcados) — precisa decisão humana ou coordenação explícita com a porta de colapso antes de codar | arbitragem TRG-04 (revisor + orquestrador); comentário de fronteira em src/algebra/trigonometric.cpp ~:355-362; decisões.md §PACOTE D7 | REJEITADA-MANTIDA (decisão do usuário; reavaliar só com caso de uso concreto que simplify/trig_reduce não atenda) |

## SLD — Solver/álgebra linear

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SLD-04 | Tag de origem na ponte Matrix↔Expression + encoding 0×0 (gap F9) — a fase 2 da DEC-05 entregou MAT-03, mas a tag F9 exige REPRESENTAÇÃO no nó e foi ADIADA pelo usuário para DES-01/LONG-03; replace_part/Index tipado segue adiado junto | module_interaction_findings F9; decisiones.md DEC-05 (nota transversal) | AGUARDA-DECISÃO (F9→DES-01) |
| SLD-06 (F1-GAP interseção multi-equação) | **Interseção estendida a radicais/símbolos**: `intersect_rational_roots` exige TODAS as raízes racionais por equação (try_rational_entry); avaliar candidatos simbólicos CRUZADAMENTE (radicais via forma canônica, famílias trig via geradores k∈ℤ) requer canal de conditions+substituição-canônica bem acima de ~60 LOC sobre canon_rat_functions_equal — avaliado e SKIPADO no sub-lote F1 (relatório worker f1-poly, desvio 1). DONO SUGERIDO: onda GM/Bloco 5 de docs/missao_solver_engine.md (composição entre famílias é o consumidor natural) OU fila SLD se o orquestrador preferir resolver antes da GM. Evidência: gate F1-1 é aditivo de equação ÚNICA (solve_single_unknown); sistemas seguem contrato atual honesto | dossier F1 poly do lead solver-engine-run; DONO ARBITRADO pelo orquestrador = onda GM/Bloco 5 (composição entre famílias é o consumidor natural do canal de conditions+substituição); nota conexa registrada na auditoria F1: quando a infra INT-05/N2 landear um canal genérico de substituição, revisitar unificação com replace_variable_node privado de solve_detail (não bloqueante) | PENDENTE (gap documentado; dono GM/Bloco 5) |
| SLD-07 (vizinhos forma FATOREADA) | `tan((x−a)^2+b)` e vizinhos aninhados na forma **FATOREADA** caem em NotSupported por limitação `read_x_term` pré-existente — face DISTINTA do argumento mono-termo já coberto pela dobra D (`sin(a·u+b)=c` resolve); gap registrado fora do escopo F1 (report §5 bullet 3). Vizinho anti-SOLV-003 já pinado nas regressões SOLV-D1, mas a forma fatoreada não tem linha própria | report canônico §5 bullet 3 (commit `cbd34f1`); auditoria F1 | PENDENTE |
| SLD-05 | Sistemas lineares multi-incógnita NÃO-racionais (símbolos livres nas entradas de rat_detail) | parametric_audit.md matmul/linear | PENDENTE |

## MAT — Matrizes/álgebra linear (fonte: src/linalg/*.cpp escopos fechados)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| MAT-04 | Eliminação/LU com PIVÔ SIMBÓLIKO decidível: linear_solve/lu_factor/row_reduce exigem pivô racional exato hoje (NotSupported estruturado) | solve.cpp:271,287 | PENDENTE |
| MAT-06 | Tag de origem List-solver vs List-matriz (encoding 0×0 adiado c/ DES-01; DEC-05=C fase 2) | module_interaction_findings F9 | EXECUTÁVEL na fase 2 de DEC-05(C) |
| MAT-07 | `matmul` sem canal FailureKind (design composicional registrado na auditoria) — reavaliar se um dia precisar de motivo estruturado | parametric_audit.md | POR-DESIGN |

Nota de posse: SLD-01 (eigen≥3+Sturm) e SLD-05 (entradas simbólicas em sistemas) são os itens
domínio-linear já listados na seção SLD; aqui cobrem o que ficou FORA dessa dupla.

## XDO — Domínios cruzados (fonte: docs/cross_domain_report.md)

| ID | Item | Origem/evidência | Status |
|----|------|------------------|--------|
| XDO-07 (gap ux1 do tour — status `PrincipalValueOnly` nunca emitido) | **Status declarado-mas-não-produzido na superfície pública**: `PrincipalValueOnly` EXISTE no enum de status de integrais definidas mas NUNCA é emitido — medido pelo tour-completo (`8143dea`, exemplos/api_tour.cpp:375/:383: PV pedido em [-1,1] de 1/x sai `status=divergent resolvida=não`, embora o valor principal cauchy exista e seja publicável). Alcance distinto do relate DEC-11=A: lá cobrimos primitivas RESOLVIDAS via collect_poles; aqui a pergunta é por que o STATUS não sobe para PrincipalValueOnly quando a singularidade é polo simples interior tratável por valor principal. Requer decidir política (emitir sempre que polo simples interior? exigir hypothesis? manter divergent + condition?) — isso é ESCOPO-de-status público, logo候选 para minha arbitragem additive-only antes de implementação. Evidência: tour `8143dea` + enum em include/symmath/** | exemplos/api_tour.cpp:375/:383; lote `8143dea` | PENDENTE (gap ux1 registrado; política de emissão a arbitrar) |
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

## CONV — Suíte de conformidade "100 expressões" (pedido do usuário 2026-12-13)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| CONV-100b | Casos [R] (83–92) com domínio via `rational_equivalent` (DEC-01=B já ENTREGUE em d5ffeea — desbloqueado): golden por expressão citando condição Nonzero publicada | provas_100 §Cap.8 + DEC-01 | EXECUTÁVEL (destravado) |
| CONV-100c | Casos [√] (93–100): regras de radicais √n·√n=n + hipóteses x≥0 via canal DEC-05(C); 8^(2/3)=4 via fold_exact | provas_100 §Cap.9 + DEC-05 | BLOQUEADO por DEC-05(fase) |

## CONV-20 — Pegadinhas de soundness (pedido do usuário 2026-12-13)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| CONV-20b | Itens 11–14 (ramos): golden documentado do contrato atual + reavaliar quando DEC-04(B) executar  (mesmo lote) | BLOQUEADO por DEC-04 |
## GAP-DEC — Achados que precisam de decisão formal do usuário

| ID | Item | Evidência | Status |
|----|------|-----------|--------|
| GAP-02 | Reusar raíz exata (`solver_detail::exact_sqrt`) dentro do canonical-kernel exige decidir direção de dependência (core não pode descer para solver); pré-requisito de CONV-100c (√n·√n=n) e pegadinhas #4/#5 | src/solver/solve_detail.cpp:33 vs src/internal/poly_canon.cpp:253; decisões.md §PACOTE D6 | EXECUÇÃO-condicionada (direção decidida: mover exact_sqrt a dono compartilhado; timing só após hipóteses de sinal em √ concluídas — nunca arquivos simultâneos com frente ativa no kernel) |
| SZ-P1 (P-LTO) | Ativar `-flto` opt-in no perfil embarcado: x86 incremental −8 192 B; proxy xtensa −92 680 B/−48% (docs/lto_report.md §§1–2, controle corrigido sem LTO com gc-sections). Precisa decisão humana porque muda toolchain/linkagem e exige re-verificação de goldens numéricos + frames de pilha | docs/size_report.md §4; docs/lto_report.md; **triagem pós-LTO read-only do canal otimizador (registro do orquestrador)**: símbolos vivos 21 452 B/144 símbolos no controle → **16 515 B/76 sob LTO** (Δ −4 937 B em bytes-de-símbolo, coerente com −8 192 B no stripped somando overhead de seção); cluster S1 original (dump/format/fn_kind_name ~3,2 KB) EM GRANDE PARTE ABSORVIDO pelo próprio LTO (format(Assumptions)+format(Assumption)+fn_kind_name+Integer::operator+/to_decimal sumiram do set vivo; clones S2 e instanciações vector S3 colapsam também) ⇒ landear D2 Fase 2 torna **SZ-P2/S1-S2-S3 obsoletos por confirmação adicional**, reforçando quantitativamente o encerramento da onda; qualquer futura onda sob LTO deve começar dos 16,5 KB remanescentes (aritmética bignum divmod/cadeias Integer/Rational + dump residual + Expression plumbing), onde P-SAMPLER-RATIONALS e P-HEAP-C4 já apontam. ROTULAÇÃO OBRIGATÓRIA: proxy WSL/Linux ELF x86-64 GCC 15.2 — NÃO é xtensa-Os; vale para prever MUDANÇA DE RANKING, não footprint do chip. Scripts reexecutáveis preservados fora da tree (.szwork/lto_tri*.sh) | docs/size_report.md §4; docs/lto_report.md | AGUARDA-DECISÃO HUMANA |
| SZ-P3 (P-HEAP-C4 / P-PILHA) | Heap: ~80% das ~14k allocs/op são temporários bignum (Integer vector&lt;unsigned int&gt;) — exige design small-buffer/arena antes de qualquer patch. Pilha: pior-caso integrate_node ~32–42 KB host-comparativo ×16 níveis vs tasks FreeRTOS 3,5–8 KB ⇒ risco de crash ortogonal ao tamanho; sugerir high-water-mark | docs/size_report.md §4; size_ledger.md §5.1/§7 | AGUARDA-DESIGN (não é patch local) |


### Higiene de portões (gerência do orquestrador — REG-01)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SZ-P4 / DEPTH-N\* (**AGUARDA-DECISÃO HUMANA**) | Teto defensivo de profundidade da AST sob PERFIL CONTRATUAL: bisseção empírica fechou **N\* = 202** (201 falha em module_algebra_trig_structural; 202 passa TODOS os sete binários sob NO_EXCEPTIONS+NO_IO: api_shape, trig_structural, engine_rewriting, engine_runtime, cross_domain, wolfram_recipes, quartic_oscillator). Conta dos DOIS mecanismos separados com frames de ledger §8@`7c424ce`: construção iterativa NÃO aninha por nível (push_operand 144 B é frame único); DESTRUIÇÃO recursiva ~32–64 B/nível ⇒ N\*=202 custa **~6,5–13 KB de pilha ⇒ INCOMPATÍVEL com task FreeRTOS 3,5–4 KB e APERTADO numa task 8 KB**. OPÇÕES: **(a)** reduzir casos legítimos profundos da biblioteca; **(b)** aumentar task stack/margem do perfil contratual; **(c)** ITERATIVIZAR a destruição (~Expression sobre owned children), eliminando o mecanismo caro e permitindo teto muito menor (casa com DES-04/LONG-03 arena/nó compacto/traversal iterativo). Estado interino seguro na tree enquanto o DEC não sai: accessor ramo embarcado no teto auditado host=512 com comentário [PROVISÓRIO-TODO] citando N\*/conta/report; bridge + leitura-do-canal mantidos (node_build.cpp lê `internal::stack_budget_max_depth()`; core_expression_test lê `depth_ceiling()` do canal, sem número duplicado); helpers frame_bytes (144 esp / 224 host medido) e reserved_bytes pinados nos dois modos. NÃO se inventa meio-termo nem se committa teto que rejeite carga legítima | bisseção empírica do canal otimizador + dossier completo; ledger §8 sub-seção 'Bisseção COMPLETA' | AGUARDA-DECISÃO HUMANA |
| P-SAMPLER-RATIONALS (**AGUARDA-DECISÃO HUMANA**) | Sampler nintegrate: a medição FECHADA antes de escrever prova que a pré-avaliação da árvore economizaria **LITERALMENTE ZERO alocações** — compartilhamento de frames sample_node/sample_fn/sample_pow/rational_double/combine = **0 (0,00%) das 1 134 599 allocs**; `sample_double` é recursão pura sobre referências retornando optional<double>. Dominador real: **1 116 238 (98,4%) via Integer::divmod→vector<unsigned int>** = aritmética bignum da REFINAÇÃO DE INTERVALO por painel (midpoint/halved/canon_rat_* com denominadores crescendo até escala decimal), caller direto nº1 __new_allocator<unsigned int>::allocate sob divmod/operator=/operator-. Conclusão pelo protocolo §7: a mudança ESPECIFICADA na posição 6 é NO-OP para a métrica-alvo ⇒ **REJEITADA sem código escrito**. INSUMO p/ mesa humana: atacar o dominador exige decisão de design (representação de pontos de painel com profundidade racional limitada? memoização de conversões?), tudo preservando bit-exatidão IEEE e ordem canônica. Registros reexecutáveis: pin `docs/reference/size_char_baseline_c1c2.txt` (evals=1837/value exato — todo refactor futuro tem de reproduzir byte-idêntico) + probe_c1c2. NÃO toca destruição recursiva ⇒ bisseção N\*=202 intocada e SZ-P4 permanece AGUARDANDO-DEC no controle do orquestrador e do dono | canal otimizacao-tamanho (fase de medição fechada, sem edição); recomendação registrada pelo owner sem meio-termo inventado | PENDENTE (insumo de medição à mesa humana junto do SZ-P4) |
| COAB-01 (resíduo de coabitação do lote DES-12-CONTRATO) | **Micro-lote PENDENTE por colisão de donos**: o commit `5e64eb1` levou só os dois hunks `[DES-12]` (+6/−0 comentário-exclusivo em algebra_simplify_rational_test @@ -199/@@ -355) e o doc novo; FICARAM NA TREE para landear com a frente dona: (i) bloco `[regressão API-collect / API-apart]` **+67/−0** no MESMO arquivo (hunks @@ -943/@@ -973 incl. registro em main — é ele que gera a violação `algebra_simplify_rational_test.cpp:1011 main#0 32 linhas` hoje vermelha no gate), e (ii) os comentários `[DES-12]` dos pins vizinhos em `tests/api_shape_test.cpp` (power_expand/complex_expand/evaluate_numeric + corrigir rótulo obsoleto '(stub)'), cujo pin :225 foi reescrito pela mesma frente externa ([regressão API-apart]: apart(1/(x²−1)) fecha via fatoração sobre Q ⇒ um caso R saiu da fronteira durante o lote). Evidência: §2.1 do contrato `docs/reference/contrato_des12_identidade_vs_ausencia.md` documenta a substituição com precisão. DONO DO BLOCO: frente externa regressão-API-*/demo-tour — **DONO CONFIRMADO por mim**: lotes demo/tour AUTORIZADOS FORA DA MINHA FILA pelo usuário (evidência: presença simultânea de src/algebra/{polynomial,rational,trigonometric}.cpp + examples/api_tour.cpp + algebra_trig_structural_test.cpp na tree; nenhum deles entra em meus commits até o dono pousar) | corpo de `5e64eb1`; dossier DES-12-CONTRATO; arbitragem de staging por hunk do orquestrador | **RESOLVIDO (`35eaba5`)** — a frente dona autorizada (lote fix-demo-apis) landou o bloco `[regressão API-collect / API-apart]` no estado final **+78/−2** em algebra_simplify_rational_test.cpp junto dos fixes de collect/apart/trig_reduce, SUBSUMINDO o resíduo que ficou na tree no ciclo `5e64eb1` por disciplina anti-colisão; fechamento registrado no corpo do commit coordenado com o mantenedor. Portões convergentes dono/revisor/mantenedor: builds limpos · ctest FULL 37/37 na árvore E snapshots isolados de cada commit · fl rc=0 baseline 35 sem --update · module_budget ok · symmath_demo rc=0 default |
| HY-04 | **Contratos de teste não podem duplicar manualmente números internos da library** — descoberta do ciclo CORE-DEPTH-ABORT: `tests/modules/core_expression_test.cpp:125` declarava-se "Espelho DOCUMENTADO da constante privada" e repetia o literal 512, gerando anomalia quando o dono bissectou candidatos pós-entrega (constante 128 na lib vs goldens exigindo 512 ⇒ dupla discordante + crash 0xc0000409 no módulo). ELIMINAÇÃO ESTRUTURAL no lote posterior de unificação: o teste passa a LER DIRETAMENTE `internal::stack_budget_max_depth()` (precedente amplo de testes incluindo headers de src/internal/*: poly_canon.hpp em algebra_simplify_rational/core_integrity, calc_detail.hpp em calculus_integral_series, cardano_detail.hpp em solver_solve) com assertions RELATIVAS ao canal. Regra para futuras frentes: pinar fronteira em termos do CANAL, nunca em literais que espelham constantes privadas | auditoria CORE-DEPTH-ABORT + preparação read-only do canal stack_budget | REGISTRADO (eliminação estrutural no lote de unificação) |
| SOLV-F3/F4/F5 (**ADIADO por decisão vinculante**) | F3 (exp/log) e F4/F5 (EDO/GM) adiados pelo lead solver-engine-run ao fechar GO F1+F2 — reavaliar depois; os planos §FASE 3/4/5 do plano-canônico permanecem válidos como briefing futuro. A posição 6 da ordem vinculante cobre apenas D3 S2/S3 pós-design-de-arena · D6(A) · bônus SR-14 · sampler nintegrate, portanto estes três precisam de traço próprio na fila para não ficarem invisíveis | report canônico §5 bullet 6 (commit `cbd34f1`); job do lead registra o adiamento | ADIADO (traço de paridade; reavaliação pós-decisão do usuário) |
| HY-05 | **Artefato stale mid-edit gera fastfail silencioso e pode ser lido como defeito de lote alheio** — incidente documentado na varredura #18: `build-int09-def/module_solver_solve` falhava com exit 0xc0000409 SEM mensagem de assert (vector::operator[] out-of-range IMPRIME mensagem; silêncio = falha de carregamento/linkagem), timestamp do exe coincidente com janela de EDIÇÃO ativa do sub-lote fam-trig-c ⇒ objetos MIXED entre versões B/C do header/unidade (dispatcher renomeado sin_family_solution→trig_family_solution) = ODR mismatch → fastfail. REGRA: antes de atribuir falha a um lote ou abrir item formal, faça rebuild limpo DO ALVO nesse build-dir e recompare; só depois classifique. Evidência de resolução: rebuild dedicado PASS 4.02s + tripla confirmação (build-f3 PASS, build-int09-embed PASS, rebuild PASS) ⇒ origin/v2 `884773c` SONORO e WIP atual também; nenhum gate global bloqueado. Complementa §'Higiene de medição de bytes' (que cobre bytes stale) estendendo-a a FALHAS de teste stale | forense do lead solver-engine-run + medição do mantenedor-docs; ciclos `21f922f`/`884773c` | REGISTRADO (regra operacional adotada pela casa) |


## COR — Core/engine

| ID | Item | Origem | Status |
|----|------|--------|--------|
| COR-01b (`subject_of` symbol↔function) | **Namespace único por design vs separação por kind**: `subject_of` descarta o NodeType, logo uma definição registrada para a FUNÇÃO f é consultada e chega a DISPARAR sobre o símbolo pelado f (sonda P1 medida: rewrite(symbol("f"), tabla_f) → 7), simétrico ao revés; mesmo canal de despacho para constantes catálogo pi/e/i homónimas. Guard prático hoje = aridade (símbolo tem 0 args, padrão f(x_) exige 1 ⇒ mismatch cai em recusa honesta). Separação VERDADEIRA exigiria guardar kind por entrada = mudança de semântica pública de with_rule(Identifier) ⇒ decisão humana + regen coordenado. Pin de guard de aridade entregue no lote COR-01 | sonda P1/P4b do dono COR-01; module_interaction_findings F2b/F11 | AGUARDA-DECISÃO HUMANA |
| COR-01c (canal head()) | `head(f(x))` devolve Functional nunca Symbolic (sonda P7), logo o despacho planado via rules_for(head(e).symbolic_name()) fica CEGO para funções definidas POR USUARIO — enquanto o motor rewrite() já despacha corretamente por fn_identity (P2: f(x)→7). Correção vive em src/core/head.cpp (fora do escopo de escrita do lote COR-01); gap de coordenação registrado com dono core | sonda P7; relatório COR-01; registrado como PENDENTE-COORDENACAO por decisão do orquestrador | PENDENTE-COORDENACAO — correção LOCAL em src/core/head.cpp dentro do escopo de worker core vivo; dispatch autorizado quando (i) COR-01b decidir ou (ii) o lead concordar com a mínima additive-only (campo/ramo em HeadKind ou acessor derivado sem quebrar assinaturas existentes) |
| COR-02 (=T05) | Fronteira das APIs que devolvem Expression puro — slice sound-and-unpinned ENTREGUE (OPÇÃO_A arbitrada): collect com variável não-canonicalizável ⇒ ausência alinhando com coefficient/exponent; complex_expand truncado ⇒ ausência nos dois overloads; simplify/full_simplify/best_candidate truncados por ResourceLimits ⇒ ausência com CandidateSearch{origin,forms,truncated} separando corte-orçamento de "nada-melhor-encontrado". Sonagem A/B provou masking REAL (pilha i²·x^depth publicava nó i² não-reduzido em profundidade 140/200). ZERO símbolos públicos novos, zero regen; política PINADA intocada (apart/together/cancel/factor recusa-by-identity segue como está) | failure.cpp; T05 | PARCIAL (slice entregue; política geral = DES-12) |
| DES-12 (T05 geral) | **CONCLUÍDO (`5e64eb1`)** — decisão D5=(D)+(C) executada: contrato escrito `docs/reference/contrato_des12_identidade_vs_ausencia.md` (188 linhas) com inventário API-a-API pós-decisão usando assinaturas REAIS conferidas file:line (rational.cpp:261-283/286-291/303-311; factor.cpp:95-97) e três classes R(recusa-by-identidade)/A(ausência)/L(identidade-legítima); §4 de fronteiras dá a RAZÃO estrutural arbitrada (identidade-R = "trabalho não realizado", distinguível POR PINS hoje e não por tipo; **(C) satisfeita-via-COR-02** porque APIs-R não recebem options struct e campo opcional em assinatura Expression não teria portador público = aditivo vazio — registrado como RAZÃO jamais omissão); (B) FrontierReport permanece F9/DES-01 conforme decisions.md; D01/D04/F10 intocados (:139/:186); pins rotulados `[DES-12]` aplicados em algebra_simplify_rational_test (+6/−0 comentário-exclusivo, impacto zero mensurável em function_length); zero regen e zero símbolo público novo. RESÍDUO RASTREÁVEL: comentários vizinhos em api_shape_test.cpp aguardando a frente dona — ver COAB-01 | docs/reference/contrato_des12_identidade_vs_ausencia.md; corpo de `5e64eb1`; arbitragem do orquestrador | CONCLUÍDO (resíduo em COAB-01) |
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
| DES-06 | Integrais impróprias GAUSSIANAS em ℝ (`∫₋∞^∞ e^(−ax²)·pol(x)dx`): pré-requisito dos elementos de matriz quânticos ⟨m|xᵏ|n⟩ do oscilador anarmônico; hoje `definite_integral` exige bordas racionais ⇒ NotSupported honesto (pinado no cenário `oscilador-anarmonico-perturbativo`) | tests/physics_scenarios_test.cpp (cenário OSC-PT); examples/quartic_oscillator.cpp etapa 2 | PENDENTE |
| DES-07 | Polinômios de HERMITE nativos (`H_n` fora do catálogo; base φₙ só entra como custom_function opaca, logo nenhuma integral de matriz fecha simbolicamente) | tests/physics_scenarios_test.cpp (pin de catálogo OSC-PT) | PENDENTE |
| DES-08 | Autovalores NUMÉRICOS iterativos (Jacobi/QR p/ matriz simétrica): `eigensystem` só conhece charpoly fechado — grau ≥5 irredutível cai em Abel-Ruffini (companheira de t⁵−t−1 → NotSupported, pinado), o que bloqueia estruturalmente a rota hamiltoniana-FD do oscilador anarmônico | tests/physics_scenarios_test.cpp (pin OSC-PT); examples/quartic_oscillator.cpp resumo | PENDENTE |
| DES-09 | Resolver equações TRIGÊMETRICAS simbólicas (`sin(kL)=0`, `cos(ax)=c`) devolvendo FAMÍLIAS n∈ℤ com condição: hoje Unknown+NotSupported honesto — bloqueia a quantização k=nπ/L do poço infinito como resposta do solver; alimenta docs/missao_solver_engine.md Bloco 2 | tests/modules/cross_domain_test.cpp (pin `peco-infinito-quantizacao`); report `docs/solver_engine_report_fecho.md` | PARCIAL — famílias mono-termo/afim/zeros c=0 entregues (dobras A–D, histórico no git log); resta a COMPOSIÇÃO GERAL p/ desbloquear k=nπ/L no uso pleno; gap residual = SLD-06 (interseção multi-equação; dono GM/Bloco-5) |
| DES-10 | Colapso de trig em pontos especiais `sin(0)→0`/`cos(0)→1` (sob hypothesis de argumento real): substitute+ simplify não dobra k·0 nem avalia sin/cos em 0 ⇒ ψ(0)=B e avaliação nos limites da normalização ∫₀ᴸψₙ²dx=1 não fecham | tests/modules/cross_domain_test.cpp (pin peco-BC(x=0) + peco-normalizacao-literal) | PENDENTE |
| DES-11 | Avaliação numérica/integração sobre o átomo π: `n_value`/`nintegrate` recusam amostrar expressões com `pi()` (src/numeric/value.cpp declara ausência) ⇒ E(n=2,L=1)=2π²≈19.74 e quadratura de ∫ψₙ² ficam sem camada decimal no produto; alimenta missao_solver_engine F3 | tests/modules/cross_domain_test.cpp (pins peco-energia-numerica + peco-quadratura-com-pi) | PENDENTE |

## DEC — Decisões do usuário
Registro canônico (escolhas + ordem de execução + pacote D1–D7): **`docs/decisiones.md`**.
Itens destravados por decisão já migraram para as seções de domínio acima ou foram concluídos
(histórico no git log).

## Arquivos obsoletos arquivados (não apagar histórico — mover para docs/archive/)

- docs/archive/notes_unit5_design.md — UNIDADE 5 concluída (recorrências implementadas);
  pendentes extraídos: TRG-05 (pythagorean_rule) e INT-06 (sec/sech kinds)
- docs/archive/notes_unit6_design.md — UNIDADE 6 concluída (linha √-quadrática);
  pendentes extraídos: INT-12 (multi-radical); SR-27 já coberto por INT-11
- docs/feedback.txt removido: 0 bytes desde o estágio esqueleto
- docs/archive/notes_unit7_design.md — U7 ENTREGUE; retails extraídos para a fila (INT-01 concluído em `2bf3869`; amostra final 79/89 = 88%)
- docs/archive/questionario_decisoes.md — questionário D1–D7 integralmente RESPONDIDO; registro vinculante = docs/decisiones.md §PACOTE PÓS-QUESTIONÁRIO
- docs/watchdog_log.md — fundido em docs/incidentes.md §WL-01 (stub-ponteiro no caminho original)