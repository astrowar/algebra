# TODO: Funções Algébricas do CAS

Baseado no mapeamento do documento `@Funcoes_Algebricas_CAS.md`. Este arquivo rastreia as interfaces matemáticas públicas que ainda estão pendentes de implementação no motor do projeto. O núcleo algébrico fundamental (Simplify, Factor, Expand, Cancel, TrigReduce, etc.) já está finalizado, restando componentes avançados ou de visualização de AST.

## 1. Inspeção de Árvore e Extração
As seguintes funções precisam de interfaces em `include/algebra/expr/` ou `include/algebra/manipulation/` para expor dados aos usuários:
- [x] **`Exponent(expr, x)`**: Obter o maior expoente de `x` em uma expressão polinomial. A lógica já existe internamente no motor polinomial (grau), mas falta a API pública.
- [x] **`Numerator(expr)`**: Obter a árvore do numerador. Deve embrulhar `try_to_rational_form` ou ser um coletor estrutural.
- [x] **`Denominator(expr)`**: Obter a árvore do denominador.
- [x] **`Part(expr, n)`**: Pinçamento estrutural. Requer cuidado sobre como o AST binário se apresenta (se `n` opera nos operandos da árvore estrita ou simula um AST n-ário).
- [x] **`Short(expr, n)`**: Função de utilidade para imprimir `e->print()` truncando subárvores profundas em "...".

## 2. Conversões Formais e Trigonométricas
Estes exigem regras novas de reescrita que escapam das rotinas estritamente reais ou polinomiais:
- [ ] **`ExpandAll(expr)`**: Versão profunda do `expand()`.
- [ ] **`TrigFactor(expr)`**: Fatoração orientada a identidades trigonométricas, diferente do fatorador polinomial padrão.
- [ ] **`TrigToExp(expr)`**: Reescrita de seno/cosseno hiperbólico e circular na forma exponencial imaginária de Euler.
- [ ] **`ExpToTrig(expr)`**: Oposto ao TrigToExp.
- [ ] **`PowerExpand(expr)`**: Canal de simplificação relaxada para $\log(a^b) \to b\log(a)$ e $(ab)^c \to a^cb^c$ desconsiderando ramificações multivariadas. Exige ser exposto à parte do `simplify_elementary` para não envenenar a camada de igualdade rigorosa.

## 3. Extensões Funcionais e Domínios
Requerem suporte algorítmico profundo e expansão do motor semântico (EqualityContext / Domain Analysis):
- [ ] **`FunctionExpand(expr)`**: Expansão de funções matemáticas especiais usando identidades.
- [ ] **`ComplexExpand(expr)`**: Operar assumindo bases complexas. Atualmente, o sistema rejeita semântica não real estrita.
- [ ] **`Element(x, domain)`**: Sintaxe declarativa de suporte a regras de teoria dos conjuntos, servindo como uma abstração para além da string `"x > 0"`.
