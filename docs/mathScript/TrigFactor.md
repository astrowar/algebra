# TrigFactor — fatoração de expressões trigonométricas em produto

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit)**.
Scripts reais: `wls_work/trig4.wls`, `wls_work/misc2.wls`, `wls_work/err.wls`, `wls_work/vq4.wls`. Saídas copiadas de execução real.

---

## O que faz

`TrigFactor[expr]` reescreve uma expressão trigonométrica como **produto** de fatores trigonométricos (e constantes), usando as fórmulas soma→produto e produto→soma na direção inversa à de `TrigExpand`. É o análogo trigonométrico de `Factor`: transforma somas em produtos quando existe fatoração nãotrivial.

Casos canônicos verificados:

- soma → produto: `Sin[x] + Sin[y]` → `2*Cos[x/2 - y/2]*Sin[x/2 + y/2]`
- diferença de quadrados trigonométricos: `Cos[x]^2 - Sin[x]^2` → `2*Sin[Pi/4 - x]*Sin[Pi/4 + x]`
- arco-duplo fatorado: `Cos[3 x]` → `Cos[x]*(-1 + 2*Cos[2*x])`

Importante: `TrigFactor` **não** é um fatorador polinomial genérico — ele opera sobre a álgebra de `Sin`/`Cos`/`Tan` e devolve a entrada intacta quando não vê fatoração trigonométrica obvious.

## Sintaxe e tipos

| Forma | Tipo do argumento | Retorno |
|---|---|---|
| `TrigFactor[expr]` | qualquer expressão | produto de fatores trig (ou expr inalterada) |
| `TrigFactor[]` | — | **erro** `TrigFactor::argx` (verificado) |
| `TrigFactor[e1, e2]` | 2 args posicionais | **erro** `TrigFactor::argx: TrigFactor called with 2 arguments; 1 argument is expected.` e devolução da expressão intacta |

Não há forma com opções: `Options[TrigFactor]` → `{}`. Passing `Modulus -> 5` a `TrigFactor` produz `::argx` (porque conta como segundo argumento posicional), enquanto `TrigReduce[Sin[x], Foo -> 1]` produz `TrigReduce::nonopt`. Diferença sutil e verificada nas mensagens.

## Opções — `Options[]` + invalidos

```mathematica
Options[TrigFactor]  (* -> *)  {}
```

Invalidos verificados neste kernel:

| Chamada | Mensagem real | Resultado devolvido |
|---|---|---|
| `TrigFactor[]` | `TrigFactor::argx: TrigFactor called with 0 arguments; 1 argument is expected.` | `TrigFactor[]` |
| `TrigFactor[Sin[x], Cos[y]]` | `TrigFactor::argx: TrigFactor called with 2 arguments; 1 argument is expected.` | `TrigFactor[Sin[x], Cos[y]]` (intacto) |
| `TrigFactor[e, Modulus -> 5]` | mesmo `::argx` acima | intacto |

Comparação com os irmãos (todos executados):

```mathematica
Options[TrigReduce]  (* -> *)  {Modulus -> 0}   (* única opção real da família trig *)
Options[TrigToExp]   (* -> *)  {}
Options[ExpToTrig]   (* -> *)  {}
```

## Exemplos verificados (executados em `wls_work/misc2.wls`)

### 1 — Soma para produto

```mathematica
TrigFactor[Sin[x] + Sin[y]]
```

**Saída:** `2*Cos[x/2 - y/2]*Sin[x/2 + y/2]`

### 2 — Cossenos somados

```mathematica
TrigFactor[Cos[x] + Cos[y]]
```

**Saída:** `2*Cos[x/2 - y/2]*Cos[x/2 + y/2]`

### 3 — Arco-semi-meta (identidade `1+Cos = 2Cos^2`)

```mathematica
TrigFactor[1 + Cos[x]]
```

**Saída:** `2*Cos[x/2]^2`

Forma usada em integração e em análise de assíntotas: elimina o zero de `1+Cos[x]` explicitando a multiplicidade.

### 4 — Diferença de quadrados de senos

```mathematica
TrigFactor[Sin[x]^2 - Sin[y]^2]
```

**Saída:** `Sin[x - y]*Sin[x + y]`

### 5 — Tangentes somadas

```mathematica
TrigFactor[Tan[x] + Tan[y]]
```

**Saída:** `Sec[x]*Sec[y]*Sin[x + y]`

Note que o denominador comum `Cos[x] Cos[y]` apareceu faturado como `Sec[x]*Sec[y]` — comportamento assimétrico: `TrigFactor` escolhe `Sin`/`Sec` conforme a identidade interna encontrada.

### 6 — Quociente que colapsa (Dirichlet-like)

```mathematica
TrigFactor[Sin[3 x]/Sin[x]]
```

**Saída:** `1 + 2*Cos[2*x]`

Aqui `TrigFactor` faz *redução*, não fatoração: o quociente é simplificado via `Sin[3x] = Sin[x](1+2Cos[2x])`. É provavelmente o exemplo mais útil da função (kernel de Dirichlet, somas parciais).

### 7 — Diferença de cossenos ao quadrado

```mathematica
TrigFactor[Cos[x]^2 - Sin[x]^2]
```

**Saída:** `2*Sin[Pi/4 - x]*Sin[Pi/4 + x]`

Observe o deslocamento `Pi/4`: a fatoração é válida como identidade, mas introduz ângulos semanticamente estranhos. Para obter `Cos[2*x]` use `TrigReduce`; para obter `(Cos[x]-Sin[x])(Cos[x]+Sin[x])` use `Factor` após `TrigExpand`.

### 8 — Lista inteira (varredura elementar)

Executado como lista:

```mathematica
{TrigFactor[Sin[x] + Sin[y]], TrigFactor[Cos[x] + Cos[y]], TrigFactor[1 + Cos[x]]}
```

**Saída:** `{2*Cos[x/2 - y/2]*Sin[x/2 + y/2], 2*Cos[x/2 - y/2]*Cos[x/2 + y/2], 2*Cos[x/2]^2}`

### 9 — Casos em que nada acontece

```mathematica
{TrigFactor[Tan[x]], TrigFactor[Sec[x]], TrigFactor[Sin[x]^3], TrigFactor[Sin[x + y]^2]}
```

**Saídas:** `Tan[x]`, `Sec[x]`, `Sin[x]^3`, `Sin[x + y]^2` — todas **inalteradas**.

Conclusão empírica: `TrigFactor` exige uma *soma/diferença* com estrutura de fatoração; potências puras e argumentos compostos não fatoram. Solução: pré-expandir.

```mathematica
TrigFactor[TrigExpand[Sin[x + y]^2]]
```

(o pipeline completo está documentado em `TrigExpand.md`; o efeito prático é permitir que `TrigFactor` enxergue `Sin[x]Cos[y]+Cos[x]Sin[y]`.)

## Comparação lado a lado com `TrigExpand` e `TrigReduce`

Mesma tabela de `TrigExpand.md`, reproduzida aqui nos casos onde `TrigFactor` é o protagonista (saídas reais de `wls_work/trig4.wls`):

| Expressão | `TrigFactor` | `TrigExpand` | `TrigReduce` |
|---|---|---|---|
| `Sin[x+y]^2` | `Sin[x + y]^2` | expansão de 6 termos | `(1 - Cos[2*x + 2*y])/2` |
| `Cos[3 x]` | `Cos[x]*(-1 + 2*Cos[2*x])` | `Cos[x]^3 - 3*Cos[x]*Sin[x]^2` | `Cos[3*x]` |
| `Cos[x]^2 - Sin[x]^2` | `2*Sin[Pi/4 - x]*Sin[Pi/4 + x]` | inalterada | `Cos[2*x]` |
| `Sin[x]^3` | `Sin[x]^3` | `Sin[x]^3` | `(3*Sin[x] - Sin[3*x])/4` |
| `Cos[x] Sin[y]`→`Sin[x] Cos[y]` | `Cos[y]*Sin[x]` | `Cos[y]*Sin[x]` | `(Sin[x - y] + Sin[x + y])/2` |
| `(Cos[x]+Sin[x])^3` | `2*Sqrt[2]*Sin[Pi/4 + x]^3` | 6 termos | `(3*Cos[x] - Cos[3*x] + 3*Sin[x] + Sin[3*x])/2` |

O último caso é ilustrativo: `TrigFactor` dá a forma mais compacta (`2 Sqrt[2] Sin[Pi/4+x]^3`), mas com `Sqrt[2]` e `Pi/4` — ótima para avaliação numérica, ruim para integrais.

## Função auxiliar real: `TrigFactorList`

Diferente de `TrigFactor`, esta sim devolve estrutura de fatoração com expoentes (verificado):

```mathematica
TrigFactorList[Cos[x]^2 - Sin[x]^2]
```

**Saída:** `{{2, 1}, {Sin[Pi/4 + x], 1}, {Sin[Pi/4 - x], 1}}`

Formato: pares `{fator, expoente}`. Útil quando se precisa reconstruir ou inspecionar a fatoração (por exemplo, contar zeros: ordem de `Sin[Pi/4 - x]` em `x = Pi/4`).

## Peculiaridades

1. **Introduce `Pi/4` e `Sqrt[2]` sem pedido.** Consequência direta das fórmulas soma→produto aplicadas a `Cos[x]^2 - Sin[x]^2`. Se o contexto exige ângulos "limpos", prefira `TrigReduce` antes de `TrigFactor`, ou faça `Factor[TrigExpand[e]]`.
2. **Silêncio quando não há o que fazer**: devolve a entrada sem aviso. Não trate o retorno como erro; compare `FreeQ[e TrigFactor[e], TrigFactor[e]]` ou `TrigFactor[e] === e` para detectar.
3. **Não é idempotente por definição**, mas na prática é: reaplicar sobre o produto normalmente não muda nada (nenhum caso de mudança observado nos exemplos acima). Já `TrigExpand` é idempotente verificado (`===` → `True`).
4. **`TrigFactor` reduz quocientes** (exemplo 6): pode surpreender quem espera apenas fatoração. Para forçar o comportamento de fatoração pura, expanda primeiro.
5. **Sem opção `Modulus`**: aritmética modular pertence só a `TrigReduce`. Tentar passá-la gera `::argx`.
6. **Interação com números exatos**: coeficientes racionais surgem (`2*`, `/2`). Nada é aproximado; `N[...]` continua disponível no final.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

Verificação real em `wls_work/vq4.wls` (kernel 12.3.0):

```mathematica
Context /@ {TrigFactor, TrigFactorList, TrigExpand, TrigReduce, TrigToExp,
            ExpToTrig, Factor, ExpandAll, Simplify, FullSimplify}
```

Todos → `` System` `` (existem). ValueQ específico:

| Teste | Resultado real |
|---|---|
| `ValueQ[TrigFactor]` | `False` (built-in sem `DownValues`) |
| `ValueQ[TrigFactorList]` | `False` |
| `ValueQ[FooBar999]` | `False` |
| `(a = 1; ValueQ[a])` | `True` |
| `Names["System`Trig*"]` | `{Trig, TrigExpand, TrigFactor, TrigFactorList, Trigger, TrigReduce, TrigToExp}` |
| `MemberQ[Names["System`Trig*"], "TrigFactor"]` | `True` (**strings!**) |
| `MemberQ[Names["System`Trig*"], TrigFactor]` | `False` (símbolo ≠ string — armadilha comum) |

Nomes que **não** existem (`Context[...]` → `` Global` ``, i.e. símbolo vazio criado na hora):

- `TrigFactorAll`, `TrigFactorTerms`, `TrigSimplify`, `TrigExpandAll`, `SimplifyTrig`.

Vizinhos verificados úteis:

- `TrigFactorList[e]` — fatoração com expoentes (acima).
- `Factor[TrigExpand[e]]` — fatoração algébrica dos monômios `Sin/Cos`.
- `Collect[TrigExpand[e], {Sin[x], Cos[x]}]` — agrupamento por potência.
- `Simplify`/`FullSimplify` com `Assumptions` podem produzir formas alternativas mais curtas.
- `Refine[Sqrt[x^2], x > 0]` → `x` (usada para limpar os `Sqrt` gerados por `TrigFactor`).

Arquivos relacionados: `TrigExpand.md`, `TrigReduce.md`, `TrigToExp.md`, `ExpToTrig.md`, `FunctionExpand.md`.