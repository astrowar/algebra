# MapThread — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_mapapply.wls`, `v_ex.wls`). Formato: expressão → saída literal.

---

## O que faz

`MapThread[f, {list1, list2, ...}]` aplica `f` **alinhando os elementos correspondentes** das várias listas ("zip"): o resultado tem a mesma forma transversal das entradas, e `f` recebe como argumentos o i-ésimo elemento de cada lista. É o operador de *threading* paralelo sobre uma dimensão.

Comparação com vizinhos (todos medidos):

| Chamada | Saída | Leitura |
|---|---|---|
| `MapThread[List, {{1,2,3},{4,5,6}}]` | `{{1, 4}, {2, 5}, {3, 6}}` | zip puro |
| `Outer[List, {1,2},{3,4}]` | produto cartesiano (forma `2x2`) | combinatório, não aligned |
| `Thread[f[a, {1,2}]]` | `{f[a, 1], f[a, 2]}` | distribui sobre UMA lista |
| `MapThread[Plus, {{{1,2},{3,4}}, {{10,20},{30,40}}}]` | `{{11, 22}, {33, 44}}` | soma elemento a elemento de matrizes |
| `MapThread[Rule, {{"a","b"},{1,2}}]` | `{a -> 1, b -> 2}` | geração de regras/pares chave-valor |

## Sintaxe e tipos

```
MapThread[f, {expr1, expr2, ...}]
MapThread[f, {expr1, expr2, ...}, n]   (* n = número de níveis a descer; INT na 3ª posição gera erro *)
```

Tipos verificados:

```mathematica
Options[MapThread]                          (* → {} : nenhuma opção registrada *)
MemberQ[Names["System`*"], "MapThread"]     (* → True *)
Head /@ MapThread[Rule, {{"a","b"},{1,2}}]  (* → {Rule, Rule} *)
MapThread[#1 + #2 &, {{1,2},{10,20}}]       (* → {11, 22} *)
```

O primeiro argumento deve ser uma função de aridade igual ao número de listas (ou `PureFunction` com `#1..#k`). Não há checagem amigável: chamadas com aridade errada produzem mensagens do núcleo quando a função é chamada de fato.

### Regra dimensional (crítica)

Todas as entradas precisam ter **profundidade ≥ 1 e dims compatíveis ao longo da primeira dimensão**. Erros medidos:

| Chamada | Mensagem |
|---|---|
| `MapThread[f, {a, b, c}]` (átomos/símbolos escalares) | `MapThread::mptd: Object a at position {2, 1} in MapThread[f, {a, b, c}] has only 0 of required 1 dimensions.` |
| `MapThread[f, {{1,2},{3}}]` (comprimentos diferentes) | `MapThread::mptc: Incompatible dimensions of objects at positions {2, 1} and {2, 2} ...; dimensions are 2 and 1.` |
| `MapThread[f, {{1},{2},{3}}, {1}]` (3º arg lista) | `MapThread::intnm: Non-negative machine-sized integer expected at position 3 ...` |

Todos os três casos devolvem a chamada inalterada (capturáveis com `Check[..., $Failed]`).

Correções verificadas:

```mathematica
MapThread[f, {{a}, {b}, {c}}]   (* → {f[a, b, c]} : envolva cada item em lista *)
```

E para descer níveis arbitrários use `Map[..., {levelspec}]` — o terceiro argumento de `MapThread` só aceita inteiro simples, e mesmo esse uso é raro (é o nível de "threading" aninhado).

## Opções (`Options[]` + inválidos)

```
Options[MapThread]   →  {}
```

Verificado: **não há opções**. Consequências práticas:

1. Não existe `Heads -> True`: cabeças nunca são threadadas.
2. Não existe controle de ordem/associação: o alinhamento é sempre pela primeira dimensão, esquerda→direita.
3. Não há "padding": listas de tamanhos diferentes não são truncadas nem preenchidas — falham com `::mptc`.
4. Formas inválidas medidas: arity 3 (`::intnm`), átomos sem envoltório (`::mptd`), dims incompatíveis (`::mptc`), e funções inexistentes dentro do corpo (mensagem genérica da função aplicada).

## Exemplos verificados (todos executados)

### 1. Zip básico

```mathematica
MapThread[List, {{1, 2, 3}, {4, 5, 6}}]
```
→ `{{1, 4}, {2, 5}, {3, 6}}`

### 2. Aritmética elementar com função pura

```mathematica
MapThread[#1 + #2 &, {{1, 2}, {10, 20}}]
```
→ `{11, 22}`

### 3. Potência elementar a elementar

```mathematica
MapThread[Power, {{2, 3}, {2, 3}}]
```
→ `{4, 27}`

### 4. Matrizes (threading multidimensional interno)

```mathematica
MapThread[Plus, {{{1, 2}, {3, 4}}, {{10, 20}, {30, 40}}}]
```
→ `{{11, 22}, {33, 44}}`

### 5. Geração de pares chave → valor

```mathematica
MapThread[Rule, {{"a", "b"}, {1, 2}}]
```
→ `{a -> 1, b -> 2}`

Uso típico: alimentar `Dispatch` ou `ReplaceAll`:

```mathematica
{x + y} /. MapThread[Rule, {{x, y}, {1, 2}}]
```
→ `{3}` — as duas variáveis são trocadas de uma só vez (equivale a `/. {x -> 1, y -> 2}`).

Atenção ao tipo das chaves: com strings o resultado não substitui símbolos:

```mathematica
{x + y} /. MapThread[Rule, {{"x", "y"}, {1, 2}}]
```
→ `{x + y}` (inalterado, pois as regras têm chaves `"x"`, `"y"`).

Para associações existe atalho verificado: `AssociationThread[{"a","b"}, {1,2}] → <|a -> 1, b -> 2|>`.

### 6. Símbolos precisam de invólucro

```mathematica
Check[MapThread[f, {a, b, c}], $Failed]
```
→ falha (`MapThread::mptd`); a forma correta:

```mathematica
MapThread[f, {{a}, {b}, {c}}]
```
→ `{f[a, b, c]}`

### 7. Terceiro argumento só aceita inteiro

```mathematica
Check[MapThread[f, {{1}, {2}, {3}}, {1}], $Failed]
```
→ falha com `MapThread::intnm`. Para trabalhar em níveis específicos, o caminho é `Map`/`MapAt` com levelspec, por exemplo:

```mathematica
Map[Apply[List], {a + b, c*d}, {1}]
```
→ `{{a, b}, {c, d}}` (alternativa real ao que se pretendia com threading profundo).

### 8. Comparação dimensional com `Outer` e `Thread`

```mathematica
{Outer[f, {1, 2}, {3, 4}, 1], Thread[f[{1, 2}, {3, 4}]]}
```
→ `Outer` devolve matriz `{{f[1,3], f[1,4]}, {f[2,3], f[2,4]}}`; `Thread` sobre duas listas iguais em tamanho produz o par alinhado (mesmo efeito de `MapThread[f, {l1, l2}]`).

### 9. Quando `MapThread` é o errado: acumuladores

Se a operação depende da ordem acumulada (somas parciais, produtos cumulativos), o correto é `FoldList`/`Fold`, não `MapThread`:

```mathematica
FoldList[Plus, 0, {1, 2, 3}]
```
→ `{0, 1, 3, 6}` (versão acumulada) enquanto `MapThread[Plus, {{1,2,3},{1,2,3}}]` somaria pares isolados.

## Peculiaridades

1. **Átomos matam o chamado.** Qualquer entrada escalar (símbolo, número, string) provoca `::mptd`, pois `MapThread` exige no mínimo 1 dimensão por objeto. Envolva: `{{a}, {b}}`.
2. **Comprimentos devem coincidir exatamente.** Diferenças geram `::mptc` — não há truncamento silencioso (diferente de algumas linguagens). Padronize com `Take`/`PadLeft` antes.
3. **Só a primeira dimensão é threadada.** Em objetos de profundidade maior, a subestrutura é passada inteira a `f` (ver Exemplo 4). Para threading em nível mais profundo combine com `Map[..., {n}]`.
4. **Aridade fixa:** `f` deve aceitar exatamente k argumentos. Passar `f` de aridade menor gera erro de aplicação adiado (mensagem da própria `f`), não um aviso de `MapThread`.
5. **Sem opções** (`Options → {}`): nada de `Heads`, `Level`, padding ou ordenação customizada.
6. **Ordem dos resultados segue a primeira lista**, então zips com listas de referência diferentes podem surpreender: `MapThread[f, {{1,2,3},{10,20}}]` falha (`::mptc`), não devolve dois itens.
7. Ambiente/script: ao imprimir resultados de `MapThread`, prefira uma expressão por linha; a impressão de vários argumentos numa única chamada `Print` neste build pode concatenar valores e gerar ruído (`ToString::fmtval`).

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Relação com `MapThread` |
|---|---|---|
| `Map`, `MapAt`, `MapIndexed` | sim | iteração com levelspec/posições/índices |
| `Thread` | sim | distribuição sobre listas individuais |
| `Outer` | sim | produto cartesiano (forma completa) |
| `Transpose` | sim | troca de eixos; pré-processa matrizes para zip |
| `Apply` (`@@`) | sim | substituição de cabeça (doc próprio) |
| `Fold`, `FoldList` | sim | reduções acumuladas (o que `MapThread` não faz) |
| `AssociationThread` | sim | equivalente direto para pares chave→valor (`True`) |
| `Zip`/`MapParallel`/`ZipList` | **não** | nomes inexistentes; usar `MapThread`/`AssociationThread` |
| `IsHeld`, `ApplyToArgs`, `RebuildNode`, `FoldLeft` | **não** | ver docs próprios |

### Nota metodológica

`ValueQ[MapThread]` → `False` neste kernel (só own-values são detectados). Existência confirmada por `MemberQ[Names["System`*"], "MapThread"] → True`; o teste por `ValueQ` é inútil para built-ins e para definições via `DownValues`.

## Resumo operacional

- `MapThread[f, {l1, l2, ...}]` = zip alinhado pela 1ª dimensão; todas as entradas precisam de dims compatíveis.
- Envie sempre listas (mesmo de um elemento) para evitar `::mptd`.
- Precisa de acumulação? `Fold`/`FoldList`. Precisa de níveis? `Map[..., {n}]`. Pares chave-valor? `AssociationThread`/`Rule @@@`.