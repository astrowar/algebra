# FindInstance — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_findinst.wls`, `s_fi2.wls`).

## O que faz

`FindInstance[cons, vars, dom, n]` **existe literalmente** e procura até `n` instâncias concretas que satisfaçam as restrições dadas, no domínio indicado. Retorna listas de regras (`{{x -> ..., y -> ...}, ...}`), ou `{}` quando não encontra nenhuma (o que **não** prova insatisfatibilidade — para isso use `Reduce`).

Semântica exata observada:

- `n` omitido ⇒ pede **uma** instância (`Length@FindInstance[x y == 6, {x,y}, Integers]` → `1` solução).
- O domínio é um **argumento posicional**, não opção: `Integers`, `Rationals`, `Reals`, `Primes`, `PositiveIntegers`, `Booleans`, `Complexes`.
- Restrições podem ser **mistas**: equações + desigualdades + predicados + membership.

```mathematica
Options[FindInstance]
```
**Saída:** `{Method -> Automatic, Modulus -> 0, RandomSeeding -> 1234, WorkingPrecision -> Infinity}`

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `FindInstance[cons, vars]` | domínio padrão `Complexes`, n = 1 |
| `FindInstance[cons, vars, dom]` | uma instância em `dom` |
| `FindInstance[cons, vars, dom, n]` | até n instâncias |
| `FindInstance[cons, vars, n]` | `n` inteiros por padrão (quando o 3º arg é inteiro) |
| `FindInstance[{c1, c2}, {x, y}, Integers, RandomSeeding -> s]` | amostragem determinística controlada |
| `FindInstance[cons, vars, Modulus -> m]` | restrição em Z_m |

Tipos: restrições com head `Equal`, `Inequality`, `Element`, `PrimeQ`, boolean operators (`&&`, `||`, `\[Xor]`); variáveis como símbolos simples; devolve sempre `_List` de `_List` de regras (possivelmente vazia).

## Opcoes — `Options[FindInstance]` (4 chaves)

### 1. `Method` (padrao `Automatic`)
Curiosidade verificada: **um nome inválido é aceito sem reclamação** — `FindInstance[x^2 == 1, x, Method -> "Nope"]` → `{{x -> 1}}`. A opção é ignorada silenciosamente, exatamente como em `Reduce`.

### 2. `Modulus` (padrao `0`)
Restringe às classes residuais:
```mathematica
FindInstance[x^2 + y^2 == 3, {x, y}, Modulus -> 7]
```
**Saida:** `{{x -> 1, y -> 3}}`

```mathematica
FindInstance[x^2 == 4, x, Modulus -> 8]
```
**Saida:** `{{x -> 2}}`

Atenção: `x -> 6` também satisfaz `x^2 ≡ 4 (mod 8)`, mas só uma instância foi pedida (n default = 1). Para todas as soluções modulares use `Reduce[x^2 == 4, x, Modulus -> 8]`.

### 3. `RandomSeeding` (padrao `1234`)
Semente do gerador usado nas buscas amostrais (sobretudo em dominios infinitos/`Primes`):
```mathematica
FindInstance[a + b + c == 10, {a, b, c}, Integers, RandomSeeding -> 999]
```
**Saida:** `{{a -> 0, b -> 0, c -> 10}}`

Peculiaridade observada: em problemas pequenos e lineares a semente **não altera o resultado** (testado com 1, 999 e 7 → sempre `{{a -> 0, b -> 0, c -> 10}}`). Ela só se manifesta na amostragem de conjuntos grandes (ex.: `Primes`).

### 4. `WorkingPrecision` (padrao `Infinity`)
Precisão usada internamente nos cálculos:
```mathematica
FindInstance[x^2 == 2, x, Reals, WorkingPrecision -> 20]
```
**Saida:** `{{x -> -Sqrt[2]}}` — mantém forma exata mesmo com precisão elevada.

Com coeficientes numéricos (`N[x]^2 == 2`) o retorno é simbólico exato: `{{x -> -Sqrt[2]}}`.

## Exemplos verificados

### E1 — Inteiros com restricao mista e n pedido
```mathematica
FindInstance[x^2 + y^2 == 10 && x > y, {x, y}, Integers, 3]
```
**Saida:** `{{x -> 3, y -> 1}, {x -> 3, y -> -1}, {x -> -1, y -> -3}}`

### E2 — Racionais
```mathematica
FindInstance[x + y == 1/2 && x > 0, {x, y}, Rationals]
```
**Saida:** `{{x -> 1, y -> -1/2}}`

Note que `y` pode ser negativo despite `x > 0`; as restrições valem como foram escritas. Com ambas positivas:
```mathematica
FindInstance[x/2 + y/3 == 1 && x > 0 && y > 0, {x, y}, Rationals, 2]
```
**Saida:** `{{x -> 106/101, y -> 144/101}, {x -> 107/101, y -> 285/202}}`

### E3 — Reais
```mathematica
FindInstance[x^2 < 2, x, Reals]        (* -> {{x -> 0}} *)
FindInstance[x + y == Pi && x > 0, {x, y}, Reals]   (* -> {{x -> 1, y -> -1 + Pi}} *)
FindInstance[x + y == 1 && x > y && y > 0, {x, y}, Reals]  (* -> {{x -> 3/4, y -> 1/4}} *)
```

### E4 — Dominio padrao Complexes
```mathematica
FindInstance[x^2 + 1 == 0, x]
```
**Saida:** `{{x -> -I}}` — sem domínio declarado ele vai direto para a raiz complexa (a real não existe).

### E5 — Triplo pitagorico ordenado
```mathematica
FindInstance[x^2 + y^2 == z^2 && 0 < x < y < z < 20, {x, y, z}, Integers, 3]
```
**Saida:** `{{x -> 3, y -> 4, z -> 5}, {x -> 9, y -> 12, z -> 15}, {x -> 5, y -> 12, z -> 13}}`

### E6 — Pell (positivos, acotado)
```mathematica
FindInstance[x^2 - 2 y^2 == 1 && 0 < x < 100, {x, y}, PositiveIntegers, 3]
```
**Saida:** `{{x -> 3, y -> 2}, {x -> 17, y -> 12}, {x -> 99, y -> 70}}` — sequência de Pell, encontrada em escala crescente.

### E7 — Sem solucao no dominio
```mathematica
FindInstance[x^2 + 1 == 0, x, Reals]
```
**Saida:** `{}` — lista vazia. Distinção importante: `Reduce[x^2+1==0, x, Reals]` dá `False` (prova), `FindInstance` apenas não mostra nada.

### E8 — Booleans (XOR)
```mathematica
FindInstance[a \[Xor] b, {a, b}, Booleans, 2]
```
**Saida:** `{{a -> True, b -> False}, {a -> False, b -> True}}`

### E9 — Primes: amostragem aleatoria visivel
```mathematica
FindInstance[p < 50, p, Primes, 4]
```
**Saida:** `{{p -> 2}, {p -> 17}, {p -> 29}, {p -> 47}}` — não são os 4 primeiros primos (2,3,5,7): é uma amostra do espaço de busca, controlada por `RandomSeeding`.

### E10 — Diophantine simples
```mathematica
FindInstance[x y == 6, {x, y}, Integers, 4]
```
**Saida:** `{{x -> 6, y -> 1}, {x -> -6, y -> -1}, {x -> 3, y -> 2}, {x -> 1, y -> 6}}`

### E11 — Parametrico
```mathematica
FindInstance[a x == 1 && a != 0, {x, a}]       (* -> {{x -> 1, a -> 1}} *)
FindInstance[a b > 0 && a + b == 5, {a, b}, Integers]  (* -> {{a -> 1, b -> 4}} *)
```

## Peculiaridades (observadas no kernel 12.3.0)

1. **`Primes` NÃO combina com `PrimeQ`.** Todos estes retornaram `{}`:
   - `FindInstance[p > 10 && PrimeQ[p] && Mod[p, 6] == 1, p, Primes, 5]`
   - `FindInstance[PrimeQ[p] && p > 100, p]`
   - `FindInstance[PrimeQ[p], p, Integers, 3]`
   
   O predicado `PrimeQ` sobre uma variável livre derruba o motor. Em `Primes` a primalidade já está implícita — basta escrever `FindInstance[p < 50, p, Primes, n]`.
2. **Retorno `{}` ≠ insatisfatível.** Use `Reduce` para provar ausência.
3. **n default = 1**, silenciosamente; muitos códigos esperam todas as soluções.
4. **Amostragem, não enumeração.** As instâncias dependem de heurística/`RandomSeeding`; não há garantia de completude nem de ordem.
5. **`Method` inválido passa batido** (sem erro).
6. **Desigualdade estrita vs não-estrita** muda completamente o conjunto: `x > y` exclui soluções com `x == y` que apareceriam em `x >= y`.
7. **`FindInstance::nsmet`** aparece quando o problema é decidível porém fora do escopo dos métodos — observado em `FindInstance[x^2 - 2 y^2 == -1 && x < 1000, {x, y}, Rationals, 2]` (equação de Pell com restrição; o motor avisa "methods available to FindInstance are insufficient... or prove they do not exist") e devolve a chamada inalterada. Sem a restrição superior (`x < 1000`) a mesma equação funciona perfeitamente no domínio `Integers`.
8. **Coeficientes numericos nao degradam a saida**: `N[...]` dentro da restrição ainda devolve formas exatas quando a solução é algébrica.

## Funcoes relacionadas — comparacao

| Função | Retorno | Completude | Melhor uso |
|---|---|---|---|
| `FindInstance` | até n instâncias concretas | Amostral (não completo) | exemplos witnesses, dominios discretos |
| `FindRoot` | 1 solução numérica local | Não | Newton perto de estimativa |
| `Reduce` | fórmula lógica completa | Sim (decidido) | provar existência/não-existência |
| `Solve` | listas de regras simbólicas | Não (ramos/perde casos) | substituições exatas → `Solve.md` |
| `NSolve` | todas as raízes numéricas | Numericamente | sistemas polinomiais |
| `NRoots` | cadeia `\|\|` numérica | Todas as raízes de polinômio | → `NRoots.md` |
| `Instances`/`MinValue` | otimizadores | — | extremos sob restrições |

Comparação executada (mesma restrição, dois motores):
```mathematica
FindInstance[x^2 + y^2 == 10 && x > y, {x, y}, Integers, 3]  (* 3 exemplos *)
Reduce[x^2 + y^2 == 10 && x > y, {x, y}, Integers]           (* caracterização completa *)
```
Padrão recomendado: `Reduce` para saber **se/exatamente onde** há solução; `FindInstance` para obter **material testável** rapidamente.