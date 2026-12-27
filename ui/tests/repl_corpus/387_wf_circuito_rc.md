# 387 — Descarga de capacitor (engenharia elétrica)

**Problema.** Capacitor C com resistência R: RC·V' + V = 0, com RC = 1 s.
Gabarito: V(t) = V0·e^(−t); V0 = 10 → V(1) ≈ 3.678794, V(2) ≈ 1.353353,
V(5) ≈ 0.067379.

**Passos.** `dsolve(D(V,t)+V==0, V, t)` (forma constcoef) e avaliação
numérica da família em t = 1, 2, 5 via `numv`. (Desde 26/dez, ver corpus
472 `dsolve_ivp` para a porta de condições iniciais.)

**Resultado.** Correto em todos os passos. A forma `exp(-t) * C1` é a
família; na época deste caso a condição inicial entrava por substituição
numérica no workflow (não havia porta de condição inicial nomeada em
`dsolve`). **Fechado em 2026-12-26 (`ff120989`, corpus 472 `dsolve_ivp`):**
`dsolve` aceita condições iniciais e fixa as constantes; o texto acima é
histórico do caso.
