# Payload — união, ciclo de vida e accessors

`Node` carrega uma **união anônima** com um membro ativo por identidade
(`NumericValue`, `Identifier`, `FnPayload`, `ExtendedKind`, `RelationKind`,
`bool`). Construtores/destrutor de `Node` fazem placement-new e destruição
só do membro ativo, despachando por `type`. Cópia e movimento copiam/movem
só o membro ativo; atribuição de `Node` é proibida (imutabilidade após adoção).

## Accessors validados

Única porta de leitura/escrita fora do ciclo de vida:

| Accessor | Identidade | Payload |
|---|---|---|
| `numeric_value_ref()` | Numeric::Rational, Numeric::Approximate | `NumericValue` |
| `symbol_id_ref()` | Atomic::Symbol, Atomic::Constant | `Identifier` |
| `fn_payload_ref()` | Functional::Fn | `FnPayload { kind, identity }` |
| `extended_ref()` | Numeric::Extended | `ExtendedKind` |
| `relation_ref()` | Logic::Relation, Logic::LogicalOp | `RelationKind` |
| `boolean_value_ref()` | Logic::Boolean | `bool` |

Cada accessor rejeita via trap se a identidade não for a espécie do membro
(membro inativo é storage cru: lê-lo é UB). Nós estruturais sem payload
escalar não constroem/destroem nada além de `args`.

Auditoria (Fase 4): construtores ativam o membro antes de atribuição;
`new_node()` recusa identidades inválidas/reservadas; round-trip de
serialização e property tests exercem cópia/movimento implicitamente
(`rebuild_node`). Sanitizers: ver `algorithm_support_matrix.md` §CI.
