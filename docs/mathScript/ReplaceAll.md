# ReplaceAll (`/.`) — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas geradas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_replace.wls`, `v_replace2.wls`, `v_replace3.wls`). Formato: expressão → saída literal.

---

## O que faz

`expr /. rules` percorre **toda** a árvore de `expr` e aplica as regras de substituição em todas as partes que casam. É a substituição "abrangente" (all), contrastando com:

| Função | Alcance | Retorno |
|---|---|---|
| `expr /. r` (`ReplaceAll`) | todas as partes, até estabilizar localmente | uma expressão reescrita |
| `Replace[expr, r]` | a **primeira** correspondência encontrada (percorre e para) | uma expressão reescrita |
| `ReplaceList[expr, r]` | **todas** as correspondências alternativas | lista de resultados |
| `ReplaceRepeated[expr, r]` (`//.`) | repete `ReplaceAll` até não mudar mais | uma expressão (com limite de iterações) |
| `ReplacePart[expr, pos -> v]` | por **posição**, não por padrão | uma expressão |

`ReplaceAll` é o operador infix-precedido mais usado em WL; `Rules`, no entanto, **não existe** como nome (`MemberQ[Names["System`*"], "Rules"] → False`) — use `Rule @@@ {{a,1},{b,2}}`.

## Sintaxe e tipos

```
expr /. rule
expr /. {rule1, rule2, ...}
ReplaceAll[expr, rule | {rules}]
Dispatch[{rules...}]     (* tabela otimizada *)
```

Tipos verificados:

```mathematica
Head /@ {a -> b, a :> b}          (* → {Rule, RuleDelayed} *)
{Apply[List, {a -> 1, b -> 2}]}   (* → {a -> 1, b -> 2}  (RoundTrip via Apply) *)
ToRules[a == 1]                   (* → {a -> 1} *)
Head[Dispatch[{a->1,b->2}]]       (* → Dispatch *)
```

### Setas: `->` versus `:>`

- `lhs -> rhs` (**imediata**): `rhs` é avaliado no momento em que a regra é construída. Verificado com `Evaluate`: `f[2+3] /. x_ -> Evaluate[2+3]` → `5` (o RHS colapsa antes).
- `lhs :> rhs` (**diferida**): `rhs` só é avaliado depois de `lhs` ser amarrado. Exemplo canônico: `(Block[{y = 2}, y + 1 /. y -> y^2])` e regras como `Sin[u_] :> u^2` — cada ocorrência recebe seu próprio valor.
- Regra pura usada como *padrão de consulta* permanece ela mesma: `Sin[u_] :> u` impresso volta `Sin[u_] :> u` (nada é avaliado).

### Múltiplas regras: ordem importa

```mathematica
{a,b,c} /. {b -> 1, a -> 2}
```
→ `{2, 1, c}` — a lista de regras funciona como um **conjunto aplicado simultaneamente**, e símbolos na esquerda são tratados como padrões; a primeira regra que casa em cada parte prevalece por posição, não por ordem da lista. Já com uma lista `{a -> 1, b -> 2}` sobre `{a,a,a}` obtém-se `{1, 1, 1}` (todas as ocorrências trocadas).

## Opções (`Options[]` + inválidos)

```
Options[ReplaceAll]   →  {}
Options[Replace]      →  {}
Options[ReplaceList]  →  {}
```

Verificado: nenhum dos três tem opções registradas neste kernel. Portanto:

- Não há `levelspec` em `/.`: para controlar níveis use `Replace[expr, rules, levelspec]`.
- Não há `Heads -> True` em `ReplaceAll`; cabeças podem ser substituídas apenas quando o padrão captura explicitamente a cabeça (`Plus[a,b] /. Plus -> List` → `{a, b}`).
- Formas inválidas verificadas:
  - `Replace[a + b, h[_] :> h, All, 1 -> Nothing]` → `Replace::optrs: Option specification 1 -> Nothing ... is not a rule for a symbol or string.` (silencioso, devolve a entrada inalterada).
  - Substituto de regras não-lista: `{a,b} /. ({a -> 1}; True)` → `ReplaceAll::reps: {True} is neither a list of replacement rules nor a valid dispatch table`. Devolve `{a, b}`.
  - `ReplaceRepeated` aceita opção própria: `Options[ReplaceRepeated] → {MaxIterations -> 65536}`. Passar `Flatten` (função, não regra) como segundo argumento falha: `ReplaceRepeated::reps`.

## Exemplos verificados (todos executados)

### 1. Substituição simples dentro de produto

```mathematica
a + b*c /. c -> 5
```
→ `a + 5*b`

### 2. Conjunto de regras numéricas

```mathematica
x^2 + y /. {x -> 2, y -> 3}
```
→ `7`

### 3. Regra diferida com padrão

```mathematica
Sin[x]^2 + Cos[x]^2 /. Sin[u_] :> u^2
```
→ `x^4 + Cos[x]^2` (note: `Sin[x]^2` é `Power[Sin[x],2]`; a regra casa em `Sin[x]` e devolve `x^2`, elevado a 2 → `x^4`).

### 4. Sem recursão infinita em `/.`

```mathematica
x /. x -> x + 1
```
→ `1 + x` — `ReplaceAll` faz **uma** passada por nível; não reaplica a regra ao resultado.

### 5. Aninhamento e aplicação externa-para-interna

```mathematica
{f[f[a]] /. f[x_] :> g[x], Sin[Cos[x]] /. Cos[t_] :> t}
```
→ primeiro: `g[f[a]]` (a substituição acontece de fora para dentro: a ocorrência externa é convertida antes de a interna ser alcançada); segundo: `Sin[x]`.

### 6. Níveis profundos e potência

```mathematica
{{{a}} /. a -> b}
```
→ `{{{b}}}`

```mathematica
{{f[a]}, {f[b]}} /. f[x_] :> x
```
→ `{{a}, {b}}`

### 7. Regra condicional

```mathematica
{1, 2, 3} /. x_ /; x > 2 -> "big"
```
→ `{1, 2, big}`

### 8. Substituição da cabeça

```mathematica
{Plus[a, b] /. Plus -> List, f[a+b] /. _Plus -> List}
```
→ `{a, b}` e `f[List]`.

### 9. Remoção de elementos com `Nothing`

```mathematica
{a, b} /. b :> Nothing
```
→ `{a}`

```mathematica
{a, b, c} /. a .. -> Nothing
```
→ `{b, c}` (`a..` aqui é `Repeated[a]` — casa apenas repetições idênticas; funcionou porque `a` se repete).

### 10. Encadeamento de substituições

```mathematica
(a + b) /. a -> c /. c -> d
```
→ `b + d`

### 11. Escopo de `Block` protege o padrão

```mathematica
Block[{x = 9}, {x} /. x -> x + 1]
```
→ `{10}` — o `x` global é temporariamente substituído; o padrão `x -> x + 1` usa o valor local.

### 12. Regra dentro de expressão segurada

```mathematica
Hold[x /. y -> z]
```
→ `Hold[x /. y -> z]` (nada é feito, pois `Hold` tem atributo `HoldAll`). Para obrigar a execução, use `ReleaseHold` ou `Evaluate`.

### 13. Associações: chaves não são substituídas

```mathematica
{<|a -> 1|> /. a -> z, <|"a" -> 1|> /. "a" -> z}
```
→ ambos devolvem a associação **inalterada**. Motivo: em `Association` a chave é tratada como objeto próprio, e `/.` não alcança chaves. Alternativas verificáveis: `KeyValuePattern` também não resolveu (`<|a->1,b->2|> /. KeyValuePattern[a] -> z` → inalterada); use `AssociationMap`, `Lookup`/`KeySet` ou reconstrua com `AppendTo`/`Merge`.

### 14. Comparação `ReplaceAll` versus `ReplaceList` versus `Replace`

```mathematica
ReplaceList[a + b, x_ + y_ :> x*y]
```
→ `{a*b, a*b}` (o kernel enumera as duas decomposições simétricas possíveis).

```mathematica
ReplaceList[1 + 2 + 3, a_ + b_ :> a*b]
```
→ `{}` — vazio, porque `1+2+3` é `Plus[1,2,3]` com **três** argumentos e o padrão exige exatamente dois.

```mathematica
ReplaceList[{a,b,c}, {a, b, x_} :> {x, x, x}]
```
→ `{{c, c, c}}` (única correspondência possível).

Já `Replace[a + b + c, _Symbol -> z, {1}]` → `3*z`: no nível 1 da árvore estão os três símbolos, cada um vira `z`, e a soma se combina (`z+z+z`). O mesmo sem `levelspec` (`{0}`) não altera nada: `Replace[a + b + c, _Symbol -> z, {0}] → a + b + c`. Em nível 2 de listas aninhadas funciona normalmente: `Replace[{{a},{b}}, x_ -> z, {2}] → {{z}, {z}}`.

## Peculiaridades

1. **Ordem de varredura**: `ReplaceAll` desce na árvore substituindo nós já visitados de fora para dentro; em regras auto-referenciais isso pode criar explosões (ex.: `Power[p_, q_] :> p^q` sobre `a^(b^c)` deixa a expressão essencialmente igual, imprimida em várias linhas). Evite regras cuja RHS contenha o próprio padrão do LHS sem condição `/;`.
2. **`ReplaceRepeated` (`//.`) é perigoso**: `x //. x -> Sin[x]` nunca converge e derruba/consome o kernel. Use `FixedPoint[Sin, x, n]` ou `Nest[Sin, x, n]` (ver `ReplaceRepeated.md`). Quando precisar mesmo de `//.`, limite iterações: `ReplaceRepeated[Sin[x], Sin[t_] :> t, MaxIterations -> 4]` → `x` (verificado, termina limpo).
3. **Expressões avaliadas antes do casamento**: qualquer simplificação automática ocorre primeiro. `Sin[0]` vira `0`; `2+3` vira `5`. Isso muda o que o padrão vê.
4. **Regras não-lista são recusadas silenciosamente** (mensagem + devolução da entrada). Sempre valide com `MatchQ[rules, _Rule | {_Rule ..}]` em metaprogramação.
5. **`Nothing` como RHS remove a parte**; combinado com listas gera encolhimento (`{a,b,c} /. b :> Nothing` → `{a,c}`).
6. **Associações e `StringExpression`** são os dois casos onde a intuição de "substitui tudo" falha (chaves; padrões textuais exigem `StringReplace`).
7. **`Dispatch`** transforma a lista em tabela de busca (`Head[Dispatch[...]] → Dispatch`), útil para centenas de regras; para poucas regras o custo é irrelevante.

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Papel |
|---|---|---|
| `Replace` | sim | primeira correspondência; aceita `levelspec` |
| `ReplaceList` | sim | enumera todas as correspondências |
| `ReplaceRepeated` | sim | `//.` com `MaxIterations -> 65536` por padrão |
| `ReplacePart` | sim | substituição posicional (doc próprio) |
| `Rule`, `RuleDelayed` | sim | constructors de regras |
| `Dispatch`, `Position`, `Cases`, `MatchQ`, `FreeQ` | sim | inspeção/otimização |
| `ToRules` | sim | converte `==`/`&&` em regras |
| `Rules` | **não** | usar `Rule @@@ pares` |
| `ReplaceLarge`, `MapReplace`, `ReplaceAtLevels` | **não** | equivalentes: `Replace[..., levelspec]`, `Map[Replace[#, rules]&, ..., {n}]` |
| `IsHeld`, `ApplyToArgs`, `FoldLeft` | **não** | ver docs próprios |

### Nota metodológica sobre `ValueQ`

`ValueQ[ReplaceAll]` → `False` neste kernel mesmo com a função existente; `ValueQ[g]` → `True` somente após `g = 5`. Teste de existência usado nos arquivos: `MemberQ[Names["System`*"], "ReplaceAll"] → True`, `"ReplaceLarge" → False`.

## Resumo operacional

- `/.` para reescrita ampla; `Replace` para pontual; `ReplaceList` para explorar alternativas; `ReplaceRepeated` só com limite.
- Prefira `:>` em regras que usam o valor amarrado; `->` quando o RHS é constante.
- Associações exigem funções próprias de chave (`KeyValuePattern` não bastou aqui).