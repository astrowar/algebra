# SHC-LIM-05 — Valores-limit não-canônicos publicados (S5 cosmético)

**Evidência:** A12 sin(x/2)/x@0 e A19 sin(x/3)/x@0 e B08 (e^{x/2}−1)/x@0 publicam
`Exists` com value = AST ["pow",[rat 2],[-1]] (=2⁻¹) em vez da forma canônica ["rat",1,2].
Numericamente idênticos (verificador dps=60 aprova), mas estruturalmente ≠ number(1,2):
consumidores que comparam `r.value == number(1,2)` (expr_equal estrutural) falham.

**Causa suspeita:** `combine_coefficients` (limit_detail.cpp ~:470) trata coeficiente
`try_rational()`; pow(2,−1) literal construído por operador / não colapsa a Rational antes
de entrar na cadeia make_mul; canon_rat_expr nunca é chamado sobre esse ramo.

**Severidade:** S5 (cosmético; zero impacto sonoro). Proposal: normalizar coefficients
racionais resultantes via canon_rat_expr sempre que todos os fatores são racionais.