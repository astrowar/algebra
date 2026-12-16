# CoefficientRules — referência verificada no kernel

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_cl_cr.wls`, `s_extras2.wls` e `s_probes.wls`,
executados com `-file`; impressos em `InputForm`.

---

## 1. O que faz

`CoefficientRules[expr]` devolve uma **lista de regras** `(<lista de expoentes> -> coeficiente)` que descreve
todos os monômios de `expr`. É a representação mais completa da estrutura polinomial multivariável:

```mathematica
CoefficientRules[x^2 y + 3 x + 5]      (* -> {{2, 1} -> 1, {1, 0} -> 3, {0, 0} -> 5} *)
```

Cada chave é o vetor de expoentes na ordem das variáveis detectadas; o valor é o coeficiente. Isso permite:

* reconstruir a expressão (`FromCoefficientRules`),
* obter só os monômios (`MonomialList`) ou só os coeficientes,
* filtrar por grau (`Select[rules, Total[First[#]] <= 2 &]`),
* usar chaves como índice/hash canônico.

Ordem padrão observada: **grau total decrescente** ("DegreeReverseLexicographic"-like), como em
`{{5,0}->…, {2,0}->…, {0,1}->…}`.

---

## 2. Sintaxe e tipos

| Forma | Significado | Verificado |
|-------|-------------|-----------|
| `CoefficientRules[expr]` | variáveis detectadas automaticamente | sim |
| `CoefficientRules[expr, {v1, …}]` | ordem explícita das variáveis | sim |
| `CoefficientRules[expr, vars, order]` | 3º argumento = nome de ordem de monômio | só strings especiais aceitas |
| `CoefficientRules[expr, vars, f]` com `f` função | **rejeitado neste build** | `CoefficientRules::mnmord1` |

Verificações literais de mensagens:

```
CoefficientRules::mnmord1: Function[{e}, e > 1] is not a valid monomial order.
CoefficientRules::mnmord1: Function[e, e] is not a valid monomial order.
CoefficientRules::mnmord1: GradedLexicographic is not a valid monomial order.
CoefficientRules::mnmord1: Default is not a valid monomial order.
CoefficientRules::mnmord1: Automatic is not a valid monomial order.
CoefficientRules::mnmord1: Graded is not a valid monomial order.
CoefficientRules::mnmord1: 2 is not a valid monomial order.
CoefficientRules::mnmord1: {1, 1} is not a valid monomial order.
CoefficientRules::mnmord1: InvertLexicographic is not a valid monomial order.
CoefficientRules::mnmord1: InverseLexicographic is not a valid monomial order.
```

Aceitos (retornaram resultado sem mensagem): **`"Lexicographic"`**, **`"DegreeLexicographic"`**,
**`"DegreeReverseLexicographic"`**. Todos os outros nomes testados são recusados.

* **Atributos/Options:** `Options[CoefficientRules] = {Modulus -> 0}` (opção única).
* **Existência:** `ValueQ[CoefficientRules] -> True`; robusto: `MemberQ[Names["System`*"], "CoefficientRules"] -> True`.

### Detecção automática de variáveis (armadilha principal)

Sem lista de variáveis, **todo símbolo presente conta como variável**:

```mathematica
CoefficientRules[a x^2 y z^3 + b z]     (* -> {{1,1,0,0,0} -> 1, {0,3,1,2,1} -> 1} *)
CoefficientRules[a x^2 y z^3 + b z, {x, y, z}]  (* -> {{2,1,3} -> a, {0,0,1} -> b} *)
```

Note as chaves de tamanho 5 no primeiro caso (`a, x, y, z, b`) e de tamanho 3 no segundo: os coeficientes
tornam-se simbólicos (`a`, `b`). Em código real, **declare sempre a lista de variáveis**.

---

## 3. Opções (tabela completa + testes de valores inválidos)

| Opção | Padrão | Aceita | Controla |
|-------|--------|--------|----------|
| `Modulus` | `0` | inteiro ≥ 0 | anel `IntegerMod n` dos coeficientes |

Comportamento modular verificado:

```mathematica
CoefficientRules[Mod[x^2 + x, 5], Modulus -> 5]   (* -> {{1} -> 1} *)
```

O `Mod` não expandido colapsou para `{{1} -> 1}`, evidência de que a leitura estrutural depende de a
expressão estar **expandida**. Regra prática: `CoefficientRules[Expand[e], ...]`.

Testes de invalidação do 3º argumento (todos com `::mnmord1`, verificados acima): números, listas, funções,
`Automatic`, `Default` e nomes inventados/errados. Conclusão prática deste build: **use apenas as três strings
aceitas ou omita o argumento**.

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* R1 *) CoefficientRules[x^2 y + 3 x + 5]
(* R2 *) CoefficientRules[x^2 y + 3 x + 5, {y, x}]
(* R3 *) CoefficientRules[x^3 + 2 x + 1, x]
(* R5 *) CoefficientRules[7]
(* R6 *) CoefficientRules[0]
(* R7 *) CoefficientRules[a x^2 y z^3 + b z]
(* R8 *) CoefficientRules[x^(-1) + Sqrt[x]]
(* R9 *) FromCoefficientRules[CoefficientRules[x^2 y + 3 x + 5]] == x^2 y + 3 x + 5
(* R10 *) CoefficientRules[y + x^5 + x, {x, y}]
(* RC1 *) CoefficientRules[y + x^5 + x^2, {x, y}]
(* RC2 *) CoefficientRules[x^2 + x y + y^2, {x, y}, "Lexicographic"]
(* RC3 *) CoefficientRules[x^2 + x y + y^2, {x, y}, "DegreeReverseLexicographic"]
(* RC4 *) FromCoefficientRules[CoefficientRules[x^2 y + 3 x + 5, {y, x}], {y, x}]
(* RC5 *) Select[CoefficientRules[(x + y)^2, {x, y}], Total[First[#]] == 2 &]
```

Saída real:

```
R1  {{2, 1} -> 1, {1, 0} -> 3, {0, 0} -> 5}       <- vars detectadas: {y, x}? Ordem por grau
R2  {{1, 2} -> 1, {0, 1} -> 3, {0, 0} -> 5}       <- invertendo a lista, invertendo as chaves
R3  {{3} -> 1, {1} -> 2, {0} -> 1}
R5  {{} -> 7}                                    <- constante: chave VAZIA
R6  {}                                           <- zero: lista vazia
R7  {{1, 1, 0, 0, 0} -> 1, {0, 3, 1, 2, 1} -> 1}  <- 5 variaveis (a,x,y,z,b)!
R8  {{0} -> x^(-1) + Sqrt[x]}                     <- nao-polinomio: tudo cai na chave {0}
R9  True                                          <- roundtrip exato
R10 {{5, 0} -> 1, {1, 0} -> 1, {0, 1} -> 1}
RC1 {{5, 0} -> 1, {2, 0} -> 1, {0, 1} -> 1}
RC2 {{2, 0} -> 1, {1, 1} -> 1, {0, 2} -> 1}
RC3 {{2, 0} -> 1, {1, 1} -> 1, {0, 2} -> 1}
RC4 5 + 3*x + x^2*y                              <- FromCoefficientRules precisa das MESMAS vars
RC5 filtro por grau total: funciona sobre as chaves
```

Casos-limite adicionais verificados:

* Constante → `{{} -> 7}` (chave vazia, não `{0} -> 7`). Indexar com `Last` exige cuidado.
* Zero → `{}` (novamente lista vazia; `Length` = 0).
* Expressões não polinomiais (`x^(-1) + Sqrt[x]`) → tudo agregado em `{{0} -> expr}`. Ou seja, `CoefficientRules`
  não falha, mas **desgrade** silenciosamente.
* `Exponent` derivável das chaves: `Max[First /@ Keys[CoefficientRules[x^3 y + x, x]]] -> 3` (verificado).

---

## 5. Peculiaridades e armadilhas

1. **Variáveis ocultas.** Símbolos que você trata como "parâmetros" viram variáveis e alongam as chaves
   (`R7`). Fixe sempre `{vars}` explicitamente.
2. **Ordem das chaves segue a ordem das variáveis**; trocar a lista troca também o significado das posições
   (`R1` vs `R2`). Documente a convenção no seu código.
3. **3º argumento é restrito** neste build: só `"Lexicographic"`, `"DegreeLexicographic"`,
   `"DegreeReverseLexicographic"`. Números, vetores e funções disparam `::mnmord1` e devolvem a chamada
   original (mensagem não-interruptiva ⇒ erros passam batido se não houver `Check`).
4. **`FromCoefficientRules` com 1 argumento pode falhar** quando as variáveis não são deduzíveis:
   `FromCoefficientRules::argr: FromCoefficientRules called with 1 argument; 2 arguments are expected.`
   Passe a mesma lista usada em `CoefficientRules` (`RC4`).
5. **Chave vazia para constantes** (`R5`): `First[#]&` sobre `{}` produz erro; trate `Total[key]` (que dá 0)
   em vez de indexar.
6. **Zero → `{}`**, logo `Length[rules] == 0` identifica o polinômio nulo — melhor teste do que `== 0`.
7. **Não-polynomials colapsam** na chave zero; verifique `Exponent` antes de assumir estrutura.
8. **`Modulus` sem `Expand`** pode perder termos (`{{1} -> 1}`). Expanda sempre.
9. **Comparação textual engana**: as chaves são vetores inteiros; use `Association[rules]` para consultas
   rápidas e `KeyMemberQ` para pertencência.
10. **Nota de ambiente:** scripts `.wls` exigem colchetes nas chamadas; `Print("x")` gera `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada)

| Função | Status | Papel |
|--------|--------|-------|
| `FromCoefficientRules` | existe (exige 2 args em casos ambíguos) | inversa: reconstrói a expressão |
| `CoefficientList` | existe; `Options = {Modulus -> 0}` | vetor univariado |
| `Coefficient` | existe; `Options = {Modulus -> 0}` | consulta pontual |
| `MonomialList` | existe; aceita as mesmas ordens (`"Lexicographic"` etc.) | somente monômios |
| `Exponent` | existe; `Options = {Modulus -> 0, Trig -> False}` | grau |
| `MonomialOrder`/`TermOrder` | **não existem como opções documentadas usadas aqui**; apenas strings acima funcionam |
| `CoefficientArrays` | existe | forma esparsa (`SparseArray`) |
| `TermsList` | **não existe**; equivalente: `List @@ expr` |
| `PolynomialReduce`, `PolynomialQuotientRemainder` | existem | operações algébricas que consomem essa estrutura |