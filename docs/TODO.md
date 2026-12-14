# TODO universal do SymMath — fonte única UNIFICADA

Política (registrada em docs/mission_rules.md): todo trabalho pendente é registrado AQUI.
Não criar novos marcadores `TODO(...)` inline no código — no máximo um ponteiro
`"ver docs/TODO.md <ID>"` onde o contexto local exigir. Itens concluídos são removidos
deste arquivo (o histórico vive no git log e nos relatórios de missão).

Status: `PENDENTE` = gap real não coberto · `EM ANDAMENTO` = missão ativa · `AGUARDA-DECISÃO`
= depende de decisão registrada na seção DEC · `POR-DESIGN` = contrato intencional (não é dívida).

**Purga de obsoletas (2026-12-14, base `b572d29`):** rodada de limpeza cirúrgica verificada
linha-a-linha contra a árvore atual — bugs concluídos/fechados saíram da fila §1 e migraram para
§1.1 como linhas-âncora (ID + commit + evidência file:line conferidos por esta rodada); as âncoras
recuperação-base `HEAD@{unificação}` foram substituídas pelo hash EXPLÍCITO `1560c95^` (o commit
`1560c95` é o que apagou os 13 fontes; `git show 1560c95^:docs/<arquivo>` restaura o texto íntegro);
medições mantidas ficaram rotuladas com sua base de medição. Nenhuma linha de fila real foi removida:
abertos, PARCIAL-resíduo, bloqueados por decisão humana e follow-ups vivos DEC-F1..F4 permanecem.

**Purga de obsoletas (2ª passada, 2026-12-14, base `f45fd61`):** sincronização com o trabalho
landeado desde a purga anterior, com evidência file:line conferida nesta rodada. Linhas resolvidas
viraram âncoras em §1.1/§6 HIST (ID preservado por citação externa): **BUG-08/NUM-05** — DEC-07=B
landado-medido em `1703957` (a rota que o DEC-24(1) mandou seguir está EXECUTADA; opção C segue
viva via DEC-F3); **TRG-sec-csc** (`5bc728d`), **CONV-100b** (`ca44c4e`), **COR-05** (`8be92b2`),
**XDO-01/XDO-02** (`999a214`), **HY-06** (`f4e0833`). SZ-EXEMPLOS e LIBSIZE-MANIFEST-CRLF reduzidos
a âncoras apontando p/ docs/size_ledger.md / portão do manifest. Entram na fila itens medidos dos docs
de referência: bloco novo §2 SER (SER-BIN/SER-LAU/SER-CROSS-I/SER-TIGINV/SER-SUM-slice/SER-COEFF) +
DEF-EVAL/DEF-INF em §NUM + TRG-03d em §TRG (fontes: docs/reference/plano_cobertura_por_byte.md lotes
1-3 + docs/reference/gap_series_limites_wolfram.md §5); §1 **BUG-18** (anomalia
definite_integral([0,1000], e^{−x}) — registrada AINDA NÃO-investigada); §6 NUM-PREC-DOC (correção
documental aguardando commit). Nada saiu da fila real: bugs abertos, DEC-F1..F4, gatilhos
DEC-17/22/25 e bloqueios aguardando decisão permanecem.

**Unificação (varredura documental):** este documento fundiu 13 documentos-fonte de
pendências/bugs/features que foram APAGADOS da working tree no commit `1560c95`
(recuperáveis via `git log --follow -- docs/<arquivo>` / `git show 1560c95^:docs/<arquivo>` — ver tabela de
procedência na seção FINAL). Nenhum item acionável se perdeu: textos puramente históricos/medições
foram reduzidos a uma linha + ponteiro para o histórico git.

---

## 1. BUG — Defeitos conhecidos (um por linha; estado `aberto`, `PARCIAL` ou `[KNOWN-DEFECT:<ID>]`)

Bugs sem ação pendente NÃO ficam aqui: viram linha-âncora em §1.1 (ID preservado porque é citado em
outros documentos/código + commit + evidência file:line conferida).

Severidade: **S1** = resultado matematicamente falso / UB · **S2** = quebra pipeline / ausência
indistinguível de sucesso · **S3** = engana consumidor desatento (há campo estruturado) ·
**S4** = polish · **S5** = cosmético. Legado de gravidade dos findings originais:
CRÍTICO→S1, ALTO→S2, MÉDIO→S3 (docs/module_interaction_findings.md — apagado na unificação;
restaurar via `git show 1560c95^:docs/module_interaction_findings.md`).

| ID | Sev | Área | Entrada → atual vs esperado | Causa-suspeita (file:line) | Evidência | Estado |
|----|-----|------|------------------------------|---------------------------|-----------|--------|
| BUG-05 (=F6) | S2 | calculus/differentiate | (a) sobrecarga com RewriteTable devolve NULL onde irmãs devolvem identidade (política oposta no MESMO módulo); (b) ordem simbólica descartada em silêncio sem FailureKind (`derivative_orders` total_order=0 p/ ordem `n`); (c) parciais mistas: canonical Derivative guarda só ordens, variáveis do DiffVar perdem-se (=COR-06) | src/calculus/differentiate.cpp (+ diff_detail.cpp); derivative_term() | probe p5_deriv_limit (findings F6) | PARCIAL — (a) políticas UNIFICADAS entre sobrecargas em `53bcaf3` (pins gr-F6 calculus_derivative_limit_test.cpp:435+: as três sobrecargas concordam em forma; ordem negativa = trap consistente; suíte verde nesta HEAD); resíduo (b) ordem simbólica descartada sem FailureKind: ARBITRADO (§3 DEC-24 @`bb7bbb0`) — overload ADITIVO `try_derivative_orders(expr, orders&, FailureKind&)` **LANDEADO `8e6bcec`** (reporta InvalidArgument p/ ordem não-Rational/fracionária (denominador≠1)/fora-do-intervalo e Derivative malformado; API antiga intocada, pin gr-F6 do silêncio segue válido; +432 B medido differentiate.cpp.obj HY-03); (c) tracked como COR-06 PENDENTE |
| BUG-07 (=F9) | S2 | linalg/matrix ↔ solver ↔ patterns | `try_matrix` relê List-aninhada de solver `{{1},{−1}}` como matriz 2×1 (ambiguidade de tipo); matriz 0×0 legítima (`block(span(2,1),all())`) vira null na ponte; `replace_part(expr, long long, …)` usa índice cru sem política D-index | src/linalg/matrix.cpp try_matrix/to_expression; src/engine/patterns.cpp replace_part | probe p7_matrix (findings F9) | `[KNOWN-DEFECT:SLD-04]` — tag de origem F9 adiada conscientemente (QV2 item 4); 0×0 e índice tipado seguem junto de DES-01/LONG-03; a leitura antiga de §MAT MAT-06 ("EXECUTÁVEL na fase 2 de DEC-05(C)") versus SLD-04/QV2-4 foi ARBITRADA (§3 DEC-19 @`bb7bbb0`): PREVALECE QV2-4=B — a leitura "fase 2 executável" é inválida PARA A TAG (DEC-05>C nota transversal já amarrava a tag a DES-01/LONG-03; a fase 2 executou o que dispensa nó: MAT-03 landed+pinado tests/linalg_test.cpp:876-957); rota agora = KNOWN-DEFECT mantido + gatilho observável (consumidor/dispositivo concreto ou DES-01 landeado); slice candidato independente: overload ADITIVO replace_part(expr, Index, …) sem necessidade de tag |
| BUG-10 (=F12) | S3 | core/trap ↔ headers públicos | Sob `-DSYMMATH_NO_EXCEPTIONS` todo "lança std::domain_error" documentado vira abort 0xC0000409 SEM mensagem nem FailureKind; fábricas hot (Index/ordem/coordenada) sem variantes try_* ligadas a FailureKind::InvalidArgument | include/symmath/core/index.hpp + include/symmath/linalg/matrix.hpp + include/symmath/calculus/differentiate.hpp + src/core/trap.cpp | probes p7b_traps processos isolados (findings F12) | ARBITRADO (§3 DEC-24 @`bb7bbb0`): primeiro ALINEAMENTO DOCUMENTAL (headers declaram comportamento NO_EXCEPTIONS = SYMMATH_TRAP(contexto,tipo)+abort; achado: o gancho SYMMATH_TRAP já transporta contexto — src/core/trap.cpp:19-27 — logo "SEM mensagem" é parcialmente impreciso); variantes try_* das fábricas quentes ADIADAS c/ gatilho (consumidor embarcado precisando recuperar de argumento malformado) — superfície pública não cresce sob prioridade-TAMANHO |
| BUG-11 (=F13) | S3 | engine/composition | `compose/nest/nest_while/map_terms/fold_left/fixed_point/select_subexpressions/map_thread` devolvem identidade/vazio SEM canal de falha (diferente de transform/rewrite honestos); `compose` viola literalmente o contrato "f3(f2(f1(e)))" (0 chamadas medidas); `nest_list(e,0,f)=={}` (mínimo coerente {e}) | src/engine/composition.cpp | probe p9_engine (findings F13) | PARCIAL — núcleos verificados RESOLVIDOS na HEAD por sonda+pins nesta rodada: compose aplica TODAS as etapas na ordem documentada f3(f2(f1(e))) (pin api_shape "compose_functions executa de dentro para fora"); nest_list(e,0,f)=={e} (mínimo coerente); RESÍDUO: rotas iterativas (fixed_point/nest_while/map_thread/select) seguem SEM canal de falha —gap intencional documentado no cabeçalho do próprio src/engine/composition.cpp (assinaturas puras Expressions-only; overflow devolve última forma observável); unificação do canal exige superfície nova ⇒ questão de design, não patch; ARBITRADO (§3 DEC-24 @`bb7bbb0`): slice ADITIVO viável no padrão DEC-15 (`fixed_point_with_status`/`nest_while_with_status` + CompositionOutcome{converged, iterations_used}) MAS ADIADO c/ gatilho (consumidor concreto precisando de info de convergência ou lote engine dedicado) — comportamento atual determinístico e documentado no cabeçalho (src/engine/composition.cpp:4-7); ZERO mudança de assinatura nas rotas existentes |
| BUG-18 | S2→S4-resolvido | numeric/integrate | `definite_integral([0,1000], e^{−x})` publica `NonIntegrableSingularity`+`InvalidArgument` embora o integrando seja suave e o intervalo compacto ([0,10] converge e devolve valor — probe K2) | src/numeric/integrate.cpp:182-186 (critério local insatisfatível por ruído quando W ≳ 15·tol/eps ⇒ subdivisão infinita) + :129-134/:145/:397 (NaN de conversão long-long rotulado Halt::Singularity — alegação não-provada); FIX `d9df354`: piso de ruído no aceite + exaustão de representação → EvaluationLimit honesto | probe C5/N03 numeric-evidence id `C5-[0,1000]-exp(-x)-numerico`; reprodução+correção medidas em tmp/build-bug18 (antes evals=963 non-integrable-singularity; depois Converged 0.999999999999999 vs mpmath dps=60) + cenário bug18_janela_larga_convergente (controles negativos de recusa preservados) | **CONCLUÍDA** — causa-raiz dupla diagnosticada e corrigida (não era confusão Halt::Budget/Singularity: era critério numericamente insatisfatível + NaN-de-conversão rotulado como polo); goldens intocados, ctest 29/29 (`d9df354`) |

| BUG-19 | S4 | algebra/simplify | `full_simplify` NÃO reduz diferenças de termos semelhantes com expoente fracionário: `pow(x,1/2)-pow(x,1/2)`, `2·(½·p)-p` e `p-p` (p=x^{-1/2}) permanecem nao-canonicalizados (zero estrutural falha; inteiros como x-x/x²-x² REDUZEM corretamente) | src/algebra/simplify* + foldings de Mul com coeficiente racional aninhado (probe medido tmp→removido: saída `add(mul(2,mul(1/2,pow(y,-1/2))),mul(-1,pow(y,-1/2)))`) | probe dsolve fase .2 (prova de d/dx[2√x]=x^{-1/2} bloqueada; contorno conservador local em src/solver/ode_exact.cpp combinador de termos semelhantes) | aberto — afeta QUALQUER consumidor que prove identidades com potências fracionárias (derivadas de √, integrais)
| BUG-20 | S4 | core/expression/nodes | `pow(pow(y,1/2),-1)` não colapsa para `pow(y,-1/2)`: a forma canônica de 1/√y é representada ANINHADA, impedindo casamento estrutural entre formas equivalentes (medido na fronteira do resolutor EDO: ∫dy/√y → prova dG/dy==1/g falha só por isto) | normalização de Pow em Make/make_pow (expoentes racionais multiplicados quando base é Pow); evidência: probe fase .2 (`one/sqrt(y) = mul(1,pow(pow(y,1/2),-1))`) | probe dsolve fase .2 | aberto — gatilho de correção: qualquer prova simbólica sobre domínios com raízes (EDO separável y'=√y pinado como ResourceLimit até lá)
### 1.1 Bugs CORRIGIDOS (histórico — detalhes no corpo do commit citado; restauráveis via `git log`)

| ID/Golden | Defeito | Correção |
|---|---|---|
| gr-X01/X01b | slot `im` de complex_number guardava `constant("i")` ('0+ii', \|i\|=√(i²) falso) em quadratic_roots E cardano_detail | `conjugate_pair`: slot im = coeficiente REAL canônico (cross_domain_report, caso 3) |
| gr-X03 | header de solve.hpp prometia `substitute(vector<Replacement>)` inexistente | sobrecarga aditiva em structural.{hpp,cpp} |
| gr-X04 | `integrate_iterated` devolvia NotSupported sempre | dobra interna→externa com estágios FTC-formais sob oráculo; ConstantPolicy::None interno; ConditionalUnchecked em borda simbólica |
| gr-X05 | `compose_series` sem resíduo interno usava base errada no O(...) (grau ≥ ordem retido sob O menor) | ramo !inner usa known_body(inner_series) |
| param-audit bug | `num_detail::combine` descartava operando não-amostrável como elemento neutro (parâmetro `a` virava 1 em silêncio → número fabricado) | propagação estrita de nullopt + golden `otimizacao-parametrica-ausente` |
| SOLV-001/002 | falsas completudes do solve (auditoria soundness) | agente fix-solv001 (docs/audit/failures.jsonl; landeado antes das fases do engine) |
| SOLV-D1/SM-1 | `proven_empty` enganoso em multiplicidade (x²+2x+1) | corrigido ANTES de F1, commit `26b2416`, auditado linha-a-linha pelo lead |
| BUG-13 (=SLVF-001/ficha SHC-SLV-01) | dobras trig B/C publicavam geradores auto-referenciais sob Complete (binder fixava `integer(symbol("k"))` na própria incógnita ⇒ raiz FALSA π/(1−2π) sob sin(k)=0) | `family_parameter()` (k→n fallback, colisão ⇒ ausência honesta DEC-04=B) nas dobras mono/afim + grupo famE de testes (esperado via mpmath dps≥60); commit `02cfd5b`; corpus net_solve (domínio default) intacto |
| BUG-01 (=F1) | S1 · core/expression: `operator==` conflacionava +∞/Indeterminate, −∞/+∞, approx(0.5)==approx(0.25), f[x]==g[x] (fn_identity ignorado) | CORRETO em `53bcaf3`: expr_equal compara extended_kind / numeric_payload bit-exato / fn_identity — verificado na árvore atual src/core/expression.cpp:436-460; resíduo `try_fn_kind()` virou BUG-16 (fechado POR-DESIGN DEC-16) ⇒ **sem ação pendente** |
| BUG-02 (=F2-a) | S2 · core/head: `head(Expression())` devolvia Head::Rational indistinguível de number(7) | CORRETO em `53bcaf3` (F2): rejeição EXPLÍCITA nomeada; pins EXPECT_REJECT tests/core_integrity_test.cpp:310 + engine_rewriting_test.cpp:318; resíduo símbolo↔função permanece COR-01b/c NO-GO (§COR) |
| BUG-04 (=F5) | S3 · algebra expand∘factor∘simplify: `factor(e)`≠null enquanto `factor_list(e)=={}` (contradição interna "sem fatores") | VERIFICADO-RESOLVIDO por sonda: factor(x²−1)=(x−1)(x+1) coerente c/ factor_list=2 e irredutível x²+x+1 devolve a ORIGINAL nos DOIS canais — sem contradição observável; bissect/pin de regressão formal NÃO feito (vira card novo se o revisor quiser) |
| BUG-06 (=F8 parcial) | S1 · solver/solve projections: `LinearSolution::unique()==true` com failure=NotSupported e consistency=Unknown | CORRETO desde `53bcaf3`: unique() exige failure==None ∧ Consistency::Consistent ∧ núcleo vazio ∧ sem condições publicadas — verificado src/linalg/solve.cpp:905-911; ponte gr-X03 corrigida; resíduo = BUG-17 (fechado) |
| BUG-12 (LIN-RECT-UB) | S1 · linalg/solve: rhs retangular racional passava o reject e indexava `rhs[row]` OOB (UB potencial) | FECHADO por decisão (§3 DEC-14): REJECT nomeado `require_square` é o contrato final (landeado `06d9df8`; verificado src/linalg/solve.cpp:38); variante ACCEPT CLOSED = FEATURE (rank/análise), não correção — demanda futura abre card dedicado |
| EQU-001 | `collapse_hit` invertido em trig_identities | fix-s1-lote landed |
| EQU-002 | política x^0 (rebaixado a decisão) | resolvido via DEC-09=A (ver §DEC) |
| CAL-002 | limite bilateral √x→0 sem condição | mitigado via DEC-10=C (golden pin; A agendado, ver §DEC) |
| CAL-003 | ∫tan sem conditions (assimetria c/ ∫1/x) | DEC-11=A landed `c9c48e7` — coletor geral por argumento-de-função-de-domínio-restrito |
| BUG-14 (=ALG-001 / ficha SHC-ALG-02) | S1 · algebra/apart: quociente Q(x) descartado e `apart_report` publicando failure=None (SUCESSO falso) | CORRETO em `1fb9432` (§3 DEC-12): struct ProperPart publica decomposição COMPLETA Q(x)+Σ Kᵢ/(x−rᵢ) — verificado src/algebra/rational.cpp:263-296; REPIN no MESMO lote (golden tests/algebra_simplify_rational_test.cpp:1092 + nota docs/reference/contrato_des12_identidade_vs_ausencia.md:62); corpus net hoje tests/net_corpus.hpp (ALGN-R01/R02 sem known_defect); fichas vivos em docs/audit/shortcut_failures.jsonl |
| BUG-15 (=ALG-003 / ficha SHC-ALG-07) | S2-candidato · engine/rules ↔ core/equivalence: presets "identidades seguras" publicavam 0*(1/x)→0, x*x⁻¹→1, 0⁰→1, x⁰→1 | CORRETO em `12286d3` (§3 DEC-13): guardas estruturais exigem base comprovadamente não-nula — verificado src/engine/rules.cpp:60 (`ctx.assumptions.has_nonzero(base)`) + overload aditivo transform(...,assumptions); 0⁰ recusado em toda parte; net ALGN-R03 verde sem known_defect; probe registrado: has_nonzero NÃO infere forms ⇒ recusa honesta |
| BUG-16 (=F1 resíduo) | S3 · core/expression: `try_fn_kind()` devolve Some(FnKind::None) p/ nó Fn custom | FECHADO POR-DESIGN (§3 DEC-16): convenção MANTIDA e pinada (tests/core_expression_test.cpp:114 gr-F1), distinguível via fn_identity(); padrão composto de referência src/algebra/structural.cpp:467-470; superfície pública nova REJEITADA |
| BUG-17 (=F8 resíduo) | S2 · solver/solve projections: `solve_values`={}/`find_instance`=nullopt para ProvenEmpty E para NotSupported | CORRETO em `fc77821` (§3 DEC-15): ProjectionStatus+SolveProvenance+`solve_values_with_status`/`find_instance_with_status` ADITIVAS — verificado include/symmath/solver/solve.hpp:101-140; APIs antigas intactas rotuladas lossy; nota política 2026-12-14: variante DE ASSINATURA foi considerada MAS NÃO escolhida (direção aditiva vinculante pela retomada) |
| BUG-03 (=F3) | políticas de fora-de-alcance para o MESMO Index: part()→nulo vs Matrix::at/block→reject | FECHADO integralmente: (a) `53bcaf3`; (c) `8254bf4`; resíduo (b) SELADO POR-DESIGN (§3 DEC-20 @`bb7bbb0`) — divergência intencional por PAPEL: extração devolve ausência nula (include/symmath/algebra/structural.hpp:18-20), coordenada é entrada inválida com reject nomeado + escape try_at (include/symmath/linalg/matrix.hpp:52-57); unificar violaria um dos dois contratos publicados; nenhum canal silencioso |
| BUG-09 (=F11) | gates assimétricos identifier_generator↔definitions; rules_for sensível a Origin | VERIFICADO-RESOLVIDO na HEAD: portões simétricos p/ tokens Generated (landed `53bcaf3`; src/core/nodes.cpp:128-137; pin gr-F11 tests/core_symbols_test.cpp:82-92); sensibilidade a ORIGEN em Identifier::operator== SELADA POR-DESIGN documentada (src/engine/definitions.cpp:26; pin tests/engine_runtime_test.cpp:363; visível via Identifier::origin()) — §3 DEC-24 @`bb7bbb0` |
| BUG-08 (=F10) | S3 · numeric/value ↔ solver/numeric: `BoundedValue`/`Approximation` sem conversor; `Approximation{}` lido como zero mágico; contêineres numéricos sem FailureKind distinguível; `n_value(digits≤0)` sem trap | CORRETO em `1703957` (contêineres/status desde `642e269`, F10): `approximation_of` preserva BoundKind verbatim + error=(upper−lower)/2 em aritmética racional exata (src/solver/numeric.cpp:192-199); `trusted_value` neutraliza o zero mágico (include/symmath/numeric/value.hpp:75; src/numeric/value.cpp:62); distinção vazio×NotSupported×InvalidArgument pinada nos três contêineres (tests/numeric_solver_test.cpp:483-485); trap digits≤0 (src/numeric/value.cpp:68 reject; guardas ESP32 medidas no lote). DEC-24(1) @`bb7bbb0` ordenou seguir pela rota já decidida — essa rota está EXECUTADA e conferida por esta purga; resíduo = opção C somente (DEC-F3, fila viva) |

---

## 2. FEAT — Features / técnicas a implementar

Cada linha: gatilho · API afetada · critério de pronto · decisão que bloqueia (quando houver).

### INT — Integração simbólica (fontes fundidas: integracao_roadmap L1–L12, residual_inventory, parametric_audit)

MÉTRICA DA AMOSTRA G&R vigente: **79/89 (88%)** — medição HISTÓRICA da varredura #28 (base
`1fc9e46`, ZERO flips em qualquer direção; NÃO re-medida desde então). Meta da casa ≥80%
ALCANÇADA. Teto real
da amostra 86/89 (elípticas permanentemente FORA por Liouville). Regenerável compilando
`tools/gr_probe.cpp` contra `tools/gr_sample.tsv` (os dois presentes na árvore; o executável é artefato
de build, não versionado).

| ID | Item | Gatilho/API | Critério de pronto | Bloqueio | Status |
|----|------|------------|--------------------|----------|--------|
| INT-05 | WEIERSTRASS t=tan(x/2) p/ racionais de sen/cos (SR-66/67, famílias 2.55x): framework novo de substituição simbólica OU versão mirada linear-fracionária (N2=OPCAO_C备选) | calc_detail/integ_detail; motor subst+Jacobiano | SR-66/67 fecham por derivação confirmada | decisão de escopo dedicada (N2=OPCAO_A diferiu; meta batida) | AGUARDA-ESCOPO |
| INT-08 | L6-COMPLETA: recorrências trig/hiperbólicas restantes + sub-substituições combinadas | integ pipeline | — | HOLD POR ESCOLHA DO USUÁRIO (motivo técnico defasado: CAL-001 `d980b5c`, CAL-003 `c9c48e7`, SOLV-D1 `26b2416`; extensão além da meta) | HOLD-usuário |
| INT-11 | Candidatos esforço-médio pós-meta: SR-27/SR-86 (já resolvidos历史), recorrências quadrática/√Q (SR-14 roteamento + SR-33), racionalizadora u=√x (SR-29, família 2.21x) | split_reciprocal aceitar Pow(base,−k) (SR-14 bônus autorizado, vizinhos anti-SOLV-003 obrigatórios); U6-extensão | goldens por SR + M-DERIV | HOLD POR ESCOLHA DO USUÁRIO | HOLD-usuário |
| INT-12 | Normalização MULTI-RADICAL: duas bases sqrt distintas no mesmo denominador (ex.: 1/(√(1+x)·(1+x)); Hermite-parciais com radicais) | canon/integ | formas fecham por oráculo | HOLD POR ESCOLHA DO USUÁRIO | HOLD-usuário |
| INT-PAR | Gaps paramétricos declarados (auditoria paramétrica): (a) polynomial_gcd sobre Q(parâmetros)[x]; (b) limit((x²−a²)/(x−a), x→a) e series em ponto simbólico (só pontos notáveis racionais hoje); (c) ∫ln(x²+a²) exige decisão de ramo (casa DEC-04/QV2) | algebra-poly-core; limit/series; integ_detail | goldens por caso ou ausência honesta mantida | (c) aguarda política de ramos completa | PENDENTE |

Roadmap L1–L12: níveis 1–6 CONCLUÍDOS (campanha G&R encerrada; snapshot histórico
recuperável: `git show 1560c95^:docs/integracao_roadmap.md`); L7–L9 (partes LIATE,
frações parciais cover-up, divisão imprópria) implementados e citados no README; L10
(substituições Euler/racional — fase exploratória) absorvido pelo par INT-05/INT-11;
L11/L12 = LONG-01/LONG-02 acima.

### TRG — Trigonométricas/inversas/especiais

| ID | Item | Status |
|----|------|--------|
| TRG-04b (`trig_factor_aggressive`) | Extensão ADITIVA reservada: regras inversas de ângulo-duplo incondicionais sobre o MESMO pipeline de fatoração. REJEITADA na primeira onda (porta dupla p/ identidade já estabelecida em simplify/trig_reduce); reavaliar só com caso concreto que those não atenda | REJEITADA-MANTIDA (decisão do usuário; comentário de fronteira src/algebra/trigonometric.cpp ~:355-362) |
| TRG-03d | Colapso de constantes em centro≠0 (e¹=e; valores notáveis em π/2): séries Maclaurin exp@1 / sen@π/2 hoje devolvem null (probes P05/P06); depende de tabela de valores-notáveis fora-de-zero (~CAT-scale) | **PARCIAL `9bb5c24`** — e^1=e + coeficiente constante-exato-sem-Fn fecha eˣ@1 o5; INCLUE correcao de DEFITO do termo linear em centro!=0 (taylor((x+1)^2+x,@2) publicava 11+7x; certo 11+7(x-2)+4(x-2)^2) com teste de regressao dedicado. cos@1 permanece fatia estreita pinada; valores notaveis fora-de-zero viram SER-NOTABLE. |

### SLD — Solver/álgebra linear

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SLD-04 | Tag de origem na ponte Matrix↔Expression + encoding 0×0 (gap F9) — tag F9 exige REPRESENTAÇÃO no nó; adiada p/ DES-01/LONG-03; replace_part/Index tipado segue adiado junto | module_interaction_findings F9; decisiones DEC-05 | ADIADO CONSCIENTEMENTE (QV2 item 4) CONFIRMADO como rota vigente por arbitragem (§3 DEC-19 @`bb7bbb0`): contradição c/ leitura "MAT-06 fase 2" resolvida em favor de QV2-4=B; gatilho de antecipação = consumidor/dispositivo concreto ou DES-01 landeado; slice candidato independente (não autorizado automaticamente): overload ADITIVO replace_part(expr, Index, …) que dispensa tag |
| SLD-05 | Sistemas lineares multi-incógnita NÃO-racionais (símbolos livres em rat_detail); machinery `parametric_linear_root` disponível desde `08a3ce8` — NÃO há bloqueio técnico | parametric_audit | HOLD POR ESCOLHA DO USUÁRIO (QV2) |
| SLD-06 | Interseção multi-equação estendida a radicais/símbolos (candidatos cruzados exigem canal conditions+subst-canônica >60 LOC sobre canon_rat_functions_equal); SKIPADO no sub-lote F1 | dossier F1 poly; DONO arbitrado = onda GM/Bloco-5 | PENDENTE (dono GM/Bloco 5; revisitar unificação c/ replace_variable_node privado quando infra genérica de substituição landear) |
| SLD-07 | Vizinhos forma FATOREADA (`tan((x−a)^2+b)` etc.) caem em NotSupported por limitação `read_x_term` pré-existente — face distinta da dobra D | report canônico §5 bullet 3 (`cbd34f1`) | PENDENTE |
| SOLV-F3 (Bloco-3 exp/log) | Solve exponencial/logarítmico: injetividade exp(a)=exp(b)⇔a=b (Real-first), log sob positive; `exp(ax+b)=c`→(log c−b)/a sob positive(c)∧nonzero(a); `a^x=c`→log(c)/log(a) sob positive(a)∧nonzero(a−1) (base-1 casus publicado); expoente possivelmente-nulo exige nonzero(n) (coerente DEC-09=A, DEC-S2); fallback bounded_roots rotulado nunca promovido (F10). Critério: ~20 goldens red→green (catálogo exp/log do plano-canônico, recuperável em `git show 1560c95^:docs/missao_solver_engine.md` §§(b)F3/(c)) | missao_solver_engine Bloco 3; DEC-S1=A/DEC-S2 registrados (§PACOTE) | ADIADO por decisão vinculante — reavaliar depois de F1+F2+arena |
| SOLV-F4a (EDO simbólica 1ª ordem) | Pipeline solve+integrate+substitute w/ CI por constante (caso-gatilho cilindro validou o padrão); verificação por ORÁCULO DE DERIVAÇÃO F′−f≡0; superfície preferencialmente ZERO nova (DEC-S3=A: pattern documentado + helpers internos) | missao_solver_engine Bloco 4 | ADIADO (idem SOLV-F3/F5) |
| SOLV-F4b (BVP/autovalores) | ψ″+k²ψ=0 + BCs → k=nπ/L: depende de F2 (famílias n∈ℤ) + DES-10 (colapso sin/cos em pontos especiais) + trig_reduce automático no integrando | missao_solver_engine; pins test-box em physics_scenarios_test | ADIADO (sequência F2→F4-BVP pinada) |
| SOLV-F5 (General Solution Manager) | Entidade interna solution_manager: união/interseção de SolutionSets entre domínios; registro de parâmetros livres (k,n,C — colisão de C's entre integrais do MESMO sistema é o caso-gatilho do test-cilindro); agregação de restrições de validade p/ ReductionResult.statement; apply de IC/BC discretiza família. Superfície pública ZERO preferencial | missao_solver_engine Bloco 5 | ADIADO; pré-requisitos: SM-1 ✓ resolvido (`26b2416`) + COR-05 ✓ executado (`8be92b2`) |

Ordem de execução do engine (binding quando retomado): F1 → F2 → F3 → F4a → F4b → F5;
contratos por família + goldens dourados completos recuperáveis no corpo antigo do plano
(`git log --follow docs/missao_solver_engine.md`).

### MAT — Matrizes/álgebra linear

| ID | Item | Origem | Status |
|----|------|--------|--------|
| MAT-06 | Tag de origem List-solver vs List-matriz (encoding 0×0 adiado c/ DES-01; DEC-05=C) — MESMO item material de SLD-04 (§SLD), não duplicar trabalho | module_interaction_findings F9 | ADIADO JUNTO A SLD-04 conforme §3 (DEC-05 + QV2-4=(B)); CONTRADIÇÃO DE FILA RESOLVIDA por arbitragem (§3 DEC-19 @`bb7bbb0`): a leitura alternativa "EXECUTÁVEL na fase 2 de DEC-05(C)" é INVÁLIDA para a tag — a fase 2 executou MAT-03 (ConditionallyInvertible landed+pinado tests/linalg_test.cpp:876-957), que dispensa representação no nó |
| MAT-07 | `matmul` sem canal FailureKind — reavaliar se um dia precisar de motivo estruturado | parametric_audit | POR-DESIGN |
| MAT-NOTA | DO NOT usar `matmul` como verificação algébrica (composição estrutural pura sem semântica de igualdade) — usar expand+equivalent | parametric_audit | nota permanente (registro aqui p/ não se perder da auditoria apagada) |

### XDO — Domínios cruzados

| ID | Item | Status |
|----|------|--------|
| XDO-01/XDO-02 | Canais derivada/limite vetor/List | FECHADO por N4=OPCAO_A (`derive_vector`/`limit_vector` aditivos com FailureKind propagado, `999a214`; âncora §6 HIST) |
| XDO-03 | Motor pleno de bordas simbólicas em integrais DEFINIDAS (FTC plena ε-δ/engine de limites + convergência por faixa); iteração sobre região com oráculo ConditionalUnchecked landed (`f220b75`) — resta a FTC ε-δ plena | ENFILEIRADO NA ONDA QV2; despacho serializado c/ XDO-07 (mesmos arquivos src/calculus/integ_detail.cpp + integ_closure.cpp) |
| XDO-04 | Álgebra completa de séries compostas (reindexação ComposeSeries Wolfram) | ENFILEIRADO (baixa prioridade; território disjoint src/calculus/series.cpp) |
| XDO-05 | Unificação das representações de i: nó `Complex(0,k)` vs átomo `constant("i")` | POR-DESIGN (DEC-02=A adia; reabrir via DEC-02=B se requisito no dispositivo) |
| XDO-06 | Canal genérico container-aware (OPCAO_B de N4) | ADIADO CONSCIENTEMENTE (cluster F9/DES-01; mesma linha SLD-04) |

Cross-referências (não duplicar): raízes complexas no caminho numérico → NUM-04; ilha aproximada
complexa → CPL-04/NUM-05; LP com entradas não-racionais → MAT-02; AST não tem nó Integral inerte
(contrato fixado por golden xd8).

### NUM — Numérico

| ID | Item | Origem | Status |
|----|------|--------|--------|
| NUM-01 | Trace da bisseção/nintegrate ligando record_trace declarado ao caminho real | NumericOptions.record_trace | EM ANDAMENTO (missão tracing-transversal, unidade NUMERIC em revisão) |
| NUM-04 | Verificação numérica de RAÍZES COMPLEXAS: grade de roots.cpp cega p/ pares complexos (roots.cpp:177) — solve devolve complex_number mas bounded_roots nunca testemunha; gancho disponível: complex_abs/conjugate p/ cheques exatos z·z̄=\|z\|² ∈ ℝ; pleno exige Numeric c/ imag (=D-complex-2/CPL-04) | complex_analysis §2; cross_domain XD7c | PARCIAL — pares conjugados de QUADRÁTICAS fecham EXATOS por fórmula no caminho numérico nroots (`16a2ed4`; pin tests/numeric_solver_test.cpp:638-655: x²+1 ⇒ ∓i com complete=true legítimo por Σ multiplicidades==grau); pontos restantes da grade cega (Cardano complexo no núcleo numérico, grau≥3 geral, \|p(z)\|≈0 em z∈ℂ) permanecem GAP-FORMAL ⇒ CPL-04/CPL-13 |
| NUM-05 | DEC-07=B: conversor honesto approximation_of(BoundedValue) preservando BoundKind + FailureKind nos três contêneres + traps digits≤0 (=BUG-08); C (allow_approx default-off) só após avaliação com guardas ESP32 registradas | decisiones DEC-07 | **CONCLUÍDO (opção B)** — `1703957`: approximation_of preserva BoundKind verbatim + error racional exato; trusted_value neutraliza zero mágico; vazio×NotSupported×InvalidArgument distinguíveis nos três contêineres (pin tests/numeric_solver_test.cpp:483-485); trap digits≤0 landed src/numeric/value.cpp:68; guardas ESP32 medidas no lote. C (allow_approx default-off) só após avaliação = DEC-F3 (âncora completa §1.1 BUG-08) |
| NUM-ODE | ODE: sistemas acoplados, ordem≠1, Adams/BDF/extrapolação — GAP declarado src/numeric/ode.cpp:12 | conformance §1.15/§2 item 11 | PENDENTE (paralelizável) |
| NUM-OPT-CONST | Otimização com restrições (min s.t. constraint) — ausência estruturada hoje | conformance §1.15 | PENDENTE (fora da trilha atual) |
| NUM-LIM-SQUEEZE | Esmagamento: lim(sen x/x, x→0)=1 — RESOLVIDO por rota geral [GLD-01] (série+termo-líder, `leading_quotient_limit` em src/calculus/limit_detail.cpp): sen x/x=1 provado + 13 vizinhos fechados (ver docs/size_ledger.md §9.11); CPL-08/CPL-09 permanecem fast-path simbólico; multivariado = NotSupported permanece (gap src/calculus/limit.cpp:118) | conformance §1.11 L-honestos/D-limitação | PARCIALMENTE RESOLVIDO (`f6ba677`; multivariado pendente) |
| LIM-GLD-GAPS | Resíduos da técnica geral GLD-01 (ausências honestas mapeadas na tabela de variantes da missão): (a) coeficiente simbólico dentro de `Mul` aninhado (`a·sen(a·x)/x@0` real a², shape-dependência §3 #14 do shortcut_masking_report — exige pré-canonicalização flatten antes do gate); (b) expoente simbólico `((1+x)^a−1)/x@0` real a — Pow com expoente não-inteiro fora do catálogo de diferenciação; (c) parâmetros simbólicos na rota geral (eval_at só reduz a Q — cobre hoje via fast-paths CPL-08/09) | docs/audit/shortcut_masking_report.md §3 #13/#14; probe tmp/hclim (A05/B08) | ADIADO COM GATILHO (§3 DEC-25 @`bb7bbb0`): ausência honesta definitiva enquanto não-gatilhado — fast-paths CPL-08/09 cobrem coeficientes estruturais; rota de coeficiente simbólico adiada (custo na ordem do lote GLD-01: +1088 B compilados medidos §9.11); gatilhos = card concreto ou canonical-kernel ganho redução paramétrica; revisão forçada na próxima QV |
| NUM-CONTOUR | nintegrate_contour: ausência declarada (núcleo sem avaliação complexa) — depende de ilha Complex | conformance §1.15 | PENDENTE (dep CPL) |
| NUM-MULTIRANGE | integrate_definite multi-range com limites dependentes: failure declarado (gap src/numeric/integrate.cpp:13) — casa c/ XDO-03/DEC-03 | conformance §1.15/§1.16 | PENDENTE |
| DEF-EVAL | integrate_definite c/ primitivas Closed NÃO-polinomiais (log/exp/racional) em bordas finitas racionais — hoje só polinômio fecha (probes F2/F3/F5/F6=unevaluated reconfirmados na HEAD); wiring F(b)−F(a) (primitivas já existem; log(e)=1 local): fecha def56-14/15/16/17/19/29/30 (~7 casos — maior destravamento absoluto); negativos 50–56 DEVEM permanecer divergent/recusa | docs/reference/plano_cobertura_por_byte.md §2 rank 1 + §5 (medido 89fb390; probe HEAD `71b2b9b`) | **CONCLUIDA-fatia `9bb5c24`** — F(b)-F(a) simbólico sob guarda `is_closed_form`; fecha def56-14/16/17/29/30 conferidos contra mpmath dps>=60; negativos def56-53/54 permanecem recusando. Gap novo: bordas CONSTANTES indecidiveis vs gate CAL-001 -> DEF-EVAL-CST. |
| DEF-INF | integrate_definite c/ borda ±∞ = limite da primitiva (canonical `positive_infinity()`+limit() já existem): fecha cross39-10/16a (-16b incerto) | docs/reference/plano_cobertura_por_byte.md §2 rank 4 + §5 | **CONCLUIDA-fatia `9bb5c24`** — limite da primitiva + `ray_pole_status` + cauda exponencial afim; fecha cross39-10 (polo na semirreta => Divergent PROVADO como controle) e cross39-16a; lim e^-x@+inf=0. -inf aberto; gaussianas DES-06 HOLD. |
| DEF-EVAL-CST | Resíduo da linha DEF-EVAL: bordas CONSTANTES opacas (`euler()`, `pi()`) em integrate_definite. Medido na HEAD da missão exec3 (probe tmp, numeric-evidence): ∫₁ᵉdx/x devolve unevaluated/NotSupported embora a primitiva log(x)+C exista, log(e)=1 JÁ dobre via local_identity_fold (src/calculus/calc_detail.cpp:338) e log(1)=0 pela tabela — o bloqueador NÃO é técnico: src/calculus/integrate.cpp:1295 exige AMBAS bordas Rational antes do wiring F(b)−F(a), e o gate CAL-001 (`has_interior_pole`, src/calculus/integ_detail.cpp:1000) só aceita limites Racionais — não há ordenação de constantes opacas no motor (grep: nenhum comparador de constantes). OPÇÕES p/ decisão humana: (A) publicar FTC-formal sob ConditionalUnchecked p/ bordas Constant-foldáveis (precedente casa: gr-X04/XDO-03 estão exatamente nesse canal); (B) Closed pleno apenas quando o integrando é estruturalmente LIVRE de polos (ex.: eˣ em [0,e] — node_has_interior_pole retorna false sem precisar ordenar bordas) e ConditionalUnchecked nos demais (composta A+B, fatia medida ~+300–600 B est.); (C) manter ausência e registrar POR-DESIGN. Recomendação da missão: A+B (canal já existe, aditivo comportamental, zero mudança de assinatura). Fecha def56-15 (=1 exato) e família de bordas constantes racionais-em-e/π | docs/TODO.md linha DEF-EVAL (gap registrado no lote 9bb5c24); probe exec3 rodada 3 | AGUARDA-DECISÃO (avaliação da missão exec3 feita: fatia honesta existe, escolha de status/canal é decisão de design — regra dura "decisões pendentes não são tomadas por você") |

### SER — Séries (bloco novo da 2ª purga; fontes fundidas: docs/reference/gap_series_limites_wolfram.md §5 + docs/reference/plano_cobertura_por_byte.md §2/§5 — ranking cobertura-custo, lotes 1-3)
Custos são ESTIMATIVAS calibradas pela régua GLD-01 (+1088 B compilados medido §9.11) / CAT (+96 B medido §9.12), NÃO medidas; aceite por lote: goldens red→green c/ esperado externo (SymPy/mpmath ≥60 dps) + gate de tamanho Δ≤+2,5 KB no lote 1.

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SER-BIN | Binomial generalizado (1+x)^a p/ a∈ℚ + potências fracionárias em série (√(1+x), √(1+x²)): recorrência c_{k+1}=c_k·(a−k)/(k+1) em Q exato; expoente simbólico PERMANECE fora (gatilho DEC-25); inclui regra d/dx u^r = r·u^{r−1}·u′ p/ r∈ℚ (POWDIFF — habilita def56-11/12 + cross39-12); nota reconciliada: limites c/ potência racional JÁ fecham via GLD-01 ⇒ gap é do canal SÉRIES, não da diferenciação | provas_series_76 itens 7/12/15/28; plano_cobertura_por_byte §2 rank 3 (+1000–1500 B est.; 4 diretos +3 habilitados) | **CONCLUIDA `9bb5c24`** — fechada pela rota GERAL (`exact_rational_power` + auto-conferencia em Q), nao por atalho de forma; fecha series76-07/09/15/28. Expoente simbolico segue DEC-25. Lote mediu +24 286 B de objetos nos seus 6 TUs. |
| SER-LAU | Canal Laurent mínimo em polo real (1/x@0, 1/(1−x)@1) via split de polo + convolução geométrica em Q; pré-requisito de resíduos em polo real; teorema dos resíduos/resíduo-no-infinito FORA (dep CPL-04/DEC-02); +4 vizinhos upgradeáveis pós-divisão-de-Laurent (series76-24/32/33/34) | provas_series_76 itens 24/31–35; plano §2 rank 6 (+1000–1500 B est. núcleo) | **CONCLUIDA-fatia `9bb5c24`** — divisao de series em Q exato + valoração; fecha 1/x@0, sin(x)/x@o7, **1/sin(x)@o7 (P0 do tour)**, cot@0, x/(e^x-1)@0 (Bernoulli), 1/(1-x)@1. Residuos seguem HOLD CPL-04/DEC-02. Contrato de forma gravado em `docs/reference/contrato_ser_lau_forma.md` antes do codigo. |
| SER-CROSS-I | Integração termo-a-termo pública de série (∫₀ˣe^{−t²}dt = x−x³/3+x⁵/10−…+O(x⁹)): monômios em Q + residual +1 ordem; consome normal_series/fold existentes; nuance reconciliada: FTC exige AMBOS extremos em Q — cross39-02 fecha via esta linha sozinha, DEF-EVAL só complementa quando o limite for racional (lotes independentes) | provas_series_76 item 65; plano §2 rank 2 (+400–700 B est.; menor custo da fila) | **CONCLUÍDA `98accd4`** — `integrate_series(SeriesData)` aditivo em series.hpp; esperado SymPy/mpmath dps=60 pinado no módulo (F(1/2)=4133/8960 exato); recusas nomeadas: polo simples (log), coef. não-racional, centro≠0 (corpo já expandido pelo fold — resíduo declarado desta linha), infinito, teto 64. Medido: series.cpp.obj +2 272 B (aceite lote 1 Δ≤+2,5 KB ok). integrate_definite simbólico PERMANECE recusando (lotes independentes, pin cov_integral_ser_cross_i_gap intacto) |
| SER-TIGINV | arcsin isolado em série (series76-09): ASSIMETRIA medida arctan(x)@o5 publica enquanto arcsin cai em null — mesma regra de expoente −1/2 na 2ª derivada de SER-BIN; taxonomia reconciliada MANTÉM DENTRO de SER-BIN; vira lote próprio só se o executor provar que basta UMA entrada de catálogo (aí o lote 1 fica MAIS barato) | gap_series_limites_wolfram.md §reconciliação (linhas 216-230); plano §2 | FUNDIDA EM SER-BIN (registrada p/ visibilidade da assimetria; NÃO é lote independente) |
| SER-SUM-slice | Fatia geométrica de somas infinitas: Σ a·rⁿ → fechado CONDITIONAL (\|r\|<1) + recusa NOMINAL p/ demais famílias (divergentes nunca viram número; Abel/Cesàro proibido sem declaração explícita); inclui raio declarado da família (UX-RAD parcial); base numérica pronta (nsum já publica Σ(½)^k Estimado honesto) | provas_series_76 §7 itens 42–62 (API_ABSENT; esperados mpmath ≥25 dígitos); plano §2 rank 7 (+1000–1500 B est.) | PENDENTE (lote 3 — exige decisão de superfície registrada ANTES: API pública `series_sum` nova) |
| SER-COEFF | Acessor nomeado `series_coefficient(SeriesData,k)` — wrapper ~3 linhas sobre coefficient() de polynomial.hpp (M6/M7 não-exercitado; usabilidade p/ front-end; 0 casos novos de corpus) | gap_series_limites_wolfram.md M6/M7; plano §2 rank 9 (+50–100 B; carona lote 1) | **CONCLUÍDA `98accd4`** — carona do lote 1 junto de SER-CROSS-I; normaliza antes (normal_series) porque BigO contamina coefficient() direto (medido: c₀ da árvore crua = O(x^n)); zeros omitidos seguem ausência; índice negativo = recusa nomeada; pins superfície api_shape + asserts módulo |
| SER-NOTABLE | Tabela de valores notáveis fora-de-zero além de e¹/arctan±1/log(e): cos(1), sin(π/2), arctan em outros pontos — hoje ausentes (~CAT-scale) | origem lote FASE-B `9bb5c24` (gap reportado pelo implementador) | PENDENTE — gatilho: consumidor real de limites/séries em centros transcendentes |

### POL — Polinômios/álgebra computacional (bloco do roadmap v0.4; origem: `docs/roadmap_v0.4.txt` triado em `0e95cf7`)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| ROAD-001 | `refine(sqrt(x·x), positive(x)) = x` na forma PRODUTO (nova regra `product_square_rule`); sem hipótese a ausência permanece honesta (seria \|x\|) | tour v0.4 P0 §2.1 | **CONCLUÍDA `af10e20`** (+400 B módulo medidos) |
| ROAD-002 | fold canônico matricial em `matmul`: A·I=A / I·A / lado zero anula / diagonal×diagonal por célula / racionais combinam via `canon_rat_add/mul`; `x·x⁻¹` NÃO colapsa (ausência preservada); repins autorizados api_shape+tour sincronizados verbatim | tour v0.4 SYM-005 | **CONCLUÍDA `952078d`** (+2 208 B linalg; Δ embedded_min = 0 B) |
| ROAD-007 | determinante SIMBÓLICO ≤3 dim por cofatores canônicos; conferência contra LU/Bareiss por substituição exata de racionais; recusas nomeadas fora de Q e dim>teto | tour v0.4 P0 (determinante ausente) | **CONCLUÍDA `96490a9`** (+640 B solve.cpp.obj) |
| ROAD-008 | `polynomial_resultant` (Sylvester+Bareiss racional); antisimetria (-1)^{mn}; raiz comum ⇒ 0 PROVADO; também é o eliminatedor bivariato de graça | roadmap FASE 2 | **CONCLUÍDA `fdb6cf1`** |
| ROAD-009 | `polynomial_discriminant` = (-1)^{n(n-1)/2}·Res(f,f')/lc; cruzamento independente via gcd(f,f') público (disc≠0 ⟺ gcd trivial) | roadmap FASE 2 | **CONCLUÍDA `fdb6cf1`** |
| ROAD-010 | `square_free_decomposition` por classes de multiplicidade + recomposição exata; refinar irredutíveis segue papel de `factor()` | roadmap FASE 2 | **CONCLUÍDA `fdb6cf1`** (lote ROAD-008..010 somou +10 576 B objetos; flash real medido +512 B no maior consumidor e ±0 no mínimo) |
| DET-SYMP-N | det símbolo dim>3 via Bareiss polinomial (cofator é O(n!); teto 3 documentado cobre o P0) | roadmap 3.4 | BACKLOG-HOLD (+2–4 KB EST.; gatilho: card de consumidor) |
| GROEBNER-1 | bases de Gröbner / eliminação completa (Buchberger + aritmética de ideais; `MonoKey` já dá ordenação multivariada) | roadmap FASE 4/SOL-003 | BACKLOG-HOLD duro (+5–15 KB EST.; DEC-22 ≥4 KB linkados ou card) |
| ROAD-003 | `apply_at_levels` aridade-de-lambda: contrato atual pinado (head_swap preserva operands; ANCESTRAL-BLOCK `engine_rewriting_test`) — docs-first recomendado; enforcement só se decisão contrária | tour v0.4 §2.3 | **DOCS-FIRST concluído** (rodada exec3) — contrato canônico em docs/reference/contrato_apply_at_levels_arity.md (âncoras reveridas na HEAD: patterns.cpp head_swap, pins test_niveis_dourados + ANCESTRAL-BLOCK df6ae23); enforcement (+100–200 B EST. + repin dos dois pins) segue AGUARDA-DECISÃO humana — opção A (manter) recomendada pelo doc |
| ROAD-004 | `RewriteOutcome` ganha id da regra responsável no growth-stop (diagnóstico de ciclo) | roadmap §2.2 | ADIADO sob prioridade-TAMANHO (<100 B mas exige header público + regen HY-07) |

NOTA de escopo do lote core: ciclos de reescrita e limite de AST foram classificados PREMISSA-FALSA/JÁ-EXISTE pela triagem — detecção por forma visitada existe (`src/engine/rules.cpp:315,:360`, pin RR-01) e node budget em `:352-355`; o caso do tour é crescimento acotado que publica `resource-limit`. Convenção de `log` (roadmap §2.6) é JÁ-COBERTA-POR-DECISÃO DEC-11=A (`c9c48e7`).

Fora do ranking (registro p/ não redescobrir): SER-INVERT/InverseSeries (~140–200 LOC) NÃO entra — zero casos nos corpora atuais que ele converta (plano §4; só tutorial Wolfram R6). Guard geral [UX-RAD] permanece proposta separada.

### EDO — Equações diferenciais (bloco do `docs/roadmap_edo.txt`; triagem + lote `5f6f9e1`/`bcbfecd`)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| EDO-001 | Dormand–Prince 5(4) ADAPTATIVO: par embarcado b*=(1/12,0,10/21,5/12,0,1/42) DERIVADO resolvendo condições de ordem exatas sobre a matriz (não copiado de memória; erro local ∝ h⁵ confirmado), controlador safety 0.9/expoente −1/5, passos como racionais, tolerâncias abs/rel POR CHAMADA (COB-06) | roadmap_edo §2 + prioridade do dono #1 | **CONCLUÍDA `5f6f9e1`** (+5 280 B módulo numeric-methods medido HY-03; headroom 13% do teto) |
| EDO-002a | BUG: `interpolate` recusava ponto interno em solução RETRÓGRADA (nós descendentes) — corrigido com monotonia nomeada; nó único e fora-do-domínio pinados como recusa legítima | probe P2 da Fase 0 | **CONCLUÍDA `5f6f9e1`** |
| EDO-003 | Ordem global do RK4 PROVADA por refinamento (err(h)/err(h/2)>10) + tetos de Taylor independentes respeitados em h=1/10..1/80 | roadmap FASE 1 "testes de convergência" | **CONCLUÍDA `5f6f9e1`** |
| EDO-002b | Eventos/cruzamentos no integrador adaptativo (reusar bisseção de `roots.cpp`) | roadmap_edo §6 | PENDENTE — est. +2–3 KiB + superfície pública nova `OdeEvent` (regen HY-07 + revisão) |
| EDO-004 | Interpolação DENSE Hermite usando estágios já amostrados em cada aceitação | roadmap_edo §6 | PENDENTE — est. +1.5–2.5 KiB |
| EDO-005 | Métodos IMPLÍCITOS/BDF p/ rigidez (laço implícito sobre `rat_gauss_solve` + jacobiana via diff*) | roadmap_edo §2 stiff + prioridade #3 | BACKLOG com número — est. ≥8–12 KiB (~3× o lote DP5); exige decisão de escopo antes. `OdeMethod::BDF` segue devolvendo `NotSupported` honestamente |
| EDO-006 | Solucionador SIMBÓLICO de EDO (separáveis, linear 1ª/2ª ordem, coeficientes constantes, Laplace) — doc §3/§4 | roadmap_edo §3 + roteiro do dono (análogo DSolve com verificação por substituição) | **EM ANDAMENTO** — fases `.1` integração direta `a06c84f` (+4.544 B solver-symbolic) e `.2` separáveis com implícitas + constantes perdidas recuperadas `21316a8` (+6.288 B); em caminho: `.3` linear 1ª ordem, `.4` coef. constantes homogênea, `.5` IVP, `.6` não-homogênea c/ ressonância; núcleo em `src/solver/ode_exact.cpp` + `include/symmath/solver/ode_exact.hpp` (adição pública, regen HY-07 feito); Laplace FORA neste ciclo |
| EDO-007 | Adams-Bashforth/Moulton multistep (histórico+bootstrap) | roadmap_edo §2 | BACKLOG — enum segue `NotSupported` honesto |
| EDO-008 | Registro/descritor de FUNÇÕES ESPECIAIS definidas por EDO (Bessel/Airy/Legendre/Hermite…): função abstrata COM propriedades (EDO canônica, base de soluções, regra de derivada p/ o verificador de resíduo, paridade/domínio/reduções/série); casamento em camadas: formas canônicas → transformações paramétricas (escala/peso/mudança) → fallback Frobenius ou AUSÊNCIA; ν inteiro ⇒ dependência linear (`J_{−n}=±J_n`) nunca publicada como família completa | adendo do dono (pós-fases EDO-006.1–.6) | PENDENTE — extensão sobre o núcleo EDO-006; avaliação numérica opt-in rotulada Estimated (F10) |

NOTAS de escopo do lote EDO: RK4 e sistemas/vetor-de-estado foram classificados JÁ-EXISTE (`run_rk4`, `coupled_shape` — golden V2); BVP (§5 shooting/FD/colocação) está FORA por contrato declarado em `include/symmath/numeric/ode.hpp:3`; Euler/Heun/RK3 nomeados deliberadamente NÃO adicionados (subsumidos pela composição/sistemas existentes + política TAMANHO); a API conceitual proposta no doc (`ODEProblem<double>`, lambdas de double) foi considerada PREMISSA-DIVERGENTE e adaptada aditivamente ao modelo da casa (Expression simbólico + ausência estruturada + `reject()`).

### CPL — Complexos (fontes fundidas: complex_analysis D1–D9 + ondas CPL-07..11 já landedas)

| ID | Item | Classificação | Status |
|----|------|---------------|--------|
| CPL-01 (D1/D-complex-1) | Prova de que partes de complex_number são reais (motor D11/D15) | GAP-FORMAL | PENDENTE |
| CPL-02 (D3/D-complex-3) | Euler/De Moivre/ramos de log-arcsin complexos sob DEC-04=B (hypotheses de intervalo) — exige normalizador aware-de-i OU ℚ(i) (casa DEC-02) | GAP-FORMAL | EXECUTÁVEL junto de ramos TRG |
| CPL-03 (D4/D-complex-4) | `arg` + impressão polar (bloqueado por π+ramos; convensão de corte) | GAP-FORMAL | PENDENTE (deps TRG-02/03 ✓/ramos) |
| CPL-04 (D5/D-complex-5) | Ilha aproximada COMPLEXA (Numeric sem slot imag; D29-c escala p/ usuário = DEC-07=C futuro) | GAP-FORMAL | PENDENTE |
| CPL-05 (D6/D-complex-6) | equivalent()/poly_canon com ℚ(i) (`i²=−1` desconhecido; `(x+i)(x−i)≢x²+1`; atom_key "C#i@origem") — DEC-02=A mantém átomo opaco | POR-DESIGN até requisito no dispositivo (reabrir DEC-02=B) | mitigações landeadas: complex_expand fecha aritmética LITERAL ℚ(i); conjugate/abs aditivas |
| CPL-06 (D7/D8) | Limites em direction Complex/Angle (só nominal, limit.cpp:79) + predicado domínio Complex em Assumptions | GAP-FORMAL | PENDENTE |
| CPL-09 (onda assintótica) | Ex3.1.4 c/e: 1^∞ e dominância exp×potência exigem motor ASSINTÓTICO novo — fora do orçamento de lote; gap formal declarado (citado no README item 5 e docs/audit/docs_inventario.md) | GAP-FORMAL declarado | PENDENTE (sessão dedicada) |
| CPL-12 (D-complex-9) | Parser SEM literal complexo (`3+2i` não parseia) — borda/parser; decisão de superfície | GAP-FORMAL | PENDENTE (usuário) |
| CPL-13 (D-complex-2 parcial) | Verificador `\|p(root)\|≈0` p/ raízes complexas exige avaliar polinômio em ponto complexo — ver NUM-04 | GAP-FORMAL | PENDENTE (donos numeric+solver) |

Histórico CPL-07/CPL-08 `78e1ff4`/CPL-10 `00f1680`/CPL-11: lotes da onda QV2 landedos
(pipeline de integrais definidas; precedência disjunta por pipeline) — detalhes no corpo dos commits.

### CONV — Suíte de conformidade "100 expressões" + pegadinhas (pedido do usuário 2026-12-13)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| CONV-100c | Casos [√] (93–100): regras √n·√n=n + hipóteses x≥0 via canal DEC-05(C); 8^(2/3)=4 via fold_exact | provas_100 Cap.9 | BLOQUEADO por DEC-05(fase) + GAP-02 |
| CONV-20b | Pegadinhas itens 11–14 (ramos): golden documentado do contrato atual + reavaliar quando DEC-04=B executar | — | BLOQUEADO por DEC-04 (TRG-02 já entregue `16a3444`; reavaliar fatia arcsin(sin x)) |
| GAP-02 | Reusar raíz exata (`solver_detail::exact_sqrt`) no canonical-kernel exige mover a dono compartilhado (core não desce p/ solver); pré-requisito de CONV-100c e pegadinhas #4/#5 | src/solver/solve_detail.cpp:33 vs src/internal/poly_canon.cpp:253; PACOTE D6=(A) | EXECUÇÃO-condicionada (timing: só após hipóteses de sinal em √ concluídas; nunca arquivos simultâneos c/ frente ativa no kernel) |

### COR — Core/engine

| ID | Item | Origem | Status |
|----|------|--------|--------|
| COR-01b | Namespace único símbolo↔função: separação por kind exigiria mudança de semântica pública de with_rule(Identifier) | module_interaction_findings F2b | NO-GO REGISTRADO (QV2 item 5). Pré-condição futura: grep with_rule(Identifier) + SOBRECARGA NOVA COM kind (antiga intocada) |
| COR-01c | Canal head(): head(f(x)) nunca Symbolic → despacho cego p/ funções de usuário | sonda P7 | NO-GO POR DEPENDÊNCIA (cai c/ COR-01b; permanece nota técnica) |
| COR-02 (=T05) | Fronteira APIs que devolvem Expression puro: slice sound-and-unpinned ENTREGUE (collect/complex_expand/truncados ⇒ ausência com CandidateSearch{origin,forms,truncated}); política PINADA geral = DES-12 | failure.cpp | PARCIAL (slice entregue) |
| COR-06 | Parciais mistas irrepresentíveis: Derivative canônico guarda só ordens (variáveis do DiffVar perdem-se) (=BUG-05c) | F6b | PENDENTE |
| ABSTRATAS-S2b | Gate ∫simétrico ímpar→0 (fatia Even/Odd→Periodic das funções abstratas): landed `adfea56` ([ABSTRACT-S2B]); pendência viva da frente: rebuild_node perde fn_identity em filhos reescritos (PRE-EXISTENTE, dono engine/rebuild, classe SOLV-FOLLOWUP GM) | QV2 7–10; docs/reference/proposta_funcoes_abstratas.md | EM ANDAMENTO (frente abstratas-lead; S1 `30243fd` ✓, S2(a) `c19c8ff` ✓) |

### DES — Decisões de projeto do apêndice D de API.md (pendentes/parciais)

| ID | Item | Estado |
|----|------|--------|
| DES-01 (=D11) | Internalizar Node + fábricas validadas | PENDENTE (pré-requisito do alvo embarcado; dona da tag F9) |
| DES-02 (=D12) | Normalização NA CONSTRUÇÃO (exceção Hold/Inactive) | PENDENTE |
| DES-03 (=D15) | Semântica dos relacionais (valor de verdade, dobra entre literais, impressão) | PENDENTE (parcial) |
| DES-04 (=D25) | Orçamento restrito completo: arena/nó compacto/traversal iterativo (casa c/ LONG-03) | PENDENTE (parcial) |
| DES-05 (=D27) | Identifier sem heap até o fim (<sstream> do formatador pendente) | PENDENTE (parcial) |
| DES-06 | Integrais impróprias GAUSSIANAS em ℝ (⟨m\|xᵏ\|n⟩ do oscilador anarmônico); definite_integral exige bordas racionais | PENDENTE (pin OSC-PT) |
| DES-07 | Polinômios HERMITE nativos H_n (hoje φₙ só como custom_function opaca) | PENDENTE (pin OSC-PT) |
| DES-08 | Autovalores NUMÉRICOS iterativos (Jacobi/QR simétrica); eigensystem só charpoly fechado (grau≥5 ⇒ Abel-Ruffini) | PENDENTE (pin OSC-PT; desbloqueia rota hamiltoniana-FD) |
| DES-09 | Equações trig simbólicas FAMÍLIAS n∈ℤ (sin(kL)=0 → k=nπ/L): mono-termo/afim entregues (dobras A–D); resta composição GERAL | PARCIAL — gap residual = SLD-06 (dono GM/Bloco-5); F2 landed |
| DES-10 | Colapso de trig em pontos especiais sin(0)→0/cos(0)→1 sob hypothesis (ψ(0)=B; normalização ∫₀ᴸψₙ²=1 não fecha) | PENDENTE |
| DES-11 | Avaliação numérica/integração sobre átomo π: n_value/nintegrate recusam amostrar pi() (src/numeric/value.cpp:74) | PENDENTE |

### Árvore de decisões do solver-engine (registers rápidos, todos RESPONDIDOS)

DEC-S1=A (Replacement paramétrico c/ symbol livre k + condition integer(k); família sai
Partial/BranchLimited sem prova de completude) · DEC-S2 coerente com DEC-09=A (hipótese nonzero
explícita; casus publicados) · DEC-S3=A (pipeline interno, ZERO API nova). Detalhes e goldens por
família: corpo antigo de docs/missao_solver_engine.md §§(c)/(d) (recuperável no git).

---

## 3. DEC — Registro de decisões (todas RESPONDIDAS; follow-ups vivos listados à parte)

Registro vinculante consolidado (detalhamento completo recuperável:
`git show 1560c95^:docs/decisiones.md` e `:docs/questionario_decisoes_v2.md`).

| ID | Escolha (resumo) | Destrava |
|----|------------------|----------|
| DEC-01 | **B** — API aditiva rational_equivalent c/ domínio sobre canon_rat_functions_equal (`d5ffeea`) | COR-04; CONV-100b |
| DEC-02 | **A** (B depois, se requisito no dispositivo) — átomo i opaco | CPL-05/XDO-05 fechados POR-DESIGN |
| DEC-03 | **D** — IntegrateOverRegion congelado atrás de doc de design (padrão LONG-01) | COB-01 |
| DEC-04 | **B** — ramos sob hypotheses Greater/Less + BranchLimited real (`16a3444`→TRG-02; hash corrigido nesta purga — a linha citava um hash INEXISTENTE no histórico; o commit do lote DEC-04=B/TRG-02 é `16a3444`, conferido por `git show --stat 16a3444`) | TRG-02 entregue; CPL-02/conv-20b |
| DEC-05 | **C em fases** — canal duplo completo (COR-05 primeiro; MAT-03/SLD-04 depois); tag F9 adiada p/ DES-01 | COR-05, MAT-06, SLD-04 |
| DEC-06 | **B** — fábricas açúcar sobre pow(fn,−1), sem enum novo | INT-06/SR-47 (executado `5bc728d`) |
| DEC-07 | **B agora, C depois** — conversor honesto + traps; C (allow_approx default-off) só após avaliação | NUM-05 (=BUG-08) |
| DEC-08 | **A** — rename label poly-canon→canonical-kernel (`7ba71bb`) | higiene D02-c |
| DEC-09 | **A** — x^0≡1 exige nonzero(x); condição de aplicação: medir consumidores primeiro (se muitos → reverter p/ C c/ convenção escrita no header) | coerência D01/D04 |
| DEC-10 | **C agora, A depois** — KnownLimitation temporário p/ √x→0 bilateral (golden pin da convenção landed); A (domínio lateral real-first) agendado c/ varredura de consumidores antes | alinha c/ DEC-04=B |
| DEC-11 | **A** — polos publicados como 1/x, coleta GERAL por argumento-de-função-de-domínio-restrito (`c9c48e7`) | CAL-003 fechado |
| N1 | **A** — Bhaskara paramétrica mantém par formal + Unknown | refinamento SLD-02 |
| N2 | **A** — Weierstrass diferido (meta batida) | INT-05 backlog formal |
| N3 | **C** — subset seguro fold_sum | INT-N3 (**CONCLUÍDO** `2444b53`) |
| N4 | **A** — wrappers aditivos derive_vector/limit_vector | XDO-01/02 fechados |
| PACOTE D1 | GO solver-engine só F1+F2 (EXECUTADO, `cbd34f1`); F3–F5 adiados | §SLD acima |
| PACOTE D2 | LTO Fase 1 option default-OFF (`65a88f2`); Fase 2 condicionada | §MED |
| PACOTE D3 | Onda S: S1→S2→S3 pós-design-de-arena; S4 fora | §MED |
| PACOTE D4 | HWM agora e antes de D1; SYMMATH_STACK_BUDGET configurável | SZ-P4/CADENA ✓ |
| PACOTE D5 | DES-12 (D)+(C) → SUPERADA PARCIALMENTE: (B) FrontierReport promovido e landed (`f7f6bc0`, lote DES12-FRONTIER) | contrato docs/reference/contrato_des12_identidade_vs_ausencia.md |
| PACOTE D6 | GAP-02 move exact_sqrt a dono compartilhado, timing condicionado | §CONV |
| PACOTE D7 | TRG-04b mantida rejeitada | §TRG |
| PACOTE BÔNUS | SR-14 flip condicional a vizinhos · SOLV-D1 antes do engine ✓ · sampler nintegrate autorização (materializada como P-SAMPLER-RATIONALS, rejeitada por medição → rota diádica §MED) | — |
| QV2-1 | SZ-P4=(c) iterativizar destruição + (b) interina; Lista Intrusiva sem alocação; refazer bisseção N* pós-(c) | elo 1 ✓ (`f1ec91c`, `afe40c1`) |
| QV2-2 | P-SAMPLER-RATIONALS=(i) profundidade racional limitada, DEPOIS do item 1, com DOIS pins + rota diádica | §MED |
| QV2-3 | LTO=esperar HWM-COM-LTO (não hardware físico); sequência (c)→HWM-LTO→Fase 2 | §MED |
| QV2-4 | F9/DES-01=(B) adiado conscientemente | SLD-04 |
| QV2-5 | COR-01b/c=NO-GO | §COR |
| QV2-6 | XDO-07=(B)+(C) — landed `69b1875` | §HIST |
| QV2-7..10 | Funções abstratas: DEC-A=A1 · DEC-B=B3 híbrida · DEC-C=C1-enumerada (fatia EVEN/ODD+PERIODIC; Continuous/Differentiable quando houver consumidor) · DEC-D=D1 (aridade 1) · GAP-G1=(ii) w/ critério de aceitação | §COR ABSTRATAS |
| DEC-12 (BUG-14/ALG-001) | **CORREÇÃO DIRETA** — `apart`/`apart_report` passam a publicar decomposição COMPLETA Q(x)+Σ Kᵢ/(x−rᵢ); REPIN autorizado no MESMO lote: golden tests/algebra_simplify_rational_test.cpp:1092-1106 + nota docs/reference/contrato_des12_identidade_vs_ausencia.md (~l.62) + remover known_defect de ALGN-R01/R02 no corpus net da época (net_algebra.jsonl — ARQUIVO EXTINTO na consolidação `ced9352`; o schema do runner net (docs/tests/runner_schema.md) já declara "Q(x) incluído" como esperado correto — docs/tests/runner_schema.md:52). A dona atual do dado é tests/net_corpus.hpp, onde ALGN-R01/R02 constam SEM known_defect (verificado :144-145).] Rota aditiva (apart completo novo + apart antigo pinado errado) REJEITADA: deixaria API S1-falsa pública e dois contratos contraditórios. Impacto MÉDIO · confiança ALTA. *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`1e48969` | fecha BUG-14; alinhа net corpus com goldens |
| DEC-13 (BUG-15/ALG-003) | **PRESETS SONOSOS** — toda reescrita predefinida preserva equivalent() ou se recusa: (a) kMulZero NÃO aplica se qualquer outro fator contém Pow com expoente negativo literal (potencial polo: 0·(1/x)→recusa; 0·x→0 mantido); (b) kReciprocalCancel exige base comprovadamente não-nula — literal numérico ≠0 OU ctx.assumptions.has_nonzero(base); base símbolo sem hipótese → recusa; (c) kPowZero idem (x⁰→1 só p/ base comprovadamente não-nula; **0⁰ recusado em toda parte**, coerente c/ core); (d) overload ADITIVO `transform(expr, rules, options, assumptions)` liga Assumptions ao TransformContext (campo já existe — wire-up, não superfície conceitual nova). Goldens a repinar (autorizado): engine_runtime_test.cpp:58,67-68 + vizinhos; net ALGN-R03 passa a verde (desmarcar known_defect). DEC-09=A permanece VALENTE (core já recusa x⁰ sem nonzero; esta decisão alinha o engine a ele, independente do DEC-F1). Alternativa "só renomear doc" REJEITADA (mantém caminho anti-sono publicado). Impacto MÉDIO · confiança MÉDIA (guarda estrutural de kMulZero é heurística mínima — residual documentado honestamente). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`1e48969` | coerência engine↔core; fechamento net rule_domain_guard |
| DEC-14 (BUG-12/LIN-RECT-UB) | **REJECT É O CONTRATO FINAL** — retangular racional = rejeição nomeada (status quo landed `06d9df8`); variante ACCEPT-GATED FECHADA sem implementação (exigiria semântica m-vs-n não-declarada = feature, não correção; demanda futura → card novo dedicado, ex.: solver retangular sobre-determinado por análise de posto). Zero código nesta decisão. Impacto BAIXO · confiança ALTA. *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`1e48969` | fecha BUG-12 |
| DEC-15 (BUG-17/F8-resíduo) | **API ADITIVA DE PROCEDÊNCIA** — novos `ProjectionStatus{Values,ProvenEmpty,NotSupported,Partial}` + `struct SolveProvenance{status, failure, conditions}` + sobrecargas `solve_values_with_status(..., SolveProvenance&)` / `find_instance_with_status(..., SolveProvenance&)` em include/symmath/solver/solve.hpp (ADDIÇÕES puras; nada existente muda). Mapeamento: soluções≠vazio→Values; proven_empty()→ProvenEmpty; failure≠None→NotSupported(failure espelhado); resto→Partial. APIs antigas INTACTAS, comentário no header as rotula lossy apontando às novas. Sem chave de compilação (aditividade já é reversível por remoção). Impacto MÉDIO (superfície pública nova permanente) · confiança ALTA. *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`1e48969` | fecha BUG-17; ausências distinguíveis |
| DEC-16 (BUG-16/F1-resíduo) | **MANTER CONVENÇÃO DOCUMENTADA** — `try_fn_kind()==Some(FnKind::None)` ≡ Fn custom É o contrato pinado (tests/core_expression_test.cpp:114-122 gr-F1) e distinguishível (fn_identity().empty(); padrão composto de referência src/algebra/structural.cpp:467-470). Acesso NOVO rejeitado: baixo valor vs custo de superfície pública permanente (postura: preferir remover caminho). Ação executável ZERO; única obrigação: consumidor futuro de try_fn_kind usa o padrão composto. Impacto BAIXO · confiança ALTA (fraqueza: juízo de valor da adição é qualitativo — nenhum consumidor medido confundiu-se desde 53bcaf3). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`1e48969` | fecha BUG-16 |
| DEC-17 (COB-05) | **ADIADO COM GATILHO OBSERVÁVEL** — normalização √8→2√2 muda forma canônica ⇒ cascade de goldens em solver/cardano/format/tests (ALTO, bloqueado pela proteção de dado de referência sem ganho de correção — gap classado cosmético na própria conformance §1.13/1.14). Gatilhos de reabertura: (i) execução do GAP-02/PACOTE D6 (move exact_sqrt a dono compartilhado — normalização de radicais deve cavalgar NAQUELE sweep coordenado, não em lote próprio); (ii) CONV-100c desbloqueado + emissão Cardano em caminho de produto/dispositivo; (iii) reclamação concreta registrada como card. Informação que existirá no gatilho: dono do canonical-kernel de radicais decidido em D6. Revisão forçada na próxima rodada QV. Impacto n/a (adiado) · confiança ALTA. *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`1e48969` | evita pin-sweep ALTO não autorizado |
| DEC-18 (LIBSIZE-EH-SHIM) | **RATIFICADO COMO ESTÁ** — shim `__cxa_demangle` (src/internal/embedded_eh_shim.cpp: linkage C, nullptr+status=−1 = ausência honesta) + `-Wl,-u,__cxa_demangle` sob SYMMATH_NO_EXCEPTIONS permanecem: EMBED-EST medido embedded_min 230414→171534 / api_tour 983566→924686 (ledger §9.10); mudança de comportamento restrita a caminho-de-bug de terminate c/ exceção ativa (tipo vira "unknown"); sob NO_EXCEPTIONS a library nunca lança (reject/abort em core/trap.cpp); assinatura confere c/ ABI Itanium; host compila o shim VAZIO — zero efeito fora do perfil. Obrigações mantidas: qualquer alteração do bloco SYMMATH_EMBEDDED_PROFILE re-mede os dois alvos; revisor de design PODE invalidar esta resolução. Impacto ALTO (landado-medido; revisão formal agora registrada) · confiança ALTA (medição direta; fraqueza: proxy MinGW estático ≠ footprint xtensa final). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | fecha a revisão formal de LIBSIZE-EH-SHIM (§MED) |
| DEC-19 (BUG-07/MAT-06×SLD-04) | **PREVALECE QV2-4=B; CONTRADIÇÃO RESOLVIDA** — a leitura "MAT-06 EXECUTÁVEL na fase 2 de DEC-05(C)" é DECLARADA INVÁLIDA para a TAG: a nota transversal F9 do próprio DEC-05 (`git show 1560c95^:docs/decisiones.md`) já amarrava a tag a DES-01/LONG-03 e QV2-4 respondeu DEPOIS com (B) consciente; a fase 2 executou o que dispensa nó (MAT-03/ConditionallyInvertible landed+pinado tests/linalg_test.cpp:876-957). Rota AGORA = `[KNOWN-DEFECT:SLD-04]` mantido + gatilho observável de antecipação: (i) consumidor/dispositivo concreto exigindo round-trip Matrix↔Expression ou distinção List-solver-vs-List-matriz, ou (ii) DES-01/LONG-03 landeado. Slice candidato independente (não automático): overload ADITIVO `replace_part(expr, Index, …)` — dispensa tag, pode landear antes de DES-01 se houver demanda. Zero código nesta decisão. Impacto BAIXO · confiança ALTA na precedência (QV2 posterior e específico), MÉDIA sobre a permanência do adiamento (nenhum consumidor medido trombou c/ F9 desde então). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | resolve a fila contraditória MAT-06×SLD-04 |
| DEC-20 (BUG-03(b)) | **SELAR POR-DESIGN — divergência intencional por PAPEL, não por índice** — extração (`part/first/last/part_path`) devolve Expression nulo fora-de-alcance (contrato publicado include/symmath/algebra/structural.hpp:18-20; landing deliberado `53bcaf3`); coordenada (`Matrix::at/block`) trata fora-de-alcance como entrada inválida → reject nomeado + variante defensiva try_at (include/symmath/linalg/matrix.hpp:52-57). Unificar violaria um dos DOIS contratos documentados (at nulo remove o canal de erro nomeado; part reject transformaria consulta em trap). A dualidade try_*/ausência existe CONSISTENTEMENTE nos dois papéis; nenhum canal silencioso. Código ZERO; BUG-03 fecha integralmente ((a) `53bcaf3`, (b) POR-DESIGN, (c) `8254bf4`). Impacto BAIXO · confiança ALTA. *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | fecha BUG-03 (§1.1) |
| DEC-21 (COB-10 passos 5-6) | **FATIADO: passo 5 AUTORIZADO-condicionado; passo 6 CONTINUA PARADO c/ gatilho.** Reformulação c/ evidência nova: o bloqueio declarado "goldens pinam strings de stage do solver" está DEFASADO na HEAD — varredura `grep -rn "sin_family\|cos_family\|tan_family\|zeros_family" tests/` = ZERO pins e `git log -S` não encontra pin recente; as strings (src/solver/trig_solve.cpp:261-266, :472) são observáveis VIA trace, mas o oráculo real da cadeia é o ctest completo (dobras F2-B/C, notes de zeros). PASSO 5 (TRA-37..41→fn_catalog): AUTORIZADO em BRANCH SEPARADO, dados-only — FnSpec ganha campos solver (generators/base-de-zeros/nome-de-stage/ordem da cadeia) e trig_solve.cpp:492-500 lê a ordem da tabela reproduzindo strings byte-idêntico; provas obrigatórias: ctest integral + varredura record_trace antes/depois nos casos trig (equivalência das sequências de stages); marcar `ALTO IMPACTO, revisar primeiro`; reversão = revert do commit único. PASSO 6 (fusão identidades TRA-13..16): PERMANECE PARADO — precedência decide QUAL regra casa (semântica observável; precedente EQ-23 tecnicamente válido; sem oracle direto barato); gatilho: dor concreta de manutenção registrada como card OU sessão dedicada com harness diferencial par-a-par old/new ANTES de migrar; informação que existirá no gatilho: corpus diferencial + delta medido de bytes. Impacto MÉDIO (passo 5) · confiança MÉDIA (bytes do passo 5 não medidos = lacuna declarada). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | destrava COB-10 passo 5 |
| DEC-22 (RatZ×CanonRatForm/EQ-23) | **PERMANECE RECUSADA como ação imediata; REABERTURA POR GATILHO sob prioridade TAMANHO** — reavaliada honestamente: (1) ganho de 6–10 KB é ESTIMADO (~1% de ~759,5 KB compilados; o lote CAT mostrou duplicatas remanescentes podendo render pouco — delta líquido medido +96 B) e sob prioridade-TAMANHO existem alavancas MAIORES medir-first (fatiar famílias opt-in ~21–64 KiB estimadas; LTO −23% proxy gated em HWM); (2) EQ-23 continua TECNICAMENTE VÁLIDO — verificado src/internal/trig_identities.cpp:366-470: chaves diferem de PROPÓSITO (`S:text` sem @origin, literais `Q:n/d`, ordem de operandos preservada vs canon ordenado+c/ origem) ⇒ fundir muda QUAL identidade casa = semântica observável sem portão barato de soundness. Gatilhos: (i) alavancas maiores esgotadas por MEDIÇÃO (diff tools/size_symbols.py ≥ threshold registrado pelo dono; sugestão ≥4 KB linkados stripped), ou (ii) demanda concreta por identidade adicional que exija fusão. Se um dia autorizada: harness diferencial old-vs-new do casamento + ctest integral + goldens não-regressivos; branch separado `ALTO IMPACTO, revisar primeiro`; reversão = revert de commit único. Nada de dado de referência alterado (§4.4 respeitado). Impacto n/a (adiado) · confiança MÉDIA (bytes não medidos = lacuna). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | mantém EQ-23; ordena alavancas maiores primeiro |
| DEC-23 (SZ-P4) | **MANTER 512 + FRONTEIRA DOCUMENTADA (opção doc-obrigatório); lowering e raising ambos REJEITADOS** — lowering p/ 384 rejeitaria cargas legítimas 385–509 que FISICAMENTE passam hoje (regressão funcional disfarçada de soundness — a própria derivação em src/internal/stack_budget.cpp:9-24 veta "committer teto que rejeite carga legítima nem inventar meio-termo"); raising acima de 512 excede a fronteira medida N*=509/510 (troca risco de crash por conveniência — proibido pela postura). Recalibracão SOMENTE quando o HWM dinâmico xtensa/QEMU landear (gatilho observável já enfileirado: SZ-HWM/CADENA elo2 — libsdl2/hardware/aceite-estático); aí a conversão usa o frame real da família dominante (rat_of 352 B + canon_polynomial 240 B são estimativas esp-13.2.0). Ramo embarcado segue usando o teto auditado do host (interina registrada) para não rejeitar trabalho legítimo. Impacto BAIXO (zero código) · confiança MÉDIA (fronteira medida = proxy MinGW; frames xtensa estimados). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | fecha SZ-P4 até o gate HWM |
| DEC-24 (BUG-05b/08/09/10/11 — ordenação e classe) | **ORDENADO POR DESTRAVAMENTO; classes distintas** — (1) BUG-08: segue EM ANDAMENTO pela rota já decidida (NUM-05/DEC-07=B); sem arbitragem nova. (2) BUG-09: VERIFICADO-RESOLVIDO — portões simétricos p/ tokens Generated (`53bcaf3`; src/core/nodes.cpp:128-137; pin gr-F11 tests/core_symbols_test.cpp:82-92); ORIGEN-em-operator== SELADA POR-DESIGN (src/engine/definitions.cpp:26; pin engine_runtime_test.cpp:363; visível via Identifier::origin()) → §1.1. (3) BUG-05(b): ADITIVO AUTORIZADO (classe permitida por `8e41c35`) — overload NOVO `try_derivative_orders(expr, orders&, FailureKind&)` reportando InvalidArgument p/ ordem não-Rational/fora-do-intervalo (hoje silencioso: src/calculus/differentiate.cpp:106-119); API antiga intocada; micro-lote. (4) BUG-10: primeiro SÓ alinhamento documental — headers declaram comportamento NO_EXCEPTIONS = SYMMATH_TRAP(contexto,tipo)+abort; achado: o gancho SYMMATH_TRAP já transporta contexto (src/core/trap.cpp:19-27), logo "SEM mensagem" é parcialmente impreciso; try_* das fábricas quentes ADIADAS c/ gatilho (consumidor embarcado precisando recuperar sem abortar). (5) BUG-11: slice ADITIVO viável no padrão DEC-15 (`fixed_point_with_status`/`nest_while_with_status` + CompositionOutcome{converged, iterations_used}) MAS ADIADO c/ gatilho (consumidor concreto precisando de info de convergência ou lote engine dedicado) — comportamento atual determinístico e documentado (src/engine/composition.cpp:4-7). NENHUM item exige mudança de ASSINATURA; se um dia exigir, classificar ALTO. Impacto agregado BAIXO-MÉDIO · confiança ALTA em (1)(2)(4-docs); MÉDIA em (3)(5) (valor sem consumidor medido). *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | ordena resíduos S2/S3 da fila §1 |
| DEC-25 (LIM-GLD-GAPS) | **ADIADO COM GATILHO — ausência honesta definitiva enquanto não-gatilhado** — a rota de coeficiente simbólico (flatten pré-canonicalização antes do gate + expoente simbólico + parâmetros fora de Q) custa na ordem do lote GLD-01 (+1088 B compilados/+1024 B linkados medidos §9.11) para formas raras cujos casos estruturais JÁ são cobertos pelos fast-paths CPL-08/09 (decisão registrada em `f6ba677`). Sob prioridade-TAMANHO, bytes por forma não-medirada perdem p/ alavancas maiores (DEC-22). Gatilhos: (i) caso concreto registrado como card (pipeline físico/limites exigindo `a·sen(a·x)/x@0` real a² etc.); (ii) canonical-kernel ganhar redução paramétrica fazendo eval_at cobrir Q(parâmetros) — gap (c) fecha quase de graça nesse cenário. Informação que existirá no gatilho: esperado externo conferido (sympy) + design do flatten pré-gate. Enquanto isso: ausências honestas permanecem contrato (fail-closed). Revisão forçada na próxima rodada QV. Impacto n/a (adiado) · confiança ALTA no custo; MÉDIA na estimativa de demanda. *decidida por árbitro, aguarda revisão de design* — 2026-12-14 @`bb7bbb0` | mantém LIM-GLD-GAPS como ausência honesta com gatilho |

### DEC-F — Follow-ups vivos decorrentes de decisões (única parte desta seção que é fila)

| ID | Follow-up | Bloqueio |
|----|-----------|----------|
| DEC-F1 | DEC-09=A: executar a MEDIÇÃO antes/depois (contar consumidores de x^0→1 em diff/series; poucos⇒fecha, muitos⇒reverter p/ C c/ header) | pendente de verificação de status do lote |
| DEC-F2 | DEC-10=A: quando consolider, trocar convenção temporal por domínio lateral (Golden pin existente marca exatamente o que muda) + varredura de consumidores de `limit` p/ validação de domínio | agendado "depois" |
| DEC-F3 | DEC-07=C: avaliar allow_approx default-off somente APÓS B avaliada (guardas ESP32: dead-strip sin/cos/sqrt via size_budget.sh; single-precision clássico/S3) | depende NUM-05 fechar |
| DEC-F4 | DEC-03=D: escrever o doc de design de integração-definida-region-first (congelado) | sessão dedicada |

---

## 4. COB — Lacunas de cobertura/conformidade

Mapeamento Módulo→casos REAL-testado vs GAP-futuro completo: `git show 1560c95^:docs/test_conformance_plan.md`
(tabelas por módulo §1.1–1.16 com códigos de verificação M-EXAT/M-DERIV/M-GOLD/M-TBL/M-HOST/M-SUBST/M-COTA).
Residuais desta seção = o que ainda NÃO está coberto.

| ID | Lacuna | Detalhe |
|----|--------|---------|
| COB-01 | `Operation::IntegrateOverRegion` = operação órfã sem dona de teste dedicada | enum reservado c/ gap formal documentado (DEC-03=D); design doc = DEC-F4; nintegrate IteratedRange externo→interno segue failure declarado |
| COB-02 | Backlog de suítes de integração POR PAR de módulos (não executado) | integration_core_expression_engine · integration_core_head_definitions · integration_structural_index_matrix · integration_rational_structural · integration_expand_factor_simplify · integration_differentiate_limit · integration_series_bigo · integration_solve_linalg_structural · integration_matrix_expression_solver · integration_numeric_value_solver · integration_identifier_custom_rewrite · integration_trap_failure_kinds · integration_engine_composition — cenários completos no corpo antigo de module_interaction_findings (§suíte, tags [stub-ok]/[gate]) |
| COB-03 | Fatoração fora de Q (x²−2 sobre extensões radicais) | gap declarado src/algebra/factor.cpp:126; ⚠️ conformance §1.4 |
| COB-04 | Casos residuais da amostra G&R | VER §INT: SR-14/29/33/47/66/67/70/85 pendentes; SR-87/88/89 ELÍPTICAS permanentemente FORA (Liouville); teto real 86/89; SR-61/SR-86 resolvidos (histórico) |
| COB-05 | Normalização radical √8→2√2 | gap cosmético (Cardano/emissores; conformance §1.13/1.14); ⇄ paralelizável — **ADIADO c/ gatilho (§3 DEC-17)**: fazer AGORA seria ALTO (cascade de goldens de forma canônica); reabrir quando GAP-02/D6 (dono do canonical-kernel de radicais) executar, ou CONV-100c desbloquear, ou reclamação concreta registrada |
| COB-06 | Stress level: expressões grandes sob ResourceLimits (memory_budget_bytes/max_nodes) — alvo embarcado | spec dos 200 testes (tolerâncias canônicas: inteira=exata; decimal/trig 1e-10; derivada/integral numérica 1e-7; complexo 1e-6 — sempre explícitas por parâmetro, nunca globais) |
| COB-07 | Auditoria de atalhos-mascaram-lacunas (SHC) — **AUDITORIA FECHADA** (relatório docs/audit/shortcut_masking_report.md completo até §10.4, base `467de06`; o próprio §9 deste documento já a registrava como fechada). Fila viva = CONSOLIDAR os cards SHC-* a partir das técnicas gerais ausentes do §3 do relatório | achados acionáveis vivem em docs/audit/shortcut_masking_report.md + docs/audit/failures.jsonl (§3 "lacunas por TÉCNICA GERAL AUSENTE" a consolidar); sementes (i)–(vi): squeeze vs série-geral, cociente-de-líderes Taylor, fator-principal collect/apart, geradores k∈ℤ sin(f)=c, ordem-de-if rules.cpp, fold_sum pós-EQU-001 — consolidar cards SHC-* aqui (relatório já fechado ⇒ não resta espera por ele; resta triagem humana dos cards) |
| COB-08 | Módulos FORA/fronteira declarados: contorno/impróprias (IA) dependem de ilha Complex (CPL-04); elípticas FORA por Liouville; EDP e valor-de-contorno fora do ode.hpp (declaração do header) | contrato intencional — manter visível p/ não re-abrir como bug |
| COB-09 | Mapa das especializações por família transcendental espalhada (meta do dono: adicionar/remover função = uma entrada de tabela) — inventário canônico gravado em `docs/reference/inventario_especializacoes.md` (`1960582`: 48 pontos TRA-01..48, blast-radius medido ~16 sítios de produto + schema candidato FnSpec + ordem de migração + teste de trivalidez) | passos 1-4 da migração EXECUTADOS por `generaliza-transcendentes` (`df58bac`/`31e2096`/`e2cb2a3` + ablação GLD-01 `f6ba677`; estado de passos 5-6 = COB-10); addendum pós-migração §10 do inventário em `bb7bbb0`; fusão de identidades exige prova de não-mudança de casamento (precedente EQ-23) |
| COB-10 | CAT passos 1-4 da migração EXECUTADOS (`f6ba677` GLD-01; catálogo `src/internal/fn_catalog` + consumidores diff/integ/gates/liate/notáveis — hashes nos commits CAT-A/B/C): donos duplicados fundidos, quatro noções de família unificadas, scan R2 314→277 linhas, delta medido +96 B compilado / −512 B linkados (§9.12 do ledger). PENDENTE (risco ALTO MUDA-CASAMENTO, arbitragem do dono): passo 5 cadeia solver TR A-37..41 (strings de stage pinadas em goldens) e passo 6 fusão de identidades TRA-13..16 (precedente EQ-23); pré-requisito: prova prévia de não-mudança de casamento | ARBITRADO (§3 DEC-21 @`bb7bbb0`): PASSO 5 (cadeia solver TR A-37..41) AUTORIZADO-condicionado em branch separado `ALTO IMPACTO, revisar primeiro`, dados-only c/ oráculo ctest integral + varredura record_trace before/after (evidência nova: o bloqueio "goldens pinam strings de stage" está DEFASADO — zero pins em tests/ na HEAD); passo 6 (fusão identidades TRA-13..16) CONTINUA PARADO c/ gatilho (dor concreta registrada ou harness diferencial dedicado); recomendação documental p/ docs/reference/inventario_especializacoes.md §6 (não editável nesta rodada): atualizar a linha do passo 5 e o fato 4 da coluna "Por quê nesta ordem" |

---

## 5. MED — Follow-ups de medição (tamanho/RAM/LTO — só itens acionáveis; histórico no git)

| ID | Item | Estado |
|----|------|--------|
| SZ-EXEMPLOS | Missão "API Tour ≤512 KB no ESP32" CONCLUÍDA-MEDIDA: iostream fora dos exemplos (`22081aa`/`6118ff0`/`0230f75`, stdout byte-idêntico); fatia em 8 famílias `323173f` REVOGADA pelo dono + revert `72657fc`; estado final: monólito completo SEM iostream **799.758 B stripped** na régua canônica build-embed (984.590 B c/ link estático) — acima de 512 KiB por piso físico (~230 KB libstdc++-estático); detalhes+provas vivos em docs/size_ledger.md §10 | concluído-medido — âncora (2ª purga) |
| SZ-P1 (P-LTO) | Virada `SYMMATH_LTO` default-OFF→ON no perfil embarcado. Option landed (`65a88f2`, guard GNU-não-MinGW — link COFF comprovadamente quebra). Delta lab: proxy x86-64/GCC-WSL 35.016→26.824 B (−8.192, −23,4%) ROTULADO proxy jamais footprint xtensa; xtensa bare-metal incremental −92.680 B/−48% (esp-13.2.0, controle x-gcf). TRIAGEM pós-LTO read-only: símbolos vivos 21.452 B/144 símbolos controle → 16.515 B/76 sob LTO. **AGUARDA-HWM-COM-LTO** (QV2-3) | gated — protocolo abaixo |
| SZ-P1-proto | PROTOCOLO de verificação na virada (conteúdo do antigo doc-de-decisão size_report §7, fundido aqui): (1) build-embed+build-wsl ctest FULL verde nos dois modos; (2) goldens NUMÉRICOS byte-idênticos RE-verificados nesta HEAD (bisseção/Simpson/RK4/n_value c/ cotas); (3) -fsanitize=address,undefined sob flags do perfil; (4) module_budget ≤200 KiB + gate flash factual; (5) HY-05 rebuild fresco pós-mudança-de-flag. PARADA DURA classe S1-latente-UB se qualquer golden falhar | pendente do gate anterior |
| SZ-P1-risks | Riscos herdados p/ a virada: (a) frames crescem sob inlining inter-TU — tetos stack_budget auditados SEM LTO devem ser re-auditados; (b) `-fstack-usage` sob -flto NÃO mede inlining inter-TU honestamente; (c) module_budget fica semanticamente INVÁLIDO sob LTO (objetos=GIMPLE IR) — portões permanecem no build não-LTO; (d) componentes IDF c/ linker fragments ficam FORA do LTO compile-time (restrição de design futura se houver colocação IRAM manual); (e) tempo de build cresce (CI, aceitável opt-in) | registrado |
| SZ-HWM | HWM DINÂMICO pós-LTO BLOCKED-HONESTAMENTE: QEMU exige libSDL2 sem sudo (+pool 404). O que existe: HWM ESTÁTICO xtensa esp-13.2.0 SEM LTO rotulado (~Node()=560 B FIXO pós-VIA-D; canon rat_of 352 + canon_polynomial 240 + canon_rat_functions_equal 224 ⇒ ≈592 B/nível; FreeRTOS 3584⇒~6 níveis · 4096⇒~6–7 · 8192⇒~13–14 vs fronteira host 509/510). Três saídas offered ao usuário: (i) sudo libsdl2 no WSL · (ii) hardware físico · (iii) aceitar HWM estático rotulado assumindo risco POR ESCRITO | AGUARDA-opção-usuário |
| SZ-P4 | Teto de profundidade: bisseção NOVA pós-VIA-D = **n≤509 passa / n=510 falha** (dominator migrou p/ CONSTRUÇÃO/canon Add c/ folha transcendental, NÃO destruição). HWM estático compara c/ N*=202 antigo (workloads distintos — números de métodos distintos NÃO são substitutos). [PROVISÓRIO-TODO] 512 PERMANECE INTACTO sem lowering — decisão humana: lowering ex. 384=fronteira−25% OU manter-documentando-fronteira. K=32 cairia frame proporcionalmente (não mexer c/ lote landeado sem medição nova) | DECIDIDO (§3 DEC-23 @`bb7bbb0`): MANTER 512 + fronteira N*=509/510 documentada; lowering REJEITADO (rejeitaria cargas legítimas que passam — regressão disfarçada de soundness), raising REJEITADO (excede fronteira medida — troca crash por conveniência); recalibração somente no gate HWM dinâmico xtensa (SZ-HWM/CADENA elo2) |
| CADENA-QV2 | Trilha de elos vinculante: elo1 destruição iterativa ✅ (`f1ec91c`) + bisseção NOVA ✓ + fechamento SZ-P4 ✓ (`afe40c1`) · elo2 HWM-COM-LTO ⛔ tooling (SZ-HWM) · elo3 doc-de-decisão LTO Fase 2 versionado (agora §SZ-P1-proto deste arquivo; corpo antigo size_report §7) · elo4 sampler racional diádico por ÚLTIMO c/ DOIS pins. WORDING CANÔNICO: "LTO Fase 2 PERMANECE GATED atrás do HWM-com-LTO; pulado para sampler racional diádico por bloqueio de tooling documentado" | EM ANDAMENTO |
| P-SAMPLER-RATIONALS | Sampler nintegrate: pré-avaliação da árvore REJEITADA por medição (compartilhamento = 0,00% das 1.134.599 allocs/op; dominador 98,4% Integer::divmod→vector<unsigned> na refinação por painel). Rota aprovada (QV2-2=(i)): dyadic-mode interno nos pontos de painel — RESTRIÇÃO DE DESIGN dura: nada observável sai por construção (representação pública gcd-normalizada; dumps/format imutáveis); evals=1837 byte-idêntico (pin docs/reference/size_char_baseline_c1c2.txt) = confirmação de propriedade projetada, JAMAIS detector de vazamento; F10 PROVADA = segundo gate independente; CASO-LÍMITE honesto p/ expressões não-dyádicas (desempenho heterogêneo documentado nunca silêncio); DOIS pins antes de escrever código | ENFILEIRADO (depois da cadeia QV2) |
| SZ-P3 (P-HEAP-C4 / P-PILHA) | Heap: ~80% das ~14k allocs/op temporários bignum (Integer vector<unsigned>) — exige design small-buffer/arena antes de patch. Pilha: worst-case integrate_node ×kMaxDepth vs tasks FreeRTOS 3,5–8 KB ⇒ sugerir high-water-mark; valores x86 não transferem (repetir -fstack-usage xtensa c/ toolchain/hardware) | AGUARDA-DESIGN |
| P-ONDAS-S | Sobreviventes do gc no consumer mínimo: S1 cluster dump/format/fn_kind_name (~3,2 KB — EM GRANDE PARTE ABSORVIDO pelo LTO: sob LTO somem do set vivo), S2 clones ctor Rational (~1,7 KB), S3 instanciações vector<unsigned> vivas (~0,76 KB), S4 structural_order (695 B; exige prova de equivalência canônica). Landear D2 Fase 2 torna S1–S3 obsoletos por confirmação adicional; futura onda sob LTO começa dos 16,5 KB remanescentes | ADIADO (ordem humana C1..C5 manteve-os) |
| HY-07 | Ordem canônica de regen dos apêndices D/E de docs/API.md: rodar `bash tools/regen_api_inventory.sh --write` ANTES de `bash tools/gen_api_surface.sh --write`; na ordem invertida o apêndice E é CEIFADO (~1700 linhas perdidas) e os portões api_docs_inventory/api_surface_signatures ficam vermelhos — reparo: reexecutar ambos na ordem correta. Observado empíricamente nesta sessão (lote DEC-15, restauração completa verificada; wc -l 3097→1373→3119) | REGISTRADO (regra operacional vigente) |
| LEVELSPEC-WOLFRAM | Ancestralidade colapsante LANDEADA (`df6ae23`, comentário-only + golden 'ancestral-block-contrato'). GAP vivo = alternativa wolframiana (2): REAPLICAÇÃO recursiva sobre descendentes p/ semantics {n} completa — INVERTERIA comportamento documentado; exige OK humano explícito + pin novo/atualizado + regen coordenado. Ninguém executa por inferência | GAP VIVO (aguarda arbitragem humana) |
| LIBSIZE-EH-SHIM | **ALTO IMPACTO, revisar primeiro** — shim EH de link no perfil embarcado (`src/internal/embedded_eh_shim.cpp` + `-Wl,-u,__cxa_demangle` no CMakeLists): mata cp-demangle.o (~58 KB) do link ESTÁTICO. Medido EMBED-EST: embedded_min 230414→171534, api_tour 983566→924686 (commit desta rodada). Mudança de COMPORTAMENTO só em caminho-de-bug de terminate (nome do tipo vira "unknown"); reversão trivial documentada em docs/size_ledger.md §9.10 | LANDEADO-MEDIDO · RATIFICADO formalmente (§3 DEC-18 @`bb7bbb0`) — revisão de design PODE subsequentemente invalidar a resolução |
| LIBSIZE-MANIFEST-CRLF | blob CRLF de tools/modules.manifest no git normalizado p/ LF no lote do shim EH (`aad797f`); regra viva: reescrever manifest sempre em LF (portão module_budget depende de cobertura textual) | RESOLVIDO — âncora (2ª purga; detalhe no corpo de `aad797f`) |
| MED-HIST | Histórico de medições reduzido a ponteiros: campanha tamanho (C1 `8f94d36` −784/−860 B text; C2 `5853732` −208/−189 B; baseline embedded_min 44.046 B MinGW / 35.016 B WSL; S1-medido-e-REVERTIDO lição "medir antes de escrever") — corpo completo recuperável em `git show 1560c95^:docs/size_report.md`; medições LTO detalhadas (frames por função, build times, ranking pós-LTO, decomposição sectioning-vs-LTO −81.920 B/−432.632 B xtensa) — `git show HEAD@{unificação}:docs/lto_report.md`; trilha viva corrente permanece em docs/size_ledger.md (artefato vivo, regenerável via tools/gen_size_ledger.py) | — |
| LIBSIZE-F0 | Missão libsize (~400 KB): inventário Fase 0 gravado em docs/size_ledger.md §9 (ranking TU/símbolos com tools/size_symbols.py, mapa de usos = 0 dead code nos top consumidores, duplicatas + piso físico). Veredito medido: footprint linkado da superfície COMPLETA já <400 KB (~209 KB stripped COFF, CRT exceto); o número de 743→742 KiB é soma de OBJETOS (COMDAT infla ~3,5×). Reduções sem perda funcional landeada: `f45de07` rsub→rat_sub único (−448 B), `ac7758c` flatteners manuais → canon_flatten dono único, `6ca9b9e` wrapper poly_at removido (Δ bytes ≈ 0 — GCC já inlineava). Para baixar MAIS 1 KiB compilado sem perder surface exigem decisão humana: fatiar famílias opt-in (LP ~25 KiB · ode/optimize ~21 KiB · solver-symbolic 64 KiB), fundir RatZ→CanonRatForm (muda EQ-23, risco ALTO) ou LTO (SZ-P1 gated em hardware) | registrado (§9 do ledger) — nota de arbitragem (§3 DEC-22 @`bb7bbb0`): fusão RatZ→CanonRatForm PERMANECE RECUSADA como ação imediata sob prioridade-TAMANHO (ganho estimado ~1%, EQ-23 tecnicamente válido; reabre por gatilho após alavancas maiores medidas) |

---

## 6. HIST — Recém-concluídos (IDs citados externamente; resolução de âncoras)

Linhas magras para consumers externos (README/incidentes/reference/tools citam estes IDs; o
detailamento vive no corpo do commit citado):

| ID | O quê | Commit |
|----|-------|--------|
| INT-01 | integrações gerais (amostra 79/89 pós-lote) | `2bf3869` |
| TRG-02 | ramos DEC-04=B entregues | `16a3444` |
| TRG-03 | valores especiais π-opaco (tabelas sen/cos/tan quartos; polos=ausência) — precondição F2 | `a955f3e` |
| TRG-04 / CPL-07..10 | fatoração/agressividade trig + onda complexos QV2 | `7cb0773` (lote) |
| CAL-001 | camada paramétrica de integração | `d980b5c` |
| CAL-003 / DEC-11A | condições de polos em tan/sec/csc | `c9c48e7` |
| SLD-02 | Bhaskara simbólica paramétrica | `f1bea52`; parametric_linear_root `08a3ce8` |
| SOLV-D1 | proven_empty/multiplicidade corrigido | `26b2416` |
| Solver engine GO F1+F2 | report canônico docs/solver_engine_report_fecho.md | `cbd34f1` |
| D2 Fase 1 | option SYMMATH_LTO default-OFF | `65a88f2` |
| elo1 QV2 | destruição iterativa | `f1ec91c` |
| SZ-P4 fechamento | hunks congelados + bisseção NOVA | `afe40c1` |
| MAT-04 | LU/eliminação c/ pivô simbólico decidível | `bd9ce6f` |
| NUM-02 | somas infinitas aceleradas (Wynn/AlternatingSigns; Euler–Maclaurin gap declarado) | `abd7f63` |
| XDO-07 | PrincipalValueOnly política B+C | `69b1875` |
| CPL-08 / CPL-10 | precedência-integrais-definidas disjuntas | `78e1ff4` / `00f1680` |
| DES-12 / DES12-FRONTIER | contrato identidade-vs-ausência + FrontierReport | `5e64eb1` / `f7f6bc0` |
| EMBED-DEMO-GUARD | exemplos fora do profile EMBEDDED (portão ALL restaurado) | `6c610a5` |
| COAB-01 | resíduo coabitação DES-12 landeado pela frente dona | `35eaba5` |
| df6ae23 | ancestral-block contrato documentado | `df6ae23` |
| adfea56 | ABSTRACT-S2B gate ∫simétrico | `adfea56` |
| f220b75 | XDO-03 iteração sobre região ConditionalUnchecked | `f220b75` |
| INT-N3 (N3=OPCAO_C) | `fold_sum` fusão SUBSET SEGURO (`a+a→2a`) entregue: fusão por monômio canônico via internal/poly_canon na dobra aditiva; fronteira assintótica O(...)/não-canonicalizável segue deduplicação estrutural — evidência verificada src/calculus/calc_detail.cpp:43-75 (bloco `[INT-04]` LikeFold) + tests/calculus_integral_series_test.cpp:1787+ | `2444b53` |
| INT-ADC | Advisory U7e executado: módulo `rat_detail` promovido de linalg para src/internal/rat_detail.hpp e src/internal/rat_detail.cpp (módulo dedicado internal-linear no manifest, includes atualizados, portões verdes pós rebuild limpo) — verificado hoje no próprio header (src/internal/rat_detail.hpp:1 cita INT-ADC) e em tools/modules.manifest:26 (`internal-linear`) + CMakeLists.txt:138 | `d29ace2` |
| SHC-DIF-01 | d\|qx\|=sign(qx)·q sob nonzero(x) p/ q∈ℚ\{0} (família \|q·x\| em diff_abs); guards de recusa mantidos (xy≠0/offset/base símbolo) | `afdfd1c` |
| HY-04/HY-05 | regras operacionais (pinar fronteira pelo CANAL; rebuild limpo antes de atribuir falha) | corpo dos commits; regra vigente registrada aqui: HY-05 = antes de abrir item formal, rebuild limpo DO ALVO e recompare (falhas silenciosas 0xc0000409 podem ser artefato stale ODR) |
| TRG-sec-csc (DEC-06=B) | fábricas sec/csc/sech/csch sobre pow(fn,−1) SEM enum novo + pythagorean estendida — destrava INT-06/SR-47; evidência atual: include/symmath/core/expression.hpp:312-315 + src/core/expression.cpp:426-429; goldens algebra_trig_identities_test + calculus_integral_series_test | `5bc728d` |
| CONV-100b | casos [R] 83–92 provados via canal guardado DEC-01=B c/ condições Nonzero conferidas uma a uma — evidência atual: tests/equivalence_100_test.cpp:346+ (`proves_R`; cenários :367+; refs de linha defasadas na purga anterior corrigidas nesta rodada pela nomenclatura `418136e`) | `ca44c4e` |
| COR-05 | fase 1 do canal de condições (DEC-05=C): overloads substitute/simplify recebendo GuardedExpression repropagam condições — evidência atual: include/symmath/algebra/structural.hpp:55-57 + include/symmath/algebra/simplify.hpp:77 | `8be92b2` |
| XDO-01/XDO-02 | `derive_vector`/`limit_vector` aditivos com FailureKind propagado (N4=A) | `999a214` |
| HY-06 | tools/function_length.py rotula função pela própria assinatura (definition_name varre janela baixo→cima — tools/function_length.py:36); baseline COMPATÍVEL 33→33 c/ 4 chaves renomeadas e contagens idênticas (45/116/52/165); prova empírica .szwork/hy06_probe.cpp | `f4e0833` |
| NUM-05 (=BUG-08) | opção B completa da DEC-07 (approximation_of + trusted_value + traps digits≤0 + distinções pinadas nos três contêineres) — âncora completa em §1.1 BUG-08; opção C segue viva em DEC-F3 | `1703957` |
| NUM-PREC-DOC | comentário stub-defasado de `n_value` em include/symmath/numeric/value.hpp corrigido p/ descrever o comportamento REAL (Rigorous-só-exato em Q + ausência honesta fora de Q + rejection digits≤0) — **CONCLUÍDA**: commit `a2fa7e2` (+5/−2 comment-only); gates HY-07 rc=0 na ordem (regen_api_inventory → gen_api_surface, 340/340 símbolos); a linha de registro docs/reference/gap_numeros_wolfram.md §4 (NUM-PREC-DOC) resolve quando landear | `a2fa7e2` |

---

## 7. LONG — Longo prazo (doc de design obrigatório antes)

| ID | Item | Condição |
|----|------|----------|
| LONG-01 | Hermite Reduction | doc de design aprovado |
| LONG-02 | Risch | missão dedicada; decisão do usuário |
| LONG-03 | Arena/ponteiro intrusivo substituindo shared_ptr em Node | decisão de representação (casa c/ DES-04 e tag F9) |

---

## 8. ARQ — Arquivos obsoletos arquivados (não apagar histórico — docs/archive/)

- docs/archive/notes_unit5_design.md — U5 concluída; extraídos TRG-05/INT-06
- docs/archive/notes_unit6_design.md — U6 concluída; extraído INT-12 (multi-radical)
- docs/archive/notes_unit7_design.md — U7 entregue; retails na fila (§INT/COB-04)
- docs/archive/questionario_decisoes.md — D1–D7 RESPONDIDO; registro consolidado §DEC acima

---

## 9. PROC — Tabela de procedência dos fontes APAGADOS nesta unificação

Recuperação de qualquer conteúdo: os 13 fontes foram apagados no commit `1560c95`; o texto íntegro
de cada um vive na árvore ANTERIOR: `git show 1560c95^:docs/<arquivo>` (verificado para os 13). Para
outra remoção futura: `git log --diff-filter=D --oneline -- docs/<arquivo>` localiza o commit e
`git show <hash-anterior>:docs/<arquivo>` restaura.

| Fonte apagada | Itens fundidos (nº) | Destino neste documento |
|---|---|---|
| docs/decisiones.md | 15 decisões (DEC-01..11, N1..N4) + PACOTE D1–D7/bônus + apêndice QV2 (10 itens) | §DEC (registro) + §DEC-F (follow-ups vivos) + gatilhos distribuídos (§FEAT/§MED) |
| docs/questionario_decisoes_v2.md | 10 respostas QV2 + onda autorizada | §DEC QV2-1..10; estados em §FEAT/§MED |
| docs/complex_analysis.md | gaps D-complex-1..9 + decisões de superfície | §CPL (CPL-01..06 mapeados a D1/D3/D4/D5/D6/D7-8; novos CPL-09/12/13); mitigations em CPL-05 |
| docs/cross_domain_report.md | XDO-01..07 + bugs gr-X01..X05 | §XDO + §BUG 1.1 (corrigidos) + §HIST |
| docs/module_interaction_findings.md | F1–F13 + suíte de integração por par | §BUG (BUG-01..11 ← F1,F2a,F3,F5,F6,F8,F9,F10,F11,F12,F13) + COB-02 (suítes) + ponteiros COR-06/XDO-04/DES-01 |
| docs/parametric_audit.md | 6 gaps declarados + 1 bug corrigido + notas por-design | §INT-PAR + §BUG 1.1 + MAT-NOTA + §HIST |
| docs/integracao_roadmap.md | níveis L1–L12 (snapshot campanha) | §INT (L10 absorvido; L11/L12=LONG-01/02; L7–L9 concluídos→§HIST/README) |
| docs/proposta_suite_matematica.md | tolerâncias + critérios de aprovação da spec dos 200 testes | COB-06 (tabela de tolerâncias inline) — restante consumido pelo plano de conformidade |
| docs/test_conformance_plan.md | filas §2 (13 itens) + lacunas ⚠️ por módulo + operações-sem-dona | §COB (COB-01/03/05/08) + items já rastreados (§NUM-ODE/OPT-CONST/LIM-SQUEEZE/CONTOUR/MULTIRANGE) + ponteiro de recuperação no topo §COB |
| docs/residual_inventory.md | tabela SR-* + curva + Unidade-8 opcional | §COB-04 + §INT-11/INT-05/INT-12 (SR-14/29/33/47/66/67/70/85; elípticas FORA; SR-61/86 resolvidos) |
| docs/lto_report.md | veredito opt-in condicionado + riscos (MinGW/IRAM/module_budget) + medições | §MED (SZ-P1/SZ-P1-proto/SZ-P1-risks/MED-HIST) |
| docs/size_report.md | proposta LTO Fase 2 §7 (protocolo 5 itens) + propostas P-* + campanha C1/C2 | §MED SZ-P1-proto (protocolo fundido literalmente) + P-SAMPLER-RATIONALS/SZ-P3/P-ONDAS-S + MED-HIST |
| docs/missao_solver_engine.md | planos vivos F3/F4a/F4b/F5 + contratos/goldens + DEC-S1..S3 | §SLD (SOLV-F3/F4a/F4b/F5) + §DEC PACOTE D1 + corpo completo recuperável via git |
| **FONTE VIVA (NÃO apagada):** docs/audit/shortcut_failures.jsonl (41 registros contados nesta purga, campo extra `front`) + docs/audit/shortcut_masking_report.md (auditoria SHC fechada, base `467de06`; evidência textual dos probes em docs/audit/fragments/{lim,int,dif,slv,alg}/) | achados acionáveis S1/S2: ALG-001 · ALG-003 (S2-candidato); SLVF-001 CORRIGIDO (`02cfd5b`, ver §1.1) | §1 BUG-14/BUG-15 (+histórico §1.1 BUG-13); fichas/detalhe permanecem NOS próprios arquivos (vivos — acessíveis sem git; diferente das linhas acima, cujo conteúdo íntegro exige recuperação via git) |

FIM DO TODO UNIVERSAL — fonte única de trabalho pendente do SymMath.