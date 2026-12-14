# Schema dos casos da rede de testes (tabelas C++ canônicas)

Os casos vivem como TABELAS C++ em `tests/net/net_corpus.hpp` (uma tabela estática por família:
`table_equivalence`, `table_solve`, `table_calculus`, `table_series`, `table_algebra`,
`table_holdout`), construídas pelas fábricas tipadas de `tests/net/case_runner.hpp`
(`make_eq`, `make_solve`, `make_limit`, …). Antes existiram seis corpus JSONL em `tests/data/`
carregados em runtime via `SYMMATH_NET_DATA_DIR`; foram migrados caso-a-caso na missão
"simplificar" (saídas `--emit` provadamente BYTE-IDÊNTICAS nas 158 linhas) e os arquivos foram
removidos — **esta tabela é a fonte canônica, não há segunda cópia**.

O formato abaixo descreve os CAMPOS LÓGICOS do caso (agora representados pelos campos do struct
`NetCase`). O mesmo formato lógico continua sendo o que o verificador externo independente
(`tools/audit/verify_net_cases.py`) consome: o runner emite UMA linha JSON por caso no modo
`--emit`, com chaves idênticas às do antigo JSONL.

## Campos obrigatórios

| Campo | Tipo | Significado |
|---|---|---|
| `id` | string | identificador único (prefixos por área: EQN-, SLV-, CLM-, SER-, ALGN-, H-) |
| `categoria` | string | julgador executado pelo runner (tabela abaixo) |
| `entrada` | objeto | parâmetros do caso na DSL (abaixo) |
| `esperado` | objeto | veredito esperado (campos dependem da categoria) |
| `verificador` | string | quem julga a linha de fora (normalmente verify_net_cases.py) |

## Campos opcionais

| Campo | Semântica |
|---|---|
| `decisao` | DEC-xx / N-x / ID de auditoria que o caso exercita — muda de esperado-ausência para esperado-valor quando a decisão landear, sem reescrever o teste |
| `nota` | contexto humano (origem do achado, construção do caso) |
| `ausencia: true` | recusa/AUSÊNCIA do motor conta como **GAP de completude** (registrado no log e no coverage_map), nunca falha dura. Valor ERRADO publicado continua sendo falha dura |
| `known_defect: "ID"` | o esperado é o valor CORRETO e o motor tem defeito provado catalogado; falha aqui vira `[KNOWN-DEFECT:ID]` visível no log/resumo e no emit — **nunca suprimida**. Quando o defeito for corrigido o caso passa a verificar direto |

## DSL de expressões (mesma gramática nos dois lados: C++ e SymPy)

```
expr   := term (('+'|'-') term)*          term  := factor (('*'|'/') factor)*
factor := unary ('^' power-chain)?        unary := '-'unary | atom
atom   := número[a[/b]] | símbolo | fn(...) | ( expr ) | |expr|
```
* números são sempre **racionais exatos** (`1/2`, `-3`); floats não existem no contrato;
* funções: sin cos tan exp log sqrt sinh cosh tanh arcsin arccos arctan abs floor sign pow(a,b);
* constantes: `pi`, `e`, `posinf`, `neginf`; pontos de limite usam `infinity+`/`infinity-`;
* precedência padrão: `-x^2 = -(x^2)`; `x^2/2 = (x^2)/2` (pow prende mais que divisão);
* expoente só aceita inteiro colado ou expressão entre parênteses: `x^(1/-2)` ✓, `x^2/2` ≠ x^(2/2).

## categorias → campos de `entrada`/`esperado`

| categoria | entrada | esperado | observação |
|---|---|---|---|
| `eq_true` / `eq_false` | `lhs`, `rhs` | — | `eq_false` é a parede de SOUNDNESS: aceitar aqui = defeito grave |
| `eq_cond` | `lhs`, `rhs`, `hipotese` (`"positive(x); nonzero(a)"`) | `com_hipotese`: `"true"` \| `"refuse"` | roda em DUPLA: sem hipótese sempre recusa |
| `rat_eq` | `lhs`, `rhs`, [`premissas`] | `prova`: true/false, [`contem_nonzero`: expr] | porta DEC-01(B): domínio comum publicado |
| `limit` | `f`, `var`, `point`, [`direction`], [`hipotese`] | `status`: exists/does_not_exist/bounded/unknown, [`value`] | |
| `integral_definite` | `f`, `var`, `lo`, `hi`, [`hipotese`] | `status`: closed/divergent/principal_value_only/unevaluated…, [`value`] | ConstantPolicy::None interno |
| `derivative_eq` | `f`, `var` | `value` | comparação via `equivalent()` |
| `taylor_eq` | `f`, `var`, `order` | `value` | ordem N inclui termos até x^(N-1) |
| `solve` | `eq`, `unk`, [`hipotese`] | `status`, [`count`] | raízes também saem no emit p/ julgamento externo |
| `apart_eq` | `expr` | — | esperado correto: decomposição preserva f (Q(x) incluído) — ALG-001 |
| `rule_domain_guard` | `expr` | — | reescrita deve preservar `equivalent()` ou recusar nomeada — ALG-003 |

## Execução

```bash
ctest --test-dir <build> -R net_           # corpus tabelado in-process + net_external_verify
./symmath_net_regression.exe corpus        # roda as seis famílias das tabelas
./symmath_net_regression.exe --emit saida.jsonl   # {id,categoria,decisao,known_defect,entrada,
                                     #  esperado,engine,engine_ser(s-expr),pass,gap} por linha
python tools/audit/verify_net_cases.py --selftest   # o verificador sabe falhar
python tools/audit/verify_net_cases.py emit/all.jsonl
```
Vereditos externos: `OK`, `GAP` (gap_flag), `KNOWN-DEFECT-HIT` (sob marca), `EXPECTATION-BAD`
(o caso está errado — corrige-se o DADO, nunca cala-se o verificador), `DEFECT` (motor publicou
algo falso — alarme), `UNKNOWN` (fora do orçamento do julgador, rotulado).
## Nomenclatura (padronização)

Os campos deste schema (`id`, `categoria`, `known_defect`, tokens `GAP`/`[KNOWN-DEFECT:ID]`) são
**imunes à regra R1 de nomenclatura** (`tests/CONVENTIONS.md`): o runner os reimprime verbatim no
emit JSONL julgado por `tools/audit/verify_net_cases.py` — renomear campo/valor interno do corpus
quebraria o verificador externo. Rótulos de GRUPO fora do corpus seguem R1 (snake_case ASCII);
os ids do corpus mantêm seus prefixos históricos por área (EQN-, SLV-, CLM-, SER-, ALGN-, H-).
