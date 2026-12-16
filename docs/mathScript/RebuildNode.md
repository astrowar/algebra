# RebuildNode — nome INEXISTENTE → equivalente verificado (`ToExpression` / `ToString`)

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Verificações em `C:/Users/astro/ref_ops/w07/` (`v_extra2.wls`, `v_extra3.wls`, `v_ex4.wls`).

## Veredito de existência (medido)

```mathematica
MemberQ[Names["System`*"], "RebuildNode"]       (* → False *)
MemberQ[Names["System`*"], "ParserPackages"]    (* → False *)
MemberQ[Names["System`*"], "Parse"]             (* → False *)
MemberQ[Names["System`*"], "CodeGenerator"]     (* → False *)
MemberQ[Names["System`*"], "Ruleset"]           (* → False *)
MemberQ[Names["System`*"], "RestoreScheduledTask"] (* → False *)
```

Nenhum desses nomes existe. O ciclo real "texto ↔ nó" é feito com **`ToExpression`** (texto → expressão) e **`ToString`** (expressão → texto), com formas de exibição escolhidas por `InputForm`, `StandardForm`, `OutputForm`, `TraditionalForm`.

O que existe de fato:

```mathematica
{MemberQ[Names["System`*"], n] & /@ {"ToExpression","ToString","InputForm","StandardForm","ImportString","Compile","Inactivate","Activate","AssociationThread"}}
```
→ `{True, True, True, True, True, True, True, True, True}`

## O que faz (equivalente real)

A intenção do nome — reconstruir uma estrutura ("nó") a partir de sua representação — divide-se em quatro operações verificáveis:

| Intenção | Ferramenta real | Exemplo medido |
|---|---|---|
| Texto → expressão | `ToExpression[str]` | `ToExpression["Sin[x]^2"] → Sin[x]^2` |
| Expressão → texto | `ToString[expr, form]` | `ToString[Sin[x]^2, InputForm] → "Sin[x]^2"` |
| Reconstrução por round trip | `ToExpression[ToString[expr, InputForm]]` | devolve a expressão original |
| Expressão contida "reconstruída" visualmente | `HoldForm[...]` + `Activate` | `Activate[HoldForm[1+1]] → 1 + 1` |

## Sintaxe e tipos

```
ToExpression[string]
ToExpression[string, form]          (* form ∈ {StandardForm, InputForm, OutputForm, TraditionalForm} *)
ToString[expr]
ToString[expr, form]
StringTemplate[template][assoc]     (* montagem textual estruturada *)
```

Verificações diretas:

```mathematica
Options[ToExpression]   (* → {} : nenhuma opção neste kernel *)
Length[{StandardForm, InputForm, OutputForm, TraditionalForm}]   (* → 4 *)
MemberQ[Names["System`*"], "StringTemplate"]   (* → True *)
```

Tipos aceitos por `ToExpression`: `String` (caso normal), símbolos/nomes (`ToExpression["Pi"] → Pi`), e expressões já avaliáveis. Entrada não-parseável devolve `$Failed` capturável:

```mathematica
Check[ToExpression["2 +"], $Failed]
```
→ emite `ToExpression::sntxi: Incomplete expression; more input is needed .` e o `Check` devolve `$Failed`. Sem `Check`, a linha imprime a mensagem e devolve `$Failed` silenciosamente — padrão perigoso em pipelines de geração de código.

## Opções (`Options[]` + inválidos)

```
Options[ToExpression]   →  {}
Options[ToString]       →  {}
```

Medido: nenhum dos dois registra opções. Logo:

- O segundo argumento (`form`) é **posicional**, não opcional: `ToString[expr, InputForm]`, `ToString[expr, StandardForm]`, etc. Passar algo que não seja forma válida produz erro mensurável: `ToString[1, {Protected}]` → `ToString::fmtval: {Protected} is not a valid format type.` (acontece quando se engana a função passando atributos no lugar de forma).
- Não há opção `Heads`, `Level` ou `HoldAll` em `ToString`; para manter estrutura visível use `HoldForm` antes de converter.
- Formas inválidas verificadas nesta coleta: `q("r", expr)` com parênteses em vez de colchetes → `ToExpression::sntx: Invalid syntax` (erro de sintaxe da *própria linha do script*, não da WL).

## Exemplos verificados (todos executados)

### 1. Texto → nó

```mathematica
ToExpression["Sin[x]^2"]
```
→ `Sin[x]^2` (imprime em duas linhas no terminal por causa do expositor; o valor é `Power[Sin[x], 2]`).

### 2. Nó → texto (forma canônica)

```mathematica
ToString[Sin[x]^2, InputForm]
```
→ `"Sin[x]^2"`

### 3. Ciclo completo (round trip)

```mathematica
ToExpression[ToString[Sin[x]^2, InputForm]]
```
→ `Sin[x]^2` — reconstruction idêntica ao original. Este é o padrão recomendado para "reconstruir nó".

### 4. Round trip com estruturas aninhadas

```mathematica
ToExpression[ToString[{1, 2, {3}}, InputForm]]
```
→ `{1, 2, {3}}`

### 5. Nomes especiais e constantes

```mathematica
ToExpression["Pi"]
```
→ `Pi` (não avaliado para número: permanece simbólico até `N[Pi]`).

### 6. Falha de parsing controlada

```mathematica
Check[ToExpression["2 +"], $Failed]
```
→ `ToExpression::sntxi: Incomplete expression; more input is needed .` + `$Failed`.

### 7. Reconstrução preservando contenção

```mathematica
ToString[HoldForm[Integrate[f[x], x]], InputForm]
```
→ `"HoldForm[Integrate[f[x], x]]"`

E voltando ao mundo executável:

```mathematica
Activate[HoldForm[1 + 1]]
```
→ `1 + 1`; enquanto `Activate[Inactive[Plus][1, 2]] → 3`.

### 8. Inspeção estrutural antes de reconstruir

```mathematica
Head[ToExpression["a+b"]]
```
→ `Plus` (o texto virou árvore `Plus[a, b]`). Inspeção complementar:

```mathematica
ToString[a + b*c, InputForm]
```
→ `"a + b*c"` (medido). Padrão de depuração: converta para `InputForm`, inspecione com `Head`/`MatchQ` e só então reparseie. Teste **uma** expressão por linha do script: um termo mal-formado derruba a linha inteira com `ToExpression::sntx` e as saídas seguintes se perdem.

### 9. Montagem textual parametrizada (alternativa a "rebuild")

```mathematica
t = StringTemplate["f[`v`]"];
s = t[<|"v" -> 3|>];
s
```
→ `"f[3]"` (string gerada). Devolvida a `ToExpression` reconstrói o nó:

```mathematica
ToExpression[t[<|"v" -> 3|>]]
```
→ `f[3]` — padrão completo: `ToExpression[StringTemplate[patt][assoc]]`. Verificações adicionais na mesma sessão: `ToExpression["1+1"] → 2` (o parse avalia imediatamente) e `Check[ToString[1, {Protected}], $Failed]` → `ToString::fmtval: {Protected} is not a valid format type.` com `$Failed`.

## Peculiaridades

1. **`ToExpression` avalia.** Ele não constrói "nós" inertes: `ToExpression["1+1"] → 2`. Para obter a árvore bruta use `HoldForm`, `Unevaluated` (efêmero) ou envolva o texto com aspas de padrão.
2. **`InputForm` é a forma correta para round trip.** `OutputForm`/`TraditionalForm` geram texto bonito mas ambíguo (expoitores, somatórios), e reparsear pode falhar ou mudar semântica; prefira sempre `InputForm` na ida e na volta.
3. **Não existe parser programático exposto** neste kernel: `ParserPackages`, `Parse`, `CodeGenerator` são inexistentes. Toda reconstrução passa por `ToExpression` (que usa o parser interno) ou por importação (`ImportString`, disponível).
4. **Falhas são silenciosas sem `Check`.** Sempre embrulhe entradas externas: `Check[ToExpression[s], defaultValue, ToExpression::sntx]`.
5. **Símbolos inexistentes também "existem" como tokens**: `ToExpression["IsHeld"]` cria o símbolo (sem definição), e depois `DownValues` devolve `{}`. Isso significa que gerar código a partir de texto pode criar símbolos globais — limpe com `ClearAll`.
6. Como nos outros arquivos deste lote: `ValueQ[sym]` não detecta definições aqui (`ValueQ[Sin] → False`), então valide existência com `Names["System`*"]`.
7. Erro clássico de script (cometido durante esta coleta): chamar funções com parênteses (`q("x", e)`) em vez de colchetes produz `ToExpression::sntx: Invalid syntax` e a linha some da saída. Toda chamada WL usa `[ ]`.

## Funções relacionadas (existência verificada)

| Nome | Existe | Papel no equivalente de `RebuildNode` |
|---|---|---|
| `ToExpression`, `ToString` | sim | ciclo texto ↔ nó |
| `InputForm`, `StandardForm`, `OutputForm`, `TraditionalForm` | sim | escolha da representação textual |
| `HoldForm`, `Inactive`, `Activate`, `Unevaluated` | sim | reconstrução contida/inerte |
| `StringTemplate`, `ImportString`, `Compile` | sim | montagem/importação/compilação |
| `Head`, `MatchQ`, `Position`, `FullForm` | sim | inspeção antes de reconstruir |
| `RebuildNode`, `ParserPackages`, `Parse`, `CodeGenerator`, `Ruleset`, `RestoreScheduledTask` | **não** | nomes inexistentes |
| `IsHeld`, `ApplyToArgs`, `FoldLeft` | **não** | ver docs próprios |

## Resumo operacional

- "Reconstruir nó" = `ToExpression[ToString[expr, InputForm]]` (round trip verificado).
- Contenção na reconstrução: `HoldForm` / `Inactive` + `Activate`.
- Nunca confie em entrada externa sem `Check[ToExpression[s], ...]`; e lembre que WL usa colchetes em todas as chamadas.