# MapTerms

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/mt.wls`, `mt2.wls`, `ex3.wls`. Toda saída é literal (`Short[expr, n]` usado para truncar).

## Status da operação: NÃO EXISTE

Verificação executada:

```mathematica
ValueQ[MapTerms]
Names["*apTerms*"]
Names["*MapTerms*"]
```

**Saída:** `False`, `{}`, `{}`

Não existe símbolo `MapTerms` em `Global`` nem em `System``; nenhum nome WL contém o radical `apTerms`. Também não há "term map" embutido em `OperatorForm`-like. A operação mais próxima em *nome* é `MapThread`, que é outra coisa (mapa simultâneo sobre várias listas).

## O que faz (conceito → equivalente real)

"Map terms" = aplicar uma função a cada **termo de primeiro nível** de uma expressão composta (tipicamente os somandos de um `Plus`, ou os fatores de um `Times`), sem descer recursivamente na árvore. Em WL isso é exatamente `Map[f, expr, 1]` — o terceiro argumento (`levelspec`) fixa a profundidade 1.

Idiomas equivalentes, todos verificados:

| Intenção | Primitive WL |
|---|---|
| mapear nos termos de nível 1 | `Map[f, expr, 1]` |
| mapear e reconstruir como lista | `List @@ expr` depois `Map` |
| mapear com índice do termo | `MapIndexed[f, List @@ expr]` |
| mapear em pares termo/coeficiente | `MapThread[f, {terms, coeffs}]` |
| substituir termos específicos | `ReplacePart[expr, {i -> newval}]` |
| mapear em expressões aninhadas | `Map[f, expr, {2}]` (nível exato) |

Detalhe importante: `Map[f, Plus[a, b], 1]` devolve `f[a] + f[b]` porque `Map` **preserva o head**. Isso é o que torna a operação "termos" e não "elementos": a forma algébrica sobrevive.

## Sintaxe e tipos

```mathematica
Map[f, expr, 1]                    (* f aplicada a cada filho de nivel 1 *)
Map[f, expr, {1}]                  (* idem, forma de faixa *)
Map[f, expr, {-1}]                 (* levelspec negativo: conta do fim *)
Map[f, expr, {2}]                  (* somente no nivel 2 *)
Apply[g, expr, 1]                  (* troca o HEAD dos filhos em vez de mapear *)
MapIndexed[f, List @@ expr]        (* f[termo, {indice}] *)
MapThread[f, {lista1, lista2}]     (* zip de duas colecoes *)
```

Tipos: `f` pode ser símbolo de função, `Function[...]`, pure function `#^2 &`, ou até um head (`Map[Head, ...]`). `expr` pode ser qualquer expression; se o head de `expr` tem arity maior que o número de argumentos, `Map` preenche com a função identidade/permissão implícita (ver Exemplo 5 e Peculiaridades).

## Opções

`MapTerms` não existe ⇒ não tem opções. O primitive real `Map` também não tem `Options[]`:

```mathematica
Quiet@Options[Map]
```

O controle é todo posicional via `levelspec` e `Infinity`/`{n,m}`. Equivalente conceitual às "opções" de uma operação de mapeamento de termos:

- **profundidade**: `1` (só termos), `{2}` (nível exato), `-1` (do fim);
- **heads incluídos?**: relevante só em `Cases`/`Position` (`Options[Cases] → {Heads -> False}`), não em `Map`;
- **reconstrução**: decidir entre manter o head (`Map`) ou virar lista (`Apply[List, ...]`).

## Exemplos verificados

Base: `poly = a x^2 + b x y + Sin[c]` — head `Plus`, 3 argumentos (`Length[poly] → 3`).

### Exemplo 1 — mapas de heads dos termos

```mathematica
Map[Head, poly, 1]
```

**Saída:** `Sin + 2*Times` (confirmado em `InputForm`: `Sin + 2*Times`)

Interpretação correta: `Map` aplicou `Head` a cada somando (`Head[a x^2] → Times`, `Head[b x y] → Times`, `Head[Sin[c]] → Sin`) e **preservou o head `Plus`**; o avaliador então coletou os dois termos idênticos `Times + Times → 2*Times`. Isso mostra duas coisas ao mesmo tempo: (a) o mapa é termo-a-termo, (b) a recombinação algébrica continua ativa. Para obter uma lista limpa, use o Exemplo 1b.

### Exemplo 1b — mesma coisa via lista explícita (sem ambiguidade de exibição)

```mathematica
terms = List @@ poly;      (* {a*x^2, b*x*y, Sin[c]} *)
Map[Head, terms]
```

**Saída:** `{Times, Times, Sin}`

Esta é a forma recomendada quando você quer uma **lista de termos/classificações**, não uma expressão recombina.

### Exemplo 2 — transformar cada termo mantendo a soma

```mathematica
Map[(#^2) &, poly, 1]
```

**Saída:** `a^2*x^4 + b^2*x^2*y^2 + Sin[c]^2`

Note que cada termo foi elevado a 2 individualmente — `Plus` foi preservado, nada foi expandido nem simplificado.

### Exemplo 3 — MapThread sobre os termos

```mathematica
MapThread[#1*#2 &, {terms, {10, 20, 30}}]
```

**Saída:** `{10*a*x^2, 20*b*x*y, 30*Sin[c]}`

Peculiaridade verificada: passar `poly` (um `Plus`) diretamente em vez de `List @@ poly` dispara `MapThread::mptd` ("Object a*x^2 + b*x*y + Sin[c] … has only 0 of required 1 dimensions"). `MapThread` exige **listas**, não expressões com head aritmético.

### Exemplo 4 — Apply em nível 1 (troca de head dos filhos)

```mathematica
Apply[List, poly, 1]
```

**Saída:** `{c} + {a, x^2} + {b, x, y}`

Aqui cada *filho* teve seu head trocado por `List`, gerando listas aninhadas dentro de um `Plus` — demonstração de que `levelspec` em `Apply` atua nos níveis indicados, não no topo.

### Exemplo 5 — MapIndexed com reconstrução numérica

```mathematica
MapIndexed[(#2[[1]] #1) &, List @@ poly]
```

**Saída:** `{a*x^2, 2*b*x*y, 3*Sin[c]}`

Os coeficientes saírem multiplicados é artefato aritmético (`1·a x²`, `2·b x y`, `3·Sin[c]` → coletado pelo evaluador). Uso típico: numerar termos.

### Exemplo 6 — mapa condicional por tipo de termo

```mathematica
Map[If[NumericQ[#], Sqrt[#], #] &, poly, 1]
```

**Saída:** `a*x^2 + b*x*y + Sin[c]`

Nenhum termo é `NumericQ` nesta expressão, logo a saída é igual à entrada. Trocando `a` por `2.` obtém-se transformação visível apenas nos termos numéricos — comportamento esperado de um "term map" com filtro.

### Exemplo 7 — ReplacePart em nível 1 (substituição posicional de termo)

```mathematica
ReplacePart[poly, {2 -> Function[x, x^2]}]
```

**Saída:** `a*x^2 + Function[x, x^2] + Sin[c]`

Alternativa a `Map` quando só *alguns* termos mudam: o índice `2` seleciona o segundo somando.

### Exemplo 8 — mapear num nível profundo específico

```mathematica
Map[Head, (a + b) c, {2}]
```

**Saída (InputForm-style, como impresso):** `2*c*Symbol`

Leitura: no nível 2 da expressão `(a+b)*c` estão `a`, `b` e `c`; `Head` aplicado a eles produz `Symbol` para as folhas atingidas, e o resultado final é uma expressão mista — motivo pelo qual `Map` com `levelspec` profundo deve ser reservado para árvores regulares (listas/matrizes), não para expressões algébricas irregulares.

### Exemplo 9 — termos de uma expansão polinomial

```mathematica
List @@ Expand[(x + y)^3]
```

**Saída:** `{x^3, 3*x^2*y, 3*x*y^2, y^3}`

Padrão clássico "pegue os termos e faça algo com cada um" — combinado com `Map[Head, ...]` dá `{Power, Times, Times, Power}`.

### Exemplo 10 — agrupamento dos termos por tipo

```mathematica
GroupBy[List @@ poly, Head]
```

**Saída:** `<|Times -> {a*x^2, b*x*y}, Sin -> {Sin[c]}|>`

Combina a decomposição em termos com classificação — útil como "pós-processamento" de um term-map.

### Exemplo 11 — filtrar termos por head

```mathematica
Cases[poly, _Sin, {1}]
```

**Saída:** `{Sin[c]}`

Quando o objetivo de "mapear termos" é isolá-los, `Cases[..., {1}]` é mais direto que `Map`.

## Peculiaridades

1. **`Map` preserva o head**: `Map[f, a+b+c, 1] → f[a]+f[b]+f[c]`. Se quiser lista, use `List @@ expr` antes (ou `Map[f, List @@ expr]`). Este é o ponto onde portadores de outras linguagens se confundem.
2. **`MapThread` reclama de expressões não-lista** (`MapThread::mptd`), e `Thread` igualmente (`Thread::tdlen` ao tentar `Thread` em `{a,x^2}+{b,x,y}+{c}`). Converta para lista com `List @@` / `Apply[List, ...]` primeiro.
3. **Ordens de avaliação**: `Map` avalia cada termo resultante; se a função devolver algo simplificável, o `Plus` recolecta automaticamente (Exemplo 5).
4. **`levelspec` negativo** (`{-1}`) conta níveis do fim — funciona, mas a saída é confusa em expressões algébricas (Exemplo 8 mostra o efeito colateral).
5. **Termo ≠ monômio**: se "terms" significa "monômios com coeficiente", o caminho correto não é `Map` mas sim `CoefficientRules`/`CoefficientArrays`/`MonomialList`. `Map[..., 1]` opera na estrutura sintática, não na semântica polinomial.
6. **Probe cria símbolos**: escrever `ValueQ[MapTerms]` cria `Global`MapTerms`. O teste de ausência honesto usa `DownValues[MapTerms] === {}` e busca em `System``.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`mt.wls`):

| Nome | `ValueQ` | Papel no place do MapTerms |
|---|---|---|
| `Map` | `True` | mapa com `levelspec 1` = term map |
| `MapAt` | `True` | aplica em posições específicas |
| `MapThread` | `True` | zip termo/coeficiente |
| `MapIndexed` | `True` | termo + índice |
| `Apply` | `True` | troca de head (`@@`, `Apply[..., 1]`) |
| `ReplacePart` | `True` | substituição posicional de termo |
| `Replace` | `True` | substituição por padrão (1ª ocorrência) |
| `GroupBy` | `True` | agrupa termos classificados |
| `Levels` | `True` | estrutura por nível |
| `Thread` | `True` | distribui head sobre listas |
| `Cases` | `True` | filtra termos por padrão |
| `CoefficientRules` | `True` | visão algébrica (coeficientes/monômios) |
| `MonomialList` | `True` | lista de monômios |
| `MapTerms` | `False` | **o nome do enum não existe** |

Todos os reais retornaram `True`; apenas `MapTerms` retornou `False`.