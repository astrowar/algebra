# FRAG — [cases-c27..c31] conversão machine-readable → pins-de-regressão permanentes (ciclo-32, lote)

Fonte dos casos: `tmp/briefs/reports/shc_cycle_02{7,8,9}_cases.tsv`,
`shc_cycle_030_cases.tsv`, `shc_cycle_031_input_layer_cases.tsv` (+ os cinco mapas-
relatório do mesmo diretório — cada relatório foi LIDO antes da conversão de sua linha).
Precedentes-canônicos-do-padrão: **c7ec028** ([cases-c16]) e **4ab1b0c** ([cases-c17],
referenciado no briefing como "4ab1b0e" — hash-corrigido-lido-do-git).

## 1 O que foi escrito (tests + frag; ZERO-produção)

| arquivo | suíte/família | registro |
|---|---|---|
| `tests/algebra_part_substitute_c27_test.cpp` | `algebra_cases_c27` / algebra | CMakeLists raiz (aditivo em `symmath_math_tests`) |
| `tests/oracle_sound_c28_test.cpp` | `oracle_sound_c28` / adversarial | idem |
| `tests/solver_funnel_c29_test.cpp` | `solver_funnel_c29` / solver | idem |
| `tests/core_foundation_c30_test.cpp` | `core_cases_c30` / core | CMakeLists raiz (aditivo em `symmath_contract_tests`; grupo ctest `contract_core` automático) |
| `ui/tests/test_regressions_c31.c` | binário próprio `test_regressions_c31` | `ui/CMakeLists.txt` (`smu_test`, aditivo) |
| este frag | — | docs/ |

NENHUM arquivo-em-src/include/ui-fontes-editado. WIP-alheio-da-árvore-compartilhada
(`src/calculus/integ_detail.cpp`, `agents.txt`, TUs-de-prep) NUNCA-stagiado/tocado.

## 2 Evidência de medição (RED-primeiro cumprido)

- Lib PRISTINA extraída via `git archive HEAD` para `tmp/exec-cases-c2731/base/`
  (padrão-dos-ciclos-de-auditoria; worktree-compartilhado-intocado-na-medição).
- Probe único `tmp/exec-cases-c2731/probe_c31.cpp` (+ saídas `probe_host.out`/
  `probe_host_rerun.out`) mediu TODAS-as-linhas-candidatas contra os DOIS perfis;
  `ne_probe.*` confirmou o comportamento-no-perfil-NO_EXCEPTIONS dos canais-nulos;
  `probe_ui.c`→`probe_ui.out` mediu todas-as-entradas-da-camada-UI.
- RED-de-construção detectado-e-corrigido-pré-commit: dois pins do c27 primeiro
  assertaram forma-assumida (constructores-planos) vs MEDIDA (operadores:
  `x-1`→`add(x,mul(-1,1))`; `span` sobre árvore-aninhada) — corrigidos para o MEDIDO
  (licção "ausência > suposição" aplicada na própria conversão).
- Builds próprios declarados: `tmp/exec-cases-c2731/build` (host, ALLOW_EXCEPTIONS=ON),
  `build-noex` (NO_EXCEPTIONS default), `build-base`/`build-host`/`build-base-full`
  (pristina), `build-ui` (projeto-ui standalone).

## 3 Marcadores-PENDENTE — quem-flip-e-quando (suítes VERDES enquanto pendentes)

| marcador | cartão | flip | efeito-no-flip |
|---|---|---|---|
| `kShc158ColapsoLandado=false` (TU c27) | SHC-158 (S2 colapso-guarded Nonzero-só) | commit-da-arbitragem generalizar-colapso OU estreitar-header | condição-pós-arbitragem vira assert-duro; baseline-duro-do-medido-hoje fica-visível-como-drift |
| `kShc165MatchingLandado=false` (TU c28) | SHC-165 (matching-de-hypothesis estrutural) | commit-da-arbitragem canonicalizar-no-matching OU declarar-contrato-de-forma | bounds-na-forma-plana deixe-de-ser-FALSE (ou recusa-tipada-posicional) |
| `SMU_C31_DISJUNCTION_LANDADO=0` (TU UI c31) | insumo SHC-100-canon/DEC-50 (fronteira-disjunção format()×infix) | commit-da-arbitragem da disjunção | blocos-LANDADO reescritos (dumps-parseáveis-OU-recusa-tipada-declarada) |
| pin-SHC-134 (TU c28, sem flag) | SHC-134 staleness | land-do-SHC-134 | o-check-`cos(π/2−π/2)≢1` vira o GATILHO-de-repin-deliberado (repin-à-mão, nunca-automático) |
| flags-de-prep (`kPrepMesa2Landado`, `pending_cluster_check`, macros SMU_PREP_*) | SHC-163/168/169/171/173/174 | dono dos TUs-de-prep (OUTRO lote) | não-interferidos-aqui |

## 4 DEDUP reportado (não-repitição — regra-do-lote)

Contra os PREP-BATCHES paralelos (pins já-em-flight):
- **SHC-163** integrate/definite pow(0,0)→Closed (TSV c28 G1-e/G1-e2): já-pinado-pelo-prep
  em `tests/calculus_integral_series_test.cpp` — NÃO duplicado; aqui entrou apenas o lado-oráculo
  (equivalent/expr_equal/simplify/rational_equivalent recusando 0⁰).
- **SHC-171** paridade-±0 (TSV c30 C-comparison-parity): já-pinado-pelo-prep em
  `tests/equivalence_100_test.cpp` — fora do TU-core deste lote.
- **SHC-173** bare-catalog-names ("sin x"/"abs -3"/"log 10"; e a 4ª-instância "cos sin"→cos*sin
  medida-aqui) e **SHC-174** inteiros-gigantes-no-texto ("2147483648"/99-dígitos + estágio-de-
  conversÃO-do-adapter): já-pinado-pelo-prep em `ui/tests/test_parser.c` — fora do TU-UI deste lote.
- **SHC-168/SHC-169** funil (TSV c29 A1-projection/A3-chain/FAMILY-MERGE-k/GUARDCHAIN): já-pinado
  pelo-prep-mesa2 em `tests/solver_systems_multi_test.cpp` (runner-distinto) — aqui entraram só os
  ESPIRROS-complementares (find_instance/reduce completos, ordem/permutação, DUPFROM-borda,
  terminância, canal-nulo-pela-ponte, SYMCOEF, testemunha).

Contra pins-JÁ-LANDADOS no repo (varredura repo-wide pré-escrita; colisão-live tratada ANTES):
engine_rewriting shc150_* (replace_part-unicidade ⇒ P1b/P1c fora), api_shape part_path (⇒ P5 parcial
fora), core_integrity Hold-rebuild (⇒ hold-pin fora), core_expression F1-NaN-reflexivo (⇒ só delta-"
bits-distintos), equivalence_100 D04 `0·x⁻¹` (⇒ G5-1 fora), algebra_simplify_rational D01/D04-guardado
+ DEC-13 simplify + COR-05 Nonzero (⇒ só deltas públicos), trig_identities T008/TRG-05/DEC-06/inversas/
ramos (⇒ G4 pirágórico/cosh²/tanh-recíproco/arcsin-canônica/ramos-fora), solver_solve_test:533
(⇒ SIN-ZERO-COMPLEX fora), api_shape:99-104 tetos-ll (⇒ só deltas), core_numbers gcd/divmod básicos
(⇒ só deltas), test_parser HEAD (.5/1./1e/1e+, pi(x+1), catálogo-UNKNOWN_NAME, [], {x}, [1,], depth,
capacidade-16/17-pós-fe3d516, roundtrip-idempotente-válido ⇒ linhas-correspondentes-fora-do-TU-UI).

## 5 Omissões-com-motivo (nem-todo-caso-vira-pin; casa-documenta)

- **CRASH exit=127 (TSV c27 V2_pod-position-0/fromend-0/neg-2; evidência-SHC-154)**: Index-POD-"
  inválido ABORTA o processo nos DOIS perfis — chamada-dentro-do-teste-mataria-o-binário-ctest;"
  nenhum-cenário-safe-existe-até-o-land-do-guard (mesma-postura-de-c7ec028-para-B01/B03/B04-SHC-105).
  A-face-SONORA-irmã (span/part-guarded-local) está pinada (P5a/b/c).
- **E-capacity SHC-172 (TSV c30)**: 2^(2^20)=18.9 s/chamada e to_decimal(2^65536)>120 s — custo-"
  incompatível-com-pin-permanente; capacity-gap-permanece-no-cartão-do-dono. Roundtrip-±2^63/40-"
  dígitos (custo-zero) está pinado.
- **C-stale-checks SHC-131 (TSV c30)**: cartão-manda-"não-recriar-ID"; evidências-vivem-no-cartão."
- **B2-ablações (c28 oracle-desligado / c29 abl-gate1 / c30 ablação-node_build / c31 implicit-mul-off)**:
  dados-de-ablação-só-relatório (patches-nunca-commitados-by-design).
- **G0/R-* (c28)**: artefatos-do-selftest-do-verificador-externo e probes-LCG-aleatórios — não-"
  stable-para-regressão-permanente-da-lib (a-classe-falsa-TRUE-já-tem-os-pins-D01/D04/D09-no-repo).
- **Estágio-de-conversÃO-do-adapter-ui (op_eval descarta err_cat, SHC-174)**: inobservável-nos-"
  binários-puros-C-do-ctest-ui (limitação-registrada-anteriormente-pelo-prep-lote-1; não-fingida).

## 6 Portões medidos

- Host (ALLOW_EXCEPTIONS=ON, MeuBuildDir `tmp/exec-cases-c2731/build`): ctest COMPLETO 29/31 verdes;
  ÚNICOS-reds = `math_calculus`+`contract_api_shape` PROVADOS-WIP-alheio (`src/numeric/integrate.cpp`,
  `src/numeric/roots.cpp` e `src/calculus/integ_detail.cpp` modificados-na-árvore-compartilhada —
  fix-forward-do-ciclo-33-em-andamento-de-outro-agente); pristine-HEAD(1faaf73) roda calculus
  1141/0 e api_shape 691/0 (evidência-em-`build-base2`). Minhas-quatro-suítes: 0 falhas.
- NO_EXCEPTIONS (default-embarcado): quatro suítes recompiladas-e-verdes; EXPECT_REJECT registra-"
  limitação-sem-fingir-cobertura (convenção-casa); canais-nulos-medidos-idênticos-aos-perfis
  (null-top silencioso; inner aborta-fora-de-ctest por design).
- UI standalone (`build-ui`): ctest 8/8 incluindo `test_regressions_c31`.
- `tools/function_length.py --check` RC=0 (nenhuma-violação-nova; teto-≤30-respeitado-por-corpo).
- `module_budget` ctest verde; Δ-objetos-da-biblioteca = ZERO (lote-tests-only ⇒ portão-N/A-Δ).
- Staging explícito SOMENTE-dos-caminhos-desse-lote (CMakeLists-parcial-hunk-isolado-do-WIP-alheio).

## 7 Gaps-registrados-como-GAP (missão-posterior-transforma-em-feature-quando-arbitrada)

SHC-158 (colapso-guarded-general-vs-header), SHC-159 (paridade-de-canais-nulos-substitute×replace_part;
abort-noex-documentado), SHC-160 (single-pass-sem-declaração-na-fronteira), SHC-163/164/165 (cluster-"
definedade/wiring/matching — pins-registram-as-recusas-atuais), SHC-168/169 (funil — espelho-prep),
SHC-171 (paridade-±0 — prep), SHC-172 (capacity-API-pública), SHC-173/174/175 (input-layer — prep/"
fix-forward-já-landeado-respectivamente), SHC-134 (staleness-pin-como-gatilho-de-flip), SHC-111/"
SHC-100-canon/DEC-50 (disjunção-de-fronteira + poderes-divergentes-de-oráculo). Todos ficam-com-o-"
dono-para-arbitragem; este-lote-pinou-apenas-o-COMPORTAMENTO-MEDIDO-HOJE.