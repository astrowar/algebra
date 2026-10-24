# TODO: Capacidade das funções públicas já expostas

Este arquivo rastreia lacunas **algorítmicas** de operações que já existem na API pública
(`API.md` § Manipulation / Solving / Derivative, `include/algebra/manipulation/formula.hpp`)
mas retornam resultado inalterado ou `Unknown` em casos elementares. Não são funções
ausentes — essas estão em `TODO_FUNCOES_CAS.md`; dívida do subsistema polinomial está em
`TODO_POLYNOMIAL.md`.

Todos os sintomas abaixo foram **medidos em `HEAD` (2026-10-21)** compilando um programa
contra `build/libalgebra.a`; a seção final tem o reproduitor.

> **Atualização 2026-10-23 (R31):** a *ordem* dos monómios da camada polinomial era
> lexicográfica e, por isso, não translacionalmente invariante — o primeiro bloqueio de todo
> cancel/GCD multivariado. `ISSUES.md` R31 a trocou por grevlex, o que já faz
> `cancel_checked((x^2-y^2)/(x-y))` dar `x + y` com guarda `x - y`. O que continua a fechar
> as lacunas deste arquivo **não é mais a ordem, é o loop** do GCD multivariado
> (`TODO_POLYNOMIAL.md` §1b): a partir de agora um `polynomial_gcd` de `1` significa "nada
> encontrado em comum", nunca "coprimo".

---

## 1. `factor()` — fatoração square-free recursiva — **parcialmente DONE (2026-10-23)**

**Feito:** o motor recursivo (`src/manipulation/factor.cpp`) agora entrega `c · ∏ p_i^e_i`*
verificada — cada branch se multiplica de volta à entrada, então nunca sobe um fator
errado. Cobre diferença de quadrados recursiva, quadrado perfeito e raízes racionais
univariadas (com multiplicidade e conteúdo).

**Sintomas (após 2026-10-23):**
```
factor(x^2 - 1)              -> (x - 1) * (x + 1)         ok
factor(x^2 - y^2)            -> (x - y) * (x + y)         ok
factor(x^2 + 2x + 1)         -> (x + 1)^2                 ok (dobro de raiz, dobrado)
factor(x^4 - 1)              -> (x - 1)(x + 1)(x^2 + 1)    ok (recursivo; antes <unchanged>)
factor(x^3 + 3x^2 + 3x + 1)   -> (x + 1)^3                 ok (antes <unchanged>)
factor(x^2 + 2xy + y^2)      -> (x + y)^2                 ok (antes <unchanged>)
factor(2x^2 + 7x + 3)        -> 2 * (x + 1/2) * (x + 3)    ok
factor(x^2 + 1) / (x^2 - 2)  -> <unchanged>               ok (irredutível em ℚ)
```
**Ação (o que ainda falta):**
- [x] Fatoração recursiva (`x^4-1` produz três fatores) — **feito**.
- [x] Reconhecimento de potências (`x^2+2x+1` → `(x+1)^2`, não dois fatores iguais) — **feito** (fold de raízes iguais).
- [x] Fatoração multivariada de quadrado perfeito (`x^2+2xy+y^2` → `(x+y)^2`) — **feito**.
- [ ] Reabsorver o conteúdo racional nos fatores para produzir inteiros primitivos (`2*(x+1/2)` → `(2x+1)`) — a forma ainda carrega a fração no fator linear.
- [ ] Fatoração *irredutível* geral (grau ≥ 4, multivariada): hoje só os padrões acima; um quadrático/cúbico sem raiz racional em ℚ volta inalterado (correto, mas não decompõe).

## 2. `solve()` — grau ≥ 3 sem raiz racional fica em `Unknown`

**Sintomas:**
```
solve(x^3 - 6x^2 + 11x - 6, x)  -> Finite | rational_root | 3 raízes      ok
solve(x^3 + x + 1, x)           -> Unknown | "no rational roots"
solve(a*x^3 + b*x + c, x)       -> Unknown | "symbolic coefficients not supported for degree >= 3"
```
**Ação:**
- [ ] Completar o grau ≥ 3 irredutível: fórmula de Cardano (ou `RootOf` simbólico explícito) para cúbicas/quárticas numéricas — hoje o "quadratic-factor completion" (commit `69cab12`) só fecha quando sobra um fator quadrático.
- [ ] Coeficientes simbólicos em grau ≥ 3: decidir entre a fórmula paramétrica e `Partial` com motivo explícito, nunca `Unknown` silencioso (`src/solve/solve_solvers_2.cpp:19-23`).
- [ ] Reaplicar o GCD multivariado para fatorar o polinômio antes do caçador de raízes.

## 3. `solve_system()` — só sistemas 2×2

**Sintomas:** `solve_system({x+y+z-6, x-y-1, y-z-1}, {"x","y","z"})` lança
`solve_system: only 2x2 linear systems supported`.

**Ação:**
- [ ] Eliminação de Gauss para `n×n` linear (com os mesmos guards de domínio usados em Cramer 2×2).
- [ ] Detectar sistema singular / infinito (retornar `Partial`/condição, não exceção).
- [ ] Manter as frações de Cramer/Gauss reduzidas — depende do item 1 de `TODO_POLYNOMIAL.md`.

## 4. `derivative()` — Gamma ausente e saída não normalizada

**Sintomas:**
```
d/dx fact(x)      -> THROW: "derivative: fact() of non-constant requires Gamma function"
d/dx x^x          -> x^x * (x * (1 / x) + log(x))     (não simplificado: x*(1/x) → 1)
```
**Ação:**
- [ ] `Gamma`/`digamma` (ou `Unknown` reportado em vez de `throw`, ver `TODO_ROBUSTEZ_E_HIGIENE.md` §1) para `fact(f(x))`.
- [ ] Passar a saída por `simplify` (ou por um normalizador barato) antes de devolver, para que `x*(1/x)`, `1*u`, `u+0` desapareçam.
- [ ] Auditar `abs` → `sign`: o nó `sign` precisa de regras próprias de simplificação e de igualdade.

## 5. `simplify()` / camada elementar — cancelamento transcendente e regras condicionais

**Sintomas:**
```
simplify(log(x^2))            -> log(x^2)                  (exige PowerExpand / condição)
simplify(sin(2x)/(2*sin(x)))  -> sin(2*x) / (2 * sin(x))   esperado cos(x) com guard
simplify(exp(log(x)))         -> x                         ok
```
**Ação:**
- [ ] Cancelamento de fatores comuns transcendentes (2·sin x com sin 2x = 2 sin x cos x) — precisa do GCD multivariado sobre monômios que contêm `Apply`.
- [ ] `log(x^2) → 2 log|x|` só via `PowerExpand`/`refine` com condição explícita, nunca no `simplify` irrestrito (ver `D03` da matriz de fórmulas).
- [ ] Ligar o canal `refine` (condições `x>0`) ao `simplify` composto para liberar as regras de ramificação.

## 6. `check_equality()` — implicação de guards ainda não fecha

**Sintomas (vazio contexto, `SameDomain`):**
```
tan(x)*cos(x) vs sin(x)               -> Unknown "elementary identity proved;
                                          same-domain equivalence unresolved"
(x^2+2xy+y^2)/(x+y) vs x+y            -> NotEqual (DomainWitness)   correto em SameDomain,
                                          e Equal em CommonDomain — mas por cross product,
                                          não por cancelamento
```
Os `Unknown` rotulados RF-04/16/17 no roadmap do `README.md` permanecem abertos.

**Ação:**
- [ ] Provar implicação de guards de `tan`/`sec`/`csc`/`cot` (o denominador da identidade implica o domínio da expressão original) para fechar `SameDomain`.
- [ ] Fechar RF-04/16/17 (implicação de condições do Rational tier).
- [ ] Re-rodar a suite adversarial (`equality_adversarial_*`) depois de cada mudança para garantir que nenhum `Unknown` virou `Equal` sem prova.

## 7. `eliminate()` — resultant limitado e casos não polinomiais incompletos

**Sintomas:**
```
eliminate({x^2+y^2==1, y==x+1}, {y})   -> ok (substitution)
eliminate({x^7+y^7==1, y==x+1}, {y})   -> ok (substitution; resultant tem teto de grau total 6)
eliminate({sin(y)+x==0, y^2==x}, {y})  -> complete=no [incomplete]
```
**Ação:**
- [ ] Subir (ou remover documentadamente) o teto de grau total 6 do determinantal de Sylvester (`src/eliminate/eliminate_resultant.cpp`), com budget explícito.
- [ ] Eliminação com uma equação transcendente + uma polinomial: ou regra dedicada, ou `complete=no` com diagnóstico acionável.
- [ ] Projeção real (caso B13: `x^2+y^2=1` isolado → discriminante ≥ 0) — hoje depende de maquinaria de domínio real inexistente.

## 8. `cancel_checked()` — cancela pelo GCD; o alcance é o do loop, não da ordem

**Sintomas (2026-10-23, após R31):** o cancelamento multivariado passou a funcionar para
divisor de fator único, e reporta o fator cancelado como guarda `NonZero`:
```
cancel_checked((x^2-y^2)/(x-y))        -> x + y      guarda x - y      (antes: changed=false)
cancel_checked((x^2+2xy+y^2)/(x+y))    -> x + y      guarda x + y
cancel_checked((x^4-1)/(x^2-1))        -> x^2 + 1    guarda x^2 - 1
cancel_checked((x^2*y+x*y^2)/(x*y))    -> x + y      guarda x * y
cancel_checked((x^2+1)/(x+1))          -> (x^2 + 1) / (x + 1)   (coprime: inalterado)
```
O que ainda **não** cancela é o mesmo conjunto que o GCD não alcança (item 1b de
`TODO_POLYNOMIAL.md`) — a ordem já não é o limite:
```
cancel_checked((x^4-y^4)/(x^3-y^3))       -> inalterado   (fator real: x + y)
cancel_checked((x^2-y^2)/(x^2+2xy+y^2))  -> inalterado   (fator real: x + y)
```
**Ação:**
- [ ] Fechar com o GCD multivariado completo (item 1b) — até lá, `changed=false` aqui quer dizer "nada encontrado", nunca "coprimo".


---

## Reproduitor

```cpp
#include <algebra/manipulation/formula.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/solve/solve.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality.hpp>
#include <algebra/eliminate/eliminate.hpp>
```
Compilar contra o estático do projeto:
```
g++ -std=c++20 -I include probe.cpp build/libalgebra.a -o probe
```
Cada bloco de código deste arquivo corresponde a uma chamada direta da API pública
(`factor`, `solve`, `solve_system`, `derivative`, `simplify`, `check_equality(a,b,{},{})`,
`eliminate(parse_condition(...), {"y"})`). Ao fechar um item, promover o caso para
`tests/expression_formula_tests.cpp` / `expression_solve_tests.cpp` /
`expression_eliminate_tests.cpp` em vez de deixar o reproduitor solto.


---

## 10. `apart()` devolve valor errado em entradas comuns — **RESOLVIDO (2026-10-23, P0)**

`ISSUES.md` R14. Não era lacuna de recursos nem recusa legítima: a decomposição descartava
denominador numérico e a parte inteira da divisão.

| entrada | antes | agora |
|---|---|---|
| `x/2` | `x` | `x / 2` |
| `(x^2+1)/3` | `x^2 + 1` | `(x^2 + 1) / 3` |
| `x^2/x` | `x^2` | `x` |
| `x/2/y` | `1 / (2y)` | `x / 2 / y` |
| `(x^2-1)/(x-1)` | `-1 / (x - 1)` | `x + 1` |
| `1/(x*(x+1))` | — | `1 / x + -1 / (x + 1)` |
| `(3x^2+2x+1)/(x^2-1)` | — | `3 + -1 / (x + 1) + 3 / (x - 1)` |

A correção (em `src/manipulation/apart_3.cpp`; `apart_1.cpp` ficou de fora) trabalha sobre a
*fração*, não sobre uma lista de monômios: `as_fraction` recusa entrada multivariada (o
algoritmo é univariado por construção — antes ele simplesmente perdia um denominador que não
estava na variável escolhida), a parte inteira da divisão polinomial entra no resultado (o
código antigo calculava a divisão e jogava o quociente fora), as potências do mesmo fator são
mescladas antes de montar o sistema (`{x, x-1, x-1}` → `x^1 · (x-1)^2`, pois `{x, x-1}` são
chaves distintas do mesmo fator), e a matriz do sistema é montada substituindo `var` pelo
*outro fator* nos polinômios da base em vez de ler coeficientes posicionais de uma expressão
que pode não estar canônica em `var` (`(2x+1)/(x(x-1))` gerava matriz singular).

Os testes de caracterização foram apagados neste commit e substituídos por expectativas
exatas (`AP apart(...) keeps its value`); `apart` voltou ao laço numérico do gate de
propriedade, e o limiar anti-vacuidade subiu de 250 para 400 comparações.

**Sobra de capacidade (não é mais valor errado, é recusa visível):**
- [ ] fatores de grau ≥ 4 ficam sem decompor (Cardano/Ferrari ou `RootOf`);
- [ ] entrada multivariada é recusada em vez de decomposta em várias variáveis;
- [ ] raízes não reais de fatores quadráticos são recusadas (decompõe em fator quadrático
      irredutível em vez de linear com raiz real).

