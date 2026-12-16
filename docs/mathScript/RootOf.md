# RootOf — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_rootof.wls`, `s_ro2.wls`).

## O que faz

**`RootOf` NÃO existe no kernel 12.3.0** (`ValueQ[RootOf]` → `False`; a chamada volta inalterada). A operação real é o objeto **`Root[f&, k, alg]`**: a k-ésima raiz *exata e canonicamente isolada* do polinômio representado pela função pura `f&`. É a representação interna usada por `Solve`/`Roots` quando não há fórmula por radicais (ou quando `Cubics -> False`).

Três funções formam o "kit RootOf":

| Ferramenta | Papel |
|---|---|
| `Root[poly&, k]` | representa a raiz exata (álgebraica), com isolamento numérico |
| `ToRadicals[obj]` | tenta converter em radicais fechados; devolve o próprio `Root` se impossível |
| `RootReduce[obj]` | simplifica combinações algébricas para a forma canônica única |

```mathematica
ValueQ[RootOf]           (* -> False *)
Options[Root]            (* -> {ExactRootIsolation -> False} *)
Options[RootReduce]      (* -> {Method -> Automatic} *)
Options[ToRadicals]      (* -> {Assumptions -> Automatic, Cubics -> True, Quartics -> True} *)
```

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Root[f&, k]` | k-ésima raiz de `f`, ordenação canônica (reais primeiro crescentes, depois complexas) |
| `Root[f&, k, alg]` | raiz da parte algébrica nº `alg` do isolation (internamente `0`; `1` com `ExactRootIsolation -> True`) |
| `Root[poly, x]` | variante com polinômio explícito (aceita, mas normalize para pure function) |
| `N[root, prec]` | avaliação numérica arbitrária |
| `ToRadicals[root]` | radixal ou `Root` original |
| `RootReduce[expr]` | forma canônica de qualquer expressão algébrica |
| `MinimalPolynomial[α, x]` | polinômio mínimo de um número algébrico |

Importante: o corpo de `Root[...]&` usa obrigatoriamente o slot `#1`. Isso tem consequência prática severa (ver Peculiaridade 1).

## Opcoes / argumentos de controle

Não há `Options[RootOf]` (não existe símbolo), mas há opções reais nas três funções do kit:

### `Root[..., ExactRootIsolation -> True]`
Produz um isolation mais forte (intervalos exatos), refletido no terceiro índice:

```mathematica
Root[-1 - #1 + #1^3 & , 1, ExactRootIsolation -> True]
```
**Saida:** `Root[-1 - #1 + #1^3 & , 1, 1]`

Compare com a forma padrão `Root[-1 - #1 + #1^3 & , 1, 0]`. Os dois objetos são **iguais** sob `==`:
```mathematica
Root[-1 - #1 + #1^3 & , 1, 1] == Root[-1 - #1 + #1^3 &, 1]     (* -> True *)
```

### `ToRadicals[..., Cubics -> True, Quartics -> True, Assumptions]`
Controla a agressividade da tentativa de conversão em radicais. Padrão `True/True` (mais agressivo que `Reduce`, cujo padrão é `False`).

```mathematica
ToRadicals[Root[#^4 - 2 #^2 - 3 & , 1]]
```
**Saida:** `-Sqrt[3]`

```mathematica
ToRadicals[Root[#^3 - 2 # + 4 & , 1]]
```
**Saida:** `-2` — a "raiz irreducível" era na verdade racional.

Confirmado independentemente pelo polinômio mínimo:
```mathematica
MinimalPolynomial[Root[#^3 - 2 # + 4 & , 1], x]     (* -> 2 + x *)
```

Quarticas genuinamente irredutíveis produzem radicais longos e feios (ver E5).

### `RootReduce[..., Method -> Automatic]`
Não há alternativa documentada prática; a opção existe mas todas as tentativas de valores alternativos foram ignoradas silenciosamente neste kernel.

## Exemplos verificados

### E1 — Raiz exata + avaliacao numerica de alta precisao
```mathematica
r = Root[#^3 - # + 1 &, 1];
{r, N[r, 30]}
```
**Saida:** `Root[1 - #1 + #1^3 & , 1, 0]` e `-1.3247179572447460259609088544780973407344040569017333645341`30.`

Observe a **normalização automática**: você escreveu `#^3 - # + 1`, o kernel imprime `1 - #1 + #1^3` (ordem crescente e slots renomeados).

### E2 — Constante plástica / cube root of two
```mathematica
{Root[-2 + #1^3 & , 1], N[Root[-2 + #1^3 & , 1], 50]}
```
**Saida:** `Root[-2 + #1^3 & , 1, 0]` e `1.25992104989487316476721060727822835057025146470150798008207374682625783560316`50.`

Este é o `2^(1/3)` — note que aqui `ToRadicals` também funcionaria, mas a forma `Root` já é canônica e mais barata computacionalmente.

### E3 — Qu quintica irreducivel: sem formula por radicais
```mathematica
pr = Root[19 - 22*#1 + #1^5 & , 3];
{pr, N[pr, 20]}
```
**Saida:** `Root[19 - 22*#1 + #1^5 & , 3, 0]` e `1.85081960375549421436555009956719456383`20.`

Por Abel-Ruffini não existe expressão por radicais; `Root` é a resposta completa e rigorosa.

### E4 — RootReduce: aritmetica fecha dentro do mesmo corpo
Somando duas raízes algébricas depolinômios distintos, `RootReduce` devolve uma única raiz do produto resultante (grau 15 aqui):

```mathematica
RootReduce[Root[2 - # + #^3 & , 1] + Root[3 - # + #^5 & , 2]]
```
**Saida:** `Root[277 - 209*#1 + 44*#1^2 + 24*#1^3 + 1380*#1^4 + 149*#1^5 - 38*#1^6 - 652*#1^7 + 195*#1^8 + 25*#1^9 - 31*#1^10 + 7*#1^11 + 10*#1^12 - 5*#1^13 + #1^15 & , 2, 0]`

Outro caso clássico (identidade algébrica verificada):
```mathematica
q = Root[#^4 - 2 #^2 - 3 &, 2];
{q, RootReduce[q^2]}        (* -> Sqrt[3], 3 *)
```
Onde `q` itself normaliza para `Sqrt[3]` via `ToRadicals`, e `RootReduce[q^2]` colapsa exatamente para `3`.

Redução aninhada de potência:
```mathematica
RootReduce[Root[#^5 - # - 1 & , 2]^3 + Root[#^5 - # - 1 & , 2]]
```
**Saida:** `Root[-1 - 5*#1 - 8*#1^2 - 4*#1^3 + #1^5 & , 2, 0]`

### E5 — Quartica: radicais existem, mas sao horrorosos
```mathematica
ToRadicals[Root[#^4 - # - 1 & , 3]] // Short
```
**Saida:** `Short[-1/2*Sqrt[-4*(2/(3*(9 + Sqrt[849])))^(1/3) + ((9 + Sqrt[849])/2)^(1/3)/3^(2/3)] - ... ]`

Lição prática: prefira manter `Root` e usar `N[...]`; `ToRadicals` só convém para inspeção/imprensa.

### E6 — Teste de igualdade entre objetos algébricos
```mathematica
Root[#^3 - 2 &, 1] == Root[#^3 - 3 &, 1]       (* -> False  (decidido simbolicamente) *)
N[Root[#^3 - 2 &, 1], 30] == N[Root[#^3 - 2 &, 1], 30]   (* -> True *)
```
A primeira comparação é **decisiva** (o kernel prova desigualdade); a segunda compara floats idênticos. Nunca compare raízes algébricas por texto/impressão.

### E7 — Numerico direto de raizes de grau alto
```mathematica
N[Root[#^5 - 11 # + 6 & , 2], 40]
```
**Saida:** `0.5500311539092653943893880531536593447813728496301499551971`40.`

### E8 — Cruzamento com Solve / FindInstance (dominio real)
```mathematica
FindInstance[x^3 - x - 1 == 0, x, Reals]        (* -> {{x -> Root[-1 - #1 + #1^3 & , 1, 0]}} *)
Solve[x^3 - x - 1 == 0, x, Modulus -> 5]        (* -> {{x -> 2}} *)
```
Ou seja: fora dos radiciais os motores devolvem `Root`, e em Z_5 devolvem inteiros modulares.

## Peculiaridades (observadas no kernel 12.3.0)

1. **Substituir o argumento de `Root` QUEBRA tudo.** `Root[t^3 - t - 1 &, 1]` com `t -> 0` produz `Root[0^3 - 0 - 1 & , 1]` e dispara `Root::deg: -1 has fewer than 1 root(s) as a polynomial in #1.` O `Root` precisa continuar sendo uma pure function de `#1`; parametrizar exige envolver em `Function` e avaliar numericamente depois.
2. **Normalização de entrada visível**: `Root[#^3 - # + 1 &, 1]` imprime como `Root[1 - #1 + #1^3 & , 1, 0]` (termos reordenados). Comparações textuais falham.
3. **Terceiro índice muda com isolamento**: `Root[..., 1, 0]` padrão vs `Root[..., 1, 1]` com `ExactRootIsolation -> True`, embora os objetos sejam `==`.
4. **`ToRadicals` nem sempre consegue**, mas quando consegue pode revelar raiz racional: `Root[#^3 - 2 # + 4 &, 1]` → `-2`. Confirme sempre com `MinimalPolynomial`.
5. **`Root` NÃO é um número flutuante**: operações com ele ficam simbólicas até `N[...]` ou `RootReduce`. Somas geram polinômios de grau produto (E4) — cuidado com explosão de grau em cadeiaslongas.
6. **Sem opção de ordem personalizável**: a ordenação das raízes é canônica (primeiro as reais crescentes, depois complexas por parte real/imaginária) e não é configurável.
7. **Ordem ≠ magnitude**: `Root[..., 1]` é a primeira na ordem canônica, não necessariamente a maior em módulo.
8. **`ToNumberField[GoldenRatio, x]` falha** (`ToNumberField::nalg: x is not an explicit algebraic number`), enquanto `MinimalPolynomial[GoldenRatio, x]` → `-1 - x + x^2` funciona. Use o segundo.

## Funcoes relacionadas — comparacao

| Função | Retorno | Exato? | Radicais? | Uso |
|---|---|---|---|---|
| `Root[f&, k]` | objeto algébrico isolado | Sim | Não (por definição) | canônico, estável, barato |
| `ToRadicals[obj]` | radixal ou `obj` | Sim | Tenta | impressão/inspeção |
| `RootReduce[obj]` | forma canônica única | Sim | Não | fechar aritmética algébrica |
| `Roots[eqn, x]` | `x == Root[...] \|\| ...` | Sim | conforme `Cubics/Quartics` | todas as raízes |
| `Solve[eqn, x]` | listas de regras | Sim | `Automatic` | substituições → `Solve.md` |
| `NRoots[eqn, x, p]` | cadeia `\|\|` numérica | Não | n/a | números rápidos → `NRoots.md` |
| `Reduce[eqn, x]` | fórmula lógica com `Root` | Sim | `Cubics -> False` padrão | condições → `ReduceEquations.md` |
| `MinimalPolynomial[α, x]` | polinômio mónico | Sim | — | testar racionalidade/graudo α |
| `AlgebraicNumber[rad, coeffs]` | head dedicado | Sim | opcional | raízes de sistemas |

Tabela comparativa executada (mesma cúbica `x^3 - x - 1 == 0`, raiz real = constante plástica):
```mathematica
Roots[x^3 - x - 1 == 0, x]                   (* radixal: x == (27/2 - (3*Sqrt[69])/2)^(1/3)/3 + ((9 + Sqrt[69])/2)^(1/3)/3^(2/3) || ... *)
Solve[x^3 - x - 1 == 0, x, Cubics -> False]  (* {{x -> Root[-1 - #1 + #1^3 & , 1, 0]}, {x -> Root[..., 2, 0]}, {x -> Root[..., 3, 0]}} *)
NRoots[x^3 - x - 1 == 0, x]                  (* x == -0.662358978622373 - 0.5622795120623012*I || x == ... + ...*I || x == 1.324717957244746 *)
```
Ordem canônica verificada indice a indice:
```mathematica
Table[N[Root[-1 - #1 + #1^3 &, k], 20], {k, 3}]
```
**Saída:** `{1.32471795724474602596090885447809831322`20., -0.66235897862237301298045442723904652447`20.03 - 0.5622795120623012...*I, -0.66235897862237...*I}` — reais primeiro em ordem crescente, depois o par complexo com `-Im` antes de `+Im`. O mesmo padrão se repete num quinteto (`Root[#^5 - 11 # + 6 &, k]`, k = 1..5): `-1.937..., 0.550..., 1.646...,` par complexo. Observe ainda que **`NRoots` imprime as complexas PRIMEIRO**, invertendo a ordem canônica do `Root`.
Regra prática: guarde raízes como `Root`, reduza com `RootReduce`, converta em número com `N[root, prec]`, e só use `ToRadicals` quando um humano precisa ler a fórmula.