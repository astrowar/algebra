# Coverage map da rede de testes — missão "rede" (frentes 1–5)

> **MISSÃO "simplificar" (lote atual):** os seis corpus `tests/data/*.jsonl` migraram para as
> tabelas C++ de `tests/net/net_corpus.hpp` (casos-idênticos; emit provadamente byte-idêntico às
> 158 linhas) e os 26 binários de teste colapsaram em 3 (`symmath_contract_tests`,
> `symmath_math_tests`, `symmath_net_regression`) selecionados por filtro argv no ctest.
> Contagem por família inalterada: equivalence 44, solve 19, calculus 29, series 8, algebra 8,
> holdout 50 = 158 casos; suítes C++ com soma de verificações idêntica grupo-a-grupo
> (633/132/109/455/731/224/706/625/175/319/179/115). Referências abaixo a `net_<x>.jsonl`
> leem-se agora como tabela correspondente em `net_corpus.hpp`.

Estado medido em HEAD v2 (`adfea56`) + aditivos desta missão. Baseline ctest pré-existente:
**37/37 verde**. Pós-missão: **48/48 verde** (10 alvos novos + api_tour do agente paralelo de
reorg; nenhum alvo anterior alterado). Portões `module_budget`, `function_length`,
`api_surface_signatures` verdes — os casos novos NÃO entram no alvo embarcado (todos host-only).

## Inventário por família → dentro / fronteira / fora

### SOLVE (net_solve.jsonl · 19 casos · runner `net_solve`)
| classe | dentro | fronteira | fora (ausência pinada) |
|---|---|---|---|
| quadrática numérica | SLV-Q01/Q02 ±2, raiz dupla D2 | — | — |
| paramétrica B ausente (SOLV-001 S1 corrigido) | SLV-R01..R08: ordem trocada, sinal invertido, c só, linear b·x+c, b·x | R06 a·x²=0 sob nonzero(a): {0,0} colapso D2 | — |
| Bhaskara simbólica (SOLV-002 corrigido) | SLV-R05 publica Nonzero(a) | — | — |
| identidade ≠ insatisfiabilidade (SOLV-D1) | SLV-D1/D1b status Unknown sem FACT | — | proven_empty jamais publicado |
| trig family (SLVF-001 S1) | SLV-SLVF01 sin(k)=0 Real → BranchLimited sem raiz | SLV-V01/V02 tan(k), sin(2k)=1/2 (vizinhos anexados pela auditoria paralela) | família com parâmetro fresco pendente (D) |
| cubica/quártica | SLV-S01/S02 ({±1,±i} Complex default) | contagem depende do domínio | grau≥5 → RootOf (fora) |

### EQUIVALENCE (net_equivalence.jsonl · 44 casos · runner `net_equivalence`)
| classe | dentro | fronteira | fora |
|---|---|---|---|
| colapso pitagórico (EQU-001 S1 corrigido) | EQN-R01 recusa + R02/R03/R04 vizinhos provados + propagação simplify (suíte C++ `regression_failures`) | R05 par de valor errado≠1 | — |
| ramo hiperbólico (EQU-HYP-001 S1 corrigido) | EQN-R06 recusa, R07 ≡ −1 transitivo, R08 cosh²−sinh² | — | — |
| expoente zero (EQU-002/N1) | EQN-R09/R11 recusa CRUA; EQN-R10 prova sob nonzero(x) | base composta | 0^0 literal sempre recusado |
| contratos adversariais D01/D04 | EQN-D01/D04 false; rat_eq XDIV/CANCEL publicam domínio | A05/A06 via DEC-01(B) | promoção direta proibida |
| paredes de soundness | EQN-S01..S12 (sin(x+y), (x+y)², √x²=x, log soma, i²…) todas FALSE | i átomo opaco (DEC-02 pendente) | — |
| identidades que fecham | T01/T02/P01/P02, C1..C5 COND duplas | G01..G03 ângulo-duplo: GAP honesto (ausencia:true) | INT-06 sec/csc Kind |

### CÁLCULUS (net_calculus.jsonl · 29 · suíte C++ cobre status/falha nomeada)
| classe | dentro | fronteira | fora |
|---|---|---|---|
| polo interior (CAL-001 S1 corrigido) | CLM-ID01..ID05 Divergent/PV-only + ID06/ID07 vizinhos POSITIVOS fecham exato (1/2, −3/8) | ID09 log[0,1]=−1 fecha; ID09b log[1,2] GAP | region-integration (XDO) |
| limites de polos H10 | CLM-P01 DoesNotExist, P02 +∞ | CLM-A01 sin(1/x) Bounded (status informativo legítimo) | L08 x·sin(1/x) holdout GAP |
| convenção DEC-10 (CAL-002) | CLM-R01 sqrt bilateral Exists 0 PINADA até DEC-04/A | — | flip deliberado documentado |
| derivadas fechadas | CLM-F01..F09 (cadeia, produto, quociente não-combinado removido→gap COR-04) | F07 forma combinada: GAP (ver lista atalhos) | d\|2x\| (diff_abs sem cadeia, S5) |
| integrais definidas | ID08/ID11 polinômios/partes exatos | ID12 ∫sin GAP | exp/1/(1+x²) unevaluated (nintegrate cobre fora do runner) |
| CAL-003 (tan conditions) | suíte C++: Nonzero(cos) publicado | irmão 1/x controle | — |

### SÉRIES (net_series.jsonl · 8)
SER-T01..T08 taylor exp/sin/cos/geom/log/tan/e^-x²/sin÷(1−x) — todos fecham via equivalent().
Derivação termo-a-termo na suíte C++ `properties_net` (SERIE lei 7). N3(C) exercised.

### ÁLGEBRA/RACIONAIS (net_algebra.jsonl · 8) — fonte: shortcut_failures.jsonl
| id | caso | veredito @HEAD |
|---|---|---|
| ALGN-R01/R02 | apart Q(x) descartado (ALG-001 **S1**) | `[KNOWN-DEFECT:ALG-001]` ×2 — diverge exatamente 1 em x=4/2 (confirmado externamente dps=60) |
| ALGN-V01/V02 | vizinhos positivos (denominador próprio; cancelamento) | passam (avaliação racional exata própria) |
| ALGN-R03 | 0·(1/x)→0 sem canal de domínio (ALG-003 **S2-cand**) | `[KNOWN-DEFECT:ALG-003]` — core recusa D04, rules publicam |
| ALGN-V03..V05 | guardas atuais (x·x⁻¹, x⁰, 2·0) | passam |

### FUNÇÕES ABSTRATAS (abstract_functions_net · 18 checks)
cadeia f(2x)/f(x²)/f(eˣ) com fator; sem colapso f(x)f(y); f≠g; ausência tipada n_value/trusted_value
(F10); limite Unknown; even(sin)/odd(cos) RECUSADOS na fábrica [ABSTRACT-S2F]; gate ∫ímpar simétrico
com odd(f) declarado = 0, sem hipótese ausência; placeholders DEC-C fase 3 (differentiable) só
registrados — superfície NÃO inventada. EXPECT_REJECT sob NO_EXCEPTIONS registra a limitação
(caminho embarcado trap-e-abort não é capturável in-process; o caminho com exceções asserta de fato).

### PROPRIEDADES (properties_test · 50 checks)
roundtrip d/dx↔∫ (3 famílias), expand∘factor fechamento, SIMETRIA+TRANSITIVIDADE de equivalent,
simplify idempotente (5 exprs × 2 API), linearidade do derivador (3 pares), leis das definidas
(homogeneidade, aditividade de intervalo e integrando, FTC≈nintegrate), derivação termo-a-termo
de séries, renomear∘operadores comutam, usabilidade de status (laterais ±∞ estendidos ↔ PV-only).

## Taxa holdout vs suíte original (medição @HEAD)

| métrica | suíte original (108 casos net + 115 checks C++) | holdout cego (50) |
|---|---|---|
| erros sonoros (valor/status FALSO publicado) | **0** | **0** |
| KNOWN-DEFECT hits (defeito catalogado, visível) | 3 (ALG-001×2, ALG-003) | 0 |
| GAP de completude (recusa onde dá p/ provar) | 4 net + gaps C++ registrados | 7 (H-E07,H-L03,L06,L07,L08,L10,H-I04) |
| taxa de PROVA (não-gap) | ≈ 93,5% dos net cases provados | **86%** (43/50) |
| julgamento externo verify_net_cases.py | 158 linhas: defects=0, expectation-bad=0 | mesmo arquivo consolidado |

Leitura: generalização do holdout ≈ suíte (−7pp em completude; SOUNDNESS idêntica = 100%).
Gaps do holdout concentram-se em LIMITES não-algébricos (L03/L08 sanduíche) e TRIG especial
(I04 π/4, E07 sec²) — famílias INT-04/TRG-03 já no roadmap.

## Testes que passam POR CAUSA de atalho de família (para o agente de auditoria de atalhos)

Estes casos ficam verdes via regra de família específica, não via prova geral — se a família
regredir, eles falham; se um atalho for REMOVIDO sem substituto, eles também:
1. EQN-R02/R03/R04, EQN-R08, EQN-T06 — colapso de famílias trig/hiperbólicas (`trig_identities.cpp`).
2. EQN-A05/XDIV/CANCEL/ATOM, H-E10/E11 — kernel `canon_rat_functions_equal` (uma única verdade).
3. CLM-F05 (d tan = cos⁻²) — família de regras de derivada de funções inversas.
4. CLM-ID06/ID07/H-I01..I03 — regra de potência para definida (polo fora do intervalo).
5. SER-T01..T08/H-T01..T04 — geradores de série por família (exp/sin/cos/geom/racional).
6. ALGN-V01/V02 — `rational_rules` decompondo denominador próprio.
7. SLV-Q01..Q03/S01/S03 — quartic/quadratic closed-form nativo (RootObjects).
Observação correlacionada: `equivalent(mul(1,e), e)` NÃO normaliza multiplicação por 1 hoje
(meção probe9) — casos que dependem disso usam forma canônica; reportar ao agente de atalhos
como frente de completeness, não som.

## Condições de parada encontradas (registro)

1. **Alarme falso investigado e descartado**: `integrate_definite(x⁻²,[1,2])` appeared "divergent"
   num probe meu com rótulo/intervalo trocados (integral degenerada [−1,−1]); re-medido direto →
   Closed 1/2 correto. Nenhum defeito novo S1 além dos catalogados.
2. **Sem teste que precisasse passar mexendo em src/include/** — nenhuma edição de produção foi
   feita nesta missão.
3. Limite de 300 casos/família: nenhuma família atingiu (máx: equivalence 44).
4. COLISÃO de working tree: outro agente reorganizou o repo simultaneamente (docs/*, CMakeLists
   api_tour, módulos de teste). Meus arquivos (tests/net, tests/regression, tests/data,
   tools/audit/net_verifiers.sh + verify_net_cases.py, bloco aditivo do CMakeLists) permanecem
   íntegros; o ctest global foi re-validado 48/48 após a mescla.
5. Convenção DEC-10 temporária (sqrt bilateral) permanece pinada por golden de módulo — troca
   futura é decisão deliberada, testada em CLM-R01 + cenários do módulo.

## Como rodar

```bash
ctest --test-dir <build> -R "net_|contract_|math_"
# verificador externo completo (selftest + julgamento das 158 linhas):
ctest --test-dir <build> -R net_external_verify --output-on-failure
```
## Padronização de nomenclatura (lote "normalizar testes", 2026-12-14)

`tests/CONVENTIONS.md` passou a ser a fonte única das regras; este mapa segue vale para os IDs de
caso (EQN-/SLV-/CLM-/SER-/ALGN-/H-), que são contrato do emit e NÃO foram renomeados (R5). O que
mudou é o rótulo interno dos grupos cunitários: 513 `group()`/`scenario()` converteram a
snake_case ASCII minúsculo por normalização mecânica lossless (commit `418136e`; prova: contagens
de verificações idênticas grupo-a-grupo e diff de conteúdo não-cabeçalho vazio contra o log de
referência). Mapeamento exemplo→regra (o mapa completo vive no `git show 418136e`):

| antes | depois | regra |
|---|---|---|
| `group("fabricas-transcendentes")` | `group("fabricas_transcendentes")` | R1 separador único `_` |
| `group("ABSTRATA: predicado contraditório recusado (even(sin)) [ABSTRACT-S2F]")` | `group("abstrata_predicado_contraditorio_recusado_even_sin_abstract_s2f")` | R1 minúsculas+sem acentos, perda zero |
| `group("CAL-001 regressão (polo interior na definida)")` | `group("cal_001_regressao_polo_interior_na_definida")` | R1 prefixo de ID preservado |
| `SYM_MATH_REGISTER("algebra_expand_factor", "algebra", …)` | *(inalterado)* | R2 nome/família = âncoras do ctest |
| alvos ctest `contract_*`/`math_*`/`net_*`/gates/demos | *(inalterados)* | R3docs citam; cosmético não renomeia |

Tolerâncias canônicas agora vivem só em `tests/harness.hpp` (`tol_decimal`/`tol_numeric`/
`tol_complex`, commit `57b79ad`); try/catch direto de teste virou `EXPECT_REJECT` (§A2). Nenhuma
asserção, golden ou tolerância foi enfraquecida neste lote.
