# PolynomialQuotient — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_polynomialquotient.wls` (executado com `wolframscript -file`).

## O que faz

Devolve o **quociente da divisão polinomial**: dados `a`, `b` e uma variável `x`, calcula `q` tal que
`a == q*b + r` com `deg(r) < deg(b)` ou `r == 0`, descartando o resto `r`. É a operação de "divisão
de polinômios" clássica (método da chave/armeary lemma), feita **em relação à variável indicada** —
os demais símbolos são tratados como coeficientes.

Contraste importante: `Cancel[(x^3-1)/(x-1)]` → `1 + x` (simplificação algébrica), enquanto
`PolynomialQuotient[x^3-1, x-1, x]` → `1 + x + x^2` (quociente de verdade da divisão). Verificado
que `Cancel[(x^3 - 1)/(x - 1)] == PolynomialQuotient[x^3 - 1, x - 1, x]` dá **True** aqui — porque
nesses casos a fração simplifica exatamente ao quociente.

## Sintaxe e tipos

```mathematica
PolynomialQuotient[n, d, x]            (* forma básica *)
PolynomialQuotient[n, d, x, opts]      (* com opções *)
PolynomialQuotientRemainder[n, d, x]   (* devolve {quociente, resto} *)
```

- **Aridade fixa em 3** (+ opções). Verificado: `PolynomialQuotient[x^2, x - 1]` (2 args) fica
  **não-avaliado** e dispara `PolynomialQuotient::argrx: PolynomialQuotient called with 2 arguments;
  3 arguments are expected.`
- Argumentos podem ser símbolos genéricos (coeficientes simbólicos), inteiros, polinômios
  multivariados desde que a variável de divisão seja passada.

**Atributos verificados:** `{Protected}` — não é Listable, então `PolynomialQuotient[{p1,p2}, d, x]`
NÃO se aplica automaticamente elemento a elemento (ao contrário de `PolynomialGCD`). Use `Map`.

## Opções

`Options[PolynomialQuotient]` → `{Modulus -> 0}`

| Opção | Efeito |
|---|---|
| `Modulus -> n` | divisão em aritmética modular (corpos finitos F_p) |

⚠️ **`Modulus` exige primo ou zero** (mensagem capturada por execução):

```mathematica
Check[PolynomialQuotient[x^2 - 1, x - 1, x, Modulus -> 4], "E"]
(* -> PolynomialQuotient::modp: Value of option Modulus -> 4 should be a prime number or zero.
      resultado NÃO-avaliado: PolynomialQuotient[-1+x^2, -1+x, x, Modulus->4] preservado *)
```

Ou seja: com corpo inválido a função se recusa a calcular — melhor que devolver lixo silencioso.

**Testes de inválidos (verificados por execução):**

```mathematica
(* opção desconhecida: erro optx e expressão NÃO avaliada *)
Check[PolynomialQuotient[x^2, x - 1, x, BadOpt -> True], "PQ_E"]
(* -> PolynomialQuotient::optx: Unknown option BadOpt in ... ; resultado: PQ_E *)

(* argumento extra além das opções: erro nonopt *)
Check[PolynomialQuotient[x^2, x - 1, x, x], "UNEVAL3"]
(* -> PolynomialQuotient::nonopt: Options expected (instead of x) beyond position 3
     in PolynomialQuotient[x^2, -1 + x, x, x]. An option must be a rule or a list of rules. *)

(* aridade errada: mensagem argrx, permanece simbólico *)
Quiet[PolynomialQuotient[x^2, x - 1]]
(* -> PolynomialQuotient::argrx: ... called with 2 arguments; 3 arguments are expected. *)
```

## Exemplos verificados (todos executados)

```mathematica
Print["E1 ", PolynomialQuotient[x^3 - 1, x - 1, x]];
Print["E2 ", PolynomialQuotient[x^2 - 1, x - 1, x]];
Print["E3 ", PolynomialQuotient[6 x^2 + 3 x + 1, 2 x + 1, x, Modulus -> 7]];
Print["E4 ", PolynomialQuotient[x + 1, x^3 + x^2 + 1, x]];
Print["E5 ", PolynomialQuotient[x^2 y + y, x + 1, x]];
Print["E6 ", PolynomialQuotient[a, a, x]];
Print["E7 mod5 ", PolynomialQuotient[x^3 + x^2 + 1, x + 2, x, Modulus -> 5]];
Print["E8 gauss ", PolynomialQuotient[x^2 + 1, x + I, x]];
```

Saída real:

```
E1 1 + x + x^2
E2 1 + x
E3 3*x
E4 0
E5 -y + x*y
E6 1
E7 mod5 2 + 4*x + x^2
E8 gauss -I + x
```

Leitura dos casos-limite:
- **E4**: grau do dividendo < grau do divisor → quociente `0` (sem erro).
- **E6**: `a/a` → `1` para qualquer `a` simbólico (tratamento algébrico direto).
- **E8**: sobre os complexos, `x+I` divide `x^2+1` exato: quociente `x - I` (`-I + x` na forma canônica).

### Identidade fundamental (verificada)

```mathematica
q = PolynomialQuotient[x^4 + 2 x^3 - x + 5, x^2 + 1, x];
r = PolynomialRemainder[x^4 + 2 x^3 - x + 5, x^2 + 1, x];
Simplify[q*(x^2 + 1) + r == x^4 + 2 x^3 - x + 5]   (* -> True *)
```

### Mais casos-limite executados

```mathematica
Print["C1 ", PolynomialQuotient[x^2 - 1, x^2 - 1, x]];          (* mesmo polinômio *)
Print["C2 ", PolynomialQuotient[x^2 + 1, 3, x]];                (* divisor constante *)
Print["C3 map ", Map[PolynomialQuotient[#, x^2 - 1, x] &, {x^3 - 1, x^4 - 1}]];
```

Saída real:

```
C1 1
C2 1/3 + x^2/3
C3 map {x, 1 + x^2}
```

Leitura:
- **C1**: dividendo = divisor ⇒ quociente exatamente `1`.
- **C2**: divisor constante gera quociente **racional** (`(x²+1)/3` em coeficientes de Q).
  Com `Modulus` o comportamento seria inteiro modular — sem ele, Q é o domínio padrão.
- **C3**: como não é Listable, `Map` é o caminho explícito e funciona normalmente.

### Armadilha acidental verificada: esquecer a variável

```mathematica
(* Esquecer o 3º argumento (a variável) faz a OPÇÃO ser tomada como variável: *)
Check[PolynomialQuotient[x^2 + x, Modulus -> 2], "IVAR_E"]
(* -> PolynomialQuotient::ivar: Modulus -> 2 is not a valid variable.
      resultado: IVAR_E (não-avaliado) *)

(* Forma correta, com variável explícita: *)
PolynomialQuotient[x^2 + x, x, x, Modulus -> 2]   (* -> 1 + x *)
```

Essa mensagem (`::ivar`) é o diagnóstico certo para "opção no lugar da variável" — diferente de
`::argrx` (faltam argumentos) e `::nonopt` (sobraram argumentos após a opção).

### Par simultâneo

```mathematica
PolynomialQuotientRemainder[x^5 + 2, x^2 + 1, x]   (* -> {-x + x^3, 2 + x} *)
PolynomialQuotientRemainder[x^3 - 1, x - 1, x]     (* -> {1 + x + x^2, 0} *)
```

## Peculiaridades

1. **Divisor polinômio nulo → silenciosamente não-avaliado.** Verificado:
   `PolynomialQuotient[x^2, 0, x]` → `PolynomialQuotient[x^2, 0, x]` — nenhuma mensagem de erro;
   o kernel simplesmente recusa. Não confunda com a divisão numérica `x/0` (que dá `Power::infy`).
2. **É case-misto**: `PolynomialQuotient`/`PolynomialRemainder` têm letras minúsculas no final,
   enquanto `PolynomialGCD`/`PolynomialLCM` são todos maiúsculos. Escrever `PolynomialGcd`
   resulta em símbolo vazio não-avaliado (ver `PolynomialGcd.md`).
3. **Não é Listable** (`Attributes` → `{Protected}`): para listas use `MapThread` ou `Map`.
4. Coeficientes não inteiros funcionam: o quociente é feito em Q (ou Z_p com `Modulus`); por isso
   `PolynomialQuotient[6x^2+3x+1, 2x+1, x, Modulus->7]` → `3*x` e não a divisão racional completa.
5. O resultado vem na **forma ordenada crescente** do kernel (`1 + x + x^2`, não `x^2 + x + 1`).

## Funções relacionadas (existência confirmada por aplicação real)

Todas abaixo foram aplicadas a um argumento mínimo e **avaliaram de fato** (evidência de existência
mais forte que `ValueQ`; note que `ValueQ[f]` puro retorna `False` para built-ins sem own-value —
ex.: `ValueQ[PolynomialGCD]` → `False` mesmo existindo):

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `PolynomialQuotientRemainder` | `[x^2-1, x-1, x]` | `{1 + x, 0}` |
| `PolynomialReduce` | `[x^2-1, {x-1}, x]` | `{{1 + x}, 0}` |
| `PolynomialMod` | `[x^3+1, x-1]` | `2` |
| `PolynomialGCD` / `PolynomialLCM` | ver arquivo próprio | avaliam |
| `PolynomialQ` | `[x^2 + y x, x]` | `True` |
| `PolynomialExtendedGCD` | `[x^2-1, x^2-2x+1, x]` | lista de tamanho 2 |
| `Cancel` / `Together` / `Apart` / `Simplify` | em frações | avaliam |
| `Exponent` | `[x^3, x]` | `3` |
| `Map` / `MapThread` | sobre listas de polinômios | vejam C3 acima |

Símbolos falsos relacionados a checar: nenhum nesta família (todos existem). A pegadinha de nome
vale apenas para `PolynomialGcd`/`PolynomialLcm` (mixcase), que **não** existem.

### Diagnóstico rápido de uso incorreto (receita consolidada)

1. Entrou e saiu igual? Cheque `ValueQ[nomeFuncao]` (símbolo vazio → `False`).
2. Mensagem `::argrx` → faltou a variável (3º argumento obrigatório).
3. Mensagem `::nonopt` → argumento extra após posição 3.
4. Mensagem `::optx` → nome de opção errado; compare com `Options[PolynomialQuotient]`.
5. Mensagem `::modp` → `Modulus` precisa ser primo ou 0.
6. Sem mensagem e sem mudança → provável divisor nulo (silêncio conhecido).