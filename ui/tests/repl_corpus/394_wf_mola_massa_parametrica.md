# 394 — Mola-massa paramétrica (física)

**Problema.** Mola m = 2, k = 8: ω = √(k/m) = 2, período T = 2π/ω = π.
Gabarito: y(t) = C1·cos(2t) + C2·sin(2t), verificada por substituição.

**Encadeamento.** `m`, `k` entram como parâmetros; `w=sqrt(k/m)` calcula ω
simbólico; `numv(w)` confirma ≈ 2; `w=2` redefinição fixa o valor numérico
para que `dsolve` feche na forma constcoef limpa; verificação por
substituição (`simplify(diff(cos(2*t),t,2)+4*cos(2*t))` → `0`); período por
`numv(2*pi/2)`.

**Achado de workflow.**
- **W9 — `dsolve` com parâmetro simbólico não simplifica a família**:
  `dsolve(D(y,t,2)+w^2*y==0,y,t)` com `w=sqrt(k/m)` devolve
  `cos(((4^(1*2^(-1)))^2)^(1/2) * t)` (e `w2=w^2` não dobra para 4).
  O contorno é redefinir o parâmetro com o valor numérico confirmado por
  `numv` — redefinição de binding é permitida e é a válvula de escape.
