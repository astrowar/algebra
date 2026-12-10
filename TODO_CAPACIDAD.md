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

> **Atualização 2026-10-24 (R32):** o GCD multivariado deixou de ser um *loop* e passou a
> ser um GCD completo (conteúdo + parte primitiva sobre o campo de frações, Gauss), e isso
> fecha o §8 (`cancel_checked`) deste arquivo: os casos multivariados que a ordem grevlex
> alcançava mas o loop deixava para trás (`(x^2*y+x*y^2)/(x^2-y^2)`, `(x^4-y^4)/(x^3-y^3)`,
> `(x^2-y^2)/(x^2+2xy+y^2)`) agora cancelam. **Correção matemática:** o fator comum de
> `x^4-y^4` e `x^3-y^3` é `x - y` (não `x + y`: este não divide `x^3-y^3`). O que ainda
> separa um `1` genuíno de um `1` por recusa (degradação por orçamento/overflow do campo de
> frações) é o item 2 — o GCD com resultado checado.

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
factor(2x^2 + 7x + 3)        -> (2x + 1) * (x + 3)          ok (RESOLVIDO: inteiros primitivos)
factor(x^2 + 1) / (x^2 - 2)  -> <unchanged>               ok (irredutível em ℚ)
```
**Ação (o que ainda falta):**
- [x] Fatoração recursiva (`x^4-1` produz três fatores) — **feito**.
- [x] Reconhecimento de potências (`x^2+2x+1` → `(x+1)^2`, não dois fatores iguais) — **feito** (fold de raízes iguais).
- [x] Fatoração multivariada de quadrado perfeito (`x^2+2xy+y^2` → `(x+y)^2`) — **feito**.
- [x] Reabsorver o conteúdo racional nos fatores para produzir inteiros primitivos (`2*(x+1/2)` → `(2x+1)`) — **feito (2026-10-29)**: a constante de conteúdo/coeficiente líder é empurrada nos fatores (via `clear_denoms`), então `2·(x+1/2)(x+3) → (2x+1)(x+3)`.
- [ ] Fatoração *irredutível* geral (grau ≥ 4, multivariada): hoje só os padrões acima; um quadrático/cúbico sem raiz racional em ℚ volta inalterado (correto, mas não decompõe).

## 2. `solve()` — grau ≥ 3 sem raiz racional fica em `Unknown` — **DONE (2026-06-11, TDD)**

**Sintomas:**
```
solve(x^3 - 6x^2 + 11x - 6, x)  -> Finite | rational_root | 3 raízes      ok
solve(x^3 + x + 1, x)           -> Unknown | "no rational roots"
solve(a*x^3 + b*x + c, x)       -> Unknown | "symbolic coefficients not supported for degree >= 3"
```
**Ação:**
- [x] Completar o grau ≥ 3 irredutível: Cardano (cúbico: discriminante, cbrt / forma trigonométrica / raízes repetidas) e Ferrari (quártico: depressão + cúbica resolvente + Newton de refino) em `src/solve/solve_solvers_3.cpp`; `solve_higher` despacha o fator residual grau 3/4.
- [x] Coeficientes simbólicos em grau ≥ 3: `Partial` com motivo explícito ("symbolic coefficients: no parametric formula…"), nunca `Unknown` silencioso.
- [x] Reaplicar o GCD multivariado para fatorar o polinômio antes do caçador de raízes — **resolvido (2026-06-11)**: `divide_content()` em `src/solve/solve_solvers_2.cpp` dobra o `gcd_multivariate_checked` sobre os coeficientes não-nulos; quando o conteúdo é não-constante, divide todos os coeficientes (divisão exata verificada) e resolve o polinômio reduzido, com o método declarando "roots assume content != 0". Recusa do GCD (overflow/resource limit) nunca é lida como "coprime". Bônus: `split_mul_chain()` em `solve_detail_1.cpp` classifica produtos nemados que o `simplify` emite (`2 * (a * x^3)`), antes recusados como "not polynomial". Testes C11–C14.

**Notas:** raízes reais saem em double (12 dígitos) com snap para inteiros exatos; grau ≥ 5 sem raiz racional → `Partial` honesto (Abel-Ruffini). Frações escaladas para int64 com guarda de overflow via `__int128`. 16 testes novos em `tests/expression_solve_tests.cpp` (C1–C10, S1–S6) com verificação de resíduo |p(r)| < 1e-8.

## 3. `solve_system()` — só sistemas 2×2 — **DONE (2026-06-11, TDD)**

**Sintomas:** `solve_system({x+y+z-6, x-y-1, y-z-1}, {"x","y","z"})` lança
`solve_system: only 2x2 linear systems supported`.

**Ação:**
- [x] Eliminação de Gauss para `n×n` linear: pivoteamento em Racionais exatos (frações sempre reduzidas), em `src/solve/solve_2.cpp` (`try_gauss`); extração estrita de linearidade rejeita estrutura não-linear em vez de tratá-la como constante.
- [x] Detectar sistema singular / infinito / inconsistente: `err` preenchido + mapa vazio, nunca exceção ("inconsistent system", "singular system", "requires #equations == #variables").
- [x] Frações reduzidas: garantido pelo `Rational` exato (o item 1 de `TODO_POLYNOMIAL.md` não é dependência).

**Notas:** Cramer 2×2 com coeficientes simbólicos preservado como fallback. Testes S1–S6 (3×3, 4×4, frações, inconsistente, singular, #eq≠#vars).

## 4. `derivative()` — Gamma ausente e saída não normalizada

**Sintomas:**
```
d/dx fact(x)      -> THROW: "derivative: fact() of non-constant requires Gamma function"
d/dx x^x          -> x^x * (1 + log(x))               (RESOLVIDO 2026-10-29: x*(1/x)→1 no simplify)
```
**Ação:**
- [ ] `Gamma`/`digamma` (ou `Unknown` reportado em vez de `throw`, ver `TODO_ROBUSTEZ_E_HIGIENE.md` §1) para `fact(f(x))`.
- [x] **RESOLVIDO (2026-10-29)**: a normalização da saída vem do `simplify`, que agora faz cancelamento de recíprocos `u·(v/u)→v` no case `Mul` (`src/simplify/simplify.cpp`), preservando domínio (mesma política de `x/x→1`). `d/dx x^x → x^x*(1+log(x))`; `d/dx sin(exp(log x)) → cos(x)`. Testes: suite `run_reciprocal_cancellation` (RC-01/02) em `tests/expression_simplify_tests.cpp` + regressão em `tests/expression_derivative_tests.cpp`.
- [ ] Auditar `abs` → `sign`: o nó `sign` precisa de regras próprias de simplificação e de igualdade.

## 5. `simplify()` / camada elementar — cancelamento transcendente e regras condicionais

**Sintomas:**
```
simplify(log(x^2))            -> log(x^2)                  (exige PowerExpand / condição)
simplify(sin(2x)/(2*sin(x)))  -> sin(2*x) / (2 * sin(x))   esperado cos(x) com guard
simplify(exp(log(x)))         -> x                         ok
```
**Ação:**
- [x] **RESOLVIDO (2026-10-29)**: cancelamento **algebrico** de recíprocos `u·(v/u)→v` no `simplify` (case `Mul`). Distinto dos itens transcendentes abaixo, que seguem abertos.
- [ ] Cancelamento de fatores comuns transcendentes (2·sin x com sin 2x = 2 sin x cos x) — precisa do GCD multivariado sobre monômios que contêm `Apply`.
- [ ] `log(x^2) → 2 log|x|` só via `PowerExpand`/`refine` com condição explícita, nunca no `simplify` irrestrito (ver `D03` da matriz de fórmulas).
- [ ] Ligar o canal `refine` (condições `x>0`) ao `simplify` composto para liberar as regras de ramificação.

## 6. `check_equality()` — contrato de domínio preservado; implicação de guards fechada onde válida

**Sintomas (vazio contexto, `SameDomain`):**
```
tan(x)*cos(x) vs sin(x)               -> Unknown "elementary identity proved;
                                          same-domain equivalence unresolved"
(x^2+2xy+y^2)/(x+y) vs x+y            -> NotEqual (DomainWitness)   correto em SameDomain,
                                          e Equal em CommonDomain — mas por cross product,
                                          não por cancelamento
```

> **Atualização 2026-10-24:** o contrato de domínio está agora **prendido por testes de
> regressão** (`run_domain_contract`, DC-1..DC-5 em `tests/equality_domain_tests.cpp`):
> o caso `tan(x)*cos(x) vs sin(x)` continua `Unknown` no `SameDomain` vazio (a identidade
> é provada mas os domínios diferem — o guarda `cos(x) != 0` não é descarregado pelo
> contexto), vira `Equal` com `cos(x) != 0` no contexto (DC-2) e sob `CommonDomain` (DC-3);
> o cancelamento `(x^2-1)/(x-1) vs x+1` é `NotEqual` em `SameDomain` e `Equal` em
> `CommonDomain` (DC-4); e uma busca de witness esgotada nunca vira `Equal` (DC-5).
>
> A implicação de guards foi **estendida só onde matematicamente válida**: um pressuposto de
> sinal *mais forte* sobre a *mesma* expressão descarrega o guarda (`Positive(f) ⇒
> NonZero(f)`/`NonNegative(f)`; `NonNegative(f) ⇒ NonZero(f)`), em
> `guard_implied_by_context` (`src/equality/equality_detail.cpp`). Uma obrigação
> *não resolvida* continua não resolvida — nunca é fechada só porque as formas
> normalizadas casam.

**Ação:**
- [x] Prender o contrato de domínio (vazio contexto `SameDomain` → `Unknown`; contexto
      `cos != 0` → `Equal`; `CommonDomain` → `Equal`; cancelamento de singularidades;
      witness esgotado ≠ `Equal`) — **feito 2026-10-24** (DC-1..DC-5).
- [x] Melhorar a implicação de guards só onde válida (sinal mais forte ⇒ guarda na mesma
      expressão) — **feito 2026-10-24**.
- [ ] Fechar RF-04/16/17 (implicação de condições do Rational tier) — ainda aberto: casos em
      que o contexto *não* prova o guarda permanecem `Unknown` por design.
- [x] Re-rodar a suite adversarial (`equality_adversarial_*`) — **feito 2026-10-24**: nenhum
      `Unknown` virou `Equal` sem prova (0 `FAIL`).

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

## 8. `cancel_checked()` — cancela pelo GCD completo (R32) — **DONE (2026-10-23)**

**Sintomas (2026-10-23, após R31):** o cancelamento multivariado passou a funcionar para
divisor de fator único, e reporta o fator cancelado como guarda `NonZero`:
```
cancel_checked((x^2-y^2)/(x-y))        -> x + y      guarda x - y      (antes: changed=false)
cancel_checked((x^2+2xy+y^2)/(x+y))    -> x + y      guarda x + y
cancel_checked((x^4-1)/(x^2-1))        -> x^2 + 1    guarda x^2 - 1
cancel_checked((x^2*y+x*y^2)/(x*y))    -> x + y      guarda x * y
cancel_checked((x^2+1)/(x+1))          -> (x^2 + 1) / (x + 1)   (coprime: inalterado)
```
**Atualização 2026-10-24 (R32):** o GCD multivariado completo (`TODO_POLYNOMIAL.md` §1b,
ISSUES R32) fechou a lacuna que esta seção descrevia — os casos multivariados que a ordem
*grevlex* já alcançava mas o *loop euclidiano* deixava para trás agora cancelam, e a ordem
deixa de ser o limite. O divisor multivariado (e os produtos parciais que cabem num `Div`)
cancelam com guarda `NonZero`:
```
cancel_checked((x^2*y+x*y^2)/(x^2-y^2))    ->  x*y/(x-y)    guarda x + y
     (fator comum x + y; sobra x*y no num, x - y no den)
cancel_checked((x^4-y^4)/(x^3-y^3))       ->  (x^3+x^2*y+x*y^2+y^3)/(x^2+x*y+y^2)  guarda x - y
     (fator comum x - y;  x + y NAO divide x^3-y^3 — o divisor comum é x - y)
cancel_checked((x^2-y^2)/(x^2+2xy+y^2))   ->  (x - y)/(x + y)  guarda x + y
     (fator comum x + y)
```
Nota de correção matemática: o `gcd(x^4-y^4, x^3-y^3)` é `x - y`, **não** `x + y` —
`x + y` não divide `x^3-y^3 = (x-y)(x^2+xy+y^2)`. Como `x^4-y^4 = (x-y)(x+y)(x^2+y^2)`,
o único fator comum é `x - y`.

**Sobra honesta (orçamento, não mais o loop):** sobre entrada multivariada de alto grau/
muitas variáveis, o campo de frações do GCD pode inflar as denominadoras ou estourar
`int64`; nesse passo o GCD degrada para `1` — o que *aparenta* coprimo, mas é recusa por
limite, não uma prova de que não há fator. Essa distinção (completou vs recusou) é o item 2
deste trabalho (GCD com resultado checado), **agora disponível**: `CancelResult::gcd_complete`
é `true` quando o GCD completou — nesse caso `changed=false` quer dizer "coprimo/reduzido";
com `gcd_complete=false` quer dizer "nada foi provado", nunca "coprimo".
**Ação:**
- [x] Fechar com o GCD multivariado completo (item 1b, R32) — **feito 2026-10-23**: os casos
      multivariados acima agora cancelam; o que resta é a degradação por orçamento (GCD
      checado, item 2), de modo que `changed=false` nunca é lido como "coprimo".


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
- [x] fatores de grau ≥ 4 ficam sem decompor — **resolvido (2026-06-11)**: não precisa de Cardano/Ferrari; `square_free_split()` em `src/manipulation/apart_1.cpp` (iteração gcd-com-derivada) separa potências de fatores irredutíveis repetidos, ex. `(x^3+x+1)/(x^2*(x^2+1)^2)` decompõe em potências de `x^2+1`. Fatores irredutíveis *não repetidos* de grau ≥ 3 (ex. `x^3-x-1`) seguem como bloco único — correto sobre ℚ, pois a decomposição canônica não exige fatoração completa;
- [ ] entrada multivariada é recusada em vez de decomposta em várias variáveis (recusa honesta mantida por ora);
- [ ] raízes não reais de fatores quadráticos são recusadas (decompõe em fator quadrático
      irredutível em vez de linear com raiz real).


## 11. Integrais definidas — projeto futuro registrado (2026-12)

Retirado de `docs/archive/Plano_Integracao_Simbolica.md` §14 ao arquivar o plano
(superado por `Integration_v2.md`), para não enterrar trabalho registrado:

- [ ] Não implementar apenas F(b)−F(a): exigir análise do intervalo inteiro,
      continuidade/hipóteses adequadas, singularidades internas, limites laterais
      nas impróprias e convergência; separar integral usual, imprópria e valor
      principal. Casos de referência: ∫₀¹x dx = 1/2; ∫₋₁¹1/x dx não existe como
      imprópria usual (valor principal 0); ∫₋₁¹1/x² dx diverge; ∫₀¹1/√x dx = 2
      via limite. Uma primitiva local não decide esses casos sozinha.
