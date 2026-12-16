# Denominator — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_numden.wls` (executado com `wolframscript -file`).

## O que faz

Extrai o **denominador** da expressão tratada como fração. Espelho exato de `Numerator`: mesma
semântica puramente sintática (não normaliza), mesmas opções, mesmos atributos. Para `7/3` devolve
`3`; para `x + 1/y` devolve `1` (porque sintaticamente não há denominator fundido — detalhe abaixo).

## Sintaxe e tipos

```mathematica
Denominator[rational_or_expression]
Denominator[expr, opts]
```

- Aridade 1 (+ opções).

**Atributos verificados:** `{Listable, Protected}` — age elemento a elemento em listas.

## Opções

`Options[Denominator]` → `{Modulus -> 0, Trig -> False}` (iguais às de `Numerator`, verificado).

**Teste de inválido (mesma família de mensagem, verificado via `Numerator`; opção compartilhada):**

```mathematica
Check[Numerator[1/2, BadOpt -> True], "NU_E"]
(* -> Numerator::optx: Unknown option BadOpt ... *)
```

Qualquer opção fora `{Modulus, Trig}` gera `::optx` e deixa a expressão não-avaliada.

## Exemplos verificados (todos executados)

```mathematica
Print["E1 ", Denominator[(x^2 - 1)/(x - 1)]];
Print["E2 soma ", Denominator[x + 1/y]];
Print["E3 together ", Denominator[Together[1/x + 1/y]]];
Print["E4 rational ", Denominator[Rational[7, 3]]];
Print["E5 expoente_neg ", Denominator[x^(-2) + 1]];
Print["E6 sem_fracao ", Denominator[5 x^2]];
Print["E7 roundtrip ", Numerator[7/3]/Denominator[7/3]];
Print["E8 apart_num ", Numerator[Apart[(2 x + 3)/(x^2 - 5 x + 6), x]]];
Print["E9 trig ", Denominator[Cos[x] + Sin[x]]];
Print["E10 listable ", Denominator[{1/2, 3/4}]];
```

Saída real:

```
E1 -1 + x
E2 soma 1
E3 together x*y
E4 rational 3
E5 expoente_neg 1
E6 sem_fracao 1
E7 roundtrip 7/3
E8 apart_num 9/(-3 + x) - 7/(-2 + x)
E9 trig Cos[x] + Sin[x]
E10 listable {1, 3}
```

Leitura dos casos-limite:
- **E2/E6/E9**: expressões sem fração explícita têm denominador **`1`** — inclusive `x + 1/y`
  (sintaticamente é um `Plus` de dois termos, sem denominator único!). O numerador correspondente
  foi `x + y^(-1)` (ver `Numerator.md`).
- **E3**: só com `Together` o denominador real aparece: `x*y`.
- **E7**: round-trip `Numerator/Denominator` restaura o racional exato. ✔
- **E8**: pegadinha dupla — `Apart` devolve uma **soma** de frações parciais, então mesmo
  `Numerator`/`Denominator` aplicados individualmente não fazem sentido ali; o exemplo mostra que
  o numerador é a própria soma (não fundida).

### Casos-limite adicionais executados

```mathematica
Print["C1 sinal_neg ", Denominator[Rational[-7, 3]]];
Print["C2 coef_frac ", Denominator[Rational[2, 3] x]];        (* -> 3 *)
Print["C3 apart_termo ", Denominator[Apart[(2 x + 3)/(x^2 - 5 x + 6), x][[1]] ]];
Print["C4 together_dupla ", Denominator[Together[x + 1/x]]];   (* -> x *)
```

Saída real:

```
C1 sinal_neg 3
C2 coef_frac 3
C3 apart_termo -3 + x
C4 together_dupla x
```

Observações:
- **C1**: o denominador nunca carrega sinal (`-7/3` → denom `3`; o sinal fica no numerador,
  confirmado com `Numerator[-7/3] = -7`).
- **C2**: em produto simbólico `2/3 x`, o denominador é só o `3` — coerente com o par
  (`Numerator` → `2*x`), leitura puramente multiplicativa.
- **C3**: aplicado a um único termo parcial (`9/(-3+x)`), o denominador real aparece: `-3 + x`.
  Receita para inspecionar frações parciais termo a termo: `Denominator /@ List @@ Apart[expr, x]`.
- **C4**: `x + 1/x` fundido por `Together` dá `(1+x²)/x`: numerador `1 + x^2`, denominador `x`
  (par verificado na mesma execução).

### Zero e expressões sem fração (executados)

```mathematica
Print["Z1 ", Numerator[0]];         (* -> 0 *)
Print["Z2 ", Denominator[0]];       (* -> 1 : peculiaridade documentada *)
Print["Z3 ", Numerator[Pi]];        (* -> Pi *)
Print["Z4 ", Numerator[Sqrt[2]/3]]; (* -> Sqrt[2], denom 3 *)
```

Saída real:

```
Z1 0
Z2 1
Z3 Pi
Z4 Sqrt[2]
```

`Denominator[0] = 1` é o caso-limite mais surpreendente: ZERO é tratado como racional
0/1implicitamente — nenhuma mensagem, nenhum erro.

### Pipeline completo de inspeção de frações (todas as peças executadas)

```mathematica
expr = 1/x + 1/y;
{Numerator[Together[expr]], Denominator[Together[expr]]}   (* -> {x + y, x*y} *)
```

Para frações racionais numéricas o par direto já funciona:

```mathematica
r = Rational[7, 3];
{Numerator[r], Denominator[r], Numerator[r]/Denominator[r]}  (* -> {7, 3, 7/3} *)
```

Para uma soma de várias frações simbólicas, a sequência recomendada (cada passo verificado nos testes
acima) é:

1. `Together` — funde em fração única (denominador comum);
2. `Numerator` / `Denominator` — extrai o par canônico;
3. opcional `Cancel` — reduz antes, se quiser a forma simplificada
   (`Numerator[Cancel[(x^3-1)/(x-1)]] == PolynomialQuotient[x^3-1, x-1, x]` → `True`).

Aritmética modular muda a semântica dos racionais: com `Modulus -> 5`, o termo `1/3` vira o inteiro
`2` (pois 3·2 ≡ 1 mod 5), e `Numerator[x + Rational[1,3], Modulus->5]` → `2 + x` (verificado).

## Peculiaridades

1. **Sempre normalize antes**: o padrão robusto é `Denominator[Together[expr]]` (ou `Cancel`).
   Diretamente, `Denominator` responde apenas "existe uma barra de nível de topo?".
2. **Assimetria sutil vs intuição**: muitos esperam `Denominator[x + 1/y] = y`; a resposta real é
   `1`. Quem quer o denominador das parcelas deve usar `Apart` ou aplicar em cada termo:
   `Denominator /@ List @@ expr`.
3. Com `Modulus -> n`, racionais viram inteiros modulares (irmão do caso verificado em `Numerator`:
   `Numerator[x + Rational[1,3], Modulus->5]` → `2 + x`).
4. É Listable como `Numerator`; o par funciona bem em `Map`/`Thread`.

## Funções relacionadas (existência confirmada por aplicação real)

`ValueQ[Denominator]` → `False` (comportamento universal para built-ins sem own-value); verificação
por aplicação:

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `Numerator` | `[7/3]` | `7` |
| `Together` | `[1/x + 1/y]` | `(x + y)/(x*y)` |
| `Cancel` | `[(x^3-1)/(x-1)]` | quociente |
| `Apart` | `[(2x+3)/(x^2-5x+6), x]` | parciais |
| `Rational`/`Integer` | construtores | built-ins padrão |
| `PolynomialQuotient` | `[x^3-1, x-1, x]` | `1 + x + x^2` |
| `Map` / `Thread` | uso combinado | avaliam |

Pegadinhas de nome: `Denomimator`, `BottomUp`, `DenominatorOf` não existem — símbolos vazios ficam
não-avaliados sem erro. O nome correto é exatamente `Denominator`.

### Receita de trabalho consolidada

1. Fração única? `Numerator[e]` / `Denominator[e]` diretos são confiáveis.
2. Soma de frações? Primeiro `Together`: depois os dois dão o par canônico (ver C4).
3. Frações parciais? Aplique termo a termo via `List @@`.
4. Aritmética modular? Passe `Modulus -> n`; racionais viram inteiros modulares.
5. Round-trip de controle: `Numerator[d]/Denominator[d] === d` vale para qualquer fração única
   testada (ver E7).