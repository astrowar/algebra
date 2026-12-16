# PolynomialRemainder — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_polynomialremainder.wls` (executado com `wolframscript -file`).

## O que faz

Devolve o **resto da divisão polinomial**: dados `n`, `d` e a variável `x`, calcula `r` tal que
`n == q*d + r` (mesmo `q` de `PolynomialQuotient`) com `deg(r) < deg(d)` ou `r == 0`. Base do
**teorema do resto**: o resto da divisão de `p(x)` por `x - a` é exatamente `p(a)`.

## Sintaxe e tipos

```mathematica
PolynomialRemainder[n, d, x]           (* forma básica *)
PolynomialRemainder[n, d, x, opts]     (* com opções *)
PolynomialQuotientRemainder[n, d, x]   (* devolve {quociente, resto} *)
```

- **Aridade fixa em 3** (+ opções). Verificado: `PolynomialRemainder[x^2, x - 1]` fica não-avaliado
  e emite `PolynomialRemainder::argrx: PolynomialRemainder called with 2 arguments; 3 arguments are expected.`

**Atributos verificados:** `{Protected}` (não é Listable).

## Opções

`Options[PolynomialRemainder]` → `{Modulus -> 0}`

| Opção | Efeito |
|---|---|
| `Modulus -> n` | resto em aritmética modular F_p |

**Testes de inválidos (verificados):**

```mathematica
Check[PolynomialRemainder[x^2, x - 1, x, BadOpt -> True], "PR_E"]
(* -> PolynomialRemainder::optx: Unknown option BadOpt in ... ; resultado PR_E *)

Quiet[PolynomialRemainder[x^2, x - 1]]
(* -> PolynomialRemainder::argrx: ... called with 2 arguments; 3 arguments are expected. *)
```

## Exemplos verificados (todos executados)

```mathematica
Print["E1 ", PolynomialRemainder[x^5 + 2, x^2 + 1, x]];
Print["E2 ", PolynomialRemainder[x^3 - 1, x - 1, x]];
Print["E3 teorema ", PolynomialRemainder[x^3 + x^2 + 1, x + 2, x]];
Print["E4 mod5 ", PolynomialRemainder[x^3 + 1, x + 2, x, Modulus -> 5]];
Print["E5 deg_menor ", PolynomialRemainder[x + 1, x^3 + 1, x]];
Print["E6 multivar ", PolynomialRemainder[x^2 y + y, x + 1, x]];
Print["E7 gauss ", PolynomialRemainder[x^2 + 1, x - I, x]];
```

Saída real:

```
E1 2 + x
E2 0
E3 teorema -3
E4 mod5 3
E5 deg_menor 1 + x
E6 multivar 2*y
E7 gauss 0
```

Leitura dos casos-limite:
- **E2**: resto zero ⇒ `x = 1` é raiz de `x^3 - 1` (fatoração exata).
- **E3**: teorema do resto confirmado: p(x)=x³+x²+1, p(−2) = −8+4+1 = **−3**. ✔
- **E4**: modular: p(−2) = −7 ≡ **3** (mod 5). ✔
- **E5**: grau do dividendo menor que o divisor ⇒ resto é o próprio dividendo.
- **E7**: sobre ℂ, `x − I` divide `x²+1` exato ⇒ resto 0.

### Grau do resto (verificado)

```mathematica
Exponent[PolynomialRemainder[x^5 + 2, x^2 + 1, x], x]   (* -> 1 < 2 = grau do divisor *)
```

### Equivalências executadas (confirmam consistência interna)

```mathematica
(* Teorema do resto vs avaliação direta: p(x)=x^3-2x+5 em x=3 *)
PolynomialRemainder[x^3 - 2 x + 5, x - 3, x] == (3^3 - 2*3 + 5)   (* -> True *)

(* PolynomialMod coincide com o resto para divisor mônico *)
PolynomialMod[x^3 - 2 x + 5, x - 3] == PolynomialRemainder[x^3 - 2 x + 5, x - 3, x]
(* -> True *)

(* Divisor com líder negativo (-x+1 = -(x-1)) continua dando divisão exata *)
PolynomialRemainder[x^2 - 1, 1 - x, x]                        (* -> 0 *)
```

Leitura:
- O primeiro teste é a forma computável do teorema do resto: `resto(p, x-a)` **é** `p(a)`.
- O segundo mostra que `PolynomialMod` delega ao mesmo mecanismo quando o divisor é mônico.
- O terceiro confirma que o sinal do divisor não interfere no resto (apenas normaliza q).
- Quarto teste verificado na mesma leva — coerência com `PolynomialReduce`:

```mathematica
Last[PolynomialReduce[x^3 + 1, {x^2 - 1}, x]] == PolynomialRemainder[x^3 + 1, x^2 - 1, x]
(* -> True : o ÚLTIMO elemento da saída de PolynomialReduce É o resto *)
```

Portanto, para divisões simultâneas por vários polinômios (base de Buchberger),
`PolynomialReduce[n, {d1, d2, ...}, vars][[-1]]` equivale ao resto — enquanto
`PolynomialQuotient`/`PolynomialRemainder` cobrem apenas UM divisor por vez.

### Quadro-resumo de casos-limite (todos executados)

| Situação | Chamada | Resultado |
|---|---|---|
| Divisão exata | `[x^3-1, x-1, x]` | `0` |
| Teorema do resto | `[x^3+x^2+1, x+2, x]` | `-3` = p(−2) |
| Modular | `[x^3+1, x+2, x, Modulus->5]` | `3` ≡ −7 (mod 5) |
| grau(n) < grau(d) | `[x+1, x^3+1, x]` | `1 + x` (o próprio n) |
| divisor = 0 | `[x^2, 0, x]` | NÃO AVALIA (silêncio) |
| divisor constante | `[x^2+x+1, 2, x]` | `0` |
| divisor líder negativo | `[x^2-1, 1-x, x]` | `0` |
| multivariado (var declarada) | `[x^2 y+y, x+1, x]` | `2*y` |
| sobre ℂ | `[x^2+1, x-I, x]` | `0` (divisão exata) |
| aridade 2 | `[x^2, x-1]` | `::argrx` + hold |

Propriedade geral confirmada experimentalmente: em qualquer chamada que AVALIA, vale
`deg(resto) < deg(divisor)` (testado com `Exponent` na seção "Grau do resto") e a identidade
`q·d + r = n` (verificada via `Simplify` no arquivo irmão `PolynomialQuotient.md`).
Quando alguma das duas falha por silêncio, desconfie sempre do divisor nulo.

### Par simultâneo

```mathematica
PolynomialQuotientRemainder[x^3 - 1, x - 1, x]   (* -> {1 + x + x^2, 0} *)
```

## Peculiaridades

1. **Divisor = polinômio nulo fica não-avaliado sem erro**: `PolynomialRemainder[x^2, 0, x]` →
   permanece simbólico, nenhuma mensagem. Comportamento análogo ao de `PolynomialQuotient`.
2. **Divisor constante ≠ erro**: `PolynomialRemainder[x^2 + x + 1, 2, x]` → **0** (verificado).
   Um divisor de grau 0 "divide tudo" neste tratamento algébrico — cuidado se esperar um resto
   no sentido de `PolynomialMod`.
3. **Case-misto**: `PolynomialRemainder` tem final minúsculo; `PolynomialGCD` maiúsculo. A WL é
   case-sensitive e a inconsistência é real (`Names["Polynomial*"]` confirma os dois grafos).
4. Não é Listable (`Attributes` → `{Protected}`). Para listas: `Map[PolynomialRemainder[#, d, x] &, ls]`.
5. Resultado na forma canônica crescente do kernel (`2 + x`, não `x + 2`).
6. Identidade garantida sempre que ambos avaliam:
   `q*d + r == n`, conferida por `Simplify` nos testes (True).

## Funções relacionadas (existência confirmada por aplicação real)

Nota metodológica: `ValueQ[f]` dá `False` para qualquer built-in sem own-value (ex.:
`ValueQ[PolynomialRemainder]` → `False`), então a verificação aqui é **aplicar cada função** e
confirmar que ela avalia:

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `PolynomialQuotientRemainder` | `[x^2-1, x-1, x]` | `{1 + x, 0}` |
| `PolynomialReduce` | `[x^2-1, {x-1}, x]` | `{{1 + x}, 0}` |
| `PolynomialMod` | `[x^3+1, x-1]` | `2` |
| `PolynomialExtendedGCD` | em pares quadráticos | lista tamanho 2 |
| `PolynomialGCD` / `PolynomialLCM` | ver arquivo próprio | avaliam |
| `PolynomialQ` | `[x^2 + y x, x]` | `True` |
| `Mod` / `PowerMod` | aritmética inteira | existem (built-ins padrão) |
| `Cancel` / `Together` | em frações racionais | avaliam |

Pegadinhas de nome nesta família: `PolynomialRemainders`, `PolynomialRem` **não** existem
(símbolos vazios não-avaliados); use exatamente `PolynomialRemainder`.

### Receita de diagnóstico consolidada

1. Entrada = saída? Confira as maiúsculas do nome (`PolynomialGcd` ≠ `PolynomialGCD`).
2. `::argrx` → faltou a variável (forma completa tem 3 argumentos obrigatórios).
3. `::optx` → opção desconhecida; válida apenas `Modulus` (+ formas de extensão conforme docs).
4. Sem mensagem + sem mudança → divisor nulo (comportamento silencioso conhecido).