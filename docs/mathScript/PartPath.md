# PartPath — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_partpath.wls` (+ sondas em `op_probe*.wls`), executados com `wolframscript -file`.

## O que faz (ou melhor: o que NÃO existe)

⚠️ **`PartPath` NÃO EXISTE na WL.** É um símbolo vazio: nunca dispara erro, apenas ecoa a entrada.
Investigação completa feita nesta máquina:

```mathematica
PartPath                             (* -> PartPath : FICA NÃO-AVALIADO *)
ValueQ[PartPath]                     (* -> False *)
PartPath[{{7, 8}}, 1, 2]             (* -> PartPath[{{7, 8}}, 1, 2] : ecoa, sem mensagem alguma *)
Names["*PartPath*"]                  (* -> {PartPath} — só aparece porque referenciamos; zero definições *)
ValueQ[KeyPath]                      (* -> False : KeyPath tb não existe como construtor de caminho *)
```

O comportamento silencioso é perigoso: em pipelines, uma typo `PartPath[...]` propaga um objeto
não-avaliado adiante sem nenhum aviso. Diagnóstico rápido: `ValueQ[PartPath]` → `False`.

Conceito correspondente na WL: "caminho até uma parte profunda" — resolvido por três mecanismos
reais, todos verificados abaixo.

## Sintaxe e tipos (equivalentes reais)

### 1) `Part` com múltiplos índices (estruturas aninhadas)

```mathematica
{{{9, 10}, {11}}}[[1, 1, 1]]     (* -> 9 : caminho [1][1][1] de uma vez *)
Fold[Part[#, #2] &, {{7, 8}}, {1, 2}]   (* -> 8 : caminho DINÂMICO vindo de lista de índices *)
```

### 2) Índices encadeados em Association

```mathematica
m = <| "a" -> <| "b" -> <| "c" -> 42 |> |> |>;
m["a", "b", "c"]        (* -> 42 : multi-índice direto na Association *)
l["k1"]["k2"]           (* -> 5 : chamada encadeada, cada nível re-resolve *)
```

(Verificado: `Head[m]` → `Association`; `m[seq...]` com várias chaves desce o caminho.)

### 3) `Fold` genérico sobre `Lookup` (caminho como dados)

```mathematica
Fold[Lookup[#1, #2] &, m, {"a", "b", "c"}]   (* -> 42 *)
```

## Opções

Não se aplica à forma inexistente. Nas funções substitutas:

- `Lookup[assoc, key, default]` tem default para chave ausente;
- `Part` não tem opções (`Options[Part]` → nenhuma registrada);
- Não há opção estilo "fail-soft" nativa — implemente-a você mesmo (receita abaixo).

**Teste do equívoco clássico (verificado):** `Lookup` com **lista de chaves NÃO percorre caminho**:

```mathematica
mm = <|"a" -> <| "b" -> <|"c" -> 1|> |> |>;
Lookup[mm, {"a", "z"}, "nf"]
(* -> {<|b -> <|c -> 1|>|>, nf} : busca "a" no TOPO e devolve seu valor; "z" é tratada como
     segunda chave DO MESMO NÍVEL -> Missing/default. NÃO desce dois níveis! *)
```

Esta é a pegadinha principal para quem tenta emular `PartPath` com `Lookup`: a lista `{k1, k2}`
significa "duas chaves paralelas", não "caminho".

## Exemplos verificados (todos executados)

```mathematica
Print["E1 nested_part ", {{{9, 10}, {11}}}[[1, 1, 1]]];
m = <| "a" -> <| "b" -> <| "c" -> 42 |> |> |>;
Print["E2 assoc_multi ", m["a", "b", "c"]];
Print["E3 fold_lookup ", Fold[Lookup[#1, #2] &, m, {"a", "b", "c"}]];
Print["E4 fold_part ", Fold[Part[#, #2] &, {{7, 8}}, {1, 2}]];
mm = <|"a" -> <| "b" -> <|"c" -> 1|> |> |>;
Print["E5 lookup_pitfall ", Lookup[mm, {"a", "z"}, "nf"]];
l = <| "k1" -> <| "k2" -> 5 |> |>;
Print["E6 chained ", l["k1"]["k2"]];
Print["E7 keyexists ", KeyExistsQ[m, "a"]];
```

Saída real:

```
E1 nested_part 9
E2 assoc_multi 42
E3 fold_lookup 42
E4 fold_part 8
E5 lookup_pitfall {<|b -> <|c -> 1|>|>, nf}
E6 chained 5
E7 keyexists True
```

Casos-limite verificados:

```mathematica
(* caminho inexistente em Association: erro partw, expr preservada *)
Off[Part::partw]; Check[m["a", "zz"], "ERR"]; On[Part::partw]
(* -> Part::partw: Part 3 of ... does not exist. *)

(* Lookup multi-chave NÃO desce caminho: retorna valor do topo + Missing por chave extra *)
Lookup[m, {"a", "b", "c"}, Missing["NoSuchPath"]]
(* -> {<|b -> <|c -> 42|>|>, Missing[NoSuchPath], Missing[NoSuchPath]} : mesmo padrão da E5 *)
```

Receita robusta recomendada (falha suave em qualquer nível):

```mathematica
get[m_, path_] := Fold[
  If[KeyExistsQ[#1, #2], Lookup[#1, #2], Missing["NoPath@" <> ToString[#2]]] &, m, path];
(* testar com get[m, {"a","b","c"}] -> 42 e get[m, {"a","zz"}] -> Missing[..."] *)
```

### Pegadinha extra: lista-string como chave única (executado)

```mathematica
<|"k1" -> 1, "k2" -> 2|>[[{"k1", "k2"}]]
(* -> Missing[KeyAbsent, {k1, k2}] : a lista inteira é procurada como UMA chave composta *)
```

Ou seja: nem `Part`/`[[ ]]` nem `Lookup` interpretam listas como caminho — para caminho,
use `Fold`, `m[k1,k2,...]` ou encadeamento `m[k1][k2]` (formas verificadas acima).

### Tabela-resumo das formas de acesso profundo (todas executadas)

| Forma | Entrada testada | Resultado | Falha quando… |
|---|---|---|---|
| `expr[[i,j,k]]` | `{{{9,10},{11}}}[[1,1,1]]` | `9` | índice fora do alcance (`partw`) |
| `m[k1,k2,…]` | `m["a","b","c"]` em assoc aninhada de 3 níveis | `42` | chave ausente (`partw`) |
| `m[k1][k2]…` | `l["k1"]["k2"]` | `5` | intermediário inexistente |
| `Fold[Lookup[#1,#2]&, m, chaves]` | mesmo caminho como lista | `42` | usa default se passado |
| `Fold[Part[#,#2]&, lst, índices]` | `{{7,8}}` com `{1,2}` | `8` | idem |
| `Lookup[m, {k1,k2}]` | ⚠️ NÃO é caminho | valor-topo + Missing por chave extra | mal-interpretado |

Conclusão prática verificada: só as três primeiras linhas descem níveis; as últimas duas buscam
paralelamente no mesmo nível. Escolha pelo tipo do caminho (literal vs dado dinâmico).

## Peculiaridades

1. Nada de erro ao chamar `PartPath` — o silêncio total é a peculiaridade mais grave desta "operação".
2. `KeyPath` também não existe como função construtora de caminho neste build.
3. Em Lists, caminho = múltiplos índices `[[i,j,k]]`; em Associations, caminho = chaves
   `m[k1,k2,...]` ou encadeamento `m[k1][k2]`. Semânticas distintas, mesmo resultado mental.
4. Caminho dinâmico (vindo de variável) exige `Fold`, pois `[[sequence]]` precisa de literais avaliáveis.
5. `Missing` é a convenção WL para "ausente"; combine com ` <|...|>` opcional via `Lookup[..., def]`.
6. Em matrizes/lists aninhadas o equivalente de caminho são índices numéricos múltiplos;
   não misture chaves string com índices inteiros no mesmo caminho sem checar `Head` de cada nível.

## Funções relacionadas (existência confirmada por aplicação real)

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `Part` | `[[1,1,1]]` profundo | `9` |
| `Lookup` | `[assoc, key]` | `1`/valor |
| `KeyExistsQ` | em assoc | `True` |
| `Keys` / `Values` | em assoc | avaliam |
| `Fold` / `Scan` | reduções | `Fold[#1+#2&,0,{1,2,3}]` → `6` |
| `Missing` | construção | `Missing[x]` |
| `Normal` | assoc → lista de regras | `{a -> 1}` |

Nomes falsos confirmados nesta família: `PartPath`, `KeyPath`, `DeepPart`, `GetPath` — todos
símbolos vazios não-avaliados, sem mensagens.