# 391 — Descida do gradiente, desenrolada (N2, caps. 4 e 7)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste caso: sem constructo de iteração e `optimize` só univariada seguem abertos (W10/L-LS adjacente); W5 já corrigido neste caso.

**Problema.** Minimizar f(x,y) = x² + 3y² por descida do gradiente com passo
α = 1/6, a partir de (3,3). Gabarito: gradiente (2x, 6y); iteração 1 →
(2,0); iteração 2 → gradiente (4,0).

**Passos.** `grad` simbólico; avaliação das componentes em (3,3) por
`substitute`; atualização manual com bindings (`x1`, `y1`); reavaliação em
(2,0).

**Resultado.** Correto. Achado de design: `grad` publicava
`3 * 2 * y` em vez de `6 * y` (W5, **corrigido**: fold de coeficientes
numéricos de `Mul` nas faces de cálculo via `fold_coeffs`).

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-LIMITS).
