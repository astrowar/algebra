# 387 — Descarga de capacitor (engenharia elétrica)

**Problema.** Capacitor C com resistência R: RC·V' + V = 0, com RC = 1 s.
Gabarito: V(t) = V0·e^(−t); V0 = 10 → V(1) ≈ 3.678794, V(2) ≈ 1.353353,
V(5) ≈ 0.067379.

**Passos.** `dsolve(D(V,t)+V==0, V, t)` (forma constcoef) e avaliação
numérica da família em t = 1, 2, 5 via `numv`.

**Resultado.** Correto em todos os passos. A forma `exp(-t) * C1` é a
família; a condição inicial entra por substituição numérica no workflow
(ver achado de design no documento de análise: não há porta de condição
inicial nomeada em `dsolve`).
