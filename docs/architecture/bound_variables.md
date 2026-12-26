# Variáveis ligadas

Ligantes reais no núcleo:

| Nó | Ligante | Corpo | Partes livres |
|---|---|---|---|
| `Lambda` | parâmetros (todos menos o último filho) | último filho | — |
| `Sum` / `Product` | `arg1[0]` (lista índice, inferior, superior) | `arg0` | inferior, superior |
| `Integral` | `arg1` (variável) | `arg0` | limites (`arg2`, `arg3`) |
| `Series` | `arg1` (variável) | `arg0` | ponto de expansão, ordem |
| `Limit` | `arg1` (variável) | `arg0` | — (fábrica `limit_term`) |
| `RootOf` | polinômio interno (átomo opaco; dummy ligada) | — | índice (`arg1`) |

Tabela única de ligantes de cálculo: `src/internal/binders.hpp`
(`calculus_binder`), consumida por `free_symbols`, `mentions_symbol`,
`substitute`, `alpha_equivalent`, `term_apply` e `arith_fold`.

Regras implementadas:

- `mentions_symbol`, `has_free_symbol`, `free_symbols_of` (fachada pública
  `core/free_symbols.hpp`) respeitam todos os ligantes acima; `RootOf` é
  opaco (polinômio interno nunca é descido).
- `substitute` nunca substitui o ligante no corpo; aplica todas as
  substituições às partes livres. Em `Lambda` **e nos binders de cálculo**,
  se um `to` contém livremente um parâmetro/ligante, ele é renomeado via
  `IdentifierGenerator` (ex.: `λ(x).x+y`, `y→x` ⇒ `λ(x#0).x#0+x`).
- `Hold`/`Inactive` não são atravessados por `substitute`/`simplify`/`transform`.
- `alpha_equivalent` compara corpos sob a correspondência ligante↔ligante.
- `Derivative` não tem ligante explícito (ordens em lista).

Suíte: `tests/core_bound_variables_test.cpp`.
