# Domínio engine — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: flag SHC-104 é **doc-only** (ausente de `tests/`).

A família **engine** protege o machinery central do SymMath: o **casamento estrutural de padrões**
com ligações (bindings) consistentes e curinga guloso, a **reescrita iterativa** (`replace_all`,
`replace_part`, `replace_at_levels`, motor `transform`) com ponto fixo acotado, e o **motor de
composição funcional** (map/nest/fold/select/beta-redução). Os contratos transversais que esta família
garante são sempre os mesmos princípios da casa (ver `tests/CONVENTIONS.md`):

- **ausência é afirmação, nunca subproduto** (M3): tetos de recursos, ciclos e entradas inválidas saem
  por canais nomeados (`StopReason`, `FailureKind`, `EXPECT_REJECT`), nunca como sucesso silencioso;
- **esperado calculado por outro meio** (M1): contagens à mão, esperados construídos em fábricas,
  verificação independente por rota irmã;
- **determinismo** (contrato C1): mesma entrada → mesma saída byte-a-byte;
- **recusa nomeada** de entrada inválida via `EXPECT_REJECT` (A2), cobrindo os dois modos de
  compilação (`SYMMATH_NO_EXCEPTIONS` incluso).

Os três arquivos dividem o domínio por contrato (a partição está declarada no cabeçalho de
`engine_matching_test.cpp`: "matching (patterns.*) vs reescrita (rules/definitions) são contratos
distintos"): matching, reescrita e runtime/motor de composição.

## Tabela das suítes

| Nome (`SYM_MATH_REGISTER`) | Família | Arquivo | Alvo ctest |
|---|---|---|---|
| `engine_matching` | engine | `tests/engine_matching_test.cpp` | `math_engine` (binário `symmath_math_engine`) |
| `engine_rewriting` | engine | `tests/engine_rewriting_test.cpp` | `math_engine` |
| `engine_runtime` | engine | `tests/engine_runtime_test.cpp` | `math_engine` |

O ctest executa `symmath_math_engine engine` (filtro de família); falha se a saída conter
`HA FALHAS` ou `ERRO NAO ESPERADO` (`FAIL_REGULAR_EXPRESSION` no CMakeLists). Cada cenário roda sob
`scenario(nome, corpo)`, que imprime `[nome]` como cabeçalho de grupo e captura exceções inesperadas.

---

## tests/engine_matching_test.cpp — casamento estrutural de padrões

**Por quê existe.** Valores dourados do casamento nó-a-nó de padrões REAL: ligações consistentes
(repetição exige `expr_equal`), curinga guloso `___` em sequências posicionais, predicados
(Conditional/Satisfying), alternativas/opcionais e `MatchResult`/format determinístico. Origem dos
casos: C:/dev/algebra_old (`expression_match_tests #1–#30` adaptados à API tipada;
`expression_match_200_tests` PM-001..PM-100 na subset estrutural). Os IDs `PM-nnn` citam o corpus
antigo; `MT-nn`/`TR-nn` cita os testes portados.

| Grupo | O que cobre |
|---|---|
| `padroes_e_kinds` | nomes diagnósticos de kinds; fecho sem identidade devolve `Indeterminate` |
| `igualdade_de_padrao` | `pattern_equal` estrutural: any≠tipo errado; variável por identidade não por ponteiro |
| `casamento_nuclear` | Any/OfType/Variable — espelho PM-001..PM-040 |
| `ligacoes_consistentes` | valor guardado, ordem de captura, repetição consistente × divergente |
| `predicados` | guarda `x_/;pred`, `?P` Satisfying, predicado ausente = recusa honesta |
| `alternativas_e_opcionais` | `(p1\|p2)`; `p__:fallback` vincula o fallback quando inner falha |
| `curinga_guloso` | `___` sozinho e dentro de `parts`: greedy pré-order devolve só o necessário |
| `determinismo_matching` | C1: duas execuções → mesmo matched e mesmo format |
| `cor01_canais_distinguiveis` | [COR-01/F2b]: origem User×Generated e canais nativa×custom |

### Casos por grupo

| Entrada → esperado | Por quê |
|---|---|
| `match(X(), any())` true; `match(Expression(), any())` false | qualquer subárvore casa (PM-001 análogo); ausência nunca casa — "honestidade antes de palpite" |
| `N(0)` casa `of_type(Rational)`; `N(1)` não casa Symbol | literal inteiro é Rational (PM-003); tipo errado não casa (PM-002) |
| `sin(X())` casa Fn, não Symbol | Fn ≠ Symbol (PM-016/PM-017) |
| variável também captura compostos: `-x` vira `add(0,mul(-1,x))`; `pi`; `sqrt(2)` | CONSTANT casa variável por decisão documentada (pi/e/i são subárvores plenas); irracionais simbólicos capturáveis (PM-061) |
| `f(x,x)` casa `f(a,a)`; `f(x,y)` NÃO | repetição exige consistência estrutural `expr_equal` (PM-027/PM-028, MT-03) |
| aridade menor/maior que o padrão posicional → unmatched | semântica posicional estrita (PM-020/MT-07) |
| `match_with_bindings(cf(x,y), f(a,b))` → ordem das ligações a,b | ordem segue a posição do padrão (MT-06); consulta ausente devolve ausência, não erro |
| guarda `positive_rational` barrando `N(-3)` | guarda barrada ⇒ nenhuma correspondência; guarda preservada preserva a ligação interna |
| `Satisfying` sem test interno nunca casa | "guarda ausente é recusa honesta"; `match_q` compartilha a semântica de `match` |
| `optional(guard_positive, N(9))` sobre `N(-3)` → `a↦9`; inner ok → ligação própria; opcional sem nome → bindings vazios | fallback só quando o inner falha; sem fabricar vínculo espúrio |
| `f(a, ___, b)` sobre lista de 4 → `a=x`, `b=2`; padrão `[a,___,a]` reconcilia `[x,y,x]` mas não `[x,y,1]` | `___` come o máximo deixando o fixo posterior reservado e devolve o necessário para a repetição (disciplina PM-096); menos operands que o fixo exigido ⇒ unmatched |
| [COR-01(F)] `add(x,user_x + x,generated_x)` com repetição → recusa; ligação carrega `origin=User` reconhecível | x(User) e x(Generated) NÃO unificam sob o mesmo nome de padrão; o canal que carrega a distinção é inspecionado E contrastado com rota alternativa (dupla verificação F2b) |
| [COR-01(A)] `is_custom_function`/`fn_identity`/`try_fn_kind` distinguem sin vs `f(x)`; `custom_function(Identifier{"sin"},…)` é REJEITADO | canais explícitos: fn_identity vazio⇔não-vacío, Sin vs None; colisão de nome do catálogo nem nasce |

---

## tests/engine_rewriting_test.cpp — reescrita por regras REAL

**Por quê existe.** Valores dourados da reescrita real via `internal/walk.hpp` (include justificado A3
é o caminho do walk): `replace_all`/`replace_part`/`replace_at_levels`/`apply_at_levels` com ponto
fixo acotado, fábricas de regra (`definitions.cpp`), tabelas por valor, conjuntos e motor `transform`
(`rules.cpp`). Complementa o matching; cada bloco novo carrega um ID de auditoria/bug
(SHC-150/152/207/232, BUG-07, COR-01, CLUSTER-harm).

| Grupo | O que cobre | Referências |
|---|---|---|
| `replace_all_cobrencia` | regra por tipo aplica em TODAS as ocorrências; prioridade por ordem de inserção; `:>` tardia avalia o RHS exatamente nas aplicações | TR-01..TR-04 adaptados |
| `replace_all_ponto_fixo` | squash→7; regra autorreprodutiva acima do teto ⇒ RECUSA-NOMEADA; lista vazia devolve árvore nova idêntica | SHC-152 |
| `replace_part_dourado` | face ÚNICA `Index`: posição pré-order base 1; bounds e substituto nulo rejeitados (face crua legada removida na unificação A6) | — |
| `bug07_replace_part_index_tipado` | `Index` tipado base 1 canônico (única face): `position(n)` = enésima parte pré-order; `from_end`, `all`/`span` recusados | BUG-07 (=F9) |
| `shc150_substituicao_unica` (grupo `replace_part_unica_node_compartilhado`) | substituição ÚNICA sob NodePtr compartilhado | SHC-150 |
| `shc152_canal_honesto_truncamento` | teto parava-SILENCIOSAMENTE → overflow_error canônico com token | SHC-152 (auditoria c26) |
| `shc152_big_tree_regra_modificadora` | guard-de-teto é ABSOLUTO, não relativo-a-crescimento | SHC-152 F2 (qa-s152) |
| `niveis_dourados` | `apply_at_levels`/`replace_at_levels` com LevelSpec; termo sem identidade cai em `apply_function` | — |
| `ancestral_block_contrato` | early-return pós-substituição: `at_depth(k≥1)` colapsa em first-hit | LEVELSPEC-DOC (probe medido) |
| `regras_imediatas_e_diferidas` | regra carrega id do chamador (sem contador global); RHS diferido produz forma das ligações | — |
| `tabela_por_valor` | RewriteTable por valor, sem registro global; `rules_for` devolve CÓPIA | — |
| `rewrite_executavel` | despacho exige subject; default `every_level()` não qualifica a raiz (gap reportado); definições exigem `including_root` | — |
| `conjuntos_de_regras` | presets com tamanhos declarados; `union_of` deduplica por RuleId mantendo a PRIMEIRA ocorrência; `with_rule` não muta o original | — |
| `transform_dourado` | identidades seguras convergem; ciclo autorreprodutivo interrompido por política de recursos | — |
| `determinismo` | `replace_all` é função pura | C1 |
| `cor01_origem_sensible` | lookup origen-sensible símbolo↔função; Generated não pede regra emprestada | COR-01(B), findings F2/F11 (sondas P1/P3/P4/E3/E4) |
| `cor01_namespace_e_ausencias` | namespace único POR DESIGN estilo Wolfram; guard de aridade; `head(nulo)` rejeita | COR-01(C/G/D), DEC fila registrada |
| `cluster_harm_kmulzero` (grupo `cluster_harm_kmulzero`) | 0×Extended não colapsa em 0 | CLUSTER-harm/DIR-2; extensão de DEC-13(a) |
| `cluster_harm_small3_n1` (grupo `cluster_harm_small3_n1`) | wrapper-shaped Extended factor (Átomo abaixo de Add) também protegido | CLUSTER-harm small3/N-1 |
| `shc207_folded_anchors` (grupo `shc207_folded_anchors`) | âncoras literais fold-aware nos presets | BATCH-engine-diag/SHC-207 |
| `shc232_folded_pole` (grupo `shc232_folded_pole`) | guard DEC-13(a) vê expoentes folded | SHC-232 |

### Detalhes que valem destaque

- **SHC-152**: pré-fix, regra doubling media `replace_all` devolvendo 1023 nós SEM sinal
  ("ausência-disfarçada-de-conclusão"). Pós-fix, `EXPECT_REJECT`/`shc152_pin_ceiling` exigem
  `overflow_error` específico com token `node_ceiling_exceeded` (drift-de-classe fica visível); sob
  `SYMMATH_NO_EXCEPTIONS o teto é trap [[noreturn]] não-observável e o check registra a limitação
  `[classe-nao-verificavel-sem-excecoes]`. Contagem fora-do-engine à mão: k passadas ⇒ 2^k−1 nós;
  teto max_nodes=1024 ⇒ 2^11−1=2047 excede ⇒ recusa. Negativo: árvore ESTÁTICA já com 2047 nós e
  regras que não casam sai INTACTA (canal-honesto não confunde entrada-grande com truncamento).
- **SHC-150**: medição-do-auditor (ciclo 26, base 466b81c): `list(x,x)` com UM único nó Symbol
  reusado → `replace_part(list(x,x), position(3), 9)` media `list(9,9)` (ambos os ramos trocados),
  violando o contrato "substituição ÚNICA". Pins cobrem: nó folha compartilhado, reuso tripl,
  `from_end` alcançando a 2ª ocorrência, wrappers distintos e aliases renomeadas; controle
  independente com nós DISTINTOS confirma que a anomalia é específica-do-compartilhamento; negativas
  drift-zero sem compartilhamento (dump byte-idêntico) e composição determinística de duas trocas.
- **ANCESTRAL-BLOCK**: verdade MEDIDA por probe (.szwork/probe_levelspec.cpp): em `sin(cos(x))` o
  primeiro nó qualifying trocado ENCERRA a ramificação (`rebuild_levels` — "se replacement retorna,
  NÃO desce"), logo `at_depth(1) ≡ at_depth(2) ≡ every_level()` colapsam em `sin(f(x))`. Contraste
  com Wolfram externo é referência documentada, NÃO expected deste produto; alcance profundo usa
  `replace_part`.
- **CLUSTER-harm / SHC-207 / SHC-232**: red-state medido por probes próprios antes do fix; após o
  fix a identidade DEC-13(a) é preservada pelo canal `not_applicable`, com drift-zero negativo nos
  casos que já fechavam (`0*x→0`, `sin(1-1)→0`, `complex_number(3,0+0)→3`). O expoente folded
  `pow(x, add(1,-2))` passa a ser visto pelo guard de polo exatamente como seu irmão literal
  `pow(x,-1)` (contradição D04 interna eliminada).

---

## tests/engine_runtime_test.cpp — motor transform, composição e limites

**Por quê existe.** Valores dourados do motor de regras (`transform`), composição funcional real
(map/nest/fold/select/beta), limites de recursos com `StopReason`/`FailureKind` honestos e registro
de operações. Cenários portados de C:/dev/algebra_old/algebra/tests/expression_rewrite_rules_tests.cpp
(TR-*/RR-*). **Atenção:** esse caminho está FORA deste repositório — os goldens TR-*/RR-* precisam ser
portados (ou recuperados do repositório antigo) antes da reescrita de `math_engine`. Blocos novos citam DEC-13, SHC-046/104/205/206/234, BUG-11/11b (=F13), cases-c16 e
F13 diretamente.

| Grupo | O que cobre | Referências |
|---|---|---|
| `catalogo_identidades` | identidades seguras dos presets; recusas DEC-13 | DEC-13(a)/(b) |
| `shc104prep_extended` / `shc104prep_determinismo` | SPECS independentes p/ arbitragem do dono; marcador PENDENTE (`kShc104GuardLandado==false`) até land | SHC-104-prep, DEC-13 governa |
| `cases_c16_recusas` / `cases_c16_publicacoes` / `cases_c16_d03` | regressões convertidas de evidence/briefs/reports/cases_cycle_016.tsv | [cases-c16] C16-A*/B*/E*, SHC-105 |
| `catalogo_funcoes` | x¹, x⁰, trig, complex, exp/log/abs dos presets | DEC-13 repins |
| `transform_ponto_fixo` | converge em dois rounds; auditoria `applied`; pureza C1 | — |
| `transform_sem_regras_e_limite` | NoRules≠falha; MaxIterations + ResourceLimit honestos; última forma COMPLETA | RR-02/RR-03 |
| `transform_nos_e_ciclos` | NodeLimit distingue de MaxIterations; ciclo tripla detectado | RR-01 |
| `transform_prioridade` | pai vence filhos na mesma passada; subárvore reescrita só no próximo round | TR-08/TR-09/RR-04 |
| `ruleset_combinacao` | dedup por RuleId; imutabilidade; alias descartado | — |
| `map_golden` | Map[f,expr,{1}] por níveis; identidade reconstrói igual | — |
| `nest_golden` | nest n vezes; nest_list n+1 entradas; nest_while para; contagem negativa REJEITADA | — |
| `compose_golden` | compose == f2(f1(e)); coincide com nest(N incs) | — |
| `fold_fixed_point` | fold_left exato (1·2·3·4=24); fixed_point estabiliza; alternância A→B→A tem bound | — |
| `select_map_thread` | pre-order incluindo raiz; map_thread alinha posições; malformações → null honesto | — |
| `beta_reducao` | (λx.x²+1)(3)=3²+1; captura evitada y#0; sombreamento léxico; parcial/Hold/Inactive | — |
| `shc205_beta_ceiling` (grupo `shc205_beta_ceiling`) | cadeia de identidade ≥64: ausência honesta + canal nomeado | SHC-205 (probe ed_m1) |
| `shc234_absence_flow` (grupo `shc234_absence_flow`) | ausência beta-flui pelos walkers como AUSÊNCIA, não construção corrompida | SHC-234 (probe s234) |
| `niveis` / `orcamento` | LevelSpec codifica Infinity/raiz; ResourceLimits sem relógio por padrão (C1) | — |
| `definicoes_rewrite_goldens` / `_raiz` / `_stop_on_first` | rewrite dirigido por tabela; dispatch na raiz; stop_on_first_match | matcher-real Fase 2a |
| `registro_de_operacoes` | operação declaradas/enumeráveis; stubs honestos | META-LEGACY, SHC-206 repin |
| `gr_f13_composicao_executa_passos` / `gr_f13_mapeamento_e_estabilidades` | composição EXECUTA os passos (finding observava identidade silenciosa) | F13 |
| `bug11_fp_*` / `bug11_nest_while_canais` / `bug11_map_thread_canais` / `bug11_select_canais` | canal de falha nomeado das rotas iterativas | BUG-11 (=F13) |
| `bug11b_*` | canal de falha de compose/nest_list/fold_left; motivos ASCII DISTINTOS por classe | BUG-11b (=F13) |
| `shc046_reciprocal_par_completo` / `_recusas` | completude de par em kReciprocalCancel | SHC-046, DEC-13(b) |
| `engine_pins_ordering_c` / `_e` | classes de ordenação de pares recíprocos extraídas do probe SHC-046 | ENGINE-pins-C-E/BATCH-test-pins |

### Pontos-chave por bloco

- **Catálogo e DEC-13**: `0·(1/x)` é recusado (polo potencial ⇒ ≢ 0 como funções, D04/core);
  `0·(x+1)` fecha em 0; `x·x⁻¹` só vira 1 COM `nonzero(x)` declarado; literal `2·2⁻¹` dispensa
  hipótese; `x⁰→1` exige base comprovadamente não-nula e `0⁰` é recusado em toda parte.
- **SHC-046**: prova falha de `y·y⁻¹` NÃO pode faminto o par cancelável `x·x⁻¹`; publishes
  `mul(y,y⁻¹)` com `nonzero(x)`; `0·0⁻¹` permanece recusado ("literal zero não é comprovadamente
  não-nulo; nunca fabrica valor"). Pins ordering C/E: par INPROVÁVEL primeiro/meio não bloqueia os
  pares prováveis externos; `w·w⁻¹` sobrevive sem `nonzero(w)` (recusa DEC-13 preservada).
- **Transform — limites**: `max_iterations=4` sobre x→x+1 ⇒ `StopReason::MaxIterations` +
  `FailureKind::ResourceLimit`, `iterations==4`, forma do último round COMPLETO (passada truncada
  não existe, RR-03). Ciclo x→y→z→x com `cycle_detection` ⇒ `CycleDetected`; sem detecção o mesmo
  conjunto para em `MaxIterations` — os vereditos são distintos e ambos afiançados.
- **Beta (SHC-205/SHC-234)**: antes do fix, cadeias de identidade depth≥64 retornavam resíduos
  parciais como valores de sucesso (nodes = 4·(depth−63)+1, reproduzido: 64→5, 70→29). Depois: face
  pura devolve ausência nula no teto; `apply_term_report` nomeia a parada
  (converged=false, ResourceLimit, reason). SHC-234 garante que essa ausência flui por
  `map_terms`/`map_at_levels`/`compose` como ausência HONESTA em vez de vazar o reject de
  `push_operand` pela face pura (abort exit 127 no perfil NO_EXCEPTIONS).
- **BUG-11/11b (canais de falha)**:positivos reportam sucesso EXPLÍCITO (ex.: peel_last em
  `add(x,1,2)` converge, `steps_used==3` = 2 transformações + 1 confirmação); negativos devolvem
  AUSÊNCIA NOMEADA com motivo ASCII distinto por classe: `fixed_point_iteration_ceiling_exceeded`
  (32 aplicações default), `fixed_point_structural_cycle`, `fixed_point_functor_returns_absence`,
  `compose_empty_step_list`, `compose_null_functor` vs `compose_step_returns_absence`,
  `nest_list_negative_times`/`_iteration_ceiling_exceeded`/`_null_functor`/`_functor_returns_absence`,
  `fold_left_null_initial`/`_null_operation`/`_null_element`/`_operation_returns_absence`/
  `_iteration_ceiling_exceeded`, `map_thread_lists_length_mismatch`/`_operand_not_a_list`,
  `select_null_expression`. As assinaturas ANTIGAS saem byte-idênticas comparadas contra o canal
  (goldens de não-regressão); exceções de functor propagam, nunca viram sucesso mudo.
- **SHC-104-prep**: os QUATRO Extended (±inf, complex-inf, Indeterminate) publicam 0 hoje e
  `equivalent(mul(0,e),0)=FALSE` — o motor recusa o que a regra publica. Marcadores canônicos
  ESPERADO-FALHAR-ATE-LAND: enquanto `kShc104GuardLandado==false` imprimem PENDENTE e nunca falham;
  no commit-do-land a flag flipa e viram assert-duro automaticamente. Controles duros verdes sob
  QUALQUER vencedor: `0·x→0` e DEC-13(a) intacto.
- **cases-c16**: ausências-HONESTAS medidas no ciclo vira cenário com ausência-documentada (cada
  mensagem nomeia a linha-do-tsv, ex.: C16-A03 `~0.0` não é literal; C16-A17 `log(0)` sem −oo
  inventado; C16-A24 fits_long_long guard). C16-B05 exercita `node_invariants_hold` (header interno
  justificado A3: verificador estrutural sem motor); chamada ao motor aborta até SHC-105 landear —
  omission registrada no PACKAGE. C16-D03 depende da arbitragem SHC-104 ⇒ marcador PENDENTE.
- **Registro de operações**: `is_debug_stub_build()==false`; `DefiniteIntegral`/`IntegrateIterated`
  reportam FUNCTIONAL por witness representatives resolvem exato (repin SHC-206 authorized — a
  alegação antiga de stub estava defasada); `LimitMultivariate` PERMANECE stub honesto (perna de
  controle genuinamente não suportado).

---

## Como rodar

```bash
cmake -S . -B build && cmake --build build
ctest --test-dir build -R math_engine --output-on-failure   # família engine inteira
build/symmath_math_engine engine                            # binário direto com filtro de família
```

Nomes de suíte e família são âncoras (R2): não renomear por cosmética; o mapeamento vive combinado
entre a linha `SYM_MATH_REGISTER` no fim de cada arquivo e o `foreach(add_test …)` do CMakeLists.