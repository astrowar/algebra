# 386 — Oscilador harmônico simples (física)

**Problema.** Massa m=1 em mola sem amortecimento: y'' + y = 0. Gabarito:
y(x) = C1·cos(x) + C2·sin(x).

**Fonte.** EDO de coeficientes constantes (família `constcoef`); padrão
clássico de física (oscilador harmônico, mola-massas).

**Passos.** Declara `y = function(x)`; resolve por equação (2 e 3 args) e por
classe `constcoef [1,0,1], 0` (coeficientes por índice de derivada, do mais
baixo ao mais alto); verifica por diferenciação e substituição.

**Resultado.** As três rotas concordam. A verificação por substituição
(`simplify(diff(solução, x, 2) + solução)`) **não fecha em 0** — produz
`cos(x)*C1 + cos(x)*C2 - sin(x)*C1 + sin(x)*C2`. Achado **W1** (bug de
`simplify` ao combinar a forma `Mul(-1, ·)` da saída de `diff` aninhada);
o literal equivalente sem `diff` aninhada zera corretamente. O golden fixa
a caracterização do bug, não o comportamento desejado.
