# Testes de mutação do REPL (`ui/adapter` + `ui/src`)

> Registro unificado de pendências: `docs/PENDENCIAS.md` (R-01, R-02).

Harness: `tools/mutation/repl_mutate.py` — Tier 1 (`repl_c_test.py` + `ctest -E
repl_corpus`) por mutante; Tier 2 (suite completa + `repl_coverage_test.py`) só
para sobreviventes. `--parallel N` roda N workers, cada um com cópia isolada de
`ui/` + build próprio (`/tmp/repl-mut-<pid>/w<i>`); o repo nunca é mutado em
modo paralelo. Snapshot/restore com `try/finally` + rebuild limpo no sequencial.

## Resultados (linha de base: lib 45/45, UI 404/404, 5 oráculos Python verdes)

| Campanha | Mortos | Sobreviventes | Inválidos | Score |
|---|---|---|---|---|
| `adapter_expr_ops.cpp` (15 catálogo + 30 gerados) | 39 | 6 | 0 | **86,7%** |
| `adapter_ops.cpp` (30 gerados) | 27 | 18 | 0 | 60,0% |
| `ui/src/parser.c` (30 gerados) | 29 | 14 | 2 | 67,4% |
| `ui/src/session.c` (30 gerados) | 30 | 13 | 2 | 69,8% |
| Catálogo inicial R01–R15 (pré-probes) | 8 | 7 | 0 | 53,3% |

## Sobreviventes e análise

**Equivalentes / inatingíveis via REPL (evidência):**
- R12 (ordem fracionária em `deq_restore_declared`): o adaptador recusa antes
  (`derivative_order_invalid`).
- R13 (`Mul` ignorado em `deq_restore_declared`): `dsolve(x*D(y(x),x)==0, y)` e
  `dsolve(x*D(y(x),x,2)==0, y)` produzem a mesma saída com/sem o mutante.
- R14 (`copy_arg` off-by-one): mutante mais estrito; só observável em span de
  exatamente `SYM_UI_MAX_LINE` (512) — não sondado.
- `and_or_L83` (`!child.is_null() && !expr_equal(...)` → `||`): `changed` vira
  `true` sempre; o rebuild é idêntico.
- `ret_false_L37` (`e.args().empty()` → `true`): só atingível por `Fn`/`Add` de
  0 argumentos, que o parser nunca produz.
- `eq1_L162` (`rebuilt.size() == 1u` → `!= 1u`): `eval(exp(infinity))` dobra
  por outro caminho (`full_simplify`); saída idêntica com o mutante.
- `adapter_ops` L243 (`diff`) e L579 (`intg`): aridade validada em
  `session.c` (CMD table 2..3 / 2..5) antes do adaptador — defesa em
  profundidade inatingível via REPL.

**Lacunas de oráculo fechadas por novos probes (`tools/repl_c_test.py`):**
- `zero_por_infinito_preservado`, `zero_por_infinito_em_soma` → R02.
- `zero_por_potencia_segura` (`eval(0*x^2)` → 0, com `want_absent` para
  `0 * x^2`) → `and_or_L100`.
- `zero_por_inverso_aninhado` (`eval(0*(x^(-1)+1))` preservado) →
  `ret_true_L104`.
- `eval_exp_infinito` (`eval(exp(infinity))` → `+infinity`).
- `plot_simbolo_livre`, `plot_forma_nao_suportada` → R10; `teto_de_tokens` → R15.

**Restantes (`parser.c`/`session.c`/`adapter_ops`):** predominantemente
mutantes de fronteira (`plus1`/`minus1` em buffers, `SYM_UI_MAX_DEPTH`,
`SYM_UI_MAX_LINE`) e de guardas de spec-parse — observáveis apenas nos limites
exatos de capacidade ou por entradas de especificação não exercidas pelos
oráculos. Classificados como lacunas de oráculo de fronteira; matar exige
probes de capacidade exata (linhas de 512/513 chars, profundidade de aninhamento
limite), fora do escopo desta campanha.
