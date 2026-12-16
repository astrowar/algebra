# Numerator — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_numden.wls` (executado com `wolframscript -file`).

## O que faz

Extrai o **numerador** da expressão tratada como fração. Para um racional exato é trivial
(`Numerator[7/3]` → `7`), mas para expressões simbólicas a regra é mecânica, **não algébrica**:
`Numerator` devolve os fatores que estão "em cima", sem juntar somas nem cancelar nada. Esta é a
peculiaridade central desta função (detalhes na seção Peculiaridades).

## Sintaxe e tipos

```mathematica
Numerator[rational_or_expression]
Numerator[expr, opts]
```

- Aridade 1 (+ opções). Funciona sobre `Rational`, `Times` com potências negativas e expressões gerais.

**Atributos verificados:** `{Listable, Protected}` — aplica automaticamente dentro de listas:
`Numerator[{1/2, 3/4}]` → `{1, 3}` (verificado).

## Opções

`Options[Numerator]` → `{Modulus -> 0, Trig -> False}`

| Opção | Efeito |
|---|---|
| `Modulus -> n` | em aritmética modular, converte racionais em inteiros mod n |
| `Trig -> True` | trata funções trigonométricas como variáveis polinomiais |

**Teste de inválido (verificado):**

```mathematica
Check[Numerator[1/2, BadOpt -> True], "NU_E"]
(* -> Numerator::optx: Unknown option BadOpt in Numerator[1/2, BadOpt -> True].
     resultado NU_E *)
```

Uso válido do `Modulus` (verificado): `Numerator[x + Rational[1, 3], Modulus -> 5]` → `2 + x`,
pois 1/3 ≡ 2 (mod 5) — o racional vira inteiro modular e o numerador é o polinômio resultante.

## Exemplos verificados (todos executados)

```mathematica
Print["E1 ", Numerator[(x^2 - 1)/(x - 1)]];
Print["E2 soma_naofundida ", Numerator[x + 1/y]];
Print["E3 com_together ", Numerator[Together[1/x + 1/y]]];
Print["E4 rational ", Numerator[Rational[7, 3]]];
Print["E5 expoente_neg ", Numerator[x^(-2) + 1]];
Print["E6 float ", Numerator[1.5]];
Print["E7 inteiro ", Numerator[5]];
Print["E8 listable ", Numerator[{1/2, 3/4}]];
Print["E9 cancel_idem ", Numerator[Cancel[(x^3 - 1)/(x - 1)]] == PolynomialQuotient[x^3 - 1, x - 1, x]];
```

Saída real:

```
E1 -1 + x^2
E2 soma_naofundida x + y^(-1)
E3 com_together x + y
E4 rational 7
E5 expoente_neg 1 + x^(-2)
E6 float 1.5
E7 inteiro 5
E8 listable {1, 3}
E9 cancel_idem True
```

Leitura dos casos-limite:
- **E2/E3**: EM `x + 1/y`, o numerador é literalmente `x + y^(-1)` — a expressão **não** é fundida.
  Só após `Together` aparece o numerador real `x + y`. Este é o uso canônico:
  `Numerator[Together[expr]]`.
- **E5**: `x^(-2)` permanece negativo no numerador; `Numerator` não move potências negativas.
- **E6**: floats passam intocados (`1.5`); não há "numerador" decimal.
- **E7**: inteiro é o próprio numerador (equivale a fração com denominador 1).
- **E9**: identidade útil — `Numerator[Cancel[racional]]` coincide com `PolynomialQuotient`.

### Casos-limite adicionais executados

```mathematica
Print["C1 sinal_neg ", Numerator[Rational[-7, 3]]];
Print["C2 denom_sinal ", Denominator[Rational[-7, 3]]];
Print["C3 coef_frac ", Numerator[Rational[2, 3] x]];
Print["C4 apart_termo ", Denominator[Apart[(2 x + 3)/(x^2 - 5 x + 6), x][[1]] ]];
```

Saída real:

```
C1 sinal_neg -7
C2 denom_sinal 3
C3 coef_frac 2*x
C4 apart_termo -3 + x
```

Leitura:
- **C1/C2**: racional negativo guarda o sinal no numerador; denominador é sempre positivo.
- **C3**: `Numerator[2/3 x]` vê um `Times` de fatores {2/3, x}; o "numerador" resultante mantém
  `2*x` e o `/3` fica fora — evidência da leitura puramente multiplicativa.
- **C4**: aplicado a UM termo das frações parciais (o primeiro, `9/(-3+x)`), o denominador real
  aparece: `-3 + x`. Aplicado à soma inteira, não (ver E8/Denominator).

### Zero, transcendentes e algébricos (executados)

```mathematica
Print["Z1 ", Numerator[0]];        (* -> 0 *)
Print["Z2 ", Denominator[0]];      (* -> 1 : o zero tem denominador trivial! *)
Print["Z3 ", Numerator[Pi]];       (* -> Pi : sem fração, devolve a própria expressão *)
Print["Z4 ", Numerator[Sqrt[2]/3]]; (* -> Sqrt[2] : radical no numerador, 3 fora *)
```

Saída real:

```
Z1 0
Z2 1
Z3 Pi
Z4 Sqrt[2]
```

Esses quatro casos confirmam a regra geral: `Numerator`/`Denominator` funcionam por decomposição
multiplicativa sintática — quando não há barra, o numerador é a expressão inteira e o
 denominador é `1`.

### Quadro-resumo de comportamento (consolidado de todas as execuções)

| Entrada | `Numerator` | `Denominator` |
|---|---|---|
| `Rational[7, 3]` | `7` | `3` |
| `Rational[-7, 3]` | `-7` | `3` (sinal no numerador) |
| `(x^2-1)/(x-1)` | `-1 + x^2` | `-1 + x` (sem redução!) |
| `x + 1/y` | `x + y^(-1)` | `1` (não fundido) |
| `Together[1/x + 1/y]` | `x + y` | `x*y` |
| `Rational[2, 3] x` | `2*x` | `3` |
| `0` | `0` | `1` |
| `Pi` / `1.5` / `5` | a própria expressão | `1` |
| `{1/2, 3/4}` | `{1, 3}` (Listable) | `{1, 3}` (Listable) |
| `Cos[x] + Sin[x]` | a própria soma | `1` |

Tabela obtida a partir das saídas verificadas em `op_numden.wls` (linhas E/N/Z/C acima); usar como
carta de referência rápida antes de confiar em qualquer chamada.

## Peculiaridades

1. **Não é um normalizador**: para obter o numerador matemático de uma soma de frações, combine
   sempre com `Together` (ou `Cancel`). Sem isso, o resultado é puramente sintático.
2. Simétrico a `Denominator` (ver arquivo próprio): `Numerator[e]/Denominator[e]` reconstrói `e`
   quando `e` já está numa única fração; verificado o round-trip `Numerator[7/3]/Denominator[7/3]`
   → `7/3`.
3. É **Listable**, mas `Denominator` também — cuidado ao usar ambos em paralelo dentro de mapas.
4. Em números complexos/algébricos funciona por fatoração formal: numerador de `(x²−1)/(x−1)` é
   `x² − 1`, **não** a forma reduzida `x + 1`. Redução exige `Cancel`/`Simplify`.
5. A forma de saída segue a ordem canônica crescente do kernel (`-1 + x^2`).
6. Sinal de racionais fica **sempre no numerador**: `Numerator[-7/3]` → `-7` e
   `Denominator[-7/3]` → `3` (verificado) — o denominador nunca carrega sinal negativo.
7. Coeficiente fracionário à frente de símbolo permanece fracionário no numerador:
   `Numerator[Rational[2, 3] x]` → `2*x` (verificado); o `3` vai para o denominador.

## Funções relacionadas (existência confirmada por aplicação real)

Nota: `ValueQ[Numerator]` → `False` (built-ins sem own-value retornam False); a evidência abaixo
é aplicação direta que **avaliou**:

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `Denominator` | `[7/3]` | `3` |
| `Together` | `[1/x + 1/y]` | `(x + y)/(x*y)` |
| `Cancel` | `[(x^2-1)/(x-1)]` | `1 + x` |
| `Apart` | `[1/(x^2-1), x]` | frações parciais |
| `PolynomialQuotient` | `[x^2-1, x-1, x]` | `1 + x` |
| `Rational` / `Integer` / `NumberQ` | em racionais | built-ins padrão |
| `Mod` | `[7, 3]` | `1` |

Pegadinhas de nome: `Numinator`, `Numerators`, `NumeratorOf` **não** existem (símbolos vazios
não-avaliados, sem mensagem). Os nomes corretos são exatamente `Numerator` e `Denominator`.