# 389 — Lagrange por parametrização (N2, cap. 9)

**Problema.** Maximizar f(x,y) = x²·y sob x² + y² = 1. Gabarito: máximo
2/(3√3) ≈ 0.384900 em sin²t = 1/3 (x² = 2/3, y = 1/√3).

**Passos.** Gradiente de f; tentativa direta no sistema de Lagrange
(`solve` de sistema não-linear — **recusado** `nonlinear_system_out_of_slice`,
achado W2); parametrização x = cos t, y = sin t; derivada de f(t) e
tentativa de `solve` trigonométrico (**recusado**, achado W3); substituição
s = sin t e resolução polinomial; avaliação numérica do máximo.

**Resultado.** O problema é resolvido pelo desvio paramétrico + substituição
polinomial. O REPL não resolve sistemas não-lineares nem equações
trigonométricas — o workflow documenta o caminho de contorno e as duas
recusas nomeadas (ausência honesta, não erro silencioso).
