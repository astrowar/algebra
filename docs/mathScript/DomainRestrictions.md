# DomainRestrictions — NÃO EXISTE: equivalente verificado `FunctionDomain`

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_domain_terms.wls`, `s_extras2.wls` e `s_verify2.wls`,
executados com `-file`; impressos em `InputForm`.

---

## 1. Veredito: a operação não existe

```mathematica
MemberQ[Names["System`*"], "DomainRestrictions"]   (* -> False *)
ValueQ[DomainRestrictions]                         (* -> False *)
Attributes[DomainRestrictions]                     (* -> {} : símbolo indefinido criado por referencia *)
Select[Names["*Domain*Restriction*"], True &]      (* -> {"DomainRestrictions"} : apenas o que NOS criamos *)
```

Não há função `DomainRestrictions` neste núcleo. O substituto oficial é **`FunctionDomain`**, que existe e
está plenamente funcional:

```mathematica
MemberQ[Names["System`*"], "FunctionDomain"]        (* -> True *)
Attributes[FunctionDomain]                          (* -> {Protected} *)
Options-free: FunctionDomain[expr, var]             (* forma padrao *)
```

**Armadilha metodológica importante (verificada):** `ValueQ[FunctionDomain] -> False` mesmo com a função
existindo e funcionando, porque `Attributes[ValueQ] = {HoldAll, Protected, ReadProtected}` — `ValueQ` analisa a
expressão *sem avaliá-la* e só devolve `True` quando há OwnValues visíveis. Portanto:

* teste correto de existência: `MemberQ[Names["System`*"], nome]`;
* teste auxiliar: `Length[Attributes[nome]] > 0` para símbolos literais (`Attributes[Together] -> {Listable, Protected}`,
  `Attributes[TermsList] -> {}`).

---

## 2. O equivalente real: `FunctionDomain[expr, vars]`

`FunctionDomain[expr, x]` devolve uma **condição lógica** descrevendo os valores de `x` para os quais `expr`
está definida sobre os números reais.

```mathematica
FunctionDomain[1/x, x]                    (* -> x < 0 || x > 0 *)
FunctionDomain[Sqrt[x], x]                (* -> x >= 0 *)
FunctionDomain[Log[x - 1] + 1/(x + 2), x] (* -> x > 1 : intersecao das duas restricoes *)
FunctionDomain[x^2 + 1, x]                (* -> True : polinomio nunca restringe *)
FunctionDomain[1/(x - y), {x, y}]         (* -> x - y != 0 *)
```

### Formas de saída observadas (todas verificadas)

| Forma | Exemplo verificado | Significado |
|-------|--------------------|-------------|
| Desigualdade simples | `FunctionDomain[Sqrt[x], x] -> x >= 0` | restrição direta |
| Disjunção | `FunctionDomain[1/x, x] -> x < 0 \|\| x > 0` | domínio exclui 0 |
| `NotElement[...]` | `FunctionDomain[Tan[x], x] -> NotElement[1/2 + x/Pi, Integers]` | "x/π − 1/2 ∉ ℤ", isto é, x ≠ π/2 + kπ |
| `Inequality[...]` | `FunctionDomain[ArcSin[x], x] -> Inequality[-1, LessEqual, x, LessEqual, 1]` | forma explícita `-1 ≤ x ≤ 1` |
| Condição algébrica | `FunctionDomain[1/(x - y), {x, y}] -> x - y != 0` | restrição polinomial |
| Parâmetro livre | `FunctionDomain[1/(x - a), x] -> a - x != 0` |o símbolo restante permanece como parâmetro |
| Desigualdade paramétrica | `FunctionDomain[Sqrt[a x], x] -> a*x >= 0` |não resolve para `x` sem hipóteses |
| `True` | `FunctionDomain[x^2+1, x]`, `FunctionDomain[ArcTan[x], x]` |domínio universal |

A forma `NotElement` é a mais impressionante e a menos documentada informalmente: para `Sec[x]`
o resultado foi exatamente o mesmo de `Tan[x]`:

```mathematica
FunctionDomain[Sec[x], x]  (* -> NotElement[1/2 + x/Pi, Integers] *)
```

### Sintaxe

| Forma | Status | Verificado |
|-------|--------|-----------|
| `FunctionDomain[expr, x]` | ok | sim |
| `FunctionDomain[expr, {x, y, …}]` | ok (multivariável) | `x - y != 0` |
| `FunctionDomain[expr]` | inválido | `FunctionDomain::argtu: … called with 1 argument; 2 or 3 arguments are expected.` |
| `FunctionDomain[]` | inválido | `FunctionDomain::argt: … called with 0 arguments; 2 or 3 arguments are expected.` |
| `FunctionDomain[expr, x, Reals]` | aceita (3º argumento = domínio) | devolve `x >= 0` para `Sqrt[x]`; `x > 1` para `Log[x-1]+1/(x+2)` |

* **Atributos:** `{Protected}` (não `Listable`!). Para listas use `Map`:
  ```mathematica
  Map[FunctionDomain[#, x] &, {1/x, Sqrt[x], Log[x]}]   (* -> {x < 0 || x > 0, x >= 0, x > 0} *)
  ```
* **Options[]**: `FunctionDomain` não expõe opções úteis nesta API; o terceiro argumento posicional é o domínio
  (`Reals`, `Integers`, `Complexes` conforme o caso).

---

## 3. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* DR5  *) FunctionDomain[1/x, x]
(* DR6  *) FunctionDomain[Sqrt[x], x]
(* DR7  *) FunctionDomain[Log[x - 1] + 1/(x + 2), x]
(* DR8  *) FunctionDomain[Tan[x], x]
(* DR9  *) FunctionDomain[ArcSin[x], x]
(* DR11 *) FunctionDomain[1/(x - y), {x, y}]
(* DR12 *) FunctionDomain[x^2 + 1, x]
(* DR13 *) Reduce[True && Denominator[1/x] != 0, x, Reals]
(* DR16 *) FunctionDomain[Piecewise[{{1, x > 0}}, 0], x]
(* DR-alt1 *) Reduce[x != 0, x, Reals]
(* DR-alt2 *) Solve[1/x == 0, x, Reals]
(* DR-alt8 *) FunctionDomain[1/(Sqrt[x] - 1), x]
(* FD-a *) FunctionDomain[Log[2, x], x]
(* FD-c *) FunctionDomain[x^(1/3), x]
(* FD-d *) FunctionDomain[1/Sqrt[x], x]
(* FD-e *) FunctionDomain[1/x + Sqrt[-x], x]
(* FD-f *) FunctionDomain[1/(x - a), x]
(* RD3 *) FunctionDomain[Abs[1/x], x]
(* RD4 *) FunctionDomain[Sqrt[a x], x]
(* RD6 *) Reduce[x y != 0, {x, y}, Reals]
```

Saída real:

```
DR5  x < 0 || x > 0
DR6  x >= 0
DR7  x > 1
DR8  NotElement[1/2 + x/Pi, Integers]
DR9  Inequality[-1, LessEqual, x, LessEqual, 1]
DR11 x - y != 0
DR12 True
DR13 x < 0 || x > 0                       <- Reduce e equivalente direto
DR16 True                                 <- Piecewise com default 0: dominio trivial
DR-alt1 x < 0 || x > 0
DR-alt2 {}                                <- Solve devolve lista vazia (+ Solve::fulldim aviso)
DR-alt8 Inequality[0, LessEqual, x, Less, 1] || x > 1     <- LEIA A NOTA 5!
FD-a x > 0                               <- log de base 2
FD-c x >= 0                             <- x^(1/3): restricao impuesta pelo evaluador principal
FD-d x > 0                              <- sqrt no denominador (estrito!)
FD-e x < 0                              <- intersecao de 1/x e Sqrt[-x]
FD-f a - x != 0                         <- parametro a permanece
RD3 x < 0 || x > 0                       <- Abs não adiciona restrição
RD4 a*x >= 0                            <- parametrico
RD6 (x < 0 && (y < 0 || y > 0)) || (x > 0 && (y < 0 || y > 0))
```

Casos-limite e mensagens capturados:

```mathematica
FunctionDomain[1/x]        (* FunctionDomain::argtu ... 1 argument  -> devolve a chamada original *)
FunctionDomain[]           (* FunctionDomain::argt  ... 0 arguments *)
Solve[1/x == 0, x, Reals]  (* Solve::fulldim ... ; -> {{}} (resultado degenerado!) *)
Reduce[x y != 0, {x,y}, Reals]  (* forma aninhada completa, sem perda de informação *)
```

Outras funções citadas que **não** resolvem restrições de domínio neste build (verificado por tentativa):

```mathematica
Singularities[1/x]                 (* -> Singularities[x^(-1)] : não computa *)
SurfaceProperties[{x^2+y^2<1},{x,y}]  (* -> devolve a chamada : não computa *)
```

---

## 4. Receitas práticas equivalentes a "DomainRestrictions"

```mathematica
(* (a) dominio de uma unica expressao *)
FunctionDomain[expr, x]

(* (b) restrictoes explicitas: pontos onde o denominador some *)
Solve[Denominator[Together[expr]] == 0, x]        (* 1/(x-1) -> {{x -> 1}} *)

(* (c) condição lógica completa (inclui casos-limite) *)
Reduce[Denominator[Together[expr]] != 0, x, Reals]

(* (d) dominios de varias expressoes de uma vez *)
Map[FunctionDomain[#, x] &, {1/x, Sqrt[x], Log[x]}]

(* (e) multivariavel *)
FunctionDomain[1/(x - y), {x, y}]                  (* -> x - y != 0 *)

(* (f) combinando com simplificação: CUIDADO, cancelar muda o domínio *)
FunctionDomain[(x^2 - 1)/(x - 1), x]          (* -> x < 1 || x > 1 *)
FunctionDomain[Cancel[(x^2 - 1)/(x - 1)], x]  (* -> True : a singularidade sumiu! *)
```

O item (f) é a armadilha conceitual central: **simplificar altera o domínio**. `Cancel[(x^2-1)/(x-1)]`
devolve `1 + x`, cujo domínio é todo ℝ, enquanto a expressão original exclui `x = 1`. Calcule as restrições
**antes** de cancelar.

---

## 5. Peculiaridades e armadilhas

1. **Nome inexistente ⇒ silêncio.** `DomainRestrictions[e, x]` devolve a própria expressão, sem erro e sem
   mensagem. Teste detecção estrutural: `MatchQ[r, DomainRestrictions[__]]`.
2. **Referenciar o símbolo cria o símbolo** em `Global``, o que faz `Names["*Domain*Restriction*"]` reportar
   `"DomainRestrictions"` como se existisse. Use sempre o filtro de contexto `System``.
3. **`ValueQ` engana nos dois sentidos**: `ValueQ[FunctionDomain] -> False` (função existe) e
   `ValueQ[s]` dentro de `Table`/`Do` → `True` (porque a variável do laço tem OwnValue, não a função testada).
4. **Saídas são condições lógicas, não booleanos.** `x < 0 || x > 0` precisa ser usado com `Reduce`/`Refine`/
   `FunctionDomain` novamente ou convertido com `ToRadicals`/`Reduce[...]` antes de comparações.
5. **Composição pode produzir condições enganosas — verificado numericamente.**
   `FunctionDomain[1/(Sqrt[x] - 1), x]` devolve `Inequality[0, LessEqual, x, Less, 1] || x > 1`, mas
   `N[1/(Sqrt[0.5] - 1)] -> -3.4142…` e `N[1/(Sqrt[2] - 1)] -> 2.4142…`: ambos existem sobre os reais,
   logo a condição exclui indevidamente `0 < x < 1`. O mesmo resultado sai de
   `Reduce[Denominator[Together[1/(Sqrt[x]-1)]] != 0 && x >= 0, x, Reals]`. Em casos com radicais dentro de
   denominadores, valide numericamente ou reescreva a expressão manualmente.
6. **Parâmetros permanecem livres** (`FD-f`, `RD4`): o resultado é uma condição em `x` **e** em outros símbolos.
   Use `Assuming[a > 0, …]` ou `Resolve[..., Reals]` para eliminá-los.
7. **`Piecewise` pode colapsar para `True`** (`DR16`), escondendo restrições reais das branches.
8. **Não é `Listable`**: use `Map`.
9. **Domínios inteiros/complexos** exigem o 3º argumento ou `Reduce[..., Integers]`; `FunctionDomain` trabalha
   por padrão sobre os reais.
10. **Nota de ambiente:** scripts `.wls` exigem colchetes nas chamadas; `Print("x")` produce `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada)

| Nome | Existe | Papel |
|------|--------|-------|
| `FunctionDomain` | **True** (`{Protected}`) | substituto direto; retorna condição lógica |
| `FunctionRange` | existe na WL padrão | intervalo de valores (complementar) |
| `Reduce` | **True** | versão "completa" das restrições (`x < 0 \|\| x > 0`) |
| `Solve` | **True** | localiza singularidades pontuais; avisa `::fulldim` em soluções contínuas |
| `Refine`, `Assuming` | existem | usam as condições obtidas |
| `Cancel`, `Together`, `Apart` | existem | **calcule o domínio antes de simplification** |
| `Exponent`, `CoefficientList`, `MonomialList`, `CoefficientRules`, `Collect`, `Degree` | existem | estrutura polinomial (ver docs próprias) |
| `TermsList` | **False** | equivalente `List @@ expr` |
| `DomainRestrictions` | **False** — não existe |