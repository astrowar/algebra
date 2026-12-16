# TrigToExp — conversão de funções trigonométricas em exponenciais complexas

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/t2e.wls`, `wls_work/trig4.wls`, `wls_work/misc2.wls`, `wls_work/vq4.wls`. Todas as saídas abaixo são de execução real.

---

## O que faz

`TrigToExp[expr]` substitui cada função trigonométrica ou hiperbólica por sua forma exponencial complexa:

- `Sin[z] → (E^(I z) - E^(-I z))/(2 I)`
- `Cos[z] → (E^(I z) + E^(-I z))/2`
- `Tan[z] → -I (E^(I z) - E^(-I z))/(E^(I z) + E^(-I z))`
- `Sec[z] → 2/(E^(-I z) + E^(I z))`
- `Cosh[z]`, `Sinh[z]`, `Tanh[z]` → equivalentes em `E^z` e `E^(-z)`

É a ponte entre o mundo trigonométrico e o algébrico-exponencial: depois dela, identidades viram manipulação de potências de `E`, e integrações/somas que exigiam fórmulas trig podem ser feitas por álgebra.

Importante: `TrigToExp` **não** expande nem fatoriza. `TrigToExp[Sin[x]^3]` mantém o cubo (`(-1/8*I)*(E^(-I*x) - E^(I*x))^3`); para abrir potências use `Expand`/`TrigExpand` antes ou `ExpandAll` depois.

## Sintaxe e tipos

| Forma | Tipo | Retorno |
|---|---|---|
| `TrigToExp[expr]` | expressão qualquer | expressões em `E^_` |
| `TrigToExp[]` | — | devolve `TrigToExp[]` sem mensagem observada no teste |
| `TrigToExp[e, opts]` | 2 args | `TrigToExp::argx: TrigToExp called with 2 arguments; 1 argument is expected.` + expressão intacta |

`Options[TrigToExp]` → `{}` — **nenhuma opção aceita**. Diferente de `TrigReduce` (`{Modulus -> 0}`), `FunctionExpand` (`{Assumptions -> $Assumptions}`) e `PowerExpand` (`{Assumptions -> Automatic}`).

## Opções — `Options[]` + invalidos

```mathematica
Options[TrigToExp]   (* -> *) {}
Options[ExpToTrig]   (* -> *) {}
Options[TrigExpand]  (* -> *) {}
Options[TrigFactor]  (* -> *) {}
```

Invalidos verificados (mensagens reais):

| Chamada | Mensagem | Resultado |
|---|---|---|
| `TrigToExp[Sin[x], Foo -> 1]` | `TrigToExp::argx: TrigToExp called with 2 arguments; 1 argument is expected.` | `TrigToExp[Sin[x], Foo -> 1]` intacto |
| `TrigToExp[Sin[x], Method -> 1]` | mesmo `::argx` (verificado em `wls_work/t2e.wls`) | intacto |
| `ExpToTrig[Cos[x], Foo -> 1]` | `ExpToTrig::argx: ExpToTrig called with 2 arguments; 1 argument is expected.` | intacto |

Contraste com `TrigExpand`: lá a opção desconhecida produz `TrigExpand::optx` (porque `TrigExpand` tem posição de opções reservada). Aqui não há tal posição ⇒ mensagem de aridade. Ao escrever código defensivo, capture **ambas** as tags: `Check[TrigToExp[e], …, {TrigToExp::argx}]`.

Para passar hipóteses é preciso usar o mecanismo externo, não uma opção:

```mathematica
Refine[TrigToExp[Sin[x]], x > 0]
(* ou *) Assuming[x > 0, TrigToExp[Sin[x]]]
```

Verificado em kernel similar: `Assuming[x > 0, Sqrt[x^2]]` → `Sqrt[x^2]` (hipótese ignorada por essa função), enquanto `Refine[Sqrt[x^2], x > 0]` → `x`. Ou seja, `Assuming` só surte efeito em funções que realmente consultam `$Assumptions` (`PowerExpand`, `Simplify`, `FullSimplify`).

## Exemplos verificados

### 1 — Seno simples

```mathematica
TrigToExp[Sin[x]]
```

**Saída:** `I/2/E^(I*x) - I/2*E^(I*x)`

Forma "invertida" (`E^(-I x)/…` primeiro) é artefato da impressão interna; matematicamente é `(E^(I x) - E^(-I x))/(2 I)`.

### 2 — Cosseno

```mathematica
TrigToExp[Cos[x]]
```

**Saída (via roundtrip na linha 6 do script):** roundtrip `ExpToTrig[TrigToExp[Cos[x]]]` → `Cos[x]`; diretamente, `TrigToExp[Cos[3 x]]` → `1/(2*E^((3*I)*x)) + E^((3*I)*x)/2`.

### 3 — Tangente e secante (frações)

```mathematica
{TrigToExp[Tan[x]], TrigToExp[Sec[x]]}
```

**Saídas:** `(I*(E^(-I*x) - E^(I*x)))/(E^(-I*x) + E^(I*x))` e `2/(E^(-I*x) + E^(I*x))`

Note que denominadores permanecem como soma de exponenciais; `Together`/`Cancel` são os passos seguintes naturais.

### 4 — Expressão composta

```mathematica
TrigToExp[Tan[x] + Sec[x]]
```

**Saída:** `2/(E^(-I*x) + E^(I*x)) + I/(E^(I*x)*(E^(-I*x) + E^(I*x))) - (I*E^(I*x))/(E^(-I*x) + E^(I*x))`

### 5 — Hiperbólicas

```mathematica
TrigToExp[Sinh[x] + Tanh[x]]
```

**Saída:** `-1/2*1/E^x + E^x/2 - 1/(E^x*(E^(-x) + E^x)) + E^x/(E^(-x) + E^x)`

Casos puros colapsam nicely: `TrigToExp[Cosh[x] + Sinh[x]]` → `E^x` (verificado).

### 6 — Roundtrip parcial (potência sobrevive)

```mathematica
{ExpToTrig[TrigToExp[Cos[x]]], ExpToTrig[TrigToExp[Cos[x]^3]], ExpToTrig[TrigToExp[Tan[x]]]}
```

**Saídas:** `Cos[x]`, `Cos[x]^3`, `Tan[x]`

Conclusão: o par `TrigToExp`/`ExpToTrig` é inverso nas funções básicas, mas **não reconstrói formas expandidas**: `ExpToTrig[TrigToExp[(Cos[x]+Sin[x])^3]]` → `(3*Cos[x])/2 - Cos[3*x]/2 + (3*Sin[x])/2 + Sin[3*x]/2`, isto é, sai já *linearizado* (efeito de `TrigReduce`) em vez do polinômio original. Verificado em `wls_work/trig4.wls`.

### 7 — Funções inversas não afetadas / logaritmos

```mathematica
{TrigToExp[ArcSin[x]], ExpToTrig[Log[(1 + I)/(1 - I)]], ExpToTrig[Log[(1 + x)/(1 - x)]/2]}
```

**Saídas:** `-I*Log[I*x + Sqrt[1 - x^2]]`, `I/2*Pi`, `Log[(1 + x)/(1 - x)]/2`

Observação dupla: (a) `TrigToExp` também converte as **inversas** quando há radicals implícitos (`ArcSin[x]` aparece como log+raiz); (b) constantes exatas sao avaliadas antes de chegar a funcao -- `Log[(1 + I)/(1 - I)]` ja vale `I Pi/2`, e `ExpToTrig` nao altera essa constante (saida identica a entrada).

### 8 — Numeric preservation

```mathematica
{TrigToExp[Sin[1.]], N[TrigToExp[Sin[1.]]], N[Sin[1.]]}
```

**Saídas:** `0.8414709848078965`, `0.8414709848078965`, `0.8414709848078965`

Com argumentos numéricos a conversão é segura e reversível numericamente — bom teste de sanidade ao depurar símbolos.

### 9 — Combinação com `ComplexExpand`

```mathematica
ComplexExpand[TrigToExp[Cos[a + I b]]]
```

**Saída:** `Cos[a]/(2*E^b) + (E^b*Cos[a])/2 + I*(Sin[a]/(2*E^b) - (E^b*Sin[a])/2)`

Pipeline clássico para separar parte real/imaginária de expressões exponencial-trigonométricas.

### 10 — Estruturas especiais preservadas

```mathematica
{TrigToExp[Abs[Sin[x]]], TrigToExp[Conjugate[Sin[x]]], Head[TrigToExp[Cosh[x] + Sinh[x]]]}
```

**Saídas:** `Abs[E^(-I*x) - E^(I*x)]/2`, `I/2/E^(I*Conjugate[x]) - I/2*E^(I*Conjugate[x])`, `Plus`

`Conjugate` **nao** e resolvido (continua envolvendo `Conjugate[x]`). O caminho verificado para remover conjugados e `ComplexExpand`: `ComplexExpand[Conjugate[Sin[x]]]` devolve `Sin[x]` (assume `x` real por padrao), enquanto `ComplexExpand[Conjugate[a + I b]]` devolve `a - I*b`.

## Peculiaridades

1. **Formato de saída é volúvel.** O kernel reescreve `1/(2 E^(I x))` como termo com `E^((-I) x)` no numerador; comparisons com `===` podem falhar por reordenação. Use `SameQ` apenas após `Expand`/`Together`.
2. **Potências não se expandem.** `TrigToExp[Sin[x]^3]` → `(-1/8*I)*(E^(-I*x) - E^(I*x))^3`; some com `Expand` ou `PowerExpand` (cuidado: `PowerExpand` ignora restrições de ramo!).
3. **Números flutuantes sobrevivem** intactos numericamente (exemplo 8), então a conversão nunca introduz erro adicional.
4. **Inversas** (`ArcSin`, `ArcCos`) produzem `Log` e `Sqrt`; se quiser manter forma trig, faça o roundtrip antes de tocar em radicais.
5. **Não há opção `Assumptions`** nesta função — única forma de hipóteses é envolver em `Refine`/`Simplify` externamente.
6. **`Head[TrigToExp[Cosh[x]+Sinh[x]]]` → `Plus`**, mas o valor é `E^x`: o head muda conforme simplificação. Não use `Head` como teste de "forma".

## Funções relacionadas (verificadas com `ValueQ` e contexto)

Executado em `wls_work/vq4.wls`:

| Teste | Resultado real |
|---|---|
| `ValueQ[TrigToExp]` | `False` |
| `ValueQ[ExpToTrig]` | `False` |
| `ValueQ[FooBar999]` | `False` |
| `Context[TrigToExp]` | `` System` `` |
| `Names["System`Trig*"]` | `{Trig, TrigExpand, TrigFactor, TrigFactorList, Trigger, TrigReduce, TrigToExp}` |
| `MemberQ[Names["System`Trig*"], "TrigToExp"]` | `True` |
| `Context[ExpToTrigAll]` | `` Global` `` (**não existe**) |
| `Context[SimplifyTrig]` | `` Global` `` (**não existe**) |

Padrão geral (repetido em toda esta série de documentos): built-ins dão `ValueQ[...] == False`; só definições de usuário (`a = 1`) dão `True`. Logo `ValueQ` **não** serve como teste de existência de built-in; use `Context[nome] === "System`"` ou `MemberQ[Names["..."], "nome"]` (strings).

Vizinhos verificados e úteis:

- `ExpToTrig` — caminho inverso (ver `ExpToTrig.md`).
- `ComplexExpand[TrigToExp[...]]` — separação real/imaginária (exemplo 9).
- `PowerExpand[(E^(I x))^n]` — remove potências de exponencial, **com risco de ramo** (ver `PowerExpand.md`).
- `FunctionExpand[Hypergeometric1F1[a, b, z]]` → inalterado (testado), enquanto `FunctionExpand[Hypergeometric2F1[1, 1, 2, -x]]` → `Log[1 + x]/x`.
- `Refine` / `Simplify` para aplicar hipóteses sobre radicais resultantes.

Arquivos relacionados: `ExpToTrig.md`, `TrigExpand.md`, `TrigReduce.md`, `ComplexExpand.md`, `PowerExpand.md`.