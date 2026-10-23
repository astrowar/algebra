# TODO: Funções Algébricas do CAS

Baseado no mapeamento do documento `@Funcoes_Algebricas_CAS.md`. Este arquivo rastreia as interfaces matemáticas públicas que ainda estão pendentes de implementação no motor do projeto. O núcleo algébrico fundamental (Simplify, Factor, Expand, Cancel, TrigReduce, etc.) já está finalizado, restando componentes avançados.

> A seção antiga de **Inspeção de Árvore e Extração** (`Exponent`, `Numerator`,
> `Denominator`, `Part`, `Short`) foi concluída e removida em 2026-10-21.
> Implementada em `include/algebra/manipulation/parts.hpp`,
> `include/algebra/manipulation/coefficient.hpp` (`exponent`) e
> `Expr::short_print` (`include/algebra/expr/expr.hpp`); documentação em
> `API.md` § "AST Inspection and Extraction".
>
> Lacunas de capacidade das funções que **já existem** (factor, solve,
> solve_system, derivative, simplify, check_equality) foram movidas para
> `TODO_CAPACIDAD.md`.

> Passagem estrutural nova, 2026-10-23: **`simplify_low`** (`include/algebra/simplify_low.hpp`)
> — a metade não semântica do `simplify`, exposta para ser usada dentro de outras
> transformações (`expand` chama-a antes do `simplify` final). Não é uma função do CAS da
> lista abaixo: não cancela, não reescreve funções, não dobra constantes. Ver `API.md`.

## 1. Conversões Formais e Trigonométricas
Estes exigem regras novas de reescrita que escapam das rotinas estritamente reais ou polinomiais:
- [ ] **`ExpandAll(expr)`**: Versão profunda do `expand()`. A normalização estrutural que
  ela vai querer já existe como API — `simplify_low` (`<algebra/simplify_low.hpp>`,
  2026-10-23): somas planas com um sinal por termo, fatores e potências fundidos, termos
  semelhantes unidos. O que falta ao `ExpandAll` é a *distribuição sob `Pow`* e a repetição
  até ponto fixo, não a arrumação do resultado.
- [ ] **`TrigFactor(expr)`**: Fatoração orientada a identidades trigonométricas, diferente do fatorador polinomial padrão.
- [ ] **`TrigToExp(expr)`**: Reescrita de seno/cosseno hiperbólico e circular na forma exponencial imaginária de Euler.
- [ ] **`ExpToTrig(expr)`**: Oposto ao TrigToExp.
- [ ] **`PowerExpand(expr)`**: Canal de simplificação relaxada para $\log(a^b) \to b\log(a)$ e $(ab)^c \to a^cb^c$ desconsiderando ramificações multivariadas. Exige ser exposto à parte do `simplify_elementary` para não envenenar a camada de igualdade rigorosa.

## 2. Extensões Funcionais e Domínios
Requerem suporte algorítmico profundo e expansão do motor semântico (EqualityContext / Domain Analysis):
- [ ] **`FunctionExpand(expr)`**: Expansão de funções matemáticas especiais usando identidades.
- [ ] **`ComplexExpand(expr)`**: Operar assumindo bases complexas. Atualmente, o sistema rejeita semântica não real estrita.
- [ ] **`Element(x, domain)`**: Sintaxe declarativa de suporte a regras de teoria dos conjuntos, servindo como uma abstração para além da string `"x > 0"`.

## 3. Operadores com plano escrito mas sem código
- [ ] **`integrate(expr, x)`**: integração indefinida univariada. O projeto completo está em `Plano_Integracao_Simbolica.md` (contrato matemático, `IntegrationResult` com eixos Completion/StopReason/Validation/Coverage, pipeline de despacho e tabela de regras iniciais). Não existe **nenhum** código: `grep -rn integrate src include` retorna vazio. Pré-requisito para a etapa racional do plano: divisão/GCD multivariados (`TODO_POLYNOMIAL.md` §1).
- [ ] **`ReplaceRepeated` / travessia top-down no motor de rewrite**: hoje só bottom-up é suportado (`include/algebra/rewrite/rewrite.hpp:80`). Consequência direta: os casos **TR-05** e **TR-10** continuam marcados como `expect_deferred` em `tests/expression_rewrite_rules_tests.cpp:223,258`.
