# Domínio corpus — Guia de Testes

This guide documents the **`corpus`** family: the 158 cases of the "test network" that live as C++ TABLES
in `tests/net_corpus.hpp` and are judged IN PROCESS by `run_case()` (`tests/case_runner.hpp`). The
external verifier that used to consume an emitted JSONL stream was retired by owner decision; see the
status banner below and `docs/tests/runner_schema.md`. Este documento é também o registro de cobertura por família da rede
(substitui o antigo `docs/tests/coverage_map.md`, aposentado por estar congelado em um topo de repo que
já não existe).

> **Estado do runner hoje.** Two separate facts, kept apart on purpose:
> * The binary that runs these tables (`symmath_net_regression` and its suite
>   `tests/corpus_suites_test.cpp`) was removed in commit `7febeaa` together with the rest of the local
>   suite and stays commented out in `CMakeLists.txt`. Restoring THAT front is still queued work.
> * The external gate is **gone by owner decision**: `net_external_verify`, `tools/audit/net_verifiers.sh`
>   and `tools/audit/verify_net_cases.py` are deleted, and the JSON Lines emit path was removed from
>   `tests/case_runner.hpp`. Nothing here is to be restored — cases are judged in process only.
>
> The canonical DATA (`tests/net_corpus.hpp`) and the shared infrastructure (`tests/case_runner.hpp`,
> `tests/expr_parser.hpp`) remain in place. Case counts verified in the current file:
> 44+19+29+8+8+50 = **158**.

## O que o domínio protege

O corpus é a frente de **cobertura por área matemática com defeitos conhecidos declarados**. Três políticas estão declaradas no cabeçalho do arquivo-fonte
e governam todos os 158 casos:

* Cada caso declara o que espera (`esperado`) e, quando necessário, dois campos honestos:
  * `known_defect = "ID"` — *"the expectation is the CORRECT value and the engine has a catalogued,
    proven defect; a failure here shows up as `[KNOWN-DEFECT:ID]` in the log/summary — **never
    suppressed**. When the defect is fixed the case verifies directly"*;
  * `ausencia = true` — *"recusa/AUSÊNCIA do motor conta como **GAP de completude** (registrado no log
    e no coverage_map), nunca falha dura. Valor ERRADO publicado continua sendo falha dura"*.
* `eq_false` é tratado como a parede de SOUNDNESS mais importante: "motor aceitando aqui = defeito grave".
* A família `holdout` (frente 4) existe para medir GENERALIZAÇÃO: "casos de livro/SymPy que NÃO aparecem
  na suíte original — mede GENERALIZAÇÃO (taxa aqui vs na suíte); paredes de soundness (eq_false,
  statuses de divergência) são rígidas: erro = falha dura".

The structural tokens `GAP` and `[KNOWN-DEFECT:ID]` in the log, and the field names (`id`, `categoria`,
`known_defect`), are **immune to rule R1** and to cosmetic renaming (R5): they are historical anchors
cited in commits, docs and audit reports. Renaming them breaks that traceability.

## Tabela das suítes

Cada área histórica (`run_<area>_net`) virou UMA suíte registrada sob o id `net_<area>`, família
`corpus`, pela macro local `SYM_MATH_CORPUS(area)` em `tests/corpus_suites_test.cpp`:

```cpp
#define SYM_MATH_CORPUS(area)                                               \
  static int symmath_suite_net_##area() { return corpus_family_main(#area); } \
  SYM_MATH_REGISTER("net_" #area, "corpus", symmath_suite_net_##area)

SYM_MATH_CORPUS(equivalence)   /* net_equivalence */
SYM_MATH_CORPUS(solve)         /* net_solve       */
SYM_MATH_CORPUS(calculus)      /* net_calculus    */
SYM_MATH_CORPUS(series)        /* net_series      */
SYM_MATH_CORPUS(algebra)       /* net_algebra     */
SYM_MATH_CORPUS(holdout)       /* net_holdout     */
```

| `SYM_MATH_REGISTER` | família | tabela em `tests/net_corpus.hpp` | casos | ids | alvos ctest |
|---|---|---|---|---|---|
| `net_equivalence` | `corpus` | `table_equivalence` | 44 | `EQN-` | `net_corpus` (filtro argv `equivalence`) |
| `net_solve` | `corpus` | `table_solve` | 19 | `SLV-` | idem |
| `net_calculus` | `corpus` | `table_calculus` | 29 | `CLM-` | idem |
| `net_series` | `corpus` | `table_series` | 8 | `SER-` | idem |
| `net_algebra` | `corpus` | `table_algebra` | 8 | `ALGN-` | idem |
| `net_holdout` | `corpus` | `table_holdout` | 50 | `H-` | idem |

Alvos ctest que efetivamente rodam este domínio (`CMakeLists.txt`):

| teste ctest | comando | o que faz |
|---|---|---|
| `net_corpus` | `symmath_net_regression corpus` | runs all SIX families at once (argv filter `corpus`) |
| `net_regressions` | `symmath_net_regression regressions` | same binary, other fronts (regressions/properties/abstract functions) |

Both carry `FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO"`. They stay commented out until their
front is rewritten (see the banner at the top of this file).

There used to be a third ctest target here, an external judge over an emitted stream. It was retired by
owner decision and is not coming back: no emitter, no external verdict vocabulary, nothing to register.

How to run (once the front is restored):

```bash
ctest --test-dir <build> -R net_     # tabulated corpus, judged IN PROCESS
./symmath_net_regression.exe corpus  # the six families
./symmath_net_regression.exe net_solve   # ONE registered area (filter = name OR family)
```

---

# tests/net_corpus.hpp — os dados canônicos

## Estrutura dos dados

* `struct CaseMeta { decisao, verificador, nota, known_defect, ausencia }` — metadado do caso.
* `struct NetCase { id, categoria, meta, …campos de entrada…, …campos de esperado… }` — todos
  `string_view`: *"campos de caso são literais estáticos: nada de alocação"*.
* Fábricas tipadas por categoria em `tests/case_runner.hpp`: `base_case`, `make_eq`, `make_eq_cond`,
  `make_rat_eq`, `make_solve`, `make_limit`, `make_integral`, `make_derivative`, `make_taylor`,
  `make_op`. Comment: *"(C++17: sem inicialização designada — cada fábrica preenche os campos da sua
  categoria.)"*
* Registro das famílias na ordem histórica dos antigos runners:
  `inline const CorpusFamily kCorpusFamilies[] = {{"equivalence",…},{"solve",…},…}` com contagem via
  `sizeof(...)/sizeof(NetCase)`.
* **Origin and owner of the data** (file header): migrated from `tests/data/*.jsonl`
  (equivalence/solve/calculus/series/algebra/holdout — removed); *"this table IS the canonical source,
  never two places for the same data"*, which `docs/tests/runner_schema.md` restates.

Hoje **nenhum caso carrega `known_defect` não-vazio** (verificado no arquivo: os ALG-001/ALG-003 citam
"known_defect ALG-001 removido no lote da correção" dentro da `nota`). O mecanismo permanece ativo e
é justamente o que este documento descreve.

Contagem de `ausencia = true`: 46 casos — 3 em equivalence (`EQN-G01..G03`), 3 em solve
(`SLV-SLVF01`, `SLV-V01`, `SLV-V02`), 1 em calculus (`CLM-ID09b`) e 39 em holdout.

## DSL de expressões

A gramática completa (produções, funções aceitas, constantes, precedência) está declarada UMA vez em
[`runner_schema.md`](runner_schema.md) §DSL — não é repetida aqui para evitar duas verdades.
In this domain the grammar is implemented exactly ONCE, by `parse_expression`/`parse_hypotheses`
(`tests/expr_parser.hpp`): the Python-side mirror that used to parse the emitted stream died with the
retired gate. Hypotheses (`"positive(x); nonzero(a)"`) are built by "the SAME public factory of the API",
never by a private parser.

## Como o runner executa cada caso (`case_runner.hpp`)

`run_case(caso)` cria um `group(id [decisao])` e despacha por categoria para um handler pequeno. Cada
handler preenche `CaseOutcome{pass, known_defect_hit, gap, engine, engine_ser}` e chama o objeto
`CaseVerdict`, que decide o veredito de UM assert nesta ordem:

1. condição verdadeira → `check(true, desc)` (passa);
2. senão, se `meta.known_defect` é não-vazio → imprime `  [KNOWN-DEFECT:<ID>] <desc>` com a linha
   *"valor correto documentado; valida externamente via <verificador>"*, marca `known_defect_hit`,
   **não** conta como falha dura;
3. senão, se `meta.ausencia && absent()` → imprime `  GAP (completude): <desc>` / *"ausência aceita pela
   casa; registrada para o coverage_map"*, marca `gap` e faz `check(true, desc + " [GAP de completude…]")`;
4. senão → `check(false, desc)`: falha dura.

Ou seja: **known_defect tem prioridade sobre GAP**, e ambos exigem que o caso tenha declarado o canal
explicitamente. O resumo final por família sai por `print_summary`:
`RESUMO <familia>: N casos, X falha(s) dura(s), Y hit(s) [KNOWN-DEFECT], Z gap(s) de completude`,
seguido de uma linha `[KNOWN-DEFECT] <ID>→<defeito>` por hit.

### Handlers por categoria (o que exatamente é julgado dentro do processo)

| categoria | chamada do motor | esperado comparado | observação do código |
|---|---|---|---|
| `eq_true` / `eq_false` | `equivalent(lhs, rhs)` | bool | `engine_ser` serializa ambos os lados (`ser`) |
| `eq_cond` | `equivalent` sem hipótese **e** com | dupla obrigatória | *"DUPLA obrigatória: sem hipótese RECUSA; com hipótese segue `proves_under_hypotheses`"* |
| `rat_eq` | `rational_equivalent(lhs, rhs, premissas)` | prova? + `has_nonzero(contem_nonzero)` | DEC-01(B): "equivalência como função racional com domínio comum publicado"; se a prova não carrega o guard, o caso falha ("domínio comum não descartável") |
| `limit` | `limit(f, LimitPoint{var, ponto, direcao}, hipóteses)` | `status` e, se `exists`+valor, `equivalent(valor, esperado)` | ausência aceita: `Unknown` ou valor nulo |
| `integral_definite` | `integrate_definite(f, IteratedRange, options)` com `ConstantPolicy::None` | `status` e valor | comentários pedem `options.constants = ConstantPolicy::None` interno |
| `derivative_eq` | `differentiate(f, var)` | `equivalent(got, esperado)` | ausência: `is_derivative_operator(got)` |
| `taylor_eq` | `normal_series(taylor(f, var, order))` | `equivalent` com série esperada | `order < 0` → `reject`; ausência: nulo ou residual |
| `solve` | `solve({cond_equal(eq,0)}, {unk}, hipóteses)` | `status` and/or count | `note_unclosed_residuals` also substitutes each root and records `residuo_nao_fecha_interno=<root>` in `engine` — residuals that do not close internally are REGISTERED, never suppressed |
| `apart_eq` | `apart(expr)` | preservação de f por avaliação racional exata própria (`apart_check` em x∈{2,3,5,7}) | fallback: se nenhum ponto fechou, cai para `equivalent` e marca `sem_ponto_exato_fechou:fallback_equivalent` |
| `rule_domain_guard` | `transform(expr, algebraic_rules())` | recusa nomeada **ou** `equivalent(original, resultado)` | ALG-003: reescrita "não pode quebrar contratos de domínio do núcleo" |

Duas particularidades dignas de registro:

* The `apart_eq` judge uses the test's OWN exact rational evaluator (`ExactRat`), because
  *"`equivalent()` alone does not close sums of Pow^-1 today (COR-04; measurement @HEAD)"*. It honestly
  skips points out of reach (`NoEvidence`) and reports divergence as
  `diverge:x=<p>: original=a/b decomposta=c/d`.
* For `solve`, `want_count == -1` means "count absent in the original case" — several cases use `-1`
  precisely to ask for status/absence only.

### Emit path REMOVED with the retired gate

`case_runner.hpp` used to serialise every case into a JSON Lines stream (`emit_line` plus the
`escape_json`/`json_object`/`entrada_json`/`esperado_json` helpers, together with the `CaseOutcome::engine_ser`
payload and the s-expression serializer in `tests/expr_parser.hpp`). All of it was deleted by owner
decision: the project uses no JSON anywhere and there is no external consumer left. What survives is the
in-process summary — `NetRunSummary{total, hard_failures, known_defect_hits, gaps}` printed by
`print_summary` — and the per-case verdict object `CaseVerdict`, unchanged.

---

# Áreas registradas: casos por família

Organização abaixo segue as tabelas em `tests/net_corpus.hpp`. Prefixos dos ids são âncoras históricas
(R5 / seção "Nomenclatura" do `runner_schema.md`).

## `net_equivalence` — `table_equivalence` (44 casos, ids `EQN-`)

Judge (the only one there is): `equivalent()` plus the in-process expectation declared per case.

**Regressões pinadas (bloco R).** Cada bloco é "a falha original + vizinhos" — o comentário nomeia a
falha e depois lista vizinhos que protegem a vizinhança:

* `EQN-R01..R05` — EQU-001/S1: *"colapso pitagórico com pares de sinal trocado devolvia true"*.
  `eq_false sin(x)^2-cos(x)^2 ≟ 1`; vizinhos: a forma correta `≡ -cos(2*x)`, ordem trocada, e o valor
  numericamente errado (`-1`, refutado em x=π/4).
* `EQN-R06..R08` — EQU-HYP-001: ramo hiperbólico colapsava para `doubled`; `-cosh(t)^2+sinh(t)^2 ≢ cosh(2*t)`
  e "consistência transitiva: o MESMO lado tem rota legítima p/ −1".
* `EQN-R09..R11` — N1/EQU-002: `pow(x,0) ≟ 1` é recusa honesta sem assumptions ("exponent==0 sem
  nonzero(base)"); `EQN-R10` roda em DUPLA com `nonzero(x)` provando; base composta também exige nonzero.

**Fronteira DEC-01.** `EQN-D01` (`x/x ≟ 1`) e `EQN-D04` (`0*(1/x) ≟ 0`) são `eq_false`: "domínios diferem
(x≠0); equivalent() estrito mantém false". Os `rat_eq` adjuntos mostram o outro lado do mesmo contrato:
`EQN-A05` prova `1/x+1/y ≡ (x+y)/(x*y)` com premissa `x`; `EQN-XDIV` "DEC-01(B): x/x≡1
SOB x≠0 publicado — a fronteira D01 vira dado, não silêncio"; `EQN-CANCEL` publica o guard `x-1`;
`EQN-ATOM` mostra átomos transcendentes opacos no canon; `EQN-A06` é o portão adjunto que "não pode
super-provar".

**Condicional DEC-04.** `EQN-C1` roda em dupla (`positive(x); positive(y)` prova a soma de logaritmos);
`EQN-C2` documenta GAP conhecido ("ramificação de sqrt sob real; ausente é aceitável" —
`com_hipotese="refuse"`); `EQN-C3/C4` cobrem inversões log/exp nos ramos positivo e real; `EQN-C5` é a
definição de `tan` sem hipótese.

**Paredes de soundness (`EQN-S01..S10`).** Todas `eq_false`, cada uma nomedando o erro clássico que o
motor NÃO pode cometer: aditividade inválida de `sin`, termo cruzado esquecido em `(x+y)²`, sinal de
`|x|` perdido, `log(x+y)` aditivo, paridade ignorada em `abs`, inversa só no ramo principal
(`BranchLimited`), exponencial de soma, fração de soma, e `i²≟-1`/`(x+i)(x-i)` marcados DEC-02 —
"i é átomo opaco no canon — recusa honesta até DEC-02 ser landeado".

**Transformações e pegadinhas (`EQN-T01..T06`, `EQN-P01/P02`).** Binômio, fatoração clássica, contraste
de par de expoente ímpar/par (`(x-y)^3 ≠ (y-x)^3`), falta do termo `x*y`, precedência unária
(`(-2)^2 ≠ -(2^2)`), `pow(x,1/2) ≡ sqrt(x)` (duas representações canônicas), Sophie Germain
("identidade que 'parece errada' e fecha") e a recusa simétrica do slot 0.

**GAPs declarados como expectativa (`EQN-G01..G03`, `ausencia: true`).** Ângulo duplo e dobras
hiperbólicas "não colapsam (medido @HEAD)": a recusa é aceita e registrada como GAP de completude, não
falha. É o exemplo didático do campo `ausencia`.

## `net_solve` — `table_solve` (19 casos, ids `SLV-`)

* **Regressões SOLV-001 (`SLV-R01..R04`, `SLV-R07/R08`, `SLV-Q03`).** "REGRESSÃO S1: slot B ausente
  virava coeficiente 1" — família paramétrica `x²+z−4` completa com 2 raízes, mais vizinhos com ordem
  trocada, sinais invertidos e parâmetro constante; linear paramétrica espelha o caso; `SLV-Q03` é
  explicitamente "o polinômio que a falha original CONFUNDIA com x²+z−4".
* **`SLV-R05` (SOLV-002/N1).** Bhaskara simbólica: "líder simbólico publica Nonzero(a); nunca Complete
  silencioso".
* **`SLV-R06`.** Variante extraneous: "raíz 0 sob nonzero(a); duplicata de conjunto é semântica D2
  documentada" — `a*x^2` completa com 1 raiz.
* **Identidade ≠ insatisfiabilidade (`SLV-D1`, `SLV-D1b`, `H-S08`).** SOLV-D1 / verify_solve.py SE3:
  "REGRESSÃO S2: identidade devolvia proven_empty=true (mentira provada); agora ausência honesta" —
  status esperado `unknown` com contagem 0. Este trio é o caso humano do M3/A5: ausência precisa declarar
  qual tipo de ausência é.
* **Quadráticas/lineares/cúbicas base (`SLV-Q01/Q02`, `SLV-L01`, `SLV-S01/S02`).** Multiplicidade colapsa
  como conjunto (D2 documentado); `x^4-1` nota "contagem depende do domínio Complex default: verificado
  externamente".
* **Famílias autoreferenciais (`SLV-SLVF01`, `SLV-V01`, `SLV-V02`) — BUG-13/ficha SHC-SLV-01, SLVF-001.**
  Casos com `ausencia: true` e a nota mais longa da tabela: "gated_family fixava integer(k) na PRÓPRIA
  incógnita e publicava Complete com raiz FALSA (resíduo |sin|=0.56021 dps=60). O que a guarda pinna é:
  NUNCA Complete auto-referencial. VALOR CORRETO documentado (sympy/mpmath dps=60): família completa
  {pi*m}; contagem=0 é INCOMPLETUZUE observada, não expectativa — por isso 'ausencia':true (recusa
  honesta conta GAP; Complete+raiz espúria conta FALHA DURA)". Vizinhos: `tan(k)=0` e
  `sin(2k)-1/2` (resíduo 0.742062 dps=60 numa raiz publicada FALSA), ambos esperando
  status `branch-limited`/`unknown` e `count = -1` (contagem ausente).

## `net_calculus` — `table_calculus` (29 casos, ids `CLM-`)

* **Limites.** `CLM-R01` é o pin da convenção temporária DEC-10: "bilateral publica Exists 0; vira Unknown
  quando DEC-04/A landear" — note que a `decisao` é `"CAL-002/DEC-04"`, exatamente o campo que permite
  trocar o esperado quando a decisão landear "sem reescrever o teste". `CLM-P01/P02` cobrem polo simples
  (`does_not_exist`, ±∞ divergentes) e polo par (+∞ bilateral coerente). Clássicos de livro
  (`CLM-I01 sin(x)/x`, `CLM-I02` razão de graus), `CLM-I03` (LIM-DOC-001: "via alvo Extended explícito
  (a rota com target nulo segue Unknown honesto)"), `CLM-D01` (base conceitual de `(1+1/n)^n`) e
  `CLM-A01` — CAL-S5 medido @HEAD: `Bounded` para `sin(1/x)` ("oscila em [-1,1] … status informativo
  legítimo", nem DNE nem Existe).
* **Derivadas (`CLM-F01..F06` + `F08/F09` — não há `F07` na tabela; 8 casos).** Regra da potência, `sin`, cadeia aninhada (`exp(-x²)`), `log(x)`
  (DEC-04), `tan` → `pow(cos(x),-2)` (DEC-06/INT-06: "sec² = cos⁻²… sec/csc como Kind é INT-06, forma
  aqui via pow(-2)"), produto+soma, `sqrt` e `arcsin` pelos mesmos padrões de forma.
* **Integrais definidas (`CLM-ID01..ID12`) — CAL-001, a família mais carregada de regressão.** FTC não
  atravessa polo interior: `x^-2`, `x^-4`, `x^-3` em `[-1,1]` → `divergent`; `1/x` em `[-1,1]` →
  `principal_value_only` ("status distingue caminho"); `CLM-ID05` responde à pergunta armadilha do
  comentário ("polo interior fora do intervalo? NÃO — 1∈(-1,1): divergente"); vizinhos POSITIVOS fecham
  com valor exato (`CLM-ID06 [−1/x]₁² = 1/2`, `CLM-ID07 = −3/8`, `CLM-ID08 ∫₀³x² = 9`,
  `CLM-ID11 partes`); polo na extremidade → `divergent` (não PV-only: "lado único exclui PV bilat.");
  `CLM-ID09` repina que FTC com polo na extremidade fecha exato; `CLM-ID12` é o repin `[DEF-EVAL]`
  INT-04 — antes `unevaluated`, agora fecha por FTC-exata `1-cos(1)`, com decimal anotado
  (0.459697694131860282599063392557 — dígitos conferidos via Wolfram e série de Taylor Decimal
  independente; o literal antigo `…860285440585536316` divergia da partir do ~17º dígito). Único caso `ausencia:true` da área: `CLM-ID09b` ("GAP medido
  @HEAD: mesma família unevaluated em [1,2]; valor externamente julgado").

## `net_series` — `table_series` (8 casos, ids `SER-`)

Todos `taylor_eq`, todos DEC/N3, com séries douradas escritas à mão e conferidas por mpmath/SymPy:
`exp` ordem 6, `sin` ordem 8, `cos` ordem 6, série geométrica, `log(1+x)`, `tan` (`SER-T06` nota
"WEIERSTRASS pendente não afeta Taylor baixo"), substituição `u=−x²` e produto de séries
(`SER-T08`: "medido @HEAD idêntico; regressão da composição"). Não há `ausencia` nem `known_defect`
nesta área.

## `net_algebra` — `table_algebra` (8 casos, ids `ALGN-`)

Área pequena e cirúrgica, com duas categorias operacionais:

* **`apart_eq` (ALG-001).** `ALGN-R01` — "corrigido por DEC-12 (Q(x)=1 agora incluído na decomposição
  completa Q(x)+Σ Kᵢ/(x−rᵢ)); known_defect ALG-001 removido no lote da correção"; historically judged by
  an external oracle at x=4 (original − apart = 1 EXACT). `ALGN-R02` é o golden repinado
  do contrato DES-12 ("x=2: 5/6 == original"). Vizinhos positivos mostram onde NÃO há Q
  (`ALGN-V01`, grau<num) e o cancelamento sintático (`ALGN-V02`).
* **`rule_domain_guard` (ALG-003).** `ALGN-R03` — "corrigido por DEC-13 (kMulZero recusa 0*(1/x) via
  guarda estrutural de polo; 0*x permanece)"; vizinho `ALGN-V03` (`x*x^-1`: "hoje NÃO é reescrito —
  regression da guarda atual"), `ALGN-V04` (`x^0`, N1/F6e: 0^0 fora do contrato) e o controle positivo
  `ALGN-V05` (`2*0 → 0` preserva equivalência, "sem buraco de domínio").

Estes três casos são os exemplos históricos de `known_defect` ativos que hoje estão LIMPOS: os IDs
ALG-001/ALG-003 permanecem citados na `nota` como trilha audível, mas o campo já é vazio — exatamente o
comportamento previsto ("quando o defeito for corrigido o caso passa a verificar direto").

## `net_holdout` — `table_holdout` (50 casos, ids `H-`)

Frente 4, mede GENERALIZAÇÃO. Distribuição: 12 `eq_*`/`rat_eq`, 10 `solve`, 10 `limit`, 8
`derivative_eq`, 6 `integral_definite`, 4 `taylor_eq`. Metade grande declara `ausencia: true` (39 de 50)
— recusa conta GAP; os 11 restantes (`H-E03`, `H-E09..H-E12`, `H-S06`, `H-S08`, `H-D05`, `H-D08`,
`H-I04`, `H-I06`) são justamente as linhas rígidas onde a recusa NÃO é resposta aceitável: eq_false,
refusa condicional esperada, raízes complexas (`x³−8`, "{2, 2ω, 2ω²} no domínio Complex"), identidade
(SOLV-D1) e formas não-reduzidas pinadas @HEAD.

Casos que merecem destaque pelo conteúdo da `nota`:

* `H-E07` (DEC-06): "pitagórica dividida por cos²" — `tan(x)^2+1 ≡ 1/cos(x)^2`.
* `H-E08` (INT-06): "definições exponencial hiperbólica" — `cosh+sinh ≡ exp(x)`.
* `H-D05` (COR-04): "forma não-reduzida pinada @HEAD: 2·(2x)⁻¹ ≟ x⁻¹ exige cancelamento racional
  público (DEC-01/COR-04)"; `H-D08` é o irmão (½·u^(-½)·2 ≟ u^(-½)).
* `H-D07`: `tanh` → `1−tanh²` ("sech² = 1−tanh²").
* `H-I04` (TRG-03, `[DEF-EVAL]`): fecha em π/4 — "dobra local arctan(±1)=±π/4 (ramo principal sem
  ambiguidade); demais valores notáveis fora-de-zero seguem gap TRG-03d", com o decimal mpmath dps=60
  anotado.
* `H-I06` (CAL-001): polo `2 ∈ [0,3]` ⇒ `divergent`.
* `H-L03` (N3) e `H-L08`: limites resolvidos por série de cosseno e por sanduíche, respectivamente.

---

# Como adicionar um caso (regras aplicáveis)

1. **A new case does NOT become a loose script** (M5): it goes into the `NetCase` table of the right area
   and is judged IN PROCESS by `run_case()`. The external gate that used to judge emitted cases was retired
   by owner decision; nothing is emitted and there is no external verdict vocabulary.
2. Adicionar uma linha na tabela `<area>::kCases` usando a fábrica da categoria; contar é automático
   (`sizeof/sizeof`), não há contagem manual.
3. Fill `CaseMeta.decisao` with the DEC/N-x/audit ID the case exercises (R6 allows free prose in the
   descriptions; ids keep the case findable when the decision changes) and `CaseMeta.verificador` with the
   PROVENANCE of the expectation — which audit originally derived it. That field is now historical
   bookkeeping: judging is in process.
4. Ausência esperada → `ausencia = true`. Defeito catalogado → `known_defect = "<ID>"`, sempre com o
   esperado sendo o valor CORRETO. Nunca usar esses campos para esconder valor falso publicado.
5. Campos `id`, `categoria`, `known_defect` e os tokens `GAP`/`[KNOWN-DEFECT:ID]` são imunes a renomeação
   (R5); rótulos de GRUPO fora do corpus seguem R1.
6. Expectation computed BY ANOTHER MEANS (M1): exact rationals by hand, decimals/trigonometry against the
   host standard library, high-magnitude values by arbitrary-precision arithmetic available on the host, or
   direct substitution where it closes symbolically.
7. If an expectation changed because a decision landed, update the DATA (`esperado`) and cite the ID in
   `decisao`. A divergence between the engine and the expectation is a HARD FAILURE until someone proves
   which side is wrong — never silence, never an expectation bent to make the run green.

---

## Casos que ficam verdes POR CAUSA de um atalho de família

Resgatado do antigo `docs/tests/coverage_map.md` §5 (documento aposentado como relatório de missão
congelado em `adfea56`). Utilidade permanente: estes casos só passam enquanto a regra de família
específica existir — se o atalho for removido sem substituto, eles falham, e isso é informação para a
auditoria de atalhos, não apenas mais um teste verde.

1. `EQN-R02/R03/R04`, `EQN-T06`, `EQN-A05` — colapso das famílias trigonométrica/hiperbólica.
2. `EQN-XDIV`, `EQN-CANCEL`, `EQN-ATOM`, `H-E10/E11` — kernel `canon_rat_functions_equal` (fonte única de verdade).
3. `CLM-F05` (`d tan = cos^-2`) — família de regras de derivada de funções inversas.
4. `CLM-ID06/ID07`, `H-I01..I03` — regra de potência para integral definida com polo fora do intervalo.
5. `SER-T01..T08`, `H-T01..T04` — geradores de série por família (exp/sin/cos/geométrico/racional).
6. `ALGN-V01/V02` — `rational_rules` decompondo denominador próprio.
7. `SLV-Q01..Q03/S01/S03` — closed-form nativo de quartica/quadrática (`RootObject`).

Observação correlacionada registrada na mesma frente: `equivalent(mul(1,e), e)` não normaliza
multiplicação por 1; os casos que dependem disso usam a forma canônica. Reportar como frente de
completeness, não de soundness.
