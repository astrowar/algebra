# Igualdade, hash e ordenação

Três conceitos separados (Fase 5):

1. **Igualdade estrutural** — `expr_equal` / `operator==`: identidade,
   payload discriminante (valor racional, bits do double, espécie,
   `FnPayload`, `RelationKind`, booleano) e filhos em ordem. Sem
   simplificação. `add(x,y) != add(y,x)`.
2. **Equivalência alfa** — `alpha_equivalent`: como (1), mas ligantes de
   `Lambda`, `Sum/Product`, `Integral`, `Series` podem ser renomeados
   consistentemente. `λ(x).x` ≡α `λ(y).y`, mas não são `expr_equal`.
3. **Equivalência matemática** — `equivalent()`: exige prova por
   canonicalização; Numeric não é provado por design.

## Hash

`expression_hash` é consistente com `expr_equal`
(`expr_equal(a,b) ⇒ hash(a)==hash(b)`): inclui os mesmos discriminantes
(bits do double, não valor aritmético) e os filhos em ordem.

## Ordenação

`structural_order` / `structural_less`: ordem total determinística por
(família, subtipo, payload, filhos lexicograficamente). O desempate por
payload inclui `RelationKind` e booleano, sem os quais `x=2` e `x<2`
empatavam. Não é ordem matemática.

Suítes: `core_node_audit_test`, `core_bound_variables_test`,
`core_property_audit_test`.
