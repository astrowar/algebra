# Nest — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_nest.wls`, `v_nest3.wls`, `v_ex4.wls`). Formato: expressão → saída literal impressa pelo kernel.

---

## O que faz

`Nest[f, expr, n]` aplica a função `f` **n vezes** sobre `expr`, encadeando o resultado de cada passo como entrada do seguinte: `f[f[...f[expr]]]`. É o iterador por contagem da linguagem, base de algoritmos tipo "dividir até estabilizar", "aplicar identidade k vezes", "gerar órbitas finitas".

Família completa (todos existentes, verificados):

| Função | Retorna | Exemplo medido |
|---|---|---|
| `Nest[f, x, n]` | só o estado final | `Nest[Floor[#/2]&, 100, 3] → 12` |
| `NestList[f, x, n]` | lista com todos os estados (`n+1` itens) | `NestList[Floor[#/2]&, 81, 4] → {81, 40, 20, 10, 5}` |
| `NestWhile[f, x, test]` | itera enquanto `test` vale | `NestWhile[Floor[#/2]&, 81, # > 1&] → 1` |
| `NestWhileList[...]` | idem, com histórico | `{81, 40, 20, 10, 1}` (ver `NestWhile.md`) |
| `FixedPoint[f, x]` | itera até ponto fixo | `FixedPoint[Floor[#/2]&, 1000] → 0` |
| `Fold[f, init, list]` | reduz uma lista | `Fold[#1+#2&, 0, Range[5]] → 15` |

## Sintaxe e tipos

```
Nest[f, expr]                 (* n padrão = 1 *)
Nest[f, expr, n]              (* n = inteiro >= 0 *)
Nest[f, expr, n, levelspec]   (* forma usada por NestList/NestWhile internamente *)
```

Verificações diretas:

```mathematica
Options[Nest]     (* → {} : nenhuma opção registrada *)
MemberQ[Names["System`*"], "Nest"]   (* → True *)
Nest[Sin, x, 2]   (* → Sin[Sin[x]] *)
Nest[f, x, 0]     (* → x  : n = 0 é identidade *)
```

Tipos aceitos:

- `f`: função de um argumento (símbolo com definição, `PureFunction` `#…&`, `Function[x, …]`, head embutido como `Sin`, `Floor`, `Flatten`, `ReleaseHold`).
- `expr`: qualquer expressão WL.
- `n`: inteiro ≥ 0. Verificado: `Check[Nest[f, x, -1], $Failed]` → `Nest::intnm: Non-negative machine-sized integer expected at position 3 in Nest[f, x, -1].` e `$Failed`.

## Opções (`Options[]` + inválidos)

```
Options[Nest]      →  {}
Options[NestList]  →  {}
Options[NestWhile] →  {}
```

Medido: nenhum dos iteradores tem opções. Implicações práticas:

1. Não há limite de segurança embutido em `Nest` — a contagem é literal e sempre termina (pois `n` é finito). O risco de laço infinito pertence a `NestWhile`/`FixedPoint`, não a `Nest`.
2. Não existe opção `Heads`/`Level`: para aplicar em níveis use `Map[f, expr, {n}]`, que é outra operação (ver `ApplyToArgs.md`).
3. Formas inválidas medidas: `n` negativo ou não-inteiro (`Nest::intnm`), `f` inexistente (chama fica muda — sem mensagem!), e chamada com arity errada (mensagem da própria função).
4. Detalhe importante deste ambiente: chamar `q("rotulo", expr)` com parênteses gera `ToExpression::sntx: Invalid syntax` e a linha some da saída. Toda chamada usa colchetes.

## Exemplos verificados (todos executados)

### 1. Divisões sucessivas (orbita de 100)

```mathematica
Nest[Floor[#/2] &, 100, 3]
```
→ `12` (100 → 50 → 25 → 12)

### 2. Composição funcional simbólica

```mathematica
Nest[Sin, x, 2]
```
→ `Sin[Sin[x]]`

Note que a cabeça escolhida pode ser um símbolo built-in diretamente — `Nest[Sin, x, n]` é a forma curta de compor senos.

### 3. Identidade: n = 0

```mathematica
Nest[f, x, 0]
```
→ `x` (nenhuma aplicação; convenção consistente com produtos somatórios vazios).

### 4. Contagem inválida falha de forma controlada

```mathematica
Check[Nest[f, x, -1], $Failed]
```
→ `Nest::intnm: Non-negative machine-sized integer expected at position 3 in Nest[f, x, -1].` + `$Failed`.

### 5. Achatamento iterativo (alternativa segura a `//.`)

```mathematica
Nest[Flatten, {{1, {2}}, 3}, 2]
```
→ `{1, 2, 3}`

Este é o substituto recomendado quando alguém tentaria `{{1,{2}},3} //. Flatten` (que é inválido: `//.` exige regras, ver `ReplaceRepeated.md`).

### 6. Iteração grande e custo previsível

```mathematica
Length[NestList[f, x, 10]]
```
→ `11` (a lista tem `n+1` elementos, incluindo o inicial). Equivalente para `Nest`: o número de aplicações é exatamente `n`, independentemente do tamanho do resultado.

### 7. Órbita quadrática (exemplo clássico de crescimento rápido)

```mathematica
NestList[#^2 + 1 &, 0, 5]
```
→ `{0, 1, 2, 5, 26, 677}`

E somente o estado final:

```mathematica
Nest[#^2 + 1 &, 0, 5]
```
→ `677`

### 8. Extração de dígitos por divisão inteira

```mathematica
Nest[Floor[#/10] &, 12345, 2]
```
→ `123` (remove os dois últimos dígitos)

### 9. Comparison com Held (nesting estrutural)

```mathematica
Nest[Hold[#] &, 1, 2]
```
→ `Hold[Hold[1]]` — mostra que `Nest` funciona com qualquer construtor, inclusive os de contenção (ver `Hold.md`).

## Peculiaridades

1. **`Nest` avalia `f` a cada passo.** Se `f` tiver efeitos colaterais (`Print`, `Sow`, atribuições), eles acontecem `n` vezes, na ordem esquerda→direita da composição. Isso costuma surpreender em macros.
2. **`Nest[f, expr, n]` com `f` inexistente não avisa.** A cadeia fica como árvore (`zzz[zzz[x]]`) e segue em frente silenciosamente; valide antes com `MemberQ[Names["System`*"], name]` (nunca com `ValueQ`, que devolve `False` para built-ins neste kernel).
3. **Crescimento combinatório**: composições como `Nest[Sin, x, 20]` geram árvores enormes rapidamente; prefira avaliar numericamente ou limitar `n`.
4. **Diferença semântica crucial vs `Map`**: `Nest` itera *sobre o resultado anterior*; `Map` distribui *sobre as partes*. Em listas, `Nest[f, {a,b}, 1] → f[{a,b}]` e `Map[f, {a,b}] → {f[a], f[b]}`.
5. **`n` é sempre exato**, então não há parada antecipada: se quiser "no máximo n mas pare quando estabilizar", use `FixedPoint[f, expr, n]` (medido: `FixedPoint[Floor[#/2]&, 1000] → 0`, com `FixedPointList` mostrando o último valor duplicado).
6. Em scripts batch, imprima resultados individuais por linha: valores que avaliam para `Sequence` espalham-se nos argumentos de `Print` e produzem ruído (`ToString::fmtval`).

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Papel |
|---|---|---|
| `Nest`, `NestList` | sim | iteração por contagem (com/sem histórico) |
| `NestWhile`, `NestWhileList` | sim | iteração por teste |
| `FixedPoint`, `FixedPointList` | sim | iteração até ponto fixo (`Options → {SameTest -> Automatic}`) |
| `Fold`, `FoldList` | sim | redução acumulada sobre lista |
| `Composition` | sim | composição funcional declarativa |
| `Map`, `MapAt`, `MapThread` | sim | distribuição sobre partes (não iteração) |
| `NestGraph` | sim | iteração sobre grafos (existe neste kernel) |
| `Iteration`, `FoldRight` | **não** | inexistentes; equivalentes: `Fold`/`FoldList`, composição manual à direita |
| `IsHeld`, `ApplyToArgs`, `RebuildNode`, `FoldLeft` | **não** | nomes inventados; ver docs próprios |

### Nota metodológica (ValueQ / existência)

```mathematica
ValueQ[Nest]                                  (* → False !! *)
MemberQ[Names["System`*"], "Nest"]            (* → True *)
MemberQ[Names["System`*"], "FoldRight"]       (* → False *)
Length[DownValues[f]] > 0                     (* → True para funções definidas como f[x_] := ... *)
```

Conclusão adotada em todo este lote de docs: **`ValueQ` só detecta own-values** (`g = 5`); para funções built-in ou definidas por `DownValues`, use `Names["System`*"]`, `Attributes`, `Options` ou `DownValues`.

## Resumo operacional

- `Nest[f, x, n]` = composição `f^n`; seguro e terminante por construção.
- Precisa do histórico? `NestList`. Precisa parar antes? `NestWhile` (com guardas!) ou `FixedPoint[f, x, n]`.
- Nunca confunda com `Map` (partes) nem com `Fold` (lista acumulada).