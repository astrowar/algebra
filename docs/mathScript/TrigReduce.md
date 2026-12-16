# TrigReduce — linearização de potências/produtos em múltiplos inteiros do ângulo

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/trig4.wls`, `wls_work/misc2.wls`, `wls_work/chk.wls`, `wls_work/err.wls`, `wls_work/vq4.wls`.

---

## O que faz

`TrigReduce[expr]` reescreve produtos e potências de funções trigonométricas como **soma de `Sin[k x]` e `Cos[k x]` com `k` inteiro**, isto é, elimina potências e produtos ("lineariza"). É o operador de *compactação*: pega `Sin[x]^3` e devolve `(3 Sin[x] - Sin[3 x])/4`; pega `Sin[x] Cos[y]` e devolve `(Sin[x-y] + Sin[x+y])/2`.

Uso típico: integração (transformar `Cos[x]^4` em soma de cossenos de múltiplos), cálculo de Fourier (coeficientes), e verificação de identidades.

É a operação inversa conceitual de `TrigExpand`; `TrigFactor` é o análogo fatorador. Os três estão comparados lado a lado na seção própria abaixo.

## Sintaxe e tipos

| Forma | Tipo do argumento | Retorno |
|---|---|---|
| `TrigReduce[expr]` | qualquer expressão | soma linearizada |
| `TrigReduce[expr, opts]` | opções válidas | idem, com aritmética modular dos coeficientes |
| `TrigReduce[]` | — | `TrigReduce::argx: TrigReduce called with 0 arguments; 1 argument is expected.` e devolve `TrigReduce[]` |
| `TrigReduce[e1, e2, e3]` | 3 args | `TrigReduce::nonopt: Options expected (instead of z) beyond position 1 in TrigReduce[x, y, z]. An option must be a rule or a list of rules.` |

Único da família trigonométrica que expõe opção documentada:

```mathematica
Options[TrigReduce]  (* -> *)  {Modulus -> 0}
Options[TrigExpand]   (* -> *) {}
Options[TrigFactor]   (* -> *) {}
Options[TrigToExp]    (* -> *) {}
Options[ExpToTrig]    (* -> *) {}
```

## Opções — `Options[]` + invalidos

### `Modulus` (padrão `0`)

Aritmética **modular aplicada aos coeficientes racionais** do resultado — não altera os ângulos. Verificações reais:

```mathematica
TrigReduce[Mod[2, 5] Sin[x], Modulus -> 5]      (* -> *)  2*Sin[x]
TrigReduce[Sin[x]^2 + Cos[x]^2, Modulus -> 7]   (* -> *)  1
TrigReduce[Sin[3 x], Modulus -> 5]              (* -> *)  Sin[3*x]
```

Interpretação correta: `TrigReduce` produz coeficientes racionais (ex.: `/4`, `/8`); sob `Modulus -> p` esses coeficientes são reduzidos em `Z_p`. Nos testes acima nada mudou porque os coeficientes já eram inteiros ou triviais. **Não use `Modulus` esperando simplificação angular** — ele nunca altera os argumentos de `Sin`/`Cos`.

Invalidos verificados:

| Chamada | Mensagem real | Resultado |
|---|---|---|
| `TrigReduce[]` | `TrigReduce::argx: TrigReduce called with 0 arguments; 1 argument is expected.` | `TrigReduce[]` |
| `TrigReduce[x, y, z]` | `TrigReduce::nonopt: Options expected (instead of z) beyond position 1 … An option must be a rule or a list of rules.` | expressão intacta |
| `TrigReduce[Sin[x], Foo -> 1]` | *(sem mensagem observada)* | `Sin[x]` — opção desconhecida silenciada |

Compare com `TrigExpand[Sin[x], Foo -> 1]`, que **sim** emite `TrigExpand::optx: Unknown option Foo …` e devolve a expressão intacta, e com `TrigFactor[Sin[x], Modulus -> 5]`, que emite `TrigFactor::argx`. Três comportamentos diferentes para "opção errada" — vale registrar em wrappers.

## Exemplos verificados (executados)

### 1 — Arco-duplo implícito (potência par)

```mathematica
TrigReduce[Cos[x]^2 - Sin[x]^2]
```

**Saída:** `Cos[2*x]`

### 2 — Potência ímpar (fórmula clássica de linearização)

```mathematica
TrigReduce[Sin[x]^3]
```

**Saída:** `(3*Sin[x] - Sin[3*x])/4`

Idêntico ao resultado de `TrigReduce[TrigExpand[Sin[x]^3]]` (verificado: `===` → `True`).

### 3 — Quarto poder (caso de integração)

```mathematica
TrigReduce[Cos[x]^4]
```

**Saída:** `(3 + 4*Cos[2*x] + Cos[4*x])/8`

Forma prontamente integrável: cada termo tem antiderivada elementar.

### 4 — Produto de dois ângulos distintos

```mathematica
TrigReduce[Sin[x] Cos[y]]
```

**Saída:** `(Sin[x - y] + Sin[x + y])/2`

Note que `TrigReduce` cria diferença `x-y` mesmo quando a entrada só continha `x` e `y` separadamente — ela *não* expande, ela combina.

### 5 — Produto triple

```mathematica
TrigReduce[Sin[x] Sin[y] Sin[z]]
```

**Saída:** `(-Sin[x - y - z] + Sin[x + y - z] + Sin[x - y + z] - Sin[x + y + z])/4`

### 6 — Misto `Sin^2 Cos^3`

```mathematica
TrigReduce[Sin[x]^2 Cos[x]^3]
```

**Saída:** `(2*Cos[x] - Cos[3*x] - Cos[5*x])/16`

Os múltiplos aparecem em `1, 3, 5` (soma das potências 2+3 = 5, parity preservada). Útil para detectar harmonicos.

### 7 — Cubo de soma

```mathematica
TrigReduce[(Cos[x] + Sin[x])^3]
```

**Saída:** `(3*Cos[x] - Cos[3*x] + 3*Sin[x] + Sin[3*x])/2`

Confronto: `TrigFactor` do mesmo dá `2*Sqrt[2]*Sin[Pi/4 + x]^3` (mais curto, mas com radicais); `TrigExpand` dá 6 termos.

### 8 — Tangente e cosecante ao quadrado

```mathematica
{TrigReduce[Tan[x]^2], TrigReduce[Csc[x]^2]}
```

**Saídas:** `(1 - Cos[2*x])/(1 + Cos[2*x])` e `-2/(-1 + Cos[2*x])`

Aqui a linearização **não remove** a dependência nonlinear: as funções `Tan`/`Csc` geram frações em `Cos[2x]`. Se precisar de forma polinomial, combine `TrigToExp` ou `Together`.

### 9 — Hiperbólicas (identidade fundamental)

```mathematica
TrigReduce[Cosh[x]^2 - Sinh[x]^2]
```

**Saída:** `1`

E `TrigReduce[Cosh[x] + Sinh[x]]` → `Cosh[x] + Sinh[x]` (inalterado): sem produto/potência não há nada a linearizar.

### 10 — Idempotência

```mathematica
TrigReduce[TrigReduce[Cos[x]^4]] === TrigReduce[Cos[x]^4]
```

**Saída:** `True`

## Comparação lado a lado: `TrigReduce` vs `TrigExpand` vs `TrigFactor`

Todas as saídas abaixo vieram de uma única execução (`wls_work/trig4.wls`), coluna por coluna:

| Expressão | `TrigReduce` | `TrigExpand` | `TrigFactor` |
|---|---|---|---|
| `Sin[x+y]^2` | `(1 - Cos[2*x + 2*y])/2` | `1/2 - (Cos[x]^2*Cos[y]^2)/2 + (Cos[y]^2*Sin[x]^2)/2 + 2*Cos[x]*Cos[y]*Sin[x]*Sin[y] + (Cos[x]^2*Sin[y]^2)/2 - (Sin[x]^2*Sin[y]^2)/2` | `Sin[x + y]^2` |
| `Cos[3 x]` | `Cos[3*x]` | `Cos[x]^3 - 3*Cos[x]*Sin[x]^2` | `Cos[x]*(-1 + 2*Cos[2*x])` |
| `Sin[x] Cos[y]` | `(Sin[x - y] + Sin[x + y])/2` | `Cos[y]*Sin[x]` | `Cos[y]*Sin[x]` |
| `(Cos[x] + Sin[x])^3` | `(3*Cos[x] - Cos[3*x] + 3*Sin[x] + Sin[3*x])/2` | `(3*Cos[x])/2 - Cos[x]^3/2 + (3*Sin[x])/2 + (3*Cos[x]^2*Sin[x])/2 + (3*Cos[x]*Sin[x]^2)/2 - Sin[x]^3/2` | `2*Sqrt[2]*Sin[Pi/4 + x]^3` |
| `Cos[x]^2 - Sin[x]^2` | `Cos[2*x]` | `Cos[x]^2 - Sin[x]^2` | `2*Sin[Pi/4 - x]*Sin[Pi/4 + x]` |
| `Sec[x]` | `Sec[x]` | `Sec[x]` | `Sec[x]` |
| `Tan[x]` | `Tan[x]` | `Tan[x]` | `Tan[x]` |
| `Sinh[x] + Cosh[x]` | `Sinh[x] + Cosh[x]` | `Sinh[x] + Cosh[x]` | `Sinh[x] + Cosh[x]` |
| `Sin[x]^3` | `(3*Sin[x] - Sin[3*x])/4` | `Sin[x]^3` | `Sin[x]^3` |

Heurística prática:

- **Integrar / somar série de Fourier** → `TrigReduce`.
- **Comparar duas formas / ver igualdade termo a termo** → `TrigExpand` (+ `Simplify`).
- **Detectar zeros, períodos, assíntotas** → `TrigFactor`.
- `Sec`, `Tan`, hiperbólicas puras: nenhuma das três age sozinha.

## Peculiaridades

1. **`TrigReduce` não expande**: se a entrada já está linear (`Cos[3x]`), devolve igual. Muita gente espera "simplificar"; `TrigReduce` ≠ `Simplify`.
2. **Denominadores potências de 2**: resultados vêm com `/4`, `/8`, `/16`. Isso é exato (inteiros/racionais), nunca aproximado — `N[TrigReduce[Cos[x]^4]]` continua numérico coerente.
3. **Múltiplos inteiros podem crescer muito** em produtos longos (`Sin^2 Cos^3` → até `Cos[5x]`); o custo cresce combinatorialmente.
4. **`Modulus` não toca ângulos** (seção de opções). Erro comum: assumir semântica "modular" sobre `Sin`.
5. **Opção desconhecida é silenciada** ao contrário de `TrigExpand` (que emite `::optx`) — verifique mensagens se seu wrapper depende de erro.
6. **Composição recomendada**: `TrigReduce[TrigExpand[e]]` == `TrigReduce[e]` nos casos testados; `TrigReduce` internamente normaliza antes de linearizar.

## Funções relacionadas (verificadas)

Executado em `wls_work/vq4.wls`:

```mathematica
ValueQ[TrigReduce]        (* -> *) False
ValueQ[TrigExpand]        (* -> *) False
ValueQ[TrigFactor]        (* -> *) False
ValueQ[TrigToExp]         (* -> *) False
ValueQ[ExpToTrig]         (* -> *) False
Context[TrigReduce]       (* -> *) "System`"
Names["System`Trig*"]     (* -> *) {Trig, TrigExpand, TrigFactor, TrigFactorList, Trigger, TrigReduce, TrigToExp}
```

Lição metodológica: `ValueQ` devolve `False` para **todas** as built-ins (não têm `DownValues`/`OwnValues`); ele só confirma definições do usuário (`(a = 1; ValueQ[a])` → `True`). Para existência use `Context[nome] === "System`"` ou `MemberQ[Names["System`Trig*"], "TrigReduce"]` (comparando **strings**).

Nomes inexistentes confirmados (`Context[...]` → `` Global` ``): `TrigSimplify`, `TrigExpandAll`, `SimplifyTrig`, `ExpToTrigAll`, `LinearizeTrig`, `TrigLinearize`.

Vizinhos verificados e úteis:

- `TrigFactorList[e]` → pares `{fator, expoente}`: `TrigFactorList[Cos[x]^2 - Sin[x]^2]` → `{{2, 1}, {Sin[Pi/4 + x], 1}, {Sin[Pi/4 - x], 1}}`.
- `TrigToExp[e]`, depois `Expand`, depois `TrigReduce` — rota alternativa para formas lineares.
- `Integrate[TrigReduce[Cos[x]^4], x]` → `(3*x)/8 + Sin[2*x]/4 + Sin[4*x]/32` (padrão usual de integração).
- `Refine[Sqrt[x^2], x > 0]` → `x` — ajuda a limpar radicais que `TrigFactor` às vezes introduz.
- `Series[TrigReduce[…], {x, 0, n}]` para aproximações harmônicas.

Arquivos relacionados: `TrigExpand.md`, `TrigFactor.md`, `TrigToExp.md`, `ExpToTrig.md`, `FunctionExpand.md`.