# 399 — Ortogonalização de Gram–Schmidt (A1, cap. 10)

**Problema.** Ortonormalizar v1 = (1,1,0), v2 = (1,0,1). Gabarito:
u1 = (1/√2, 1/√2, 0); proj_u1(v2) = (1/2, 1/2, 0); w = (1/2, −1/2, 1);
u2 = (1/√6, −1/√6, 2/√6); dot(u1, u2) = 0.

**Encadeamento.** `norm` de v1; `u1` fixado como binding; `project_onto`
com pivô **não normalizado** `[1,1,0]`; `w` montado componente a
componente a partir da projeção; `norm(w)`; `u2` fixado; ortogonalidade
verificada por `dot(u1,u2) = 0`.

**Achados de workflow.**
- Sem aritmética de listas: `w=v2-proj` não avalia (sai `list(1,0,1) - proj`);
  o resíduo é montado à mão componente a componente.
- `project_onto(v2, u1)` com pivô normalizado via binding recusa
  `project_onto_pivot_unverified` (a forma `1 * (2^(1*2^(-1)))^(-1)` não
  prova não-nulidade); pivô inteiro funciona.
- `norm(u2)` com `u2` binding estoura `text_capacity_exceeded` — a
  expansão textual de vetores compostos estica demais a linha (mesma
  família de W7). A verificação por `dot` é suficiente.
