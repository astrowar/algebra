# Especificação do módulo de desigualdades — arbitragem do dono (dez/2026)

Base para a implementação de `Inequality Rules` no SymMath. Decisão arquitetural fundamental do dono:
**as propriedades das desigualdades NÃO são substituições simples de AST — são regras matemáticas com
pré-condições verificáveis, hipóteses e condições de validade.** Cada transformação deve produzir não
apenas uma expressão equivalente, mas também as condições suficientes que garantem sua validade.

## 1. Tipos de desigualdades

Quatro relações fundamentais: `Less (<)`, `LessEqual (≤)`, `Greater (>)`, `GreaterEqual (≥)`.
Suportar também `Equal (=)` e `NotEqual (≠)`.

```cpp
enum class Relation {
    Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual
};
```

## 2. Propriedades fundamentais

- **Reflexiva**: `a ≤ a`, `a ≥ a` verdadeiros; `a < a`, `a > a` falsos.
- **Antissimétrica**: `a ≤ b ∧ b ≤ a ⇒ a = b`.
- **Transitiva**: `a < b ∧ b < c ⇒ a < c` e todas as combinações mistas (`≤/<` em qualquer posição ⇒ `<`).
- **Totalidade** (reais): `a ≤ b ∨ b ≤ a`. **NÃO vale para complexos** — a ordem usual dos reais não
  é definida em ℂ (importante para o CAS: rota Complex não herda estas regras).

## 3. Propriedades aditivas

Adicionar/subtrair o mesmo valor preserva a desigualdade, sem exigir sinal:
`a < b ⇒ a+c < b+c`; idem não-estritas e sentidos maiores. Regra computacional:
**não é necessário verificar o sinal de c**.

## 4. Propriedades multiplicativas (núcleo do motor)

O comportamento depende do sinal do multiplicador:

| Condição | Transformação |
|---|---|
| `c > 0` | preserva o sentido |
| `c < 0` | **inverte** o sentido |
| `c = 0` | estrita colapsa (`ac = bc`); divisão inválida |

Divisão: mesmas regras, divisor ≠ 0 obrigatório. **Nunca implementar inversão de desigualdade sem
conhecer ou estabelecer a condição sobre o sinal do multiplicador.**

## 5. Operações entre duas desigualdades

`soma`: `a<b ∧ c<d ⇒ a+c < b+d`. Multiplicação só com sinais estabelecidos:
`0 ≤ a < b ∧ 0 ≤ c < d ⇒ ac < bd`; para negativos/sinais desconhecidos NÃO existe regra geral —
o CAS analisa sinais antes de transformar.

## 6. Potenciação

- Expoente ímpar positivo: estritamente crescente ⇒ preserva (`−3<2 ⇒ −27<8`).
- Expoente par: NÃO globalmente monotônico (`−5<2` mas `25>4`); só sob `0 ≤ a < b`.
- Expoente negativo/recíproco: decrescente EM CADA intervalo `(−∞,0)` e `(0,∞)`: `0<a<b ⇒ 1/a > 1/b`.
- Radiciação: índice ímpar sempre preserva; índice par exige `0 ≤ a` no domínio real.

## 7. Funções monotônicas (módulo próprio)

`f` estritamente crescente: `a<b ⇒ f(a)<f(b)`; não-decrecente preserva `≤`; decrescente inverte;
não-crescente inverte `≤`. Catálogo mínimo: x³ (ℝ↑), x² ((−∞,0]↓,[0,∞)↑), eˣ (ℝ↑), ln x ((0,∞)↑),
1/x (↓ em cada componente do domínio), √x ([0,∞)↑). Útil para transcendentais.

## 8. Valor absoluto

`|x| ≥ 0`; `|x|=0 ⇔ x=0`; `|ab|=|a||b|`; triangular `|a+b| ≤ |a|+|b|`;
`|a−b| ≥ ||a|−|b||`; `−|x| ≤ x ≤ |x|`. Transformações-chave (r ≥ 0):
`|x|<r ⇔ −r<x<r`; `|x|≤r ⇔ −r≤x≤r`; `|x|>r ⇔ x<−r ∨ x>r`; `|x|≥r ⇔ x≤−r ∨ x≥r`.

## 9. Desigualdades clássicas (repertório matemático)

Triangular; AM-GM (`(a+b)/2 ≥ √(ab)`, exige `a,b ≥ 0`); Cauchy-Schwarz;
Bernoulli (`(1+x)^r ≥ 1+rx`, `x ≥ −1, r ≥ 1`); Young (`ab ≤ aᵖ/p + b^q/q`, `a,b ≥ 0, p,q>1, 1/p+1/q=1`);
Jensen (f convexa); Hölder; Minkowski.

## 10. Composição

AND: `a < x < b` ≡ `a<x ∧ x<b`; OR: `x<a ∨ x>b`; intervalos `a ≤ x ≤ b`. Estruturas-alvo:

```cpp
struct InequalityConstraint { NodePtr lhs; Relation relation; NodePtr rhs; };
struct InequalitySystem   { std::vector<InequalityConstraint> constraints; LogicalOperator op; };
enum class LogicalOperator { And, Or };
```
Para expressões complexas: árvore lógica RECURSIVA, não um operador global único.

## 11. Regras de transformação explícitas (com pré-condições verificáveis)

AddBothSides · SubtractBothSides · MultiplyPositive · MultiplyNegative (inverte) · DividePositive ·
DivideNegative (inverte) · PowerOdd · PowerEven (condições de sinal) · ApplyIncreasingFunction ·
ApplyDecreasingFunction · AbsoluteValueExpansion · ReciprocalTransformation.

## 12. Arquitetura C++ recomendada

```
inequalities/
├── inequality.hpp            ├── properties/     (reflexivity, antisymmetry, transitivity,
├── relation.hpp              │                    additive, multiplicative, power, radical,
└── inequality_system.hpp     │                    absolute_value, monotonicity)
                              ├── transformations/(normalize, simplify, isolate_variable,
                              │                    reverse_relation, domain_analysis)
                              ├── solvers/        (linear, polynomial, rational, absolute_value,
                              │                    exponential, logarithmic, system)
                              └── analysis/       (sign_analysis, interval_analysis,
                                                  monotonicity_analysis, domain_analysis)
```

## 13. DECISÃO FUNDAMENTAL: SignAnalysis

Módulo indispensável. Classificação de expressão:

```cpp
enum class Sign { Negative, NonPositive, Zero, NonNegative, Positive, NonZero, Unknown };
```

Categorias cuidadosamente distintas; **Unknown significa que o sistema NÃO conseguiu determinar o
sinal — não que a expressão seja matematicamente indeterminada**. Exemplos:

| Expressão | Sign |
|---|---|
| 5 | Positive |
| −3 | Negative |
| 0 | Zero |
| x²+1, x∈ℝ | Positive |
| x², x∈ℝ | NonNegative |
| x | Unknown |

Aceita hipóteses: `Assume(x > 0)` ⇒ `Sign(x) = Positive` ⇒ resolve `2x<6` como `x<3` e
`−2x<6` como `x>−3` (inversão correta pelo sinal de −2).

## 14. Ordem de desenvolvimento (dono)

1. Relation + InequalityConstraint; 2. SignAnalysis; 3. regras aditivas; 4. regras multiplicativas;
5. análise de domínio; 6. potência/radiciação; 7. monotonicidade; 8. valor absoluto;
9. desigualdades polinomiais; 10. racionais; 11. transcendentais; 12. sistemas.

## Referências para validação

Hardy–Littlewood–Pólya *Inequalities*; Steele *The Cauchy-Schwarz Master Class*;
SymPy `reduce_inequalities`; Wolfram Language `Reduce`/`Solve`/`Inequality`.

**Objetivo final (leitura obrigatória):** cada transformação produz uma expressão equivalente E as
condições suficientes que garantem sua validade.