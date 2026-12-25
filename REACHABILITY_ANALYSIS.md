# REACHABILITY_ANALYSIS — Cobertura, alcançabilidade e código morto

Baseline: HEAD `32b52bad` (2026-12-25). Missão `cobertura.md` (Fases 2 e 6).
Cobertura: `CODE_COVERAGE_BASELINE.md` (método corrigido: lib 81,2% linhas,
REPL via `ctest` 56,1% em `src/` / 84,7% em `ui/`).

## Pontos de entrada

- **REPL** (primário, §2 do brief): `ui/src/session.c` (loop), `parser.c`
  (catálogo de **123 funções** + comandos), `render_pretty.c`/`plot.c`.
- **Adapter** (`ui/adapter/`): `adapter_ops.cpp` (dispatch `op_*`),
  `adapter_expr_ops.cpp` (66 handlers `op_*` + tabela `kExprOpHandlers`, R6 executado),
  `adapter_convert.cpp` (texto→AST), `adapter_dsolve.cpp` (dsolve),
  `adapter_patterns.cpp`, `adapter_ineq.cpp`, `adapter_groebner.cpp`.
- **API pública**: **762 nomes únicos** declarados com `SYMMATH_API` em
  `include/symmath/` (1.023 ocorrências; nomes podem se repetir entre
  headers de fachada — o censo conta nomes únicos).
- **Configuração**: `host-embed`/`wsl-embed` (perfil flash, gc-sections),
  `SYMMATH_NO_EXCEPTIONS`, `SYMMATH_TRAP` hook.

## Alcance do REPL sobre a API pública

Censo por grep de palavra (referência direta em `ui/src`, `ui/adapter`,
`ui/include`, `ui/tests`, `ui/test_engine`; dispatch indireto via tabelas/
funções ponteiro pode subestimar):

- **349/762 (45,8%)** com ocorrência direta em `ui/`; **413 (54,2%)** sem
  ocorrência. Por módulo (declarações por header; nomes repetidos entre
  headers inflam a soma): `core` 137, `engine` 63, `algebra` 54,
  `solver` 40, `calculus` 48, `linalg` 25, `numeric` 24, `inequalities` 26.
  A maioria é: tipos (`RuleResult`, `ZeroKind`), construtores/fábricas de
  nós, diagnósticos `*_name`, e faces usadas só por testes da lib.
  API-only é legítimo (§2 do brief) quando coberto por testes de lib — o
  risco é API sem nenhuma verificação (ver inventário).
- **Correção da primeira passada:** as faces de autovalores/charpoly/LP
  **existem** no REPL desde `7ea7ba83` (`eigenvalues`, `eigenvectors`,
  `charpoly`, `lp_minimize`, `lp_maximize` em `parser.c` e
  `adapter_expr_ops.cpp`) — a afirmação anterior de que `eigensystem` era
  API-only estava errada. O que falta é **exercício**: nenhum caso do
  corpus (`ui/tests/repl_corpus/`) as invoca, e a cobertura via `ctest`
  do REPL em `linalg/eigen.cpp` e `linalg/linear_programming.cpp` é
  **0,0%**. O driver `tools/repl_coverage_test.py` (490 casos) as exerce;
  o corpus não.

## Alcançabilidade por camada

- **Lib-only**: 81,2% das linhas de `src/` são exercidas pelas suítes
  (`build-cov`, 41/41); 18,8% ficam fora (defensivo, erro, API-only,
  subcobertura).
- **Via REPL (`ctest` só)**: 56,1% de `src/` e 84,7% de `ui/` — o REPL via
  `ctest` exerce um subconjunto das suítes da lib (a união lib ∪ REPL é
  83,3% em `src/`, só 2,1 p.p. acima da lib). Piores em `src/` via REPL:
  `engine/` 17,3%, `linalg/` 26,9%, `numeric/` 42,5% — lacunas de corpus,
  não de face, na maioria.
- **Configuração-específica**: `src/internal/embedded_eh_shim.cpp` (0% —
  só compilado no perfil sem exceções), `src/core/trap.cpp` (0% — só
  dispara em entrada inválida), `src/internal/unreachable.hpp` (0% —
  guarda de invariante). Justificados; não são gaps de teste.

## Mortos e impossíveis

- **Morto confirmado e removido**: `pv_trim` (`src/algebra/polynomial.cpp`,
  namespace anônimo, zero call sites) — removido no commit `32b52bad`;
  suíte `math_algebra` + `contract_core` verdes após a remoção.
- **19 funções públicas sem caller em árvore** (diagnósticos `*_name`,
  `matrix_negate`, `is_special_function` etc.): re-verificado em
  2026-12-25 — definição única, zero call sites em `src/`, `ui/` e
  `tests/`. Superfície legítima, sem caller porque o chamador é o
  consumidor externo ou a API futura. Não remover; pin de teste barato
  onde viável.
- **Sem prova de impossibilidade** para nenhum caminho não coberto nesta
  passada: ramos não executados foram classificados (ver inventário), não
  declarados impossíveis.
