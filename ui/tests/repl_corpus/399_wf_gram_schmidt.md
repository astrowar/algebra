# 399 — Ortogonalização de Gram–Schmidt (A1, cap. 10)

**Problema.** Ortonormalizar v1 = (1,1,0), v2 = (1,0,1). Gabarito:
u1 = (1/√2, 1/√2, 0); proj_u1(v2) = (1/2, 1/2, 0); w = (1/2, −1/2, 1);
u2 = (1/√6, −1/√6, 2/√6); dot(u1, u2) = 0.

**Encadeamento.** `norm` de v1; `u1` fixado como binding; `project_onto`
com o próprio `u1` normalizado; resíduo por `vsub(v2, proj)` (operação de
`Vector`, não aritmética de `List`); `norm(w)`; `u2` fixado; ortogonalidade
por `dot(u1,u2) = 0` e unidade por `norm(u2) = 1`.

**Correções aplicadas (lib).** Os três atritos medidos nesta leva foram
corrigidos na lib: `rational_tree_value` colapsa `Pow(Pow(a,b),c)` e avalia
expoentes racionais exatos; `fold_product` combina potências de mesma base
e corrige o ramo `coeff==1` (devolvia o fator errado); `vector_add`/`vector_sub`
foram criados (faces `vadd`/`vsub`). `project_onto` com pivô normalizado e
`norm(u2)` agora fecham sem contornos.
