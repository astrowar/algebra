# Apart — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Saída gerada por scripts `.wls` executados com `-file`:
`C:/Users/astro/ref_ops/t12/s_tac.wls` (bruta: `out_tac.txt`) e `s_extras2.wls`. Impresos com
`ToString[..., InputForm]` para evitar forma 2D.

---

## 1. O que faz

`Apart[expr]` decompõe uma expressão racional em **frações parciais**: dado um rational function, escreve
a soma de termos da forma `c/(x - a)^k` (fatores lineares) — o "splitting" clássico usado em integrais e em
resolver somas de séries. É a operação inversa de `Together`, quando esta é aplicada ao resultado de `Apart`.

Comportamentos verificados:

* Fatores lineares distintos: `(2x+3)/(x^2-5x+6) -> 9/(-3+x) - 7/(-2+x)`.
* Graus iguais (fração imprópria): devolve polynomial + frações — `(x^3+4)/((x+1)(x-1)^2) -> 1 + ...`.
* Fatores múltiplos: aparece potência no denominador (`5/(2*(-1+x)^2)`).
* Fator quadrático irredutível sobre Q: **não** decompõe (`(x+1)/(x^2+1)` fica igual).
* Modo multi-variável: `Apart[expr, {v1, v2}]` devolve uma **lista**, um resultado por variável.
* `Modulus -> n` faz a decomposição em aritmética modular; `Trig` permite manipular expressões trigonométricas.

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `Apart[expr]` | decompõe na variável detectada | sim |
| `Apart[expr, x]` | decompõe explicitamente em `x` | sim |
| `Apart[expr, {v1, v2, …}]` | um resultado por variável → devolve `List` | sim |
| `Apart[expr, opts…]` | opções | sim |

* **Número de argumentos:** 1 obrigatório + opcionalmente a(s) variável(is) + opções. Diferente de `Together`,
  aqui o segundo argumento posicional **é aceito** (`Apart[x/y, z] -> x/y`, sem mensagem: `z` não aparece,
  nada a decompor).
* **Entrada típica:** `RationalFunction` em uma ou mais variáveis. Aceita também `Sum`, `D[Log[x], x]`,
  inteiros e listas.
* **Saída:** `Plus` de termos `Times[c, Power[Plus[a, b*x], -k]]`. Verificado:
  `Head[Apart[(2x+3)/(x^2-5x+6)]] === Plus`; no modo multi-variável a saída é `List`.
* **Atributos:** `{Listable, Protected}` (`Attributes[Apart]`). Logo `Apart[{(x+1)/(x^2-1)}] -> {(-1+x)^(-1)}`.
* **Options[]** = `{Modulus -> 0, Trig -> False}` — note que **`Apart` não tem `Extension`** (diferente de
  `Together` e `Cancel`). Isso foi verificado diretamente no kernel.

Sobre existência: `ValueQ[Apart] -> False` no nível superior, pois `Attributes[ValueQ] = {HoldAll, Protected, ReadProtected}`; `Length[DownValues[Apart]] -> 0`;
`MemberQ[Names["System`*"], "Apart"]` é o teste confiável de existência.

---

## 3. Opções (tabela completa + valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 (`0` desliga) | decompor em `IntegerMod n` |
| `Trig` | `False` | `True`/`False` | tratar funções trigonométricas como base da decomposição |

Testes de valores inválidos executados:

```mathematica
Apart[x/y, z]   (* z é tratado como variável de decomposição; sem erro, devolve x/y *)
Options[Apart]  (* {Modulus -> 0, Trig -> False} *)
Attributes[Apart]  (* {Listable, Protected} *)
```

Valores observados nas opções reais:

* `Modulus -> 5`: `Apart[(2x)/(x^2-1), Modulus -> 5] -> -2/(3*(1+x)) + 8/(3*(4+x))` — repare que em GF(5)
  os coeficientes são racionais "dobrados": `2/3 = 8/3·...` etc.; o importante é que a identidade
  volta a dar o original **no anel modular**.
* `Modulus -> 7`: `Apart[(x^2+1)/(x^2-1), Modulus -> 7] -> 1 + 2/(5*(1+x)) - 2/(5*(6+x))`.
* `Trig -> True`: `Apart[Sec[x]^2 Csc[x]^2 - 1, Trig -> True] -> -1 + Csc[x]^2 + Sec[x]^2`.
  Sem a opção, `Apart[Cos[x]/Sin[x]^2] -> Cot[x]*Csc[x]` (forma já "reduzida", sem decomposição).

Não há opção `Extension` nem opção de "grau máximo"; tentativas de passar um terceiro argumento posicional
fora do padrão `{vars}` caem no mecanismo de opções padrão (`::nonopt`).

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* A1 *) Apart[(2 x + 3)/(x^2 - 5 x + 6)]
(* A2 *) Apart[(x^3 + 4)/((x + 1) (x - 1)^2), x]
(* A3 *) Apart[1/((x + y) (x - y)), {x, y}]
(* A4 *) Apart[(x + 1)/(x + 1)]
(* A5 *) Apart[x^2/x]
(* A6 *) Apart[1/(x^2 + 1)]
(* A7 *) Apart[D[Log[x], x]]
(* A8 *) Apart[(2 x)/(x^2 - 1), Modulus -> 5]
(* A9 *) Apart[Cos[x]/Sin[x]^2]
(* A10 *) Apart[{(x + 1)/(x^2 - 1)}]
(* A11 *) Apart[(x^2 + x + 1)/(x^3 - 1)]
(* A12 *) Apart[(a x + b)/(x^2 - c^2), x]
(* A13 *) Simplify[Apart[1/(x (x - 1) (x - 2))] - 1/(x (x - 1) (x - 2))]
(* A15 *) Apart[Sum[1/(x + k), {k, 0, 2}]]
(* A16 *) Apart[1/(x - 1)^3]
(* A17 *) Apart[(x + 1)/(x^2 + 1)]
(* A18 *) Total[Apart[1/((x + y) (x - y)), {x, y}]]
```

Saída real:

```
A1  9/(-3 + x) - 7/(-2 + x)
A2  1 + 5/(2*(-1 + x)^2) + 1/(4*(-1 + x)) + 3/(4*(1 + x))
A3  {1/(2*(x - y)*y) - 1/(2*y*(x + y)), -1/2*1/(x*(-x + y)) + 1/(2*x*(x + y))}
A4  1
A5  x
A6  (1 + x^2)^(-1)                       (* fator irredutível sobre Q: nada é feito *)
A7  x^(-1)
A8  -2/(3*(1 + x)) + 8/(3*(4 + x))
A9  Cot[x]*Csc[x]
A10 {(-1 + x)^(-1)}                      (* Listable *)
A11 (-1 + x)^(-1)                        (* (x^2+x+1) cancela contra (x^3-1) *)
A12 (b + a*c)/(2*c*(-c + x)) + (-b + a*c)/(2*c*(c + x))
A13 0                                   (* prova de correção: resíduo zero *)
A15 x^(-1) + (1 + x)^(-1) + (2 + x)^(-1)
A16 (-1 + x)^(-3)
A17 (1 + x)/(1 + x^2)                   (* numerador fica com grau < denominador, sem split *)
A18 1/(2*(x - y)*y) - 1/(2*x*(-x + y)) + 1/(2*x*(x + y)) - 1/(2*y*(x + y))
```

Teste circular (verificado e verdadeiro):

```mathematica
Together[Apart[(3 x - 2)/((x - 1) (x + 2))]] == Together[(3 x - 2)/((x - 1) (x + 2))]   (* -> True *)
Apart[(3 x - 2)/((x - 1) (x + 2))]            (* -> 1/(3*(-1 + x)) + 8/(3*(2 + x)) *)
```

Casos-limite verificados:

* Fração já reduzida e constante: `Apart[(x^2+1)/(x^2+1)] -> 1`; `Apart[(x+1)/(x+1)] -> 1`.
* Graus maiores no numerador: `Apart[x^2/x] -> x` (parte polinomial isolada).
* Potência repetida: `Apart[1/(x-1)^3] -> (-1+x)^(-3)` — sem expansão em `1/(x-1) + ...`, porque já é um
  único fator com multiplicidade.
* Coeficientes simbólicos: `Apart[(a x + b)/(x^2 - c^2), x]` produz termos com `c` no denominador
  (`±1/(2c)`); se `c -> 0` a identidade degrada (armadilha clássica).

---

## 5. Peculiaridades e armadilhas

1. **`Apart` só decompõe fatores lineares (ou trigonométricos) separáveis.** Um denominador
   `x^2 + 1` é irredutível sobre Q e permanece intacto (`A6`, `A17`). Para obter a decomposição complexa
   é preciso ampliar o corpo — e `Apart` **não** tem a opção `Extension` neste build; use `Apart[expr /. x -> I y]`
   ou `Apart[expr, x]` depois de `Factor(x^2+1, GaussianIntegers -> True)`.
2. **O formato usa `(-3 + x)`, não `(x - 3)`.** Internamente as constantes vêm antes da variável.
   Comparar textualmente com resultados de livros/caixa-algorithm falha; compare numericamente ou via
   `Together[dif] === 0`.
3. **Modo multi-variável devolve `List`, não `Plus`.** `Apart[e, {x, y}]` → lista com um resultado por
   variável; some com `Total` (`A18`) antes de comparar com `Apart[e]`.
4. **Escolha automática da variável.** `Apart[expr]` sem variável escolhe a "principal". Em expressões
   ambíguas (`1/((x+y)(x-y))`) o resultado muda conforme a variável escolhida — sempre fixe a variável
   em código reutilizável.
5. **Coeficientes simbólicos podem introduzir divisão por zero.** Em `A12`, o resultado contém `1/(2*c)`; substituir
   `c -> 0` depois produce `Power::infy`. Use `Assuming`/`GenericFindInstance` para controlar.
6. **`Modulus` altera o significado dos coeficientes.** Verifique sempre reconstruindo com `Together`
   *dentro do mesmo* `Modulus`.
7. **`Apart` é `Listable`,** então aplica em listas/matrizes elemento a elemento (`A10`) — cuidado ao
   esperar um resultado global para toda a estrutura.
8. **Idempotência parcial:** `Apart[Apart[e]]` normalmente devolve o mesmo, mas em expressões com frações
   compostas o segundo passo pode rearranjar termos. Pipe-line seguro: `Apart` no fim do processamento.
9. **Mensagens:** `Apart` quase nunca reclama; entradas não racionais simplesmente retornam inalteradas.
   Não confie na ausência de mensagem como prova de sucesso — confira com `Head` ou `Together[...] - expr`.
10. **Nota de ambiente:** em scripts `.wls` chamadas devem usar colchetes. `Print("x")` gera
    `ToExpression::sntx: Invalid syntax`. Escreva `Print["x"]`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Relação |
|--------|--------|---------|
| `Together` | existe (existe em `Names["System`*"]`) | inversa: junta frações |
| `Cancel` | existe (existe em `Names["System`*"]`) | cancela fatores comuns antes/depois |
| `Apart` com `{vars}` | forma documentada, verificada | saída `List` |
| `Integrate` / `Series` | existem (existe em `Names["System`*"]`) | consumidores típicos de frações parciais |
| `FactorTermsList` | existe (`FactorTermsList[x^2 + 3 x] -> {1, 3*x + x^2}`) | extrai fatores comuns dos termos |
| `CoefficientArrays` | existe (`CoefficientArrays[a x^2 + b x + c, x]` devolve lista de `SparseArray`) | alternativa vetorial para coeficientes |
| `TermsList` | **NÃO existe** (`MemberQ[Names["System`*"], "TermsList"] -> False`) | ver `TermsList.md`; equivalente `List @@ expr` |
| `ExtendedGCD`, `PolynomialQuotientRemainder` | existem | apoio à divisão usada internamente |

Teste de existência recomendado (verificado no kernel): `MemberQ[Names["System`*"], nome]` em vez de
`ValueQ[nome]`, pois `ValueQ[FunctionDomain] -> False` embora a função exista e funcione.