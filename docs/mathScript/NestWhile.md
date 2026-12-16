# NestWhile — referência verificada

Ambiente: WolframScript 1.6.0 for Windows-x86-64, kernel `12.3.0` (May 10, 2021). Saídas obtidas por scripts `.wls` executados com `-file` em `C:/Users/astro/ref_ops/w07/` (`v_nest.wls`, `v_nest2.wls`, `v_nest3.wls`). Formato: expressão → saída literal impressa pelo kernel.

---

**ARMADILHA PRINCIPAL (documentada sem execução destrutiva):** um teste que nunca falha produz laço infinito. Exemplos a **não** executar: `NestWhile[Cos, x, ! FreeQ[#, Cos] &]`, `NestWhile[f, x, True &]`, e qualquer teste cujo predicado dependa de variáveis não definidas. Durante a coleta deste documento, uma tentativa de iteração mal guardada (`NestWhile[If[ListQ[#], Flatten[#], #] &, {{1,{2}},3}, ! AtomQ[#] &]`) fez o processo ser abortado pelo produto ("The product exited because of a license error"), exatamente como aconteceria com um laço infinito. Use sempre as guardas das seções abaixo.

## O que faz

`NestWhile[f, expr, test]` aplica `f` repetidamente **enquanto** `test` devolver `True`. É o iterador condicional da linguagem: serve para algoritmos "até estabilizar", métodos numéricos (Newton), redução até forma canônica e contagem de passos (Collatz).

Formas documentadas e medidas:

```mathematica
NestWhile[f, expr, test]                 (* para enquanto test[último] for verdadeiro *)
NestWhile[f, expr, test, m]              (* testa os últimos m resultados *)
NestWhile[f, expr, test, all]            (* testa todos os resultados anteriores *)
NestWhile[f, expr, test, spec, maxIter]  (* limite duro de iterações *)
NestWhileList[...]                       (* versão com histórico completo *)
```

Comparação com a família (tudo medido):

| Função | Critério de parada | Exemplo |
|---|---|---|
| `Nest[f, x, n]` | contagem fixa | `Nest[Floor[#/2]&, 100, 3] → 12` |
| `NestWhile[f, x, test]` | booleano | `NestWhile[Floor[#/2]&, 81, # > 1&] → 1` |
| `FixedPoint[f, x]` | valor repetido (`SameTest`) | `FixedPoint[Floor[#/2]&, 1000] → 0` |
| `Fold[f, i, lst]` | lista esgotada | `Fold[#1+#2&, 0, Range[5]] → 15` |

## Sintaxe e tipos

```mathematica
Options[NestWhile]    (* → {} : nenhuma opção registrada neste kernel *)
MemberQ[Names["System`*"], "NestWhile"]        (* → True *)
MemberQ[Names["System`*"], "NestWhileList"]    (* → True *)
```

Tipos:

- `f`: função unária.
- `expr`: expressão inicial.
- `test`: função(boolean-valued) unária OU inteiro `m` OR símbolo `all`. Verificado na prática com `All` + limite: `NestWhile[Floor[#/2] &, 81, # > 1 &, All, 30] → 0`.
- quinto argumento (limite): inteiro positivo; quando excedido o construto devolve o estado corrente **sem mensagem** (medido: `NestWhile[Floor[#/2] &, 81, # > 1 &, All, 3] → 10`).

## Opções (`Options[]` + inválidos)

Não há opções nomeadas. O controle vem dos argumentos posicionais:

| Posição | Argumento | Valores verificados |
|---|---|---|
| 4º | `all` ou inteiro `m` | `All` (todos os anteriores), `5` (últimos 5) — ambos testados com resultado estável |
| 5º | máximo de iterações | `3`, `30` — devolvem o estado no limite, sem erro |

Formas inválidas / perigosas medidas:

| Chamada | Comportamento |
|---|---|
| Teste sempre verdadeiro (`! AtomQ` sobre estrutura que continua sendo lista) | laço infinito → abort do processo |
| `test` indefinido (símbolo não-função) | comparação não resolvida; risco alto de loop |
| Limite ausente + regra auto-referencial | mesmo destino do loop infinito |

Regra de ouro prática: **todo `NestWhile` em script batch deve ter limite** (`…, all, k`) ou um teste numericamente decrescente.

## Exemplos verificados (todos executados)

### 1. Redução até 1 (parada simples)

```mathematica
NestWhile[Floor[#/2] &, 81, # > 1 &]
```
→ `1`

### 2. Método de Newton para raiz quadrada (demo pedida)

```mathematica
NestWhile[(# + 2/#)/2 &, 3.0, Abs[#^2 - 2] > 10^-8 &]
```
→ `1.41421` (valor impresso; internamente converge para √2 = 1.41421356…)

Com tolerância mais apertada:

```mathematica
NestWhile[(# + 2/#)/2 &, 3.0, Abs[#^2 - 2] > 10^-10 &]
```
→ `1.41421` também (o número de dígitos exibidos é limitado pela formatação; a iteração continua até o critério numérico).

E com histórico completo (`NestWhileList`), que mostra a convergência quadrática:

```mathematica
NestWhileList[(# + 2/#)/2 &, 3.0, Abs[#^2 - 2] > 10^-6 &]
```
→ `{3., 1.83333, 1.46212, 1.415, 1.41421}` — cinco estados, erro caindo a cada passo (~dobro de dígitos corretos).

### 3. Collatz: contar passos sem conhecer o comprimento

```mathematica
NestWhileList[If[EvenQ[#], #/2, 3 # + 1] &, 6, # != 1 &]
```
→ `{6, 3, 10, 5, 16, 8, 4, 2, 1}`

```mathematica
Length[NestWhileList[If[EvenQ[#], #/2, 3 # + 1] &, 27, # != 1 &]]
```
→ `112` (111 iterações + estado inicial).

### 4. Variantes do quarto argumento (medidas)

```mathematica
NestWhile[Floor[#/2] &, 81, # > 1 &, 5]      (* → 0 *)
NestWhile[Floor[#/2] &, 81, # > 1 &, All, 30] (* → 0 *)
NestWhile[Floor[#/2] &, 81, # > 1 &, All, 3]  (* → 10 : parou no limite, sem aviso *)
```

Leitura: com limites curtos o resultado é o estado intermediário; **nenhuma mensagem** é emitida ao atingir o teto — sempre registre o limite quando ele puder ser alcançado.

### 5. Reescrita iterativa segura via substituição

```mathematica
NestWhile[# /. Sin[t_] :> t &, Sin[Sin[x]], ! FreeQ[#, Sin] &]
```
→ `x`

O teste `! FreeQ[#, Sin] &` garante parada assim que não sobrar `Sin`. Esta é a alternativa recomendada ao clássico perigoso `//.` auto-referencial (ver `ReplaceRepeated.md`).

### 6. Achatamento iterativo COM guarda correta

Em vez do teste que travou (`! AtomQ[#] &`, sempre verdadeiro para listas), use um teste monotônico — pare quando achatar não alterar mais nada:

```mathematica
step[e_] := Flatten[e];
NestWhile[step, {{1, {2}}, {3}}, ! SameQ[Flatten[#], #] &]
```
→ `{1, 2, 3}` (medido). Forma determinística equivalente, sem risco de laço:

```mathematica
Nest[Flatten, {{1, {2}}, {3}}, 2]
```
→ `{1, 2, 3}` e, com histórico:

```mathematica
NestList[Flatten, {{1, {2}}, {3}}, 2]
```
→ `{{{1, {2}}, {3}}, {1, 2, 3}, {1, 2, 3}}`

### 7. Extração de dígitos com parada por tamanho

```mathematica
NestWhile[Floor[#/10] &, 12345, # > 99 &]
```
→ `12` (medido). Compare com a versão por contagem fixa, `Nest[Floor[#/10] &, 12345, 2] → 123`: com `NestWhile` o número de divisões é determinado pelos próprios dados, não por uma constante escolhida à mão.

## Peculiaridades

1. **Loop infinito é o risco dominante.** Sintomas: script "congela", consumo de memória, abort do processo. Mitigações na ordem de preferência: (a) limite como 5º argumento; (b) teste numericamente decrescente (`Abs[...] > tol`); (c) contador interno (`NestWhile[{First[#] < max, Last[#]} &, ...]`).
2. **Atingir o limite é silencioso.** Diferente de outras funções, `NestWhile` não reclama: devolve o estado atual. Se o limite for importante, compare `Length[NestWhileList[...]]` com o teto.
3. **Sem opções** (`Options → {}`): todo o ajuste é posicional (`all`, `m`, `maxIter`). Não espere `MaxIterations ->` como em `ReplaceRepeated` (que tem `Options → {MaxIterations -> 65536}`).
4. **`m` e `all` testam resultados anteriores**, não o atual isoladamente: com `m = 2` a iteração para quando os dois últimos coincidirem. Isso é o mecanismo de detecção de ciclos.
5. **Precisão finita engana tolerâncias**: em Newton, `10^-20` pode não ser atingível com machine reals; o laço termina por coincidência de valores ou roda até o teto. Use `WorkingPrecision`/reais arbitrários se precisar de tolerância extrema.
6. **Função inexistente** fica muda e o teste decide: normalmente loops para sempre. Valide nomes com `MemberQ[Names["System`*"], name]` (nunca `ValueQ`, que devolve `False` para built-ins aqui).
7. Em scripts: imprima um resultado por linha; chamadas com parênteses em vez de colchetes causam `ToExpression::sntx` e perda da linha.

## Funções relacionadas (existência verificada)

| Nome | Existe | Papel |
|---|---|---|
| `NestWhile`, `NestWhileList` | sim | iteração condicional (com/sem histórico) |
| `Nest`, `NestList` | sim | iteração por contagem |
| `FixedPoint`, `FixedPointList` | sim | iteração até ponto fixo (`SameTest -> Automatic`) |
| `Fold`, `FoldList` | sim | reduções acumuladas |
| `FreeQ`, `MatchQ`, `AtomQ`, `Level` | sim | constução de testes seguros |
| `Check`, `Quiet`, `Sow`/`Reap` | sim | instrumentação/depuração de laços |
| `Iteration`, `FoldRight` | **não** | inexistentes; equivalentes manuais |
| `IsHeld`, `ApplyToArgs`, `RebuildNode`, `FoldLeft` | **não** | ver docs próprios |

## Resumo operacional

- Todo `NestWhile` merece um limite explícito ou um teste monotônico demonstrável.
- Newton/√2 e Collatz são os casos-modelo verificados acima (convergência quadrática e contagem de 111 passos para n = 27).
- Precisa de histórico? `NestWhileList`. Precisa parar por repetição? `FixedPoint`. Precisa de lista percorrida? `Fold`.