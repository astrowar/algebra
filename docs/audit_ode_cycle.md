# Ciclo de Auditoria Adversarial OAD — zona NOVA (ode_advanced / ode_families / rota PV)

Data: 2026-06 (sessão única). Auditado em `9b35aff` (HEAD ao iniciar). **Nenhum arquivo de produção
(src/include/tests) foi alterado** — apenas `evidence/audit_ode/**` e este documento.

Zona auditada (código entregue nos commits `3009ad7`..`9b35aff`):

1. `include/symmath/numeric/ode_advanced.hpp` + `src/numeric/ode_advanced.cpp`
   (`locate_ode_events`, `bvp_shooting`, `stiffness_diagnosis`, `ode_jacobian`) — superfície declarada,
   corpos de AUSÊNCIA NOMEADA.
2. `include/symmath/solver/ode_families.hpp` + `src/solver/ode_families.cpp`
   (`ode_solve_exact_differential`, `ode_solve_homogeneous`, `ode_solve_bernoulli`,
   `ode_solve_power_series`, `ode_solve_ivp_laplace`).
3. Rota PV: `calc_integ::pv_definite_route` (`src/calculus/integ_detail.cpp:1290-1546`, incluindo
   `parse_pv_term`/`read_elementary_term`/`pv_term_contribution`) + gates em
   `src/calculus/integrate.cpp` (`transcendental_pole_gate` :1494, `root_placement_verdict` :1673,
   `dyadic_bracket_scan` :1651, `deflate_rational_roots` integ_detail.cpp:1892,
   `pole_gate_publication` :1864, `audit_polynomial_base_roots` :1798).

## Status baseline (pré-ataque)

- Build dedicado: `C:/dev/algebra/build-auditode` (Ninja + g++ 16.2 UCRT, Debug) — OK.
- `ctest --timeout 90`: **13/13 verdes** (log `evidence/audit_ode/ctest_baseline.log`, RC=0).
- ASan indisponível no toolchain Windows (`cannot find -lasan`); executado sob WSL/Ubuntu g++ 15.2
  com `-fsanitize=address` (biblioteca inteira recompilada): probes de traversal/recursão/rota PV
  terminam com **0 erros AddressSanitizer** (`evidence/audit_ode/probes/*_asan.out`).

---

# PHASE-A — Mapa estático da zona

## Faces públicas e canais de recusa

| Face | Canais declarados (bloco normativo) | Observado |
|---|---|---|
| `locate_ode_events` | `empty_event_list` / `null_condition` / `direction_out_of_range` → InvalidArgument; senão NotSupported `no_event_detection_hook` (hpp:104-108) | Corpo ALSO emite `system_without_unknowns` e `non_rational_interval_bounds` (cpp:102-115) — **não listados no contrato do hpp** → card OAD-105 |
| `bvp_shooting` | 6 motivos InvalidArgument + `bvp_backend_not_implemented` (hpp:150-160) | Ordem实测 confere (component_out_of_range vence borda não-racional; conforme lista) |
| `stiffness_diagnosis` / `ode_jacobian` | system/bounds → InvalidArgument; senão ausência | Confere; `components` preenchido mesmo sob InvalidArgument (janela harmless, documentado no código) |
| `ode_solve_exact_differential` | exatidão provada antes de publicar; não-exata → NotSupported; prova que não fecha → ResourceLimit | Confere (P7c) |
| `ode_solve_homogeneous` | publica só com derivada total fechando; singulares só re-provadas | **Bug na construção do candidato singular** → OAD-102 |
| `ode_solve_bernoulli` | n∈{0,1} delega ao núcleo com prova por identidade; geral → ResourceLimit medido | Confere |
| `ode_solve_power_series` | tetos [1,32]; fatorial fora de long long → ResourceLimit; verificação independente por k-ésimas derivadas | Confere + ambiguidade vacua → OAD-106 |
| `ode_solve_ivp_laplace` | validação de forma ANTES da recusa NotSupported | Confere (todos os 5 canais) |
| `pv_definite_route` (opt-in) | j=1 → log telescópico; j≥2 interno/borda → Divergent; cauda quadrática → Unsupported | **j ímpar ≥3 interno converge mas é declarado Divergente** → OAD-101 |
| gate polos FTC | budget 64 do walk; estouro DECLARADO como "fica indeciso → recusa nomeada" | Implementação devolve audit VAZIO (fail-open) → OAD-103 |

## Hipóteses de defeito levantadas (ritual SHC 50/51) e desfecho

| # | Hipótese | Desfecho |
|---|---|---|
| H1 | Bisseção dyadic sob budget estourado publica Closed indevido | **Não**: retorna false → Inconclusive → recusa (fail-closed correto nesse ponto). Mas o ORÇAMENTO DO WALK que a alimenta falha open → OAD-103 |
| H2 | Deflação racional com coeficientes degenerados/lider zero | Não-defeito: lider nulo vira NotSupported nomeado (series) e deflation tem guarda anti-laço (`reduced.size() == current.size() break`) |
| H3 | Polo EXATAMENTE na borda do intervalo | Não-defeito: `at_lo/at_hi zero → InsideOrOnEdge`; PV rota → Divergent em borda (pin `decfut01_pv_polo_na_borda_diverge`) |
| H4 | j=1 com resíduo nulo | Não-defeito: cover-up nunca emite coeff zero; ratio==1 contribui log 1 = 0 legitimamente (pin `decfut01_pv_improper_parte_inteira_fecha`) |
| H5 | Tangência de multiplicidade par dentro do intervalo | Não-defeito já pinado pela casa (`shc248_multiplicidade_par_recusa`: jamais Closed); fronteira DECLARADA no bloco DEC-FUT-01 |
| H6 | Matchers por padrão em exprs profundas (stack/limite) | Não-defeito: fábrica AST tem limite defensivo próprio (`std::overflow_error "profundidade acima do limite defensivo da AST"` mensurado em profundidade ≥2000); walk sob ASan limpo |
| H7 | Bernoulli n=0/1 degenerando em linear | Não-defeito: delegação com residuo provado sobre a MESMA equacao (resid_ver=1 medido) |
| H8 | Série com raio-zero | Não corpus: série publicada é truncamento polinomial VISÍVEL (`truncated_at` exclusivo); sem alegação de raio |
| H9 | Matriz 0x0-style nos tipos novos | Não-defeito: `JacobianOutcome` com equations vazias → `system_without_unknowns`; `complete()` exige components>0 |
| H10 | Aritmética Rational de borda (overflow de numeradores) | Não-defeito: guardas `fits_long_long` → ResourceLimit nomeado (fatorial 31!, coeficientes gigantes) |
| H11 | **PV de polo ímpar ordem ≥3 interno** | **CONFIRMED OAD-101** |
| H12 | **Soluções singulares homogeneas com variável errada** | **CONFIRMED OAD-102** |
| H13 | **Budget do walk de polos fail-open** | **CONFIRMED OAD-103** (irmãos PLANOS não somam orçamento — é por profundidade; ataque bem-sucedido exige aninhamento real) |
| H14 | Gate transcendental precede o opt-in PV (tan tem PV) | GAP-info OAD-104 (tensão entre duas DEC ratificadas; decisão do dono) |
| H15 | Contrato do hpp de events omite canais emitidos pelo corpo | GAP-info OAD-105 |
| H16 | `recurrence_verified` vacuamente falso quando terms ≤ ordem | GAP-info OAD-106 |
| H17 | Exata com M=N=0 publica família `(0 = C#1)` | GAP-info OAD-107 |

Escala de severidade proposta: **S1** cosmético/info · **S2** canal/contrato inconsistente ou garantia
declarada perdida · **S3** conteúdo matematicamente errado publicado em face pública · **S4** publicação
insonsa (número/Closed sobre divergência). Nada nesta zona atingiu S4 (nenhum Closed atravessou polo —
invariante de ouro verificada em todos os ataques).

---

# Cards provisionais OAD-1xx

## OAD-101 — CONFIRMED-severidade-3 — PV declara Divergent onde o valor principal CONVERGE (polo ímpar ordem ≥3 interno)

- **Onde**: `src/calculus/integ_detail.cpp:1500` —
  `if (interior && element->power != 1) return PvVerdict::Divergent;   // ordem >= 2 explode`
  (e o comentário normativo :1298-1301 "exclusão simétrica mata só o termo log").
- **Por que está errado**: para o termo `c/x^j`, a primitiva tem singularidade ~`x^(1-j)/(1-j)`. Na
  exclusão simétrica o termo divergente vale `G(-ε)-G(ε)`; com **j ÍMPAR**, `1-j` é PAR e
  `(-ε)^(1-j) = ε^(1-j)` → o termo divergente **cancela**. O PV converge se todo polo interno for de
  ordem ÍMPAR (para j par permanece divergente — controle medido). O comentário "ordem >= 2 explode"
  vale só para ordens PARES.
- **Witness a mao**: `PV ∫_{-1}^{2} dx/x³`, `G(x) = -1/(2x²)`:
  `[G(-ε)-G(-1)] + [G(2)-G(ε)] = (-1/(2ε²)+1/2) + (-1/8+1/(2ε²)) → 1/2 - 1/8 = **3/8**` (ε cancela
  exatamente). E `∫_{-1}^{1} x^{-5}`: integrando ÍMPAR → PV = **0**.
- **Witness WolframScript** (`evidence/audit_ode/wls/witness_pv_odd.wls`, saída em `.out`):
  `Integrate[1/x^3,{x,-1,2},PrincipalValue->True] = 3/8` (num `0.375`); `1/x^5` em `[-1,1]` = `0`;
  controle `1/x^2` em `[-1,2]` permanece não-aval/i_defined (diverge) — coerente.
- **Evidência literal da engine** (`evidence/audit_ode/probes/pv_odd_power.out`):
  ```
  A: PV-integral x^-3 em [-1,2]: status=divergent resolved=0 failure=0
  C: PV-integral x^-5 em [-1,1]: status=divergent ...
  B: PV-integral x^-2 em [-1,2]: status=divergent (controle correto)
  D: PV-integral 1/(x^2-1) em [-3,3]: status=principal-value-only (pin da casa intacto)
  ```
- **Self-test do verificador** (`evidence/audit_ode/verify/verify_101.sh`, log `verify/selftest.log`):
  normal → exit 0 (evidência confirmada); tamper injeta `status=principal-value-only` no caso A e
  `3/8→7/8` no witness → verificador FALHA (pega o defeito). Documentado antes do veredito.
- **Impacto**: face pública opt-in (`IntegrateOptions::principal_value=true`) devolve status
  matematicamente falso (Divergent) para integrais PV-convergentes; nenhum número fabricado (direção
  conservadora), mas automação a montante roteia errado. Fix sugerido (para o dono despachar): permitir
  j ÍMPAR interno na rota — fragmento `A·[(x-r)^(1-j)/(1-j)]` avaliador-side + log telescópico, ou
  recusa tipada enquanto não se prova.

## OAD-102 — CONFIRMED-severidade-3 — Soluções singulares homogeneas construídas com a variável ERRADA (`y = r·y` em vez de `y = r·x`)

- **Onde**: `src/solver/ode_families.cpp:268` —
  `const Expression candidate = make_mul({solution[0].to, y_variable});`
  A solução perdida pela divisão por `F(v)-v` é a reta `y = r·x` (dependente vezes a
  INDEPENDENTE); o código multiplica pela DEPENDENTE.
- **Efeito dupla-face**: (a) para `r ≠ ±1` nem mesmo a tautologia passa no prover (`relation_proven`
  exige identicidade em (x,y)); (b) para `r = 1` a "relação" `y − 1·y` colapsa/diferencia a zero e a
  face PUBLICA `y = 1·y` — equação vacua — como solução singular verificada, enquanto as retas verdadeiras
  `y = x`, `y = -x` são silenciosamente OMITIDAS (contradiz o comentário "nunca silenciosas", :67 do header).
- **Witness a mao**: `y' = y³/x³` ⇒ `F(v)=v³`, `F(v)-v = v(v-1)(v+1)`. Retas perdidas: `y=0, y=x, y=-x`.
  Resíduos: `(x)' - x³/x³ = 0`; `(-x)' - (-x)³/x³ = -1+1 = 0`; `0` trivial. Logo y=±x SÃO soluções.
- **Witness WolframScript** (`witness_homogeneous_singular2.wls`): resíduos `0,0,0`; além disso a família
  geral WL `y = ±x/Sqrt[1-2x²C₁]` limita para `±x` quando `C₁→0` — confirma que ±x são os membros
  singulares perdidos.
- **Evidência literal** (`probes/homogeneous_singular.out`):
  ```
  F=v^3: family_null=0 resid=1 singular_count=1
    singular publicada: mul(1,y)
  F=(v-2)(v^2+1): singular_count=0     <- raiz 2 => deveria dar y=2x; nada publicado
  ```
- **Self-test** (`verify_102.sh`): normal → exit 0; tamper troca `mul(1,y)`→`mul(1,x)` (forma correta
  que NÃO é o comportamento real) → verificador FALHA. Documentado.
- **Fix sugerido**: `candidate = make_mul({raiz, x_variable})` (+ cobrir a re-prova: a relação `y−r·x`
  precisa de teste de derivação total CORRETO para retas — hoje o teste so aceitaria tautologias).

## OAD-103 — CONFIRMED-severidade-2 — Orçamento do walk de polos corta com FAIL-OPEN (viola o próprio bloco DEC-FUT-01)

- **Onde**: `src/calculus/integrate.cpp:1802` —
  `if (node.is_null() || budget_remaining <= 0) return audit;` devolve audit **vazio**
  (`proven_pole=false` E `inconclusive=false`) quando o orçamento estoura. O bloco normativo
  (:1573-1577, "Fronteira registrada") declara: "um cofator de grau alto cujo orçamento de avalações
  estoura também fica **indeciso** … segue Inconclusive => recusa nomeada". Fail-open, nao fail-closed.
- **Detalhe mecânico adicional**: o orcamento NON-acumula entre irmas planas (`budget_remaining - 1`
  passé por valor a cada filho — :1815, :1830); ele decai apenas por PROFUNDIDADE. Um probe largo
  (70 irmas) nao exercita o corte; aninhamento real sim.
- **Evidência literal** (`probes/bdn.out`, polo `1/(x²-2)`, raiz √2 ∈ [1,2]):
  ```
  deep k= 63 prof= 68: status=divergent     <- polo PROVADO publicado
  deep k= 64 prof= 69: status=unevaluated   <- corte do budget: prova SOMEB
  deep k=100/300:      status=unevaluated
  ```
  A garantia "[DEC-FUT-01] divergência é afirmação sobre o INTEGRANDO… publica; a recusa por falta de
  primitiva continua existindo para os casos SEM polo" (integrate.cpp:1930-1935) e invertida: apos o
  corte, a integral divergente-ProVADA cai em recusa generica SEM nome de polo.
- **Alcance honesto**: HOJE o desdobramento final é ausencia nos dois lados (nenhumClosed observado —
  invariante de ouro mantida; nenhuma primitiva do motor atravessa bases irracionais), portanto S2 e nao
  S3/S4: aInvariantes declarada foi violada e uma publicacao de Divergença-provada foi perdida. Risco
  futuro: qualquer primitiva nova que feche sem gate proprio passa a publicar Closed atraves do polo.
- **Self-test** (`verify_103.sh`): normal → exit 0; tamper faz a linha do corte dizer `divergent`
  (apagando a transicao) → verificador FALHA. Documentado.
- **ASan**: probe roda limpo sob ASan (WSL) ate profundidade 305; profundidade 2000 e recusada pela
  fabrica AST com overflow_error nomeado (fora desta zona).
- **Fix sugerido**: no corte, setar `inconclusive = true` (fail-closed) — uma linha; ou acumular o
  orcamento entre irmas conforme o comentario promete ("orcamento honesto por base polinomial").

## OAD-104 — GAP-info (severidade proposta 2, decisao do dono) — Gate transcendental curto-circuita o opt-in PV: tan(devolve Divergent onde o PV existe e e pedido explicitamente)

- **Onde**: `src/calculus/integrate.cpp:1871` — `transcendental_pole_gate` roda ANTES de qualquer
  leitura de `principal_value` e devolve `Divergent` direto para polo inteiro de malha trig.
- **Matematica**: `tan` tem polo SIMPLEM em π/2; a exclusao simetrica cancela o termo log (a mesma
  demonstracao viva de `principal_value_form`). PV ∫₀^{8/5} tan existe: `Log[-Sec[8/5]] ≈ 3.5336`
  (WL medido, `wls/witness_pv_tan.out`) — a mao: residuos opostos em π/2 com F = −ln|cos x|.
- **Evidência literal** (`probes/pv_transcendental_order.out`): `tan em [0,8/5] PV opt-in: status=divergent`.
- **Por que GAP-info e nao bug**: a precedencia DEC-55 e o escopo racional do DEC-FUT-01 etapa 3 sao
  decisoes ratificadas que conflitam neste cruzamento; a implementacao segue fielmente o seu proprio
  bloco normativo. Mas o chamador que pede PV explicitamente recebe "Divergent" — um status que, para
  polo simples, afirma nao-convergencia do PV quando ela nao existe. Decisao do dono: estender o canal
  PV a polos simples transcendentais (a formula log ja existe) ou documentar a precedencia no header
  publico (hoje o hpp de integrate.hpp:59-63 so fala da familia racional).
- Self-test do verificador: N/A (sem card CONFIRMED); evidencia preservada em arquivo.

## OAD-105 — GAP-info — Contrato do hpp de `locate_ode_events` omite dois canais emitidos pelo corpo

- **Onde**: `include/symmath/numeric/ode_advanced.hpp:104-108` lista exatamente tres InvalidArgument +
  NotSupported; `src/numeric/ode_advanced.cpp:102-115` tambem emite `system_without_unknowns` e
  `non_rational_interval_bounds` (medido: `probes/ode_advanced_hostile.out`, linhas "events: borda
  nao-racional" e "events: sistema vazio"). Os literais sao estaveis e citados no doc-comment do proprio
  cpp — a divergencia eh DOC-vs-CODIGO no bloco normativo do header (a casa trata hpp como contrato).
- Sem valor errado; canal extra nao documentado na face. Fix: uma linha no hpp (dono despacha).

## OAD-106 — GAP-info — `recurrence_verified` falso por vakuidade quando `terms <= ordem`

- **Onde**: `src/solver/ode_families.cpp:504` —
  `recurrence_verified = verified && checked == terms-order && terms > order;`
  Com `terms == order` nao ha derivadas alem da ordem; a verificacao e VACUAMENTE verdadeira, mas a
  face reporta `false` com `failure=none` (medido P7a: `y'+y=0`, data {2}, terms=1 →
  `fail=none rec_ver=0 series=2`). O contrato do header ("true ⇔ toda derivada >= ordem foi
  re-conferida") e ambiguo quanto ao caso vacuo. Direcao conservadora (falso-negativo), logo info.

## OAD-107 — GAP-info — Exata com M=N=0 publica familia `(0 = C#1)`

- **Onde**: `src/solver/ode_families.cpp:168` (`cond_equal(potential, constant)` sem guarda de
  potencial nulo). Medido P7b: `family===(0,C#1)`, `failure=none`. A identidade `0 = constante
  arbitraria` nao characteriza a solucao da equacao trivial `0·dx+0·dy=0` (cuja solucao e ANY superficie).
  Input degenero; recusa nomeada seria mais honesta que uma familia verbalmente vera mas informationalmente vazia.

## Nao-defeitos pinados (comportamento contratual verificado nesta auditoria)

1. **Enums fora de faixa** (`OdeAdvancedFace` cast −1..6): `"unknown-face"`/`"unknown_face"`, sem UB,
   `available=false` — `probes/ode_advanced_hostile.out`.
2. **Ordem das validacoes de bvp_shooting** bate com a lista do hpp (condicoes antes de bordas); motivo
   estavel por chamada.
3. **Bernoulli**: n=0 → `e^{-x}(C#+e^x)` resid_ver=1 (y'+y=1 ✓ a mao); n=1 → familia colapsada (y'=0);
   n=2 geral → `resource-limit` exatamente como MEDIDO/documentado (§BERNOULLI do doc da suite); expoente
   π → not-supported; px nulo → invalid-argument. Formas nao-colapsadas (`exp(mul(-1,0))`) sao gap de
   formatacao pre-existente do nucleo (SHC-207/252 ja registrado no codigo), nao defeito desta zona.
4. **Homogenea**: F≡v delega a linear (y=C·x, resid_ver=1); F contaminada com x/y → invalid-argument;
   colisao `dependent="v"` → invalid-argument defensivo (gate de contaminacao pega o "v" da auxiliaresca);
   F=nula → invalid-argument.
5. **Series**: Taylor de cos reproduzido EXATO a mao (`1 − x²/2 + x⁴/24 − x⁶/720`, rec_ver=1);
   deslocamento x0=1 com dados simbolicos A,B correte (corpo em (x−1) com sinais de recorrencia
   conferidos a mao); terms=32 → resource-limit (31! fora de long long, guarda declarada); lider nulo,
   coef π/simbolico, x0=π, terms=0, data-size-torto → canais conformes.
6. **Laplace**: os cinco canais (order<1, sem condicoes, order negativo, point nulo, bem-formado →
   NotSupported) conforme contrato.
7. **Dyadic/tangencia**: recusa de multiplicidade par JA pinada pela casa (`shc248_multiplicidade_par_recusa`
   em tests/calculus_pole_audit_test.cpp) — fronteira declarada, jamais Closed; bissecao devolve apenas
  TVI provada (som, nunca "ausencia de raiz").
8. **`quadratic_placement`**: re-derivada a mao (completao monica xv=−b/2a, m=q−half²; comparacoes
  s vs limites por quadratura de racionais nao-negativos). Os atalhos `upper_span<0 → false` e
  `lower_span<0 → false` sao SONDOS sob a pre-condicao do chamador (sem flip de sinal nas extremidades
  — analisado caso a caso).
9. **Borda do intervalo**: polo exatamente em lo/hi → InsideOrOnEdge/Divergent (caminhos CAL-001 e PV
  `on_edge`), pin existentes + relido no codigo.
10. **Invariante de ouro**: em TODOS os ataques (Polos enterrados, tangencias, bordas, mixtos) nenhum
    `Closed` foi publicado atraves de polo — verificado tambem como invariante do verificador 103.

---

# Metodologia / reprodutibilidade

- Probes (todos linkados contra `build-auditode/libsymmath.a`, `evidence/audit_ode/probes/*.cpp` + `.out`):
  `pv_odd_power` (OAD-101), `homogeneous_singular` (OAD-102), `budget_failopen` + `budget_deep_nesting`
  (OAD-103; o primeiro refuta a hipotese de budget-largo, o segundo confirma depth-based),
  `pv_transcendental_order` (OAD-104), `ode_advanced_hostile` (faces/enum/ordem),
  `families_degenerate` + `final_corners` (familias completas).
- Witnesses independentes: WolframScript local (`evidence/audit_ode/wls/*.wls` + `.out`) OU aritmetica a mao
  documentada em cada card (PV 3/8 e singular y=±x sao ambos os dois caminhos).
- Verificadores auto-testaveis (`evidence/audit_ode/verify/verify_10{1,2,3}.sh`): cada um roda (a) modo
  normal sobre as evidencias reais (exit 0) e (b) `--tamper` com defeito injetado conhecido, exigindo
  FALHA do verificador — todos passaram em ambos os modos (`verify/selftest.log`). Tamper documentado
  ANTES de cada veredito, conforme metodologia.
- ASan: biblioteca + probes recursivos recompilados sob WSL/Ubuntu (`-fsanitize=address`): 0 erros.
- Baseline: `ctest --timeout 90` 13/13 verde ANTES dos probes; sem regressao possivel (zero mudanca de
  producao — `git status` limpo em src/include/tests durante toda a sessao).

# Resumo executivo

| Classificacao | Qtidade | Cards |
|---|---|---|
| CONFIRMED | 3 | OAD-101 (S3), OAD-102 (S3), OAD-103 (S2) |
| GAP-info | 4 | OAD-104 (S2 proposto, decisao do dono), OAD-105, OAD-106, OAD-107 |
| Non-defect (pinado) | 10 grupos | lista acima |

Highlights (severity >= 2 primeiro): **OAD-101** (PV declara Divergent em integrais PV-convergentes —
witness WL 3/8), **OAD-102** (solucao singular homogenea publicada como tautologia `y=1·y`, retas
verdadeiras omitidas), **OAD-103** (budget fail-open perde Divergent-provado; viola o proprio bloco
normativo), **OAD-104** (tan-PV opt-in ignorado; tenso DEC-55 × DEC-FUT-01 para o dono).
---

# FIX PHASE — dispatch of the three CONFIRMED cards (2026-06, session 2)

Dedicated build `C:/dev/algebra/build-fixoad` (Ninja + g++ 16.2 UCRT, Debug). Baseline before any
edit: `ctest --timeout 90` **13/13 green** (`evidence/audit_ode/ctest_fixoad_baseline.log`, RC=0).
No commit made (per dispatch order). All new comments/docs written in English per `agents.txt`;
pre-existing files keep their own internal consistency. DEC-35 respected: no enum value renumbered
or removed anywhere; `PvVerdict`, `FailureKind`, `IntegrationStatus` untouched (append-only rule).

## OAD-101 — RESOLVED (S3): PV route publishes the exact value for interior ODD-order poles

- **RED verdict confirmed**: probe rebuilt against the pre-fix baseline library
  (`evidence/audit_ode/fix/pv_odd_power_red.out`): cases A (`x^-3` on [-1,2]) and C (`x^-5` on [-1,1])
  returned `divergent` although the Cauchy principal value converges (WL-measured 3/8 and 0).
- **Fix** (`src/calculus/integ_detail.cpp`, `pv_term_contribution`): the blanket
  `interior && power != 1 => Divergent` is replaced by a parity discipline. For `A·(x−r)^(−j)` with
  j odd, 1−j is even, `(−ε)^(1−j) = ε^(1−j)`, so the divergent fragment `G(r−ε) − G(r+ε)` cancels
  exactly under the symmetric exclusion and the PV equals the plain antiderivative difference
  `G(hi) − G(lo)` — already computed by the existing Rational arithmetic for exterior roots.
  EVEN-order interior poles keep the PROVEN divergence (`G(r−ε) − G(r+ε) = 2·ε^(1−j)/(1−j)`);
  edge placement keeps Divergent (no local symmetry at an endpoint). Normative blocks updated in
  `integ_detail.cpp` (verdict-per-term table) and `integ_detail.hpp` (route contract). No new
  literal: refusal channel untouched (typed calculus channel, matrix rule 4).
- **GREEN** (`evidence/audit_ode/fix/pv_odd_power_green.out`): A → `principal-value-only value=3/8`;
  C → `principal-value-only value=0`; B control (`x^-2`, even) stays `divergent`; D house pin
  (`1/(x²−1)` on [-3,3]) unchanged (`principal-value-only`). Existing rational-root twins and
  quadratic-tail refusals do not regress (`decfut01_pv_default_inalterado` green).
- **New pins** (`tests/calculus_pole_audit_test.cpp`):
  `oad101_pv_odd_pole_interior_fecha` (exact 3/8), `oad101_pv_odd_pole_simetrico_zero` (exact 0);
  the even-order control was already pinned by `decfut01_pv_polo_duplo_interno_diverge`.
- **Independent verification** (WolframScript kernel 12.3, `evidence/audit_ode/fix/wls_verify_101.wls`
  → `.out`): `Integrate[1/x^3,{x,-1,2},PrincipalValue->True] = 3/8`;
  `Integrate[1/x^5,{x,-1,1},PrincipalValue->True] = 0`; even control `1/x^2` on [-1,1] remains
  non-evaluable (diverges) — engine output matches the golden targets exactly (diff simplifies to 0).
- **Delta .text**: `integ_detail.cpp.obj` 87696 → 87728 B (**+32 B**, `objdump -h .text`).
- Build+test after card: `evidence/audit_ode/fix/build_card101.log`, `ctest_card101.log` — 13/13 green.

## OAD-102 — RESOLVED (S3): homogeneous singular lines use the correct variable and honest absence

- **RED verdict confirmed** (`evidence/audit_ode/fix/homogeneous_singular_red.out`): F(v)=v³ published
  the tautology class `mul(1,y)` ("y = 1·y") while the true lines y = ±x were silently omitted;
  the root-2 case published nothing.
- **Fix** (`src/solver/ode_families.cpp`): (a) the candidate is now `make_mul({root, x_variable})`
  — dependent times INDEPENDENT variable; (b) publication policy changed from the total-derivative
  relation test (which could only ever accept tautologies for lines) to DIRECT SUBSTITUTION into
  the original ODE: publish `y = r·x` only when `d/dx(candidate) − F(candidate/x)` canonicalizes to
  zero; unverifiable ⇒ OMITTED, never published unverified (precedent: DSolve prefers omission over
  false claims). Contract doc-comment updated in `include/symmath/solver/ode_families.hpp`
  (declaration set unchanged — additive-only rule intact).
- **GREEN** (`evidence/audit_ode/fix/homogeneous_singular_green.out`): F(v)=v³ publishes exactly
  `mul(-1,x)`, `mul(0,x)`, `mul(1,x)` (the three verified lost lines); no entry mentions `y`.
- **Root-2 witness CORRECTED (measured, not assumed)**: for F(v)=(v−2)(v²+1), F(v)−v = v³−2v²−2
  has NO rational root (v=2 gives −2 ≠ 0) and y=2x does NOT solve the ODE — direct substitution
  residue `(2x)' − F(2) = 2 ≠ 0`, WL-checked (`evidence/audit_ode/fix/wls_verify_102b.out`). The audit
  card's expectation "raiz 2 ⇒ deveria dar y=2x" was mathematically wrong; under the new policy the
  honest outcome is omission + typed absence, which is what the face returns
  (`evidence/audit_ode/fix/root2_characterize.out`: roots are `rootof(...)` objects, filtered out by the
  declared rational-root gap; family refuses because the oracle cannot close the primitive).
- **WL verification** (`wls_verify_102.wls`/`.out`): residues of y=x, y=−x, y=0 all simplify to 0.
- **New pins** (`tests/ode_families_contract_test.cpp`, homogeneous suite): three true lines
  published with exact measured forms; structural check that NO singular entry mentions the
  dependent variable (the tautology class can never return); root-2 frontier characterized as
  honest omission with the corrected mathematics documented.
- **Delta .text**: `ode_families.cpp.obj` 18464 → 18704 B (**+240 B**).
- Build+test after card: `build_card102.log`, `ctest_card102.log` — 13/13 green.

## OAD-103 — RESOLVED (S2): pole-walk budget fails CLOSED with a named refusal; siblings accumulate

- **RED verdict confirmed** (`evidence/audit_ode/fix/budget_deep_nesting_red.out`, plus
  `wide_face_scan_pre.out` built against the pre-fix baseline library): budget exhaustion returned
  an EMPTY audit (`proven_pole=false` AND `inconclusive=false`) — fail-open, contradicting the
  repo's own registered frontier ("a cofator cujo orçamento estoura fica indeciso … Inconclusive ⇒
  recusa nomeada"). Additionally the budget decayed by DEPTH only: a flat 60-monomial face kept the
  irrational-root pole PROVEN (`m=60: divergent` pre-fix).
- **Fix** (`src/calculus/integrate.cpp`): (a) exhaustion now sets `inconclusive = true`
  (fail-closed) and flows into the EXISTING named NotSupported refusal channel of SHC-248/DEC-FUT-01
  (trace step names the cause); precedent for a named warning/refusal: `NIntegrate::slwcon` /
  `NIntegrate::ncvb`. (b) The bonus mechanic landed: the budget is now CUMULATIVE across sibling
  nodes (`kPoleWalkBudget = 64` node visits per call, shared `PoleWalkBudget` counter) instead of
  per-depth branches — matching the promised "orcamento honesto por base polinomial". Registered
  frontier block updated with an [OAD-103] annotation.
- **Zero-literal justification (matrix rule 4)**: the calculus family normalizes absence through a
  TYPED channel (`IntegrationStatus`/`FailureKind` + `*_name()`); no runtime reason literal exists
  or was added. Synchronization was done by extending the producer description of the existing
  `{Calculus, NotSupported}` line in `kFailureMatrix` (cites `[SHC-248][DEC-FUT-01][OAD-103]`), and
  a parity-style characterizing pin (`core_failure_matrix_test.cpp`, scenario
  `matriz_calculus_recusa_nomeada_sincronizada`) fails if the norm stops citing the face or if a
  stray literal appears in the typed channel. Same reasoning for OAD-101/102: no new literals
  needed (both fixes keep their existing channels; OAD-101 refusal path untouched, OAD-102 omission
  needs no channel).
- **Transition measured and pinned**: deep-nesting witness keeps the auditor's boundary
  (depth 68 proven-Divergent at k=63, depth ≥69 refused at k≥64 — dive-first descent reaches the
  pole before exhaustion), but the refusal is now the NAMED Inconclusive channel
  (`budget_deep_green.out`). Wide-face accumulation flips between **m=20 (proven Divergent)** and
  **m=21 (named NotSupported refusal)**, where pre-fix stayed Divergent up to m=60.
- **Honest scope note**: today no observable Closed-through-pole leak exists (the CAL-001 scan still
  catches rational-base poles like `x^-2` regardless of the walk budget, and irrational-root bases
  have no engine primitive to launder) — the fix removes the future S4 risk documented in the card
  rather than repairing an observed leak; the discriminator probe records this
  (`s4_discriminator_green.out`: still Divergent via CAL-001, never Closed).
- **New pins**: `tests/calculus_pole_audit_test.cpp` scenarios
  `oad103_wide_face_sibling_accumulation` (m=20/21 flip) and
  `oad103_frontier_profundidade_characterization` (68/69 boundary; jamais Closed/Divergent past the
  cut); `tests/core_failure_matrix_test.cpp` scenario `matriz_calculus_recusa_nomeada_sincronizada`.
- **Delta .text**: `integrate.cpp.obj` 86384 → 86416 B (**+32 B**).
- Build+test after card: `build_card103.log`, `ctest_card103.log` — 13/13 green.

## Final state

- `ctest --timeout 90` on `build-fixoad` after all three cards: **13/13 passed, 0 failed**
  (`evidence/audit_ode/fix/ctest_card103.log`, RC=0). Zero regressions: every pre-existing pin ran green
  in each intermediate build (card101/card102/card103 logs).
- Modified production files: `src/calculus/integ_detail.cpp`, `src/calculus/integ_detail.hpp`,
  `src/calculus/integrate.cpp`, `src/solver/ode_families.cpp`, `include/symmath/solver/ode_families.hpp`,
  `include/symmath/core/failure_matrix.hpp` (producer text sync only). Tests: three suites extended.
- DEC-35 append-only respected throughout; no public declaration altered or removed; no reference
  data touched; no commit made.

---

# FIX PHASE — OAD-104 dispatch (owner ruling option C, session 3)

## OAD-104 — RESOLVED-per-owner-ruling-C: CAPACITY channel separated from the MATHEMATICAL DIVERGENCE channel

- **Ruling applied (option C)**: when `IntegrateOptions::principal_value == true` meets a catalog
  TRANSCENDENTAL lattice pole, the face no longer short-circuits to `Divergent`. The engine states what it
  actually knows: a NAMED capability refusal (`Unevaluated` + `NotSupported`) whose trace cites the cause
  `principal value requested but exact-form coverage requires the rational-Q family
  (pv_transcendental_unsupported)`. A capacity gap is never disguised as a mathematical claim.
- **RED verdict confirmed** (`evidence/oad104/probe_pre_fix.out`, probe built against the pre-fix library of
  HEAD `ee5f9d4`): `tan` on `[0, 8/5]` returned `status=divergent failure=none` BOTH with and without the
  flag, and `tan^2` likewise — the opt-in intent was invisible to the DEC-55 guard. Test-side RED:
  `tests/calculus_pole_audit_test.cpp` scenarios `oad104_pv_transcendental_simple_pole_named_refusal` and
  `oad104_pv_reciprocal_cos_family_capacity_refusal` failed pre-fix (3 failing checks of 54; captured in
  `evidence/oad104/ctest_red_pins_against_pre_fix_lib.out`, produced by linking the NEW test file against a
  library built from pristine HEAD in `evidence/oad104/build-pre`), while their mirror pins passed (they pin
  behaviour that must NOT change).
- **Fix** (`src/calculus/integ_detail.{hpp,cpp}`, `src/calculus/integrate.cpp`): new internal query
  `calc_integ::transcendental_pole_parity` reuses the SAME mesh and the SAME exact enclosure as
  `transcendental_pole_verdict` and refines it by the parity of the PROVEN pole order. Orders are now
  recorded per risk node (`RiskNode::pole_order`) and composed MULTIPLICATIVELY; parity accumulates by XOR
  so no partial sum can overflow. Additive composition (two or more additive branches carrying risk faces)
  and fractional exponents yield `Undecided` — fail-closed, because cancellation may lower the effective
  order. `transcendental_pole_gate` consumes the opt-in intent:
    * odd total order ⇒ PV exists mathematically but has no exact form here ⇒ named refusal;
    * even total order (`tan^2`, `sec^2`, `tan·sec`) ⇒ the `−2`-order term survives symmetric exclusion,
      the PV itself diverges ⇒ `Divergent` stays a TRUE claim and is kept unchanged.
- **Zero-literal justification (matrix rule 4)**: no runtime reason literal exists or was added — the cause
  lives in the typed channel (`IntegrationStatus::Unevaluated` + `FailureKind::NotSupported`) plus the
  diagnostic trace. Synchronization was done by extending the producer description of the existing
  `{Calculus, NotSupported}` line in `kFailureMatrix` (now citing `[SHC-248][DEC-FUT-01][OAD-103][OAD-104]`);
  the parity pin `matriz_calculus_recusa_nomeada_sincronizada` still passes unchanged (it asserts the
  citation, the absence of literals, and the word "budget" in that producer text).
- **Independent verification** (WolframScript local kernel, `evidence/oad104/wls/q1..q7.wls` →
  `witness_oad104_summary.out`; each query run in its own process so warnings attribute correctly):
  | query | WolframScript result | SymMath after fix |
  |---|---|---|
  | `Integrate[Tan[x],{x,0,8/5},PrincipalValue->True]` | `Log[-Sec[8/5]]` (converges) | `Unevaluated` + `NotSupported` (named refusal — no false divergence) |
  | `Integrate[Tan[x],{x,0,8/5}]` | `Integrate::idiv` warning, unevaluated | `Divergent` (proven, unchanged) |
  | `Integrate[Tan[x]^2,{x,0,8/5},PrincipalValue->True]` | `Integrate::idiv` warning, unevaluated | `Divergent` (TRUE divergence preserved under the flag) |
  | `Integrate[Tan[x]^2,{x,0,8/5}]` | `Integrate::idiv` warning, unevaluated | `Divergent` (unchanged) |
  | `Integrate[Sec[x],{x,0,8/5},PrincipalValue->True]` | `Log[1 + 2/(-1 + Tan[4/5])]` (converges) | `Unevaluated` + `NotSupported` (capability gap, not a divergence claim) |
  | `Integrate[Sec[x],{x,0,8/5}]` | `Integrate::idiv` warning, unevaluated | `Divergent` (unchanged) |
  | `Integrate[1/(x^2-1),{x,-3,3},PrincipalValue->True]` (rational control) | `-Log[2]` | `PrincipalValueOnly` = −log 2 exact (existing pins green) |
- **Trace evidence** (diagnostic build `-DSYMMATH_TRACE=ON`, `evidence/oad104/probe_trace.out`):
  `trace[integration/oad104_pv_capacity_refusal]: [OAD-104] principal value requested but exact-form
  coverage requires the rational-Q family (pv_transcendental_unsupported) ...`. In shipped builds the macro
  compiles to zero bytes, as documented in `src/internal/trace.hpp`.
- **Adversarial sweep after the fix** (`evidence/oad104/probe_adversarial.out`, `probe_sin2.cpp` →
  `probe_sin2.exe`): no shape publishes `Closed` through a catalog pole. Recorded outcomes —
  `1/sin(x)` on `[3,7]`: PV ⇒ named refusal, default ⇒ `Divergent`; `pow(sin(x),-2)` on `[3,7]`: PV ⇒
  `Divergent` (order 2 at π, WL measures `Integrate::idiv` for `Csc[x]^2` in the same interval — witnesses
  H/I in `witness_oad104_final.out`); `tan + sec` on `[0,8/5]` (additive composition of two faces): PV ⇒
  named refusal because the effective order is not provable, default ⇒ `Divergent`; `sqrt(tan)`: fractional
  order ⇒ named refusal; `tan` on `[0,1/2]` (no lattice point inside): still `Closed`. Pre-existing limit
  recorded, NOT introduced here: `1/sin(x)^2` parses as `mul(1,pow(pow(sin(x),2),-1))` and the risk walk does
  not see through that nesting (both with and without the flag it returns the same typed absence).
- **What did NOT change**: the default path (no flag) keeps its proven `Divergent` publication for every
  integer-order catalog pole; the rational-Q PV route (`pv_definite_route`, OAD-101 pins) is untouched;
  boundary/even-order rational poles keep their published behaviour. All OAD-101/102/103 pins stay green.
- **New pins** (`tests/calculus_pole_audit_test.cpp`):
  `oad104_pv_transcendental_simple_pole_named_refusal`, `oad104_default_without_pv_stays_proven_divergent`,
  `oad104_pv_even_order_pole_stays_true_divergence`,
  `oad104_pv_reciprocal_cos_family_capacity_refusal`. Rational-PV non-regression is covered by the
  existing `decfut01_pv_*` and `oad101_pv_*` scenarios in the same suite.
- **Delta .text** (MinGW-w64 GCC, identical flags for both sides; pristine HEAD objects compiled with
  `evidence/oad104/text_delta.out` command line): `integ_detail.cpp.obj` .text 113536 → 114048 B (**+512 B**);
  `integrate.cpp.obj` .text 101312 → 101312 B (**+0 B**, quantized by the 64-byte section alignment — the
  added branch fits into existing alignment slack; whole object still grew 172250 → 172534 B through
  relocation/xdata sections). Labelled as MEASURED, not exact-by-design.
- Build+test after card: `evidence/oad104/build_baseline.log` (baseline 13/13 green BEFORE the change),
  `evidence/oad104/ctest_post_fix.log` — **13/13 passed, 0 failed**. Dedicated build tree: `build-oad104`.
- Modified files: `src/calculus/integ_detail.hpp`, `src/calculus/integ_detail.cpp`,
  `src/calculus/integrate.cpp`, `include/symmath/core/failure_matrix.hpp` (producer text sync only),
  `tests/calculus_pole_audit_test.cpp`, this document, `docs/consulta_wolfram_decisoes.md` (new
  DEC-FUT-05 entry). No public declaration altered or removed (the new query is an internal detail-header
  declaration); no reference data touched; DEC-35 respected; no commit made.

### DEC-FUT-05 — full WL parity for principal values over transcendental lattice poles (OPEN, owner-triggered)

Registered here so the remaining gap is honest rather than implied. Option A of the ruling — proving PV
existence symbolically for catalog lattice poles (Laurent-order argument at pi/2+k*pi / k*pi, mirroring the
rational-route proof) and publishing `PrincipalValueOnly` with the exact log/secant form — is NOT
implemented by this card; the engine refuses by name instead. Trigger to schedule: a real consumer asking
for `PrincipalValue` on trig-integrand definite integrals (measured WL targets already recorded above:
`Log[-Sec[8/5]]`, `Log[1 + 2/(-1 + Tan[4/5])]`). Until then the capability gap stays visible through
`Unevaluated` + `NotSupported`, never laundered into a divergence claim.
