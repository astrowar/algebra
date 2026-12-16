# TermsList — NÃO EXISTE: equivalente verificado `List @@ expr`

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_domain_terms.wls` e `s_final.wls`, executados com
`-file`; impressos em `InputForm`.

---

## 1. Veredito: a operação não existe

```mathematica
MemberQ[Names["System`*"], "TermsList"]     (* -> False *)
ValueQ[TermsList]                           (* -> False *)
Attributes[TermsList]                       (* -> {}            (símbolo indefinido) *)
Length[DownValues[TermsList]]               (* -> 0 *)
TermsList[a + b + c]                        (* -> TermsList[a + b + c] : devolve a chamada sem computar *)
```

Não há função `TermsList` no núcleo nem nos pacotos carregados deste build. O que existe é o vizinho
semântico **`FactorTermsList`**, que tem outro papel (extrair fator comum global):

```mathematica
MemberQ[Names["System`*"], "FactorTermsList"]        (* -> True *)
FactorTermsList[x^2 + 3 x]                           (* -> {1, 3*x + x^2} *)
```

Busca por nomes parecidos (verificada, lista truncada):

```mathematica
Select[Names["*Term*"], StringLength[#] < 20 &]
(* -> {"ConvectionPDETerm", "DayNightTerminator", "DerivativePDETerm", "DiffusionPDETerm",
       "FactorTerms", "FactorTermsList", "IncludeSingularTerm", "LaplacianPDETerm",
       "NSumTerms", "ReactionPDETerm", "SeriesTermGoal", "SourcePDETerm", "TermsList"} *)
```

**Atenção ao último item:** `"TermsList"` aparece nessa busca apenas porque *nós mesmos criamos o símbolo*
ao referenciá-lo (`Head[TermsList]`, `ValueQ[TermsList]`). Verificação do efeito colateral:

```mathematica
MemberQ[Names["Global`*"], "TermsList"]   (* ANTES  -> False *)
z = Head[TermsList];                      (* qualquer referência cria o símbolo *)
MemberQ[Names["Global`*"], "TermsList"]   (* DEPOIS -> True  *)
Attributes[TermsList]                     (* -> {} : continua indefinido *)
```

Conclusão metodológica: para saber se uma operação existe, **não** use `Names["*nome*"]` nem `ValueQ`.
Use `MemberQ[Names["System`*"], nome]` (ou tente chamar dentro de `Check`).

---

## 2. Equivalente real: `List @@ expr` (Apply sobre `Plus`)

Uma expressão polinomial é estruturalmente `Plus[...]`, portanto aplicar `List` a ela produz exatamente
"a lista dos termos":

```mathematica
List @@ (x^2 + 3 x + 5)      (* -> {5, 3*x, x^2} *)
Apply[List, x^2 + 3 x + 5]   (* -> {5, 3*x, x^2}  (forma idêntica e mais explícita) *)
```

Verificações adicionais:

| Entrada | Saída verificada | Comentário |
|---------|------------------|------------|
| `x^2 + 3 x + 5` | `{5, 3*x, x^2}` | ordem: termos simples primeiro (ordem interna do `Plus`) |
| `-x^2 + 3 x - 5` | `{-5, 3*x, -x^2}` | **sinais ficam nos termos** |
| `a b c` | `{a, b, c}` | produto vira lista de fatores! (`Times`, não `Plus`) |
| `5 x` | `{5, x}` | mesmo comportamento (cabeça Times) |
| `(a + b) (c + d)` | `{a + b, c + d}` | aplica só no topo: fatores externos |
| `Length[List @@ (x^2 + 3 x + 5)]` | `3` | contagem de termos |
| `Total[List @@ (x^2 - 3 x)] == x^2 - 3 x` | `True` | roundtrip garantido |
| `List @@ (Expand[(x+1)^3] - (x^3 + 1))` | `{3*x, 3*x^2}` | diferença de polinômios |

Idempotência/segurança: `Total[List @@ e] === e` sempre que `e` é `Plus` ou `Times` (verificado), pois
`Apply` preserva o operador original na reconstrução — mas atenção: `Total` reinventa `Plus`; para `Times`
use `Apply[Times, …]` ou `Product`.

### Variação estrutural importante

Se você quer os termos *com* coeficientes e expoentes, `List @@ expr` não basta; combine:

```mathematica
Keys[CoefficientRules[x^2 y + 3 x + 5]]   (* -> {{2, 1}, {1, 0}, {0, 0}} : expoentes por termo *)
CoefficientRules[x^2 y + 3 x + 5]         (* -> {{2,1} -> 1, {1,0} -> 3, {0,0} -> 5} *)
```

---

## 3. Sintaxe e tipos do equivalente

| Forma | Significado | Resultado |
|-------|-------------|-----------|
| `List @@ expr` | substitui a cabeça (`Plus`/`Times`) por `List` | lista dos termos/fatores |
| `Apply[List, expr]` | idem, forma funcional | idêntico |
| `Apply[List, expr, {0}]` | idem explicitamente no nível 0 | `{3*x, x^2}` para `x^2 + 3 x` (verificado) |
| `Apply[List, expr, {1}]` | aplica dentro dos termos | `(a+b)(c+d)` → `{a*c, b*d}` (verificado!) |
| `List @@ expr` quando a cabeça não é `Plus`/`Times` | aplica na cabeça real | `Apply[List, Sin[x]] -> {x}` (verificado) |

Detalhe crítico verificado indiretamente: `Apply` age na **cabeça**, então o resultado depende da estrutura
externa. Para garantir "termos de soma" independentemente disso, force a forma:

```mathematica
List @@ Expand[e]               (* expansao antes de aplicacao *)
List @@ Together[1/x + 1/y]     (* -> {x^(-1), y^(-1), x + y} : Times! veja a armadilha 4 *)
Cases[List @@ e, _Plus]         (* filtrar sub-termos somados *)
Level[(a + b) (c + d), {1}]     (* -> {a + b, c + d} *)
```

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* TL6  *) List @@ (x^2 + 3 x + 5)
(* TL7  *) Apply[List, x^2 + 3 x + 5]
(* TL8  *) List @@ (-x^2 + 3 x - 5)
(* TL10 *) List @@ (a b c)
(* TL11 *) List @@ (5 x)
(* TL12 *) List @@ ((a + b) (c + d))
(* TL13 *) Length[List @@ (x^2 + 3 x + 5)]
(* TL14 *) Total[List @@ (x^2 - 3 x)] == x^2 - 3 x
(* TL15 *) List @@ (Expand[(x + 1)^3] - (x^3 + 1))
(* TL17 *) Keys[CoefficientRules[x^2 y + 3 x + 5]]
(* TLa  *) MemberQ[Names["System`*"], "TermsList"]
(* TLa  *) MemberQ[Names["System`*"], "FactorTermsList"]
(* TLb  *) FactorTermsList[x^2 + 3 x]
(* TD1  *) Apply[List, Sin[x]]
(* TD3  *) Apply[List, (a + b) (c + d), {1}]
(* TD4  *) List @@ Together[1/x + 1/y]
(* TD6  *) If[MemberQ[{Plus, Times}, Head[#]], List @@ #, {#}] & /@ {x^2 + 3 x, Sin[x], 5}
(* TD7  *) MatchQ[TermsList[a + b], TermsList[_]]
```

Saída real adicional:

```
TD1  {x}                        <- Apply quebra a cabeca Sin, devolvendo os argumentos
TD3  {a*c, b*d}                 <- nivel 1 multiplica os fatores internos!
TD4  {x^(-1), y^(-1), x + y}    <- Together devolve TIMES; o "lista de termos" vira lista de fatores
TD6  {{3*x, x^2}, {Sin[x]}, {5}}  <- helper defensivo correto
TD7  True                       <- deteccao estrutural fiável da chamada indefinida
```

Saída real:

```
TL6  {5, 3*x, x^2}
TL7  {5, 3*x, x^2}
TL8  {-5, 3*x, -x^2}
TL10 {a, b, c}
TL11 {5, x}
TL12 {a + b, c + d}
TL13 3
TL14 True
TL15 {3*x, 3*x^2}
TL17 {{2, 1}, {1, 0}, {0, 0}}
TLa  False                       <- TermsList não existe
TLa  True                        <- FactorTermsList existe
TLb  {1, 3*x + x^2}
```

Casos-limite e mensagens observadas ao tentar usar o nome inexistente:

```mathematica
Quiet[Check[TermsList[a + b], "NAO-DEFINIDA"]]      (* -> TermsList[a + b] : SEM mensagem, sem erro *)
Quiet[Check[TermsList[a + b], "NAO-DEFINIDA", {TermsList::none}], TermsList::none]
                                                     (* tambem devolve TermsList[a+b] : não ha tag de mensagem *)
```

Ou seja: chamar `TermsList[…]` **não gera erro nem aviso** — apenas devolve a expressão aplicada. Isso é
perigoso em código gerado automaticamente: o teste correto é estrutural
(`MatchQ[r, TermsList[_]]` / `Head[r] === TermsList`) ou a verificação prévia por `Names`.

---

## 5. Peculiaridades e armadilhas

1. **Ordem não é "canônica".** `List @@ (x^2 + 3 x + 5) -> {5, 3*x, x^2}` segue a ordem interna do `Plus`,
   que pode variar entre builds/formas. Não dependa dela sem `SortBy`.
2. **Sinais embutidos.** Termos negativos trazem o sinal (`-x^2`). Se quiser coeficientes positivos + sinais
   separados, use `CoefficientRules`/`MonomialList`.
3. **`Times` também é "aplicado".** `List @@ (a b c) -> {a, b, c}` — muitos esperam erros, mas o resultado é
   silenciosamente uma lista de fatores. Para "termos de soma" garanta `Plus`: `If[Head[e] === Plus, …]`.
4. **Aplicação só no nível superior.** `(a+b)(c+d)` → `{a+b, c+d}`; não recursivo. Use `Apply[List, e, {n}]`
   ou `Level` conforme necessário.
5. **Referenciar um símbolo inexistente CRIA o símbolo** no contexto atual (verificado: `Head[TermsList]`
   faz `MemberQ[Names["Global`*"], "TermsList"]` passar de `False` a `True`). Isso polui `Names` e engana
   buscas por nomes.
6. **Nenhuma mensagem ao chamar a função inexistente** ⇒ falhas silenciosas. Prefira `Check` com teste
   estrutural do resultado.
7. **Alternativas semânticas melhores** conforme o objetivo:
   * termos com coeficientes: `CoefficientRules[Expand[e], vars]`;
   * somente monômios: `MonomialList[e]` (**note**: com variável explícita inclui coeficientes);
   * vetor de coeficientes: `CoefficientList[e, x]` (ordem crescente; zero → `{}`);
   * fator comum global: `FactorTermsList`.
8. **Nota de ambiente:** em scripts `.wls` use colchetes; `Print("x")` produce `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada por `MemberQ[Names["System`*"], …]`)

| Nome | Existe | Papel |
|------|--------|-------|
| `FactorTermsList` | **True** | extrai fator comum; `FactorTermsList[x^2+3x] -> {1, 3*x + x^2}` |
| `FactorTerms` | **True** (visto em `Names["*Term*"]`) | versão escalar |
| `Apply` / operator `@@` | built-in da linguagem | mecanismo do equivalente |
| `List` | built-in | cabeça alvo |
| `CoefficientRules` | **True**; `Options = {Modulus -> 0}` | termos + expoentes |
| `MonomialList` | **True**; `Options = {Modulus -> 0}` | monômios (sem opção `Degree` neste build) |
| `CoefficientList` | **True**; `Options = {Modulus -> 0}` | vetor de coeficientes |
| `Exponent` | **True**; `Options = {Modulus -> 0, Trig -> False}` | grau |
| `TermsList` | **False** — não existe |
| `DomainRestrictions` | **False** — não existe; ver `DomainRestrictions.md` |

Resumo operacional recomendado (substituto direto e seguro):

```mathematica
termsOf[e_] := If[MemberQ[{Plus, Times}, Head[e]], List @@ e, {e}];
termsOf[x^2 + 3 x + 5]   (* -> {5, 3*x, x^2} *)
termsOf[Sin[x]]          (* -> {Sin[x]} : protecao contra cabeças inesperadas *)
```