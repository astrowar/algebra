# Redução/reordenamento de funções grandes — tarefa e status

Estado verificado em HEAD `32b52bad` (2026-12-25). Origem: `docs/code_structure_audit.md` (análise de 3.398 funções; 592 com
≥25 linhas, 51 com ≥100). Esta página é o tracker da fila R1–R9. Cada item
foi feito **sem mudança de comportamento**, com a suíte completa revalidada
depois de cada um.

> Nota de build: `nproc` reporta 1 (cota de cgroup), mas a afinidade do
> processo é `0-27` e o cache do CMake já tem `CMAKE_BUILD_PARALLEL_LEVEL=8`
> (teto do projeto). Os comandos usam `-j8` — nunca `-j1` (isso anulava o
> padrão e mascarava falhas por binários defasados: `ctest` não recompila).

## Status

| # | Ação | Estado | Evidência |
|---|---|---|---|
| R1 | `operation_name` → tabela indexada pelo enum | ✅ feito | `src/engine/status.cpp`: array de 95 entradas + `static_assert` de sincronia com o enum |
| R2 | Unificar `rational_square_root` no dono `detail::exact_sqrt` | ✅ feito | `src/calculus/integrate.cpp` delega; teto `long long` removido |
| R3 | Extrair `si_taylor` de `fn_double` | ✅ feito | `src/numeric/num_detail.cpp` |
| R4 | Extrair `half_line_via_primitive` em `integrate_definite` | ✅ feito | `src/calculus/integrate.cpp`: os dois gates unilaterais (±∞) usam o helper; ordem dos gates intacta |
| R5 | Tabela de handlers para `eval_expression_op` | ✅ feito | `ui/adapter/adapter_expr_ops.cpp`: 66 handlers `op_*` + tabela `kExprOpHandlers` (87 nomes); 383/394 idêntico ao pré-refatoração |
| R6 | Extrair decisão de `classify_ode_equation` (427 linhas) | ✅ feito | `src/solver/ode_classify.cpp`: `collect_ode_terms` (coleta) + `decide_ode_class` (decisão) + orquestradora fina |
| R7 | Unificar `cauchy_bound` em `densepoly` | ✅ feito | `src/internal/dense_rat_poly.{hpp,cpp}`: dona única; `numeric/roots` converte mapa esparso → denso, `solver/root_isolation` consome direto |
| R8 | Documentar estágios das funções grandes da UI C | ⏳ pendente | `ui/src/session_cmds.c`, `render_pretty.c`, `session.c`, `plot.c` (corpos sem comentários) |
| R9 | `expand_walk`: separar scanner de token de expansor | ⏳ pendente | `ui/src/session_expand.c:229`, profundidade 11 — pior da base |

## Regressão encontrada e corrigida durante R6

A validação com binários frescos expôs uma regressão do A2 (não do R6):
`fold_rational_powers` dobrava `(-8)^(1/3) → -2` dentro de `special_derivative`,
mas a família Airy mantinha o argumento simbólico — os átomos divergiam e a
prova de resíduo de `solve_airy_layer` falhava (teste `comb_c1_airy`,
scaling b=8). Correção: canonicalizar o argumento `−K^(1/3)·x` com
`full_simplify` já na construção da família (`src/solver/ode_special.cpp`).
Lição registrada: refatorações só contam validadas com rebuild completo
(`cmake --build build -j8` antes do `ctest`).

Pins de caracterização invertidos por melhorias legítimas (não por
regressão): `BUG-COB-33` (`x²/(2x−1)²` fecha via expansão B2) e
`DI-INTEG C'` (`1/(x²+b)`, b<0 declarado, fecha via log do A3).

## Validação final (estado atual)

- `cmake --build build -j8` — limpo.
- `ctest --test-dir build -j8` — **41/41** (inclui `sympy_parity`).
- UI (`ui/build-adapter`): só as 11 falhas pré-existentes de goldens
  defasadas falham (documentadas em `ui/README.md`, "Estado medido").

## Próximos passos (R9 → R8) — pendentes em 2026-12-25 (R9: `expand_walk` em `ui/src/session_expand.c:229`; R8: sem comentários de estágios nas funções grandes da UI C)

1. **R9**: `expand_walk` — extrair o scanner de token/identificador e
   deixar a recursão de bindings numa função própria.
2. **R8** (zero risco): comentários de estágios nas funções grandes da UI C.
