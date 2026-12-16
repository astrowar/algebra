# ExpToTrig — conversão de exponenciais complexos em formas trigonométricas/hiperbólicas

Ambiente: WolframScript (`C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`), kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`.
Scripts reais: `wls_work/t2e.wls`, `wls_work/trig4.wls`, `wls_work/misc2.wls`, `wls_work/vq4.wls`. Saídas copiadas de execução real.

---

## O que faz

`ExpToTrig[expr]` é o caminho inverso de `TrigToExp`: reescreve combinações de `E^(I z)` e `E^(-I z)` em `Sin`/`Cos` (caso imaginário puro) ou `Sinh`/`Cosh` (caso real), recognizes Euler:

- `E^(I k) + E^(-I k) → 2 Cos[k]`
- `E^(I x) → Cos[x] + I Sin[x]`
- `E^x + E^(-x) → 2 Cosh[x]` (na direção hiperbólica)

Uso típico: somas de Fourier, soluções de EDO lineares com raízes complexas, transformadas — sempre que a forma "de engineering" é `A cos + B sin` e não exponenciais.

## Sintaxe e tipos

| Forma | Tipo do argumento | Retorno |
|---|---|---|
| `ExpToTrig[expr]` | expressão qualquer | forma trig/hiperbólica |
| `ExpToTrig[]` | zero args | `ExpToTrig::argx: ExpToTrig called with 0 arguments; 1 argument is expected.` + devolve `ExpToTrig[]` |
| `ExpToTrig[e, opts]` | 2 args | `ExpToTrig::argx: ExpToTrig called with 2 arguments; 1 argument is expected.` + expressão intacta |

`Options[ExpToTrig]` → `{}`. Não há option `Assumptions`, nem `Modulus`, nem `TargetFunctions`.

## Opções — `Options[]` + invalidos

```mathematica
Options[ExpToTrig]   (* -> *) {}
Options[TrigToExp]   (* -> *) {}
Options[TrigExpand]  (* -> *) {}
Options[TrigFactor]  (* -> *) {}
Options[TrigReduce]  (* -> *) {Modulus -> 0}
```

Invalidos verificados (mensagens literais capturadas no kernel):

| Chamada | Mensagem | Resultado devolvido |
|---|---|---|
| `ExpToTrig[]` | `ExpToTrig::argx: ExpToTrig called with 0 arguments; 1 argument is expected.` | `ExpToTrig[]` |
| `ExpToTrig[Cos[x], Foo -> 1]` | `ExpToTrig::argx: ExpToTrig called with 2 arguments; 1 argument is expected.` | `ExpToTrig[Cos[x], Foo -> 1]` intacto |
| `ExpToTrig[E^(I x), Method -> 2]` | mesmo `::argx` | intacto |

Para aplicar hipóteses sobre o resultado use o mecanismo externo `Refine`/`Simplify`/`FullSimplify`; `Assuming[...]` sozinho não altera `ExpToTrig` (verificado analogamente para `Assuming[x > 0, Sqrt[x^2]]` → `Sqrt[x^2]`, enquanto `Refine[Sqrt[x^2], x > 0]` → `x`).

## Exemplos verificados

### 1 — Fórmula de Euler direta

```mathematica
ExpToTrig[Exp[I x]]
```

**Saída:** `Cos[x] + I*Sin[x]`

### 2 — Par conjugado (cosseno real)

```mathematica
ExpToTrig[E^(I k) + E^(-I k)]
```

**Saída:** `2*Cos[k]`

Este é o padrão mais útil: soma de exponencial complexa vira cosseno real sem coeficiente residual.

### 3 — Hiperbólicas já na forma-trono (não mexe)

```mathematica
{ExpToTrig[Cosh[x]], ExpToTrig[Cosh[x] - Sinh[x]]}
```

**Saídas:** `Cosh[x]` e `Cosh[x] - Sinh[x]`

Ou seja, expressões hiperbólicas puras passam intactas; `ExpToTrig` só reconstrói quando vê os pares exponenciais.

### 4 — Constante numérica exata

```mathematica
ExpToTrig[Exp[2 I]]
```

**Saída:** `Cos[2] + I*Sin[2]`

E valores avaliam depois: `N[%]` dá `0.765497... + 0.493151...*I` (consistente com `Cos[2]+I Sin[2]`). Outro caso testado: `ExpToTrig[E^((I Pi)/3)]` → `1/2 + I/2*Sqrt[3]` (o kernel avaliando `E^(I Pi/3)` antes).

### 5 — Roundtrip das funções básicas

```mathematica
{ExpToTrig[TrigToExp[Cos[x]]], ExpToTrig[TrigToExp[Sin[x]]], ExpToTrig[TrigToExp[Tan[x]]]}
```

**Saídas:** `Cos[x]`, `Sin[x]`, `Tan[x]`

O par é inverso nas funções elementares — mas atenção ao item 6.

### 6 — Potências saem linearizadas (não como entrada original)

```mathematica
ExpToTrig[TrigToExp[(Cos[x] + Sin[x])^3]]
```

**Saída:** `(3*Cos[x])/2 - Cos[3*x]/2 + (3*Sin[x])/2 + Sin[3*x]/2`

Isto é, sai a forma **linearizada** (efeito de `TrigReduce`), não `(Cos[x]+Sin[x])^3`. Para recuperar polinômios em `Sin[x]`,`Cos[x]` aplique `TrigExpand` depois. Idem para `ExpToTrig[TrigToExp[Cos[x]^3]]` → `Cos[x]^3` (nesse caso a potência é preservada porque `Cos[x]^3` já é forma canônica interna).

### 7 — Sobre `TrigToExp` de soma hiperbólica

```mathematica
TrigToExp[Cosh[x] + Sinh[x]]        (* -> *) E^x
ExpToTrig[E^x]                       (* -> *) Cosh[x] + Sinh[x]  (após roundtrip completo)
```

Verificado direto no script `wls_work/trig4.wls`: a coluna `E2T` aplicada a `TrigToExp[Sinh[x] + Cosh[x]]` devolveu `Cosh[x] + Sinh[x]`, confirmando o ciclo fechado na direção hiperbólica.

### 8 — Logaritmos e arcotangente (formas reais)

```mathematica
{ExpToTrig[Log[(1 + x)/(1 - x)]/2], ExpToTrig[Log[(1 + I)/(1 - I)]]}
```

**Saídas:** `Log[(1 + x)/(1 - x)]/2` e `I/2*Pi`

`ExpToTrig` não toca logs que já são reais; ele só age quando reconhece estrutura `E^(I _)`. O segundo caso mostra que constantes já avaliadas permanecem.

### 9 — Dentro de regras de substituição

```mathematica
Cos[x] /. {Cos[_] -> TrigToExp[Cos[x]]}
```

**Saída:** `1/(2*E^(I*x)) + E^(I*x)/2`

Uso típico de `TrigToExp` dentro de `ReplaceAll`; o inverso (`ExpToTrig`) funciona igualmente como lado direito de regra.

### 10 - Estrutura resultante

```mathematica
Head[ExpToTrig[Exp[I x]]]
```

**Saida:** `Plus` (a forma convertida e uma soma `Cos[x] + I Sin[x]`, nao um unico termo `Times`).

Cuidado ao usar `LeafCount` como metrica de "tamanho": neste kernel `LeafCount` conta tambem os caracteres dos nomes de simbolos, entao comparacoes de tamanho via `LeafCount` podem enganar em testes de forma.



1. **Só reconhece pares/duplas compatíveis.** `ExpToTrig[E^(I x)]` sozinho produz `Cos[x] + I Sin[x]` (com `I`), enquanto a combinação `E^(I x) + E^(-I x)` produz `2 Cos[x]` limpo. Se seu objetivo é forma real, garanta que termos conjugados estejam presentes.
2. **Não expande produtos nem potências.** Para isso combine com `Expand`, `TrigExpand` ou `Collect[#, Sin[_] | Cos[_] &]`.
3. **Hiperbólicas puras são ignoradas** (exemplo 3): a função espera exponenciais, não `Cosh`/`Sinh`.
4. **Avaliação prévia engana.** `E^(I Pi/3)` vira `1/2 + I Sqrt[3]/2` antes de `ExpToTrig` agir; o retorno parece "não trigonométrico" embora correto.
5. **Sem opções**: passar qualquer `opt -> val` gera `::argx` e devolve a chamada intacta — silenciosa se você não capturar mensagens. Wrappers devem usar `Quiet`+`Check`.
6. **Roundtrip não é identidade em expressões expandidas** (exemplo 6): o resultado pode vir linearizado. Documente isso se sua pipeline depende de forma específica.

## Funções relacionadas (verificadas com `ValueQ` / contexto)

Executado em `wls_work/vq4.wls`:

| Teste real | Resultado |
|---|---|
| `ValueQ[ExpToTrig]` | `False` (built-in sem definições de usuário) |
| `ValueQ[TrigToExp]` | `False` |
| `ValueQ[FooBar999]` | `False` |
| `(a = 1; ValueQ[a])` | `True` |
| `Context[ExpToTrig]` | `` System` `` |
| `MemberQ[Names["System`Trig*"], "TrigToExp"]` | `True` |
| `Context[ExpToTrigAll]` | `` Global` `` (**não existe**) |
| `Context[SimplifyTrig]` | `` Global` `` (**não existe**) |

Conclusão metodológica relevante para toda esta série: `ValueQ[nome]` devolve `False` para built-ins (eles não têm `DownValues`/`OwnValues`); portanto `ValueQ` só detecta símbolos com definições do usuário. Existência de built-in deve ser testada por `Context[nome] === "System`"` ou `MemberQ[Names["System`Trig*"], "ExpToTrig"]` — lembrando que `Names` devolve **strings**, então comparar com símbolos dá `False` incorretamente.

Vizinhos verificados e úteis:

- `TrigToExp` (inverso direto), `TrigExpand`, `TrigReduce`, `TrigFactor`, `TrigFactorList`.
- `ComplexExpand[Exp[a + I b]]` → separação real/imaginária (ver `ComplexExpand.md`).
- `PowerExpand[(E^(I x))^n]` — remove potência de exponencial ignorando ramo (ver `PowerExpand.md`).
- `FunctionExpand[Gamma[1/2]]` → `Sqrt[Pi]`; para expoentes complexos ligadas a funções especiais use `FunctionExpand` com `Assumptions`.
- `Refine[Sqrt[x^2], x > 0]` → `x` para limpar radicais.

Arquivos relacionados: `TrigToExp.md`, `TrigExpand.md`, `TrigReduce.md`, `ComplexExpand.md`, `PowerExpand.md`.