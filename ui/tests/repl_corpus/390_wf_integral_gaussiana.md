# 390 — Integral gaussiana (N2, caps. 11–12)

**Problema.** ∫e^(−x²) dx e ∫₀¹ e^(−x²) dx. Gabarito: (√π/2)·erf(x) e
(√π/2)·erf(1) ≈ 0.746824.

**Passos.** Integral indefinida e definida exata (forma `erf`), quadratura
numérica (`n_integrate`) e tentativa de digitação (`numv(erf(1))` —
na época deste caso, **recusado**, achado W4: `erf` não era digitado por
`numv`); controle com ∫ dx/(1+x²) = arctan(x).

**Resultado.** Forma exata correta; o valor numérico só vinha pela
quadratura (`n_integrate` ≈ 0.746824, com aviso honesto
`goal-above-working-precision`). **Fechado em 2026-12-22 (`307f8acc`):**
`numv` digita `erf` (e `gamma`/`pi`) — o `expect.txt` deste caso já
registra `numv(erf(1))` aproximado ≈ 0.842701. Texto acima é histórico.
