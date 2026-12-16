# PolynomialGcd — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_polynomialgcd.wls` (executado com `wolframscript -file`).

## O que faz — e o alerta de nome

⚠️ **`PolynomialGcd` (mixcase) NÃO EXISTE.** Verificado nesta máquina:

```mathematica
PolynomialGcd[x^2 - 1, x^2 - 2 x + 1]
(* -> PolynomialGcd[-1 + x^2, 1 - 2*x + x^2] : FICA NÃO-AVALIADO, sem nenhuma mensagem *)
ValueQ[PolynomialGcd]        (* -> False *)
Names["PolynomialG*"]        (* -> {PolynomialGcd, PolynomialGCD} — ambos aparecem; só o GCD maiúsculo tem valor *)
```

É um símbolo vazio: nunca dispara erro, apenas ecoa a entrada — perigoso em pipelines, porque o
resultado não-avaliado passa adiante sem aviso. O nome real é **`PolynomialGCD`** (tudo maiúsculo
após "Polynomial"). O mesmo vale para `PolynomialLCM`. Note a inconsistência da WL: os vizinhos
`PolynomialQuotient` e `PolynomialRemainder` são case-misto, `PolynomialGCD`/`PolynomialLCM` não.

**O que `PolynomialGCD` faz:** devolve o máximo divisor comum de polinômios (em uma variável ou
várias), normalizado (coeficiente líder 1 quando definido). É a operação usada internamente por
`Cancel`, `Together` e `Apart` para simplificar frações racionais.

## Sintaxe e tipos

```mathematica
PolynomialGCD[p1]                  (* identidade do próprio p1 *)
PolynomialGCD[p1, p2, ... , pn]    (* N argumentos — aceita qualquer quantidade >= 1 *)
PolynomialGCD[p1, p2, opts]        (* com opções *)
```

**Atributos verificados:** `{Listable, Protected}` — diferente dos vizinhos, **é Listable**:
`PolynomialGCD[{p1, p2}, d]` aplica automaticamente elemento a elemento.

## Opções

`Options[PolynomialGCD]` → `{Extension -> None, Modulus -> 0, Trig -> False}`

| Opção | Efeito |
|---|---|
| `Modulus -> n` | MDC em aritmética modular F_p |
| `Extension -> <alg>` | MDC sobre extensão algébrica (ex.: corpos de-raiz) |
| `Trig -> True` | trata expressões trigonométricas como polinômios |

**Teste de inválido (verificado):**

```mathematica
Check[PolynomialGCD[x, y, BadOpt -> True], "GC_UNEVAL"]
(* -> PolynomialGCD::optx: Unknown option BadOpt in PolynomialGCD[x, y, BadOpt -> True].
     resultado GC_UNEVAL *)
```

(Contraste: opção conhecida como `Modulus` nunca gera essa mensagem.)

## Exemplos verificados (todos executados)

```mathematica
Print["E1 ", PolynomialGCD[x^2 - 1, x^2 - 2 x + 1]];
Print["E2 coef ", PolynomialGCD[12 x^3, 18 x^2]];
Print["E3 tres_args ", PolynomialGCD[x^2 - 1, x^3 - 1, x^4 - 1]];
Print["E4 coprime ", PolynomialGCD[x^2 + 1, x^2 + 2]];
Print["E5 identical ", PolynomialGCD[x^2 - 1, x^2 - 1]];
Print["E6 one_arg ", PolynomialGCD[x^2 - 1]];
Print["E7 zero ", PolynomialGCD[0, x^2 - 1]];
Print["E8 both_zero ", PolynomialGCD[0, 0]];
Print["E9 mod5 ", PolynomialGCD[x^2 - 1, x - 1, Modulus -> 5]];
Print["E10 multivar ", PolynomialGCD[x^2 y + y, x y + y]];
Print["E11 ext_gcd ", PolynomialExtendedGCD[x^2 - 1, x^2 - 2 x + 1, x]];
```

Saída real:

```
E1 -1 + x
E2 coef 6*x^2
E3 tres_args -1 + x
E4 coprime 1
E5 identical -1 + x^2
E6 one_arg -1 + x^2
E7 zero -1 + x^2
E8 both_zero 0
E9 mod5 4 + x
E10 multivar y
E11 ext_gcd {-1 + x, {1/2, -1/2}}
```

Leitura dos casos-limite:
- **E2**: coeficientes numéricos entram no cálculo: gcd(12, 18) = 6 ⇒ `6 x²`.
- **E4**: polinômios primos entre si ⇒ constante `1`.
- **E8**: `PolynomialGCD[0, 0]` → `0` (convenção padrão do MDC).
- **E9**: sobre F₅, `x² − 1 = (x−1)(x+1)` e `x + 1 ≡ x − 4`; o MDC sai normalizado como `4 + x`.
- **E10**: fator comum simbólico `y` é extraído corretamente em duas variáveis.
- **E11**: Bezout verificado à mão: `(1/2)(x²−1) − (1/2)(x²−2x+1) = x − 1`. ✔

### MDC ↔ MMC

```mathematica
PolynomialLCM[x - 1, (x - 1)^2]                      (* -> (-1 + x)^2 *)
PolynomialGCD[a, b] == PolynomialGCD[b, a]           (* -> True — comutativo *)
```

### Coeficientes racionais, Listable e Extensão algébrica (executados)

```mathematica
Print["C1 rat ", PolynomialGCD[Rational[1, 2] x^2, Rational[1, 3] x]];
Print["C2 listable ", PolynomialGCD[{x^2 - 1, x^3 - 1}, x - 1]];
Print["C3 ext ", PolynomialGCD[x^2 - 2, x - Sqrt[2], Extension -> Sqrt[2]]];
```

Saída real:

```
C1 rat x/6
C2 listable {-1 + x, -1 + x}
C3 ext Sqrt[2] - x
```

Leitura:
- **C1**: com coeficientes racionais o "MDC" é normalizado a líder 1: gcd(1/2, 1/3) = 1/6,
  mas o resultado canônico vem como `x/6` — mesmo ideal gerado por `x`.
- **C2**: confirma `Listable`: segundo argumento aplicado a cada elemento da lista.
- **C3**: sem `Extension -> Sqrt[2]`, `x - √2` seria tratado como coeficiente simbólico opaco e o
  MDC sairia `1`; com a extensão, o kernel enxerga que `x² − 2 = (x−√2)(x+√2)` e devolve o fator
  comum `x − √2` (impresso como `Sqrt[2] - x`). Este é o uso real de `Extension`.

### Trig -> True e mais de dois polinômios (executados)

```mathematica
Print["D1 trig ", PolynomialGCD[Sin[x]^2 - 1, Sin[x] - 1, Trig -> True]];
Print["D2 tres ", PolynomialGCD[x (x - 1), (x - 1) (x + 2), (x - 1)^3]];
```

Saída real:

```
D1 trig -1/2 + Sin[x]/2
D2 tres -1 + x
```

- **D1**: com `Trig -> True`, `Sin[x]` é tratado como variável polinomial: gcd(s²−1, s−1) =
  s−1, normalizado a líder 1 ⇒ `(s−1)/2` impresso como `-1/2 + Sin[x]/2`. Sem a opção, o resultado
  seria diferente (expressões não seriam vistas como polinômios em s).
- **D2**: N argumentos compartilhando um fator: o MDC de todos três é `x − 1`, mesmo com fatores
  extras (`x`, `x+2`, potências) descartados corretamente.

## Peculiaridades

1. **Silêncio mortal do mixcase**: `PolynomialGcd(...)` não dá erro nenhum. Se aparecer saída igual
   à entrada, desconfie do case. Diagnóstico rápido: `ValueQ[PolynomialGcd]` → `False`.
2. **Listable**: único da família testada (`PolynomialQuotient`/`PolynomialRemainder` não são).
   `Map[PolynomialGCD[#, q] &, ls]` funciona, mas `PolynomialGCD[ls, q]` também.
3. Aceita N argumentos arbitrários — não apenas pares. Para pares, existe `PolynomialExtendedGCD`.
4. Resultado sempre normalizado com líder 1 (por isso `4 + x` e não `-1 + x` no caso modular).
5. Em duas variáveis, a "variável" é inferida: tudo que não aparece no MDC (como fatores coprimos)
   é descartado — compare `PolynomialGCD[x^2 y + y, x y + y]` = `y`.
6. Com coeficientes racionais, a normalização "líder 1" convive com frações nos demais termos
   (`x/6`); isso pode surpreender quem espera inteiros.
7. Sem `Extension`, raízes irracionais de fatores são invisíveis ao MDC — sempre declare a
   extensão quando trabalhar sobre corpos gerados por radicais.

## Funções relacionadas (existência confirmada por aplicação real)

`ValueQ` puro retorna `False` para built-ins sem own-value, então cada função abaixo foi **aplicada**:

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `PolynomialExtendedGCD` | `[x^2-1, x^2-2x+1, x]` | `{-1+x, {1/2, -1/2}}` |
| `PolynomialLCM` | `[x-1, (x-1)^2]` | `(-1 + x)^2` |
| `PolynomialQuotient` / `PolynomialRemainder` | divisão simples | avaliam |
| `PolynomialMod` | `[x^3+1, x-1]` | `2` |
| `PolynomialReduce` | `[x^2-1, {x-1}, x]` | `{{1 + x}, 0}` |
| `PolynomialQ` | `[x^2 + y x, x]` | `True` |
| `GCD` (numérica) | `GCD[12, 18]` | built-in padrão |

Símbolos falsos nesta família: `PolynomialGcd`, `PolynomialLcm`, `PolynomialGCDS`, `PolyGCD` —
nenhum existe; todos ficam não-avaliados silenciosamente.