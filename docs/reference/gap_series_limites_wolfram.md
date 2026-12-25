> **Status (revisão 2026-12-25, HEAD `32b52bad`):** matriz de 14/dez, HEAD da época. Desde então: binomial racional (`taylor(√(1+x))`), Laurent (`taylor(1/x)`), `series_coefficient` e `series_sum` (DEC-32) foram implementados; `InverseSeries` e centros irracionais (`taylor(log(1+x), x, 1, 4)`) seguem ausentes. As propostas §5 (SER-BIN/SER-LAU/SER-CROSS/SER-SUM) estão executadas em substância; a matriz §2 é snapshot, não estado vigente.

# GAP ANALYSIS — Séries e Limites frente à referência externa Wolfram

> Missão READ-ONLY (agente `gap-analysis`, 2026-12-14). Referância: tutorial Wolfram
> **Series, Limits, and Residues** (`https://reference.wolfram.com/language/tutorial/SeriesLimitsAndResidues.html`,
> HTTP 200, 434 KB, obtido via curl nesta máquina). Produtor: dono do repo usando o SymMath como
> régua de cobertura real — este documento distingue **ausência real**, **ausência honesta
> declarada (contrato)**, **forma-casada**, **capacidade presente-não-exercitada** e **FEITO**.
> Nenhuma capacidade é vendida sem evidência; toda afirmação numérica tem comando reproduzível.
>
> **Método**: (1) extraí da página os TÍTULOS de seção reais (divs `TechNoteSection`) e as frases
> legíveis (`TechNoteText`/anchors) — os RESULTADOS matemáticos da página são imagens PNG
> (`Files/SeriesLimitsAndResidues.en/*.png`, ~170 figuras) e NÃO foram lidos; onde o conteúdo da
> figura foi reconstruído pelo domínio, está marcado `(INFERIDO)`. (2) li o código de produto
> (`src/calculus/series.cpp`, `src/calculus/limit_detail.cpp`, `src/calculus/limit.cpp`,
> `src/internal/fn_catalog.*`, `include/symmath/calculus/{series,limit}.hpp`). (3) rodei probes
> descartáveis contra a lib rebuildada na HEAD (seção 7). (4) cruzei com backlog já registrado
> (`docs/TODO.md` §2 NUM/CPL/CONV, §4 COB, `docs/reference/provas_series_76.md`,
> `provas_cross_dominio_39.md`, `pegadinhas_limites_314.md`, `docs/audit/shortcut_masking_report.md`).

---

## 1. Escopo da referência (LIDO na página vs INFERIDO)

Seções **LIDAS** na página (títulos exatos, na ordem em que aparecem no HTML):

| # | Seção (texto literal da página) | O que a página declara em texto legível (LIDO) |
|---|--------------------------------|-----------------------------------------------|
| R1 | Sums and Products | "Sums and products." · "Products work just like sums:" · "As with integrals, simple sums can lead to complicated results:" |
| R2 | Power Series | "Power series operations." — tabela de capacidades: truncate/compose/invert/convert/equate-coefficients/solve-coefficients/recurrences |
| R3 | Making Power Series Expansions | "Functions for creating power series." · "This generates a power series, with four terms:" · "In some cases, however, you have to be more careful." |
| R4 | The Representation of Power Series | "Here is the internal representation of the series:" (SeriesData interno — LIDO; o formato é imagem) |
| R5 | Operations on Power Series | operações aritméticas sobre séries (detalhe = INFERIDO; figuras não lidas) |
| R6 | Composition and Inversion of Power Series | "Composition and inversion of power series." · "compose power series" · "invert a power series" · "Composing the series with its inverse gives the identity function:" |
| R7 | Converting Power Series to Normal Expressions | "convert a power series to a normal expression" · "truncate a power series to give an ordinary expression" |
| R8 | Solving Equations Involving Power Series | "give the equations obtained by equating corresponding coefficients in the power series" · "solve for coefficients in power series" · "This gives an equation involving the power series:" |
| R9 | Summation of Series | "Evaluating sums." · "The Wolfram System can also give an exact result for this infinite sum:" · "This generates a gamma function…" · "Generalized hypergeometric functions are not uncommon in sums:" |
| R10 | Solving Recurrence Equations | "Solving a recurrence equation." · "Solving systems of recurrence equations." · "Solving partial recurrence equations." · Fibonacci/geométrica/nonlinear mencionados nos textos-legenda |
| R11 | Finding Limits | "Finding limits." · "No finite limit exists in this case:" · "Directional limits." |
| R12 | Residues | "Computing residues." · "The residue here is equal to 1:" · "The residue here is zero:" · **"Residues can be computed at the point at infinity:"** (LIDO literalmente) |

Frases legíveis soltas **LIDAS** na página (relevantes para o escopo):
- "Series objects can involve fractional powers" (potências fracionárias nas séries);
- "Series can involve logarithmic terms" (séries com termos logarítmicos);
- referências a `SeriesCoefficient` / `SeriesData` / limites posicionados ("LimitsPositioning") aparecem
  10× na página (nomes de função citados em texto).

**INFERIDO pelo domínio** (não lido — as fórmulas estão só nas imagens): os exemplos concretos de cada
seção (quais funções são expandidas, quais somas fecham em gamma/hypergeometric, quais resíduos são
calculados), e o detalhe de `SeriesData[{x, x0, n}]`/ordem. A existência das *capabilities* acima é
LIDA; os *exemplos* não. O escopo dado na missão (Order/Big-O, SeriesCoefficient, frações/log em
séries, resíduo no infinito) CONFIRMADO na página exceto "Order/Big-O" e "SeriesCoefficient", que
aparecem por nome em texto/câption mas cujas fórmulas estão nas figuras.

---

## 2. Matriz de capacidade SymMath

Legenda de estado: `FEITO` = existe, testado/pinado ou provado por probe; `ausência-honesta` = recusa
nomeada/documentada que é CONTRATO (não defeito); `forma-casada` = funciona numa família pinada, cai
fora dela; `não-exercitado` = capacidade presente no código mas sem canal/nome/teste dedicado;
`AUSENTE` = não existe caminho. Probe = saída do probe desta análise (seção 7), rotulada numeric-evidence.

### 2.1 Séries

| ID ref | Capacidade da referência | Estado SymMath | Evidência (file:line / teste / probe) |
|--------|--------------------------|----------------|----------------------------------------|
| M1 | **Making expansions** Maclaurin/ponto arbitrário, funções elementares (R3) | **FEITO** (com fronteira documentada: exige avaliação EXATA racional no ponto) | `src/calculus/series.cpp:derivative_terms` (c_k=f⁽ᵏ⁾(t)/k!); tests `calculus_integral_series_test.cpp:428-500`; net corpus `tests/net/net_corpus.hpp:129` SER-T01..T08; probe S01 `sin@0→x−x³/6+x⁵/120+O(x⁷)` ✔; centros irracionais recusados sonoros (pin `…series_test.cpp:498` log(1+x)@1=null) |
| M2 | **Ordem/Big-O**: O[x]^n exclusivo, truncate visível na árvore (R2/R4) | **FEITO** | contrato no header `include/symmath/calculus/series.hpp:13-17`; convenção provada nos dois sentidos (provas_series_76 item 75 ✅✅); probe S01 mostra `O(pow(x,7))` |
| M3 | **Normal / conversão p/ expressão comum** (R7) | **FEITO** | `normal_series` (`series.cpp:normal_series`); teste `…series_test.cpp:437` |
| M4 | **Operações aritméticas** soma/produto/divisão de séries (R5) | **FEITO via rota geral** (derivadas + fold; sem reindexação dedicada) | probe S11 `sen/(1−x)@0,o5 = x+x²+5x³/6+5x⁴/6+O(x⁵)` ≍ golden SER-T08; cancelamentos duplos provas_series_76 §3 itens 18–23 ✅; S12 `(1−cos)/x²` … ver M12 |
| M5 | **ComposeSeries** (R6) | **forma-casada** | `compose_series` (`series.cpp:compose_series`, comentário "álgebra completa de séries segue fora desta fase — gap relatado"); teste :511 + gr-X05; probe S07 compose(sin·o7, x²·o6)=sen(x²)+O(x⁶) ✔ para internas substituíveis; CAI quando a série interna/externa depende de argumento simbólico (item 30 sen(ax)=null) ou exige reexpansão de corpo não-canonicalizável |
| M6 | **InverseSeries** (inverter série, R6 "invert a power series") | **AUSENTE** | grep: nenhum símbolo invert/InverseSeries em `include/symmath/calculus/series.hpp` nem `src/calculus/*`; nenhuma proposta registrada em TODO §2 |
| M7 | **Representation / SeriesCoefficient** acesso a coeficientes (R2/R4) | **não-exercitado** | `coefficient(expr, var, k)` de `include/symmath/algebra/polynomial.hpp:31-34` FUNCIONA sobre árvore de série com nó BigO (probe S10: c₃(sen,o7)=−1/6 ✔; c₂=null pois termo zero é omitido — semanticamente correto); porém NÃO há acessor nomeado de série (`series_coefficient(SeriesData,k)`), nem doc apontando esse uso; testes usam helper local `coeff_of` |
| M8 | **Solving equations involving power series** / equacionar coeficientes (R8) | **AUSENTE** | sem canal em `include/**` (grep solve+series vazio); sem linha em TODO §2 |
| M9 | **Summation of Series** — somas infinitas + convergência (R9) | **AUSENTE** (canal público; recusas preservadas) | provas_series_76 §7: 21 casos `API_ABSENT`, esperados verificados por mpmath.nsum; proposta [SER-SUM] JÁ REDIGIDA em `docs/reference/provas_series_76.md` "Linhas propostas" mas ainda fora do TODO §2; divergentes nunca viram número (itens 50–53) |
| M10 | **Raio de convergência** + guarda ao avaliar fora dele | **AUSENTE** | provas_series_76 item 41 + proposta [UX-RAD]; substituição manual fora do raio não é barrada |
| M11 | **Recurrence solving** (Fibonacci, geométrica, acopladas, parciais — R10) | **AUSENTE** | sem canal; sem menção em TODO §2 (nem proposal row) |
| M12 | **Potências fracionárias / binomial generalizado** ((1+x)^a, √(1+x)) (frações — LIDO) | **AUSENTE** (recusa sonora, mas o motor não DECLARA que falta Puiseux/binômio) | probe S04 `√(1+x)=null`, R2f `(1+x)^a=null`, R2e `√x@4=null`; provas_series_76 itens 7/12/15/28 ❔ + proposta [SER-BIN] redigida no próprio doc da matriz |
| M13 | **Termos logarítmicos em séries** (LIDO) | **AUSENTE** | probe S05 `log x@0=null` (RECUSA correta — item 36 ✅), S06 `x·log(x)@0=null` (não há série de Puiseux-log); ux já anotado: "motor não DIZE que falta Puiseux" (item 37) |
| M14 | **Laurent em polos** (prólogo natural de Residues, R12) | **AUSENTE** | probe S08 `1/x@0=null` (item 31: recusa onde deveria haver Laurent trivial), S09 `1/(1−x)@1=null` (item 35); itens 24/32–34 ausências honestas pinadas; proposta [SER-LAU] redigida em provas_series_76 |
| M15 | **Expansões no infinito / assintóticas** | **ausência-honesta-declarada** | gap nomeado no cabeçalho de `series.cpp` ("ponto no infinito… pertence ao engine de limites — aqui a expressão fica ausente"); pin `…series_test.cpp:493-495` (metadados coerentes + null); probe S03 `exp@+∞=null`; lado de limites também não cobre transcendentais em ∞ (ver L6/L7) |
| M16 | **Aritmética fechada de O** (absorção O+O→O, promoção x·O→O, guard O−O→0) | **forma-casada** (observação medida, não bug demonstrado) | provas_series_76 item 76 ⚠️: `O(x³)−O(x³)→0` colapsa sem justificação; promoções ausentes; proposta [SER-O76] redigida no doc da matriz |

### 2.2 Limites

| ID ref | Capacidade da referência | Estado SymMath | Evidência |
|--------|--------------------------|----------------|-----------|
| L-a | **Limites finitos pontuais**: continuidade, 0/0 por gcd, polo com paridade/laterais, ±∞ grau-vs-grau racional (R11) | **FEITO** | `limit_detail.cpp:finite_limit/infinite_limit`; EX314-a/b/d/f pinados (`deriv_limit_pegadinhas_test.cpp`); probe L01 `sen x/x@0=1`, L08/L09 `1/x@0± = ±∞` ✔; limit.hpp:63-75 registra a convenção DEC-10=C (sqrt@0 bilateral) como KNOWN LIMITATION temporária — probe R2g confirma comportamento pinado (`0` mesmo em FromBelow), flip previsto p/ DEC-04/A |
| L-b | **Técnica geral série+termo-líder** (o coração didático da seção Finding Limits: expandir N e D e tomar o quociente dos líderes) | **FEITO** [GLD-01] | `leading_quotient_limit` (`limit_detail.cpp:819`, commit `f6ba677`, +1088 B compilados medidos ledger §9.11); subsume CPL-08/09; pins `gld01_*` (deriv_limit_pegadinhas_test.cpp:555+) conferidos contra sympy; probes: L02 `(tan x−x)/x³@0=1/3` ✔, L03 `(cos−1+x²/2)/x⁴@0=1/24` ✔, R2a `(x−sen x)/x³@0=1/6` ✔, R2b `(1−cos)/x²@0=1/2` ✔, R2c divergente `sen x/x²@0` → Unknown honesto (nunca palpite ±∞) ✔ |
| L-c | **Parâmetros/coeficientes simbólicos nos limites** (`a·sen(a·x)/x@0=a²`, `((1+x)^a−1)/x@0=a`) | **ausência-honesta-declarada** (ADIADO COM GATILHO — contrato) | LIM-GLD-GAPS (a)(b)(c) em TODO §2 + DEC-25 @`bb7bbb0`; confirmado por probe: L04 e L05 → `unknown`, failure=None (Unknown estruturado, não fabricado) |
| L-d | **Formas 1^∞** (`(1+z/x)^x@∞=e^z`) e **dominância exp×potência** (`e^{−2x}√x@∞=0`) | **ausência-honesta-declarada** (GAP-FORMAL CPL-09, "sessão dedicada") | EX314-c/e pinados como Unknown (`pegadinhas_limites_314.md` linhas 21/23); TODO §2 CPL-09 cita README item 5 + docs_inventario; probe L06 `unknown` ✔; motor ASSINTÓTICO novo = fora do orçamento de lote |
| L-e | **Direções laterais/Complex/Angle** (LimitsPositioning — LIDO) | laterais **FEITO**; Complex/Angle **ausência-honesta-declarada** | pole_route usa paridade de multiplicidade (L-a); `limit.cpp:59-63` direction Complex/Angle → Unknown nomeado via TRACE_STEP; TODO §2 CPL-06 GAP-FORMAL PENDENTE; probe L11 `unknown` ✔ |
| L-f | **Multivariado** (existência simultânea) | **ausência-honesta-declarada** (NotSupported estruturado) | `limit.cpp:limit_multivariate` ("GAP documentado… ausência honesta"); TODO NUM-LIM-SQUEEZE "multivariado pendente"; probe L10 `status=unknown, failure=NotSupported` ✔ (motivo NOMEADO, não mudo) |
| L-g | **Oscilação → Bounded** | **forma-casada** (+ Unknown honesto fora da casaca) | `oscillatory` exige fator não-limitado do tipo Pow expoente negativo (`limit_detail.cpp:386-395`); pins `sen(1/x)`→Bounded e cos(1/x)-D5 (`deriv_limit_pegadinhas_test.cpp:141,276`); MAS probe L07 `sen(x)@+∞` → `unknown`, não `bounded` — matematicamente é cotado (|sen x|≤1); a regra não publica Bounded porque seu gate sintático não cobre argumento limitado-em-x. Não é fabrication (Unknown ≠ falso), é sub-cobertura da claim "tem cotas" |
| L-h | **Limites aninhados / vetor-like** | **FEITO** | `limit_nested` (ordem literal pinada), `limit_vector` (N4=A propagação honesta componente-a-componente); header `limit.hpp:82-124`; pin XD6a cross_domain_test |
| L-i | **Residues** (resíduo em polo finito e **no infinito** — frase LIDA) | **AUSENTE** (inteiramente) | nenhum `residue` de análise complexa no produto: `cover_up_residue` (`src/algebra/rational.cpp:204`) é técnica de PARCIAIS, conceito distinto; NUM-CONTOUR declara ausência (depende ilha Complex CPL-04/DEC-02); Nuance honesta: resíduo EM POLO REAL de função racional/formal NÃO exige ilha complexa — basta o canal Laurent (M14); resíduo-no-infinito e teorema dos resíduos exigem SEMântica de ∞/contorno = dependência CPL real |
| L-j | **Série→limite→integral cross-domínio** | limite-via-série **FEITO** (L-b); integral-term-a-term **AUSENTE** | provas_series_76 §9: itens 63/64/68 (limites via série) agora FECHAM via GLD-01 (probes L02/L03/R2a/R2b; repin cross39-01); item 65 ∫₀ˣe^{−t²}dt por série = primitiva Unevaluated; probe L12/L13: `integrate(sen t,t)=−cos t+C` closed, mas `(−cos t+C)/x²@0` → unknown (símbolo C/t estranhos à variável do limite bloqueiam a rota geral); via-numérica (nintegrate) funciona com warn (item 66 ✅) |

### 2.3 Contagem por estado (26 itens da matriz)

| Estado | Itens | Nº |
|--------|-------|----|
| **FEITO** | M1, M2, M3, M4, L-a, L-b, L-h (+ laterais de L-e) | **8** |
| **ausência-honesta-declarada** (contrato) | M15, L-c, L-d, L-e(parte), L-f | **5** |
| **forma-casada** | M5, M16, L-g | **3** |
| **não-exercitado** | M7 | **1** |
| **AUSENTE** | M6, M8, M9, M10, M11, M12, M13, M14, L-i, M4′(integração-de-série, item L-j) | **9** |

Observação anti-inflation: M4 conta como FEITO, mas só pela rota por derivação — a "álgebra completa
de séries" (reindexação dedicada) continua declarada fora de fase no próprio `series.cpp`.

---

## 3. Lista priorizada do que falta

Ordenada por valor didático/prático para um front-end (cursos de cálculo I/II + análise: séries de
Taylor, Laurent, somas), ponderada pela prioridade-TAMANHO do dono. Custo calibrado pela régua do
repo: GLD-01 completo = +1088 B compilados; lotes CAT = +96 B; cada LOC de tabela de dados tem preço
medido (§9.12 do ledger).

### P1 — [SER-BIN] Binomial generalizado `(1+x)^a` e potências fracionárias (M12)
- **Por quê primeiro**: é a única lacuna que TRAVA três famílias de uma vez — √(1+x), √(1+x²),
  (1+x)^{p/q}, e prepara Laurent (M14). Hoje tudo cai em null (probes S04/R2e/R2f). Valor didático
  altíssimo (série binomial é tópico fixo de curso) e é o gap mais "visível" para quem compara com
  Wolfram (`Series[Sqrt[1+x],{x,0,5}]`).
- **Como (slice barato)**: para a forma `Pow(Add(1, c·x), r)` com r ∈ ℚ, os coeficientes satisfazem a
  recorrência c_{k+1} = c_k·(a−k)/(k+1) — tudo em ℚ exato, SEM expoente simbólico (respeita DEC-05:
  nada de condição não-provada; `a` racional ⇒ coeficiente racional ⇒ eval_at sempre reduz).
  Encaixa como caminho rápido em `build_terms` antes do oráculo de derivação (~80–130 LOC em
  series.cpp + doc do header). Expoente SIMBÓLIO `a` permanece fora (é gatilho do DEC-25, não deste slice).
- **Custo**: ~100 LOC / 1 arquivo; risco BAIXO (aditivo, sem tocar kernel); bytes estimados O(lote
  GLD-01) ≈ +1 KB compilados (a medir antes/depois, lição "medir antes de escrever").
- **Teste mínimo**: pinar itens 7/28 de provas_series_76 (esperado já derivado à mão e confirmado por
  sympy no verify_series76.py: e.g. √(1+x)@o5 = 1+x/2−x²/8+x³/16−5x⁴/128); regressão: ctest integral.

### P2 — [SER-LAU] Canal Laurent mínimo em pólo real (M14 → destrava parte de L-i)
- **Por quê**: Laurent é pré-requisito didático de Residues; hoje `1/x@0` retorna null (item 31,
  classificado na própria matriz como "recusa onde deveria haver Laurent trivial"). Sem Laurent, a
  seção Residues da referência fica 100% sem contraparte.
- **Como**: detectar polo via split canônico (`split_scaled_pole` já existe em limit_detail e opera
  só com eval_at+differentiate — reaproveitar o padrão, não duplicar); expansão de 1/D via série
  geométrica formal em h=x−r (recorrência de convolução, ℚ exato); principal part = termos de grau
  negativo. ~100–150 LOC. **Não** implementar teorema dos resíduos nem resíduo-no-infinito (deps CPL).
- **Custo**: ~150 LOC / 2 arquivos (series + detail); risco MÉDIO-BAIXO (semântica nova de SeriesData
  com expoentes negativos — decide se order passa a ser assinado ou se Laurent vive em struct irmã;
  decisão pequena de API, additive-only possível). Bytes ~ +1–1.5 KB (a medir).
- **Teste mínimo**: itens 31 e 35 de provas_series_76 (1/x@0 = a própria série; 1/(1−x)@1 =
  −1/(x−1)); vizinhos opcionais ❔-aceitáveis (cot/csc/Bernoulli 32–34).

### P3 — [SER-CROSS] Integração termo-a-termo pública de série (L-j/M4′)
- **Por quê**: fecha o triângulo diff↮integrate↮series que um front-end de curso usa o tempo todo
  (∫₀ˣ f por série). O canal é quase de graça: integrar monômio é canon_rat_mul por 1/(k+1) e o
  residual sobe 1 ordem. Item 65 da matriz (∫₀ˣe^{−t²}dt = x−x³/3+x⁵/10−x⁷/42+O(x⁹)).
- **Como**: `integrate_series(SeriesData)` em series.cpp consumindo `differentiate`-free (só
  polinômio conhecido + aritmética Q). ~40–70 LOC. Risco BAIXO.
- **Teste mínimo**: item 65 (esperado à mão na matriz) + consistência d/integrate_series(taylor(f))
  ≍ truncate(d(taylor(f,n+1))) como o par já provado nos itens 70/71.

### P4 — [SER-SUM-slice] Geométrica somável + recusas sonoras (M9, fatiado)
- **Por quê**: `Sum` infinito é a capability mais marcante da referência e a que um aluno testa primeiro
  (Σ axⁿ = 1/(1−ax) com |ax|<1). Mas o escopo Wolfram inteiro (gamma/hypergeometric) é irrealizável
  para um CAS embarcado — fatiar.
- **Como (slice honesto)**: UMA família — série geométrica Σₙ a·rⁿ com forma fechada publicada
  CONDITIONALMENTE (Assumption |r|<1 via ConditionPolicy existente) e recusa nominal para todo o
  resto (nunca número plausível; divergentes 50–53 já têm tratamento definido na matriz). Raio de
  convergência declarado para a família (mexe também em UX-RAD/M10 para esse caso). ~150–250 LOC +
  superfície API nova (`series_sum`?) — precisa decisão de design ANTES (é API pública permanente).
- **Custo**: médio; risco MÉDIO (API nova + semantics de condição); bytes moderados. Dependência:
  decisão de superfície (estilo DEC-05/DES).
- **Teste mínimo**: Σ xⁿ@formal = 1/(1−x) cond |x|<1; Σ 2ⁿ → recusa nomeada (diverge); parciais
  crescentes como fallback nunca publicados como valor.

### P5 — [SER-INVERT] InverseSeries (M6) + acessor nomeado series_coefficient (M7)
- **Por quê**: "inverter série" é explicitamente na tabela de capacidades da referência (R6); o par
  compose+invert ensina estrutura de anel truncado. Acessor nomeado é ganho de usabilidade barato p/
  front-end (hoje `coefficient()` funciona mas ninguém sabe — M7).
- **Como**: inversão por iteração de ponto-fixo em anel truncado usando o próprio `series`+fold
  (sem solver nonlinear novo); ~120–180 LOC. Acessor: wrapper de 3 linhas sobre
  `algebra/polynomial.hpp:coefficient` documentado no header de série (~20 LOC, quase zero bytes).
- **Teste mínimo**: inverse(taylor(sin,x,7))∘taylor(sin,x,7) ≡ x+O(x⁷) (o próprio teste da página:
  "Composing the series with its inverse gives the identity function").

### Fora de top-5 (registrados, não prioritários agora)
- [M8] equacionar coeficientes / [M11] recorrências: valor real para ODE/solvers avançados, custo ALTO
  (motor de igualdade de coeficientes + solver), sem card concreto do dono → manter ausente até gatilho.
- [M16] aritmética fechada de O: cosmético-vs-correção ambíguo; o colapso O−O→0 já é EXATO (correto
  ali), promoções são enchimento — candidato a lote pequeno se algum dia existir consumidor real.
- [L-g] Bounded para sen(x)@∞: extensão de 2 linhas no gate `oscillatory` (argumento limitado ⇒
  cotado), mas tocar semântica pública de status exige golden; baixo valor isolado.

---

## 4. O que NÃO deve ser feito

1. **Regra geral de L'Hôpital sem infra de prova** — conformance da casa: "Unknown nunca vira número
   fabricado". Um L'Hôpital por lookup de formas famosas violaria a classe anti-SOLV-003 (proibido
   tabela de formas famosas em limites — comentado em `limit_detail.cpp:398-405`). A rota geral
   GLD-01 já cobre a maior parte didática de 0/0; o que resta (1^∞) exige motor assintótico dedicado
   (CPL-09), não atalho.
2. **Somar séries divergentes por Abel/Cesàro sem declaração explícita** — item 52 da matriz: "NUNCA
   devolver Abel/Cesàro sem declaração". Qualquer canal de soma (P4) só publica divergente como
   recusa nomeada.
3. **Motor assintótico em ∞ / resíduo-no-infinito antes da ilha Complex** — decisões vigentes (CPL-09
   GAP-FORMAL; NUM-CONTOUR dep CPL-04; DEC-02 mantém i opaco). Implementar por cima hoje significaria
   fabricar semântica de ±∞ que o core ainda não representa com honestidade (cf. BUG-01 histórico).
4. **Expoente simbólico em limites/séries agora** — DEC-25 já arbitrou: ADIADO COM GATILHO, ausência
   honesta definitiva enquanto não-gatilhado. Reabrir sem card concreto contradiz registro vigente.
5. **"Consertar" recusas sonoras que são contrato** — ln x@0, |x|@0, sen(1/x)@0, e^{-1/x²} (itens
   36–40 da matriz): todas as recusas são corretas e valiosas; um front-end deve tratá-las como
   informação (FailureKind/mensagem), não como bug a suprimir.

---

## 5. Propostas de linhas de TODO (PRONTAS PARA COLAR — não editadas por mim)

Para §2 FEAT, sub-seção nova `### SER — Séries` (irmã de NUM/CPL), formato da tabela existente:

```markdown
### SER — Séries (fontes fundidas: provas_series_76 "Linhas propostas" + gap-analysis Wolfram 2026-12-14 docs/reference/gap_series_limites_wolfram.md)

| ID | Item | Origem | Status |
|----|------|--------|--------|
| SER-BIN | Binomial generalizado (1+x)^a p/ a∈ℚ + potências fracionárias em Maclaurin (√(1+x), √(1+x²)): recorrência c_{k+1}=c_k·(a−k)/(k+1) em Q exato, caminho rápido em build_terms; expoente simbólico PERMANECE fora (gatilho DEC-25) | provas_series_76 itens 7/12/15/28; probe S04/R2e/R2f=null | PENDENTE (prioridade P1 — destrava Laurent e composição fracionária) |
| SER-LAU | Canal Laurent mínimo em polo real (1/x@0, 1/(1−x)@1) via split de polo + convolução geométrica em Q; pré-requisito de resíduos em polo real; teorema dos resíduos/resíduo-no-infinito FORA (dep CPL-04/DEC-02) | provas_series_76 itens 24/31–35; probe S08/S09=null | PENDENTE (P2; decisão pequena: SeriesData com expoentes negativos vs struct irmã aditiva) |
| SER-CROSS-I | Integração termo-a-termo pública de série (∫₀ˣe^{−t²}dt = x−x³/3+x⁵/10−x⁷/42+O(x⁹)): monômios em Q, residual +1 ordem; complementa os pares 70/71 já provados | provas_series_76 item 65; probe L13=unknown | PENDENTE (P3 — ~40-70 LOC, menor custo da fila) |
| SER-SUM-SLICE | Fatia geométrica de somas infinitas: Σ a·rⁿ → fechado CONDITIONAL (|r|<1 via ConditionPolicy) + recusa nominal p/ demais famílias (divergentes nunca viram número; Abel/Cesàro proibido sem declaração); inclui raio declarado DA FAMÍLIA (UX-RAD parcial) | provas_series_76 §7 itens 42–62 (API_ABSENT; esperados mpmath ≥25 dígitos) | PENDENTE (P4 — exige decisão de superfície ANTES: API pública nova) |
| SER-INVERT | InverseSeries por ponto-fixo em anel truncado (consumindo series+fold; prova identidade compose∘inverse≡x+O) + acessor nomeado series_coefficient(SeriesData,k) sobre polynomial.hpp coefficient() | tutorial Wolfram R6 "invert a power series" (LIDO); probe S10 (coefficient funcional, canal sem nome) | PENDENTE (P5) |
```

Para §2 NUM/CPL existentes (linhas adicionais, mesmas tabelas):

```markdown
| LIM-OSC-WIDE | Gate `oscillatory` só classifica Bounded c/ fator Pow expoente-negativo (limit_detail.cpp:386): sen(x)@+∞ devolve Unknown em vez de Bounded embora |sen x|≤1 (numeric-evidence probe L07); extensão 2 linhas exige golden de status público | docs/reference/gap_series_limites_wolfram.md L-g | PENDENTE (baixo valor isolado; não bug — Unknown é honesto) |
```

Registro de procedência (§9 do TODO) se o dono aceitar: linha apontando
`docs/reference/gap_series_limites_wolfram.md` como fonte deste bloco SER.

---

## 6. Limitações DESTA análise

1. **As fórmulas da página Wolfram são imagens PNG** (~170 figuras `Files/SeriesLimitsAndResidues.en/`)
   e NÃO foram lidas. Títulos de seção e frases-capção foram lidos no HTML; os exemplos concretos
   (quais somas fecham, quais resíduos são calculados) foram INFERIDOS pelo domínio e marcados como
   tal. A matriz compara CAPABILITIES, não examples byte-a-byte.
2. Probes rodam na **HEAD de trabalho** (lib rebuildada com `-DSYMMATH_ALLOW_EXCEPTIONS=ON`); commits
   paralelos de outros agentes (arbiter escrevendo TODO §3) podem ter movido o solo — os hashes citados
   (`f6ba677`, `bb7bbb0`, `41a2bdc`) são os observados nesta sessão.
3. **Bytes de cada proposta são estimativas calibradas** (régua GLD-01 +1088 B / CAT +96 B), não
   medições — a lição da casa "medir antes de escrever" aplica-se a qualquer implementação futura.
4. Não auditerei a correção independente dos goldens existentes (assumidos válidos por estarem pinados
   com verificação externa documented — verify_series76.py sympy/mpmath ≥25 dígitos).
5. `docs/audit/fragments/**` (cards SHC por ficha) não foram individualmente relidos; usei o relatório
   consolidado `shortcut_masking_report.md`.
6. Resíduos (L-i): afirmei AUSÊNCIA total varrendo `src/**`+`include/**` por `residue`/`laurent`/
   `contorno`; se existir protótipo fora do tree (tools/历史), não cobre esta análise.

---

## 7. Evidência empírica (numeric-evidence) — comandos reproduzíveis

Build descartável (a lib de `build-embed/` estava STALE vs working tree; rebuild obrigatório):

```bash
cd /c/dev/algebra
CC=<mingw gcc.exe> CXX=<mingw g++.exe> cmake -S . -B evidence/gap-series/build \
  -G "MinGW Makefiles" -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
  -DSYMMATH_ALLOW_EXCEPTIONS=ON -DSYMMATH_DEV_OPT=ON
cmake --build evidence/gap-series/build --target symmath -j8
"$CXX" -std=c++17 -Iinclude <probe>.cpp evidence/gap-series/build/libsymmath.a -o <probe>.exe
./<probe>.exe
```

Saída capturada (IDs batem com a matriz; `O(...)` = nó BigO; `<null>` = ausência honesta;
 FailureKind renderizado pelo nome do enum no lugar do índice cru da saída):

```jsonl
{"id":"S01-sin@0-o7","body":"add(x,mul(-1/6,pow(x,3)),mul(1/120,pow(x,5)),O(pow(x,7)))"}
{"id":"S02-exp@1-o5","body":"<null>"}
{"id":"S03-exp@inf-o3","body":"<null>"}
{"id":"S04-sqrt(1+x)-o5","body":"<null>"}
{"id":"S05-log(x)@0-o5","body":"<null>"}
{"id":"S06-x·log(x)@0-o3","body":"<null>"}
{"id":"S07-compose-sin(x^2)","inner":"add(pow(x,2),O(pow(x,6)))","body":"add(add(pow(x,2),mul(-1/6,pow(pow(x,2),3)),mul(1/120,pow(pow(x,2),5))),O(pow(x,6)))"}
{"id":"S08-laurent-1/x@0","body":"<null>"}
{"id":"S09-laurent-1/(1-x)@1","body":"<null>"}
{"id":"S10-coefficient-channel","c2":"<null>","c3":"-1/6"}
{"id":"S11-sin/(1-x)-o5","body":"add(x,pow(x,2),mul(5/6,pow(x,3)),mul(5/6,pow(x,4)),O(pow(x,5)))"}
{"id":"S12-(1-cos)/x^2-o6","body":"<null>"}
{"id":"L01-sin/x@0","status":"exists","value":"1"}
{"id":"L02-(tan x-x)/x^3@0","status":"exists","value":"1/3"}
{"id":"L03-(cos-1+x^2/2)/x^4@0","status":"exists","value":"1/24"}
{"id":"L04-a·sin(a·x)/x@0","status":"unknown","value":"<null>","failure":"None"}
{"id":"L05-((1+x)^a-1)/x@0","status":"unknown","value":"<null>","failure":"None"}
{"id":"L06-(1+z/x)^x@inf","status":"unknown","value":"<null>"}
{"id":"L07-osc-sin(x)@inf","status":"unknown","value":"<null>"}
{"id":"L08-1/x@0+","status":"exists","value":"+infinity"}
{"id":"L09-1/x@0-","status":"exists","value":"-infinity"}
{"id":"L10-multivariate","status":"unknown","failure":"NotSupported"}
{"id":"L11-direction-complex","status":"unknown"}
{"id":"L12-integ-primitive","status":"closed","value":"add(mul(-1,cos(t)),C)"}
{"id":"L13-int(x)/x^2@0","status":"unknown","value":"<null>"}
{"id":"R2a-(x-sen x)/x^3@0","status":"exists","value":"1/6"}
{"id":"R2b-(1-cos x)/x^2@0","status":"exists","value":"1/2"}
{"id":"R2c-sen(x)/x^2@0","status":"unknown"}
{"id":"R2d-arcsin@0-o7","body":"<null>"}
{"id":"R2e-sqrt(x)@4-o5","body":"<null>"}
{"id":"R2f-(1+x)^a-o5","body":"<null>"}
{"id":"R2g-sqrt(x)@0-","status":"exists","value":"0"}
```

Leituras notáveis confirmadas:
- **GLD-01 vivo na HEAD**: L02/L03/R2a/R2b publicam os valores exatos esperados (1/3, 1/24, 1/6, 1/2);
  divergência lateral (R2c) cai em Unknown, nunca ±∞ fabricado.
- **LIM-GLD-GAPS reproduzido**: L04/L05 unknown com failure=None (contrato DEC-25, não defeito).
- **Nenhuma resposta matematicamente errada encontrada** em caminho central: todos os valores
  publicados conferem com a derivação à mão / goldens externos; todas as ausências são estruturadas.
- R2g confirma a convenção DEC-10=C documentada (sqrt@0− publica 0 bilateralmente até DEC-04/A).
- Arquivos do probe foram **apagados** após a captura (binários e build-dir `evidence/gap-series/`),
  conforme contrato da missão; os comandos acima regeneram tudo.