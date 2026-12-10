# Funções algébricas importantes para o CAS

Referência: [Algebraic Calculations — Wolfram Language](https://reference.wolfram.com/language/tutorial/AlgebraicCalculations.html).

Cada linha descreve uma função; os nomes seguem a referência e não indicam disponibilidade no CAS atual.

- `Expand(expr)` — Distribui produtos e expande potências inteiras não negativas de somas, produzindo uma soma de termos.
- `ExpandAll(expr)` — Aplica expansão também nas subexpressões, incluindo denominadores.
- `Factor(expr)` — Decompõe polinômios em fatores irredutíveis no domínio de coeficientes escolhido.
- `FactorTerms(expr, x)` — Extrai fatores comuns independentes de `x`, sem exigir fatoração polinomial completa.
- `Collect(expr, x)` — Agrupa os termos por potências de `x`, mantendo expressões nas demais variáveis como coeficientes.
- `Together(expr)` — Reúne uma expressão racional sobre um denominador comum.
- `Cancel(expr)` — Cancela fatores polinomiais comuns ao numerador e ao denominador; no CAS, deve conservar as restrições originais.
- `Apart(expr, x)` — Decompõe uma função racional em frações parciais em relação a `x`.
- `Simplify(expr, assumptions)` — Explora transformações usuais e escolhe uma forma de menor custo válida sob as hipóteses.
- `FullSimplify(expr, assumptions)` — Explora uma família mais ampla de transformações, incluindo identidades de funções, com maior custo computacional.
- `TrigExpand(expr)` — Expande funções trigonométricas de somas e múltiplos de ângulos em combinações de funções de argumentos mais simples.
- `TrigFactor(expr)` — Procura uma representação fatorada de expressões trigonométricas.
- `TrigReduce(expr)` — Converte produtos e potências trigonométricas em combinações de funções de somas ou múltiplos de ângulos.
- `TrigToExp(expr)` — Converte funções trigonométricas e hiperbólicas em expressões com exponenciais complexas.
- `ExpToTrig(expr)` — Converte expressões exponenciais em formas trigonométricas ou hiperbólicas quando aplicável.
- `FunctionExpand(expr)` — Aplica identidades para transformar funções especiais e outras funções, respeitando condições e ramos.
- `ComplexExpand(expr)` — Expande expressões complexas assumindo variáveis reais por padrão, com indicação explícita das variáveis complexas quando necessário.
- `PowerExpand(expr)` — Aplica identidades formais de potências, raízes e logaritmos que podem exigir hipóteses adicionais e não devem integrar o canal rigoroso sem validação.
- `Coefficient(expr, x, n)` — Extrai o coeficiente de `x^n`, inclusive quando o polinômio ainda não está explicitamente expandido.
- `Exponent(expr, x)` — Obtém o maior expoente de `x` presente na expressão polinomial.
- `Numerator(expr)` — Obtém o numerador da representação racional atual; não reúne automaticamente uma soma de frações.
- `Denominator(expr)` — Obtém o denominador da representação racional atual; use `Together` antes quando desejar um denominador comum.
- `Part(expr, n)` — Acessa uma parte estrutural da expressão; no AST binário do CAS, o contrato deve distinguir filhos de termos algébricos achatados.
- `Element(x, domain)` — Expressa uma hipótese de pertencimento, como `x` real, inteiro ou primo, para orientar regras condicionais.
- `Short(expr, n)` — Produz uma visualização abreviada da expressão, sem modificar sua árvore ou seu significado.

No CAS, transformações que removem singularidades devem devolver restrições ou exigir sua comprovação; suporte a números complexos e funções especiais depende de extensões à arquitetura atual.
