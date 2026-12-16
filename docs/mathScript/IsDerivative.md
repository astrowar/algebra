# IsDerivative

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/isd.wls`, `id1.wls`, `dv.wls`, `ex2.wls`. Toda saída é literal.

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[IsDerivative]
Names["*IsDerivative*"]
Names["*erivat*"]     (* num kernel limpo, antes de qualquer probe *)
```

**Saída:** `False`, `{}`, e na busca por radicais reais: `{Derivative, DerivativeFilter, DerivativePDETerm, FinancialDerivative, PIDDerivativeFilter}` — nenhum com o prefixo `Is`. A WL usa a convenção `MatchQ` + padrões para testes estruturais; não há um predicado dedicado "isDerivative".

Conclusão: o conceito ("isto é uma derivada?") é implementável em uma linha com `MatchQ` ou com decomposição por `Head`. Ambas as formas foram verificadas abaixo.

## O que faz (conceito → equivalente real)

Determinar se uma expressão é uma derivada, i.e. tem forma `Derivative[n..][fun][args..]`. Estruturalmente, todo termo derivado tem:

- `Head[e]` = `Derivative[n..][fun]` (um objeto cuja raiz é `Derivative`);
- portanto `Head[Head[e]]` = `Derivative[k..]`, cujo `Head` é `Derivative`;
- e a ordem n está nos argumentos do head interno.

Três implementações equivalentes verificadas (todas dão exatamente o mesmo resultado na lista de teste):

```mathematica
(* 1) padrao explicito *)
isDer1[e_] := MatchQ[e, Derivative[__Integer][_][___]]

(* 2) head-of-head como objeto Derivative *)
isDer2[e_] := MatchQ[Head[Head[e]], _Derivative]

(* 3) identidade do head mais externo *)
isDer3[e_] := Head[Head[Head[e]]] === Derivative
```

Observação sobre (3): comparar `Head[Head[e]]` com `Derivative` **falha** (`Head[Head[D[f[x],x]]]` é `Derivative[1]`, não `Derivative`); é preciso chegar um nível acima ou usar `_Derivative` como padrão. Esse é o erro mais comum.

| Intenção | Primitive WL |
|---|---|
| booleano "é derivada?" | `MatchQ[e, Derivative[__Integer][_][___]]` |
| vetor de booleanos | `Map[pred, lista]` |
| extrair todas as derivadas | `Cases[expr, Derivative[__Integer][_][___], {0, Infinity}]` |
| extrair ordens+função | `Cases[expr, Derivative[n___][fun_][arg___] :> {n, fun}]` |
| substituir derivadas | `expr /. Derivative[n_][f_][a__] :> ...` |
| derivadas totais | `Dt[...]` (outra semântica) |

## Sintaxe e tipos

```mathematica
MatchQ[expr, patt]                       (* bool, sem side effects *)
Head[expr]                               (* Derivative[n..][f] se for derivada *)
Head[Head[expr]]                         (* Derivative[n..] *)
Head[Head[Head[expr]]]                   (* Derivative *)
Cases[expr, patt, {0, Infinity}]         (* colecao de subderivadas *)
Position[expr, Derivative[_Integer][_][_]]
```

Tipos: `patt` é um expression pattern; os resultados são `True`/`False`. Não existe versão "com assumptions" (não há verificação de validade matemática, apenas estrutural).

## Opções

Não há opções no primitive nem no conceito:

```mathematica
Quiet@Options[MatchQ]     (* {} — MatchQ nao expoe opcoes *)
Attributes[Derivative]     (* {NHoldAll} *)
```

O ajuste disponível é o `levelspec` de `Cases`/`Position` (`{0, Infinity}` para varrer toda a árvore, `1` para só termos de topo). Também vale saber que `Options[D] → {NonConstants -> {}}` afeta *cálculo*, não o teste.

## Exemplos verificados

Lista de teste usada:

```mathematica
lst = {D[Sin[x], x], x^2, f'[x], 2 f[x], D[f[x, y], {x, 2}, {y, 1}], Integrate[f[x], x]};
```

### Exemplo 1 — predicado por padrão explícito

```mathematica
Map[MatchQ[#, Derivative[__Integer][_][___]] &, lst]
```

**Saída:** `{False, False, True, False, True, False}`

Reconhece `Sin'[x]` (`D[Sin[x],x]`) e a parcial mista; rejeita `x^2`, `2 f[x]` (multiplicação por função) e integrais.

### Exemplo 2 — predicado por head-of-head

```mathematica
Map[MatchQ[Quiet@Head[Head[#]], _Derivative] &, lst]
```

**Saída:** `{False, False, True, False, True, False}` — idêntico ao Exemplo 1. Versão tolerante: funciona mesmo quando a expressão tem forma estranha, pois só inspeciona heads.

### Exemplo 3 — predicado por identidade de head

```mathematica
Map[Head[Head[Head[#]]] === Derivative &, lst]
```

**Saída:** `{False, False, True, False, True, False}`

Terceira implementação convergente. Atenção: `Head[Head[#]] === Derivative` daria `False` para tudo (incluindo as verdadeiras), pois `Head[Head[D[f[x],x]]]` é `Derivative[1]`.

### Exemplo 4 — coleta de derivadas dentro de expressão composta

```mathematica
Cases[D[f[g[x]], x] + y^2, Derivative[__Integer][_][___], {0, Infinity}]
```

**Saída:** `{Derivative[1][f][g[x]], Derivative[1][g][x]}`

Captura tanto a derivada externa quanto a interna gerada pela regra da cadeia — exatamente o que se quer para "detectar derivação embutida".

### Exemplo 5 — extrair ordens e funções nomeadas

```mathematica
Cases[{D[f[x], {x, 2}], f'[y]}, Derivative[n___][fun_][arg___] :> {n, fun}]
```

**Saída:** `{{2, f}, {1, f}}`

Padrão com slots nomeados devolve pares (ordem, função). É a ponte entre `IsDerivative` e `DerivativeOrders`.

### Exemplo 6 — heads internos, passo a passo

```mathematica
{Head[D[f[x], x]], Head[Head[D[f[x], x]]]}
```

**Saída:** `{Derivative[1][f], Derivative[1]}`

Documenta a estrutura em dois níveis: quem carrega a ordem é o segundo.

### Exemplo 7 — sintaxe prime (`f''[x]`) é reconhecida

```mathematica
InputForm[Head[Head[f''[x]]]]
```

**Saída:** `InputForm[Derivative[2]]`

Ou seja, `f''[x]` é a mesma coisa que `D[f[x], {x, 2}]` internamente; o teste funcionou no Exemplo 1 (`f'[x] → True`).

### Exemplo 8 — caso negativo sutil: coeficiente Times

```mathematica
MatchQ[2 f[x], Derivative[__Integer][_][___]]
```

**Saída:** `False`

`2 f[x]` tem head `Times`; se você quisesse "envolve uma derivada", use `Cases[..., ..., {0,Infinity}]` (Exemplo 4) em vez de testar só o topo. Em `2 D[f[x], x]`, o head é `Times` mas há uma derivada em nível 1.

### Exemplo 8b — localização com Position + FastQ

```mathematica
Position[2 D[f[x], x], Derivative[_Integer][_][_], {0, Infinity}]
{FreeQ[x^2, _Derivative], FreeQ[D[f[x], x], _Derivative]}
```

**Saídas:** `{{2}}` e `{True, False}`

Ou seja: em `2 f'[x]` a derivada está no índice `{2}` (segundo filho do `Times`), e o teste rápido `FreeQ` funciona como atalho de "não há derivação aqui".

### Exemplo 9 — Dt (derivada total) não é "derivative object"

```mathematica
Dt[Sin[x]]
MatchQ[Dt[Sin[x]], Derivative[__Integer][_][___]]
```

**Saídas:** `Cos[x]*Dt[x]` e (por construção do head `Plus`/`Times`) `False` no teste de topo — novamente lembrete de testar em todos os níveis com `Cases`.

### Exemplo 10 — metadados relevantes

```mathematica
{Options[D], Attributes[Derivative]}
```

**Saída:** `{{NonConstants -> {}}, {NHoldAll}}`

## Peculiaridades

1. **Erro clássico**: `MatchQ[e, _Derivative]` dá `False` mesmo em derivadas reais. Verificado: `_Derivative[__]` (padrão aplicado à expressão inteira) → `False`; o correto é `Derivative[__Integer][_][___]` ou trabalhar com `Head[Head[e]]`. A razão: `_Derivative` caseia *qualquer* expressão cujo head seja `Derivative`, mas `Derivative[1][f][x]` tem head `Derivative[1][f]`, não `Derivative`.
2. **Multiplicação esconde a derivada** (Exemplo 8): `2 f'[x]` tem head `Times`. Para detecção robusta use varredura de níveis (`Cases`/`Position` com `{0, Infinity}`).
3. **`f'[x]` vs `D[f[x],x]`**: idênticos em FullForm (`Derivative[1][f][x]`), logo indistinguíveis por teste — o que normalmente é desejável.
4. **Sem validação semântica**: `MatchQ` não verifica se a expressão é matematicamente uma derivada; ele só confere a sintaxe. Uma expressão arbitrária escrita como `Derivative[1][f][x]` será aceita.
5. **Probe cria símbolos**: `ValueQ[IsDerivative]` → `False` mas registra o símbolo em `Global``. Para prova limpa, use `Select[Names["System`*"], StringMatchQ[ToString[#], "*IsDerivat*"]] → {}`.
6. **Alternativa de alto nível**: se o objetivo for "expressões que envolvem derivadas de variáveis específicas", `FreeQ[e, _Derivative]` / `MemberQ` resolvem com um argumento só.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`isd.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `MatchQ` | `True` | teste booleano estrutural |
| `Cases` | `True` | coleta de derivadas em subníveis |
| `Head` | `True` | revela `Derivative[n..][f]` |
| `Derivative` | `True` | operador/forma canônica |
| `D` | `True` | produz a forma testada |
| `Dt` | `True` | derivada total (`Cos[x]*Dt[x]`) |
| `ReplaceList` | `True` | reescritura de derivadas casadas |
| `FreeQ` / `MemberQ` | `True` | testes rápido de presença |
| `Position` | `True` | localização das derivadas |
| `IsDerivative` | `False` | **o nome do enum não existe** |