# 395 — Circuito RC paramétrico (engenharia elétrica)

**Problema.** Capacitor C com resistência R: RC·V' + V = 0. Com R = 10,
C = 1/10 → τ = RC = 1 s. Gabarito: V(t) = V0·e^(−t/τ), V0 = 10 →
V(1) ≈ 3.678794, V(2) ≈ 1.353353, V(5) ≈ 0.067379.

**Encadeamento.** `R` e `C` entram como parâmetros; `tau=R*C` é derivado
antes de resolver; `dsolve` consome `tau` na equação (`D(V,t)+V/tau==0`);
`V0` entra depois; os valores em t = τ, 2τ, 5τ saem de `numv(V0*exp(-k))`
encadeando `V0`.

**Resultado.** Correto em todos os passos — o encadeamento parâmetro →
derivada → EDO → avaliação funciona sem contornos. Controle positivo do
padrão "parâmetro → derivado → solver → numv".
