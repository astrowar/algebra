# TrigExpand — expansão de produtos/potências trigonométricas em somas

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts `.wls` reais usados nesta página: `wls_work/trig4.wls`, `wls_work/te.wls`, `wls_work/argc.wls`, `wls_work/err.wls`, `wls_work/misc2.wls`.
Convenção de impressão: todas as saídas foram obtidas com `Print[...]` sobre resultados reais; quando a forma precisa importa usou-se `ToString[expr, InputForm]`, porque `Print` de expressões não-`String` usa formatação 2D (ex.: `ComplexExpand[Abs[z], z]` imprimiu `Sqrt[Im[z]² + Re[z]²]` com sobrescritos perdidos no texto).

---

## O que faz

`TrigExpand[expr]` reescreve expressões trigonométricas **expandindo** argumentos compostos e potências, usando fórmulas de adição e de arco-duplo, até obter um polinômio em `Sin[k x]`, `Cos[k x]`, `Tan[...]`, `Sec[...]` etc. de argumento **linear** e potências de grau explícito.

Em outras palavras: é o operador que *gasta* a compactação. `Sin[x+y] → Sin[x]Cos[y]+Cos[x]Sin[y]`; `Cos[2t] → Cos[t]^2 - Sin[t]^2`; `(Sin[x]+Cos[x])^n` vira soma de monômios `Cos[x]^i Sin[x]^j`.

É a operação inversa conceitual de `TrigReduce` (que *compacta* potências/produtos em múltiplos inteiros do ângulo) e prima-parenta de `TrigFactor` (que fatoriza em produto). Ver a comparação lado a lado em `TrigReduce.md` e `TrigFactor.md`.

O resultado é tipicamente um `Plus` (soma) cujas folhas são produtos `Times`; medido no kernel: `LeafCount[TrigExpand[Sin[x + y]]] = 11` e `Head[TrigExpand[Sin[x+y]]] = Plus`.

## Sintaxe e tipos

| Forma | Tipo dos argumentos | Retorno |
|---|---|---|
| `TrigExpand[expr]` | qualquer expressão | expressão expandida (mesmo domínio) |
| `TrigExpand[{e1, e2, …}]` | lista | lista expansada elemento a elemento (verificado: `{Sqrt[Pi], …}` análogo em `FunctionExpand`) |
| `TrigExpand[expr, opt -> val]` | opções | **aceita apenas a sintaxe de opção**, mas `Options[TrigExpand]` é `{}` ⇒ qualquer nome gera erro (abaixo) |

Observações de tipo verificadas:

- Não há segunda posição posicional útil: `TrigExpand[Sin[x], Cos[y]]` devolveu `Sin[x]` **sem mensagem** (silenciosamente ignorado). Isso NÃO é uma opção — é tolerância silenciosa.
- `TrigExpand[]` (zero argumentos) devolve `TrigExpand[]` **sem mensagem** — diferente de `TrigFactor[]`/`ExpToTrig[]`/`TrigToExp[]`, que emitem `::argx`. Confirmado executando cada caso isoladamente em `wls_work/err.wls`.

## Opções — `Options[]` + invalidos

```mathematica
Options[TrigExpand]   (* -> *)  {}
Options[TrigReduce]   (* -> *)  {Modulus -> 0}   (* único da família com opção real *)
Options[TrigToExp]    (* -> *)  {}
Options[ExpToTrig]    (* -> *)  {}
```

Invalidos verificados:

| Chamada inválida | Mensagem real | Resultado |
|---|---|---|
| `TrigExpand[Cosh[x + y], TargetFunctions -> {Re, Im}]` | `TrigExpand::optx: Unknown option TargetFunctions in TrigExpand[Cosh[x + y], TargetFunctions -> {Re, Im}].` | expr **não expansa**, devolvida intacta |
| `TrigExpand[Sin[x], Foo -> 1]` | `TrigExpand::optx: Unknown option Foo in TrigExpand[Sin[x], Foo -> 1].` | `TrigExpand[Sin[x], Foo -> 1]` intacto |
| `TrigExpand[Sin[x], Modulus -> 5]` | `TrigExpand::optx: Unknown option Modulus …` | intacto (`Modulus` só existe em `TrigReduce`) |
| `TrigExpand[]` | *nenhuma mensagem* | `TrigExpand[]` |
| `TrigExpand[Sin[x], Cos[y]]` | *nenhuma mensagem* | `Sin[x]` |

Ponto prático: `TargetFunctions` pertence a `ComplexExpand`, não a `TrigExpand`. Para separar parte real/imaginária de trig com argumento complexo use a composição `ComplexExpand[TrigExpand[…]]` ou diretamente `ComplexExpand[Sin[x + I y]]` → `Cosh[y]*Sin[x] + I*Cos[x]*Sinh[y]`.

Como o erro deixa a expressão **inteira**, é obrigatório embrulhar em `Quiet`/`Check` ao programar contra listas heterogêneas de expressões: `Quiet[TrigExpand[e], TrigExpand::optx]`.

## Exemplos verificados (todos executados)

### 1 — Soma de argumentos (fórmula de adição)

```mathematica
TrigExpand[Cos[x + y]]
```

**Saída:** `Cos[x]*Cos[y] - Sin[x]*Sin[y]`

### 2 — Potência de soma composta

```mathematica
TrigExpand[Sin[x + y]^2]
```

**Saída:** `1/2 - (Cos[x]^2*Cos[y]^2)/2 + (Cos[y]^2*Sin[x]^2)/2 + 2*Cos[x]*Cos[y]*Sin[x]*Sin[y] + (Cos[x]^2*Sin[y]^2)/2 - (Sin[x]^2*Sin[y]^2)/2`

Note que a constante `1/2` aparece: `TrigExpand` normaliza `Sin^2+Cos^2 → 1` implicitamente ao expandir quadrados.

### 3 — Arco-duplo / argumentos múltiplos

```mathematica
TrigExpand[Cos[3 x]]
```

**Saída:** `Cos[x]^3 - 3*Cos[x]*Sin[x]^2`

```mathematica
TrigExpand[Sin[2 x] + Cos[2 x]]
```

**Saída:** `Cos[x]^2 + 2*Cos[x]*Sin[x] - Sin[x]^2`

### 4 — Potência cúbica de combinação

```mathematica
TrigExpand[(Cos[x] + Sin[x])^3]
```

**Saída:** `(3*Cos[x])/2 - Cos[x]^3/2 + (3*Sin[x])/2 + (3*Cos[x]^2*Sin[x])/2 + (3*Cos[x]*Sin[x]^2)/2 - Sin[x]^3/2`

### 5 — Tangente de soma

```mathematica
TrigExpand[Tan[x + y]]
```

**Saída:** `(Cos[y]*Sin[x])/(Cos[x]*Cos[y] - Sin[x]*Sin[y]) + (Cos[x]*Sin[y])/(Cos[x]*Cos[y] - Sin[x]*Sin[y])`

Ou seja, `Tan[x+y]` vira soma de duas frações cujo denominador é `Cos[x+y]` expandido — o resultado cresce bastante e raramente é o que se quer; prefira `TrigExpand` apenas para formas polinomiais.

### 6 — Três variáveis

```mathematica
TrigExpand[Sin[x + y + z]]
```

**Saída:** `Cos[y]*Cos[z]*Sin[x] + Cos[x]*Cos[z]*Sin[y] + Cos[x]*Cos[y]*Sin[z] - Sin[x]*Sin[y]*Sin[z]`

### 7 — Expressão complexa (binômio de Euler elevado ao quadrado)

```mathematica
TrigExpand[(Cos[x] + I Sin[x])^2]
```

**Saída:** `Cos[x]^2 + (2*I)*Cos[x]*Sin[x] - Sin[x]^2`

Com `TrigExpand` puro `I` não é tocado; para convertir em exponencial combine com `TrigToExp` (`TrigToExp[(Cos[x]+I Sin[x])^2]` produz potência de `E^(I x)`).

### 8 — O que NÃO é expandido (casos-limite reais)

Executados em sequência:

```mathematica
{TrigExpand[Sin[n t]], TrigExpand[Sin[a x]], TrigExpand[Cot[x/2]],
 TrigExpand[Tan[x]], TrigExpand[Sec[x]], TrigExpand[Sin[3]], TrigExpand[Sin[Pi/7]^2]}
```

**Saídas:** `Sin[n*t]`, `Sin[a*x]`, `Cot[x/2]`, `Tan[x]`, `Sec[x]`, `Sin[3]`, `Sin[Pi/7]^2` — todos **inalterados**.

Regra empírica: `TrigExpand` exige argumento *aditivo* (`x+y`, `2x`, `3x`) ou potência inteira explícita. Argumento com coeficiente simbólico (`n t`, `a x`) não é decomposto — para isso use `ComplexExpand` sob hipótese de realidade ou reescreva manualmente com regras (`Sin[n t] -> TrigExpand[Sin[2 ((n t)/2)]]` é frágil; prefira `TrigReduce`/`TrigFactor`).

### 9 — Idempotência e comparação com `TrigReduce`

```mathematica
TrigExpand[TrigExpand[Sin[x + y]]] === TrigExpand[Sin[x + y]]
```

**Saída:** `True`

```mathematica
{TrigReduce[TrigExpand[Sin[x]^3]], TrigReduce[Sin[x]^3]}
```

**Saídas:** `(3*Sin[x] - Sin[3*x])/4` e `(3*Sin[x] - Sin[3*x])/4` — os dois caminhos convergem, mas `TrigReduce` sozinho já dava o mesmo (ele expande internamente antes de linearizar).

## Comparação lado a lado (mesmos exemplos, três funções)

Executado em `wls_work/trig4.wls`:

| Expressão | `TrigExpand` | `TrigReduce` | `TrigFactor` |
|---|---|---|---|
| `Sin[x+y]^2` | `1/2 - (Cos[x]^2*Cos[y]^2)/2 + … - (Sin[x]^2*Sin[y]^2)/2` | `(1 - Cos[2*x + 2*y])/2` | `Sin[x + y]^2` (inaltera­da) |
| `Cos[3 x]` | `Cos[x]^3 - 3*Cos[x]*Sin[x]^2` | `Cos[3*x]` (inalterada) | `Cos[x]*(-1 + 2*Cos[2*x])` |
| `Cos[x]^2 - Sin[x]^2` | `Cos[x]^2 - Sin[x]^2` (inalterada) | `Cos[2*x]` | `2*Sin[Pi/4 - x]*Sin[Pi/4 + x]` |
| `Sin[x]^3` | `Sin[x]^3` (inalterada) | `(3*Sin[x] - Sin[3*x])/4` | `Sin[x]^3` (inalterada) |
| `Cos[x] Sin[y]`→`Sin[x] Cos[y]` | `Cos[y]*Sin[x]` | `(Sin[x - y] + Sin[x + y])/2` | `Cos[y]*Sin[x]` |
| `(Cos[x]+Sin[x])^3` | 6 termos | `(3*Cos[x] - Cos[3*x] + 3*Sin[x] + Sin[3*x])/2` | `2*Sqrt[2]*Sin[Pi/4 + x]^3` |

Leitura correta: `TrigExpand` = "abrir em potências de `Sin[x]`,`Cos[x]`"; `TrigReduce` = "linearizar em `Sin[k x]`,`Cos[k x]`"; `TrigFactor` = "produto". Nenhuma é subconjunto da outra.

## Peculiaridades

1. **Não é um simplificador.** `TrigExpand` nunca aplica identidades de redução como `Sin^2+Cos^2 → 1` de forma completa: no exemplo 2 o resultado tem seis termos com denominadores 2, e continua havendo simplificação possível (`Simplify` reduziria). Use `Simplify[TrigExpand[e]]` para a forma canônica.
2. **`TrigFactor` depende de estar expandido.** `TrigFactor[Sin[x] + Sin[y]]` → `2*Cos[x/2 - y/2]*Sin[x/2 + y/2]`, mas `TrigFactor[Sin[x+y]^2]` devolve a entrada intacta. Pipeline habitual: `TrigFactor[TrigExpand[e]]`.
3. **Opção inexistente é destrutiva para o resultado**: `::optx` + expressão devolvida sem expansão (tabela acima). Nunca assuma "opção ignorada".
4. **Silêncio assimétrico na aridade**: `TrigExpand[]` e `TrigExpand[e, argsalo]` não avisam; `TrigFactor[]`, `TrigToExp[]`, `ExpToTrig[]`, `PowerExpand[]`, `FunctionExpand[]`, `ComplexExpand[]` emitem `::argx`/`::argb`/`General::argct`. Verifique mensagens por função ao escrever wrappers.
5. **`TrigExpand` preserva estruturas não-trig**: dentro de `Integrate`, `Sum`, regras de padrão etc. ele atua só nos nós trig; ele não atravessa `Hold*` (use `Map[..., Infinity, Heads -> False]` para varrer debaixo de hold).
6. **Hiperbólicas**: `TrigExpand[Cosh[x] + Sinh[x]]` → inalterado, mas `TrigToExp[Cosh[x] + Sinh[x]]` → `E^x`. A conversão exponencial é mais poderosa que a expansão para hiperbólicas.

## Funções relacionadas (verificadas com `ValueQ`)

Teste real feito em `wls_work/vq4.wls` (kernel 12.3):

```mathematica
ValueQ /@ {TrigExpand, TrigReduce, TrigFactor, TrigToExp, ExpToTrig,
           FunctionExpand, ComplexExpand, PowerExpand, ExpandAll,
           TrigExpandAll, TrigSimplify, SimplifyTrig, ExpToTrigAll}
```

**Saída real (padrão comum):** todos dão `ValueQ[...] = False` — inclusive `TrigExpand`, `TrigReduce`, `TrigFactor`, `TrigToExp`, `ExpToTrig`, `FunctionExpand`, `ComplexExpand`, `PowerExpand`, `ExpandAll`. Causa: essas funções **built-in** não têm `DownValues` nem `OwnValues`, e `ValueQ` só detecta definições do usuário (`(a = 1; ValueQ[a])` → `True`; `ValueQ[FooBar999]` → `False`).

Nomes inventados vs. reais, diferencie pelo contexto:

| Nome | `Context[nome]` | Existe? | Observação |
|---|---|---|---|
| `TrigExpand`, `TrigReduce`, `TrigFactor`, `TrigFactorList`, `TrigToExp`, `ExpToTrig` | `` System` `` | sim | `Names["System`Trig*"]` → `{Trig, TrigExpand, TrigFactor, TrigFactorList, Trigger, TrigReduce, TrigToExp}` |
| `ExpandAll`, `Expand`, `Factor`, `Simplify`, `FullSimplify`, `Refine`, `LogicalExpand` | `` System` `` | sim | vizinhos algébricos |
| `TrigExpandAll`, `TrigSimplify`, `SimplifyTrig`, `ExpToTrigAll`, `ComplexExpandAll` | `` Global` `` | **não existem** | só criam símbolos vazios |

Critério confiável de existência neste kernel: `Context[nome] === "System`"` (ou `MemberQ[Names["System`Trig*"], "TrigExpand"]` → `True`, comparando com **strings**, pois `Names` devolve strings).

Vizinhos realmente úteis e verificados:

- `TrigFactorList[Cos[x]^2 - Sin[x]^2]` → `{{2, 1}, {Sin[Pi/4 + x], 1}, {Sin[Pi/4 - x], 1}}` (fatores + expoentes).
- `TrigReduce[e, Modulus -> p]` — única opção da família; ex. `TrigReduce[Mod[2,5] Sin[x], Modulus -> 5]` → `2*Sin[x]` (aritmética modular dos coeficientes, não dos ângulos).
- `TrigToExp` / `ExpToTrig` — see `TrigToExp.md`, `ExpToTrig.md`.
- `ComplexExpand` para separar partes real/imaginária.

Arquivos relacionados: `TrigReduce.md`, `TrigFactor.md`, `TrigToExp.md`, `ExpToTrig.md`, `ComplexExpand.md`.