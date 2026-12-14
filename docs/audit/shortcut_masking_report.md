# Relatório de Auditoria — Atalhos que MASCARAM LACUNAS Reais (SHC)

**Modo:** REPORT-ONLY (auditor não repara produto). **Base auditada:** `467de06` (HEAD de origin/v2,
verde confirmado por portões do mantenedor-docs no ciclo pré-commit: ctest FULL 37/37,
function_length rc=0, api regen --check rc=0). Worktrees descartáveis detached usados como
território de probes/ablação: worktrees descartáveis `algebra-shc-{lim,int,dif,slv,alg}`
(menção histórica: removidos ao fim da missão; evidência textual preservada em
`docs/audit/fragments/{lim,int,dif,slv,alg}/`; regra 8 de
reprodutibilidade: todo file:line deste relatório cita `467de06`).

**Postura final da spec (gravada):** atalho NÃO é pecado; julga-se pelo que acontece SEM ele;
ausência nos vizinhos = lacuna (S3), nunca defeito; remoção só é proposta quando a ablação
prova equivalência comportamental.

---

## §0 Infraestrutura reutilizada (não reconstruída)

| Item | Papel |
|---|---|
| `tools/audit/{solve_probe0,eq_probe,calc_probe,limit_probe}.cpp` | padrão driver JSONL dos probes desta auditoria |
| `tools/audit/verify_equivalence.py` / `verify_calculus.py` | verificadores independentes self-tested da auditoria de soundness anterior (`docs/audit/soundness_report.md` @ 611f492 e derivados) |
| `docs/audit/failures.jsonl` | formato estabelecido espelhado pelos fragmentos desta missão |
| `mpmath dps=60` | numeric-evidence rotulada nos verificadores |

## §1 Sementes do orquestrador → vereditos (A1)

> Hipóteses, NÃO conclusões. Cada uma validada/refutada com evidência file:line @ 467de06 + ablação.

| # | Semente | Veredito | Evidência | Card(s) |
|---|---|---|---|---|
| (i) | `squeeze_sin_linear`/`squeeze_exp_principal` em limits vs técnica série+termo-líder geral (series.ts existe mas limites não consomem?) | **VALIDADO-PARCIAL** (shc-lim): as duas CPL publicam valores CORRETOS nos gatilhos que disparam, mas a vizinhança estrutural ampla cai em ausência honesta onde a técnica serie+termo-líder cobriria; a hipótese "limites não consomem series" está CONFIRMADA (`taylor()`/`truncate_to_order()` existem e não são consumidos). Ablação: sem CPL-08 → 6 flips `exists→unknown`; sem CPL-09 → 7 flips; nenhum flip para outro valor ⇒ sem conflito de precedência. Assimetria registrada: CPL-09 aceita denominador negativo/agrupado onde CPL-08 declara ausência. | `src/calculus/limit_detail.cpp:508` + ganho `:810` (CPL-08); `:618` + `:820` (CPL-09); recusa explícita documentada em `limit_detail.cpp:~407/:411`; consumidor ausente `src/calculus/series.cpp:142,210` | SHC-LIM-01, SHC-LIM-02 |
| (ii) | cociente-de-líderes-de-Taylor CPL-10: mini-técnica-geral vs atalho-por-forma | **REDUNDANTE (não-errado)** na sub-classe polinomial — provado por ablação (sem CPL-10: **0 mudanças** nas 55 variantes polinomiais). Valor exclusivo apenas para denominadores NÃO-polinomiais (E01 `cot x − 1/x@0 = 0`, E02 `2/(sin x+x) − 1/x@0 = 0` viram `unknown` sem o gancho; E03 com M′≠0 permanece ausência honesta nos dois builds). **Remoção NÃO proposta.** | `src/calculus/limit_detail.cpp:748` (`difference_of_reciprocals`) + ganho `:831`; `.szwork/shc-lim/build-CPL10` (build descartável, histórico — removido junto do worktree; saídas preservadas em `docs/audit/fragments/lim/`); saídas `out_noCPL10.jsonl` ≡ `out_base.jsonl` | SHC-LIM-03 |
| (iii) | fator-principal de collect/apart/trig_reduce (35eaba5): genérico ou forma-casada? | **REFUTADO como forma-casada nos três** (shc-alg): `collect` é regra genérica (coef K simbólicos, fusão, átomos opacos); `trig_reduce/recombine_sums` é normalização polinomial geral sobre átomos (4 sinais, hiperbólicos, coef≠±1, 3 termos, ângulo composto); `apart` usa fallback-Q genuinamente genérico (ablação 2: 5 casos viram `pole_shape_unsupported` honesto). **Mas** `apart` descarta o quociente Q(x) em frações impróprias sob SUCESSO ⇒ **S1** (ALG-001): saída difere da original exatamente em Q(x) (0.738095… vs 1.738095… em x=4). | `src/algebra/polynomial.cpp` (`collected_term`/`collect_powers`/`pv_split`); `src/algebra/trigonometric.cpp` `recombine_sums` ~`:175`; `src/algebra/rational.cpp` `proper_part()` ~`:305-318` (quociente descartado antes de `partial_fractions` ~`:299-302`); contrato `rational.cpp:62` + golden `tests/...:1092-1107` cristulam o errado | SHC-ALG-01, SHC-ALG-02 (**S1**), SHC-ALG-03 |
| (iv) | famílias sin(f)=c com geradores k∈ℤ (884773c/16a2c67): família completa ou gatilho estreito? | **VALIDADO** (shc-slv), e pior do que a hipótese: o gatilho é ESTREITO **e**, quando dispara com a incógnita chamada `k`, publica raiz **FALSA** sob `Complete` ⇒ **S1**. Ponto-fixo medido `k=π/(1−2π) ≈ −0.594639875554` com resíduo `\|sin\| = 0.56021 ≠ 0` (dps=60), enquanto a solução verdadeira `k=π` fica fora da imagem de qualquer binding ⇒ INCOMPLETO+FALSO. Ablação do dispatch trig: `(complete→unknown) 10`, `(complete→branch-limited) 22`, `branch-limited→unknown 1`; **nenhum caso vira errado sem a família**. | `src/solver/trig_solve.cpp:115` (`gated_family` fixa `integer(symbol("k"))`), `:252` (mono), `:277` (afim); contraste guardado `:332 fresh_parameter()` usado só em `:429` (sub-lote D); gate `src/solver/solve.cpp:541/:545` exigem `refused.size()==1`; evidência `docs/audit/fragments/slv/kn_capture_evidence.jsonl` | SHC-SLV-01 (**S1**), SHC-SLV-02, SHC-SLV-03, SHC-SLV-04 |
| (v) | engine/rules.cpp: ordem-de-if decidindo resultado | **REFUTADA em duas frentes independentes** (shc-alg + shc-lim): gemeos permutados confluentes **9/9** (forward == reverse) em `rules.cpp`; e 58 casos + gêmeos D01–D05 em limites mostram hand-offs CPL-10→rota-racional funcionais, sem caso trocando de `exists` para outro `exists`. A fragilidade REAL é **shape-dependência**: `mul` aninhado nunca cancela, pré-condição não documentada, `sin(pi)` inerte (π-table vive em outra unidade) ⇒ S4. Achado colateral mais grave: as rule sets "identidades seguras" publicam `0·(1/x)→0`, `x·x⁻¹→1`, `0⁰→1` que o próprio `equivalent()` RECUSA ⇒ **S2-candidato** (triagem humana) e `0⁰` internamente inconsistente. | `src/engine/rules.cpp` (334 linhas; `reciprocal_cancel_rule` `:121-142`, `kMulZero`/`kPowZero`); π-table paralela `src/internal/trig_identities.cpp:134-160`; ordem-de-if limites `limit_detail.cpp:782-846` | SHC-ALG-06 (S4), SHC-ALG-07 (S2-candidato), SHC-LIM-04 (OK) |
| (vi) | fold_sum/collapse_hit pós-EQU-001: regra geral ou tabela implícita? | **DIVIDIDO.** `fold_sum` = **REGRA GERAL com fronteira declarada, SEM tabela implícita** (shc-int): fusão por monômio canônico compartilhado + contagem de cópias structuralmente idênticas cobre formas fora do domínio; 18 provas diretas FL-01..FL-18; vizinhos que não fecham são honestos (INT-003). Pins EQU-001/EQU-HYP herdados = **false-honestos fixed-verified**. `collapse_hit` (shc-alg): tabela correta nas 8 combinações e as provas de ELIMINAÇÃO sobrevivem sem ela (ablação 1: nenhum flip false→true), **mas** a tabela é o ÚNICO fornecedor da síntese angle-duplo e a identidade textbook `2sen²x ≡ 1−cos2x` permanece FALSE mesmo com ela; `trig_to_exp` existe mas não é consumido pela decisão ⇒ OK + **S3**. Fragilidade arquitetural registrada (S4): o oráculo de integrais compartilha a MESMA camada de fusão canônica que alimenta as propostas ⇒ independence contra tabela, não contra uma fusão errada. | `src/calculus/calc_detail.cpp:152` (`fold_sum`; bloco `:66-180`); oráculo `calc_detail.cpp:~355`; `src/internal/trig_identities.cpp:783-807` (tabela de sinais) e `:881` (guard candidate_impl) | SHC-INT-03, SHC-INT-05 (S4), SHC-ALG-04 (OK+S3), SHC-ALG-05 (S3) |
| (vii) | *ADDENDUM da consolidação:* frente DERIVADAS (não estava na lista original de sementes) | **SEM S1/S2** (shc-dif): 69/69 casos verificados, **0 FAIL**; lacuna dominante = ausências honestas (gate `same_var` literal, catálogo FnKind incompleto, ordem>1 sobre nó Derivative, ilhas opacas). **Correção de método:** os 5 `FAIL` que a corrida travada mostrava para ordens ≥ 2 eram artefato do VERIFICADOR (diferença central iterada h=1e-6 ⇒ cancelamento catastrófico); com referência exata SymPy todos viram OK — nenhuma ficha S1/S2 se sustenta a partir deles. | `src/calculus/diff_detail.cpp:179` (`same_var`), `:221` (aridade D1), `:232-254` (catálogo/`default:nullopt`), `:~218` (gap ordem>1); `src/calculus/differentiate.cpp:20-22/:50/:69/:80` | SHC-DIF-01..SHC-DIF-10 |

> Regra de leitura deste §1: todo file:line acima foi confirmado existir em `467de06`. Onde a frente
> NÃO pôde verificar, o veredito é `BLOQUEADO`/`pendente` e aparece na **lista final (§9)** — nada silencioso.

## §2 Fichas SHC-NNN por área

Consolidado dos fragmentos `docs/audit/fragments/*/`. **Contagem: 36 fichas** (LIM 5 · INT 10 · DIF 10 · SLV 4 · ALG 7)
e **34 registros** em `docs/audit/shortcut_failures.jsonl`. Convenção de IDs difere por frente e é
mapeada na última sub-seção. Severidade conforme §4.

### LIMITES — shc-lim (`docs/audit/fragments/lim/cards/`)
| Ficha | Sev. | Técnico geral ausente | file:line @467de06 | Registro |
|---|---|---|---|---|
| `SHC-LIM-01_cpl08.md` | **S3+S4** | serie+termo-líder como técnico único de limite; `absorb_factor` recursivo dentro de `Pow(base,-1)` + achatamento de Mul antes do gate | `src/calculus/limit_detail.cpp:508` (ganho `:810`, fronteira `:~411`) | `SHC-LIM-01` |
| `SHC-LIM-02_cpl09.md` | **S3** (+assimetria S4) | idem CPL-08; simetrização do gate denominador negativo/agrupado | `limit_detail.cpp:618` (ganho `:820`) | `SHC-LIM-02` |
| `SHC-LIM-03_cpl10.md` | OK (+S3 menor) | refusão→rota racional única quando ambos denominadores parseiam em `split_rat`; escalares irracionais (C04) | `limit_detail.cpp:748` (ganho `:831`) | `SHC-LIM-03` |
| `SHC-LIM-04_ordem_if.md` | OK | — (ordem-de-if REFUTADA: 0 conflitos em 58 casos) | `limit_detail.cpp:782-846` | `SHC-LIM-04` |
| `SHC-LIM-05_valores_nao_canonicos.md` | S5 | canonicalização de coeficientes publicados (`rat(1,k)` em vez de AST `pow(k,-1)`) | `limit_detail.cpp:~470` (`combine_coefficients`) | `SHC-LIM-05` |

### INTEGRAIS — shc-int (`docs/audit/fragments/int/cards.md`, seções `## SHC-INT-NN`)
| Ficha | Sev. | Técnico geral ausente | file:line @467de06 | Registro |
|---|---|---|---|---|
| `SHC-INT-01` catálogo linhas GENÉRICA×FORMA-CASED | OK | — (mapa completo de 15 linhas; FORMA-CASED pinadas listadas) | `src/calculus/integrate.cpp:127,132,153,174,87,201,318,423,519,606,639,899,942,1014,1101` | — |
| `SHC-INT-02` oráculo anti-fabricação | OK | — (MUT-1: 6 flips Closed→Ausência, **0 WRONG**) | `src/calculus/calc_detail.cpp:~355` (`confirms_antiderivative`); `mut1_row_power_sabotage.patch` | `SHC-INT-OK-oraculo` |
| `SHC-INT-03` fold_sum = regra geral declarada | OK | — (sem tabela implícita; fronteira O(...) contratual) | `src/calculus/calc_detail.cpp:66-180` (`fold_sum` `:152`) | `INT-003` (vizinhos S5) |
| `SHC-INT-04` parciais paramétricas: disc=b² não fecha | **S3** | **caso-base Symbol em `symbolic_square_root`** + rota paramétrica completa de parciais | `src/calculus/integ_detail.cpp:~1215` (`symbolic_square_root`), `:~1245` (`read_param_quadratic`); `integrate.cpp:606` | `INT-001` |
| `SHC-INT-05` oráculo compartilha fusão canônica | **S4** | independencia真 do oráculo contra uma fusão canônica errada (golden dedicado às leis de fusão) | `calc_detail.cpp:~355` vs `:~190/:~230`; `integrate.cpp:899` | `INT-005` |
| `SHC-INT-06` leis a^m·a^n / torres | OK | — (sombreamento de ramo analisado; sound sob log principal) | `integrate.cpp:899`; `calc_detail.cpp:~190/:~230` | — |
| `SHC-INT-07` LIATE determinístico | OK | — (empate ⇒ nullopt explícito; md5 idêntico em 2 execuções) | `integrate.cpp:639`/`:645`/`:658`; enum `integ_detail.hpp:87` | — |
| `SHC-INT-08` definidas FTC | S5 (+pins OK) | avaliação simbólica de F(b)−F(a) com bordas transcendenciais (hoje dobra-racional-exato) | frente `integra_definite`; pins CAL-001 verdes; gaps DFN-03 `∫₁²dx/x`, DFN-05 `∫₀¹√x dx` | `INT-002` |
| `SHC-INT-09` sec/csc/Weierstrass AGUARDA-ESCOPO | S5 | substituição simbólica genérica com jacobiano | `integrate.cpp:201`; `TODO.md:19`,`:174`; gaps `integ_detail.cpp` (disc4≤0, Cardano `supported=false`) | `INT-004` |
| `SHC-INT-10` closure órbita+Gauss | OK | — (CL-01..06 genéricos: D+expand+Gauss em Q) | `src/calculus/integ_closure.cpp` | — |

### DERIVADAS — shc-dif (`docs/audit/fragments/dif/cards/`)
| Ficha | Sev. | Técnico geral ausente | file:line @467de06 | Registro |
|---|---|---|---|---|
| `SHC-DIF-01_diff_abs_same_var.md` | **S3** | cadeia sobre `\|u\|` com hipótese `nonzero(u)` (hoje exige `u ≡ var` literal) | `src/calculus/diff_detail.cpp:179` + `same_var` `:18` | `SHC-DIF-01` |
| `SHC-DIF-02_catalogo_fnkind.md` | **S3** | catálogo de FnKind completo (erf/gamma/floor/sign) | `diff_detail.cpp:232-254` (`default:nullopt` `:254`) | `SHC-DIF-02` |
| `SHC-DIF-03_ordem_sobre_operador.md` | **S3** | ordem aplicada a um assento operador `D[f(x),(2)]` | `diff_detail.cpp:~218` (gap declarado); `differentiate.cpp:29-32` | `SHC-DIF-03` |
| `SHC-DIF-04_aridade_canal_motivo.md` | **S3 + S4-candidato** | canal de motivo no API escalar (assimetria contra `reject()`/`blocked_at`) — triagem humana pendente | `diff_detail.cpp:221` | `SHC-DIF-04` |
| `SHC-DIF-05_ilhas_opacas.md` | **S3** | normalização canonica approx/Hold→símbolo derivável | `diff_detail.cpp:283`, `:236` | `SHC-DIF-05` |
| `SHC-DIF-06_ordens_recusa_nomeada.md` | OK | — (controle positivo: recusa nomeada) | `differentiate.cpp:20-22,:69,:80,:99-100` | `SHC-DIF-06` |
| `SHC-DIF-07_substitute_preserva_operador.md` | OK | — (comportamento documentado no produto) | `diff_detail.cpp:~214-218` | `SHC-DIF-07` |
| `SHC-DIF-08_canal_vetor_bloqueio.md` | OK | — (bloqueio posicional nomeado) | `differentiate.cpp:50,:136-139` | `SHC-DIF-08` |
| `SHC-DIF-09_regra_cadeia_verificada_exata.md` | OK | — (47 casos sound sob referencia exata; corrige 5 falso-FAIL) | familias B/C/D/H + nucleos A/E | `SHC-DIF-09` |
| `SHC-DIF-10_user_rule_BLOQUEADO.md` | **BLOQUEADO** | referencia independente para regra de usuario (`cfn:h`) | n/a (limite do verificador, não do produto) | `SHC-DIF-10` |

### SOLVER-TRIG — shc-slv (`docs/audit/fragments/slv/SHC-SLV-NN_card.md`)
| Ficha | Sev. | Técnico geral ausente | file:line @467de06 | Registro |
|---|---|---|---|---|
| `SHC-SLV-01_card.md` | **S1** | `fresh_parameter()` com guarda de captura generalizada às dobras B/C (hoje só sub-lote D) | `src/solver/trig_solve.cpp:115`,`:252`,`:277`; contraste guardado `:332` usado em `:429`; gate `solve.cpp:541/:545` | `SLVF-001` |
| `SHC-SLV-02_card.md` | **S4** | fold de potências numericas concretas antes da leitura de coeficientes (`pow(Rational,-1)`→Rational) | `trig_solve.cpp:157-168` (`linear_coefficient`); modelo `collect_denominators :353/:373` | `SLVF-002` |
| `SHC-SLV-03_card.md` | **S3** | fila de recusas multiplas (capacidade perdida quando `refused.size() != 1`) — herda SLD-06 | `src/solver/solve.cpp:541`,`:545` | `SLVF-003` |
| `SHC-SLV-04_card.md` | **S5** / S5-info | prova de range estrutural além do nó Rational (`\|π\|>1` não provado); dobras mono p/ c=±1 duplicam geradores | `trig_solve.cpp:59` (`rational_within_unit`) | `SLVF-004`, `SLVF-005` |
| *(herança)* | fixed-verified | — (SOLV-001/SOLV-002 corrigidos em `467de06`; replay residuos 0.0 exatos dps=60) | `solve.cpp` (estado atual) | `SLVF-H01`, `SLVF-H02` |

### ALG+TRIG+ENGINE — shc-alg (`docs/audit/fragments/alg/cards/SHC-ALG-NN.md`)
| Ficha | Sev. | Técnico geral ausente | file:line @467de06 | Registro |
|---|---|---|---|---|
| `SHC-ALG-01.md` | OK (+S5 mapa) | — (`collect` generico; Laurent/O = ausencia nomeada) | `src/algebra/polynomial.cpp` (`collected_term`/`collect_powers`/`pv_split`) | `ALG-006` (itens collect) |
| `SHC-ALG-02.md` | **S1** (+componente docs/golden separado) | recuperar o quociente Q(x) descartado em frações impróprias sob SUCESSO · **golden flip confirmado:** `frontier_apart_gap_resolvido_des12f` (`tests/modules/algebra_simplify_rational_test.cpp:1092-1106`) + contrato `docs/reference/contrato_des12_identidade_vs_ausencia.md:62` — repinar no MESMO lote da correção (ver §10) | `src/algebra/rational.cpp` `proper_part()` ~`:305-318` (quociente descartado antes de `partial_fractions` ~`:299-302`); contrato `:62`; golden `algebra_simplify_rational_test.cpp:1092-1106` (**ambos existentes com os mesmos números de linha em `467de06`**) | **`ALG-001`** |
| `SHC-ALG-03.md` | OK (+S3/S5) | recombinação escalar×forma; lacunas trig_reduce menores | `src/algebra/trigonometric.cpp` `recombine_sums` ~`:175` | `ALG-006` (itens trig_reduce) |
| `SHC-ALG-04.md` | OK + **S3** | provedor de identidades via forma-normal exponencial; síntese/folding de argumento n·θ | `src/internal/trig_identities.cpp:783-807`; ablação `ablation_1_collapse.patch` | `ALG-005` |
| `SHC-ALG-05.md` | **S3** | pré-canonicalização (flatten na fronteira) + composição iterativa/fixpoint de candidatas | `trig_identities.cpp:879-881` (guard compara contagem pós-flatten vs args não-flat); `simplify.cpp:~246-260` | `ALG-002` |
| `SHC-ALG-06.md` | **S4** (+S5 drift) | pre-canonicalização Mul flat como pré-condicao explicita da engine | `src/engine/rules.cpp:121-142`; π-table paralela `trig_identities.cpp:134-160` | `ALG-004` |
| `SHC-ALG-07.md` | **S2-candidato** (triagem humana) | arbitragem DEC unica entre rule sets "identidades seguras" e `equivalent()` (incl. `0⁰`) | rule sets × `core/equivalence` D01/D04/F4d/F6e-f; `rules.cpp kMulZero/kReciprocalCancel/kPowZero` | `ALG-003` |

### Ponte de IDs ficha ↔ registro do fragmento
As frentes usam convenções distintas e **nada foi renomeado** (caminhos citados nas fichas permanecem válidos):
shc-lim `SHC-LIM-NN` ⇄ fragmento `SHC-LIM-NN` · shc-int fichas `SHC-INT-NN` (seções de `cards.md`) ⇄
fragmento `INT-NNN` · shc-dif `SHC-DIF-NN` ⇄ `SHC-DIF-NN` · shc-slv `SHC-SLV-NN` ⇄ `SLVF-NNN`
(+ herança `SLVF-HNN`) · shc-alg `SHC-ALG-NN` ⇄ `ALG-NNN` (ver `CARDS_INDEX.md` para cobertura reversa).

## §3 Registro de lacunas por TÉCNICA GERAL AUSENTE (§6 — produto central)

Ordenado por impacto / redução-de-código / risco. Coluna *impacto* considera primeiro a correção de
resultados errados (S1/S2) e depois a amplitude da classe destravada.

| # | Técnica geral ausente | Frente(s) | O que destrava | Impacto | Redução-código | Risco |
|---|---|---|---|---|---|---|
| 1 | **Recuperar o quociente Q(x)** descartado em frações impróprias sob SUCESSO (`apart`) | alg | Toda fração imprópria: hoje publica apenas a parte proper, differindo em exatamente Q(x) (**S1** provado: 0.738095… vs 1.738095… em x=4, diff EXATO = 1 = Q(x), mpmath dps=60). **Flip de golden JÁ IDENTIFICADO**: `frontier_apart_gap_resolvido_des12f` pinna `apart((x²+1)/(x²+x)) == 1/x − 2/(x+1)` como "valores EXATOS" com `reason==nullptr`, mas a decomposição completa é `Q(x)+Σ Kᵢ/(x−rᵢ)` ⇒ em x=2 motor `−1/6` vs original `5/6`, diff EXATO = Q = 1. **A correção DEVE repinar o golden E o contrato `:62` no MESMO lote** (ver §10) | **ALTO** (corrige resultado errado em caminho central) | BAIXA (o quociente já é calculado por `canon_poly_div`) | BAIXO-MÉDIO (muda saída visível; goldens `:1092-1106` + contrato `:62` cristulam o comportamento atual) |
| 2 | **Parâmetro fresco com guarda de captura** nas dobras B/C de `sin(f)=c` (generalizar `fresh_parameter()`) | slv | Classe inteira `sin(k)=0` com incógnita chamada `k`: hoje publica raiz **FALSA** sob `Complete` (**S1**; resíduo `\|sin\| = 0.56021 ≠ 0` dps=60) | **ALTO** (corrige publicação falsa) | BAIXA (a infra `:332` já existe) | BAIXO-MÉDIO (nome de parâmetro visível ao consumidor). Pré-requisito: golden `solve(sin(k)=0,{k})` — hoje inexistente |
| 3 | **Caso-base Symbol em `symbolic_square_root`** + rota paramétrica completa de parciais | int | Família inteira `(Mx+N)/(Ax²+Bx+C)` simbólica (LR-06/07, PQ-01/04/05): discriminante quadrado de símbolo simples cai em ausência embora a forma fechada exista | ALTO (classe larga) | MÉDIA (máquina r± já existe; falta √(E²) sobre átomos com hipótese honesta/nonzero) | BAIXO (oráculo de derivação confirma cada proposta) |
| 4 | **Consumir serie/Taylor como técnico geral de limite** (substitui CPL-08 + CPL-09 por uma regra única) | lim | A02/A17/A18/D03b/D03c, B01/B02/B06/B11 de uma vez; elimina a ASSIMETRIA CPL-08↔CPL-09 (denominador negativo) | ALTO (10+ casos hoje em ausência honesta) | BAIXA-MÉDIA (código já existe — `series.cpp:taylor()/truncate_to_order()` — falta fiação) | MÉDIO (decisão de domínio/ramo) |
| 5 | **Provedor de identidades via forma-normal exponencial** (unificar pythagorean_rule + tabela de sinais + π-table) | alg | Síntese angle-duplo, `2sen²x ≡ 1−cos2x` (hoje FALSE mesmo com a tabela), hiperbólicas; elimina 3 motores paralelos da mesma teoria | ALTO (cobertura didática + remoção de tabelas) | MÉDIA | MÉDIO-ALTO (ramos/domínio exigem arbitragem DEC) |
| 6 | **Substituição simbólica genérica com jacobiano** (framework INT-05/N2) | int (+slv compartilhado) | Weierstrass, racionalizadora u=√x (SR-29/66/67), sec/sech — seções inteiras da tabela real; infra única serve N famílias | MÉDIO-ALTO | ALTA (quando landear) | MÉDIO (canal conditions+substituição; pré-requisito compartilhado com solver/SLD-06) |
| 7 | **Arbitragem única entre rule sets "identidades seguras" e `equivalent()`** (`0·(1/x)→0`, `x·x⁻¹→1`, `0⁰→1`; `0⁰` internamente inconsistente) | alg | Coerência interna transform↔equivalence (**S2-candidato**, requer triagem humana antes de propor patch) | MÉDIO-ALTO (contratual) | BAIXA-MÉDIA | MÉDIO (decisão DEC-09(A) de produto) |
| 8 | **Cadeia sobre `\|u\|` com hipótese `nonzero(u)`** (hoje `same_var` exige igualdade sintática) | dif | `\|2x\|′`, `\|x·y\|′`, `\|x²+1\|′` — formas matematicamente equivalentes hoje em ausência | MÉDIO | BAIXA (cadeia já existe) | BAIXO-MÉDIO (precisa prova/hipótese sobre `u`, não sobre a variável) |
| 9 | **Definidas com avaliação simbólica de F(b)−F(a)** (`integra_definite` exige dobra racional) | int | Toda definida log/trig/√ publicamente indisponível (DFN-03 `∫₁²dx/x`, DFN-05 `∫₀¹√x dx`) | MÉDIO | BAIXA-MÉDIA (canal value-símbolo já existe) | BAIXO — requer engine de limites para convergência (XDO-03 declarado) |
| 10 | **Síntese/folding de argumento n·θ** (`cos2t` etc.) | alg | Identidades textbook duplas; ABL-1 prova que a tabela é o único fornecedor | MÉDIO-ALTO | BAIXA (regra dirigida com gate de custo) | BAIXO-MÉDIO |
| 11 | **Pré-canonicalização + composição iterativa de candidatas** (flatten na fronteira + fixpoint) | alg/engine | `mul` aninhado nunca cancela (RW-T4/5/9 inertes); chains perdidas pelo simplify single-shot (ALG-05/nested-Add + termos-zero) | MÉDIO | BAIXA | MUITO BAIXO |
| 12 | **Catálogo de FnKind completo em derivação** (erf/gamma/floor/sign) | dif | `erf'(x)=2e^{-x²}/√π`, `γ'(x)=γψ`, `d sign(x)=0` em ℝ∖{0} — todos hoje ausência declarada | MÉDIO | BAIXA-MÉDIA (regra por função) | BAIXO |
| 13 | **Fold de potências numéricas concretas** antes da leitura de coeficientes | slv | Remove dependência da forma `operator/` vs `*rational()` (S4: `sin(x/2)` recusa vs `sin(x·(1/2))` Complete(2)) | MÉDIO | BAIXA | BAIXO |
| 14 | **`absorb_factor` recursivo dentro de `Pow(base,-1)` + achatamento de Mul antes do gate** | lim | Decide "publica valor" vs "Unknown" por forma-AST em expressões matematicamente idênticas (S4 de SHC-LIM-01/02) | MÉDIO | BAIXA | BAIXO |
| 15 | **Ordem aplicada a um assento operador** (`D[f(x),(2)]`) | dif | Único caso-base faltante numa técnica que já funciona p/ ordens 2–4 e parciais mistas | BAIXO-MÉDIO | BAIXA | BAIXO |
| 16 | **Prova de range estrutural além do nó Rational** (`\|π\|>1` não provado) | slv | Evita/BranchLimited povoado enganosamente em ℝ; permite recusa nomeada | BAIXO-MÉDIO | BAIXA | BAIXO |
| 17 | **Refusão CPL-10 → rota racional** quando ambos denominadores parseiam em `split_rat` | lim | Código duplicado mantendo resultado idêntico (equivalência já provada em disco) | BAIXO-MÉDIO | BAIXA | BAIXO (pré-requisito: golden cobrindo E01/E02) |
| 18 | **Independência real do oráculo de integrais** contra uma fusão canônica errada (golden dedicado às leis de fusão) | int | Rede de segurança hoje depende da MESMA camada `fold_exact`/`poly_canon` que alimenta as propostas (S4) | BAIXO-MÉDIO (defensivo) | BAIXA | BAIXO |
| 19 | **Canal de motivo no API escalar de diferenciação** (assimetria contra `reject()`/`blocked_at`) | dif | Diagnóstico/usabilidade: distingue "não implementado" de "não aplicável" (S4-candidato, triagem pendente) | BAIXO-MÉDIO | BAIXA | BAIXO |
| 20 | **Normalização canônica approx/Hold → símbolo derivável** antes de `differentiated()` | dif | Ilhas opacas (`Numeric` aproximado, `Hold`, lista→escalar, ±∞) sem caminho de normalização sugerido | BAIXO | BAIXA | BAIXO |

### Leituras transversais (§6)
- **Atalho não é pecado; máscara é.** Em 4 das 5 frentes os ganchos auditados publicaram valores
  CORRETOS nos caminhos que disparam; o dano dominante é **ausência honesta onde a técnica geral
  cobriria** (9 registros S3 em `shortcut_failures.jsonl`). Só dois S1 existem e ambos vêm de
  *descarte silencioso de informação já calculada*: Q(x) em `apart` (alg) e o binding de `k` em
  `trig_solve` (slv).
- **A hipótese "ordem-de-if decide resultado" foi REFUTADA duas vezes** (engine `rules.cpp` e limites);
  a fragilidade real é **shape-dependência** (S4 em SHC-ALG-06, SHC-INT-05, SHC-LIM-01/02), o que
  reposiciona o esforço para pré-canonicalização (#11/#14) em vez de reordenar guards.
- **Duas severidades exigem triagem humana antes de qualquer patch**: `ALG-003` (S2-candidato) e
  `SHC-DIF-04` (S4-candidato). Nenhuma foi promovida unilateralmente nesta missão REPORT-ONLY.

## §4 Severidades (§7)

S1 = resultado errado em caminho central · S2 = violação de contrato (false-complete/false-equivalent) ·
S3 = gap declarado (ausência honesta onde técnico geral cobriria) · S4 = fragilidade/ordem-dependente ·
S5 = cosmético · OK = técnica genérica sound.

## §5 Reprodutibilidade

- Hash base: `467de06`. Builds dedicados dentro de cada worktree `-shc-*` (untracked por construção).
- Patches de ablação NUNCA commitados; registrados como evidência em `docs/audit/fragments/*/ablation_*.patch`.
- Commits deste relatório (quando autorizados): via revisao-redundancia APPROVED → mantenedor-docs, por área concluída.

---

## §8 Anexo A — fragmentos failures consolidados

`failures_{lim,int,dif,slv,alg}.jsonl` consolidados em **`docs/audit/shortcut_failures.jsonl`**.

| Frente | Registros | Severidades |
|---|---|---|
| shc-lim | 5 | S3+S4 · S3 · OK(+S3 menor) · OK · S5 |
| shc-int | 6 | S3 · S5 · S5 · S5 · S4 · OK |
| shc-dif | 10 | S3 ×4 (+S3+S4-candidato) · OK ×4 · BLOQUEADO ×1 |
| shc-slv | 7 | **S1** · S4 · S3 · S5 · S5-info · fixed-verified ×2 |
| shc-alg | 6 | **S1** · S3 · S2-candidato · S4 · S3 · S5 |
| **Total** | **34** | 2×S1 · 1×S2-candidato · 3×S4(+) · 9×S3 · 6×S5(+info) · 6×OK · 2×fixed-verified · 1×BLOQUEADO |

**Formato:** espelha `docs/audit/failures.jsonl` (`id`, `severity`, `area`, `evidence`, `input`,
`engine`, `expected`, `cause_suspect`, `repro`, `note`), com **campo extra `front`** =
`shc-lim|shc-int|shc-dif|shc-slv|shc-alg` indicando a frente de origem. Campos das sementes foram
preservados sem renomear; IDs originais mantidos (ponte ficha↔registro em §2).

```bash
# auditoria do anexo:
python -c "import json,collections;rows=[json.loads(l) for l in open('docs/audit/shortcut_failures.jsonl',encoding='utf-8')];\
print(len(rows), collections.Counter(r['front'] for r in rows));print(collections.Counter(r['severity'] for r in rows))"
```

### Placar global de severidade (cross-frente)
| Severidade | Ocorrências | Onde |
|---|---|---|
| **S1** | 2 | `ALG-001` (Q(x) descartado em frações impróprias) · `SLVF-001` (raiz falsa sob `Complete` p/ incógnita `k`) |
| **S2-candidato** | 1 | `ALG-003` (rule sets vs `equivalent()`; triagem humana) |
| S4 / S4-candidato | 3 + 1 | `INT-005` · `SHC-LIM-01` (junto S3) · `ALG-004` · `SHC-DIF-04` (candidato) |
| S3 | 9 | `INT-001` · `SHC-DIF-01/02/03/05` · `SLVF-003` · `ALG-002`(ficha 05) · `ALG-005` · +contribuições S3 dentro de fichas OK |
| S5 | 6 | `INT-002/003/004` · `SHC-LIM-05` · `SLVF-004` (+`SLVF-005` info) |
| OK / fixed-verified | 6 + 2 | técnicas genéricas sound + heranças SOLV-001/002 corrigidas em `467de06` |

**Zero S1/S2 nas frentes limites e derivadas.** Nas integrais, zero WRONG publicado mesmo sob
sabotagem controlada (MUT-1). Os dois S1 são, nos dois casos, **descarte silencioso de informação
já calculada** — o padrão que a missão procurou nomear.

---

## §9 Lista final de itens BLOQUEADOS / não verificados (nada silencioso)

> **ATUALIZAÇÃO ONDA-2:** os itens #2, #4 e #5 desta tabela foram DESTRATIVADOS nesta onda;
> ver `docs/audit/onda2_addendum.md` (fichas SHC-LIM-06/07, SHC-DIF-11, ALG-007, INT-006,
> SLVF-006/007) e `docs/audit/solver_solution_set_spec.md`. Linhas abaixo preservam o texto
> original com o estado corrente marcado.

Tudo que uma frente NÃO pôde verificar aparece aqui **com motivo concreto** e também na seção
correspondente (§1/§2/§3 ou ficha da frente). Nada foi promovido a evidência.

| # | Item | Frente | Estado | Motivo concreto | Onde está marcado |
|---|---|---|---|---|---|
| 1 | **DER-A12-user-rule-h** (`h(t):=t+1 ⇒ d/dx = 1`) | dif | **BLOQUEADO** | Nó opaco `cfn:h` (regra de usuário): o verificador independente precisaria reimplementar a regra do produto, violando a independência da evidencia. Tentadas referencia exata SymPy, evidencia numerica rotulada e golden externo — todas indisponíveis. **Não conta como falha do produto; sem severidade S1–S5.** | `docs/audit/fragments/dif/cards/SHC-DIF-10_user_rule_BLOQUEADO.md`; `failures_dif.jsonl` id `SHC-DIF-10`; `verify_out.txt`; `shortcut_failures.jsonl` |
| 2 | **DER-G6-abs-x-nonzero**, **DER-G9-abs-x-times-x** | dif | ~~SKIP~~ → **RESOLVIDO (ONDA-2)** | Verificador independente não tem catálogo para o nó nativo `Sign`. **Onda-2:** cópia estendida (`tools/audit/shcw2/verify_diff_w2.py`: catálogo Sign por ramificação + no-ditio em 0 + selftest anti-mudez) ⇒ ambos `verificado` (exact-evidence sympy). Lacuna S3 do PRODUTO (Sign fora do catálogo FnKind) permanece. | `docs/audit/onda2_addendum.md` SHC-DIF-11; registro `SHC-DIF-11` |
| 3 | **DER-E7-approx-leaf**, **DER-G10-derivative-of-operator** | dif | SKIP intencional | Son somente-registro por design do próprio probe (`expect:'record'` / canal operador observacional); não há claim a verificar. | `verify_results.jsonl`; ficha `SHC-DIF-05` |
| 4 | **A13 `sin(a·x)/x@0=a`**, **A16 `(1+z/x)^x@0` indeterminada**, **B02 `(e^{ax}−e^{bx})/x@0=a−b`**, **B09 `(e^{ax}−1)/x@0=a`** (4 casos paramétricos) | lim | ~~BLOQUEADO-pendente~~ → **RESOLVIDO-GANHAVAMENTE (ONDA-2)** | Instanciação em racionais concretos + referencia exata sympy.limit: A13/B09 publicam `a` SIMBÓLICO sem hipóteses e EXATO instanciado ⇒ **verificado**; B02/A16 permanecem `unknown` mesmo instanciados ⇒ reclassificados para **AUSÊNCIA-LACUNA** (forma fechada existe: a−b; 1 em 0+ p/ z>0). Rota ASSUMPTIONS exercitada: API aceita `positive(a)` porém `limit` NÃO consome Assumptions (grep @467de06; gap nomeado **G-HYP-LIM**, candidacy decisão). | `docs/audit/onda2_addendum.md` SHC-LIM-06; registro `SHC-LIM-06` |
| 5 | **29 de 63 casos** em `verify_slv.py` → `SKIP-sem-spec` | slv | ~~SKIP~~ → **RESOLVIDO-VIA-SPEC (ONDA-2)** | Spec pública producida como artefato de auditoria: `docs/audit/solver_solution_set_spec.md` (contrato T1–T14 por forma + classificação MC/LR + file:line @467de06). Enumeração reconstruída de 27 casos re-executada: 14 VERIFICADO, 2 PROVEN-EMPTY corretos, 2 RAIZ-FALSA (SLVF-006), LRs classificados. Caveat: lista ORIGINAL dos 29 perdida com os worktrees `.szwork` (coabitação); spec classifica por FORMA. | `docs/audit/solver_solution_set_spec.md`; registro `SLVF-007` |
| 6 | Corrida original `verify_diff.py` → `verify_out.txt`/`vdbg_out.txt` (0 bytes, RC=124) | dif | **Superado** (não bloqueante) | Causa-raiz confirmada (§2 do `report.md` da frente): re-wrap de stdout no import + ausência de teto por caso (1 caso preso: `DER-F3-order4-exp(3x)`). Substituído por `run_verify.py` (subprocesso/caso, timeout duro 20 s, log incremental). O erro tipográfico `line_buffered=` **não foi encontrado** no arquivo gravado. | `docs/audit/fragments/dif/report.md` §2; artefatos antigos preservados |
| 7 | Triagem humana pendente: `ALG-003` (S2-candidato) e `SHC-DIF-04` (S4-candidato) | alg, dif | PENDENTE (não-bloqueado) | Classificação exige decisão de contrato/product-owner; nesta missão REPORT-ONLY nenhuma foi promovida unilateralmente a S2/S4 definitivo. | `shortcut_failures.jsonl`; fichas `SHC-ALG-07.md`, `SHC-DIF-04_aridade_canal_motivo.md` |

**Frentes sem nenhum item bloqueado:** shc-int e shc-alg (declarado nos respectivos
`RESUMO_EXECUTIVO.md`/`report.md`).
---

## §10 Handoff do próximo ciclo — golden que passa SÓ por causa de um atalho

**Procedência:** entrada registrada por outra frente (`docs/tests/coverage_map.md` §5) e
**re-verificada aqui por leitura direta + re-do da álgebra**. Nada deste §10 foi escrito em
`tests/**`, `tools/**` ou `docs/tests/**` (escopo de coabitação do outro agente); esta auditoria
continuou REPORT-ONLY.

### 10.1 Golden flip confirmado (ALG-001 / BUG-14, S1 — técnica geral §3 #1)

| Item | Estado verificado nesta missão |
|---|---|
| Golden | `frontier_apart_gap_resolvido_des12f`, `tests/modules/algebra_simplify_rational_test.cpp:1092-1106` (**existe em `467de06` com os mesmos números de linha**; chamador em `:1151`) |
| O que pinna | `apart((x²+1)/(x²+x)) == 1/x − 2/(x+1)` via `check_dump(...add(pow(x,-1),mul(-2,pow(add(1,x),-1)))...)` + `check_pointwise` contra `ref = 1/x − 2/(x+1)` nas amostras x=2, x=−3, x=½, com `apart_ok.reason == nullptr` (SUCESSO) |
| Álgebra refeita (independente) | `(x²+1)/(x²+x) = Q + (1−x)/(x(x+1))` com **Q = 1**; `(1−x)/(x(x+1)) = 1/x − 2/(x+1)` ⇒ completo = `1 + 1/x − 2/(x+1)`. Em x=2: motor `−1/6`, original `5/6`, **diff EXATO = 1 = Q** ✓ confere com shc-alg (mpmath dps=60) |
| Contrato correlato | `docs/reference/contrato_des12_identidade_vs_ausencia.md:62` — a linha da API `apart` declara "GAP ANTIGO RESOLVIDO E PINADO … `apart((x²+1)/(x²+x))` agora DECOMPÕE (`1/x − 2/(x+1)` exato)" (**também presente em `467de06`**) |
| Anti-regressão viva | `ALGN-R02` em `tests/data/net_algebra.jsonl` com `"known_defect":"ALG-001"` e nota "caso do golden docs: Q=1 omitido" (medição ao vivo é atribuída à frente de rede; aqui confirmo apenas que o registro existe e referencia o mesmo par de valores) |
| **Consequência prática** | Corrigir Q(x) **quebra este teste por design**. O repino do golden + do contrato `:62` deve ir **no MESMO lote** da correção do motor, caso contrário a rede de testes passa a *cristalizar* o defect em vez de detectá-lo — exatamente o padrão que esta auditoria nomeou (§6). |

### 10.2 Ausência de segundo golden flip (confirmada por varredura dirigida)

- **SLVF-001 / BUG-13 (S1, trig mono/afim):** os goldens de `solver_solve_test.cpp:635` e `:895`
  pinam formas com `k` livre em contextos onde a incógnita é `x`; `:991` usa parâmetro **fresco**
  (`symbol("L")`) com guarda — caminho sound do sub-lote D (`fixed-verified`). Nenhum golden
  exercita mono/afim com unknown `== 'k'` ⇒ **nenhum depende do atalho**. Leitura confirmada
  localmente nas três linhas citadas.
- **ALG-003 / BUG-15 (S2-candidato):** nenhum teste de módulo publica `0*(1/x)→0`, `x*x⁻¹→1` ou
  `0⁰→1` como sucesso (`engine_rewriting_test.cpp:197` pinna apenas `0*x→0`, que é sound) ⇒ nada a
  repinar hoje; a classificação continua **pendente de triagem humana** (§9 item 7).

### 10.3 Watch-items S4 (não-flip hoje, fragilidade amanhã) → mapeados para §3

| Forma que cristalizaria um golden se pinada hoje | Técnica geral ausente correspondente |
|---|---|
| `sin(x/2)` vs `sin(x·½)` (recusa vs Complete(2)) | §3 **#13** — fold de potências numéricas concretas antes da leitura de coeficientes |
| decide-limit por forma-AST (denominador agrupado / Mul aninhado) | §3 **#14** — `absorb_factor` recursivo dentro de `Pow(base,-1)` + achatamento de Mul |
| oráculo de integrais compartilhando `fold_exact` com a proposta | §3 **#18** — independência real do oráculo (golden dedicado às leis de fusão) |

Regra registrada para o ciclo seguinte: **antes de pinar um golden sobre qualquer uma dessas formas,
verificar se ele não está fixando um atalho** — se estiver, o golden deve nascer junto com a técnica
geral, não antes dela.

### 10.4 Itens bloqueados da OUTRA frente (ownership preservado — nada silencioso, nada fundido)

Os bloqueios listados em `docs/tests/coverage_map.md` §6 pertencem à frente de rede de testes e
**não** são itens desta auditoria; ficam registrados lá para não sumirem:
`BLOQUEADO-POR-COABITAÇÃO` (registro de `net_external_verify` no ctest exige mover
`find_program(BASH_EXECUTABLE bash)` em `CMakeLists.txt` ~`:252`, arquivo do dono da suíte) e
`BLOQUEADO` de escopo (correção do golden `frontier_apart_gap_resolvido_des12f`, fora do escopo de
escrita daquela frente). A lista de bloqueados **desta** auditoria permanece em **§9**.
