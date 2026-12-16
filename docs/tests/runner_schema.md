# Schema dos casos da rede de testes (tabelas C++ canônicas)

Os casos vivem como TABELAS C++ em `tests/net_corpus.hpp` (uma tabela estática por família:
`table_equivalence`, `table_solve`, `table_calculus`, `table_series`, `table_algebra`,
`table_holdout`), construídas pelas fábricas tipadas de `tests/case_runner.hpp`
(`make_eq`, `make_solve`, `make_limit`, …). Antes existiram seis corpus JSONL em `tests/data/`
carregados em runtime via `SYMMATH_NET_DATA_DIR`; foram migrados caso-a-caso na missão
"simplificar" e os arquivos foram removidos — **esta tabela é a fonte canônica, não há segunda cópia**.

> **External gate RETIRED (owner decision).** There is no external verification gate any more: the
> ctest target `net_external_verify`, the driver `tools/audit/net_verifiers.sh` and the SymPy/mpmath
> judge `tools/audit/verify_net_cases.py` are deleted, and the JSON Lines emit path (`--emit`) was
> removed from `tests/case_runner.hpp`. The project uses no JSON anywhere. Every case is now judged
> **in process**, by `run_case()` inside the C++ binary; expectations come from an independent means
> (M1) rather than from an external oracle. Do not reintroduce an emitter or an external verdict
> vocabulary.

O formato abaixo descreve os CAMPOS LÓGICOS do caso (representados pelos campos do struct
`NetCase`). Esse contrato lógico sobrevive à aposentadoria do gate: ele diz O QUE cada caso declara,
não como isso seria serializado para fora do processo.

## Campos obrigatórios

| Campo | Tipo | Significado |
|---|---|---|
| `id` | string | identificador único (prefixos por área: EQN-, SLV-, CLM-, SER-, ALGN-, H-) |
| `categoria` | string | julgador executado pelo runner (tabela abaixo) |
| `entrada` | objeto | parâmetros do caso na DSL (abaixo) |
| `esperado` | objeto | veredito esperado (campos dependem da categoria) |
| `verificador` | string | provenance of the case: which audit/checker originally derived the expectation (historical field — judging is in-process now) |

## Campos opcionais

| Campo | Semântica |
|---|---|
| `decisao` | DEC-xx / N-x / ID de auditoria que o caso exercita — muda de esperado-ausência para esperado-valor quando a decisão landear, sem reescrever o teste |
| `nota` | contexto humano (origem do achado, construção do caso) |
| `ausencia: true` | recusa/AUSÊNCIA do motor conta como **GAP de completude** (registrado no log e no coverage_map), nunca falha dura. Valor ERRADO publicado continua sendo falha dura |
| `known_defect: "ID"` | o esperado é o valor CORRETO e o motor tem defeito provado catalogado; falha aqui vira `[KNOWN-DEFECT:ID]` visível no log/resumo — **nunca suprimida**. Quando o defeito for corrigido o caso passa a verificar direto |

## DSL de expressões (gramática única, implementada uma vez)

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
| `solve` | `eq`, `unk`, [`hipotese`] | `status`, [`count`] | resíduos que não fecham internamente ficam registrados no resumo do caso |
| `apart_eq` | `expr` | — | esperado correto: decomposição preserva f (Q(x) incluído) — ALG-001 |
| `rule_domain_guard` | `expr` | — | reescrita deve preservar `equivalent()` ou recusar nomeada — ALG-003 |

## Execução

```bash
cmake -S . -B <build> -G Ninja && cmake --build <build>
ctest --test-dir <build> -R net_      # corpus tabelado, julgado DENTRO do processo
```

The only verdicts that exist now are the in-process ones produced by `case_runner.hpp`:
**pass** (`check(true, …)`), **[KNOWN-DEFECT:ID]** (the engine missed a documented defect but the
expectation is correct — reported, never suppressed), **GAP de completude** (the engine honestly
refused and the case declared `ausencia: true` — legitimate behaviour, never a hard failure) and
**hard failure** (`HA FALHAS`, printed when an expectation diverges without either channel).
The former external vocabulary (`OK` / `GAP` / `EXPECTATION-BAD` / `DEFECT` / `UNKNOWN` / `KNOWN-DEFECT-HIT`)
belonged to the retired verifier and no longer describes anything in this repository.

## Nomenclatura (padronização)

Os campos deste schema (`id`, `categoria`, `known_defect`, tokens `GAP`/`[KNOWN-DEFECT:ID]`) são
**imunes à regra R1 de nomenclatura** (`tests/CONVENTIONS.md`): são âncoras históricas citadas em
commits, docs e relatórios de auditoria, e renomeá-las quebra essa rastreabilidade. Rótulos de GRUPO
fora do corpus seguem R1 (snake_case ASCII); os ids do corpus mantêm seus prefixos históricos por área
(EQN-, SLV-, CLM-, SER-, ALGN-, H-).
