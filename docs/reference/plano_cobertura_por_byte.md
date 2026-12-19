# PLANO DE COBERTURA POR BYTE — conjunto mínimo de funções que maximiza cobertura matemática

> Missão READ-ONLY do agente `plano-cobertura-por-byte` (2026-12-14, HEAD `71b2b9b`). Pedido do dono:
> **"planeje um set de funcoes que adiciona mais cobertura a um custo de codigo menor"**.
> Prioridade declarada substitui pesos padrão: **TAMANHO da biblioteca é primário**; métrica central =
> **casos-cobertos por byte** (não LOC elegante). Toda estimativa de bytes está rotulada
> `estimado-calibrado` (régua: GLD-01 = +1088 B compilados/+1024 B linkados medidos, ledger §9.11;
> lote CAT puro-dados = +96 B compilados, ledger §9.12). Toda afirmação sobre o estado HOJE foi
> confirmada por probes descartáveis na HEAD (§7, rotulados `numeric-evidence`) — não apenas por specs.
> Escrita desta missão: somente este arquivo. Linhas de TODO vão PRONTAS PARA COLAR (§5), não editadas.

---

## 1. Inventário de capacidade faltante MEDIDO (cobertura potencial real, extraída dos corpora)

Contagem feita varrendo os specs machine-readable (`series_76.jsonl` 78 linhas, `definitas_56.jsonl`
58 linhas, `cross_dominio_39.jsonl` 49 linhas) e CRUZANDO com probes próprios na HEAD (seção 7).
Casos classificados `AUSENTE-hoje` só quando o probe confirma ausência/recusa ou a matriz medida já
documenta o mesmo resultado na HEAD atual.

### 1.1 Séries (`docs/reference/series_76.jsonl` + `gap_series_limites_wolfram.md`)

| Família de casos | Casos hoje AUSENTES | Confirmação | Técnica que cobre |
|---|---|---|---|
| Binomial racional / potências fracionárias em série | series76-07 √(1+x), -09 arcsin, -15 √x@centro 4, -28 √(1+x²) (+ variante (1+x)^{1/3} probe P07) = **4** | probes P01–P04/P07 = `<null>`; corte do `testes-cobertura` confirma arcsin como FALTA-CAPACIDADE isolado com ASSIMETRIA medida: arctan(x)@o5 publica, só arcsin cai em null | **SER-BIN + regra d/dx u^r = r·u^{r−1}·u′ p/ r∈ℚ**; nota reconciliada: `((1+x)^{1/3}−1)/x@0=1/3` JÁ FUNCIONA via GLD-01 nos limites ⇒ o gap é do CANAL SÉRIES (montagem/recorrência), não da diferenciação — reforça o slice barato |
| Laurent em polo real | series76-31 (1/x@0), -35 (1/(1−x)@1) = **2 núcleo**; -24/-32/-33/-34 = **4 toleram-absença upgradeáveis** depois | probes P08/P09/P10 = `<null>` | **SER-LAU** (split de polo + convolução geométrica em ℚ; os 4 vizinhos pedem divisão-de-Laurent além do núcleo) |
| Divisão de séries (rota série direta) | series76-21 (1−cos)/x², -22 sen/x = **2** (limites JÁ fecham via GLD-01; isto é a rota série) | probes P11/P12 = `<null>` | divisão-de-série (irmã da Laurent) — valor médio: limites já cobertos |
| Somas infinitas | somas §7: 42–62 = **21 API_ABSENT**; slice geométrico alcança -42 (Σ½ⁿ=2), -55 (Σrⁿ cond.), -61 (R=3) = **3 valores** + recusas-nomeadas p/ -50..53 (hoje API ausente ⇒ recuso mudo vira recuso nomeado). Reforço do `testes-cobertura`: `nsum` com extremo em positive_infinity() JÁ publica Σ(½)^k contendo 2 como Estimado honesto (BoundKind::Estimated) — o slice tem base numérica pronta; falta só superfície simbólica/condicional | grep API: nenhum canal de soma em `include/symmath/calculus/series.hpp` (verificado) | **SER-SUM-slice** (geométrica CONDITIONAL \|r\|<1; exige decisão de superfície ANTES) |
| Integração termo-a-termo pública | series76-65 ∫₀ˣe^{−t²}dt, cross39-02 (upgrade absence→valor 1/3), rota L-j (L13) = **2–3** | probes P14/P15 = unevaluated/not-supported | **SER-CROSS-I** (monômios em ℚ + residual +1 ordem; consome `normal_series`) |
| Centro≠0 transcendental | series76-13 exp@1, -16 sin@π/2 = **2** | probes P05/P06 = `<null>` | TRG-03d: colapso de constantes no ponto (e¹=e, valores notáveis em π) — depende de tabela de valores-notáveis fora-de-zero |
| Argumento simbólico / expoente simbólico | series76-12 (1+x)^a, -30 sen(a·x) = 2 | probe P13 = `<null>` | **FORA**: mesma classe do LIM-GLD-GAPS/DEC-25 (adiado c/ gatilho) — não proponho |

### 1.2 Integrais definidas (`definitas_56.jsonl` + `provas_definitas_56.md`; re-medido na HEAD)

Medida-chave nova desta análise (`numeric-evidence` probes F1–F9): **hoje só integrais definidas com
primitiva POLINOMIAL fecham** — `integrate_definite` devolve `unevaluated/not-supported` até para
[0,1]sin t, [1,2]log t, [0,1]eᵗ, [1,2]1/t, embora as PRIMITIVAS existam (`integrate(sin t,t)=−cos t+C`
fecha, gap-doc L12). A assimetria INT-DEF-A já registrada (item 20 LIATE×partes fecha, 21 u-sub não)
continua na HEAD.

| Família de casos | Casos hoje AUSENTES | Técnica |
|---|---|---|
| Bordas FINITAS racionais, primitiva não-polinomial | def56-14 (ln2), -15 (log e=1), -16, -17 (eˣ), -19 (ln), -29 (parciais-em-definida), -30 (f′/f) = **7** | **DEF-EVAL**: avaliação F(b)−F(a) para primitivas Closed não-polinomiais (wiring; primitives já existem) |
| Bordas infinitas (+∞) | cross39-10 (∫₁^∞x⁻²=1), -16a (∫₀^∞e^{−x}=1) = **2 firmes**; -16b (b·e^{−b}→0) incerto | **DEF-INF**: integra_definite c/ borda ∞ = limite da primitiva (canonical `positive_infinity()` + `limit()` já existem) |
| Expoente fracionário nas bordas | def56-11, -12; cross39-12 (x^{−1/2}, gate CPL-11 converge p<1) = **3 prováveis** | requer regra de integração p/expoente racional (= lado dual do SER-BIN) + gate de convergência por expoente |
| Bordas com π / trig | def56-22..26; cross39-18, -20 = **7** | depende TRG-03/XDO-03 (avaliação exata em múltiplos de π) — **fora deste plano** (superfície ALTO) |
| Abs / Weierstrass / não-elementares | def56-32,33 (NUM-ABS); cross39-21 (ramo); series76-66 (Si) | não proponho agora (custo/superfície; Si permanece PROVEN-NON-ELEMENTARY correto) |
| Controles negativos (50–56) e divergentes de somas | — | **permanecem recusa por contrato** — nunca viram valor |

### 1.3 Limites (`pegadinhas_*`, `cross_dominio_39`)

Probe L01–L03 confirma os gaps formais já declarados: sen(x)@+∞ → `unknown` (seria Bounded),
(1+z/x)^x@∞ → `unknown` (1^∞), e^{−2x}√x@∞ → `unknown` (dominância). Os dois últimos são
**GAP-FORMAL CPL-09 documentado** (motor assintótico dedicado, fora do orçamento — ver §4). O primeiro
é uma extensão de 2 linhas no gate `oscillatory` mas toca semântica pública de status (batch 3, com
revisão). Gaps paramétricos `a·sen(a·x)/x@0` etc. = **DEC-25 adiado-com-gatilho; NÃO proponho**.

### 1.4 Demais famílias pedidas no briefing

- **Derivadas de ordem superior**: ordem inteira alta funciona (probe D01: d³/dx³ sen²x calculado).
  O resíduo é BUG-05(b) = canal de falha p/ ordem simbólica — já **AUTORIZADO como aditivo pela
  DEC-24** (`try_derivative_orders`); não vira casos absence→valor, vira qualidade de recusa. Batch 3.
- **Solve/trig**: sem lacuna de CAPACIDADE novas nas specs lidas (famílias sin(k·x)=c cobertas;
  parâmetro fresco landed em `02cfd5b`). Nada a propor aqui.
- **Complexos/resíduos**: ilha Complex ausente (CPL-04/DEC-02: i opaco). Resíduos no infinito e
  teorema dos resíduos exigem essa semântica — **não proponho** (§4). Resíduo-em-polo-real possível
  só pós-Laurent e não tem caso no corpus — fica como nota.
- **Equivalência**: sem lacuna de técnica nas specs; recusas atuais (cancelamento sem hipótese etc.)
  são CONTRATO (contrato_des12). Nada a propor.

### 1.5 Família numérica (entrada recebida por coordenação do agente `gap-numeros-wolfram`, HEAD `71b2b9b`)

Incorporada aqui para completar o inventário das famílias pedidas no briefing; cada item julgado pela
MESMA régua cobertura-por-byte deste plano (cases-corpus ativados ÷ bytes):

| Input recebido | Estado hoje | Julgamento sob esta métrica |
|---|---|---|
| `Integer::bit_length/limbs/to_decimal` + `Numeric::to_string(decimals)` + promoção Numeric em evaluate_numeric (fold_linear) existem mas só são exercitados indiretamente | NÃO-EXERCITADO | **zero bytes de biblioteca** (capacidade já existe); ganho é teste dedicado "machine-real basics" → não conta como absence→valor; vai como exercício de capacidade no lote 3 (custo ~0 B lib) |
| Conversões de dígitos/bases (estilo IntegerDigits/RealDigits/FromDigits/MantissaExponent) | AUSENTE (só decimal existe em Integer) | **razão ~0 no corpus atual**: nenhum dos JSONLs (series76/def56/cross39) tem caso de base/dígitos que ele viraria. Registrado como PENDENTE candidato futuro (ex.: `Integer{255}.to_base(16)=="ff"`), fora dos lotes 1–3 |
| Arbitrary-precision/Precision-Accuracy/Interval/Chop | AUSENTE caro | Ausência-honesta-declarada (D29/D7) — coerente com a postura da §4; NÃO é fila acionável |
| Parser público de literais (decimais/binários/hex) | AUSENTE (parser só test-only em `tests/net/expr_parser.hpp`, sem floats) | Fora deste plano (superfície ALTO); recomendação aceita: fixar o comportamento do parser test-only COMO CONTRATO antes de qualquer parser público nasceir (irmão do CPL-12) |
| `n_value` — CORRIGIDO pelo agente (numeric-evidence na HEAD): NÃO é stub completo — `n_value(rational(1,3),20)` devolve bound=Rigorous/exact=true; fora de Q (sin(1)) devolve ausência honesta; digits<=0 LANÇA (trap já landeado do BUG-08). O que está defasado é o COMENTÁRIO de `include/symmath/numeric/value.hpp:106-108` ("Stub: devolve Unknown") | Rigorous-só-exato + ausência fora-de-Q | Exercitar `n_value` em teste dedicado vale ~0 B de lib (mesma classe da linha 1); o comentário defasado vira achado documental para a frente de código (não é minha escrita). DEC-07=B segue valendo como política da família |

Conclusão da família numérica: nada dela entra nos lotes 1–3 — sob a métrica deste plano, os itens
não ativam casosdos corpora existentes; o único ganho grátis é o teste dedicado da linha 1 (exercício
de capacidade já paga em bytes). O agente irmão reporta zero respostas matematicamente erradas na
varredura dele (convergente com minha varredura). Ver doc complementar `docs/reference/gap_numeros_wolfram.md`
(citado pelo agente na data; conferir existência no ato de executar — ainda não visto na árvore neste commit).

---

## 2. Ranking por cobertura/byte

Bytes = `estimado-calibrado` pela régua GLD-01 (+1088 B por técnica geral tipo) e CAT (+96 B por
tabela pura de dados); nenhuma destas implementações foi escrita (missões read-only) — todos os
números são ESTIMATIVAS e devem ser re-medidos antes/depois com rebuild limpo (HY-03) ao landear.
Razão = casos-corpus ativados ÷ bytes estimados (ponto médio).

| # | Técnica | Casos corpus ativados (absence→valor) | Bytes estimados (calibrado) | Razão casos/B | Risco | Dependências | Lote |
|---|---|---|---|---|---|---|---|
| 1 | **DEF-EVAL** (bordas finitas, primitivas não-polinomiais: log/exp/racional) | **7** (def56-14,15,16,17,19,29,30) | +900–1400 B | **~0,006** | MÉDIO (toca integrate.cpp; portar NEGATIVOS 50–56 intactos é o risco central) | primitives já existem; log(e)=1 local já existe | 2 |
| 2 | **SER-CROSS-I** (integração termo-a-termo pública de série) | **2–3** (series76-65, cross39-02, rota L13) | +400–700 B | **~0,005** | BAIXO (aditivo; consome normal_series/fold existentes) | API nova pequena (additive-only permitido); nenhuma decisão pendente | 1 |
| 3 | **SER-BIN+POWDIFF** ((1+x)^a p/ a∈ℚ + derivação de u^r racional) | **4** diretos (series76-07,09,15,28) **+3 habilitados** (def56-11,12, cross39-12) | +1000–1500 B | **~0,004 direto; ~0,006 com habilitados** | BAIXO-MÉDIO | extensão do catálogo de diferenciação (padrão fn_catalog existente) | 1 |
| 4 | **DEF-INF** (borda ∞ = limite da primitiva) | **2 firmes** (cross39-10,16a) +1 incerta (16b) | +300–500 incremental sobre DEF-EVAL | **~0,005 incremental** | BAIXO-MÉDIO | limit() já trata ∞ para racionais; produtos com e^{−bx} podem exigir mais | 2 |
| 5 | **TRG-03d** (constantes no centro: e¹=e, valores em π) | **2** (series76-13,16) | +300–800 B (baixa confiança: causa-raiz não diagnosticada) | ~0,003–0,006 (?) | MÉDIO (eval_at/canonicização; MUDA-CASAMENTO possível) | tabela de valores-notáveis fora-de-zero (dados ~CAT-scale) | 3 |
| 6 | **SER-LAU** (Laurent mínimo em polo real) | **2 núcleo** (series76-31,35); +4 upgradeáveis pós-divisão (24,32,33,34) | +1000–1500 B núcleo | **~0,002 núcleo; ~0,004 full** | MÉDIO-BAIXO (SeriesData com expoente negativos = decisão pequena de forma) | aproveita SER-BIN/POWDIFF maduro | 3 |
| 7 | **SER-SUM-slice** (geométrica somável + recusas nomeadas) | **3** (series76-42,55,61) + recuso-nomeado p/ -50..53 | +1000–1500 B | ~0,002–0,003 | MÉDIO | **exige decisão de superfície ANTES** (API pública `series_sum`) | 3 |
| 8 | **Bounded-gate** (sen(x)@∞ → Bounded) | 1 melhoria de STATUS (não absence→valor) | +50–150 B | alto em B mas baixo em casos | MÉDIO (semântica pública de status; golden novo) | revisão de design | 3 |
| 9 | **acessor `series_coefficient`** (M7 não-exercitado) | 0 casos novos (usabilidade p/ front-end) | +50–100 B | n/a (UX) | BAIXO | wrapper ~3 linhas sobre `coefficient()` | 1 (carona) |
| 10 | `try_derivative_orders` (DEC-24 já autorizado) | 0 valores novos; recusa melhor tipada | +100–200 B | n/a (qualidade) | BAIXO | já decidido; micro-lote | 3 |
| — | InverseSeries (SER-INVERT) | **0 casos no corpus** (só tutorial Wolfram) | +1200–1800 B | ~0 | — | — | fora (ver §4) |

Leitura honesta da razão: as técnicas 1–4 entregam **~15–18 casos** por **~2,6–4,1 KB** totais
(`estimado-calibrado`), enquanto InverseSeries/somas-generais/raio-geral custariam mais por case
menor. A coluna "habilitados" do #3 é o maior efeito-colateral do plano: a regra de derivação
de expoente racional é pré-requisito duplo (séries fracionárias E integrais de x^{1/2}, x^{−1/2}).

---

## 3. Plano em lotes (subconjunto que maximiza cobertura total pelo menor soma de bytes)

Critério de lote: máxima razão acumulada com risco crescente e sem pré-requisito violado.
Aceite mensurável em cada lote; medições sempre com rebuild limpo (HY-03) no perfil contratual.

### Lote 1 — séries baratas (~+0,5–2,2 KB estimado; sem decisões pendentes)
Itens: **SER-CROSS-I** + **SER-BIN+POWDIFF** + acessor `series_coefficient`.
Por quê primeiro: maior razão com riscos baixos, ambos puramente aditivos (headers públicos só ganham
adições — política `8e41c35`), e SER-BIN destrava a metade de integrais fracionárias do lote 2.
**Aceite:**
1. probes P01/P02/P03/P04/P07 passam de `<null>` aos valores esperados independentemente verificados
   (sympy ≥25 dígitos; esperado já na spec: 1+x/2−x²/8+x³/16−5x⁴/128 etc.);
2. series76-65 fecha (x−x³/3+x⁵/10−x⁷/42+O(x⁹)) e cross39-02 publica 1/3;
3. controles negativos INTACTOS: itens 36–41 (log x@0, √x@0, |x|, sen(1/x), chata, raio) seguem
   recusando — zero flip de caso;
4. ctest 100%; `python tools/function_length.py --check` rc=0; `bash tools/module_budget.sh --check`
   rc=0 (teto 200 KiB/módulo; módulos tocados folgam hoje);
5. delta de TAMANHO medido antes/depois: Δ linkado-stripped profile contratual **≤ +2,5 KB**
   (gate proposto pelo dono; acima disso, parar e re-avaliar fatiamento).

### Lote 2 — integrais definidas não-triviais (~+1,2–1,9 KB estimado)
Itens: **DEF-EVAL** + **DEF-INF** (+ CPL-11 gate p/ expoente <1 consumindo o POWDIFF do lote 1).
Pré-requisitos atendidos no lote 1 (expoente racional derivável/integrável).
**Aceite:**
1. def56-14,15,16,17,19,29,30 flipam absence→valor EXATO (ln2, e−1, …) conferido externamente;
2. cross39-10 (∫₁^∞x⁻²=1) e -16a (∫₀^∞e^{−x}=1) fecham; def56-11,12, cross39-12 fecham se o gate
   CPL-11 provar convergência p<1;
3. **sonoridade eliminatoria**: TODOS os negativos 50–56 seguem `Divergent`/recusa (incl. polo
   interior, PV, domínio inválido) — nenhum controle pode flipar; zero valor fabricado em
   divergente; casos com borda π (22–26) permanecem honestamente ausentes neste lote;
4. integração numérica como fallback mantém concordância (padrão item 49/integrate≈nintegrate);
5. mesmos portões do lote 1 + Δ medido somado do lote ≤ +4,5 KB acumulado (gate proposto).

### Lote 3 — o resto rankeado, um por vez (cada item autocontido, reversível)
Ordem: SER-LAU núcleo → SER-SUM-slice (**só após decisão de superfície registrada**) → TRG-03d →
Bounded-gate → `try_derivative_orders` (DEC-24) → divisões Laurent-upgrade (24/32/33/34) se houver
consumidor. **Aceite por item:** o item que o ativa da §1 vira valor verificado externamente OU a
decisão correspondente registra o adiamento com gatilho (nada some silenciosamente).
Justificativa da ordem: LAU antes das divisões (pré-requisito didático/estrutural); SUM-slice exige
decisão de superfície primeiro (API pública permanente); TRG-03d tem causa-raiz não diagnosticada
(custo real pode surpreender para cima — medir antes de prometer).

---

## 4. O que NÃO propõe, e por quê

1. **InverseSeries/SER-INVERT** (~140–200 LOC): ZERO casos nos corpora existentes que ele vire de
   absence→valor; valor só contra o tutorial Wolfram. Sob métrica cobertura/byte com corpus real,
   razão = 0. Fica registrado como candidata de usabilidade futura.
2. **Motor assintótico em ∞ (CPL-09: 1^∞, dominância)**: GAP-FORMAL declarado no TODO, exige máquina
   dedicada; publicar formas famosas específicas violaria a classe anti-SOLV-003 (vedada em
   `limit_detail.cpp:398-405`). Não proposes atalhos que mascaram técnica geral.
3. **Parâmetros simbólicos (LIM-GLD-GAPS / series76-12/-30)**: **DEC-25 vigente** = adiado com
   gatilho; contradiria registro. Sinalizo explicitamente: qualquer proposta aqui EXIGIRIA revisão
   da DEC-25.
4. **Resíduos/complexos/resíduo-no-infinito**: dependem da ilha Complex (CPL-04/DEC-02, i opaco);
   construir sobre ∞ hoje fabricaria semântica que o core não representa honestamente (cf. histórico
   BUG-01). Sem card do dono, permanece fora.
5. **Somatórios gamma/hypergeométricos e Abel/Cesàro**: irrealizáveis/indevidos para CAS embarcado
   (honestidade de resultado: divergentes só como recusa nomeada — item 52 da matriz).
6. **Recorrências (M11) e equacionar-coeficientes (M8)**: custo ALTO (solver dedicado), zero card.
7. **Raio de convergência GERAL (itens 57–60)**: exige canal de sequências (n↦aₙ) que não existe;
   só a família geométrica entra via SER-SUM-slice. Guard geral [UX-RAD] permanece proposta separada.
8. **RatZ×CanonRatForm**: **DEC-22 RECUSADA** (gatilho ≥4 KB linkados); nada neste plano a propõe.
9. **Trig em bordas π (def56-22..26, cross39-18/20)**: muda superfície de avaliação exata em π —
   MUDA-CASAMENTO-class ALTO; fica como frente própria quando o dono priorizar.
10. **"Consertar" recusas que são contrato** (ln x@0, |x|@0, sen(1/x)@0, Si(1) não-elementar): são
    informação valiosa para front-end, não gaps.

---

## 5. Linhas de TODO prontas para colar (NÃO editadas por mim)

Para §2 FEAT (o bloco `### SER — Séries` já foi redigido no gap-doc, seção 5 dele; complementos):

```markdown
| DEF-EVAL | integrate_definite com primitivas Closed NÃO-polinomiais em bordas finitas racionais (hoje só polinômio fecha: probe F2/F3/F5/F6=unevaluated na HEAD; primitivas existem — assimetria INT-DEF-A) — fecha def56-14,15,16,17,19,29,30; negativos 50–56 devem PERMANECER divergent/recusa | provas_definitas_56 §2/§3 (medido 89fb390; reconfirmado por probe na HEAD 71b2b9b) | PENDENTE (maior destravamento absoluto: ~7 casos; docs/reference/plano_cobertura_por_byte.md lote 2) |
| DEF-INF | integrate_definite c/ borda ±∞ = limite da primitiva (canonical positive_infinity()+limit()); fecha cross39-10,16a | provas_cross_dominio_39 §2; probe F8/F9=unevaluated | PENDENTE (lote 2, casa com DEF-EVAL) |
| CPL-11 | Gate de polo por EXPONENTE: x^(−p) em [0,1] converge p<1 (cross39-12 deve fechar em 2); consome regra de integração de expoente racional do SER-BIN | provas_cross_dominio_39 linha proposta 2 | PENDENTE (depende SER-BIN; lote 2) |
```

Achados para outras frentes (relatar, não colar aqui):
- Probe C5/N03 (`numeric-evidence`): `numeric::definite_integral([0,1000], e^{−x})` devolve
  `NonIntegrableSingularity`+`InvalidArgument` embora o integrando seja suave e compacto em intervalo
  compacto ([0,10] converge, K2) — suspeito de rótulo de status/causa trogado quando o orçamento de passos
  estoura em janela larga. Candidato a ficha de auditoria (status afirmando causa não-provada),
  encaminhado ao agente `testes-cobertura`.

---

## 6. Coordenação e reconciliação com `testes-cobertura`

Corte FINAL recebido e confirmado do agente irmão (lote commit `7ae53ad`, `tests/modules/calculus_coverage_series_limits_test.cpp`; ctest 29/29, gates rc=0; HEAD `71b2b9b`, esperados via SymPy 1.14/mpmath ≥60 dps):
**25 casos medidos → PASS 17 / AUSENTE-HONRA 3 / FALTA-CAPACIDADE 5 / DEFITO 0**; zero valor errado
publicado em caminho central (convergente com minha varredura: nenhum defeito encontrado). Os 5 GAPs
foram **pinados como `capability_gap()`** no teste — viram gatilho visível quando cada técnica do
ranking (§2) for implementada (SER-BIN √(1+x); SER-LAU 1/x@0 e sen/x@o7; SER-CROSS-I ∫₀ˣe^{−t²}dt;
arcsin@o7 mantido dentro de SER-BIN por decisão desta taxonomia, com a ASSIMETRIA arctan≠arcsin
registrada como fato medido).

Reconciliação caso-a-técnica:

| Técnica | Corte dele | Minha contagem (§1/§2) | Veredito reconciliado |
|---|---|---|---|
| SER-BIN | 1 direto (√(1+x)); nota: limites c/ potência racional JÁ funcionam via GLD-01 | 4 diretos + 3 habilitados | Convergente; suas contagens ampliam as minhas: a minha inclui arcsin/√x@4/√(1+x²)/binomial-1/3 da série; sua observação GLD-01 reduz o RISCO (gap é do canal séries, não de diff) |
| SER-LAU | 2 (1/x@0; sen/x@0 removível) | 2 núcleo (+4 upgradeáveis) | convergente; seu vizinho sen(x)/x@o7 soma à família divisão/removível |
| SER-CROSS-I | 1 (∫₀ˣe^{−t²}dt); recusa-de-definida-dele é limite SUPERIOR simbólico pinado aqui | 2–3 | Convergente; NUANCE registrada: FTC exige AMBOS extremos em ℚ — cross39-02 fecha via SER-CROSS-I sozinho; DEF-EVAL só a complementa quando o limite for racional (lotes independentes, sem pré-requisito cruzado) |
| arcsin isolado ("SER-TIGINV") | 1, "quase de graça (arctan já funciona)" | incluído no SER-BIN (-09) | Mantido DENTRO do SER-BIN (mesma regra de expoente −1/2 na 2ª derivada); se o executor provar que basta uma entrada de catálogo, o lote 1 fica MAIS barato — bom para a razão |
| I01 ∫e^{−x²} primitiva | AUSENTE-HONRA bloqueado por decisão (CPL-04/DEC-02) | idem (§4.4) | Sem mudança: fora do plano |
| L06 paramétrico / L07 Bounded | DEC-25 / LIM-OSC-WIDE, pináveis como ausência-honesta | idem (§1.3/§4.3) | Sem mudança |
| nsum Σ(½)^k Estimado | reforço positivo p/ SER-SUM-slice | — | Incorporado na §1.1 |

Avisos recebidos e aceitos: (i) SeriesData não tem canal FailureKind — qualquer proposta futura de
tipar ausências de série EXIGE aviso prévio ao agente de testes antes de tocar o harness; (ii) sua
suíte viva prevalece sobre minhas contagens de spec em divergência (medição > estimativa).

Addendum (coordenação `gap-numeros-wolfram`): entrada da família numérica incorporada na §1.5 —
nenhum item altera o ranking (§2), porque nenhum ativa casos dos corpora medidos; registrado lá
para completude do inventário das famílias do briefing.

## 7. Evidência empírica (numeric-evidence) — comandos reproduzíveis

Probe único descartável compilado na HEAD `71b2b9b` (lib host `-DSYMMATH_ALLOW_EXCEPTIONS=ON`):

```bash
cd /c/dev/algebra
GPP=C:/Users/astro/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin/g++.exe
cmake -S . -B evidence/plano-cov/build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER="$GPP" -DSYMMATH_ALLOW_EXCEPTIONS=ON
cmake --build evidence/plano-cov/build --target symmath -j8
"$GPP" -std=c++17 -O1 -Iinclude evidence/plano-cov/probe.cpp evidence/plano-cov/build/libsymmath.a -o evidence/plano-cov/probe.exe
./evidence/plano-cov/probe.exe   # + probe2/probe3/probe4 (controles e integrais definidas)
```

Saídas capturadas (IDs citados na §1; `<null>`=ausência honesta; binários APAGADOS após captura):

```jsonl
{"id":"P01-sqrt(1+x)-o5","body":"<null>"}
{"id":"P02-arcsin-o7","body":"<null>"}
{"id":"P03-sqrt(1+x^2)-o6","body":"<null>"}
{"id":"P04-sqrt(x)-center4-o5","body":"<null>"}
{"id":"P05-exp-center1-o5","body":"<null>"}
{"id":"P06-sin-center-pi-o5","body":"<null>"}
{"id":"P07-(1+x)^(1/3)-o5","body":"<null>"}
{"id":"P08-laurent-1/x@0-o5","body":"<null>"}
{"id":"P09-laurent-1/(1-x)@1-o5","body":"<null>"}
{"id":"P10-cos/sin-o5","body":"<null>"}
{"id":"P11-(1-cos)/x^2-o6","body":"<null>"}
{"id":"P12-sin/x-o6","body":"<null>"}
{"id":"P13-sin(a*x)-o7","body":"<null>"}
{"id":"P14-integrate(exp(-t^2))","status":"unevaluated","failure":"not-supported"}
{"id":"P15-int-def-[0,x]-exp(-t^2)","status":"unevaluated","failure":"not-supported"}
{"id":"F1-[0,1]-t^2","status":"closed","val":"1/3"}
{"id":"F2-[1,2]-log(t)","status":"unevaluated","failure":"not-supported"}
{"id":"F3-[0,1]-sin(t)","status":"unevaluated","failure":"not-supported"}
{"id":"F5-[0,1]-exp(t)","status":"unevaluated","failure":"not-supported"}
{"id":"F6-[1,2]-1/t","status":"unevaluated","failure":"not-supported"}
{"id":"F8-[1,+inf]-t^-2","status":"unevaluated","failure":"not-supported"}
{"id":"F9-[0,+inf]-exp(-t)","status":"unevaluated","failure":"not-supported"}
{"id":"N04-[0,1]-sin(x)/x-numerico","converged":1,"midpoint":"236520767734801/250000000000000"}
{"id":"K1-[1,10]-x^-2-numerico","converged":1,"midpoint":"449999999999999/500000000000000"}
{"id":"C5-[0,1000]-exp(-x)-numerico","converged":0,"status":"non-integrable-singularity","fail":"invalid-argument"}
{"id":"L01-sin(x)@+inf","status":"unknown","failure":"none"}
{"id":"L02-(1+z/x)^x@inf","status":"unknown","failure":"none"}
{"id":"L03-exp(-2x)sqrt(x)@inf","status":"unknown","failure":"none"}
{"id":"D01-d3dx3-sin^2","value":"(calculado — ordem inteira alta funciona)"}
```

Leituras centrais: (i) toda a família fracionária/Laurent/soma está em ausência estruturada hoje —
nenhuma resposta errada encontrada (zero defeitos nesta varredura); (ii) integrais definidas simbólicas
fecham SOMENTE para polinômios; (iii) limites CPL-09 reproduzem o contrato de ausência honesta;
(iv) anomalia de rótulo numérico em janela larga registrada como achado (§5).

---

## 8. Limitações DESTA análise

1. **Bytes são estimativas calibradas, não medições** — nada foi implementado (missão read-only); a
   régua GLD-01/CAT dá ordem de grandeza, não valor exato. O gate de aceite de cada lote exige
   medição real antes/depois com rebuild limpo (HY-03).
2. Contagens de casos vêm dos specs JSONL + matrizes medidas; a execução real cabe ao agente
   `testes-cobertura` (suíte viva pode divergir — reconciliação prevista na §6).
3. DEF-EVAL assume que as primitivas não-polinomiais cobertas pelos itens listados JÁ fecham via
   `integrate` (verificado p/ sin/exp/1/t/log por L12+F-probes; parciais/u-sub genérico pode exigir
   mais que wiring — item 29/30 são os de maior incerteza dentro do lote 2).
4. TRG-03d (custo 300–800 B) tem causa-raiz NÃO diagnosticada — a estimativa é fraca; medir antes
   de comprometer lote.
5. Não auditei goldens existentes quanto à conveniência de flip de pins: o flip de ausência→valor exige
   repin INTENCIONAL dos testes correspondentes (não é enfraquecimento — endurece asserts — mas quem
   possui os pins é o agente de testes; coordenação registrada).
6. Probes na HEAD de trabalho; commits paralelos podem ter movido o solo (reproduzir via §7).