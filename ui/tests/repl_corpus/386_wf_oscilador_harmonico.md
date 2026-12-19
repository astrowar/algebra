# 386 — Oscilador harmônico simples (física)

**Problema.** Massa m=1 em mola sem amortecimento: y'' + y = 0. Gabarito:
y(x) = C1·cos(x) + C2·sin(x).

**Fonte.** EDO de coeficientes constantes (família `constcoef`); padrão
clássico de física (oscilador harmônico, mola-massas).

**Passos.** Declara `y = function(x)`; resolve por equação (2 e 3 args) e por
classe `constcoef [1,0,1], 0` (coeficientes por índice de derivada, do mais
baixo ao mais alto); verifica por diferenciação e substituição.

**Resultado.** As três rotas concordam e a verificação por substituição
(`simplify(diff(solução, x, 2) + solução)`) fecha em `0`. Achado **W1**
(corrigido): a derivada aninhada no caminho sem declarações de
`eval_expression_op` descartava `order` e calculava sempre a derivada
primeira — a correção itera `differentiate_with_reason` `order` vezes.
O golden fixa o comportamento correto.
