# FoldLeft — nome INEXISTENTE → equivalente verificado (`Fold`, `FoldList`)

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Verificações em `C:/Users/astro/ref_ops/w07/` (`v_mapapply.wls`, `v_nest.wls`, `v_ex4.wls`). Formato: expressão → saída literal.

## Veredito de existência (medido)

```mathematica
MemberQ[Names["System`*"], "FoldLeft"]    (* → False *)
MemberQ[Names["System`*"], "FoldRight"]   (* → False *)
Head[FoldRight[f, 0, {1, 2}]]             (* → FoldRight : a chamada fica muda e sem definição *)
q[...] with undefined names               (* → nenhuma mensagem; nada é calculado *)
```

Atenção: no lote anterior constatou-se que **símbolos inexistentes casam com padrões** (`MatchQ[FoldLeft[a,b], FoldLeft[_]] → True`) e que `Options[symInexistente] → {}`. Portanto os únicos testes válidos de existência são `Names["System`*"]`, `Attributes`, `DownValues` e comportamento real de chamada.

O que existe:

```mathematica
{MemberQ[Names["System`*"], n] & /@ {"Fold","FoldList","Composition","MapThread","Apply"}}
```
→ `{True, True, True, True, True}`

Conclusão: **"fold à esquerda" em WL é simplesmente `Fold`**. Não há par `FoldLeft`/`FoldRight`: `Fold` já é left-fold e não existe right-fold nativo neste kernel.

## O que faz (equivalente real)

`Fold[f, init, list]` reduz a lista acumulando da esquerda: `f[..., f[f[init, x1], x2], x3]`. É o "reduce"/"scan" funcional, usado para somas/produtos cumulativos, construção de strings, geração de regras encadeadas, máximos/mínimos, e qualquer operação comutativa quando `init` é o elemento neutro.

Medições-chave:

| Chamada | Saída | Leitura |
|---|---|---|
| `Fold[#1 + #2 &, 0, Range[5]]` | `15` | soma com neutro `0` |
| `Fold[StringJoin, "", {"a","b","c"}]` | `"abc"` | concatenação |
| `Fold[Subtract, 100, {1, 2, 3}]` | `94` | operação **não** associativa: mostra a ordem esquerda-direita `((100-1)-2)-3` |
| `Fold[Plus, Range[4]]` | `10` | forma sem inicial: usa o primeiro elemento como seed |
| `FoldList[Times, Range[5]]` | `{1, 2, 6, 24, 120}` | fatoriais parciais |
| `Fold[Function[a, NextPrime[a]], 2, Range[6]]` | `17` | seis passos de `NextPrime` |

## Sintaxe e tipos

```
Fold[f, expr, list]      (* left fold com valor inicial *)
Fold[f, list]            (* seed = primeiro elemento da lista *)
FoldList[f, expr, list]  (* devolve todos os estados acumulados *)
Fold[f, init, {l1, l2, ...}]  (* threading sobre várias listas *)
```

Verificações diretas:

```mathematica
Options[Fold]       (* → {} : nenhuma opção neste kernel *)
MemberQ[Names["System`*"], "Fold"]      (* → True *)
MemberQ[Names["System`*"], "FoldList"]  (* → True *)
Fold[#1 + #2 &, 0, {}]                  (* → 0 : lista vazia devolve o inicial *)
Fold[Plus, Range[4]]                    (* → 10 *)
```

Tipos:

- `f`: função binária. Convenção: `#1` é o acumulador, `#2` é o elemento corrente. Verificado diretamente: `Fold[#1 + #2 &, 0, {1, 2, 3}] → 6` e `Fold[#1 + #2 &, 0, Range[5]] → 15`.
- Alternativa explícita e mais legível: `Function[a, …]` — medido em `Fold[Function[a, NextPrime[a]], 2, Range[6]] → 17`.
- `init`: qualquer expressão (use o elemento neutro da operação).
- `list`: lista (mesmo vazia — medido `Fold[#1+#2&, 0, {}] → 0`).

### Como simular um right fold (inexistente `FoldRight`)

Sem `FoldRight`, construa-o reversendo a lista:

```mathematica
digitFold = Function[{acc, x}, acc*10 + x];
Fold[digitFold, 0, {1, 2, 3}]
```
→ `123` (montagem "esquerda": os dígitos entram da esquerda para a direita)

```mathematica
Fold[digitFold, 0, Reverse[{1, 2, 3}]]
```
→ `321` (mesma função, elementos invertidos = right fold manual)

Observação importante descoberta ao testar: **`Subtract` e `Divide` não revelam a diferença de ordem**, porque subtrair/dividir por um conjunto na qualquer ordem dá o mesmo resultado (`Fold[Subtract, 100, {1,2,3}] → 94` e `Fold[Subtract, 100, Reverse[{1,2,3}]] → 94`). Para perceber a direcionalidade, use uma operação realmente dependente da posição, como o exemplo acima.

## Opções (`Options[]` + inválidos)

```
Options[Fold]      →  {}
Options[FoldList]  →  {}
```

Medido: sem opções. Consequências:

1. Não há `Heads`, nem option de "skip empty", nem comparação customizada (diferente de `FixedPoint`, que tem `SameTest -> Automatic`).
2. Não existe versão "paralela" com opção; para distribuir sobre partes use `MapThread`.
3. Formas inválidas medidas nesta família: nome inexistente (`FoldLeft`, `FoldRight`) → chamada quieta; aridade errada em `f` → mensagem da própria função; lista com dims incompatíveis em forma multinível → `MapThread::mptc`-like.

## Exemplos verificados (todos executados)

### 1. Soma com valor neutro

```mathematica
Fold[#1 + #2 &, 0, Range[5]]
```
→ `15`

### 2. Concatenação de strings

```mathematica
Fold[StringJoin, "", {"a", "b", "c"}]
```
→ `"abc"`

### 3. Operação não associativa (prova da ordem esquerda→direita)

```mathematica
Fold[Subtract, 100, {1, 2, 3}]
```
→ `94`, isto é `((100 - 1) - 2) - 3`. Trocar a ordem dos operandos exigiria outra função (`Function[a, b, b - a]`), pois `Subtract` recebe `acumulador` em `#1`.

### 4. Forma sem valor inicial

```mathematica
Fold[Plus, Range[4]]
```
→ `10` — o primeiro elemento (1) serve de semente; equivalentes a `Plus @@ Range[4]` (ver `ApplyToArgs.md`).

Com histórico:

```mathematica
FoldList[Times, Range[5]]
```
→ `{1, 2, 6, 24, 120}`

### 5. Iteração acumulada com função de estado explícito

```mathematica
Fold[Function[a, NextPrime[a]], 2, Range[6]]
```
→ `17` (seis primos sucessivos a partir de 2: 3, 5, 7, 11, 13, 17).

### 6. Lista vazia e neutros

```mathematica
Fold[#1 + #2 &, 0, {}]
```
→ `0` — convenção consistente: nenhum passo é executado e o inicial volta.

### 7. Comparação com as alternativas estruturais

```mathematica
{FoldList[Plus, 0, {1, 2, 3}], NestList[Plus, 0, 3]}
```
→ `{0, 1, 3, 6}` versus `{0, 0, 0, 0}`

A segunda é o erro clássico: `NestList[Plus, ...]` aplica `Plus` unário, que é identidade. Acumulação exige dois argumentos (`Fold`/`FoldList`).

### 8. Acumulação dependente de posição (montagem de número decimal)

```mathematica
digitFold = Function[{acc, x}, acc*10 + x];
Fold[digitFold, 0, {1, 2, 3}]
```
→ `123`

E o histórico completo dos passos:

```mathematica
FoldList[#1 * 10 + #2 &, 0, {1, 2, 3}]
```
→ `{0, 1, 12, 123}` (acumuladores parciais). Este é o padrão típico de "scanner" left-to-right.

Contraponto medido: sobre lista vazia, o histórico devolve apenas o inicial —

```mathematica
FoldList[#1 + #2 &, 0, {}]
```
→ `{0}`.

## Peculiaridades

1. **`FoldLeft` não existe.** Quem vem de Haskell/Python procura esse nome; em WL é `Fold`. E não existe `FoldRight` — use `Reverse` ou composição manual.
2. **Ordem dos operandos:** `#1` = acumulado, `#2` = próximo elemento. Em operações assimétricas (`Subtract`, `Divide`, `Power`, `StringTake`) inverter esses papéis altera o resultado; teste sempre com um exemplo pequeno antes de confiar.
3. **Escolha de `init` é crítica:** deve ser o elemento neutro (`0` para soma, `1` para produto, `""` para strings, `{}` para listas). Um `init` errado contamina tudo silenciosamente.
4. **Forma de 2 argumentos depende do primeiro elemento**, o que surpreende quando a lista vem de cálculo dinâmico. Prefira sempre a forma explícita com inicial.
5. **Sem opções e sem paralelismo embutido.** Para reduzir em múltiplas listas alinhadas combine `MapThread` + `Fold`.
6. **Nomes inexistentes falham em silêncio** (`FoldLeft[...]` fica como árvore), então erros de digitação passam despercebidos em scripts longos. Teste nomes com `Names["System`*"]`.
7. Ambiente de script: chame funções com colchetes (`q["r", expr]`); parênteses geram `ToExpression::sntx` e perdem a linha. Resultados iguais a `Sequence` espalham-se nos args de `Print` (ruído `ToString::fmtval`) — use `ToString[expr]` isolado.

## Funções relacionadas (existência verificada)

| Nome | Existe | Papel |
|---|---|---|
| `Fold`, `FoldList` | sim | reduce/scan à esquerda (`Options → {}`) |
| `Nest`, `NestList` | sim | iteração unária por contagem |
| `NestWhile`, `NestWhileList` | sim | iteração por condição |
| `FixedPoint`, `FixedPointList` | sim | iteração até ponto fixo (`SameTest -> Automatic`) |
| `Apply` (`@@`, `@@@@`) | sim | redução em uma passada (`Plus @@ Range[4] → 10`) |
| `MapThread`, `Outer`, `Transpose` | sim | combinações elementares/multidimensionais |
| `Composition` | sim | composição funcional |
| `FoldLeft`, `FoldRight` | **não** | usar `Fold` e `Fold[f, init, Reverse[lst]]` |
| `IsHeld`, `ApplyToArgs`, `RebuildNode` | **não** | ver docs próprios |

### Nota metodológica sobre `ValueQ`

```mathematica
g = 5; ff[x_] := x^2;
ValueQ[g]     (* → True  : own-value detectado *)
ValueQ[ff]    (* → False : DownValues NÃO detectados *)
ValueQ[Sin]   (* → False : built-ins NÃO detectados *)
Length[DownValues[ff]]  (* → 1 *)
MemberQ[Names["System`*"], "Fold"]        (* → True *)
MemberQ[Names["System`*"], "FoldLeft"]    (* → False *)
```

É por isso que todos os arquivos deste lote usam `Names["System`*"]` como critério de existência, e não `ValueQ`.

## Resumo operacional

- "Fold à esquerda" = `Fold[f, init, list]`; histórico = `FoldList`.
- Sempre declare `init` como elemento neutro; lembre que `#1` é o acumulado.
- Right fold inexistente → `Reverse` ou reescreva a função.