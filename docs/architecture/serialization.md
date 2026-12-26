# Serialização estrutural

`serialize_expression` / `deserialize_expression`
(`core/serialization.{hpp,cpp}`) — formato prefixado próprio:

```
nome [payload] (filho ...)
```

- `nome` é o nome estável do descritor (`calculus.integral`), nunca valor
  de enum. Nomes futuros não invalidam documentos antigos.
- Payloads discriminantes viajam explicitamente: racional decimal
  (`r:num/den`), aproximado por bits hex (`a:...`), identificador
  (`s:U:texto` / `s:G:texto`), espécie (`e:n`), `Fn` por índice de catálogo
  (`f:n`) ou identidade custom (`c:...`), `RelationKind` (`k:n`),
  booleano (`b:0|1`).
- Desserialização valida identidade construtível, payload na faixa e
  `node_invariants_hold` antes de publicar; corrupção devolve `nullopt`
  (nunca trap). Expressão nula serializa como `null`.
- O dump `format()` **não** é linguagem de entrada (DEC-50): este módulo
  é o canal de round-trip.

Suítes: `tests/core_serialization_test.cpp` (round-trip de todas as
famílias + corrupção) e `tests/core_property_audit_test.cpp`.
