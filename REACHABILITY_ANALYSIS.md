# REACHABILITY_ANALYSIS — Cobertura, alcançabilidade e código morto

Baseline: HEAD `aabc240f` (2026-12-25). Missão `cobertura.md` (Fases 2 e 6).

## Pontos de entrada

- **REPL** (primário, §2 do brief): `ui/src/session.c` (loop), `parser.c`
  (catálogo de 123 funções + comandos), `render_pretty.c`/`plot.c`.
- **Adapter** (`ui/adapter/`): `adapter_ops.cpp` (dispatch `op_*`),
  `adapter_expr_ops.cpp` (74 `if (name == …)` — R5 pendente),
  `adapter_convert.cpp` (texto→AST), `adapter_dsolve.cpp` (dsolve),
  `adapter_patterns.cpp`, `adapter_ineq.cpp`, `adapter_groebner.cpp`.
- **API pública**: 618 declarações `SYMMATH_API` em `include/symmath/`.
- **Configuração**: `host-embed`/`wsl-embed` (perfil flash, gc-sections),
  `SYMMATH_NO_EXCEPTIONS`, `SYMMATH_TRAP` hook.

## Alcance do REPL sobre a API pública

Censo por grep de palavra (referência direta em `ui/`; dispatch indireto via
tabelas/funções ponteiro pode subestimar):

- **269/618 (44%)** com caminho direto no REPL.
- **349/618 (57%)** sem referência em `ui/` — por módulo: `core` 93,
  `algebra` 52, `engine` 55, `calculus` 45, `solver` 34, `inequalities` 26,
  `numeric` 24, `linalg` 20. A maioria é: tipos (`RuleResult`, `ZeroKind`),
  construtores/fábricas de nós, diagnósticos `*_name`, e faces usadas só
  por testes da lib. API-only é legítimo (§2 do brief) quando coberto por
  testes de lib — o risco é API sem nenhuma verificação (ver inventário).

## Alcançabilidade por camada

- **Lib-only**: 86,5% das linhas de `src/` são exercidas pelas suítes
  (`build-cov`); 13,5% ficam fora (defensivo, erro, API-only, subcoberto).
- **Via REPL**: 84,7% de `src/`+`ui/` — o REPL exerce quase tudo que a
  suíte de lib exerce, exceto faces API-only (pior: `linalg/eigen.cpp`
  16% via REPL, `engine/rules.cpp` 41%).
- **Configuração-específica**: `src/internal/embedded_eh_shim.cpp` (0% —
  só compilado no perfil sem exceções), `src/core/trap.cpp` (0% — só
  dispara em entrada inválida), `src/internal/unreachable.hpp` (0% —
  guarda de invariante). Justificados; não são gaps de teste.

## Mortos e impossíveis

- **Morto confirmado e removido**: `pv_trim` (`src/algebra/polynomial.cpp`,
  namespace anônimo, zero call sites) — removido nesta missão.
- **19 funções públicas sem caller em árvore** (diagnósticos `*_name`,
  `matrix_negate`, `is_special_function` etc.): superfície legítima, sem
  caller porque o chamador é o consumidor externo ou a API futura. Não
  remover; pin de teste barato onde viável.
- **Sem prova de impossibilidade** para nenhum caminho não coberto nesta
  passada: ramos não executados foram classificados (ver inventário), não
  declarados impossíveis.
