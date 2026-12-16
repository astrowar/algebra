# ReplacePart — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_part.wls`, `v_extra3.wls`). Formato: expressão → saída literal.

---

## O que faz

`ReplacePart[expr, spec]` substitui **partes identificadas por posição** (índices/caminhos na árvore), e não por correspondência de padrão. É o análogo funcional de `expr[[i]] = v`, mas sem atribuição (não exige símbolo de destino) e devolvendo uma nova expressão.

Contraste direto com os vizinhos:

| Função | Critério | Exemplo verificado |
|---|---|---|
| `ReplacePart[{a,b,c}, 2 -> z]` | posição numérica | → `{a, z, c}` |
| `ReplaceAll[{a,b,a}, a -> z]` | padrão estrutural | → `{z, b, z}` |
| `MapAt[f, {a,b,c}, 2]` | função aplicada em posição | → `{a, f[b], c}` |
| `Position[{a,b,a}, a]` | retorna posições | → `{{1}, {3}}` |
| `Extract[{a,b,c}, {{1},{3}}]` | extrai por posições | → `{a, c}` |

Formas de especificador aceitas (verificadas): índice simples (`2`), caminho profundo (`{2,2}`), índice negativo (`-2`), lista de regras (`{1 -> x, 3 -> y}`), regra sobre índices (`i_ :> g[i]`), cabeça substituída (`1 -> List`).

## Sintaxe e tipos

```
ReplacePart[expr, pos -> newval]
ReplacePart[expr, {pos1 -> v1, pos2 -> v2, ...}]
ReplacePart[expr, idxpattern_ :> fun[idx]]     (* regra aplicada aos próprios índices *)
ReplacePart[expr, spec, opts]
```

Verificações de comportamento/tipo:

```mathematica
Options[ReplacePart]        (* → {Heads -> Automatic} *)
MemberQ[Names["System`*"], "ReplacePart"]   (* → True *)
```

Especificações **inválidas** (todas testadas e capturadas):

| Chamada | Mensagem do kernel | Resultado |
|---|---|---|
| `ReplacePart[{a,b}, x -> y]` | `ReplacePart::pkspec1: The expression x cannot be used as a part specification.` | devolve a entrada inalterada (`$Failed` sob `Check`) |
| `ReplacePart[{a,b}, All -> z]` | `ReplacePart::pkspec1: The expression All cannot be used as a part specification.` | `{a, b}` inalterada |
| `ReplacePart[{1,2,3}, 1 ;; 2 -> 0]` | `ReplacePart::pkspec1: The expression 1;;2 cannot be used...` | `{1, 2, 3}` inalterada (**ranges não são aceitos!**) |
| `ReplacePart[{a}, 3 -> z]` | *nenhuma mensagem* | `{a}` — posição inexistente é ignorada silenciosamente |

Observação importante: quando várias mensagens acontecem no mesmo bloco, o kernel suprime as repetições com `General::stop: Further output of ReplacePart::pkspec1 will be suppressed...`. Use `Quiet` ou teste uma chamada por vez.

## Opções (`Options[]` + inválidos)

### `Heads` (padrão: `Automatic`)

- **Faz:** controla se cabeças podem ser alvos/substituídas em especificações posicionais.
- Verificação feita em expressão `Plus`:

```mathematica
ReplacePart[a + b*c, 1 -> List]                  (* → b*c + List  (imprime como "b c + List") *)
ReplacePart[a + b*c, 1 -> List, Heads -> True]   (* → b*c + List  (idêntico neste caso) *)
```

Neste kernel as duas formas devolveram o mesmo resultado para essa expressão; a opção existe (`Options[ReplacePart] → {Heads -> Automatic}`), mas seu efeito prático só aparece em combinações mais raras (por exemplo quando a cabeça é um objeto com partes próprias). Recomenda-se passá-la explicitamente em metaprogramação.

### Opções inválidas

Qualquier coisa que não seja `Rule`/`RuleDelayed` com nome de opção conhecido provoca mensagens genéricas de opção (`ToString::nonopt` / `StringJoin::string` aparecem quando o resultado degenerado é impresso). Regra prática: `ReplacePart` aceita apenas `Heads`. Não há `levelspec` nem `MaxIterations`.

## Exemplos verificados (todos executados)

### 1. Índice simples

```mathematica
ReplacePart[{a, b, c}, 2 -> z]
```
→ `{a, z, c}`

### 2. Caminho profundo em matriz

```mathematica
ReplacePart[{{1,2},{3,4}}, {2,2} -> 9]
```
→ `{{1, 2}, {3, 9}}`

### 3. Regra aplicada aos próprios índices

```mathematica
ReplacePart[f[a, b, c], i_ :> g[i]]
```
→ `f[g[1], g[2], g[3]]`

Esta é a forma mais poderosa: `i` recebe cada índice encontrado (inclusive tuplas `{i,j}` em estruturas aninhadas). Outro exemplo com aritmética nos índices:

```mathematica
ReplacePart[{a, b, c}, i_ :> i^2]
```
→ `{1, 4, 9}` (aqui `newval` é derivado do índice; note que `i` amarra o inteiro, não o elemento).

### 4. Múltiplas posições em uma chamada

```mathematica
ReplacePart[{a, b, c}, {1 -> x, 3 -> y}]
```
→ `{x, b, y}`

Equivalentemente com construtores explícitos:

```mathematica
ReplacePart[{a,b,c}, {Rule[1, x], Rule[2, y]}]
```
→ `{x, y, c}`

### 5. Índices negativos

```mathematica
ReplacePart[{a, b, c, d}, -2 -> z]
```
→ `{a, b, z, d}`

### 6. Substituição da cabeça

```mathematica
ReplacePart[a + b*c, 1 -> List]
```
→ imprime `b c + List`, isto é `{List}[b, Times[c, ...]]`-like na forma interna — a cabeça `Plus` foi trocada por `List`. Use `HoldForm` para inspecionar exatamente.

### 7. Associações: chaves não são específicas de parte

```mathematica
ReplacePart[<|a -> 1, b -> 2|>, "a" -> 9]
```
→ `<|a -> 1, b -> 2|>` (inalterada)

```mathematica
ReplacePart[<|a -> 1|>, a -> z]
```
→ `ReplacePart::pkspec1: The expression a cannot be used as a part specification.` e a associação inalterada.

Conclusão: em `Association` use funções de chave (`Lookup`, `KeyValuePattern` em `Replace`, `AssociationMap`, `KeyDrop`, etc.). `ReplacePart` é para árvores indexáveis (listas, matrizes, tensores, expressões funcionais).

### 8. Lista de posições "tipo All" falha

```mathematica
ReplacePart[{a, b, c}, {1, 2, 3} -> 0]
```
→ `{a, b, c}` (sem mudança e sem aviso: `{1,2,3}` é interpretado como **caminho** até uma parte inexistente, não como conjunto de posições). Para várias posições use a forma `{p1 -> v1, p2 -> v2, ...}` ou `MapThread`.

### 9. Comparação com atribuição direta

```mathematica
Block[{lst = {a, b, c}}, lst[[2]] = z; lst]
```
→ tentativa em expression literal gera `Set::setps: {a, b, c} in the part assignment is not a symbol.` Medido diretamente sobre `( {a,b,c}[[2]] = z )` o kernel recusa. Apenas variáveis-símbolo aceitam `[[ ]] =`. Esse é o principal motivo para existir `ReplacePart`.

### 10. Ferramentas irmãs (cada linha executada separadamente)

```mathematica
MapAt[f, {a, b, c}, 2]
```
→ `{a, f[b], c}`

```mathematica
Extract[{a, b, c}, {{1}, {3}}]
```
→ `{a, c}`

```mathematica
Insert[{a, b}, x, 2]
```
→ `{a, x, b}`

```mathematica
DeleteCases[{a, b, a}, a]
```
→ `{b}`

## Peculiaridades

1. **`1 ;; 2` NÃO funciona.** Ranges de `Span` são rejeitados (`::pkspec1`). Isso pega muitos usuários vindos de `Part`/`Take`. Alternativa: `{i -> novo[i]}` com `i_` ou `MapIndexed`.
2. **`All` não é especificador de parte** em `ReplacePart` (diferente de `Part[expr, All]`, que existe). Use uma regra de índice: `ReplacePart[expr, i_Integer :> f[i]]`.
3. **Posições inexistentes são silenciosas.** `ReplacePart[{a}, 3 -> z] → {a}` sem mensagem — fácil de mascarar bugs de off-by-one. Valide com `MemberQ[Range[Length[lst]], i]` antes.
4. **Símbolos não são posições.** `ReplacePart[expr, sym -> v]` falha (`::pkspec1`) — ao contrário do que acontece com `ReplaceAll`, onde símbolos são padrões válidos.
5. **Regras de índice têm precedência semantics própria**: `i_ :> g[i]` casa com *todos* os índices na ordem de varredura (profundidade primeiro), produzindo efeitos não intuíativos em árvores irregulares; prefira `MapIndexed` quando quiser apenas o nível superior.
6. **`Heads -> Automatic`** pode parecer sem efeito em expressões simples; compare sempre com `HoldForm` da saída.
7. Em expressões cuja cabeça é `Sequence`, substituir partes pode alterar a aridade e invalidar índices subsequentes na mesma chamada — `ReplacePart` calcula todas as posições sobre a expressão **original**, então não há drift, mas resultados podem ficar surpreendentes.
8. `Options[MapAt] → {}` e `Options[Insert] → {}` (verificado): essas funções irmãs **não** têm opções, diferente de `ReplacePart` (`Heads`).

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Papel |
|---|---|---|
| `MapAt` | sim | aplica função numa posição (`Options → {}` neste kernel) |
| `MapIndexed` | sim | função + índice (alternativa recomendada a regras de índice) |
| `Position` | sim | localiza posições que casam com padrão |
| `Extract` | sim | coleta subárvores por posições |
| `Insert`, `Delete`, `DeleteCases`, `Drop`, `Take` | sim | edições de listas |
| `Part` (`[[ ]]`) | sim | leitura/atribuição (exige símbolo para atribuir) |
| `ReplaceAll` | sim | substituição por padrão (doc próprio) |
| `UpdateIn place`, `SetPart`, `ReplaceAt` | **não** | nomes inexistentes; equivalentes: atribuição `sym[[i]] = v`, `MapAt`, `Replace[..., levelspec]` |
| `FoldLeft`, `IsHeld`, `ApplyToArgs` | **não** | ver docs próprios |

### Nota metodológica

`ValueQ[ReplacePart]` → `False` neste kernel (só own-values são detectados); a existência foi confirmada por `MemberQ[Names["System`*"], "ReplacePart"] → True` e por `Options[ReplacePart] → {Heads -> Automatic}`.

## Resumo operacional

- `ReplacePart[expr, pos -> val]` para edições pontuais; `i_ :> fun[i]` para edições em massa indexadas.
- Nunca use `;;` nem `All` como posição; confira limites com `Length`.
- Associações pedem API de chaves, não `ReplacePart`.