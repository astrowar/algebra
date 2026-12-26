# NodeIdentity — famílias, validação e reserva

`Node::type` é `NodeIdentity { NodeFamily family; std::uint16_t subtype; }`
(`include/symmath/core/node/node_identity_fwd.hpp`). Famílias: Numeric,
Atomic, Algebraic, Functional, Evaluation, Structural, Calculus,
LinearAlgebra, Logic, Quantum — append-only, sentinela `Count` em cada enum
e em `NodeFamily`. Identidade nova entra antes de `Count` na sua família,
nunca reutilizando ordinal.

## Validação (Fase 1)

- `is_valid_family(f)`: dez famílias reais; `Count` e valores fora do enum rejeitados.
- `is_valid_subtype(f, s)`: `s < Count` da família (ordinal de `Count` = nº de
  subtipos reais); `65535` e a sentinela rejeitados. Não basta "menor que Count"
  de forma genérica — a contagem vem do enum da família.
- `is_valid(id)`: família + subtipo.
- Reservados são **válidos, não construtíveis**: Quantum inteira,
  `LinearAlgebra::Tensor`, `Numeric::SpecialFunction`.
  `is_constructible_identity(id)` = válido ∧ não reservado. `new_node()`
  (única porta de fábrica interna) rejeita não-construtíveis antes de
  construir o payload.
- Igualdade considera família **e** subtipo (default). Ordem canônica
  `<=>`: família primeiro, depois subtipo.

## Nomes

`node_identity_name` / `describe()` usam nomes estáveis `familia.subtipo`
(ex.: `calculus.derivative`, `logic.logical_op`) derivados dos enums —
nunca valores numéricos de enum em formatos persistentes.

## Registro central

`describe()` / `all_node_descriptors()` (`core/node/node_descriptor.{hpp,cpp}`)
são a única fonte de identidade + nome + propriedades + reserva.
Suíte: `tests/core_node_descriptor_test.cpp`.
