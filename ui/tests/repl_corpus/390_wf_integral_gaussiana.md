# 390 — Integral gaussiana (N2, caps. 11–12)

**Problema.** ∫e^(−x²) dx e ∫₀¹ e^(−x²) dx. Gabarito: (√π/2)·erf(x) e
(√π/2)·erf(1) ≈ 0.746824.

**Passos.** Integral indefinida e definida exata (forma `erf`), quadratura
numérica (`n_integrate`) e tentativa de digitação (`numv(erf(1))` —
**recusado**, achado W4: `erf` não é digitado por `numv`); controle com
∫ dx/(1+x²) = arctan(x).

**Resultado.** Forma exata correta; o valor numérico só vem pela quadratura
(`n_integrate` ≈ 0.746824, com aviso honesto `goal-above-working-precision`).
Falta a porta de digitação de `erf` (e de `gamma`?) para fechar o ciclo
exato → numérico sem sair do REPL.
