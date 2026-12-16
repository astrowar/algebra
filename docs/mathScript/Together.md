# Together — referência verificada no kernel

**Ambiente de verificação:** WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`),
kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Todos os resultados abaixo saíram de scripts `.wls` executados com `-file`, guardados em
`C:/Users/astro/ref_ops/t12/s_tac.wls` (saída bruta: `C:/Users/astro/ref_ops/t12/out_tac.txt`) e
`C:/Users/astro/ref_ops/t12/s_extras2.wls`. As expressões foram impressas com `ToString[..., InputForm]`
para evitar a forma 2D multi-linha.

---

## 1. O que faz

`Together[expr]` coloca a expressão **sobre um denominador comum único**: soma as frações
encontradas em `expr`, determina o MMC dos denominadores e reescreve tudo como uma única razão
`num/den`. É a operação "juntar frações" — o oposto conceitual de `Apart` (que separa em frações
parciais) e distinta de `Cancel` (que simplifica cada fração individualmente sem criar denominador comum).

Pontos práticos verificados:

* Combina somas de frações racionais em uma só fração (`1/x + 1/y -> (x+y)/(x*y)`).
* **Fatora e cancela de quebra** quando há fator comum detectável sobre o corpo de base:
  `(x^2 - 1)/(x - 1) -> 1 + x` (ou seja, `Together` não só junta, como também reduz o resultado).
* Age dentro de listas e matrizes automaticamente (`{Listable}`).
* Tem uma forma trigonométrica opcional (`Trig -> True`) que combina `Sin`, `Cos`, `Cot`, etc.
* Trabalha em aritmética modular (`Modulus -> n`).
* Pode fatorar sobre extensões algébricas (`Extension -> <algébrico>`).

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `Together[expr]` | forma normal "denominador comum" | sim |
| `Together[expr, opt -> val, ...]` | com opções | sim |
| `Together[expr, var]` | **não existe** | gera `Together::nonopt` |

* **Número de argumentos:** 1 obrigatório + lista de opções. Não há forma `Together[expr, x]`.
* **Tipo de entrada aceito:** qualquer expressão WL. Casos-limite verificados: inteiro (`5 -> 5`),
  zero (`0 -> 0`), lista vazia (`{} -> {}`), matriz (`{{1/x}} -> {{x^(-1)}}`), raízes (`Sqrt[x]`),
  exponenciais, símbolos arbitrários.
* **Tipo de saída:** normalmente `Times[num, den^-1]` (uma fração) ou `Plus` se o resultado vira soma.
  Verificado: `Head[Together[1/x + 1/y]] === Times`; `Head[Together[a/(a+b) + b/(a+b)]] === Plus`
  (pois o resultado é exatamente `1`).
* **Atributos:** `{Listable, Protected}` (verificado via `Attributes[Together]`).
  * `Listable` ⇒ aplica elemento a elemento em `List`/`Matrix`: `Together[{1/x, 1/y}] -> {x^(-1), y^(-1)}`,
    `Together[{{1/x}}] -> {{x^(-1)}}`.
  * `Protected` ⇒ não se pode fazer `Together[f_] := ...` nem `ClearAll[Together]`.
* **Options[]** devolve exatamente `{Extension -> None, Modulus -> 0, Trig -> False}`.

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | O que controla |
|-------|--------|--------|----------------|
| `Extension` | `None` | `None`, um algébrico (`Sqrt[2]`), lista/regra de fatores | fatorar/cancelar sobre extensão algébrica do corpo de base |
| `Modulus` | `0` | inteiro ≥ 0 (`0` desliga) | trabalhar em `IntegerMod n` em vez de `Rational` |
| `Trig` | `False` | `True`/`False` | combinar funções trigonométricas antes de formar o denominador comum |

Testes de valores inválidos / comportamentos observados neste build 12.3:

```mathematica
Together[x/y, x]        (* segundo argumento posicional NÃO é opção *)
(* Together::nonopt: Options expected (instead of x) beyond position 1 in Together[-, x].
   An option must be a rule or a list of rules.  => a chamada devolve a própria expressão junto com x/y *)
```

Observações verificadas:

* Um segundo argumento **não-option** produz `Together::nonopt` e `Together` devolve a expressão original
  (no teste a saída foi a forma 2D `x/y`, marcada pelo texto do erro). Ou seja: **o erro é um aviso,
  não uma interrupção** — `Check[..., msg, {Together::nonopt}]` é necessário para capturá-lo.
* `Extension -> Sqrt[2]` foi aceito e mudou o resultado:
  `Together[1/(x - Sqrt[2]) + 1/(x + Sqrt[2]), Extension -> Sqrt[2]] -> (-2*x)/((Sqrt[2] - x)*(Sqrt[2] + x))`.
* `Modulus -> 5` foi aceito: `Together[(x^3 - 1)/(x - 1), Modulus -> 5] -> 1 + x + x^2`.
* `Trig -> True` foi aceito: `Together[Sin[x] + Cot[x], Trig -> True] -> ((1 + 2*Cos[x] - Cos[2*x])*Csc[x])/2`.
  Sem a opção, `Together[Cot[x]] -> Cot[x]` (nada a fazer).

---

## 4. Exemplos verificados (executados no kernel 12.3)

Todas as linhas abaixo são cópias da saída real (`InputForm`).

```mathematica
(* E1 *) Together[1/x + 1/y]
(* E2 *) Together[(x^2 - 1)/(x - 1)]
(* E3 *) Together[1/x + 1/y + 1/z]
(* E4 *) Together[a/(a + b) + b/(a + b)]
(* E5 *) Together[1/(x + 1) + 1/(x + 2) + 1/(x + 3)]
(* E6 *) Together[x/(x + 1)^2 + 1/(x + 1)]
(* E7 *) Together[E^x + E^(-x)]
(* E8 *) Together[Sqrt[x]/x + 1/x]
(* E9 *) Together[Table[1/(x + k), {k, 1, 3}]]   (* lista *)
(* E10 *) Together[Together[1/x + 1/y]]          (* idempotência *)
(* E11 *) Together[(x + y)/(x y)]                (* já está junto *)
(* E12 *) Together[{1/x, 1/y}]                   (* Listable *)
```

Saída real, linha a linha:

```
E1  (x + y)/(x*y)
E2  1 + x
E3  (x*y + x*z + y*z)/(x*y*z)
E4  1
E5  (11 + 12*x + 3*x^2)/((1 + x)*(2 + x)*(3 + x))
E6  (1 + 2*x)/(1 + x)^2
E7  (1 + E^(2*x))/E^x
E8  (1 + Sqrt[x])/x
E9  {(1 + x)^(-1), (2 + x)^(-1), (3 + x)^(-1)}      (* Table devolve LISTA: Listable age por elemento! *)
E10 (x + y)/(x*y)                                   (* idempotente *)
E11 (x + y)/(x*y)
E12 {x^(-1), y^(-1)}
```

Casos-limite adicionais verificados:

```mathematica
Together[0]                     (* -> 0 *)
Together[5]                     (* -> 5 *)
Together[{}]                    (* -> {} , sem mensagem *)
Together[x/y + y/x]             (* -> (x^2 + y^2)/(x*y) *)
Together[{{1/x + 1/y}}]         (* -> {{(x + y)/(x*y)}} *)
Together[Sqrt[2] x + x/Sqrt[2]] (* -> (3*x)/Sqrt[2]  (sem Extension, não racionaliza) *)
```

Contraste com as operações irmãs (mesma entrada):

```mathematica
Together[(x^2 - 1)/(x - 1) + (x^3 - 1)/(x - 1)]  (* -> 2 + 2*x + x^2 *)
Cancel  [(x^2 - 1)/(x - 1) + (x^3 - 1)/(x - 1)]  (* -> 2 + 2*x + x^2  (igual aqui) *)
Cancel  [1/x + 1/y]                              (* -> x^(-1) + y^(-1) : NÃO junta *)
Apart   [(3 x - 2)/((x - 1) (x + 2))]            (* -> 1/(3*(-1 + x)) + 8/(3*(2 + x)) *)
```

---

## 5. Peculiaridades e armadilhas

1. **`Together` também simplifica.** Muitos esperam "só colocar em denominador comum", mas
   `Together[(x^2-1)/(x-1)]` devolve `1 + x`: ele fatora numerador/denominador e cancela. Se você quer
   apenas o denominador comum **sem**-cancelamento, use `Numerator`/`Denominator` manualmente ou `Cancel`
   depois de `Together`.
2. **`Listable` engana com `Table`/listas de frações.** `Together[Table[1/(x+k),{k,1,3}]]` devolve uma
   lista de frações separadas — o MMC é calculado *por elemento*. Para juntar todos os termos de uma
   lista, use `Total[...]` primeiro: `Together[Total[Table[1/(x+k),{k,1,3}]]]`.
3. **`Trig -> False` por padrão.** Somas com `Tan`, `Cot`, `Sec` ficam intocadas. Ative `Trig -> True`
   para obter uma única fração trigonométrica (e espere formas com `Csc`/`Cot` no numerador).
4. **Extensões algébricas exigem `Extension`.** Sem ela, `Together` não racionaliza denominadores com
   `Sqrt[2]`; com `Extension -> Sqrt[2]` o resultado muda de forma (mas nem sempre "melhora" — veja E acima).
5. **`Modulus` muda o anel.** Em `Modulus -> 5`, `Together[(x^3-1)/(x-1)] -> 1 + x + x^2`, que é o resultado
   correto em GF(5), não em Q. Comparar com o resultado racional dá conclusões erradas.
6. **Mensagem `nonopt` não interrompe.** Como mostrado, `Together[expr, x]` apenas avisa. Código defensivo:
   `Quiet[Check[Together[e], $Failed, {Together::nonopt}]]`.
7. **Ordem/normalização do denominador.** O denominador sai fatorado em fatores lineares
   (`(1 + x)*(2 + x)*(3 + x)`), não expandido. Para expansão, encadeie `Expand` ou `Collect[..., x]`.
8. **Idempotência:** `Together[Together[e]] == Together[e]` (verificado). Isso é útil para pipelines.
9. **Nota de ambiente (scripts `.wls`):** chamadas com parênteses são inválidas neste parser —
   `Print("x", 1)` gera `ToExpression::sntx`. Use sempre colchetes: `Print["x", 1]`.
   Esse é o erro mais comum ao escrever scripts para `wolframscript -file`.

---

## 6. Funções relacionadas (existência checada com `ValueQ`/`MemberQ[Names["System`*"], ...]`)

| Função | Existe | Papel em relação a `Together` |
|--------|--------|-------------------------------|
| `Cancel` | existe em `Names["System`*"]`, `Options -> {Extension -> None, Modulus -> 0, Trig -> False}` | cancela fator comum sem juntar denominadores |
| `Apart` | existe em `Names["System`*"]`, `Options -> {Modulus -> 0, Trig -> False}` | direção inversa: frações parciais |
| `Expand` | existe em `Names["System`*"]` | expande produtos/potências (complementar) |
| `Factor` | existe em `Names["System`*"]` | fatoração pura; usada internamente pelo cancelamento |
| `Numerator`, `Denominator` | existe em `Names["System`*"]` | inspecionam o resultado de `Together` |
| `CoefficientRules`, `Exponent` | existe em `Names["System`*"]` | estrutura do numerador obtido |
| `Together` em `FunctionDomain` | `FunctionDomain` existe (`MemberQ[Names["System`*"],"FunctionDomain"] -> True`) embora `ValueQ[FunctionDomain] -> False` (ver nota abaixo) | domínio da fração resultante |

**Nota importante sobre o teste de existência:** `ValueQ` **não** é um teste confiável de existência no
kernel 12.3. Verificado: `ValueQ[FunctionDomain] -> False` mesmo `FunctionDomain[1/x, x]` funcionando;
e `Length[DownValues[Together]] -> 0` apesar de `Together` ser uma função real. O teste robusto usado
nesta documentação é `MemberQ[Names["System`*"], nome]`, que devolveu:

```
MemberQ[Names["System`*"], "FunctionDomain"]    -> True
MemberQ[Names["System`*"], "TermsList"]         -> False
MemberQ[Names["System`*"], "DomainRestrictions"] -> False
```

Veja `C:/Users/astro/ref_docs/TermsList.md` e `C:/Users/astro/ref_docs/DomainRestrictions.md`.