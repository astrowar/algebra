# 397 — Análise nodal de circuito (engenharia elétrica)

**Problema.** Fonte Vs = 12 V via R1 = 2 Ω até o nó A; A→terra R2 = 3 Ω;
A→B via R3 = 1 Ω; B→terra R4 = 6 Ω. Gabarito: V1 = 252/41, V2 = 216/41;
correntes I1 = 120/41, I2 = 84/41, I3 = I4 = 36/41; potência da fonte
= dissipação total = 1440/41.

**Encadeamento.** Parâmetros como bindings; KCL nos dois nós como sistema
`2×2` resolvido por `solve` consumindo os bindings; `clear` (teto de 8
bindings, W6); tensões fixadas como bindings a partir do resultado do
`solve`; correntes por lei de Ohm encadeadas; verificação de balanço de
potência em aritmética exata (`12*I1` e a soma dissipada coincidem em
`1440/41`).

**Achado de workflow.** `numv` recusa racionais exatos por disciplina
(nunca promover aproximação) — a verificação numérica decimal é o caminho
errado aqui; a igualdade exata das frações é a prova. O workflow foi
redesenhado para verificar exato.
