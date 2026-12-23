### 4.2 Fachada: mundo gaussiano EXATO — REFINADO por medição (IMPLEMENTADO no Lote 1)

A proposta original era estender `NumericValue` (`variant<Rational,double,Gaussian>` com
`NumericKind::Gaussian` append-only). **Medição corrigiu o caminho**: o pin contratual
`node_budget_union` pina `sizeof(Node) <= 88 B` e o nó da AST guarda `NumericValue` na sua união
([F6]) — um terceiro alternativo cobriria TODOS os nós da floresta (o pin reproduz falha com o par
dentro; churn bytes também subiriam). Decisão registrada no espírito da casa ("medido depois desta
linha"): seguir o **precedente interno já existente** — `numeric/value.hpp` mantém
`ComplexApproximation` como irmão rastreado de `Approximation`, sem fundir tipos.

Implementado (Lote 1):

- `include/symmath/core/gaussian_value.hpp` **[FACADE] Q(i)**: `GaussianValue` imutável (par de
  Rationals normalizados), fábrica única `gaussian_value(re, im)`, operações fechadas
  `gaussian_add/sub/mul/neg/div/pow` (divisão por zero ⇒ `nullopt` nomeado), bordas declarationadas
  `gaussian_collapsed_rational` (REP01: presente só sob im==0) e `gaussian_to_double` (exige im==0).
  SEM ordenação matemática (ℂ não tem ordem total; igualdade é estrutural campo-a-campo).
- `src/internal/gauss_detail.hpp`: DONA ÚNICA da aritmética sobre `canon_rat_*`; `complex.cpp`
  deixou de ter segunda verdade (LitC virou alias de `detail::Gauss`).
- API pública do `NumericValue` INTACTA bit-a-bit (goldens preservados; contrato Node≤88B verde;
  ctest completo 21/21).

Tabela de promoção (semântica mantida; dona aritmética = detail compartilhado):

| op | Rational+Rational | Rational+Q(i) | Q(i)+Q(i) |
|---|---|---|---|
| add/sub/mul | fecha em Q | **fecha em Q(i)** (canon_rat_* por componente) | fecha |
| div | fecha se divisor≠0 | fecha (racionalização; zero ⇒ nullopt) | idem |
| pow inteiro | fecha | fecha (expoente binário determinístico) | fecha |
| ordenação | — | **NÃO existe** (NotComparable — precedência compare_values) | — |
| approx→exact | — | inexistente (D29/[B2]) | — |

Regras que preservam a disciplina:
- conversões implícitas novas NÃO existem: a porta é a fábrica explícita (disciplina das demais
  fábricas); promoção cruzada nas OPERAÇÕES fecha em Q(i);
- comparação de igualdade: par exato campo-a-campo (primo de expr_equal/LitC);
- literais de motivo novos (ex.: `find_root_start_not_rational`) entram primeiro em
  `core/failure_matrix.hpp` (append-only, norma [B1]);
- strings: nenhum literal diagnostic novo fora da matriz normativa (`docs/politica_strings.md`).
