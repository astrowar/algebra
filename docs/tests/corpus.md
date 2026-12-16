# Domínio corpus — Guia de Testes

Este guia documenta a família **`corpus`**: os 158 casos da "rede de testes" que vivem como TABELAS C++
em `tests/net_corpus.hpp`, executados pela suíte registrada em `tests/corpus_suites_test.cpp` e julgados
de fora pelo verificador independente `tools/audit/verify_net_cases.py`.

## O que o domínio protege

O corpus é a frente de **cobertura por área matemática com defeitos conhecidos declarados**. Três políticas estão declaradas no cabeçalho do arquivo-fonte
e governam todos os 158 casos:

* Cada caso declara o que espera (`esperado`) e, quando necessário, dois campos honestos:
  * `known_defect = "ID"` — *"o esperado é o valor CORRETO e o motor tem defeito provado catalogado;
    falha aqui vira `[KNOWN-DEFECT:ID]` visível no log/resumo e no emit — **nunca suprimida**. Quando o
    defeito for corrigido o caso passa a verificar direto"*;
  * `ausencia = true` — *"recusa/AUSÊNCIA do motor conta como **GAP de completude** (registrado no log
    e no coverage_map), nunca falha dura. Valor ERRADO publicado continua sendo falha dura"*.
* `eq_false` é tratado como a parede de SOUNDNESS mais importante: "motor aceitando aqui = defeito grave".
* A família `holdout` (frente 4) existe para medir GENERALIZAÇÃO: "casos de livro/SymPy que NÃO aparecem
  na suíte original — mede GENERALIZAÇÃO (taxa aqui vs na suíte); paredes de soundness (eq_false,
  statuses de divergência) são rígidas: erro = falha dura".

Os tokens estruturais `GAP` e `[KNOWN-DEFECT:ID]` no log, e os nomes dos campos (`id`, `categoria`,
`known_defect`), são **imunes à regra R1** e ao renomear cosmético (R5): o runner os reimprime verbatim
no emit JSONL consumido por `tools/audit/verify_net_cases.py`. Renomear campo/valor interno quebraria o
verificador externo.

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
| `net_corpus` | `symmath_net_regression corpus` | roda as SEIS famílias de uma vez (filtro argv `corpus`) |
| `net_regressions` | `symmath_net_regression regressions` | mesmo binário, outras frentes (regressões/propriedades/funções abstratas) |
| `net_external_verify` | `bash tools/audit/net_verifiers.sh <exe> <python> tools/audit/verify_net_cases.py` | **ÚNICO gate externo**: `--emit` + julgamento SymPy/mpmath |

Os três têm `FAIL_REGULAR_EXPRESSION "HA FALHAS;ERRO NAO ESPERADO"` (exceto onde comentado). O
`net_external_verify` só é registrado quando `BASH_EXECUTABLE` e um `python3/python` são encontrados — o
comentário do CMake registra o bug observado: num configure FRESCO a variável ainda vazia faria o teste
nunca ser registrado, "silenciosamente consertado só no segundo configure".

Como rodar:

```bash
ctest --test-dir <build> -R net_                # corpus tabelado in-process + net_external_verify
./symmath_net_regression.exe corpus             # as seis famílias
./symmath_net_regression.exe net_solve          # UMA área registrada (filtro = nome OU família)
./symmath_net_regression.exe --emit saida.jsonl # emite o JSONL julgado de fora
python tools/audit/verify_net_cases.py --selftest
python tools/audit/verify_net_cases.py saida.jsonl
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
* **Origem e dono do dado** (cabeçalho): migrada de `tests/data/*.jsonl` (equivalence/solve/calculus/
  series/algebra/holdout — removidos); *"esta tabela É a fonte canônica, nunca dois lugares para o mesmo
  dado"*, e `docs/tests/runner_schema.md` reitera: o emit foi provadamente BYTE-IDÊNTICO nas 158 linhas.

Hoje **nenhum caso carrega `known_defect` não-vazio** (verificado no arquivo: os ALG-001/ALG-003 citam
"known_defect ALG-001 removido no lote da correção" dentro da `nota`). O mecanismo permanece ativo e
é justamente o que este documento descreve.

Contagem de `ausencia = true`: 46 casos — 3 em equivalence (`EQN-G01..G03`), 3 em solve
(`SLV-SLVF01`, `SLV-V01`, `SLV-V02`), 1 em calculus (`CLM-ID09b`) e 39 em holdout.

## DSL de expressões

Gramática documentada em `runner_schema.md` e implementada duas vezes: no C++ por
`parse_expression`/`parse_hypotheses` (`tests/expr_parser.hpp`) e no Python por `dsl()` no verificador —
*"mesma gramática nos dois lados: C++ e SymPy"*.

```
expr   := term (('+'|'-') term)*     term := factor (('*'|'/') factor)*
factor := unary ('^' power-chain)?   unary := '-'unary | atom
atom   := número[a[/b]] | símbolo | fn(...) | ( expr ) | |expr|
```

* números são sempre racionais EXATOS (`1/2`, `-3`); "floats não existem no contrato";
* funções: `sin cos tan exp log sqrt sinh cosh tanh arcsin arccos arctan abs floor sign pow(a,b)`;
* constantes `pi`, `e`, `posinf`, `neginf`; pontos de limite usam `infinity+`/`infinity-`;
* precedência padrão: `-x^2 = -(x^2)`; `x^2/2 = (x^2)/2` (pow prende mais que divisão);
* expoente só aceita inteiro colado ou expressão entre parênteses: `x^(1/-2)` ✓.
* hipótese: `"positive(x); nonzero(a)"` → `Assumptions` construídas "pela MESMA fábrica pública da API".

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
| `solve` | `solve({cond_equal(eq,0)}, {unk}, hipóteses)` | `status` e/ou contagem | além disso `note_unclosed_residuals` substitui cada raiz e registra `residuo_nao_fecha_interno=<raiz>` no `engine` — *"Soundness in-process onde FECHA… Resíduos paramétricos ficam para o verificador externo — registrados, nunca suprimidos"* |
| `apart_eq` | `apart(expr)` | preservação de f por avaliação racional exata própria (`apart_check` em x∈{2,3,5,7}) | fallback: se nenhum ponto fechou, cai para `equivalent` e marca `sem_ponto_exato_fechou:fallback_equivalent` |
| `rule_domain_guard` | `transform(expr, algebraic_rules())` | recusa nomeada **ou** `equivalent(original, resultado)` | ALG-003: reescrita "não pode quebrar contratos de domínio do núcleo" |

Duas particularidades dignas de registro:

* O julgador de `apart_eq` usa um avaliador RACIONAL EXATO próprio do teste (`ExactRat`), porque
  "*`equivalent()` sozinho não fecha somas de Pow⁻¹ hoje (COR-04; medição @HEAD); o verificador externo
  confirma com mpmath dps=60*". Ele recusa honestamente pontos fora do alcance (`NoEvidence`) e reporta
  divergência com `diverge:x=<p>: original=a/b decomposta=c/d`.
* Para `solve`, o campo `want_count == -1` significa "contagem ausente no caso original" — vários casos
  usam `-1` justamente para pedir apenas status/ausência.

### Emissão JSONL (`emit_line` + `entrada_json`/`esperado_json`)

Formato declarado no código: *"MESMO formato dos runners JSONL antigos: chaves em ordem alfabética (como
std::map), mesmo escape (`"` e `\`), números crus"*. Uma linha por caso:

```json
{"id":"EQN-R01","categoria":"eq_false","decisao":"EQU-001","known_defect":"",
 "entrada":{"lhs":"sin(x)^2-cos(x)^2","rhs":"1"},
 "esperado":{},"engine":"false","engine_ser":{"lhs":[...],"rhs":[...]},
 "pass":true,"gap":false}
```

* `entrada` é reconstruída com EXATAMENTE as chaves do caso original por categoria (ex.: `limit` inclui
  `direction`/`hipotese` só quando presentes; `taylor_eq` emite `order` como número; `apart_eq`/
  `rule_domain_guard` emitem `expr`);
* `esperado` também: `com_hipotese` (`"true"`|`"refuse"`) só em `eq_cond`; `prova` + `contem_nonzero`
  em `rat_eq`; depois `status`, `count` (só quando ≥0) e `value`;
* `engine` é o resumo compacto legível no log (ex.: `status=bounded,value=…`, `after=…,failed=true`),
  `engine_ser` é a s-expression do resultado — o payload que o verificador externo avalia numericamente
  (ou `{}` quando a categoria não produz forma serializada);
* `pass=false` quando houve divergência motor×esperado (incluindo known-defect hits — que continuam
  visíveis), `gap=true` quando a ausência foi aceita.

`emit_all_corpus(path)` escreve todas as seis famílias num único arquivo, imprime
`checks=… failures=… casos=N` e devolve 0/1 conforme `hard_failures`; falha de abertura do arquivo é
`ERRO FATAL` com rc 2. Em modo embarcado (`SYMMATH_NO_EXCEPTIONS`) o corpo roda sem try/catch: "erro de
caso é trap nomeado, não capturável".

---

# tools/audit/verify_net_cases.py — como o emit é julgado de fora

Pipeline completo (`tools/audit/net_verifiers.sh`, chamado pelo ctest `net_external_verify`):

```bash
"$EXE" --emit "$ALL" > run.log || { echo "RUNNER FALHOU"; cat run.log; exit 1; }
grep -E "RESUMO|KNOWN-DEFECT" run.log      # só ecoa; não julga
"$PY" "$VERIFY" --selftest                 # o verificador PRECISA saber falhar
"$PY" "$VERIFY" "$ALL"
```

O verificador define `mp.mp.dps = 60` e julga CADA LINHA por `categoria`, produzindo um veredito:

| veredito | significado (docstring do arquivo) | efeito no exit code |
|---|---|---|
| `OK` | "esperado bate com o cálculo independente (e o motor não foi unsound)" | neutro |
| `EXPECTATION-BAD` | "o próprio `esperado` da linha NÃO bate com o cálculo independente (bug no caso de teste — corrigir o dado, nunca calar)" | **falha (rc 1)** |
| `DEFECT` | "motor aceitou/publicou algo matematicamente FALSO (somente aqui há alarme)" | **falha (rc 1)** |
| `KNOWN-DEFECT-HIT` | `DEFECT` cujo caso tinha `known_defect` — rebatizado no laço principal (`if v["verdict"]=="DEFECT" and line.get("known_defect")`) | reportado, **não** falha |
| `UNKNOWN` | "nem símbolo nem amostragem decidiram dentro do orçamento (rotulado)" — também é o bucket de qualquer exceção interna ("verificador honesto: erro de julgamento ≠ defeito do motor") | reportado |
| GAP | vem do campo `gap_flag` (= `gap` do emit) e vai para o bucket de gaps sem falhar | reportado |

Como cada categoria é julgada:

* **`eq_true`/`eq_false`** → `judge_equivalence`: parseia `lhs`/`rhs` com SymPy, calcula buracos de
  domínio (`domain_holes`: polos de bases polinomiais e `pow(base,0)` lido DO TEXTO por regex
  `_ZERO_POW_RE`, porque "o SymPy canoniciza `x**0→1` mesmo com `evaluate=False`; o contrato N1 (0^0
  fora do domínio) é lido do texto — limitação rotulada aqui"), compara `simplify(lhs-rhs) == 0` e ainda
  amostra pontos determinísticos (`SAMPLE_SEEDS`, três conjuntos de racionais) exigindo que os dois
  lados existam no mesmo ponto. Domínios diferentes ⇒ `DISTINCT` ("Contratos D01/D04/N1"). Se o caso
  pede `false` mas a matemática diz igual ⇒ `EXPECTATION-BAD`, e vice-versa.
* **`eq_cond`** → julga o par cru e rotula `numeric-evidence`; `OK` se o par não é igual OU se o caso
  esperava prova sob hipótese.
* **`rat_eq`** → `sp.simplify(sp.together(lhs - rhs)) == 0` contra `esperado.prova`; discordância ⇒
  `EXPECTATION-BAD` (o dado está errado).
* **`limit`** → `sp.limit(f, x, alvo, direção)` com tradução de `infinity±`/`two_sided`/`from_above`/
  `from_below`; `bounded` só vale se o SymPy devolve `AccumBounds`; valores estendidos `posinf`/`neginf`
  são aceitos; tolerância simbólica `1e-30`.
* **`derivative_eq`** → `sp.diff`; `symbolic`; se não simplifica mas nenhuma testemunha diferencia ⇒
  `UNKNOWN`.
* **`integral_definite`** → para `divergent`/`principal_value_only`, procura polos reais no intervalo
  fechado (`sp.solveset(den)`) — ok se há polo interior ou se o esperado é PV; para `unevaluated`/
  `unresolved` devolve `OK` com label `ausência` ("confirmar apenas que NÃO há valor público errado");
  caso contrário integra e compara com mpmath a 50 dígitos.
* **`taylor_eq`** → `sp.series(f, x, 0, order).removeO()`, respeitando a semântica do motor
  ("ordem N inclui termos até x^(N-1)").
* **`solve`** → `sp.solve` para a contagem E, o mais importante, a **soundness das raízes do motor**:
  lê `engine_ser` (lista de s-expressions), avalia cada raiz em mpmath e calcula o resíduo do polinômio;
  resíduo > `1e-30` ⇒ `DEFECT` com "raiz do motor não anula: …".
* **`apart_eq`** → compara o que o MOTOR publicou (`engine_ser`) contra a entrada nos pontos amostrados
  com tolerância `1e-40`; divergência ⇒ `DEFECT` ("motor diverge em x=…"). Label `numeric-evidence 60dps`.
* **`rule_domain_guard`** → pega `engine_ser.before`/`engine_ser.after`, compara ponto a ponto; quebra
  numérica ⇒ `DEFECT`.
* Categoria sem julgador no arquivo ⇒ `UNKNOWN` ("categoria sem julgador neste arquivo").

`--selftest` exercita quatro claims sabidamente boas/ruins — identidade aprovada (`SELF-OK` → `OK`),
caso que pede `false` para identidade verdadeira (`SELF-EXP` → `EXPECTATION-BAD`), motor unsound
(`SELF-DEF`, raiz `3` em `x²−4` → `DEFECT`) e derivada correta (`SELF-D` → `OK`). Regra da casa citada
no cabeçalho: *"o verificador PRECISA saber falhar"*.

Saída final do verificador: uma linha JSON por caso em `defects + bads + khits`, seguida de
`# total=… defects=… known-defect-hits=… expectation-bad=… ok=… gaps=… unknown=…`. Exit 1 apenas se
houver `defects` ou `expectation-bad`.

---

# Áreas registradas: casos por família

Organização abaixo segue as tabelas em `tests/net_corpus.hpp`. Prefixos dos ids são âncoras históricas
(R5 / seção "Nomenclatura" do `runner_schema.md`).

## `net_equivalence` — `table_equivalence` (44 casos, ids `EQN-`)

Judgador in-process: `equivalent()`; julgamento externo: SymPy + amostragem.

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
* **Derivadas (`CLM-F01..F09`).** Regra da potência, `sin`, cadeia aninhada (`exp(-x²)`), `log(x)`
  (DEC-04), `tan` → `pow(cos(x),-2)` (DEC-06/INT-06: "sec² = cos⁻²… sec/csc como Kind é INT-06, forma
  aqui via pow(-2)"), produto+soma, `sqrt` e `arcsin` pelos mesmos padrões de forma.
* **Integrais definidas (`CLM-ID01..ID12`) — CAL-001, a família mais carregada de regressão.** FTC não
  atravessa polo interior: `x^-2`, `x^-4`, `x^-3` em `[-1,1]` → `divergent`; `1/x` em `[-1,1]` →
  `principal_value_only` ("status distingue caminho"); `CLM-ID05` responde à pergunta armadilha do
  comentário ("polo interior fora do intervalo? NÃO — 1∈(-1,1): divergente"); vizinhos POSITIVOS fecham
  com valor exato (`CLM-ID06 [−1/x]₁² = 1/2`, `CLM-ID07 = −3/8`, `CLM-ID08 ∫₀³x² = 9`,
  `CLM-ID11 partes`); polo na extremidade → `divergent` (não PV-only: "lado único exclui PV bilat.");
  `CLM-ID09` repina que FTC com polo na extremidade fecha exato; `CLM-ID12` é o repin `[DEF-EVAL]`
  INT-04 — antes `unevaluated`, agora fecha por FTC-exata `1-cos(1)`, com decimal mpmath anotado
  (0.459697694131860285440585536316). Único caso `ausencia:true` da área: `CLM-ID09b` ("GAP medido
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
  completa Q(x)+Σ Kᵢ/(x−rᵢ)); known_defect ALG-001 removido no lote da correção"; julgamento por
  `verify_net_cases.py (x=4: original-apart = 1 EXATO; mpmath dps=60)`. `ALGN-R02` é o golden repinado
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

1. **Caso novo needing oráculo NÃO vira ctest solto nem script avulso** (M5): entra na tabela `NetCase`
   da área certa e é julgado pelo gate único `net_external_verify` via `--emit`.
2. Adicionar uma linha na tabela `<area>::kCases` usando a fábrica da categoria; contar é automático
   (`sizeof/sizeof`), não há contagem manual.
3. Preencher `CaseMeta.decisao` com o DEC/N-x/ID de auditoria exercitado (R6 permite prosa livre nas
   descrições; ids mantêm o caso achável quando a decisão mudar) e `verificador` com quem julga de fora
   (normalmente `verify_net_cases.py`, ou `verify_solve.py`/`verify_calculus.py` quando o comentário
   aponta essa família).
4. Ausência esperada → `ausencia = true`. Defeito catalogado → `known_defect = "<ID>"`, sempre com o
   esperado sendo o valor CORRETO. Nunca usar esses campos para esconder valor falso publicado.
5. Campos `id`, `categoria`, `known_defect` e os tokens `GAP`/`[KNOWN-DEFECT:ID]` são imunes a renomeação
   (R5); rótulos de GRUPO fora do corpus seguem R1.
6. Esperado calculado POR OUTRO MEIO (M1): racionais exatos à mão, decimais/trig contra a stdlib do host,
   magnitudes altas por mpmath/SymPy ≥50 dígitos, ou substituição direta onde fecha simbolicamente.
7. Se o esperado mudou porque uma decisão landeou, atualize o DADO (`esperado`) e cite o ID na `decisao`
   — e se o verificador externo discordar, o remédio é `EXPECTATION-BAD` ⇒ corrigir o dado, "nunca calar
   o verificador".