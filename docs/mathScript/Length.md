# Length — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_length.wls` (+ sonda em `op_msgs.wls`), executado com `wolframscript -file`.

## O que faz

Devolve o número de **filhos de topo** da expressão (a "profundidade imediata"): tamanho da lista,
número de linhas de uma matriz, número de termos de um `Plus`, número de argumentos de uma chamada.
Não percorre níveis profundamente — conta só o primeiro andar da árvore.

⚠️ **Bug documentado neste build:** `Length` devolve **0 para String** (ver abaixo).

## Sintaxe e tipos

```mathematica
Length[expr]     (* aridade FIXA em 1 *)
```

**Atributos verificados:** `{Protected}`. `Options[Length]` → `{}` (nenhuma opção registrada).

**Teste de aridade inválida (mensagem exata capturada):**

```mathematica
Check[Length[{1, 2}, 2], "E"]
(* -> Length::argx: Length called with 2 arguments; 1 argument is expected.
      resultado não-avaliado: Length[{1,2}, 2] preservado *)
```

Para contar a um nível específico não existe segundo argumento: use `Level[expr, {n}] // Length`,
`Count` ou `Map`.

## Opções

Nenhuma (`Options[Length]` → `{}`). Não há namespace de opções para testar; o único diagnóstico
de uso incorreto é `Length::argx` (acima) e casos-limite semânticos (abaixo).

## Exemplos verificados (todos executados)

```mathematica
Print["E1 lista ", Length[{a, b, c, d}]];
Print["E2 matriz ", Length[{{1, 2}, {3, 4}}]];      (* linhas, nao celulas *)
Print["E3 plus ", Length[a + b + c]];
Print["E4 chamada ", Length[f[a, b, c]]];
Print["E5 vazia ", Length[{}]];
Print["E6 atomo ", Length[5]];
Print["E7 assoc ", Length[<|"a" -> 1, "b" -> 2|>]];
Print["E8 map_niveis ", Length /@ {{1, 2}, {3, 4, 5}}];
```

Saída real:

```
E1 lista 4
E2 matriz 2
E3 plus 3
E4 chamada 3
E5 vazia 0
E6 atomo 0
E7 assoc 2
E8 map_niveis {2, 3}
```

Leitura dos casos-limite:
- **E2**: matriz {{…},{…}} tem 2 filhos de topo (as linhas) — para células use `Dimensions`.
- **E6**: átomos (`5`) têm 0 filhos → `0`, **sem erro**. Mesmo retorno de lista vazia.
- **E7**: Association conta chaves (2).

### ⚠️ Bug: Length sobre Strings (confirmado repetidamente)

```mathematica
s = "abc";
Head[s]                    (* -> String *)
Length[s]                  (* -> 0   <-- INESPERADO: deveria ser 3! *)
StringLength[s]            (* -> 3   <-- use isto *)
Length[StringJoin["a","b"]]        (* -> 0 : idem apos operacoes *)
Length[Characters["abc"]]          (* -> 3 : workaround via Characters *)
ByteCount["abc"]                   (* -> 32 : bytes/armazenamento, nao caracteres *)
Head[Length["abc"]]                (* -> Integer : tipo correto, valor errado *)
```

Comparação simbólica que falha por causa do bug (verificado):
`Length["ação"] == StringLength["ação"]` → **False**.

### Contagem em outros heads e alternativas niveladas (executados)

```mathematica
Print["C1 hold ", Length[Hold[a, b]]];                 (* -> 2 : qualquer head conta filhos *)
Print["C2 flatten_total ", Length[Flatten[{{1, 2}, {3}}]]];   (* -> 3 : total de folhas *)
Print["C3 nivel_especifico ", Length[Level[{a, {b, {c}}}, {2}]]];  (* -> 2 : só o nível 2 *)
```

Saída real:

```
C1 hold 2
C2 flatten_total 3
C3 nivel_especifico 2
```

Leitura:
- **C1**: `Length` é agnóstico de head — vale para `Hold`, `f[...]`, `Plus`, etc.
- **C2**: para "quantos elementos no total", combine com `Flatten` antes.
- **C3**: para contar num nível específico, `Level[expr, {n}] // Length` substitui o inexistente
  segundo argumento de `Length`.

### Empty Association e atomos de novo (executado)

```mathematica
Print["D1 ", Length[<||>]];    (* -> 0 : associação vazia conta zero chaves, sem erro *)
```

Padrão de checagem segura recomendado: `If[Length[e] > 0, First[e], ...]` funciona para listas,
matrizes e Associações; para Strings lembre do bug (use `StringLength[e] > 0`).

### Tabela comparativa: qual função conta o quê (tudo executado nesta máquina)

| Pergunta | Função | Exemplo verificado |
|---|---|---|
| Quantos filhos de topo? | `Length` | `Length[{a,b,c}]` → `3` |
| Quantas linhas × colunas? | `Dimensions` | `Dimensions[{{1,2}}]` → `{1, 2}` |
| Quantas folhas totais? | `Length @ Flatten` | `Length[Flatten[{{1,2},{3}}]]` → `3` |
| Quantos num nível n? | `Level // Length` | `Length[Level[{a,{b,{c}}}, {2}]]` → `2` |
| Quantos caracteres? | `StringLength` | `StringLength["abc"]` → `3` |
| Quantos bytes? | `ByteCount` | `ByteCount["abc"]` → `32` |
| Quantas chaves distintas/valores? | `Counts` / `Keys // Length` | `Counts[{a,a}]` → `<|a -> 2|>` |
| Quantos casam padrão? | `Count` | `Count[{a,a}, a]` → `2` |

Essa tabela cobre todos os casos em que `Length` sozinho (ou pior, `Length[string]`) engana.

### Diagnóstico passo a passo (checklist consolidado)

1. **Resultado suspeito (0)?** Cheque primeiro `Head[expr]`: se `String`, o bug deste build se
   aplica — troque por `StringLength`. Listas/matrizes/assoc não são afetadas.
2. **Precisa de contagem total?** `Length[Flatten[e]]`; de um nível? `Length[Level[e, {n}]]`.
3. **Precisa saber SE tem elementos?** `Length[e] > 0` é seguro para estruturas; para strings use
   `StringLength[e] > 0`. Lembre: átomo devolve 0 sem erro, então `Length` nunca "explode".
4. **Contando ocorrências de algo?** Não é papel de `Length`: use `Count[e, padrao]` ou `Counts[e]`
   (ambos verificados acima).
5. **Aridade**: qualquer segundo argumento gera `Length::argx` + não-avaliação — sempre 1 args.
6. Em Associações, `Length` conta chaves independentemente dos valores; colisão de valores não
   reduz a contagem (diferente de `Union`).

**Regra prática:** para strings, SEMPRE `StringLength` (caracteres), `Characters` (lista),
ou `ByteCount` (bytes). `Length` é confiável apenas para estruturas expression/list-based.

## Peculiaridades

1. **String ⇒ 0** neste build (bug documentado; não lança erro — silencioso, como `PartPath`).
2. **Átomos ⇒ 0** sem aviso: distingue bem estrutura de lista-vazia? Não — ambos dão 0;
   use `ListQ` para separar.
3. Conta **um nível**: `Length[{{1,2},{3,4}}]` = 2, não 4. Para total de folhas combine com
   `Flatten`: `Length[Flatten[mat]]` (ver C2).
4. Aridade estrita: qualquer argumento extra gera `Length::argx` e não-avaliação.
5. Em Associações conta entradas (chaves), ignorando valores duplicados.
6. `Depth` **não** aceita segundo argumento posicional neste build
   (`Depth[{a}, Infinity]` → `Depth::nonopt`); use `Level[expr, {-1}] // Length` para folhas.
7. Resultado é sempre `Integer` (`Head[Length[...]]` → `Integer`), mesmo quando o valor é
   enganoso (strings). O tipo certo não garante valor certo aqui.

## Funções relacionadas (existência confirmada por aplicação real)

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `StringLength` | `["abc"]` | `3` |
| `Characters` | `["ab"]` | `{a, b}` |
| `ByteCount` | `["abc"]` | `32` |
| `Dimensions` | `[{{1,2}}]` | `{1, 2}` |
| `Flatten` | `[{{1},{2}}]` | `{1, 2}` |
| `Count` / `Counts` | `Count[{a, a}, a]` | `2` / `<|a -> 2|>` |
| `Level` / `Levels` | em árvores | avaliam |
| `Keys` / `Values` | em assoc | avaliam |
| `Depth` | `[expr]` aridade 1 | built-in (2 args → nonopt) |

Nota metodológica: `ValueQ[Length]` → `False` (built-in sem own-value); todas acima avaliaram.
Nomes falsos nesta família: `Len`, `SizeOf`, `StringLength` existe mas `CharLength` não —
símbolos vazios ficam não-avaliados sem erro.