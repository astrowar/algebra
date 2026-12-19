# Referência da API pública — SymMath v0.4.0

Documentação função-a-função da superfície pública de `include/symmath/**/*.hpp`.
Cada módulo público tem um doc próprio aqui; este índice é a entrada.

| Doc | Cobertura (headers) |
|---|---|
| [core_expressions.md](core_expressions.md) | `core/expression.hpp` — AST tipada, nós, fábricas, operadores |
| [core_numeros.md](core_numeros.md) | `core/{integer,rational_value,numeric_value,numeric_facade,numeric_core,interval}.hpp` — torre numérica e facade |
| [core_simbolos_hipotese.md](core_simbolos_hipotese.md) | `core/{identifier,identifier_generator,symbol,constants,attributes,assumptions,index,trap}.hpp` |
| [core_formatacao_diagnostico.md](core_formatacao_diagnostico.md) | `core/{format,head,complexity,node_invariants,failure,failure_matrix,equivalence}.hpp` |
| [algebra.md](algebra.md) | `algebra/*.hpp` — expand/factor/polynomials/racionais/simplify/structural/trig/complexos |
| [calculus.md](calculus.md) | `calculus/*.hpp` — differentiate/integrate/limit/series |
| [numeric.md](numeric.md) | `numeric/*.hpp` — value/result/roots/integrate/sum/optimize/ode/ode_advanced |
| [solver.md](solver.md) | `solver/*.hpp` — solve/algebraic/numeric/ode_exact/ode_families |
| [linalg.md](linalg.md) | `linalg/*.hpp` — matrix/solve/eigen/linear_programming |
| [engine.md](engine.md) | `engine/*.hpp` — patterns/definitions/rules/composition/traversal/limits/status |

## Convenções gerais (válidas para TODOS os módulos)

1. **Funções puras (contrato C1).** Toda operação é pura sobre valores imutáveis: sem estado
   global, sem parâmetros de saída, sem mutação de argumentos. Rotinas iterativas têm irmãs
   `*_report` / `try_*` que devolvem a mesma forma mais o motivo da parada.
2. **Ausência ≠ palpite.** Cada tipo de ausência tem UM canal nomeado:
   - `Expression()` nulo (`is_null()`) — resultado ausente;
   - exceção (`std::domain_error` via `reject()`/trap, ver `core/trap.hpp`) — entrada inválida
     na construção; sob `SYMMATH_NO_EXCEPTIONS` vira abort sem unwinding;
   - structs com `FailureKind` + literal `reason` ASCII canônico (matriz normativa em
     `core/failure_matrix.hpp`, 75 linhas fiéis ao código);
   - enums tipados por família (`IntegrationStatus`, `LimitStatus`, `SolveStatus`,
     `NumericStatus`, …) — solver/calculus NÃO usam literais, só enums + `*_name()`.
3. **Números: decimais são racionais EXATOS.** O núcleo não arredonda nada. Ponto flutuante entra
   somente pela ilha opt-in `Numeric`/`approximate()` (D29) e pelas faces `n_*`, sempre com raio de
   erro rastreado (`Approximation{value,error,bound}`).
4. **Conversões implícitas.** Só a facade `NumericValue` aceita conversão implícita
   (`int`/`long long`/`double`/`Rational`), com rótulo honesto no destino (`kind()`). Na AST,
   `double` NUNCA entra implicitamente: `number(3)`, `rational(p,q)`, ou `approximate(Numeric{d})`.
5. **Exemplos.** Todo exemplo rotulado "saída real" foi IMPRESSO pelo motor:
   os de `examples/api_tour.cpp` (gravados no próprio arquivo) ou dos probes desta missão
   (`evidence/apiref_probe.cpp`, `evidence/apiref_probe2.cpp`, linkados contra `build/libsymmath.a`).
   Nada nesta referência foi afirmado por prosa sem execução.
6. **Texto nunca é semântica.** Identidade vive em `Identifier` (token atômico) e enums; strings
   existem só nas bordas (`format()`, `*_name()` diagnósticos). Dump prefixado estável
   (`add(x,mul(2,y))`) é o formato canônico de impressão.
7. **Papéis `[FACADE]`/`[PAYLOAD]`/`[RESULT]`** conforme `docs/api_map.md`: começar pela facade
   (`NumericValue`, `NumericalResult`); payload congelado (`Integer`, `Rational`, `Numeric`,
   witnesses legados) é detalhe de armazenamento.

## Marcação de superfície (`core/api.hpp` + umbrela `symmath/symmath.hpp`)

- `SYMMATH_API` marca declaração como superfície pública consumida pelo usuário (contrato estável);
  em build estático/header-only expande para NADA (zero custo). A marca vive no header, não na prosa:
  `grep -rn 'SYMMATH_API' include/` responde "o que é contrato público". `SYMMATH_STUB` separa o que
  entra na superfície mas o motor ainda devolve a própria entrada (registros diagnósticos — ver
  [engine.md](engine.md) §status).
- O umbrella `symmath/symmath.hpp` agrega core/algebra/calculus/engine/linalg + value/roots/integrate/
  sum/optimize/ode/ode_advanced/solver numeric+solve/status — mas NÃO inclui numeric_core, interval,
  failure_matrix, trap, solver/algebraic e solver/ode_exact (ver auditoria transversal acima).

## Auditoria transversal (surpresas globais)

- **O guarda-chuva `symmath/symmath.hpp` NÃO inclui tudo**: ficam fora `core/numeric_core.hpp`
  (bordas AST↔facade), `core/interval.hpp`, `core/failure_matrix.hpp`, `core/trap.hpp`,
  `solver/algebraic.hpp` e `solver/ode_exact.hpp`. Consumidores desses papéis precisam do include
  explícito — vale anotar porque `expression.hpp` já traz `NumericValue` mas não as bordas.
- `operator<<` e iostream desaparecem no perfil `SYMMATH_NO_IO`; use `format_into` com buffer.
- Vários gates recusam por exceção com mensagem util (ex.: `even(symbol)` exige função abstrata;
  `injective` sem domínio recusa claim global). As mensagens exatas estão nos docs de módulo.