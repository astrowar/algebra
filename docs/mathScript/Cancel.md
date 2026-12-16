# Cancel — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Resultados extraídos de `C:/Users/astro/ref_ops/t12/s_tac.wls`
(saída bruta `out_tac.txt`) e `s_extras2.wls`, executados com `wolframscript.exe -file`.
Saídas impressas em `InputForm`.

---

## 1. O que faz

`Cancel[expr]` **cancela fatores comuns** entre numerador e denominador de *cada* termo de uma soma
(racional function). É a operação "simplificar fração a fração", sem criar denominador comum:

* `(x^2 - 1)/(x - 1) -> 1 + x`
* `(x^3 - y^3)/(x - y) -> x^2 + x*y + y^2`
* `(2 x^2)/(4 x) -> x/2`

Diferença fundamental verificada frente a `Together`:

```mathematica
Cancel[1/x + 1/y]   (* -> x^(-1) + y^(-1) : NAO cria denominador comum *)
Together[1/x + 1/y] (* -> (x + y)/(x*y)    : cria *)
```

Em expressões já compostas (`(x^2-1)/(x-1) + (x^3-1)/(x-1)`) os dois coincidem (`2 + 2*x + x^2`),
pois o cancelamento individual já resolve cada parcela.

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `Cancel[expr]` | cancela em todos os termos racionais | sim |
| `Cancel[expr, opts…]` | opções | sim |
| `Cancel[expr, x]` | **inválido** (segundo arg posicional não-option) | gera `Cancel::nonopt` |

* **Número de argumentos:** 1 obrigatório + opções. Verificado literalmente:
  ```
  Cancel::nonopt: Options expected (instead of x) beyond position 1 in Cancel[-, x].
                  An option must be a rule or a list of rules.
  ```
* **Entrada aceita:** qualquer expressão; casos-limite testados: `0/x -> 0`, `x/x -> 1`,
  expressões trigonométricas (`Sin[x]^2/Cos[x]*Cos[x] -> Sin[x]^2`), raízes (`Sqrt[x]^2/x -> 1`),
  listas e matrizes.
* **Saída:** simplificação termo a termo; o `Head` pode ser `Plus` ou `Times` conforme o resultado
  (verificado: `Head[Cancel[(x^2-1)/(x-1)]] === Plus`).
* **Atributos:** `{Listable, Protected}` (verificado).
  `Cancel[{(x^2-1)/(x-1), (y^2-4)/(y-2)}] -> {1 + x, 2 + y}`.
* **Options[]** = `{Extension -> None, Modulus -> 0, Trig -> False}` — idêntico ao de `Together`
  (mas diferente de `Apart`, que só tem `{Modulus, Trig}`).

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Extension` | `None` | algébrico / lista / `None` | fatorar sobre extensão algébrica antes de cancelar |
| `Modulus` | `0` | inteiro ≥ 0 | anel `IntegerMod n` |
| `Trig` | `False` | `True`/`False` | tratar termos trigonométricos |

Testes executados:

```mathematica
Options[Cancel]   (* -> {Extension -> None, Modulus -> 0, Trig -> False} *)
Attributes[Cancel]  (* -> {Listable, Protected} *)
Cancel[x/y, x]     (* -> Cancel::nonopt ... ; devolve a expressão original (aviso, não erro fatal) *)
```

Valores aceitos e efeitos observados:

* `Extension -> Sqrt[2]`: `Cancel[(x^2 - 2)/(x - Sqrt[2]), Extension -> Sqrt[2]] -> Sqrt[2] + x`
  (sem a opção, o cancelamento não é feito porque `x - Sqrt[2]` não divide `x^2 - 2` em Q).
* `Modulus -> 3`: `Cancel[(x^2 - 1)/(x - 1), Modulus -> 3] -> 1 + x` — válido também em GF(3).
* `Modulus -> 5`: `Cancel[(x^3 - 1)/(x - 1), Modulus -> 5] -> 1 + x + x^2`.
* `Trig`: sem efeito visível nos exemplos testados; `Cancel[Sin[x]^2/Cos[x]*Cos[x]] -> Sin[x]^2`.

Não há opção de "profundidade" nem de "grau máximo"; tentar passar uma variável como 2º argumento
produz `::nonopt` (mensagem, não exceção).

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* C1  *) Cancel[(x^2 - 1)/(x - 1)]
(* C2  *) Cancel[(x^3 - y^3)/(x - y)]
(* C3  *) Cancel[1/x + 1/y]
(* C4  *) Cancel[(x^2 - 1)/(x - 1) + (x^3 - 1)/(x - 1)]
(* C5  *) Cancel[x/x]
(* C6  *) Cancel[0/x]
(* C7  *) Cancel[(x + 1)^2/(x + 1)]
(* C8  *) Cancel[(x^3 - 1)/(x - 1), Modulus -> 5]
(* C9  *) Cancel[{(x^2 - 1)/(x - 1), (y^2 - 4)/(y - 2)}]
(* C10 *) Cancel[(2 x^2)/(4 x)]
(* C11 *) Cancel[Sin[x]^2/Cos[x] * Cos[x]]
(* C13 *) Cancel[(a^2 - b^2)/(a - b)]
(* C14 *) Cancel[Sqrt[x]^2/x]
(* C+  *) Cancel[Cancel[(x^2 - 1)/(x - 1)]]          (* idempotência *)
(* C+  *) Collect[Cancel[(x^2 - 1)/(x - 1) + (x^3 - 1)/(x - 1)], x]
```

Saída real:

```
C1  1 + x
C2  x^2 + x*y + y^2
C3  x^(-1) + y^(-1)                <- não junta (diferenca-chave face a Together)
C4  2 + 2*x + x^2
C5  1                             <- x/x cancela mesmo simbolicamente
C6  0
C7  1 + x
C8  1 + x + x^2
C9  {1 + x, 2 + y}                 <- Listable
C10 x/2
C11 Sin[x]^2
C13 a + b
C14 1
C+  1 + x                         <- idempotente
C+  2 + 2*x + x^2                 <- composicao com Collect funciona direto
```

Casos-limite e verificações adicionais:

```mathematica
Cancel[(x^2 - 2)/(x - Sqrt[2])]                            (* -> permanece sem cancelamento em Q *)
Cancel[(x^2 - 2)/(x - Sqrt[2]), Extension -> Sqrt[2]]      (* -> Sqrt[2] + x *)
Collect[Cancel[(x^2 - 1)/(x - 1)], x]                      (* -> 1 + x *)
Together equivalent: Cancel depois de Together             (* Together[e] ja vem reduzido *)
```

---

## 5. Peculiaridades e armadilhas

1. **`Cancel` não soma.** `Cancel[1/x + 1/y]` deixa as duas frações separadas. Se o objetivo é uma única
   fração, use `Together`; se o objetivo é remover fatores comuns, `Cancel` é mais barato/rápido.
2. **`Cancel[x/x] -> 1` assume `x != 0`.** Simbolicamente a WL cancela sem checar domínio. Para análises
   com restrições reais, combine com `FunctionDomain` (que existe neste kernel; `DomainRestrictions` não
   existe — ver `DomainRestrictions.md`).
3. **Extensões são necessárias para irracionais.** Sem `Extension`, `Cancel` não percebe que `x - Sqrt[2]`
   divide `x^2 - 2`. Isso é a armadilha mais comum de "por que não cancelou?".
4. **`Modulus` muda a aritmética, não só a representação.** Em GF(p), divisibilidade é decidida no anel
   modular; comparar resultados racionais com modulares leva a conclusões erradas.
5. **Mensagem `nonopt` não interrompe a execução.** `Cancel[expr, x]` apenas avisa e devolve a entrada.
   Para falhar alto: `Check[..., $Failed, {Cancel::nonopt}]`.
6. **Ordem das constantes.** Como em `Apart`, os fatores saem na forma `(-1 + x)` etc.; compare por
   igualdade estrutural com cuidado (use `Cancel[a - b] === 0` ou `PolynomialReduce`).
7. **Trigonométrico exige identidade.** `Cancel` cancela `Cos[x]` contra `1/Cos[x]` mas não reescreve
   `Sec`/`Csc`; ative `Trig -> True` quando trabalhar só com funções trigonométricas.
8. **`Listable` age dentro de estruturas aninhadas**, inclusive matrizes — útil para processar tabelas
   de coeficientes.
9. **Idempotência verificada**: aplicar duas vezes não muda nada, o que torna `Cancel` seguro em pipelines.
10. **Nota de ambiente (`.wls`):** Use colchetes nas chamadas. `Print("a")` produz `ToExpression::sntx`;
    a forma correta é `Print["a"]`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Papel |
|--------|--------|-------|
| `Together` | existe, existe em `Names["System`*"]`, mesmas 3 opções | junta frações e também reduz |
| `Apart` | existe, opções `{Modulus, Trig}` | frações parciais |
| `Simplify` | existe | cancelamento genérico, mais lento |
| `Factor` | existe | fatoração usada para achar fatores comuns |
| `PolynomialQuotient`, `PolynomialRemainder` | existem | divisão polinomial explícita |
| `Numerator`, `Denominator` | existem | inspecionar antes/depois do cancelamento |
| `FunctionDomain` | existe (`MemberQ[Names["System`*"],"FunctionDomain"] -> True`, apesar de `ValueQ -> False`) | restrições perdidas pelo cancelamento |
| `TermsList` | **não existe** | equivalente: `List @@ expr` |
| `CoefficientRules` | existe | estrutura dos polinômios resultantes |

Lembrete metodológico: neste kernel `ValueQ[f]` devolve `False` para funções built-in sem OwnValues
(ex.: `ValueQ[FunctionDomain] -> False`, `Length[DownValues[Together]] -> 0`). O teste confiável usado aqui
foi `MemberQ[Names["System`*"], nome]`.