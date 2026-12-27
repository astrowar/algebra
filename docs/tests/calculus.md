# Domínio calculus — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: raio de convergência já pousou (22/dez); `capability_gap` é doc-only; demais specs pendentes sem flag viva.

Este guia cobre a família **calculus** da suíte de testes do SymMath (filtros do ctest): sete
arquivos sob `tests/`, todos registrados pela linha `SYM_MATH_REGISTER(nome, "calculus", fn)` no fim
de cada arquivo (regra R2 de `tests/CONVENTIONS.md`) e compilados juntos no binário
`symmath_math_calculus`, exposto ao ctest como o alvo **`math_calculus`** (`add_test(NAME math_calculus
COMMAND symmath_math_calculus calculus)`, com `FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO"`).

Quatro ideas-força atravessam a família:

1. **Derivação formal** — `differentiate()` aplica regras formais (cadeia, produto, quociente, potências
   geral/racionais, trig/inversas/exp/log, ordens superiores e parciais mistas) e devolve **ausência
   honesta** (`is_null()`) onde não há regra provada — jamais palpite (regra da casa; M3 das convenções).
2. **Limites exatos com status tipado** — `limit()` publica `LimitStatus::Exists` apenas com valor em
   ℚ/ℝ verificável; distingue explicitamente *DoesNotExist* ("não existe", com `failure == None`),
   *Bounded* ("tem cotas", oscilante) e *Unknown* ("não sei"); direção lateral e infinito são casos de
   primeira classe, e cada recusa nomeia sua razão matemática.
3. **Integração validada por derivação** — o critério central (docs/TODO.md §COB-06): cada primitiva é
   confirmada **derivando** o resultado com `differentiate()` público e comparando com o integrando
   (`expand()+fold_exact+equivalent+canon_rat_functions_equal+confirms_antiderivative` — o oráculo
   oficial `derivation_oracle`). Racional/exato compara por igualdade estrutural, sem epsilon. As formas
   vêm da tabela de **G&R (Gradshteyn & Ryzhik**, `docs/reference/integral_tables/*.md`): cada caso
   dourado cita seu número G&R no próprio assert.
4. **Séries com residual tipado** — `taylor()/series()/series_sum()` carregam o resíduo `O(x)^n` como
   nó AST (`FnKind::BigO`, detectável por `has_residual_term`), nunca como string; coeficientes são
   racionais exatos lidos pela API pública sobre `normal_series()`.

Metodologia (CONVENTIONS.md): esperado sempre calculado por OUTRO meio (M1 — à mão, SymPy, mpmath
dps≥60, stdlib do host); tolerâncias só pelas constantes canônicas do harness (`tol_decimal`=1e-10,
`tol_numeric`=1e-7, M2); entrada inválida via `EXPECT_REJECT` (A2); ausência afirmada com canal de
status completo (M3/A5). Diversos blocos pinam **cobertura discriminante**: controles que PROVAM que o
judicador falha sob expectativa errada (coeficiente perturbado/removido, publicação parcial), para que
teste verde não seja decorativo.

## As suítes da família

| Suíte (`SYM_MATH_REGISTER`) | Arquivo | Alvo ctest | Escopo |
|---|---|---|---|
| `calculus_coverage_series_limits` | `tests/calculus_coverage_series_limits_test.cpp` (1652 lin.) | `math_calculus` | Cobertura de séries profundas, ângulos notáveis, somas geométricas (DEC-32/36), coleções de potências (SER-HANG), limites GLD-01, integrais não-elementares |
| `calculus_derivative_limit` | `tests/calculus_derivative_limit_test.cpp` (816 lin.) | `math_calculus` | Derivação formal + funções abstratas + limites diretos/laterais/no infinito; canais-vetor N4=A; BUG-05b/05c |
| `calculus_integral_series` | `tests/calculus_integral_series_test.cpp` (3241 lin.) | `math_calculus` | Integração imediata e por técnicas (L1–L9, unidades 2–7), goldens G&R, definidas/FTC/polo/PV, séries maclaurin, guards de soundness (SHC/CLUSTER/DEC-55) |
| `deriv_limit_pegadinhas` | `tests/deriv_limit_pegadinhas_test.cpp` (992 lin.) | `math_calculus` | Pegadinhas executivas D1–D20 (derivadas) e L1–L20 (limites), Example 3.1.4, adversariais CPL-08/09/10, GLD-01, DEC-34-R1, DEC-36-B |
| `internal_fn_catalog` | `tests/internal_fn_catalog_test.cpp` (122 lin.) | `math_calculus` | Catálogo canônico `src/internal/fn_catalog`: set-equivalence, invariantes da tabela, consumidor universal |
| `series_limits_c35` | `tests/series_limits_c35_test.cpp` (173 lin.) | `math_calculus` | Pins de regressão dos DELTAS do ciclo-35 (séries/convergência; `docs/regressoes_cases_c35.md`) |
| `sr14_pow_reciprocal_flip` | `tests/sr14_pow_reciprocal_flip_test.cpp` (151 lin.) | `math_calculus` | Flip autorizado do roteamento `Pow(base,−k)` em `split_reciprocal` (SR-14/INT-11) |

Todos rodam juntos em `ctest -R math_calculus`; o runner comum é `tests/runner_math_tests.cpp` com
filtro argv `calculus` (R3: alvos estáveis).

---

## tests/calculus_coverage_series_limits_test.cpp

Lote "cobertura hoje": casos curtos ainda não cobertos nas famílias séries/limites e vizinhas, medido
contra a matriz `docs/reference/gap_series_limites_wolfram.md` (26 itens). O cabeçalho classifica cada
caso como **PASS** (motor publica o valor correto), **AUSENTE-HONRA** (recusa estruturada com motivo
nomeado: DEC-25 paramétrico, LIM-OSC-WIDE, primitiva e^{−x²} presa à ilha Complex CPL-04/DEC-02) ou
**FALTA-CAPACIDADE** (marcador `capability_gap(...)` — afirma a ausência HOJE e registra o esperado
futuro + técnica; quando a técnica chegar, o check inverte de propósito, virando gatilho visível).

### cov_serie_taylor_profunda
Por quê: expansão profunda de funções já suportadas (termos além dos goldens anteriores). Esperados:
SymPy 1.14 `series(...)`. Casos: sin@0 o9 dá c₇=−1/5040 e c₅=1/120 (goldens paravam em o7) e ordem
declarada 9; tan@0 o6 = x + x³/3 + 2x⁵/15 com termos pares AUSENTES (paridade ímpar); exp(sin x)@0 o5
= 1 + x + x²/2 − x⁴/8 com c₃=0 omitido (ausência ≠ zeros inventados).

### cov_serie_geometrica_e_arctan
Geométrica formal 1/(1−x)@0 o6: seis coeficientes iguais a 1 (à mão); arctan@0 o5 = x − x³/3 (SymPy)
com pares ausentes — trig inversa cuja rota de derivação já funciona.

### cov_serie_gaps_documentados
Flip pré-negado do gap [SER-BIN] (dobra de potências racionais exatas): √(1+x)@0 o5 = 1 + x/2 − x²/8 +
x³/16 − 5x⁴/128 e √(1+x²)@0 o6 = 1 + x²/2 − x⁴/8 (SymPy; gap virou gatilho). Controle sonoro: √x@0
permanece nulo — Puiseux fora de inteiros, recusa honrada.

### cov_serie_arcsin_resolvido / cov_serie_tiginv_controles
[SER-TIGINV resolvido]: arcsin@0 o7 = x + x³/6 + 3x⁵/40 (assimetria arctan×arcsin morta junto:
(1−x²)^(−1/2) vale 1 exato sob a dobra estendida). Controles: parciais em x=2 (>raio) DIVERGEM (a série
publica coeficientes sem alegar convergência); centros fora de [−1,1], centro singular ±1 e argumento
simbólico seguem AUSENTES. Refinamento até 1e-10 permanece bloqueado por defeito pré-existente medido
(taylor(arcsin) trava para n≥8 — registrado no comentário com valores mpmath dps=60 prontos).

### cov_notable_angulos_pio / cov_notable_inversas_padrao / cov_notable_sextons
[SER-NOTABLE] dobra do lado calculus da tabela de ângulos notáveis; estruturas exatas compares por
igualdade estrutural (sem epsilon). sen/cos/tan em múltiplos de π/2 (sen(π/2)=1 … sen(3π/2)=−1);
arc- functions em pontos notáveis (arcsin 1→π/2, −1/2→−π/6, √2/2→π/4; arctan √3→π/3, √3/3→π/6).
[SHC-132] lattice sextos-rACIONAIS forward + coerência inversa↔forward na MESMA dona: sen(π/6)=½ adiante
e arcsin(½)=π/6 atrás fecham o mesmo par por roundtrip de tabela (sem parser, DEC-50).

### cov_notable_controles_negativos
Ausências ratificadas: tan no polo π/2, cos(1) (sem forma elementar), sextos-RADICAIS (cos(π/6)=√3/2 —
fronteira DEC-65(Q2)/DEC-63 intacta, jamais aproximado) e ângulos fora do lattice (π/5). Também o único
`capability_gap`: raio de convergência de arcsen/arctan sem acessor público em `SeriesData` — ausência
nomeada em vez de raio chutado.

### cov_serie_laurent_resolvido
Canal Laurent (SER-LAU): 1/x@0 deixa de ser null (série própria + residual); sen(x)/x@0 o7 tem
singularidade removível publicada (1 − x²/6 + … − x⁶/5040, SymPy).

### cov_limite_gld01_formas_novas
GLD-01 (commit f6ba677): formas 0/0 novas pela técnica geral série+termo-líder, todas rationais exatas
(SymPy limit): (log(1+x)−x+x²/2)/x³ → 1/3; (eˣ−1−x)/x² → 1/2; (cos x−1+x²/2−x⁴/24)/x⁶ → −1/720 (o sinal
NEGATIVO foi capturado pelo oráculo externo — M1); (sec x−1−x²/2)/x⁴ → 5/24; ((1+x)^{1/3}−1)/x → 1/3
(expoente racional cobre limites mesmo sem série fracionária).

### cov_limite_ausencia_dec25_osc_wide
Ausências HONRAS pinadas como contrato: a·sen(a·x)/x@0 permanece `Unknown` estruturado com
`failure=None` (DEC-25, adiado-com-gatilho); sen(x)@+∞ permanece Unknown (gate oscillatory só classifica
fator Pow expoente-negativo — LIM-OSC-WIDE, sub-cobertura declarada, não fabulação).

### cov_derivadas_ordem_alta_mistas
Ordens altas/mistas contra SymPy diff: d⁵/dx⁵ sen = cos (ciclo mod 4); d⁴/dx⁴ e^{2x} = 16e^{2x};
d²/dx²(x·sen x) = 2cos x − x·sen x; ∂²/∂x∂y(x·y²) = 2y exato estrutural.

### cov_integral_erf_ausencia_honesta / cov_integral_ser_cross_i_gap
∫e^{−x²}dx recusa ESTRUTURADA (`Unevaluated` + `NotSupported`) — erf preso à ilha Complex
(CPL-04/DEC-02). Integral definida com limite superior simbólico derruba a FTC (`try_rational` falha);
`capability_gap("SER-CROSS-I", …)` fixa o esperado futuro x − x³/3 + x⁵/10 − x⁷/42 + O(x⁹).

### sercrossi_integracao_termo_a_termo / sercrossi_familias_e_recusas / sercrossi_ausencias_e_limites
[SER-CROSS-I] integração termo-a-termo pública de séries fecha o caso acima SEM tocar `integrate_definite`:
∫₀ˣe^{−t²}dt publica série com residual O(x⁹) (integrar eleva todo expoente em 1) e coeficientes
c_k=(−1)^k/(k!(2k+1)); F(1/2)=4133/8960 EXATO via `n_value` Rigorous erro-zero (trajectória em Q;
mpmath quad dps=60 confere o residuo alternante ≤ próximo termo). Famílias/recusas: ∫1/(1−x) = x+x²/2+x³/3+x⁴/4+O(x⁵);
polo simples T⁻¹ ⇒ ∫=log FORA da família de monômios (ausência, enquanto 1/x@0 segue publicado);
coeficiente não-racional (centro 1) também fora de Q; ausências se propagam; ordem negativa manual é
`EXPECT_REJECT`; ordem 64 (teto local) estoura `reject_overflow` ao somar +1.

### sercoeff_acessor_nomeado
[SER-COEFF, M7 da matriz Wolfram]: acessor nomeado `series_coefficient` — c₃(sin,o7)=−1/6 normalizando
antes de ler (residual BigO não contamina `coefficient()` direto); zeros omitidos e k≥ordem devolvem
ausência; série inexistente → nulo sem crash; índice negativo → recusa nomeada.

### cov_numericos_nintegrate_nsum
Contra oráculo externo com contenção de intervalo por multiplicação cruzada de INTEIROS (sem epsilon):
∫₀¹e^{−x²}dx converge dentro do valor mpmath dps=60 truncado em 17 casas (intervalo ±error toca
[74682413281242702, …703]·10⁻¹⁷); Σ_{k=0..5}(1/2)^k = 63/32 EXATO (Rigorous erro-zero — esgotamento
finito É prova); Σ_{k=0..∞}(1/2)^k Converged com cota Estimated contendo 2 (razão medida q<1; ausência
de superfície simbólica nunca vira número fabricado).

### Bloco SER-HANG — coleção genuína de potências (12 grupos)
Defeito medido em HEAD antes da correção: `derivative_terms` diferenciava a MESMA árvore `order` vezes
com crescimento multiplicativo (arcsin o8 19 s, o15+ inviável; exp(−x²) o10 82 s). Correção é um
mecanismo geral em `src/calculus/series.cpp` (achatar soma em monômios, fundir fatores de mesma base,
canonicalizar bases por expand) — nenhum nome de função. Judicador `coeff_vector_is` é EXATO: cada par
(k, esperado) precisa existir por igualdade estrutural de Rational e NENHUM coeficiente racional extra
pode sobreviver na janela. Grupos:

- **serhang_arcsin_arccos_ordens_altas** — arcsin o8 (4 termos SymPy em ms, antes 19 s) e o16 (até
  c₁₅=143/10240); resíduo declarado não excede a computada.
- **serhang_arccos_mesmo_mecanismo** — arccos cai pela MESMA forma de catálogo (InvSqrtSigned trocado):
  racionais de SymPy com sinal invertido + constante π/2 preservada como forma.
- **serhang_irmaos_nao_arcsin** — prova de generalização: e^{−x²} o10, sen(x²) o11 e ninho pow-pow
  (1+x)^{1/4} o9 (até −129789/8388608·x⁸) — famílias estranhas a arcsin colapsam rápido.
- **serhang_rota_laurent** — 1/√(1−x²) o7 = 1+x²/2+3x⁴/8+5x⁶/16 pela rota LAURENT (mesmo mecanismo nos
  dois laços de derivação).
- **serhang_argumentos_vizinhos** — arcsin(x/2), arcsin(−x), wrapper +0 e renomeamento x→y preservam o
  vetor de coeficientes (a coleção não depende da forma escrita).
- **serhang_controles_discriminantes** — judicador REJEITA c₇ perturbado (+1/1000), c₇ OMITIDO e
  coeficiente EXTRA publicado (cobertura não-decorativa).
- **serhang_ausencias_intactas** — Puiseux √x, argumento simbólico, ordem 0/65 seguem recusadas após a
  correção (nenhuma ausência enfraquecida).
- **serhang_ramo_ninho_base_negativa** — guarda de ramo (QA S1): coletar pow(pow(b,q),p) exige b>0 no
  ponto; ((x−2)²)^{1/2}@0 deve publicar 2−x (SymPy), NÃO 2+x que era o defecto; variante expoente 3/2
  com sinais ímpares corretos (8−12x+6x²−x³); controle discrimina o vetor errado 2+x.
- **serhang_ramo_controles_positivos_colapsam** — a guarda não desligou a técnica: bases positivas
  continuam colapsando rápido/exato ((x+3)²)^{1/2}=3+x, arcsin o15, e^{−x²} o10, (1+x)^{1/4}.
- **serhang_limites_residual_pinados** — fronteira DECLARADA: tan(x²) barato até o6 (ordens altas caras,
  não-capability); produtos de bases DISTINTAS permanecem superexponciais (mecanismo funde fatores da
  MESMA base); cos(x³) o9 = 1−x⁶/2 na janela coberta.
- **serhang_fronteira_base_nula_e_ramo** — base que anula no ponto (|x|, polo) permanece AUSENTE;
  páginas de ramo que SIM publicam saem com sinal certo contra SymPy (4−x²; 4−x); judicador rejeita as
  variantes de sinal trocado.
- **serhang_fronteira_base_irracional** — base irracional em 0 (√2): forma publicada mas
  `n_value/trusted_value` devolve nullopt (pinado o par forma-publicada + avaliação-ausente); controle
  racional positivo avalia 15/4 exato; custo trig composto fica declarado, jamás assert de tempo.

### Bloco SER-SUM — fatia de somas infinitas (26 grupos, DEC-32/DEC-36)
Oráculo independente: mpmath dps=60–80 + prova telescópica exata em Q (somas parciais vs fechada).
Resumo por lote, com os grupos nomeados:

**Fatia geométrica (DEC-32)** — `sersum_fatia_geometrica_convergida` (Σ(½)^k=2, Σ2·(⅓)^k=3,
Σ5·(−⅖)^k=25/7, Σ(−⅓)^k=¾ EXATOS; |r|<1 literal PROVADO por aritmética ⇒ conditions VAZIAS-provadas);
`sersum_wrappers_e_renomeada` (wrappers ×1/+0 e k→n; base inferior L: Σ_{k≥1}=1, Σ_{k≥−2}=8);
`sersum_divergentes_recusa_nomeada` (bordas r=±1 e |r|>1 ⇒ `RefusedDivergent` com value nulo — Abel/Cesàro
½ PROIBIDO); `sersum_fora_da_familia_recusa` (Σ1/n², Σ1/n, sen(k) ⇒ `RefusedOutOfFamily`; índices/limites
inválidos → `EXPECT_REJECT` incluindo teto ±64); `sersum_hypotheses_simbolicas` (Σx^k sem hypothesis ⇒
ausência nomeada `ConvergedConditional+NotSupported`; meia band não publica; band completa publica
(1−x)^−1 com as 2 condições viajando — DEC-32(ii)); `sersum_coeff_symbolico_sem_hypothesis` (fail-closed:
átomo livre em r OU a exige hipótese); `sersum_coeficiente_nulo_e_rao_zero` (a=0 converge a 0 mesmo com
|r|=7>1; 0⁰ ⇒ recusa).

**Split-linearidade (DEC-36 A1)** — `sersum_dec36_split_par_trinario` (Σ(½)^k+Σ(⅓)^k=7/2, trio=35/6,
conditions vazias; discrimina publicação parcial); `sersum_dec36_split_sinal_e_base_inferior` (11/4 e 3/2);
`sersum_dec36_split_divergente_domina` (parte divergente ⇒ recusa do TODO; cancelamento entre partes nunca
calculado); `sersum_dec36_split_simbolico_fail_closed` (parte simbólica/harmônica/constante/0⁰ contaminam
o todo com recusas nomeadas); `sersum_dec36_split_misto_conditions_mescladas` (x^k+½^k sob band ⇒ dump
`add(2,pow(add(1,mul(-1,x)),-1))`; substituição x=¼ fecha 10/3 contra oráculo; ordem inversa idêntica).

**Reindexação r^{c·k} (DEC-36 A2)** — 7 grupos: `…_c_positiva` (Σ(½)^{2k}=4/3 com ratio efetivo s=r²;
base negativa segura sob expoente INTEIRO; discrimina fórmula sem s=r²); `…_c_negativa` (c=−1 INVERTE:
Σ2^{−k}=2 ressuscita, Σ(½)^{−k} com s=2 ⇒ RefusedDivergent — o gate DEC-32 incide sobre a razão EFETIVA);
`…_borda_e_degenerada` (|s|=1 recusa; c=0 degrada p/ constante; 0^{±k} InvalidArgument);
`…_c_nao_estrutural_absencia` (c=½/símbolo fail-closed — gap declarado: matematicamente =2 mas sem
integralidade declarável não publica); `…_simbolico_band_na_razao_efetiva` (band sobre x NÃO basta para
x^{2k} — inferência vedada "só o declarado viaja"; band sobre x² publica (1−x²)^−1);
`…_split_convergente` e `…_split_recusas` (split herda reindexação de graça; expoente afim k+1 permanece
fora-da-família); `…_teto_escala` (c=1e6/−1e6/LLONG_MIN/2049 recusados por `reject_overflow` — RED travava
>30 s, GREEN 0.3 ms; borda c=2048 publica q/(q−1), q=2^2048, EXATO com exponenciação binária independente).

**Fatia k·r^k (DEC-36 A3)** — 6 grupos: `…_kpoly_convergida` (Σk·(½)^k=2, 2k·(⅓)^k=3/2, k·(−½)^k=−2/9,
5k·(−⅖)^k=−50/49; fórmula q^n(q+n(1−q))/(1−q)² à mão + residuo exato em Q); `…_base_inferior_e_composicao`
(Σ_{k≥−1}=0 por cancelamento exato; composição A2+A3 dá 4/9 e −32/9); `…_divergentes_bordas` (k·(±1)^k e
k·2^k ⇒ recusa divergente; Σ_{k≥1}k·0^k=0 convergido — termos identicamente nulos); `…_simbolicas_band`
(k·x^k: sem/meia band ausência; band completa publica x(1−x)^−2, x=¼⇒4/9); `…_fora_da_familia_registrados`
(k²·(½)^k = 6 MEDIDO pelo oráculo mas NÃO publicado — peso polinomial geral é candidato nomeado;
harmonica alternada −ln2 gap registrado; regra de ramo SER-HANG intacta com fator linear);
`…_split_interacao` (A1 herdando A3: 7/2; parte divergente domina).

---

## tests/calculus_derivative_limit_test.cpp

Fonte dourada: antiga `expression_derivative_tests.cpp` (basic/advanced/general power rule), spec
§COB-06 níveis 05/06. Validação dupla: `check_form` = expand-canônico + `equivalent()` do core; e
diferença central em double h=1e-5 contra fórmula feita à mão (tolerância da spec `tol_numeric`=1e-7).
Os blocos abaixo são registros `scenario(...)` do runner; cada caso segue o padrão esperado-por-outro-meio.

### Derivação básica, física e regras operatórias
Blocos `derivada_basica_old`, `derivada_missao_fisica`, `produto_quociente_cadeia_old`,
`potencia_racional_e_geral`, `trig_inversas_exp_log`, `constantes_operadores_lineares`:

- Básicos exatos estruturais: d/dx x=1, d/dx y=0, d/dx x²=2x; polinômios via `check_form` (3x²→6x…).
- Missão física: h(t)=15+20t−5t² ⇒ h'(t)=20−10t; ordem 0 é identidade legítima; h''=−10 exato;
  ordem negativa LANÇA (`EXPECT_REJECT`).
- Cadeia tripla sin(sin(sin x)) structural; d/dx(1/x) numérico em 2.3; potência fracionária x^{1/2} ⇒
  (1/2)x^{−1/2} com valor 1/4 em x=4 (missão gold); general power rule x^x → x^x(log x+1) e (x+1)^x
  validados numericamente em 1.7 e 0.8.
- Inversas/exp/log: arcsen/arccos/arctan, log(sin x), tan, sinh/tanh, log(exp(x²+1)) — todos por
  diferença central contra fórmulas à mão.
- Constantes π/e/i derivam 0; parciais mistas Schwarz pinado (ordem não altera em suave); ∂²/∂x∂y(xy)=1;
  ordem fracionária sem prova = ausência honesta.

### Ausência honesta e família |qx| [SHC-DIF-01/DER-G8]
`gamma/erf/floor` fora das regras ⇒ nulo; fn abstrata agora DERIVA estruturalmente (Fase 1, ver adiante).
Família d|qx|/dx = sign(q·x)·q sob nonzero(x) para q∈ℚ\{0} (|2x|, |−3x|, |x/2|) com esperados pelo ramo
linear independentemente calculado; guardas de AUSÊNCIA: |x·y| (nonzero(x) não prova xy≠0, DER-E3),
|2x+1| (zero em −1/2 fora do alcance), |2x| sem hipótese, |a·x| símbolo. |x| sob nonzero ⇒ sign(x);
sob positive ⇒ 1. Regras de usuário: `RewriteTable` REESCREVE antes de derivar (h→x² ⇒ 2x); tabela vazia
= identidade + deriva estrutural. Operador `derivative_of`: reconhecível, ordens somam, `operator_form`
aplicável; soma comum não é operador.

### Limites diretos, 0/0, laterais, infinito e honestidade
`limites_diretos`: continuidade direta (x²+1→10, 1/2, sen/cos/exp em 0) sem fabricar condição.
`limites_zero_sobre_zero`: (x²−4)/(x−2)→4 via gcd; política `Always` registra x≠2.
`limites_laterais`: 1/x 0± dá ±∞; bilateral ⇒ `DoesNotExist` com `failure==None` ("não existe" não é
falha de implementação); 1/x² par fecha em +∞.
`limites_no_infinito`: grau igual → 2/5 nos dois infinitos; grau num > den → ±∞ conforme paridade;
grau den > num → 0.
`limites_honestos`: sen(1/x) = `Bounded` ("tem cotas", não é valor nem falha); [CPL-08] sen x/x → 1 por
esmagamento estrutural por fator principal; arcsen fora do domínio real → Unknown, nunca palpite.
`dec10_convencao_temporaria` + `dec10_adversarial_unilaterais_polo`: [CONVENÇÃO TEMPORÁRIA DEC-10=C]
√x@0 bilateral publica Exists 0 (defensível no ramo principal ℂ; sobre ℝ não existe) — comenta-se o que
muda com DEC-04/A; FromAbove sobrevive; adversariais provam que polos seguem por `pole_route` independente
(rota alheia ao domínio de ramos) e que 1/√x em 0+ é Unknown honesto hoje (incompletude formalizada,
jamais regressão a valor fabricado).
`aninhados_multivariados`: `limit_nested` aplica o ponto; passo oscilante propaga status; simultâneo
multivariado permanece NotSupported (gap documentado). `direcoes_status_portado`: nomes diagnósticos.

### GR-F6: políticas unificadas, traps e gaps de representação
Sobrecargas concordam em D[f(x),(1)]; ordem 3 ausente (propagação de nó Derivative é gap); nativas
derivam de verdade; ordem negativa trap em `differentiate` e `derivative_of`; GAP F6 fixado: `Derivative`
guarda só ORDENS (variáveis não viajam) e ordem simbólica 'n' é descartada em silêncio (estado atual
pinado); limit recusa entrada aproximada com `InvalidArgument` (contrato do header agora validado).

### Funções abstratas — Fase 1 [ABSTRACT, QV2-7..10]
Goldens 1–4, 14–16 da spec `docs/reference/proposta_funcoes_abstratas.md`; assento esperado CONSTRUÍDO À
MÃO com `derivative_term/custom_function` (nunca por string):

- `abstract_cadeia_essenciais`: T1 d/dx f(x)=D[f(x),(1)]; T2 d/dx f(2x)=f'(2x)·2 (o 2 não some); T3
  f(f(x)) ⇒ f'(f(x))·f'(x) com `check_dump` determinístico.
- `abstract_formas_distintas`: T4 f(x)² vs f(x²) NÃO equivalentes; canon injetivo (f+f→2f; f(x)f(y) não
  colapsa; f(x)≠f(2x)).
- `abstract_leibniz_e_ponte_gapg1`: Leibniz x·f(x); d/dx f(0)=0 e d/dx f(y)=0.
- `abstract_ponte_substitute_gapg1`: GAP-G1(ii) — substitute produz f'(2); derivar∘substituir comuta
  (Golden 15); rename f→h transporta identidade (Golden 14).
- `abstract_ausencias_honestas`: aridade≠1 (D1), ordem 2 (gap), d/dx f(−x)=−f'(-x) exato via cadeia
  (S2F P4; paridade é gap formal), limit/n_evaluate de f seguem ausentes (T10/T11), ∫f' não fecha
  (T16 parcial, GAP-G2).

### Canais-vetor [N4=A / XDO-01/XDO-02]
Três cenários de canal componente-a-componente (extraídos verbatim em helper para o teto de linhas):
`derive_vector` cobre polinômio/trig/√x num canal com dupla verificação numérica; `limit_vector` devolve
(4, 3, 4, 1/2) exatos com oráculo independente de amostras reais convergindo; contratos de falha — Bounded
no índice 1 bloqueia com motivo nomeado mantendo o resolvido reportável; DoesNotExist também bloqueia mas
o status por componente distingue; direção 0+ atravessa o canal.

### BUG-05b/05c — canais estruturados de ordens e parciais mistas
`bug05b_canal_ordens_estruturado`: overload aditivo `try_derivative_orders` reporta {1,0}+None, sucesso
com ordens vazias para não-derivada, e InvalidArgument onde a API antiga media descarte silencioso;
`bug05b_ordens_fora_do_dominio`: ordem fracionária 1/2 e 2^70 fora de long long ⇒ InvalidArgument (leitura
silenciosamente errada proibida). Parciais mistas [BUG-05c/COR-06]: goldens SymPy (∂²(x²y³)/∂x∂y=6xy²,
∂²(sin x·y)/∂y∂x=cos x, ∂²(eˣ ln y)/∂x∂y=eˣ/y) + âncora RACIONAL exata 6·(4/5)(13/5)²=4056/125 (mpmath
dps=60, sem epsilon); canal dedicado `mixed_partial_of`/`try_mixed_partial` faz round-trip x↦2,y↦1, nós
∂³/∂x²∂y e ∂³/∂u²∂v distinguíveis (COR-06 fechado), legado só-de-ordens recusa nomeado, dump do operador
legado byte-idêntico; fábrica/leitor adversariais espelham as irmãs (negativa=trap; fracionária/simbólica/
nula=ausência; identidades por construção).

---

## tests/calculus_integral_series_test.cpp

O maior arquivo da família (3241 linhas). Fontes dos casos: TSV `formulas_gerais_2_02.tsv` (ids
R01-*/R02-*/R03-*/R07-006/R09-003/R12-002/R14-003/004), `SQRT_INTEGRALS_VALIDATION.md` (SQ01) e
maclaurins dourados à mão. Critério central (§COB-06): oráculo `derivation_oracle` (derivar e comparar;
pernas extras = mesma verdade única `confirms_antiderivative` da lib) + `golden_case(gr_id, …)` com forma
canônica; ausências via `golden_absence` (`Unevaluated` + failure nomeado).

### Políticas e integração imediata
`politicas_integration`: nomes estáveis de enums; `NamedConstant` incrusta C; `IndexedConstants` usa
identificador GERADO determinístico C#1 com gerador avançado (pureza); `None` omite. `integracao_imediata`:
∫x²=x³/3 Closed; tsv R09-003 ∫686x=343x²; SQ01 ∫√x=(2/3)x^{3/2}; ∫0=0; ∫7dx=7x. `ausencia_honesta`:
∫e^{x²} recusa (não-elementar tabela-supported); [L7] ∫x·sen x = sen x − x·cos x (stub convertido em
dourado por partes); Γ(x) ausente. `integrais_elementares` / `substituicao_linear` /
`integrais_logaritimicas` / `integrais_arcotg`: R01-001/002, ∫sin=−cos, ∫sinh=cosh; ∫cos(2x+1), ∫e^{−x},
G&R 2.01-11 ∫tan=−log(cos) (deixou de ser ausência quando o motor de identidades provou tan≡sin/cos);
∫dx/x=log(x) (convenção ramo x>0), R03-003 f'/f, R12-002 adaptado (soma de logs); R07-006 atan(x+1) e
[INT-07] numeradores constantes escalando a linha atan (5/(1+x²)⇒5atan x; adv: numerador polinomial cai
em log-ratio; Mx+N decompõe em log+atan; √(B/A) irracional permanece AUSÊNCIA).

### Goldens da tabela G&R — resumo por famílias
Mais de uma dezena de cenários `gr_*` portam a tabela Jeffrey (`docs/reference/integral_tables/*.md`,
265 páginas); cada caso cita o número G&R e passa por forma canônica + oráculo. Famílias e exemplos:

- **Trig lineares** (2.01-5/6, 2.531-1/-2, 2.01-11 lin): ∫sin(3x+2)=−cos(3x+2)/3; ∫7sin(4x)=−7cos(4x)/4;
  ∫tan(2x)=−log(cos 2x)/2.
- **Potências de base afim** (2.111–2.116, 2.02-10): z₁=a+bx ⇒ z₁^{m+1}/(b(m+1)), para m inteiro,
  negativo e semifracionário (m=4, −3, −2, 3/2, −5, −1/2).
- **Log lineares/quadráticos** (2.111 m=−1, 2.141, 2.02-8, 2.145-2): ∫dx/(7−2x)=−½log(7−2x); f'/f em
  denominadores quadráticos com escalas 1, 1/2, 1/10 — incluindo o caso escala-½ que era ausência até o
  cancelamento racional [L1] destravar o oráculo.
- **Arcotangente** (2.124-1/2.141/2.02-17): ∫dx/(1+m²x²)=atan(mx)/(am) para m=3, 2, 3/2, base afim;
  constante geral A=9/4; ausências: grau≠2 e √(B/A)=√2 irracional.
- **Exponencial e hiperbólicas** (2.311, 2.414/2.415, 2.01-24): ∫e^{ax+b}; ∫sinh/cosh/tanh com
  substituição linear (∫tanh 3x = log(cosh 3x)/3).
- **Combinações** (2.02-2): somas cujos termos cada um fecha continuam fechando.

### Níveis de técnicas (L1–L9) e unidades 2–7
- **L1 cancelamento racional**: `canon_rat_functions_equal` prova (5x−1)/D ≡ (10x−2)/(2D) por produto
  cruzado; adversarial mantém numerais distintos distintos; contratos D01/D04 do `equivalent()` público
  PRESERVADOS; oráculo consome a camada.
- **L2 linearidade**: a LEI ∫(f+g)=∫f+∫g exercitada estruturalmente (par, trio — a "fragilidade de 3
  termos" não reproduz mais; comparação por mapas ordenados é insensível à ordem), trio puro tabelado e
  trio de recíprocos.
- **L4 substituição genérica** f(g(x))·g′(x): 2x·cos(x²)⇒sen(x²); x·e^{x²}⇒e^{x²}/2; potência composta
  fracionária; sen x/cos²x; mix L2×L4; extensão par-derivada (sen·cos, sinh·cosh, afim 3x) e distributividade
  x²(1+x²)²; ausências que a técnica NÃO deve fabricar (x·cos(x³) — jacobiana não-proporcional; cos(x²)
  isolada; e^{x²} sem fator).
- **L7 partes LIATE** (Log>InvoTrig>Algebraic>Trig>Exp): 2.322-1/-2 (x·eˣ, x²·e^{2x}); ∫ln x, ∫x·ln x;
  ∫x·cos(2x); ∫arctan x = x·arctan x − ½log(1+x²); 2.811/2.814 arcsen/arccos (gap "pow aninhado" fechado
  por colapso de torres).
- **L8 frações parciais** (2.102/2.103): teorema das raízes racionais + deflação + cover-up; raiz dupla;
  parcela quadrática completa (x+1)/(x²+1); quadrática com termo linear (1/(x²+4x+5)⇒atan(x+2)); ausência
  honesta x²−2 (raizes ±√2); [F4/BUG] polos racionais publicados como hipóteses nonzero(x∓1).
- **L9 divisão imprópria** (2.101): x³/(x+1), divisão exata, resto constante, e versão PARAMÉTRICA
  (x+y)/(x+1) ⇒ x+(y−1)log(x+1).
- **INT-02 múltiplos fatores quadráticos** (2.102/2.103): cisão de paridade + cover-up em u=x²; goldens
  1/(x⁴+5x²+4), x/(…), (x³+1)/(…) + guarda legada 1/((x+1)(x²+4)); dupla verificação por Simpson
  composto (tol 1e-7); ausências de fronteira documentadas (x⁴+1 exige √2; 2.143-5 lider negativo;
  (x²+1)² é território INT-03).
- **[DEC-63/GAP-AO fatia-ii]** (grupos `gaofam01..03`): quartic FATORÁVEL sobre Q fecha — 1/(x⁴+4) com
  forma à mão + Simpson; vizinhos líder não-mônico (4x⁴+1) e wrapper ×1; refusas tipadas intactas:
  Eisenstein p=2 irreduzível, coeficiente fracionário com primitiva-exigente-√(15)/2, grau 5.
- **Unidade 2 torres/expoentes**: (√Q)ⁿ colapsa (2.222-1), lei a^m·a^n (√x/x⇒2√x), redução afim
  (SR-27/SR-31), 2.721-2 log(x)/x.
- **Unidade 3 provador de radicais** (`integ_radical.hpp`, include justificado — unidade privada do mesmo
  módulo): `radical_forms_equal` prova em Q(x)[S]/(S²−Q); asserts diretos + adversariais (bases distintas,
  pow(pow(x,2),1/2)≟x sem hipótese, orçamento esgotado) + ponta-a-ponta do oráculo (∫dx/√(x²±1),
  ∫dx/√(1−x²)=arcsen) + extensão graus>n e expoentes negativos.
- **Unidade 5 recorrências** (2.414/2.511/2.513): sen²/cos²/sinh²/cosh² e cubos, na forma canônica da
  recorrência piragráfica.
- **Unidade 6 √-quadráticas** (2.01-17/18/19, 2.242-1, 2.252-1): completção de quadrado em Q exata;
  ausências (√a irracional, numerador grau≥2, forma sem domínio real).
- **Unidade 7**: definição hiperbólica (2.447-3/2.448-3), produto-soma (2.533-1 sen2x·cosx), produto de
  quadrados (2.513-21), recíproca distribuída (2.721-3 1/(x·log x)⇒log(log x); guarda: pares parciais de
  UM denominador não são distribuídos antes de L8), log² (2.711), fechamento de órbita (2.663/2.666:
  ∫eˣ·sen x, ∫x·eˣ·cos x — Gauss EXATO em Racionais, sem tabela de famosas).
- **INT-06/DEC-06=B** (`dec06_int06_reciprocos`): ∫tanh²x = x−tanh x (G&R 2.424-3) por regra piragórica
  genérica + fila ∫sech²=tanh, PROVADO derivando; ausências: tanh^n n≥3, ∫sec, cosh(2x)^{−2} (fila sem
  fator de cadeia afim).
- **INT-03 multiplicidade cuadrática** (`int03_multiplicidad_cuadratica`): SR-14/G&R 2.173-1
  ∫1/(x²+4x+5)² fecha com p=2 (forma canônica pinada + derivada numérica em 3 pontos); clássico 1/(x²+1)²;
  ausência de roteamento: Pow(q,−2) PELADO não chega ao planner (split_reciprocal só aceita −1 — dono
  documentado; este pin é justamente o que o flip SR-14 endereça, ver seção própria).
- **INT-01 retail U7** (`int01_retail_u7`): SR-86/G&R 2.837-1 (LIATE+Radicate) e SR-61 tan² (piragórica
  circular, forma canônica tan(x)−x, argumento composto tan(2x)²); contrato DEC-06 intacto: `equivalent()`
  público NÃO prova tan²≡sec²−1.
- **INT-09/L10 ausências u=√x** (`int09_l10_ausencias_u_raiz`): rationalização com jacobiano em expressão
  é infra INT-05/N2 diferida — SR-29/2.211 pins de contrato ATUAL MEDIDO; controle positivo: x^{−3/2} puro
  fecha sem substituição.
- **[ABSTRACT-S2B] integrais simétricos**: ∫₋₂²f(x)dx=0 EXATO sob hipótese `odd(f)` (integrabilidade
  delegada à condition publicada); FIX-S1: argumento deslocado ∫₋₁¹f(x+5)dx AUSENTE (contrexample MEDIDO
  sobre o MESMO intervalo [−1,1]: f=id daria 10≠0 — sobre [−2,2] seria 20; os dois intervalos não se
  confundem); vizinho homogêneo f(3x) prova a dobra de substituição; 8 ausências honestas nomeadas (even→2∫₀ᵃ
  gap formal, composição, f(x²) etc.).

### Definidas: FTC, gates de polo e valor principal
- `integrais_definidas`/`definidas_honestas`: FTC com fronteiras racionais exatas (∫₀¹x²=1/3, ∫₁³3x²=26,
  delegação de faixa única); [XDO-07] ∫₋₁¹dx/x publica `PrincipalValueOnly` = 0 por simetria (histórico:
  stub ausência → CAL-001 Divergent → política C QV2 item 6 PV); [DEF-EVAL] repins: ∫₀¹sen = 1−cos(1),
  ∫₁²dx/x = log(2); [XDO-03] iterada multi-faixa Fubini separável fecha (e−1)²=status Closed (flip do
  pin antigo de ausência).
- `gr_definidas_ftc`: 5 exatos racionais + repins DEF-EVAL/SER-BIN (∫₀¹√x=2/3).
- `cal001_gate_polo_interior` (group): REGRESSÃO CAL-001 (@47e1016 S1) — FTC pública não pode publicar
  Closed atravessando singularidade: ∫₋₁¹x⁻² Divergent (era Closed −2), x⁻⁴, x⁻³, polo duplo NA BORDA,
  polo na borda 0; guards: polo exterior e polo removível (x²/x) seguem Closed.
- `xdo07_rota_valor_principal` (group): fatia recíproca-linear — ∫₋₂³dx/x PV=log(3/2); escala 3/x;
  ordem par NUNCA vira PV; pin flipado do CAL-001 (polo 1/2 interno ⇒ PV=0); adversariais: polo+borda e
  dois polos internos permanecem Divergent (fatia: um factor; gap declarado).

### DEC-11=A / CAL-003 — domínio restrito (group `dec11_dominio_restrito`)
Polos viram hipóteses por decomposição DEFINICIONAL (família, não lista de casos — anti-SOLV-003):
∫tan publica nonzero(cos x) + oráculo; família cot; 7 vizinhos via `pole_conditions` (tan², 1/cos, 1/sin,
log(sin), sec, csc, 1/tan cobrindo BOTH zeros); guard de fabricação vivo (primitivas erradas de tan²
recusadas pelo oráculo e pela perna equivalent); SR-61 FLIP documentado (ausência→provado por regra
piragórica + oráculo, canal DEC-11A intacto publicando o polo na MESMA chamada; pilar numérico no host);
vizinhos 1/√x e tan(2x+1) percorrendo args dentro da função.

### Séries e operações
`series_polino/transcendentais/cos_exp_log/degenerados/operacoes_serie/gr_f7`: maclaurins dourados à mão
(sin o7, cos o6, exp Σxᵏ/k!, log(1+x)); residual O(xⁿ) é nó tipado; normal_series descarta residual;
degenerados (série-0, ordem 0/negativa, infinito com metadados, ponto irracional ⇒ ausência honesta);
truncate/compose; gr-F7 fixa traps simétricos de ordem negativa em TODAS as fábricas.
[INT-04 fusão de termos semelhantes]: fold_exact porta EX02-01..10 + CA-07 (x+x+x=3x, 4x−7x=−3x,
x²+3x²=4x², conmutatividade 3xy+2yx=5xy, cancelamento x+(−x)=0, parentese aninhado) com verificação
tripla (estrutural exato + diferenciação pública + avaliação racional); resíduos O(...) seguem absorvidos
(nunca viram 2·O); correção de sonoridade INT-03/SR-14: termos structuralmente iguais SÃO aditivos
(pinhões falsos antigos envenenavam provas por derivação).

### Guards de soundness (SHC/CLUSTER/PREP) — ausência como contrato
Blocos pinados por auditoria com padrão "esperado-falhar-ate-land" (`pending_cluster_check`, flag
`kClusterDefinedLandado=false`) e flips duramente assertados (diretiva do dono DIR-8/DIR-2: recusa vence
publicação):

- **SHC-137**: Q-quadrado-perfeito em definida (T=B²−4AC=0) deixava de publicar Closed 0 indevido — 5
  instâncias-irmãs viraram recusa tipada; vizinho T≠0 segue fechando.
- **SHC-138/v2/F1**: átomos div-zero na linha ∫c dx (1/(x−x), pow(0,−2), colapsos no-fold π−π, sin(0),
  log(1), tan(0)) recusados PRÉ e PÓS fold; vizinhos genuínos 1/cos(0), 1/exp(0) seguem Closed; drift-zero
  estrutural da família legítima.
- **SHC-141/144-prep** e **SHC-163-prep** (cluster definedade, ciclos 23–24): marcadores pendentes para
  integrate/series/limit de (x−x)^0, 0⁰-literal e pares log cancelados, + controles-duros verdes hoje
  (A9/B7/guards landed intactos).
- **CLUSTER-harm** (pow00/logpair/small3 N-2/N-3): (x−x)^0, expoente folded (0+0), pow(0,0) literal e
  série do par log(-1)−log(-1) recusados; SHC-233 alinha as faces-irmãs (integrate/definite/limit) com o
  gate de séries B-03; observação registrada SEM assert (par simbólico self-canceling) para triagem do dono.
- **PREP-mesa3** (SHC-178-i/ii + O5): baseline-medido de classificação FALSA de n_integrate (∫₀¹⁰⁰⁰eˣ
  classificado Diverged+InvalidArgument; payload-zeroed com status Converged) impresso como PENDENTE +
  pin-duro verde do verificador O5 (valor congelado 17724538509041/1e15 coberto pela cota 1e-15;
  staleness do "14×" registrada).

### Camada paramétrica e DEC-29
`camada_parametrica_integracao`: parciais simbólicos ±a (∫dx/(x²−a²) + 2 polos nonzero(x±a) no canal F4);
∫ln(x²−a²) (o "2" do enunciado só valia para a=2 — oráculo rejeitaria a forma literal); gap ∫ln(x²+a²)
(sem decisão de ramo); escala simbólica (2ax/(x²+a²), e^{ax}) com free_of guard.
`dec29_ln_x2_mais_a2` (group): sob `nonzero(a)+Real` DECLARADO, ∫ln(x²+a²)= x·ln(x²+a²) − 2x + 2a·atan(x/a)
publica Closed; forma construída À MÃO pelas fábricas; corpus adversarial de sinal (6 pontos, a<0/fracionário,
x<0) batendo referências mpmath dps=60 (tol constexpr nomeada `kDec29MpmathTol=1e-12` justificada) +
recomputação host <cmath>; controle discriminante S4 (4 variantes corrompidas caem no oráculo); negativos
(sem declaração / Real-sem-nonzero / nonzero-sem-Real permanecem AUSÊNCIA; a=0 literal segue a rota legada
pinada); vizinhos da família (lead A≠1, base afim, variável renomeada) e drift-zero dos irmãos.

### Apêndices de bugs e regressões EDO
- **BUG-MERGE-OOB** (`merge_exps_ancora_morta`): merge_exp_factors indexava âncora colapsada por dobra
  (abort medido no Wronskiano da EDO-009) — corrigido; goldens fold(e^x·e^-x·e^{2x})≡e^{2x} etc.
- **EDO-009** (`wronskian3_fechabilidade`): Wronskiano 3×3 {eˣ,e^{2x},e^{3x}} ≡ 2e^{6x} (Vandermonde
  dourado independente); integrais cofator completam sem abort.
- **DEC-55/SHC-078 fatia-i** (4 grupos): guard fail-closed da FTC sobre malha de polos TRANSCENDENTAIS —
  RED literal da auditoria T01: ∫₀²tan era Closed −log(cos 2), agora Divergent (polo π/2 interior);
  vizinhos afins/wrapper/−sin/cos²; recusas-nomeadas na banda de enclausuração (1,9e-17 de π/2), argumento
  não-afim e coeficiente simbólico; controles drift-zero sem polo seguem publicando os mesmos valores
  (host Python, tol canônica); estágio simbólico vetado ConditionalUnchecked para a classe (controles sen
  preservam a semantics CU).
- **SHC-098** (group `shc098_pow_parametrica`): dispatch Pow sem linha u-sub — ∫(x−a)^{−2}=−(x−a)^{−1} e
  vizinhos (−3, −1/2, slope −1/2, wrappers, coeficientes simbólicos ax+b); refusas (expoente simbólico,
  jacobiana não-constante, polo interno sem PV); ilha exata independente (F(5)|a=3/2=−2/7 à mão) + derivada
  numérica central.

---

## tests/deriv_limit_pegadinhas_test.cpp

CONV-40a: pegadinhas EXECUTIVAS de derivadas (D1–D20) e limites (L1–L20), spec persistida
`docs/reference/pegadinhas_40_deriv_limit.md`. Política BIDIRECIONAL SEPARADA: cada ❌ aceito seria
violação de SOUNDNESS e é assertado como RECUSA explícita (`refuses`); ✅/❔ recusado vira golden de
incompletude (`notyet`/`limit_absent`) com EXPECTADO/OBTIDO/técnica faltante; ⚠️COND é dupla (sem hipótese
= ausência; com positive/nonzero expressável = prova). As DUAS violações de sonoridade encontradas pela
sonda foram corrigidas em `src/calculus/limit_detail.cpp::eval_pow` e seus goldens ANTES/DEPOIS assertados:
L9 (x^x@0 publicava Exists 0 fabricado em 0⁰) e L18-paramétrica (x^a@0+ sem hipótese). Helpers de
verificação independente no host: `host_squeeze` (sen(αh)/h→α), `host_exp_principal` ((e^{αh}−1)/h→α),
tolerâncias da missão §7 explícitas.

### Derivadas D1–D20 (7 blocos de cenário)
- **D1–D3** (log/ramo): x^x só sai sob positive(x) e ainda não canonicaliza x·x⁻¹→1 (`notyet`); sqrt(x²)'≡1
  é insound (refusa); |x| ausente sem hipótese, sign(x) PROVADO sob nonzero(x).
- **D4–D6**: sqrt'(0) permanece simbólico (nem 0 nem ±∞); (x²·sen(1/x))' PROVADO sob nonzero(x) e
  lim cos(1/x) = Bounded (f'(0)≠lim f'(x): valor nunca fabricado); log(x²)'≡2/x sem hipótese recusado.
- **D7–D10** (DEC-04 ramos / casus N1): arcsin(sin x)'≡1 insound; arctan(x)+arctan(1/x)≡π/2 GLOBAL falsa;
  d/dx a^x sob positive(a) PROVADO (retorno incondicional escalado como overclaim leve ao coordenador);
  x^n' sem hipótese x>0 recusado.
- **D11–D13**: independência de variável (d/dx(x·y)=y); x/x≡0 sem hipótese recusado (família D01); contrato
  atual 0^0: d/dx x^0 = 0 sem guarda (golden do comportamento OBSERVADO para mudança visível).
- **D14–D15**: Leibniz exige nó Integral na AST (GAP FORMAL — ∫[0,x²]sen(t²)dt fica Unevaluated); torre
  x^(x^x) sem hipótese recusado.
- **D16–D18**: açúcar DEC-06=B (1+tan²≡sec²) ainda não fecha por equivalent(); ((x³)^(1/3))'≡1 insound;
  x·|x| (C¹ inclusive em 0) permanece ausente porque abs exige hipótese — incompletude REAL escalada.
- **D19–D20**: |x|'' gap de distribuições (DiracDelta fora da AST); átomo opaco 'i' — d/dx e^{i·x}=i·e^{i·x}
  FECHA nos dois tratamentos (symbol e constant, DEC-02=A).

### Limites L1–L20 (7 blocos)
- **L1–L3**: |x|/x bilateral Unknown; 1/x bilateral DoesNotExist vs 1/x²=+∞ (multiplicidade par);
  sen(1/x) Bounded; x·sen(1/x) esmagamento pendente.
- **L4–L8**: armadilhas de infinito como AUSÊNCIAS honestas — (x+sen x)/x@∞ (esperado 1), conjugado
  √(x²+x)−x (esperado ½), √(x²+1)/x@−∞ (esperado −1: √(x²)=|x|=−x), contraste (1+1/x)^{x²} — nunca resposta
  errada emitida; [GLD-01] L7 FECHADO: (tan x−sen x)/x³@0 = 1/2.
- **L9–L11**: goldens corrigidos — x^x@0 ausente bilateral E em 0+ (jamais 0); (1/x)^x@0+ e x^{1/log x}@∞
  permanecem Unknown (esperados 1 e e).
- **L12–L14** (contrastes D01/D04): L12 RESOLVIDO [CPL-10/sub-lote] — 1/sen x − 1/x → 0 PROVADO (guard
  M'(0)=0 exato em Q; caminho formal distinto via série pinado no cenário CPL-10); L13: x/x NÃO é
  simplificável mas o LIMITE vale 1; L14: 0·(1/x)→0 resolve sem fold.
- **L15–L16**: arctan(1/x) laterais ausentes (π/2 bilateral seria insound); [CPL-08] sen(a·x)/x → a PROVADO
  (paramétrico e concreto) com dupla verificação numérica; (a^x−1)/x com positive(a) ainda Unknown (N1).
- **L17–L18** (casus N1 + L18p corrigido): a^x@∞ sem hipótese ausente CORRETAMENTE; x^a@0+ sem hypothesis
  ausente (violación corrigida); concretos a=2/0/−1 PROVADOS e imune-regressão.
- **L19–L20**: e^{−1/x²}/x^100 fica AUSENTE (o limite REAL é 0 — o kernel Wolfram 12.3 devolve 0; a
  recusa é por dificuldade, não por valor); o par seguinte NÃO é sobre esse limite: afirmar
  e^{−1/x²}≡0 SERIA insound (função plana ≠ função nula); limite conjunto multivariado
  NotSupported honesto (por y=x dá ½ — resolver 0 seria insound).

### Example 3.1.4 + adversariais CPL/GLD
- **EX314** (grupo de cenários): (a) racional 17/56 exato em −5/3 (cancelamento sem exigir D01);
  (b) [CPL-08] sen x/x=1 resolvido; (c)/(e) gaps formais pinados com Unknown EXATO+failure=None (1^∞ sem
  machinery assintótico; dominância exp×potência por argumento de ORDEM); (d) [CPL-09] fator principal de
  Exp: (e^{3x}−1)/x→3, paramétrico →a, coerência degenerada a=0→0 pelo MESMO fator principal;
  (f) [CPL-10] 1/ln x − 1/(x−1) → ½ (expansão assintótica ordem-2 por derivadas do motor, sem lookup de
  forma famosa — anti-SOLV-003).
- **CPL-09/08 adversariais**: cada recusa PERMANECE com razão nomeada (sem átomo Exp + oscilação D5;
  numerador não zera s+S≠0; resíduo vivo-da-var; expoente líquido ≠0; polo simples cos; variável distinta
  gate DEC-11=A); fechamentos GLD-01 demonstrados: sen²x/x²=1, sen(x²)/x=0, sen(2xy)/x=2y (coeficiente
  simbólico livre, discussão D2).
- **GLD-01 famílias dedicadas**: cociente dos líderes de Taylor N=a·hⁿ/D=b·hᵐ ⇒ a/b ou 0 (n>m); divergente
  (n<m) permanece ausência honesta — famílias sen (GLD-A02..A10), exp/trig/hiperbólicas (GLD-B05..B14:
  (cos x−1)/x²=−½, log(1+x)/x=1, sinh/x=tanh/x=1, (tan x−x)/x³=⅓, (eˣ−1−x−x²/2)/x³=⅙ …) e independência
  de direção (lateral igual aos dois lados).
- **CPL-10 dedicado** (paridade/verificações/adversariais): paridade h²/h² (mesma forma em 1−); queda
  linear do L12 no host (e(h2)·100<e(h1) descarta platô); caminho formal distinto via série (c₃=−1/6);
  checagem negativa D04 intacta; 6 guardas adversariais C1–C6 (denominadores não zeram, ordem≠1, dominante
  não cancelado, resíduo não-racional, >2 termos, avaliação inexata em Q) cada um com razão matemática.

### DEC-34-R1/R2 e DEC-36-B
- **`dec34r1_arctan_caudeas`** (group): arctan@±∞ = ±π/2 UNCONDITIONAL (fato incondicional da análise real,
  não convenção de ramo); offset afim e escala interna (só o SINAL da inclinação importa; atan(−2x)@+∞=−π/2);
  escala externa c·(±1)/2·π por aritmética canon_rat_*; oráculo independente dps=80 + Gauss-Legendre GL-64
  próprio (mpmath.quad quebrado no host — workaround declarado). Adversariais DEC-34-R2 (A1–A5): arg não-affim,
  coeficiente simbólico, variável distinta, direção Complex (gate Real), atan(1/x)@0 — todos permanecem
  Unknown COM razão. Composição exigida pela DEC-34-R1: cauda destrava o gate limit==Exists do fold
  generalizado e ∫₀^∞dx/(1+x²)=π/2 fecha Closed (GL64 err 2.6e-49).
- **`dec36b_generalizacao_multisingular_triplas`** (group) + helpers: regra ∞−∞ ordem-2 generalizada para
  N≥2 termos (guard Σs_i/a_i=0; publica Σ−s_i·c_i/(2a_i²)): triplas verificadas ACIMA e ABAIXO (3/2, 0),
  par transcendental-exp subsumido (drift zero), wrapper trivial, polos COINCIDENTES sen/tan (expansão
  independente por denominador), homogeneidade, alvo deslocado t=2 (½), guardas REFUSED-NAMED
  (Σs_i/a_i≠0 diverge de fato; zero de ordem 2; classe mista com termo regular — fail-closed vinculado).
- **`gaps_formais_conv_40a_…documentados`**: grupo SEM verificações de propósito — os gaps catalogados
  (D1-com/D10/D12-nz/D15, ramos DEC-04, D16 açúcar DEC-06, D18/D19/D14, frente de limites assintóticos
  L1–L17, e a memória das violações L9/L18 corrigidas) vivem no comentário; "um check(TRUE) aqui seria
  cobertura fingida".

---

## tests/internal_fn_catalog_test.cpp

Teste do CATÁLOGO CANÔNICO (`src/internal/fn_catalog`, requisito COB-09 do dono: adicionar/remover função
especial deve ser UMA entrada de tabela). Três provas mecânicas (registros `scenario`):

### cat_sets_de_membros
Set-equivalence com conjuntos hardcoded PRÉ-migração (IDs TRA do inventário §2): CAT-SET-01 [TRA-04/09]
trig6={sin,cos,tan,sinh,cosh,tanh}; CAT-SET-02 [TRA-33] exp-family7=trig6+Exp; CAT-SET-03 [TRA-42]
solver-trig3={sin,cos,tan}; CAT-SET-04 [TRA-10] identities11 ⊇ identities10 antigo (superconjunto aditivo).

### cat_consistencia_da_tabela
Invariantes válidos para QUALQUER linha futura: entrada existe e espelha a chave; signs derivacional e
de primitiva ∈ {−1,+1}; par relacional de redução é simétrico; regra derivacional implica pertinência de
família; CAT-INV-sinais [TRA-20] Sen:first=−1 · Cos:first=+1 · Sinh:tail=−1 · Cosh:tail=+1; Gamma fora da
tabela → nullptr (ausência honesta como no default:nullopt antigo).

### cat_consumidor_universal_derivacao
As regras públicas (`differentiate`) batem com esperado TEXTBOOK escrito à mão (validação externa sympy/
mpmath registrada no relatório da missão) para as ONZE kinds — prova que os consumidores LEEM a tabela,
não a repetem: d sen=cos, d cos=−sen, d tan=cos⁻², d sinh=cosh, d cosh=sinh, d tanh=cosh⁻², d exp=exp,
d log=u⁻¹.

---

## tests/series_limits_c35_test.cpp

Conversão-a-regressão dos DELTAS do ciclo-35 (camada séries/convergência; fonte
`evidence/briefs/reports/shc_cycle_035_cases.tsv`, 57 casos; frag `docs/regressoes_cases_c35.md`). Camada SONORA
(33 PASS/0 VIOLATION) ⇒ pins majoritariamente current-behavior-HONESTOS; §7 ativa: todos re-medidos pré-pin
contra lib PRISTINA. Dedup respeitado: coeficientes/integrais já-pinados em `calculus_coverage_series_limits`
não são replicados — só deltas complementares entram. Seis grupos:

### c35_taylor_deltas
Fast-path polinomial exato por construção (residual+estrutura exatos, SER-POLY-o4); canal Laurent csc
x⁻¹+x/6+7x³/360 (SER-LAU-1-OV-SIN-o5); ordem negativa recusada nomeadamente.

### c35_ausencias_serie_e_composicao
Polo simples ⇒ log fora da família integrável (ausência-null nomeada, jamais série plausível fabricada);
compose_series com ordem mínima min(5,4)=4 e residual na base composta u=x+x²; e^{−x²}@o8 BRUTO como
delta-complementar (integral+F(1/2)=4133/8960 já pinado na base — dedup).

### c35_sersum_deltas_bignum_e_band
Σ(63/64)^k→64 EXATO (fração-de-cauda-longa fecha em Q, conditions=0); start=−64 → 2^65 bignum-exato na
borda do cap local + kpoly-start2→3/2 (fórmulas r^s/(1−r)); Σ0^{−k} ⇒ `RefusedOutOfFamily`+InvalidArgument
(0⁰-indeterminado construção fora).

### c35_assimetria_hipoteses_sersum_x_limit
Item-2 do dispatch, medido fielmente: LADO-A `series_sum` CONSOME hipóteses (band viaja em conditions →
publica a/(1−a) conds=2; sem band ⇒ ausência-nomeada); LADO-B `limit()` DESCARTA assunções na porta
(sen(a·x)/x→a IDÊNTICO com-e-sem-band) — GAP-informacional etiquetado para o gate-central cluster-definedade#1
quando o dono arbitrar DEC-55; nenhum marcador (gap futuro, não cartão existente).

### c35_limites_exists_verificados
Deltas CPL-09 (2/3 e 4), CPL-10 (fronteiras coincidem 0 e 1), LIM-DEC10 FromBelow √x@0→0 (convenção
temporária registrada, NÃO defeito — header limit.hpp:70+), tudo verificado por verificadores independentes
(mpmath dps=60 no auditor).

### c35_limites_recusas_e_def_inf
Recusas-divergente-honestas (sen x/x³ e sen x/x@2 irracional nunca publicados); CPL-10 guard-fails two-sided
DoesNotExist + OSC sin(1/x)-Bounded; DEF-INF: e^{−x}@−∞→+∞ (medido-corrigido-pré-pin: exige target explícito
negative_infinity()) e arctan@−∞→−π/2-form (DEC-34R1). Exceção-registrada: SER-142-STALE não pinado (card
aguardando arbitragem — pin-shape colidiria com a mesa).

---

## tests/sr14_pow_reciprocal_flip_test.cpp

[SR-14/INT-11] flip AUTORIZADO pelo dono (2026-12-16, registro vinculante `docs/decisoes_dono_2026-12-16.md`
e frag `docs/sr14_flip_pow_reciprocal.md`) do roteamento genérico Pow(base,−k) em `split_reciprocal`
(`src/calculus/integrate.cpp`). Justificativa matemática: Pow(b,−k)=1/b^k para b≠0 ⇒ as famílias existentes
(parciais/quadrática/log-ratio) consomem sem segunda verdade derivativa; hipótese base≠0 EXPLÍCITA via
canal Assumptions(nonzero) estilo DEC-S2 (precedente gate-int-PAR(c)); k=1 permanece byte-idêntico.
Primeiro uso da DIRECTIVE-2 no repo: cada pin rotulado **[CONTRACT]** (promessa ao usuário) ou
**[CHARACTERIZATION]** (retrato do estado atual; derrubável com justificativa). Todos os valores re-medidos
pré-pin contra lib PRISTINA-com-o-patch-isolado; transições RED→green medidas; drift-zero provado corpus-wide
nos vizinhos anti-SOLV-003. Cinco grupos:

### sr14_contract_pow_form_2173
[CONTRACT] G&R 2.173-1-class na forma POW: ∫dx/(x²+1)² com nonzero(x²+1) ⇒ x/(2(x²+1))+½·arctan(x),
BYTE-IDÊNTICA à porta-inv-controle; misto ∫(x²+3)/(x²+1)² = 2·[2.173-class]+arctan(x) ((x²+3)/q² = 1/q+2/q²
sympy ✓). Era st=7-absent pre-flip-base → resolve-pos-flip-hyp.

### sr14_contract_afim_log_form
[CONTRACT] afim-simbólico k≥2 sob nonzero(a+x): ∫(x+a)/(a+x)² = ½·log((a+x)²) (=log|a+x|); ∫(2x+1)^{−3}
= −1/(16(x+½)²) ≡ −1/(4(2x+1)²) legado (equivalência exata sympy ✓).

### sr14_characterization_legados
[CHARACTERIZATION] portas LEGADAS intactas byte-a-byte pré/pós-flip: ∫dx/x=log(x) e ∫dx/(x+1)=log(x+1)
(contratos-legados D01/D04 intocado).

### sr14_characterization_vizinhos
[CHARACTERIZATION] vizinhos anti-SOLV-003 (card INT-11) resolvidos pelas ROTAS-LEGADAS com valores
IDÊNTICOS (drift-zero medido): (−x)^{−2}⇒−1/x; (√x)^{−3}⇒−2/√x; (x+1)^{−3/2} (frac-k fora do escopo SR-14).

### sr14_characterization_gate
Mixed-label: o gate de hipótese é **[CONTRACT]** (promoção registrada do veredito adversarial qa-sr14 N-2 —
falha em modo de publicação-silenciosa-insound, não portrait drift; sabotagem S1 o faz falhar alto);
as duas ausências honestas remanescentes mantêm [CHARACTERIZATION]: ∫x/(x³+1)² permanece ausente mesmo com
nonzero (parciais plenos/p atoms livres = generalização póstera); (x+1)⁻¹(x+2)⁻¹ dois polos distintos
segue recusado (fora do escopo).

---

## Como rodar

```bash
ctest --test-dir build -R math_calculus          # toda a família calculus
ctest --test-dir build -R math_calculus -V       # saída por cenário
```

Cada cenário imprime suas descrições de check em pt-BR (M4/R6); o resumo final (`suite_resumo`) é contado
pelo harness — contagem manual é proibida. Para entender por que um pin existe, procure seu ID
(DEC-nn, BUG-nn, SER-*, SHC-*, SR-nn, G&R nnnn) no comentário acima do bloco: os comentários-regra deste
domínio são a documentação primária e este guia os sintetiza sem alterar nenhum valor.
---

## tests/calculus_diff_adversarial_test.cpp — [DAS-001] bateria adversarial do operador D

Suíte da spec integral do dono (SYM_MATH_REGISTER `calculus_diff_adversarial`, append-only no alvo
`symmath_math_calculus`). Organização §11 adaptada: CONVENTIONS §7 (um diretório) prevalece sobre os
subdiretórios por subfamília; as famílias da spec vivem como grupos `das_<familia>` (nomes preservados).
Critérios §12 quadruplicidade por caso: AST canônica (§12(1)); estrutura pinada como characterization
(§12(3)); veredito por `equivalent()` público / `simplify(diff)==0` / `rational_equivalent` (domínio
PUBLICADO) / witness numérico stdlib em pontos determinísticos válidos (§12(4)) — nunca comparação
textual pura. Esperado sempre reprovado por OUTRO meio antes de pinar (M1): aritmética à mão + oráculo
Wolfram (`evidence/das_gt.wl`) + stdlib do host. 289 verificações verdes no aterrissamento.

### INDEX de decisões e achados (campanha DAS-001)

| Marcador | Veredito | Resumo medido |
|---|---|---|
| **SPEC DO DONO §9e** | **ERRO DE SPEC** | `D(x²y″+3xy′+5y, x, 2)` tem coeficiente de y″ = **13** (2+6+5), NÃO 10. Reprova manual E Wolfram (`evidence/das_gt.wl` linha 12) concordam; pin estrutural fecha com 13. |
| Checklist #5 | confirmado | `D(x²·D(y,x,2),x,2)=2y″+4xy‴+x²y⁗` (rederivado + Wolfram linha 5) |
| Checklist #6/#9 | escolhidos de §7 | #6=`D(eˣ·e^(−x),x)=0` (vale em todo ℝ); #9=`D(x/x,x)=0|{x≠0}` (carrega restrição) |
| Checklist #8 | DERIVADO | placeholder reconstruído como `D(y·D(y,x),x)=(y′)²+y·y″` [§4]; Wolfram linha 8 confirma |
| Checklist #1–#4,#7,#10 | OK | estrutura exata/equivalence; #10 byte-idêntico ao par simétrico {y,x} |
| **[BUG-DAS-01]** | DEVERIA-E-NÃO (characterização verde) | potências degeneradas opacas na canon pública: `make_pow(x,0)` não dobra; `simplify(x^0)=pow(x,0)`; `equivalent(x^0,1)=false`; porém `rational_equivalent(5x^0,5)=true`. Ausência honesta (nunca palpite), mas §12(3)/(4) esbarra quando a ENTRADA contém `x^0` literal. |
| **[BUG-DAS-02]** | DEVERIA-E-NÃO (characterização verde) | saída de D não dobra aritmética degenerada: `D(x−x)=add(1,−1)`; `D(sin,4)=(−1)(−1)sin`; coef 12=3·4 por fator; eˣ·e^(−x) não colapsa. Determinística; expand/simplify/expand fecham. |
| **[TODO-DAS-01]** | GAP catalogado | famílias `cot/sec/csc/coth/sech/csch/asinh/atanh/acosh` ausentes do catálogo/parser (recusa nomeada); recíprocos cobertos via potências (`D(1/tan)≡−csc²` PROVADO); asinh via composta log∘√ + witness. |
| **[TODO-DAS-02]** | GAP catalogado | parser sem declaração `function(x,y)`; lib cobre y=y(x) via `FunctionOf(y,x)` — §5 implícita implementada por esse canal. |
| **[TODO-DAS-03]** | medição de recusas | `equivalent()` NÃO prova: √-formas, potências negativas (`−1/x²`), `(2x)²~4x²` sob inversão, `ln(eˣ)~x`, composta asinh, `x·x^(−1)`. Veredito cai em simplify/rational_equivalent/witness (por caso documentado). |
| **[TODO-DAS-04]** | GAP menor | `parse_exponent` recusa expoente simbólico NU (`x^x`); workaround `x^(x)` produz o mesmo AST. |
| domínio x/x | caracterização | casa PRESERVA a divisão (não cancela pré-D, ≠ Wolfram Simplify incondicional); `rational_equivalent` prova ≡0 com `nonzero(x)` publicada; `domain_restrictions` reporta polo; witness só em x≠0. |
| propriedade §10 | provadas | linearidade/produto (equivalent EXATO), quociente (canal racional c/ Nonzero(q) publicada), cadeia polinomial, ordem composta D^n∘D^m (estrutural), Clairaut aleatório (byte-idêntico) + witnesses Horner/stdlib. Gerador mt19937 seed 20260213, termos canônicos (evita BUG-DAS-01). |
| resultado geral | SEM bug silencioso | ZERO derivado matematicamente errado encontrado em §1..§9; único erro matemático é na própria spec (§9e acima). |
