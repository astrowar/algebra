# Tarefas P0 — migração adaptador → lib (worktrees isolados)

Origem: auditoria do adaptador (P0, valor × risco). Cada tarefa roda em
seu próprio worktree/branch a partir de `dc62680` (v2), em paralelo, sem
conflito de build. Merge depois de validados individualmente — ordem
sugerida: `p0/small` → `p0/groebner` → `p0/ode` (rebase de cada um sobre
o anterior antes do merge, pois todos tocam `ui/adapter/adapter_ops.cpp`
ou `adapter_common.h`).

Regras comuns: não commitar/pushear na branch remota sem pedido; não
tocar em `docs/livros/*`; preservar comportamento byte-a-byte (goldens e
corpus verdes); não regenerar goldens silenciosamente; ao fim, reportar
arquivos alterados e resultados.

| # | Branch / worktree | Tarefa | Validação |
|---|---|---|---|
| 1 | `p0/small` — `../wt-p0-small` | Fábrica `coth()` + usar fábricas `sech`/`csch`/`sqrt` no conversor; `eval_at_core` → API `evaluate_at_replacements` na lib | builds raiz+ui; ctest raiz+ui |
| 2 | `p0/groebner` — `../wt-p0-groebner` | `groebner_solve_system` → lib (resultado tipado, limites parametrizados) | builds; ctest raiz+ui |
| 3 | `p0/ode` — `../wt-p0-ode` | `classify_deq_equation` + helpers (monômios, Leibniz) → `classify_ode_equation` na lib | builds; ctest raiz+ui (corpus dsolve 91+) |

## Detalhes

1. **small** — `coth(a) ≡ cosh(a)·sinh(a)⁻¹` em `core/expression` ao lado
   de `sech`/`csch` (sem `FnKind` novo, sem entrada no catálogo do
   parser). `evaluate_at_replacements` em `algebra/structural.hpp`:
   um valor por `Replacement`, `simplify` opcional; `eval_at_core` vira
   wrapper fino preservando literais de recusa.
2. **groebner** — `include/symmath/algebra/groebner.hpp` +
   `src/algebra/groebner.cpp`; struct de resultado com `solutions`,
   `proven_empty`, `FailureKind`, `reason` (literais exatos atuais);
   limites `max_pairs_processed`/`max_reduction_steps` viram parâmetro
   com defaults 4096/100000. Decidir e documentar o caso
   `solutions.empty()` pós-`extract_level` (hoje recusa
   `groebner_not_zero_dimensional`). `adapter_groebner.cpp` vira wrapper.
3. **ode** — `include/symmath/solver/ode_exact.hpp` +
   `src/solver/ode_exact.cpp` (ou novo `ode_classify.cpp` no CMake);
   `OdeClassificationResult` com `OdeSpec` pronto + motivo tipado
   (substituir o `note: string` de `DeqClassification`). Caracterizar
   antes (REPL `dsolve` nas classes direct/separable/linear/constcoef/
   exact/homog/bernoulli/laplace); `deq_equation_route` vira wrapper de
   publicação. Corpus dsolve é a rede de regressão.
