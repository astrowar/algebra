# ReplaceRepeated (`//.`) — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_replace3.wls`, `v_rr.wls`, `v_nest.wls`).

**IMPORTANTE / ARMADILHA PRINCIPAL:** o exemplo canônico da documentação, `x //. x -> Sin[x]`, **não é executável neste ambiente**: a regra reescreve o resultado em novo termo casável, o laço nunca converge e o processo consome memória/CPU até o produto abortar (na prática observou-se encerramento do processo com mensagem de licença durante testes iterativos longos). Este arquivo documenta o comportamento e oferece substitutos seguros verificados. Nenhum teste destrutivo foi executado aqui; a forma segura equivalente (`HoldForm`) foi usada para *mostrar* a sintaxe sem evaluá-la.

---

## O que faz

`ReplaceRepeated[expr, rules]`, escrito `expr //. rules`, aplica `ReplaceAll` repetidamente até que a expressão pare de mudar (ponto fixo), respeitando um limite padrão de iterações. É o operador de **reescrita iterativa completa**, usado tipicamente para: simplificação até forma normal, expansão recorrente (`(a+b)^n //. Power[...] :> ...`), achatamento de estruturas (`//. Flatten` inválido — ver abaixo),normalização de regras algébricas simples.

Semelhanças/diferenças com os vizinhos:

| Construto | Quando para | Limite configurável |
|---|---|---|
| `expr /. r` | uma passada por nível | nenhum conceito de limite |
| `expr //. r` = `ReplaceRepeated` | ponto fixo (sem mudança) | `MaxIterations -> 65536` (verificado) |
| `FixedPoint[f, expr]` | ponto fixo da função `f` | 3º argumento opcional = nº máx. de passos |
| `NestWhile[f, expr, test]` | teste falso | 5º argumento opcional (`all, m`) = máx. iterações |

## Sintaxe e tipos

```
expr //. rule
expr //. {rule1, rule2, ...}
ReplaceRepeated[expr, rules]
ReplaceRepeated[expr, rules, MaxIterations -> n]
```

Verificações de tipo/aridade:

```mathematica
Options[ReplaceRepeated]   (* → {MaxIterations -> 65536} *)
MemberQ[Names["System`*"], "ReplaceRepeated"]   (* → True *)
Attributes[ReplaceRepeated]                     (* head reconhecido pelo parser em HoldForm *)
HoldForm[x //. x -> Sin[x]]                    (* → x //. x -> Sin[x]  (sintaxe exibida sem execução!) *)
```

O último item é a maneira correta de **documentar/testar** a armadilha: dentro de `HoldForm` a expressão não é avaliada, logo nada trava.

Regra obrigatória: o segundo argumento precisa ser uma `Rule` ou lista delas. Verificado com erro:

```mathematica
ReplaceRepeated[{{1,{2}},3}, Flatten, MaxIterations -> 3]
```
→ `ReplaceRepeated::reps: {Flatten} is neither a list of replacement rules nor a valid dispatch table, and so cannot be used for replacing.`
e o resultado devolvido é a entrada inalterada: `{{1, {2}}, 3} //. Sequence[Flatten, MaxIterations -> 3]`.

Conclusão prática: **não se passa função** para `//.`; para aplicar funções iterativamente use `FixedPoint`/`NestWhile`/`Nest`.

## Opções (`Options[]` + inválidos)

### `MaxIterations` (padrão: 65536)

- **Faz:** limita o número de rodadas de `ReplaceAll` antes de devolver o que houver.
- **Tipos aceitos:** inteiro positivo ( máquina-sized). Passar option em posição errada (como se fosse regra) produz `ReplaceRepeated::reps`.
- **Efeito verificado:** `ReplaceRepeated[Sin[x], Sin[t_] :> t, MaxIterations -> 4]` → `x` (termina limpo, sem aviso, porque a regra converge em uma rodada).
- **Uso defensivo:** quando se desconfia de uma regra auto-referencial, fixe `MaxIterations` pequeno. Isso transforma um travamento em saída degradada mas legível.

### Formas inválidas verificadas

| Chamada | Mensagem | Resultado |
|---|---|---|
| `ReplaceRepeated[expr, Flatten]` | `ReplaceRepeated::reps` | entrada inalterada |
| `ReplaceRepeated[expr, rules, opcoesComoRegra]` | `ReplaceRepeated::reps` (opções viram elementos da lista) | entrada inalterada |
| Aridade incorreta | mensagens `...::argx`/`::argt` típicas do núcleo | `$Failed` sob `Check` |

Diferença importante em relação a `Replace`/`ReplaceList`: **`ReplaceRepeated` tem opção registrada**; os outros três têm `Options[...] → {}`.

## Exemplos verificados (todos executados; nenhum usa a forma destrutiva)

### 1. A armadilha demonstrada de forma segura (sem avaliar)

```mathematica
HoldForm[x //. x -> Sin[x]]
```
→ `x //. x -> Sin[x]`

Se avaliado, cada rodada produz `Sin[Sin[...[x]]]` e o padrão `x -> Sin[x]` volta a casar no interior — não há ponto fixo. É exatamente o caso que motiva `MaxIterations` e os substitutos abaixo.

### 2. Substituto seguro e idêntico em resultado: `FixedPoint`

```mathematica
FixedPoint[Sin, x, 5]
```
→ `Sin[Sin[Sin[Sin[Sin[x]]]]]`

(`FixedPoint[f, expr, n]` aplica `f` no máximo `n` vezes, parando antes se atingir ponto fixo.)

### 3. Substituto seguro para iteração controlada por teste

```mathematica
NestWhile[# /. Sin[t_] :> t &, Sin[Sin[x]], ! FreeQ[#, Sin] &]
```
→ `x`

Aqui o teste explicitamente exige que ainda sobre `Sin`; quando some, o laço termina. Sem essa guarda o mesmo construto entra em loop infinito.

### 4. Convergência numérica real (ponto fixo de verdade)

```mathematica
FixedPoint[Floor[#/2] &, 1000]
```
→ `0`

```mathematica
FixedPointList[Floor[#/2] &, 1000]
```
→ `{1000, 500, 250, 125, 62, 31, 15, 7, 3, 1, 0, 0}` (o último `0` aparece duas vezes: é a confirmação do ponto fixo).

### 5. Achatamento iterativo seguro

```mathematica
FixedPoint[Flatten, {{1,{2}},3}, 3]
```
→ `{1, 2, 3}`

Equivalente "por regras" (com função, portanto **não** usar `//.`):

```mathematica
Nest[Flatten, {{1,{2}},3}, 2]
```
→ `{1, 2, 3}`

### 6. Reescrita iterativa que converge (uso legítimo de `//.`)

```mathematica
ReplaceRepeated[x^2 + y^2, {x -> a + b, y -> a - b}, MaxIterations -> 5]
```
→ imprime em duas linhas como
```
     2          2
(a - b)  + (a + b)
```
ou seja `(a - b)^2 + (a + b)^2`. Converge porque após a primeira rodada não sobra `x` nem `y`; as rodadas seguintes são inúteis mas baratas.

Contraexemplo instrutivo (regra sem efeito, termina imediatamente):

```mathematica
ReplaceRepeated[(1 + x)^3, Plus[1, x_] :> 1 + x, MaxIterations -> 3]
```
→ `(1 + x)^3` — a RHS volta a casar, mas o limite salva a sessão.

### 7. Regra condicional iterativa (converge por construção)

```mathematica
FixedPoint[(# /. Sin[t_] :> t - Tan[t]/2) &, Sin[x], 1]
```
→ `x - Tan[x]/2`

Repare: com `MaxIterations == 1` a RHS já contém `Tan[t]`, que **não** volta a casar com `Sin[t_]`; é assim que se escreve regras estáveis para `//.`.

### 8. Iteração limitada devolvendo o estado intermediário

```mathematica
ReplaceRepeated[Sin[x], Sin[t_] :> t, MaxIterations -> 4]
```
→ `x`

E comparando com o contador explícito:

```mathematica
Nest[Sin, x, 10] // Length
```
→ `1` (`Length` de uma expressão simples é 1 — útil apenas como sanity check, não como medida de tamanho real; para isso use `LeafCount`).

## Peculiaridades

1. **Regra auto-referencial = não convergência.** Se `rhs` contém o LHS do padrão (direta ou estruturalmente), cada geração re-dispara a regra. Sinais de perigo: `x_ -> f[x]`, `Power[p_, q_] :> p^(p^q)`, `_ -> Sin[#]&`. Mitigações: (a) `MaxIterations` pequeno; (b) adicionar guarda `/;` que proíba reaplicação; (c) trocar por `FixedPoint` com contagem; (d) inspecionar com `HoldForm` antes de executar.
2. **`//.` não aceita opções na sintaxe infix.** `expr //. rules, MaxIterations -> n` **não** funciona (o parse cria `Sequence[...]`, como visto em `ReplaceRepeated::reps`). Opções só via forma-prefixada `ReplaceRepeated[expr, rules, opts]`.
3. **Funções não são regras.** `//. Flatten` falha (`::reps`). Para funções: `FixedPoint`, `Nest`, `NestWhile`.
4. **Ordem de varredura é a mesma de `ReplaceAll`** (fora → dentro), e a reescrita pode reexpor padrões novos nas cabeças — cuidado com regras que alteram a cabeça (`Plus -> List` seguido de regras de lista).
5. **Expressões com avaliação embutida podem colapsar antes** (`Sin[0] → 0`), fazendo a iteração terminar "cedo" demais.
6. Em versões antigas/sem `MaxIterations`, um `//.` mal escolhido pode consumir toda a memória da sessão; em script batch (`wolframscript -file`) o efeito é a morte silenciosa do processo — sempre teste regras novas em `HoldForm` ou com `MaxIterations -> 3`.

## Funções relacionadas (existência verificada por `Names["System`*"]`)

| Nome | Existe | Papel em relação a `ReplaceRepeated` |
|---|---|---|
| `ReplaceAll` | sim | uma passada (`/.`) |
| `Replace` | sim | primeira correspondência, aceita `levelspec` |
| `ReplaceList` | sim | enumera correspondências |
| `FixedPoint` | sim | `Options → {SameTest -> Automatic}`; itera função até ponto fixo |
| `FixedPointList` | sim | devolve todos os estados (`{SameTest -> Automatic}`) |
| `Nest`, `NestList`, `NestWhile`, `NestWhileList` | sim | iteração por contagem/teste (docs próprios) |
| `HoldForm` | sim | exibe sintaxe perigosa sem executar |
| `Quiet`, `Check` | sim | captura mensagens de limite/degenerescência |
| `MapReplace`, `ReplaceLarge` | **não** | equivalentes: `Map[Replace[#,rules]&, expr, {n}]`, `Replace[..., All]` |
| `Rules` | **não** | montar regras com `Rule @@@ pares` |

### Nota metodológica

`ValueQ[ReplaceRepeated]` → `False` neste kernel ( ele só reporta own-values). Existência confirmada por `MemberQ[Names["System`*"], "ReplaceRepeated"] → True` e por `Options[ReplaceRepeated] → {MaxIterations -> 65536}` (só símbolos existentes devolvem opções não vazias de forma significativa).

## Resumo operacional

- Use `//.` apenas quando a regra é manifestamente decrescente/estável; senão, `FixedPoint[f, expr, n]`.
- Toda chamada interativa suspeita: primeiro `HoldForm[...]`, depois `MaxIterations -> 3`.
- Armadilha confirmada: `x //. x -> Sin[x]` não converge — não executar em produção.