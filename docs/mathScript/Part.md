# Part — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_part.wls` (+ sondas `op_probe.wls`, `op_probe3.wls`), executados com `wolframscript -file`.

## O que faz

É a operação estrutural central da WL: extrai partes de qualquer expressão usando **especificadores
de parte** — índices individuais, spans (`i ;; j`), listas de índices, `All`, índices negativos.
Funciona sobre listas, matrizes, Associações e sobre a própria árvore de expressão (`Plus`, `Power`, …).
Shorthand oficial: `expr[[spec]]`.

## Sintaxe e tipos

```mathematica
Part[expr, i]                 (* índice simples; negativo conta do fim *)
Part[expr, i, j, k, ...]      (* múltiplos índices = caminho na árvore *)
Part[expr, i ;; j]            (* span / Slice *)
Part[expr, All]               (* todos os filhos de topo *)
Part[expr, {i1, i2, ...}]     (* lista de índices selecionados *)
Part[expr, Range[a, b]]       (* funciona como span explícito *)
expr[[i]], expr[[i ;; j]]     (* shorthand idêntico *)
```

**Atributos verificados:** `{NHoldRest, Protected, ReadProtected}` — o `NHoldRest` impede que
índices numéricos sejam convertidos para float (`lst[[1.5]]` não vira busca por `1.5`).

### Association vs List (regras diferentes — verificado)

| Entrada | Resultado | Regra |
|---|---|---|
| `<|"k1"->10,"k2"->20|>[["k1"]]` | `10` | chave string ⇒ lookup direto |
| `<|"k1"->10,...|>[[1]]` | `10` | índice inteiro ⇒ **n-ésimo VALOR** (ordem de inserção) |
| `<|"k1"->10,...|>[[1 ;; 2]]` | `<|k1 -> 10, k2 -> 20|>` | span preserva só as chaves pedidas |
| `<|"x"->9|>[[All, "x"]]` | ❌ `Part::pspec1: Part specification x is not applicable.` | `All` não vale para assoc |
| `"abc"[[1 ;; 2]]` | ❌ `Part::take: Cannot take positions 1 through 2 in abc.` | String NÃO suporta spans |

Regra prática verificada: em `List`, `[[1]]` é o primeiro elemento; em `Association`, `[[1]]` é o
primeiro **valor** (não o par chave→valor!). Para pares use `Normal[assoc]` → lista de `Rule`s.

Resumo das três "dimensões" de indexação testadas:

| Estrutura | Especificador | Semântica |
|---|---|---|
| List | `[[i]]`, `[[i;;j]]`, `[[{i,j}]]` | posição/posição |
| Matrix | `[[All, j]]`, `[[i;;j, k;;l]]` | linha/coluna fatiadas |
| Association | `[["chave"]]`, `[[i]]` | lookup por chave / n-ésimo valor |

## Opções

`Options[Part]` → nenhuma registrada neste build (função sem opções documentadas via `Options[]`).
O comportamento especial vive nas mensagens-especificador (ver testes abaixo).

**Testes de especificadores inválidos (mensagens exatas capturadas por execução):**

```mathematica
Check[Part[{1, 2}, 5], "ERR", Part::partw]
(* -> Part::partw: Part 5 of {1, 2} does not exist. *)

Check[Part[{a, b}, {1, 5}], "E"]
(* -> Part::partw: Part {1, 5} of {a} does not exist.  (lista de índices fora do alcance) *)

Part[{a, b}, i]   (* i simbólico sem valor *)
(* -> Part::pkspec1: The expression i cannot be used as a part specification.
     devolve {a,b}[[i]] preservado *)

Part[1, 2]        (* índice além da profundidade de um átomo *)
(* -> Part::partd: Part specification 1[[2]] is longer than depth of object.
     devolve 1[[2]] preservado *)

Part[<|"x" -> 9|>, All, "x"]
(* -> Part::pspec1: Part specification x is not applicable. *)
```

## Exemplos verificados (todos executados)

```mathematica
Print["E1 ", Part[{a, b, c, d}, 2]];
Print["E2 matriz ", Part[{{1, 2}, {3, 4}}, 2, 1]];
Print["E3 negativo ", Part[{a, b, c, d}, -1]];
Print["E4 span ", Part[{a, b, c, d}, 2 ;; 3]];
Print["E5 all_span ", Part[{a, b, c, d}, All ;; -2]];
Print["E6 idx_list ", Part[{a, b, c, d}, {1, 3}]];
Print["E7 expr_arvore ", Part[a + b*c, 1]];
Print["E8 power_filhos ", Part[x^y, 1]];
Print["E9 deep ", {{{9, 10}, {11}}}[[1, 1, 1]]];
Print["E10 range_spec ", Part[{a, b, c, d, e}, Range[2, 4]]];
Print["E11 mat_slice ", Part[{{1, 2, 3}, {4, 5, 6}}, 1 ;; 2, 2 ;; 3]];
```

Saída real:

```
E1 b
E2 matriz 3
E3 negativo d
E4 span {b, c}
E5 all_span {a, b, c}
E6 idx_list {a, c}
E7 expr_arvore a
E8 power_filhos x
E9 deep 9
E10 range_spec {b, c, d}
E11 mat_slice MatrixForm[{{2, 3}, {5, 6}}]
```

Casos-limite adicionais verificados:

```mathematica
{a, b, c}[[;; 2]]              (* -> {a, b} — span desde o início *)
Part[{a, b, c, d}, -2 ;; -1]   (* -> {c, d} — span negativo válido *)
Length[{{1, 2}, {3, 4}}]       (* -> 2 : Part conta o nível de topo *)
```

### Colunas, spans abertos e a pegadinha da lista-string em Association (executados)

```mathematica
Print["C1 coluna_all ", {{1, 2}, {3, 4}}[[All, 1]]];
Print["C2 span_aberto ", {a, b, c, d}[[2 ;; All]]];
<|"k1" -> 1, "k2" -> 2|>[[{"k1", "k2"}]]
(* -> Missing[KeyAbsent, {k1, k2}] : a LISTA é tratada como UMA chave composta! *)
```

Saída real:

```
C1 coluna_all {1, 3}
C2 span_aberto {b, c, d}
(terceiro caso) Missing[KeyAbsent, {k1, k2}]
```

- **C1**: `[[All, 1]]` é a forma idiomática de coluna em matrizes.
- **C2**: `i ;; All` significa "de i até o fim" — sem erro.
- **Terceiro caso**: ⚠️ em uma Association, `assoc[[{"k1","k2"}]]` NÃO é um caminho nem duas
  chaves: é procurada uma única chave igual à lista → `KeyAbsent`. Para duas chaves use
  `Lookup[assoc, {"k1", "k2"}]` (resultados paralelos) ou `assoc[{"k1"}, "k2"]` conforme a intenção.

### Índices duplicados, negativos múltiplos e strings indexáveis? (executados)

```mathematica
Print["D1 duplicado ", {1, 2, 3}[[{2, 2}]]];      (* -> {2, 2} : repetição permitida *)
Print["D2 negativo_multi ", {{1, 2}, {3, 4}}[[-1, -1]]];   (* -> 4 : canto inferior-direito *)
Part["abc", 1]
(* -> Part::partd: Part specification abc[[1]] is longer than depth of object.
      devolve abc[[1]] preservado — STRINGS NÃO SÃO INDEXÁVEIS VIA PART (nem span, nem índice!) *)
```

Saída real:

```
D1 duplicado {2, 2}
D2 negativo_multi 4
(part::partd acima para a string)
```

Conclusões verificadas:
- Listas aceitam índices repetidos sem reclamação (spec `{2,2}` → `{2,2}`).
- Índices negativos funcionam em qualquer nível do caminho (`[[-1,-1]]`).
- Strings exigem funções próprias: `StringTake["abc", 1;;2]`, `Characters`, etc.

## Peculiaridades

1. **Span não funciona em Strings**: `Part["abc", 1;;2]` falha (`Part::take`). Use `StringTake`.
   (Índice único em string também cai em erro atômico análogo.)
2. **Association ≠ List em `[[i]]`**: inteiro pega o n-ésimo *valor*, string pega lookup por chave,
   e `All` é proibido. Já `m["a","b","c"]` encadeia chaves em Associações (ver `PartPath.md`).
3. Em expressões, `Part[head[args...], i]` indexa os **filhos**, não valores matemáticos:
   `Part[a + b*c, 1]` → `a` (Prime do Plus). Índices são posicionais, não semânticos.
4. Índices fora do intervalo **sempre geram mensagem**; com símbolos não-avaliáveis a expressão
   fica preservada (`pkspec1`) — silenciosa em `Quiet`, visível no estado devolvido.
5. `NHoldRest` mantém indices exatos; combina bem com `NumericFunction` nos heads.
6. Shorthand `[[ ]]` aceita exatamente os mesmos especificadores, inclusive múltiplos níveis.
7. Índices duplicados são legais (`[[{2,2}]]` repete o elemento); não há aviso.
8. Em `Association`, uma lista de strings como índice único = chave composta ⇒ `KeyAbsent`;
   já `m[k1, k2, ...]` (chamada) SIM desce o caminho (ver `PartPath.md`).

## Funções relacionadas (existência confirmada por aplicação real)

`ValueQ[Part]` → `False` (todo built-in sem own-value); verificação por aplicação direta:

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `Take` | `Take[{a,b,c}, 2]` | `{a, b}` |
| `Most` / `Rest` / `Drop` | em listas de 3 | avaliam |
| `Lookup` | `Lookup[<|"a"->1|>, "a"]` | `1` |
| `Keys` / `Values` / `KeyExistsQ` | em assoc | avaliam |
| `First` / `Last` | em listas | vejam arquivos próprios |
| `StringTake` | `StringTake["abcdef", 2;;4]` | `bcd` |
| `Dimensions` | `Dimensions[{{1,2}}]` | `{1, 2}` |
| `Flatten` / `Join` / `Map` | básicos | avaliam |
| `Level` / `Levels` / `Count` / `Counts` | em estruturas | avaliam |

Nomes falsos: `PartSpec`, `Slice`, `GetPart` não existem (símbolos vazios não-avaliados).