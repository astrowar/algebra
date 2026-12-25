> **Status (revisão 2026-12-25, HEAD `32b52bad`):** o catálogo canônico proposto foi implementado (`src/internal/fn_catalog.*`, dono único dos dados); as referências `file:line` abaixo são snapshot da varredura em `aad797f` e podem ter drifted — use o catálogo atual como fonte, este documento como registro da decisão COB-09.

# Inventário de pontos de especialização por família transcendental

> **Documento canônico e durável** pedido pelo dono: "adicionar ou remover uma função
> especial deve tornar-se trivial — uma entrada de tabela — em vez de uma busca por todo
> o código". Este mapa localiza TODOS os pontos onde a lógica é especializada por
> família (`FnKind::*`) / forma-casada, com evidência `file:line` verificada, schema
> candidato da tabela futura, blast-radius medido e ordem de migração.
>
> - **Base**: HEAD `aad797f` (branch v2), varredura independente desta data. Toda linha
>   citada foi lida/grepada na árvore atual; divergências entre HEAD e working tree estão
>   marcadas `[WORKTREE]`.
> - **READ-ONLY**: nada aqui implementa mudança; quem refatora decide. O agente
>   `generaliza-transcendentes` está ativo e já moveu o ponto LIM-* (§9 deste doc).
> - **Coabitação/contagens**: ver §0 (régua) — explica as diferenças aparentes entre
>   contagens de outros documentos/agente (215 vs 314 etc.).

---

## 0. Régua de contagem (reproduzível)

Três réguas distintas circulam no repo; esta doc usa as três explicitamente:

| Régua | Comando | Medido |
|---|---|---|
| R1 — linhas-caso das 8 famílias transcendenciais | `grep -rE "FnKind::(Sin\|Cos\|Tan\|Exp\|Log\|Sinh\|Cosh\|Tanh)" src/ \| wc -l` | **215** |
| R2 — TODAS as linhas `FnKind::` em src/ | `grep -rn "FnKind::" src/ \| wc -l` | **314** |
| R3 — chamadas diretas cmath | `grep -rEn "std::(sin\|cos\|tan\|asin\|acos\|atan\|sinh\|cosh\|tanh\|exp\|log\|tgamma\|erf\|floor\|fabs)\(" src/ --include=*.cpp \| wc -l` | **33** (em 2 arquivos: `algebra/structural.cpp`, `numeric/num_detail.cpp`) |

R1 conta apenas ocorrências que casam um dos 8 nomes de família; R2 inclui `Ev*`
(relacionais), `BigO`, `Abs/Floor/Sign/Gamma/Erf` e por isso é maior. Exemplos de
divergência explicada: `internal/trig_identities.cpp` = 47 (R1) vs 55 (R2);
`core/expression.cpp` = 16 (R1) vs 51 (R2). Nenhum dos números compete com o outro —
este doc reporta por arquivo nas duas réguas (§1). A régua R3 confirma que as chamadas
cmath ficam concentradas em exatamente 2 arquivos (dispatch numérico), fora do escopo
catalogável exceto pela política de domínio (§2.13).

Arquivos sob `src/` com qualquer `FnKind::`: **21**; com família transcendental (R1):
**15**. `FnKind::Sin` (proxy de "uma família qualquer") aparece em **30 arquivos** do
repo inteiro (`grep -rl "FnKind::Sin\b" src/ tests/ examples/ include/ | wc -l`):
14 em `src/`, 15 em `tests/`, 1 em `examples/api_tour.cpp`. Essa é a métrica crua do
blast-radius (§3).

Verificado como SEM especialização transcendental (não precisam entrar no catálogo):
`engine/patterns.cpp` (zero ocorrências), `numeric/ode.cpp` (só `EvEqual` :92/:127),
`linalg/solve.cpp` (só `EvEqual` :169), `calculus/series.cpp` (só `BigO` :156/:175/:247/:252),
`algebra/simplify.cpp` (só `Abs` :98), `core/nodes.cpp` (fábricas relacionais + colisão de
nome :109).

---

## 1. Tabela-resumo

Classificação: `CATÁLOGO` = dado relacional puro virável entrada de tabela ·
`HÍBRIDO` = tem dado catalogável E lógica específica · `LEGÍTIMO` = fronteira/avaliação,
fora · `ATALHO-MASCARANTE` = caso estreito que esconde técnica geral (ficha SHC).
Contagem = nº de pontos documentados neste doc (§2), não ocorrências grep.

| Arquivo | Pontos | Dominante | Blast radius típico ao adicionar função |
|---|---|---|---|
| `core/expression.cpp` (+ `expression.hpp`) | 3 | LEGÍTIMO | enum + nome + fábrica: obrigatório, aditivo |
| `algebra/trigonometric.cpp` | 6 | HÍBRIDO/CATÁLOGO | gate + 3 dispatch + reconstrução no mesmo arquivo |
| `internal/trig_identities.cpp` | 8 | CATÁLOGO/HÍBRIDO | ~10 blocos de identidade; consome `equivalence` |
| `calculus/integrate.cpp` | 6 | CATÁLOGO | primitiva + frame de redução + semente IBP + pólos |
| `calculus/integ_detail.cpp` | 3 | HÍBRIDO | fonte-de-polo + rank liate + emissores |
| `calculus/integ_trigpow.cpp` | 4 | HÍBRIDO | pares produto-soma + gates peelable |
| `calculus/diff_detail.cpp` | 1 | CATÁLOGO | 1 switch = toda a derivação simbólica |
| `calculus/calc_detail.cpp` | 2 | HÍBRIDO | fusão de expoentes Exp |
| `calculus/integ_closure.cpp` | 1 | CATÁLOGO | gate de superfície |
| `calculus/limit_detail.cpp` | 2 | ATALHO-MASCARANTE | em refactoramento agora (§9) |
| `numeric/num_detail.cpp` | 2 | CATÁLOGO/LEGÍTIMO | pontos notáveis + dispatch cmath |
| `algebra/structural.cpp` | 2 | HÍBRIDO/LEGÍTIMO | fold exato + política de domínio |
| `engine/rules.cpp` | 2 | CATÁLOGO | instâncias de regra quase-tabelares hoje |
| `solver/trig_solve.cpp` | 5 | HÍBRIDO | geradores + período + cadeia if por família |
| `solver/solve.cpp` | 2 | CATÁLOGO | gate de pertinência trig |
| `core/format.cpp` | 1 | LEGÍTIMO | impressão genérica via `fn_kind_name` |

Total: **48 pontos** catalogados, cobrindo **100%** das ocorrências R1 em `src/`
(conferido arquivo-a-arquivo contra o scan R1; nenhum arquivo com ocorrência R1 ficou
sem entrada — inclusive os módulos que o briefing pedira para procurar: linalg, engine/
patterns, numeric/ode/optimize, algebra/polynomial/rational vieram limpos, §0).

---

## 2. Pontos detalhados (por módulo)

Formato de cada ponto: `file:line` — assinatura/bloco → **decide** → classificação →
**dado catalogável** → risco. IDs `TRA-nn` são âncoras estáveis para citação externa.

### 2.1 Borda textual e superfície pública (LEGÍTIMO, mas conta no blast radius)

**TRA-01** `include/symmath/core/expression.hpp:59-71` — `enum class FnKind { None, Sin, Cos, Tan, ArcSin, …, BigO }` → decide **quais funções existem**. `LEGÍTIMO` (superfície); adição de membro é o passo-zero obrigatório de qualquer função nova.

**TRA-02** `include/symmath/core/expression.hpp:283-299` — fábricas `SYMMATH_API Expression sin/cos/tan/exp/log/gamma/sinh/cosh/tanh/arcsin/arccos/arctan(...)` → decide a **API pública por função**. `LEGÍTIMO`; política da casa: cabeçalhos só recebem ADIÇÕES (`docs/mission_rules.md`, autorização `8e41c35`).

**TRA-03** `src/core/expression.cpp:62-88` (`fn_kind_name` switch), `:91-100` (`catalog_fn_names`, derivada do mesmo switch), `:102-118` (`fn_kind_of`, cadeia `if` nome→kind) → decide **texto↔kind**. `LEGÍTIMO` confirmado pelo dono (fronteira textual, não lógica por família). Consumidores: `format.cpp:62`, trace `diff_detail.cpp:228/:233`, parser externo.

### 2.2 `algebra/trigonometric.cpp` (38 ocorrências R1)

**TRA-04** `:82-83` — `const bool supported = kind == Sin || Cos || Tan || Sinh || Cosh || Tanh` → decide **quem é da família trig** na porta de expansão. `CATÁLOGO` puro (predicado de pertinência). Idêntico semântico duplicado em `trig_family()` `:388-395` — dois gates iguais no MESMO arquivo são o primeiro candidato a fundir.

**TRA-05** `:60-74` (switch dentro de soma-de-ângulos; tan tratado à parte em `:49`) → decide as **fórmulas de adição** sen(a+b)/cos(a+b)/sinh/cosh, incluindo o padrão "alternante" por espécie (sinal − no segundo termo de cos-soma e sinh). `HÍBRIDO`: dado = padrão alternante por família (espécie circular×hiperbólica × paridade); lógica = montagem do termo.

**TRA-06** `:121-143` `half_angle_power` — switch `:128-133` mapeia `{Sin→(Cos,−1), Cos→(Cos,+1), Sinh→(Cosh,−1), Cosh→(Cosh,+1)}` (par interno + sinal do ângulo-duplo) e `:137-140` trata a **ordem do somando só para Sinh** (`core+(−1)` vs `(1)+sign·core`). `HÍBRIDO`: dado = tripla (função-interna, sinal, ordem-canônica-do-termo) por kind; a exceção de ordem de Sinh é dado também (campo `term_order`), não lógica.

**TRA-07** `:184-217` — `exp_pair(angle, alternating)` + `euler_form(:193)` + `tangent_euler(:200)` + dispatch `exponential_conversion` switch `:210-217` → decide a **forma de Euler por família**: Sen/Cos via `i·x`, Sinh/Cosh via `(e^±x)/2`, Tan via quociente, Tanh via razão. `HÍBRIDO`: dado = flags (circular?, alternante?, é-quociente?); lógica = aritmética das metades/quocientes (compartilhada).

**TRA-08** `:344-352` `assemble_trig` — reconstrução inversa: exige coeficiente exactly ½ e consistência `inverted_i == (circular && alternating)`; escolhe Sen/Cos/Sinh/Cosh pelo par de flags. `HÍBRIDO`: as regras de consistência são dados; o espelhamento de TRA-07 é a mesma tabela nos dois sentidos.

**TRA-09** `:388-395` `trig_family(kind)` — duplicata literal do gate TRA-04. `CATÁLOGO`. Nota: o comentário `:375-386` declara que portas de identidade NÃO pertencem a este módulo (drift evitado) — manter essa separação no catálogo.

### 2.3 `internal/trig_identities.cpp` (55 ocorrências totais / 47 R1; 891 linhas)

Módulo DONO das identidades, consumido por `core/equivalence.cpp:46-51`
(`transcendental_equivalence` → `has_identity_surface` + `trig_id_equal`). Blocos:

**TRA-10** `:35-45` `covered_kind` — conjunto coberto pelo motor de identidades (11 kinds: 9 trig/hiperbólicas/arcos + Exp + Log; corrigido pós-migração, pinado no teste CAT-SET-04). `CATÁLOGO` (membership). Duplica semanticamente gates de TRA-04/TRA-16 sem ser o mesmo conjunto — hoje há **três noções diferentes de "família"** (trig6 ⊂ identities11 ⊃ solver3), todas hardcoded.

**TRA-11** `:64-80` `special_value_rule` (switch `:67`) — pontos notáveis incondicionais: f(0)=0 para odd, f(0)=1 para Cos/Cosh/Exp, log(1)=0, log(e)=1. `CATÁLOGO` puro (mesma tabela reaparece em `num_detail.cpp:13-26`, TRA-43 — dois donos do mesmo dado). Nota pós-migração: a fusão (e2cb2a3) moveu só os dados de zero/um ao catálogo (`at_zero`/`log_at_one`); **log(e)=1 permanece LOCAL** em trig_identities por não ser dado de zero (decisão registrada no commit).

**TRA-12** `:134-160` `pi_special_value_rule` — tabela estrutural de valores especiais em múltiplos racionais de π: **já é tabela** (`marks[]`/`table[]` por Sin/Cos/Tan, período tan=1π senão 2π em `:140`). `CATÁLOGO` — o template do futuro schema generalizado existe dentro deste arquivo.

**TRA-13** `:162-170` `inverse_rule` + `:172-192` `hyperbolic_exp_rule` (sen/cosh em eˣ) + `:194-207` `pythagorean_rule` (Cos→1−Sen², Cosh→1+Sinh², Tanh→1−Cosh⁻²) + `:212-217` `tangent_quotient_rule` (tan≡sen/cos). `CATÁLOGO` (identidades = relação nomeada entre kinds/funções): parceiro-relacional, expressão-espelho e sinais são todos campos de tabela.

**TRA-14** `:289-316` `inverse_composition_rule` (switch `:296`) + `:318-380` `conditional_rule` (switch `:321`) — composição f(f⁻¹(x))=x sob hipótese deDomínio (bounded [−1,1] para arcos; arg≥0 para log…). `HÍBRIDO`: dado = par (f, f⁻¹) + política de domínio por kind; lógica = coleta da hypothesis (`bound_between`).

**TRA-15** `:628-648` `exp_product_rule` + `:650-658` `exp_power_rule` — leis exp^a·exp^b e (exp)^k. `CATÁLOGO` (leis exponenciais por base;hoje só Exp — a tabela futura natural generaliza para "qualquer exponential-base").

**TRA-16** `:783-837` — `collapse_circular`/`SquaredPair`: array `combos[]` `:821-824` JÁ lista os pares {Sin,Cos},{Cos,Sin},{Cosh,Sinh},{Sinh,Cosh}, mas `:834-835` recalcula `circular`/`lhs_is_primary` com `==` por kind em vez de ler da tabela. `CATÁLOGO` com resíduo de lógica (sinais do collapse). ⚠️ Aqui vive a frente-2 declarada do `generaliza-transcendentes` — ver §9. **MUDA-CASAMENTO em risco**: a precedência entre regras deste módulo determina quais expressões casam em `equivalent()`.

### 2.4 `calculus/integrate.cpp` (20 ocorrências totais)

**TRA-17** `:97-109` `elementary_primitive(FnKind, arg)` — switch: ∫sen=−cos, ∫cos=sen, ∫tan=−log(cos), ∫exp=exp, ∫sinh=cosh, ∫cosh=sinh, ∫tanh=log(cosh); default = ausência. `CATÁLOGO` PURO — é literalmente uma linha de tabela de integrais por kind. Consumidores `:468` e `:855`.

**TRA-18** `:202-212` `row_sech_squared` — `kind ∈ {Cos, Cosh} ∧ power = −2` ⇒ emite `Tan`/`Tanh` (flags `circular/hyperbolic` em `:206-207`). `HÍBRIDO`: dado = mapa (kind, potência-livre) → antiderivada; lógica = matching da forma.

**TRA-19** `:681-690` `ibp_seed_node` — predicado interno: kinds elegíveis a semente de partes (Log, ArcTan, ArcSin, ArcCos) ± potência inteira positiva. `CATÁLOGO` (elegibilidade + intervalo de expoente por kind).

**TRA-20** `:992-1011` `reduction_frame` — **o exemplo-canônico do anti-padrão citado pelo dono**: switch `:1003-1009` decide por kind {parceiro (Sin↔Cos, Sinh↔Cosh), `first_sign`(=−1 só Sen), `tail_sign`(=−1 só Sinh)}; consumidor `row_power_reduction` `:1014` (invocado `:844`) aplica a recorrência ∫fⁿ mecánicamente. `HÍBRIDO` quase-totalmente CATÁLOGO: os 3 campos do frame são dados relacionais; a recorrência em si é técnica genérica já escrita uma vez. Migrar = trocar o switch por lookup no catálogo. Confirmado como plano declarado do agente coabitante (§9).

**TRA-21** `:1062-1073` `sqrt_log_form` + `:1077-1099` `sqrt_standard_form` — ∫dx/√Q emite `Log` (a>0) ou `ArcSin` (a<0) conforme o sinal do radicando-leading (`:1098`). `HÍBRIDO`: a escolha Log/ArcSin é ramificação de método, não relação entre funções — o par (a>0→Log, a<0→ArcSin) é convenção de linha da tabela G&R, candidate fraco.

**TRA-22** `:1315-1325` `pole_collides_with_bound` — `:1319`: `Log` sobre base identicamente zero ⇒ pólo na borda (política deDomínio de Log como guard de integral imprópria). `CATÁLOGO` (campo `pole_source` por kind; cf. pole source em TRA-23).

### 2.5 `calculus/integ_detail.cpp` (21 ocorrências totais)

**TRA-23** `:694-714` `restricted_pole_source(node, reciprocal)` — switch `:697`: Tan→zeros de Cos (recíproco→zeros de Sin, fix DEC-11A), Log→u=0, Sin/Cos/Sinh→recíproco-only. `HÍBRIDO`: dado = fonte-de-polo por kind (direto/recíproco); lógica = o truque tan-recíproco≡cot (é relação sen↔sin.catalogável). Consumidores `:753/:756`.

**TRA-24** `:935-958` `liate_rank` — switch `:944-955` classifica kind em classe-liate: Log / InverseTrig(Arc…) / Trig(Sen…Tanh) / Exponential(Exp). `CATÁLOGO` puro (rótulo/classe por kind — alimenta ordenação de planos de integração).

**TRA-25** Emissores de linha: `:514` (arco-tangente em integral racional×raiz), `:837` (Log de quadrática), `:1120` (Log de razão PV). Não são relações entre funções — são **linhas da tabela de integrais** (G&R). Classificação: fora do catálogo relacional (ficam como métodos); registrar aqui para completude e para que ninguém as conte como "especialização removable".

### 2.6 `calculus/integ_trigpow.cpp` (21 ocorrências R1)

**TRA-26** `:34-39` — tanh²≡1−cosh⁻²; tan²≡cos⁻²−1. `CATÁLOGO` (identidade de potência-par; ecoa TRA-06/TRA-13 — mesmo dado em 3 lugares).

**TRA-27** `:52-59` — cos²=(1+cos2t)/2; sinh²=(cosh2t−1)/2 (cadeia `if` por kind). `CATÁLOGO` (mesmo triângulo de TRA-06).

**TRA-28** `:78-79` `peelable` + `:118` gate de pares — conjuntos {Sin,Cos,Sinh,Cosh}. `CATÁLOGO` (membership de potências-redutíveis).

**TRA-29** `:130-138` produto-soma — pares (Cos,Cos)/(Sin,Sin) com sinal derivado dos kinds (`sign_second = kinds[0]==Sin ? −1 : 1`; flip likewise); `:176-183` hiperbólicos→exp. `HÍBRIDO`: dado = tabela de pares→identidade; lógica = assembly.

### 2.7 `calculus/diff_detail.cpp` (13 totais) — O CATÁLOGO DE DERIVADAS

**TRA-30** `:267-281` — `switch (expression.fn_kind())`: d(sen u)=cos u·u′, d(cos u)=−sen u·u′, d(tan u)=cos⁻²u·u′, arcos com inv_sqrt/recíproco(1+u²), sinh/cosh trocados, tanh=cosh⁻²u·u′, exp, log=1/u; Abs→rota própria `diff_abs`; default = ausência. `CATÁLOGO` PURO: cada case é um **template derivacional** (função-resultado + sinal + fator) aplicado à cadeia `inner`. É o único lugar da derivação simbólica; uma função nova sem case aqui simplesmente não deriva. O campo "derivative" do schema (§5) nasce daqui. Consumidor do resultado: `fn_rule_result` `:222` (canonização/oráculo).

### 2.8 `calculus/calc_detail.cpp` (4 ocorrências)

**TRA-31** `:212-224` `exponential_node_of` — reconhece nó Exp normalizado (eᵗ e (eᵗ)^k). **TRA-32** `:236-265` `merge_exponent`/`merge_exp_factors` — funde eᵃ·eᵇ=e^{a+b} entre fatores do mesmo produto (`:261` reconstrói `make_fn(FnKind::Exp,…)`). `HÍBRIDO`: é uma LEI algébrica de UMA família (Exp) codificada à mão; no schema vira capability `merges_exponents` consultável, evitando que outras bases ganhem fusão implícita por acidente.

### 2.9 `calculus/integ_closure.cpp` (3 ocorrências)

**TRA-33** `:41-53` `has_exp_family` — gate barato {Exp,Sin,Cos,Tan,Sinh,Cosh,Tanh} (gate usado `:224`). `CATÁLOGO` (detecção de superfície; quarta noção de "família" do repo — ver TRA-10).

### 2.10 `calculus/limit_detail.cpp` — ATALHO-MASCARANTE, EM REFACTORAMENTO AGORA

**TRA-34** `:508` `squeeze_sin_linear` (HEAD) — regra CPL-08: sen(coef·x)/(b·x) → coef/b via "sen(u)/u→1" como CASO ESTREITO, sem técnica geral por trás na base auditada. `ATALHO-MASCARANTE` — ficha **SHC-LIM-01** (`docs/audit/shortcut_masking_report.md`; base auditada `467de06`). Chamador na cadeia principal: HEAD `:810` → `[WORKTREE]` `:873` (deslocado pela inserção GLD-01 não-commitada).

**TRA-35** `:618` `squeeze_exp_principal` (HEAD) — regra CPL-09: (s·e^{cu·x}+S)/(dv·x), s+S=0 → s·cu/dv por fator-principal de Taylor de exp. `ATALHO-MASCARANTE` — ficha **SHC-LIM-02**. Chamador HEAD `:820` → `[WORKTREE]` `:883`.

Estado atual (verificado dia da varredura): o agente `generaliza-transcendentes` TEM na working tree (não-commitada em `aad797f`) a técnica geral **[GLD-01]** `leading_term`/`leading_quotient_limit` (`:769-~905 [WORKTREE]`), série+termo-líder via o próprio oráculo `differentiate()+eval_at` (contrato idêntico a `series.cpp::derivative_terms`), subsumindo CPL-08/09; os ganchos permanecem como fast-path estructural para coeficientes simbólicos (decisão registrada no comentário `:775-785 [WORKTREE]`). Este doc NÃO re-verificou a ablação dele; quem consumir este inventário deve tratar TRA-34/35 como "revalidado-em-refactoramento" e ler o comentário no código antes de decidir qualquer coisa sobre estes dois pontos.

### 2.11 `engine/rules.cpp` (7 totais)

**TRA-36** `:183-191` `trig_zero_rule(kind, result, id)` + `:202-210` `special_zero_rule` — mecânica JÁ paramétrica (closure sobre kind/result). Resíduo de especialização: `:206` `anchor = kind == FnKind::Log ? integer_literal(args[0],1) : is_zero(args[0])` — o ponto-âncora (0 vs 1) é hardcoded por kind. `CATÁLOGO`: entrada (kind, âncora, resultado, id) cobre os 6 cases existentes sem ifs. Instâncias: `trigonometric_rules()` `:274-278` e `special_function_rules()` `:282-286`. ⚠️ `MUDA-CASAMENTO` possível: a ORDEM de `RuleSet` decide qual regra vence (auditoria COB-07 lista "ordem-de-if rules.cpp" como种子 SHC); qualquer fusão deve preservar a ordem atual byte-comportamental.

### 2.12 `solver/trig_solve.cpp` (14 ocorrências) + `solver/solve.cpp`

**TRA-37** `:232-243` `base_angles(kind,…)` — geradores por família: Sin→{arcsin(c)+shift, π−arc+shift}; Cos→{arc−shift pair}; Tan→gerador único (período π pinado). `HÍBRIDO`: dado = gerador + período + política de alcance por kind; lógica = montagem doReplacement (compartilhada).

**TRA-38** `:261-266` `family_stage` — strings de stage "solve/{sin,cos,tan}_family" por kind. `CATÁLOGO` puro; ⚠️ essas strings aparecem em goldens/tests — renomear é observável (`MUDA-CASAMENTO` em formato de saída).

**TRA-39** `:271-291` `trig_mono_folder` — dobra mono-termo: período 2π (Sin/Cos) vs π (Tan, `:285`), checagem |c|≤1 só quando kind≠Tan (`:278`, tan sobrejetivo em ℝ). `HÍBRIDO`: dado = período + surjetividade + range-policy por kind; lógica = split/gating genéricos.

**TRA-40** `:435-439` `zeros_numerator` — ângulo-base dos zeros: Cos⇒π/2+πk, Sin⇒πk (default cai em Sin p/ Tan). `CATÁLOGO` (base-angle de zeros por kind). Completude publicada em `:445-450` (nota textual — ouro do contrato DEC-S1=A).

**TRA-41** `:483-491` — cadeia `trig_family_solution`: ENUMERA explicitly as famílias tentadas em ordem fixa (mono Sin, Cos, Tan → affine Sin, Cos → zeros Sin, Cos). Adicionar família = acrescentar 2-6 linhas AQUI. `CATÁLOGO`-driver: a cadeia deveria iterar o catálogo na ordem declarada. Este é o ponto de blast-radius mais literal do solver.

**TRA-42** `solver/solve.cpp:514-520` `principal_trig_of` — quais kinds contam como termo-principal trig em equação ambígua ({Sin,Cos,Tan}); gate do desvio para o solver trig `:539-542`. `CATÁLOGO` (membership; terceira noção de trig-family, restrita às cíclicas).

### 2.13 Numérica e fold (dispatch Legítimo; política e tabelas Catalogáveis)

**TRA-43** `numeric/num_detail.cpp:13-26` `fn_notable_value` — pontos notáveis EXATOS em 0/1 (sen(0)=0…, cos(0)=1…, log(1)=0; comentário registra arccos(0)=π/2 como ausência honesta). `CATÁLOGO` puro — duplica TRA-11; dois donos do mesmo dado hoje.

**TRA-44** `numeric/num_detail.cpp:74-91` `fn_double` — dispatch kind→cmath (inclui Gamma/Erf; guard log>0). `LEGÍTIMO` quanto às chamadas (avaliação numérica legítima, régua R3); MAS note: é o ÚNICO lugar que avalia Gamma/Erf — a assimetria prova o custo da especialização espalhada (Gamma/Erf existem no enum e avaliam numericamente, mas não têm derivada/integral/identidades: gaps silenciosos, `default:nullopt` em todo switch). O dispatch em si vira tabela kind→callback no schema (§5).

**TRA-45** `algebra/structural.cpp:404-428` `fold_fn_trans` — política deDomínio ANTES do cálculo: log≤0 ⇒ ausência (`:407`), |arg|>1 para ArcSin/ArcCos ⇒ ausência (`:408-409`), não-finito ⇒ ausência; depois dispatch cmath `:412-424` (comment default: "Gamma/Erf… GAP adiado"). `HÍBRIDO`: restrição-de-domínio por kind é dado catalogável (campo `domain_policy`); o dispatch cmath é legítimo. **Atenção MUDA-CASAMENTO**: mover a checação deDomínio para dentro de dados exige provar que a ordem (domínio-check antes/depois do cálculo) não muda QUAL expressão folda — hoje o retorno é `Expression()` nulo vs ausente; manter fail-closed.

**TRA-46** `algebra/structural.cpp:383-399` `fold_fn_exact` — Sign/Abs/Floor exatos em Racional. `LEGÍTIMO`/fora: não transcendental, sem relação entre famílias.

### 2.14 Saída

**TRA-47** `core/format.cpp:58-66` — impressão de nó Fn via `fn_kind_name` (genérica, custom-function-aware). `LEGÍTIMO`: sair automática se TRA-01..03 existirem; nada a catalogar.

**TRA-48** `core/nodes.cpp:109` — recusa de colisão de nome de função custom com o catálogo (`custom_function("sin",…)` indistinguível). `LEGÍTIMO` — defesa de fronteira; continua correta com catálogo (consulta `catalog_fn_names`).

---

## 3. Blast-radius MEDIDO — o que custa adicionar UMA função especial hoje

Proxy empírico: procure os arquivos que tocam uma família existente (`FnKind::Sin`) —
**30 arquivos** (14 src + 15 tests + 1 example). Checklist concreto de edição para uma
função nova tipo `sech` (cada item verificado como ponto real no código):

| # | Local | Tipo de edição |
|---|---|---|
| 1 | `include/symmath/core/expression.hpp:59-71` | enum member |
| 2 | `include/symmath/core/expression.hpp:283-299` | fábrica pública (adição permitida) |
| 3 | `src/core/expression.cpp:62-88,:102-118` | nome↔kind (2 switches/cadeias) |
| 4 | `src/algebra/trigonometric.cpp:82-83,:388-395` | gates de família (×2!) |
| 5 | `src/internal/trig_identities.cpp:35-45,:64-80,:194-207` | cobertura + valores especiais + piragráfica |
| 6 | `src/calculus/diff_detail.cpp:267-281` | linha derivacional |
| 7 | `src/calculus/integrate.cpp:97-109` | primitiva elementar |
| 8 | `src/calculus/integrate.cpp:992-1011` | frame de redução (se par familiar) |
| 9 | `src/calculus/integ_detail.cpp:694-714,:935-958` | fonte-de-polo + rank liate |
| 10 | `src/calculus/integ_trigpow.cpp:78-79` | gate peelable |
| 11 | `src/calculus/integ_closure.cpp:41-53` | gate de superfície |
| 12 | `src/engine/rules.cpp:274-286` | instância de regra |
| 13 | `src/numeric/num_detail.cpp:13-26,:74-91` | notável + avaliação (×2 duplicados: TRA-43/44) |
| 14 | `src/algebra/structural.cpp:404-428` | fold + política de domínio |
| 15 | `src/solver/trig_solve.cpp:232-243,:483-491` | geradores + cadeia try |
| 16 | `src/solver/solve.cpp:514-520` | gate de pertinência |
| 17-30 | 15 arquivos de teste + `examples/api_tour.cpp` | cobertura/goldens |

**≈ 16 pontos de edição em 14 arquivos de produto + ~16 arquivos de teste/example.**

Dois fatos agravantes medidos:

1. **Falha silenciosa, não falha de compilação**: TODO switch sobre `FnKind::*` tem
   `default:` (ausência honesta). Adicionar um enum member NÃO quebra build em lugar
   algum — a função nova simplesmente não deriva, não integra, não resolve. Prova viva:
   `Gamma`/`Erf` existem desde sempre e só são avaliados numericamente
   (`num_detail.cpp:87/:89`); em `structural.cpp:423` o comentário admite "GAP adiado".
   Isso é bom para soundness (fail-closed) mas péssimo para descoberta: o custo de
   esquecer um sítio não é visível nem mensurável sem varredura manual — exatamente o
   problema que este inventário documenta.
2. **Quatro noções distintas de "família"**, todas hardcoded e com conjuntos diferentes:
   trig6 (TRA-04/09), identities11 (TRA-10), exp-family7 (TRA-33), solver-trig3 (TRA-42).
   Adicionar uma família nova hoje exige decidir quatro vezes, em quatro arquivos, se ela
   pertence a cada conjunto — sem mecanismo que mantenha os critérios coerentes.

---

## 4. Top-5 pontos que mais doem para adicionar uma função especial

1. **`calculus/diff_detail.cpp:267-281` (TRA-30)** — um único switch carrega TODA a
   derivação simbólica; sem case ali a função não deriva em lugar nenhum do sistema
   (integrais por oráculo, limites GLD-01, séries dependem disso). Maior alavanca por
   linha editada.
2. **`calculus/integrate.cpp` em bloco (TRA-17/19/20/22)** — FOUR sítios coordenados no
   mesmo arquivo (primitiva, semente IBP, frame de redução, pólo) + `integ_trigpow` +
   `integ_detail`; esquecimento produz lacunas invisíveis (default=nullopt). O
   `reduction_frame` (`:992`) é o anti-padrão nominal do dono.
3. **Borda + enum + fábricas (TRA-01/02/03)** — inevitável e LEGÍTIMO, mas governa o
   resto: enquanto um kind novo exigir edições manuais em `fn_kind_name`/`fn_kind_of`,
   cada função nova nasce com dois pontos de verdade textual separados (mitigado:
   `catalog_fn_names` já deriva do switch — modelo a estender).
4. **Solver: cadeia explícita + gate (TRA-41/42/37)** — `trig_solve.cpp:483-491`
   enumera as tentativas família-a-família na ordem canônica C1; adicionar uma dobra
   significa inserir linhas em ordem correta entre outras sete. Strings de stage
   (`:261-266`) pinadas em goldens aumentam o atrito.
5. **Identidades com precedência sensível (TRA-10..16)** — 55 ocorrências num módulo de
   891 linhas cujas regras competem por precedência (regra primeira que-produz); fusão
   ou table-drive aqui tem o maior risco `MUDA-CASAMENTO` (precedente EQ-23: fusão
   RatZ×CanonRatForm RECUSADA por mudar qual expressão casa).

Menções honrosas: duplicação de pontos-notáveis (TRA-11 ≡ TRA-43) e gates triplicados
de família (§3 fato 2) — dor menor por改动, mas são a prova concreta de que hoje "a
tabela" existe dispersa em 4 cópias incompletas.

---

## 5. Schema PROPOSTO da tabela canônica (candidato — decisão de implementação é de outro agente)

Uma struct por família (uma linha por `FnKind` de família matemática), dados puros +
alguns callbacks finos. Campos derivados diretamente dos pontos acima (cada campo
aponta para os sítios que ele substituiria):

```text
struct FnSpec {                        // candidata a: src/internal/fn_catalog.{hpp,cpp}
  FnKind kind;                         // chave (TRA-01)
  std::string_view name;               // "sin" — derivar fn_kind_name/fn_kind_of (TRA-03)
  FamilySet membership;                // bitmask {Trig, Hyperbolic, InverseTrig,
                                       //  Exponential, Logarithmic} (TRA-04/10/33/42:
                                       //  UM critério, não quatro)
  Species species;                     // Circular | Hyperbolic (TRA-05/07/08: flags
                                       //  alternante/circular/inverted_i)
  std::optional<FnKind> partner;       // Sin↔Cos, Sinh↔Cosh (TRA-13/20: reduction frame)
  Rational reduction_sign;             // s₁: −1 p/ Sen, +1 p/ Cos… (TRA-06/20/26/27)
  TermOrder term_order;                // núcleo-primeiro só p/ Sinh² (TRA-06 :137-140)
  std::optional<FnKind> inverse;       // Sen↔ArcSen… (TRA-14)
  long long period_halves_pi;          // período em unidades de π (Tra-12:140, Tra-39:285)
  DomainPolicy domain;                 // RealSemRestricao | UnitInterval(ArcSin/Cos) |
                                       //  Positivo(Log) — cheques TRA-14/22/45
  RangePolicy range;                   // SurjectiveReal(Tan) | BoundedUnit(Arc…) | Positive
                                       //  (TRA-39:278, gated solver)
  PoleSource poles;                    // direto/recíproco/nenhum (TRA-22/23)
  NotableValue at_zero;                // Zero | Um | Invalid (TRA-11/43: UM dono)
  LiateClass liate_rank;               // TRA-24
  ZerosBaseAngle zero_base;            // Sin⇒0, Cos⇒π/2 (TRA-40)
  SolverGenerators solve_generators;   // base angles + shift (TRA-37) — pode ser callback
  std::optional<RuleAnchor> zero_anchor;// âncora da regra (Log⇒1, demais⇒0) (TRA-36)
  // Comportamento paramétrico fino (permanece como função POR CONSUMIDOR, indexada por spec):
  DiffTemplate derivative;             //TRA-30: estrutura (parIDADE, parceiro, sinal)
  PrimitiveTemplate primitive;         //TRA-17/18
  bool ibp_seed_eligible;              //TRA-19
  bool merges_exponents;               //TRA-31/32 (só Exp)
  double (*evaluate)(double) const noexcept; // dispatch cmath TRa-44 (Legítimo como callback)
};
```

Princípios de consumo (pedido explícito do agente coabitante, incorporado):
- **Consumidor universal**: todo ponto deste doc deve consultar a MESMA dona; teste de
  trivalidez do dono (§8) só fecha se não existir segundo critério de família.
- **Fail-closed preservado**: campos opcionais vazios = ausência nos consumidores de hoje
  (mesma semântica dos `default:nullopt` atuais) — catálogo parcial nunca inventa valor.
- **Onde mora**: precedent do repo já estabelecido — helpers detail promovidos a
  `src/internal/` (commit `d29ace2`, módulo `internal-linear` no manifest). Registro
  obrigatório em `tools/modules.manifest` + `add_library` do `CMakeLists.txt` se for
  arquivo novo. Cabeçalho público permanece intocado (dados internos; API só cresce por
  adições já previstas em TRA-02).
- **Não-recomendação de implementação**: campos que exigem construção de Expression
  (templates derivacionais) podem ser lambda/callback indexado por kind em vez de dado —
  a decisão de forma fica com quem executa; este doc garante apenas QUE dados são
  dados e QUE lógica é lógica.

---

## 6. Ordem de migração sugerida (risco crescente)

| Passo | Conteúdo | Pontos | Risco | Por quê nesta ordem |
|---|---|---|---|---|
| 1 | Gates/membership (UM conjunto por critério explícito) | TRA-04/09/10/33/42 | BAIXO | Preditos booleanos; equivalence provável por teste de conjunto |
| 2 | Tabelas de dados puros (notáveis, valores especiais, âncoras de regra, liate-rank, períodos) | TRA-11/12/24/36/43 | BAIXO/MÉDIO | Valores idênticos por construção; ⚠️ TRA-36 exige preservar ordem de RuleSet (MUDA-CASAMENTO potencial) |
| 3 | Derivadas (TRA-30) | 1 sítio, 12 casos | MÉDIO | Oráculo já verifica cada proposta (d/dx provado por diff+equivalence); golden sweep cobre |
| 4 | Primitivas + frame de redução (TRA-17/20) + pólos (TRA-22/23) | integrate.cpp | MÉDIO | Mesmo oráculo; `reduction_frame` já isola os 3 dados num struct — migração mínima |
| 5 | Solver (TRA-37..41) | trig_solve | MÉDIO/ALTO | Strings de stage pinadas em goldens; ordem C1 da cadeia é comportamento observável |
| 6 | Fusão de identidades (TRA-13..16) — frentes do agente coabitante | trig_identities | ALTO (MUDA-CASAMENTO) | Precedência decide o que casa em `equivalent()`; precedente EQ-23; exige prova prévia de não-mudança de casamento antes de executar |

Passos 1-2 já entregam o gancho "uma entrada de tabela" para ADMISSÃO de família
(membership + valores); passos 3-4 entregam derivação/integração triviais; 5-6 são os
que podem exigir arbitragem do dono (impacto ALTO ⇒ branch separado + revisão, política
do repo).

---

## 7. O que NÃO deve entrar no catálogo (e por quê)

1. **TRA-01/02/03 (enum, fábricas, nome↔kind)** — fronteira textual/API; confirmado
   LEGÍTIMO pelo dono. `catalog_fn_names` já elimina a segunda-verdade de nomes.
2. **Chamadas cmath (R3, 33 linhas em 2 arquivos)** — avaliação numérica legítima;
   no máximo viram callback do schema (TRA-44), nunca "dado".
3. **TRA-46 (Sign/Abs/Floor folds) eTRA-47/48 (format, colisão de nome)** — mecânica
   estrutural/fronteira, sem relação entre famílias.
4. **Emissores de linha G&R (TRA-25)** — são o CONTEÚDO da tabela de integrais, não
   relações entre funções; generalizá-los é projeto de integration-rows (COB-04), não
   catálogo de famílias.
5. **Machinery genérico** (`split_trig_difference`, `read_affine`, `canon_rat_*`,
   walker de regras) — é a técnica, não a especialização; o catálogo a alimenta, não
   substitui.
6. **GLD-01 (limit_detail [WORKTREE])** — técnica geral série+termo-líder; é a SOLUÇÃO
   do padrão que este doc diagnostica, não um ponto a catalogar. Os fast-paths CPL-08/09
   só voltam ao inventário como-alvo se a ablação do agente coabitante mudar o veredito.
7. **`Ev*`/`BigO`** — nós relacionais/assintóticos de infrastructure (nodes.cpp,
   series.cpp); fora da noção de "função especial".

---

## 8. Como verificar mecanicamente "adicionei uma função e foi trivial"

Teste de trivalidez em DOIS estágios (ambos automatizáveis hoje, sem ferramenta nova):

**Estágio A — stub fail-closed** (prova que não há caminho errado silencioso):
adicionar um membro experimental ao enum (ex.: `FnKind::ProbeTest`) sem preencher nada;
critério de passou = build limpo (todo switch tem default) + suíte completa verde +
zero mudanças em saídas observáveis (goldens byte-idênticos). Hoje isto JÁ passa
(Gamma/Erf são o caso vivo); o gate torna a propriedade permanente em vez de sorte.

**Estágio B — entrada única publica a família** (prova que o catálogo é o único dono):
preencher UMA entrada `FnSpec` no catálogo com os probes documentados no commit
(ex.: `d(probe u)=cos·u′`, `∫probe=log`, `probe(0)=0`) e assertar que os comportamentos
matemáticos aparecem nos consumers públicos (diff/integ/eval/equivalence/solver) sem
nenhuma edição além de catálogo+teste. Métrica objetiva: `git diff --stat` do lote
= 2 caminhos (`src/internal/fn_catalog*` + teste). Se um terceiro arquivo de produto
precisar ser tocado, o teste FALHA e nomeia o ponto漏 deste inventário — o inventário
vira régua do refactor, não só mapa.

Complemento de regressão: varredura estática `case FnKind::` / `kind == FnKind::`
fora dos arquivos-dono do catálogo, com contagem baseline gravada (hoje: medições §0);
a meta "remover função = remover uma linha de tabela" se verifica comparando o delta
dessas contagens a cada lotes de família.

---

## 9. Estado de coabitação (o que o `generaliza-transcendentes` já moveu)

Informação recebida dele via agent_send (dia da varredura) e conferida na working tree:

- **MOVIDO (working tree, commit pendente)**: `[GLD-01] leading_term`/
  `leading_quotient_limit` em `src/calculus/limit_detail.cpp` (~+:769) — técnica geral
  de limites que SUBSUME os atalhos; `squeeze_sin_linear`/`squeeze_exp_principal`
  permanecem como fast-path estrutural (decisão registrada no código). Consequência
  para este doc: TRA-34/35 = "revalidado-em-refactoramento"; fichas SHC-LIM-01/02 e as
  técnicas gerais §3 #4/#14 do relatório de auditoria devem ser re-julgadas após o
  commit dele (o gancho existe, mas a rota geral agora fica atrás).
- **PLANO declarado (Frente 2)**: candidatos a catálogo na leitura dele concordam com
  este inventário — `integrate.cpp:992 reduction_frame` (TRA-20), `diff_detail.cpp:268-279`
  (TRA-30), `num_detail.cpp fn_notable_value` (TRA-43), `trig_identities.cpp` (TRA-10..16),
  `trigonometric.cpp` (TRA-04/07/06). Ele pede prova de não-mudança de casamento antes
  de fundir identidades (alinha com risco ALTO do passo 6 de §6).
- **Legítimos confirmedos por ele (mesmos deste doc)**: `core/expression.cpp` nome↔kind,
  cmath de num_detail, construtores de nó específicos de domínio.
- **Régua de contagens reconciliada**: dele "314 linhas `FnKind::` em src/" = minha régua
  R2 (§0); briefing original com 47/55 etc. diferenças = R1 vs R2 vs base `467de06`.
- **Colisão evitada**: eu não escrevi em `src/**` nem `tests/**`; ele não escreve neste
  doc nem em `docs/reference/` nem na linha de TODO adicionada (COB-09).

---

## 10. ADDENDUM PÓS-MIGRAÇÃO (estado atualizado; verificado sobre HEAD `a38b1d9`)

As âncoras §1-§9 deste doc continuam válidas na base histórica `aad797f`. O agente
`generaliza-transcendentes` executou os passos 1-4 da ordem §6; estado re-verificado
por este agente (commits, contagens e novos âncoras lidos/grepados na data do addendum):

| Commit | Conteúdo | Pontos do inventário migrados |
|---|---|---|
| `df58bac` | CAT-0: catálogo canônico `src/internal/fn_catalog.{hpp,cpp}` (módulo canonical-kernel; manifest+CMake) + teste `tests/modules/internal_fn_catalog_test.cpp` (set-equivalence CAT-SET-01..04 vs conjuntos pré-migração; fail-closed preservado: nullptr ≡ default:nullopt) | materialização do schema §5: campos `derivative`(DerivShape)/`reduction_partner`/`at_zero`/`has_primitive`/máscaras de família (`fn_catalog.hpp:70-84`) |
| `f6ba677` (+docs `8e405f6`) | GLD-01 COMMITADO: técnica geral série+termo-líder em limites; ablação documentada: 9 pins dependem dos atalhos, ZERO flips p/ valor divergente | TRA-34/35 → **REVALIDADOS**: squeeze permanecem fast-path simbólico (decisão registrada); rota geral atrás. Chamadores atuais `limit_detail.cpp:873/:883`; GLD `:819` |
| `31e2096` | CAT-B: switch de derivação vira builder paramétrico pela FORMA derivacional do catálogo; primitivas elementares e reduction_frame viram lookup | TRA-30 (nova âncora: `diff_detail.cpp:263` `catalog_derivative`, chamada `:300`), TRA-17 (`integrate.cpp:102`), TRA-20 (`:991`; recorrência genérica intocada) |
| `e2cb2a3` | CAT-C: quatro noções de família fundidas numa tabela; notáveis duplicados fundidos; liate_rank via máscara | TRA-04/09 (`trigonometric.cpp:84` nota), TRA-33 (`integ_closure.cpp:44`), TRA-42 (`solve.cpp:515-519`), TRA-10 (`covered_kind` agora consulta catálogo), TRA-11/43 (`num_detail.cpp:22-27` lê `at_zero`/`log_at_one`; matching local permanece), TRA-24 (`integ_detail.cpp:936` via máscara) |
| `a38b1d9` | COB-10 no TODO: passos 5-6 ADIADOS com registro (solver TR A-37..41 + fusão identidades TRA-13..16 — risco ALTO MUDA-CASAMENTO/EQ-23, exige arbitragem do dono) | pendências formais |

**Contagens pós-lote (medidas nesta data, mesmos comandos da §0)**: R2 314→**277**; R1
215→**180**. Delta de tamanho reportado pelo lote (ledger §9.12, rótulo do outro agente,
não re-medido aqui): +96 B compilados / api_tour.stripped −512 B vs base; ctest 29/29 em
cada commit, goldens intactos.

Leitura para o dono: a meta "adicionar função = entrada de tabela" está PARCIALMENTE
comprovada — passos 1-4 (membership, dados puros, derivação, primitivas/redução) já
consultam UMA dona (`fn_catalog`); falta o passo 5 (solver) e o 6 (identidades) por risco
de mudança de casamento. O teste de trivalidez da §8 passa a ter instrumento real:
CAT-SET-01..04 pinam as máscaras; Estágio B (§8) pode ser incrementado adicionando um
FnSpec de probe e assertindo publicação nos consumidores já migrados.

---

*Gerado por agente de inventário (READ-ONLY no produto) sobre HEAD `aad797f`; addendum §10 verificado sobre `a38b1d9`; comandos
de reprodução em §0 e por seção. Números rotulados como medidos quando produzidos por
grep/leitura nesta sessão; nenhuma referência de memória.*