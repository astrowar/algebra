# 391 — Descida do gradiente, desenrolada (N2, caps. 4 e 7)

**Problema.** Minimizar f(x,y) = x² + 3y² por descida do gradiente com passo
α = 1/6, a partir de (3,3). Gabarito: gradiente (2x, 6y); iteração 1 →
(2,0); iteração 2 → gradiente (4,0).

**Passos.** `grad` simbólico; avaliação das componentes em (3,3) por
`substitute`; atualização manual com bindings (`x1`, `y1`); reavaliação em
(2,0).

**Resultado.** Correto. Achados de design: (a) não há constructo de iteração
— o algoritmo é desenrolado à mão com bindings; (b) `grad` publicava
`3 * 2 * y` em vez de `6 * y` (W5, **corrigido**: fold de coeficientes
numéricos de `Mul` nas faces de cálculo via `fold_coeffs`); (c) `optimize`
só é univariada (`not-supported` em 2 variáveis) — a descida manual é o
único caminho multivariável hoje.
