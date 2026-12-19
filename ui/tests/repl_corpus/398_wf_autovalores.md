# 398 — Autovalores e autovetores (A1, cap. 8)

**Problema.** A = [[2,1,0],[1,2,0],[0,0,5]]. Gabarito: polinômio
característico −λ³+9λ²−23λ+15, autovalores 1, 3, 5; autovetores
(1,−1,0), (1,1,0), (0,0,1) (com normalização x = 1 no bloco 2×2).

**Encadeamento.** `det(A − λI)` gera o polinômio; `roots` extrai os
autovalores exatos; para cada λ, `solve` do bloco homogêneo com
normalização; verificação por `matmul(A, v) = λ·v` nos três casos.

**Resultado.** Correto em todos os passos, sem contornos. O REPL fecha o
workflow completo de diagonalização de matriz simétrica 3×3 com blocos
desacoplados.
