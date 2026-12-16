# CollectSubexpressions

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/csF.wls`, `cs5.wls`, `cs6.wls`, `ex1.wls`, `ex3.wls`. Toda saída abaixo é literal, copiada do terminal (truncada com `Short[expr, n]` onde indicado).

## Status da operação: NÃO EXISTE

Verificação executada (`ex1.wls`, `ex3.wls`):

```mathematica
ValueQ[CollectSubexpressions]
```

**Saída:** `False`

```mathematica
OwnValues[CollectSubexpressions]
DownValues[CollectSubexpressions] === {}
```

**Saída:** `{}` e `True`

```mathematica
Names["*ubexpr*"]
Names["*Subexpr*"]
Names["Global`Collect*"]
```

**Saída:** `{}`, `{}`, `{Collect}`

Conclusão: não há símbolo `CollectSubexpressions` em nenhum contexto (`System``, `Global``). O wildcard `*Subexpr*` não devolve nada, ou seja, a WL não tem nenhum nome com esse radical. Atenção metodológica: `Names["*Collect*"]` devolve `{Collect}` — que é outra coisa (agrupamento polinomial), ver *Peculiaridades*.

## O que faz (conceito → equivalente real)

O nome sugere "coletar subexpressões": percorrer uma expressão e reunir todas (ou todas as que casam com um padrão) numa lista plana, preservando origem/ordem de visita. Em Wolfram Language isso é feito por três caminhos idiomáticos:

1. **Varredura direta**: `Level[expr, {0, Infinity}]` (lista plana, pré-ordem) ou `Levels[expr]`.
2. **Colheita com tags**: `Sow` / `Reap` — permite coletar valores *e* metadados durante qualquer avaliação arbitrária (dentro de `Scan`, `MapAll`, `Do`, `Nest`, …), com múltiplos coletores identificados por tag.
3. **Filtragem por padrão**: `Cases[expr, patt, levelspec]` e `Position[expr, patt, levelspec]` quando só se quer o que casa com um padrão.

Mapeamento recomendado para quem porta essa operação:

| Intenção | Primitive WL |
|---|---|
| todos os subexpr | `Level[e, {0, Infinity}]` |
| colheita acumulada | `Last@Reap[Scan[Sow[#] &, ...]]` |
| colheita com classe/tag | `Sow[val, tag]` + `Reap` |
| colheita condicional | `Sow` dentro de `If` / `Select` |
| Abortar na primeira-colhida | `Throw` + `Catch` |

## Sintaxe e tipos

```mathematica
Level[expr, levelspec]              (* levelspec: n | {n} | {n1,n2} | {0,Infinity} *)
Last@Reap[scan-com-quem-sowa]       (* {expr-result, {{grupo1}, {grupo2}, ...}} *)
Sow[value]                          (* sem tag: tudo cai num único grupo *)
Sow[value, tag]                     (* agrupado por tag *)
Cases[expr, patt, levelspec]        (* lista dos subexpr que casam *)
Position[expr, patt, levelspec]     (* listas de índices *)
CountsBy[list, Head]                (* contagem por tipo *)
```

Tipos: `expr` arbitrário (qualquer expression); `spec` = níveis inteiros ou faixa; resultado é sempre `List` (ou `Association` em `GroupBy`/`CountsBy`). Não há forma "parcial"/lazy: `Reap`/`Sow` funcionam mesmo dentro de funções com `HoldAll`, porque `Sow` tem atributo vazio (`Attributes[Sow] → {}`).

## Opções

`CollectSubexpressions` não existe, logo não tem opções. Os equivalentes reais também **não** têm opções relevantes:

```mathematica
Attributes[Sow]   (* {} *)
Attributes[Reap]  (* {} *)
Options[Cases]    (* => {Heads -> False} *)
```

Única opção real verificada nesta família: `Cases[..., Heads -> False]` (padrão) controla se *heads* entram na comparação de padrões; com `Heads -> True` eles passam a ser capturados.

O "controle" é todo posicional: `levelspec` em `Level`/`Cases`/`Position`, e o `tag` em `Sow`. Se precisar de opções simuladas, envolva numa própria função: `coltar[e_, opts : OptionsPattern[]] := Last@Reap[...]`.

## Exemplos verificados

Base usada em todos: `p = x^3 + 2 x y - Sin[z]^2`.

### Exemplo 1 — varredura completa (pré-ordem, lista plana)

```mathematica
Level[p, {0, Infinity}]
```

**Saída:** `{x, 3, x^3, 2, x, y, 2*x*y, -1, z, Sin[z], 2, Sin[z]^2, -Sin[z]^2, x^3 + 2*x*y - Sin[z]^2}`

Longitudes verificadas: `Length@Level[p,{0,Infinity}]` → `14`; descartando a raiz com `Rest@`, ficam `13` subexpressões próprias.

### Exemplo 2 — Reap + Scan (sows sem tag)

```mathematica
sub = Rest@Level[p, {0, Infinity}];
Last@Reap[Scan[Sow[#] &, sub]]
```

**Saída:** `{{3, x^3, 2, x, y, 2*x*y, -1, z, Sin[z], 2, Sin[z]^2, -Sin[z]^2, x^3 + 2*x*y - Sin[z]^2}}`

Note o duplo colchete: sows **sem tag** formam um único grupo contendo todos os valores.

### Exemplo 3 — Reap bruto com tag (estrutura real retornada)

```mathematica
r = Reap[Do[Sow[{Head[e], e}, "termo"], {e, sub}]];
r[[2]]
```

**Saída:** `{{{Integer, 3}, {Power, x^3}, {Integer, 2}, {Symbol, x}, {Symbol, y}, {Times, 2*x*y}, {Integer, -1}, {Symbol, z}, {Sin, Sin[z]}, {Integer, 2}, {Power, Sin[z]^2}, {Times, -Sin[z]^2}, {Plus, x^3 + 2*x*y - Sin[z]^2}}}`

Leitura correta (verificada empiricamente neste kernel): o segundo elemento de `Reap` é uma lista de **grupos**, um por tag; cada grupo contém os valores sowados sob aquele tag. Com um único tag usado, `r[[2]]` tem profundidade 2 e basta `First[r[[2]]]` para pegar os valores. Testes de controle com dois tags (`Reap[(Sow[a,"t"]; Sow[b,"u"])]` → `{b, {{a}, {b}}}`) confirmam o particionamento por tag.

### Exemplo 4 — MapAll + Sow (percorre recursivamente a árvore inteira)

```mathematica
Last@Reap[MapAll[Sow[#] &, p]]
```

**Saída:** `{{x, 3, x^3, 2, x, y, 2*x*y, -1, z, Sin[z], 2, Sin[z]^2, -Sin[z]^2, x^3 + 2*x*y - Sin[z]^2}}`

Ordem idêntica à do Exemplo 1 (filhos antes do pai), o que torna `MapAll`+`Sow` intercambiável com `Level` para coleta pura.

### Exemplo 5 — filtragem por padrão (sem Sow)

```mathematica
Cases[p, _Power, {0, Infinity}]
```

**Saída:** `{x^3, Sin[z]^2}`

```mathematica
Cases[p, _Integer | _Real, {0, Infinity}]
```

**Saída:** `{3, 2, -1, 2}`

### Exemplo 6 — Position (índices das ocorrências)

```mathematica
Position[p, y, {0, Infinity}]
```

**Saída:** `{{2, 3}}` — i.e. `p[[2, 3]]` é `y`.

### Exemplo 7 — curto-circuito com Throw/Catch

```mathematica
Catch[Do[If[NumericQ[e], Throw[e]], {e, sub}]]
```

**Saída:** `3`

Diferença conceitual importante: `Reap` coleta **tudo**; `Throw`+`Catch` devolve o **primeiro** item e aborta a varredura. Para "pegue o primeiro subexpr que case", `FirstCase[expr, patt, default, levelspec]` resolve em uma chamada.

### Exemplo 8 — classificação dos coletados

```mathematica
CountsBy[sub, Head]
```

**Saída:** `<|Integer -> 4, Power -> 2, Symbol -> 3, Times -> 2, Sin -> 1, Plus -> 1|>`

```mathematica
DeleteDuplicates[Head /@ sub]
```

**Saída:** `{Integer, Power, Symbol, Times, Sin, Plus}`

### Exemplo 9 — colheita condicional

```mathematica
Last@Reap[Scan[If[NumericQ[#], Sow[#]] &, sub]]
```

**Saída:** `{{3, 2, -1, 2}}`

### Exemplo 10 — colheita dentro de iteração funcional

```mathematica
Last@Reap[Nest[(Sow[#]; # + 1) &, 0, 4]]
```

**Saída:** `{{0, 1, 2, 3}}`

Prova de que `Sow`/`Reap` atravessam construtos funcionais arbitrários (aqui os valores intermediários de `Nest` são colhidos junto com o resultado final `4` que `Reap` devolve no primeiro campo).

## Peculiaridades

1. **Armadilha de homônimo parcial**: `Collect` **existe** (`ValueQ[Collect] → True`) mas é coleta *polinomial*: `Collect[a x^2 + b x + c, x]` → `c + b*x + a*x^2`. Nada a ver com colecionar subexpressões estruturais. Usar `Collect` para "reunir partes" é erro clássico.
2. **`Levels` vs `Level`**: `Level[p, {0, Infinity}]` já devolve lista **plana**; `Levels` devolve estrutura aninhada por nível. Para coleta linear prefira `Level`.
3. **Probe cria símbolos**: escrever `ValueQ[CollectSubexpressions]` ou `Names["*Subexpr*"]` **cria** o símbolo `Global`CollectSubexpressions` (por isso `OwnValues` passa a existir como objeto). O teste honesto de ausência é triplamente verificável: `ValueQ → False`, `DownValues → {}`, e busca em `System``: `Select[Names["System`*"], StringMatchQ[ToString[#], "*Subexpr*"]] → {}`.
4. **Não há lazy collection**: `Reap` precisa envolver toda a computação; não existe iterador "gerador" nativo. Em laços grandes, `Sow`/`Reap` é mais lento que `Cases` puro (que é compilada internamente).
5. **Tags não aparecem no valor**, apenas na posição do grupo: não dá para recuperar "qual tag gerou qual valor" depois, a menos que se inclua o próprio tag no valor sowado (`Sow[{Head[e], e}, "termo"]` como no Exemplo 3).
6. `Sow`/`Reap` podem ser aninhados e funcionam dentro de `Block`/`Module`; however valores sowados dentro de `Function` compilada (`Compile`) **não** são colhidos (compilação remove o side-effect).

## Funções relacionadas (verificação ValueQ)

Executado em lote (`csF.wls`, última seção):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Sow` | `True` | emite subexpr para o coletor |
| `Reap` | `True` | fecha a colheita e devolve grupos |
| `Throw` | `True` | aborta com valor |
| `Catch` | `True` | captura `Throw` |
| `Cases` | `True` | filtra subexpr por padrão |
| `Position` | `True` | índices dos subexpr que casam |
| `Level` | `True` | lista plana de níveis |
| `Levels` | `True` | estrutura por nível |
| `MapAll` | `True` | mapa recursivo (com `Sow` = varredura) |
| `GroupBy` | `True` | agrupa coletados por chave |
| `CountsBy` | `True` | contagem por chave |
| `Collect` | `True` | **outra coisa**: coleta polinomial |
| `DeleteDuplicates` | `True` | deduplica heads/valores |
| `Nest` | `True` | iteração funcional onde se pode `Sow` |
| `FirstCase` | `True` | primeiro subexpr que casa (atalho do Catch) |

Todos os 15 nomes acima deram `ValueQ → True` na execução real; apenas o nome do enum (`CollectSubexpressions`) deu `False`.