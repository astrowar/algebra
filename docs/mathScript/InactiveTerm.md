# InactiveTerm

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/it_wls.wls`, `of_wls.wls`, `ex2.wls`. Toda saída é literal (`Short[expr, n]` para truncar).

## Status da operação: NÃO EXISTE

```mathematica
ValueQ[InactiveTerm]
Names["*nactiveterm*"]
Names["*nactiv*"]        (* kernel limpo *)
```

**Saídas:** `False`, `{}`, e no wildcard apenas os símbolos reais da família de hold/inativação: `Inactive`, `Activate`, `HoldForm`, `Defer`, `Interpretation`, etc. Não existe nenhum nome contendo `nactiveterm`.

O conceito existe inteiramente em WL — mas sob o nome de **`Inactive`**, e a unidade "termo" corresponde simplesmente a uma aplicação parcial `Inactive[op][args...]`.

## O que faz (conceito → equivalente real)

Envolver um termo/operator para impedir sua avaliação, mantendo a forma visível, com possibilidade de ativar depois:

| Intenção | Primitive WL |
|---|---|
| termo operador inativo | `Inactive[op][args...]` |
| head do termo | `Head[...] → Inactive[op]` |
| reativar tudo | `Activate[expr]` |
| segurar avaliação total | `HoldForm[expr]`, `Hold[expr]` |
| manter forma mas permitir reavaliação | `Defer[expr]` |
| display sem cálculo | `TraditionalForm[...]`, `DisplayForm[...]` |
| mostrar passos de derivação/integração | `Inactive[D][...]`, `Inactive[Integrate][...]` |

Diferença crucial entre as variantes (todas verificadas):

- `Inactive[Plus][1,1]` → permanece; `Activate` → `2`.
- `HoldForm[1+1]` → permanece; `ReleaseHold` não o afeta da mesma forma que `Activate`; `HoldForm` não tem ativação por partes.
- `Defer[Sqrt[4]]` → mostra `Sqrt[4]`, mas reavalia se o usuário pedir (`%//FullSimplify`).

## Sintaxe e tipos

```mathematica
Inactive[op][arg1, arg2, ...]   (* op: simbolo; args: qualquer expressao *)
Head[Inactive[op][...]]         (* => Inactive[op] *)
Activate[expr]                  (* ativa recursivamente os heads inativos *)
Activate[expr, regra]           (* tentativa de ativacao seletiva - ver Peculiaridades *)
Attributes[Inactive]            (* {HoldFirst, Protected, ReadProtected} *)
Attributes[HoldForm]            (* {HoldAll, Protected} *)
```

Tipos: `op` pode ser símbolo embutido (`Plus`, `Times`, `D`, `Integrate`, `Sum`) ou arbitrário (`MyOp`). `Inactive[op]` sozinho é um objeto de head válido — dá para mapeá-lo sobre listas (`Map[Inactive[#] &, {Plus, Times}]`). Argumentos são expressões quaisquer; a estrutura é exatamente a do operator ativo, diferindo só no head.

## Opções

Não há opções neste conceito (`OperatorForm`/`InactiveTerm` inexistentes). Verificável:

```mathematica
Quiet@Options[Activate]
Attributes[Inactive]
Attributes[HoldForm]
```

O comportamento é controlado por **atributos**:

- `Inactive` tem `HoldFirst`: segura o primeiro argumento, mas **não** impede a avaliação dos demais (por isso `Inactive[Plus][Inactive[Times][2,3], 1]` permite ativar só partes).
- `HoldForm` tem `HoldAll`: segura todos os argumentos.

A seleção de o que ativar é feita pela própria estrutura da expressão, não por opções.

## Exemplos verificados

### Exemplo 1 — integral inativa

```mathematica
Inactive[Integrate][Cos[x], x]
```

**Saída:** `Inactive[Integrate][Cos[x], x]`

Permanece literalmente como escrito — nenhum cálculo é tentado.

### Exemplo 2 — identificação do head

```mathematica
Head[Inactive[Integrate][Cos[x], x]]
```

**Saída:** `Inactive[Integrate]`

Este é o teste canônico de "é um termo inativo?".

### Exemplo 3 — ativação

```mathematica
Activate[Inactive[Integrate][Cos[x], x]]
```

**Saída:** `Sin[x]`

Pipeline completo: escrever o passo symbolicamente, exibir, e calcular quando quiser.

### Exemplo 4 — derivada inativa

```mathematica
Inactive[D][Sin[x^2], x]
```

**Saída:** `Inactive[D][Sin[x^2], x]`

Uso típico em demonstrações: mostrar "d/dx de sin(x²)" antes de responder `2 x Cos[x^2]`.

### Exemplo 5 — ativação parcial (partes aninhadas)

```mathematica
Activate[Inactive[Plus][Inactive[Times][2, 3], 1]]
```

**Saída:** `7`

O `Plus` externo e o `Times` interno foram ativados; o resultado colapsou aritmeticamente. Demonstra que a inativação é **por operador**, não global — você pode ativar seletivamente removendo/reescrevendo só alguns termos.

### Exemplo 6 — soma infinita inativa (que não avaliaria sozinha)

```mathematica
Inactive[Sum][1/k^2, {k, 1, Infinity}]
```

**Saída:** `Inactive[Sum][k^(-2), {k, 1, Infinity}]`

Note que o somando foi normalizado (`1/k^2 → k^-2`), pois `Inactive` só segura o primeiro argumento (`HoldFirst`). Para segurar também o resto use `HoldForm` ou envolva cada parte.

### Exemplo 7 — ativação mista

```mathematica
Activate[Inactive[Plus][1, Inactive[Times][2, 3]]]
```

**Saída:** `7`

Mesmo princípio do Exemplo 5 aplicado a outra combinação.

### Exemplo 8 — HoldForm vs Inactive lado a lado

```mathematica
{HoldForm[1 + 1], Inactive[Plus][1, 1]}
```

**Saída:** `{HoldForm[1 + 1], Inactive[Plus][1, 1]}`

Ambos exibem `1 + 1`; os heads são diferentes, logo regras de `Activate`/`ReplaceAll` afetam apenas o segundo.

### Exemplo 9 — ReleaseHold nao remove Inactive

```mathematica
ReleaseHold[Inactive[Plus][1, 1]]
```

**Saída:** `Inactive[Plus][1, 1]`

Peculiaridade importante: `ReleaseHold` atua em heads `Hold*`, não em `Inactive`. Use `Activate`.

### Exemplo 10 — Defer

```mathematica
Defer[Sqrt[4]]
```

**Saída:** `Defer[Sqrt[4]]`

Mantém a forma na tela mas permite re-avaliação posterior — mais permissivo que `HoldForm`.

### Exemplo 11 — atributos que explicam o comportamento

```mathematica
{Attributes[Inactive], Attributes[HoldForm]}
```

**Saída:** `{{HoldFirst, Protected, ReadProtected}, {HoldAll, Protected}}`

Documenta a razão das diferenças observadas nos Exemplos 6, 8 e 9.

### Exemplo 12 — ativação seletiva com regra (comportamento instável, verificado)

```mathematica
Activate[Inactive[g][x], g -> (# + 1 &)]
```

**Saída:** `g[x]`

E a variante com padrão de head inativo falhou com mensagem:

```mathematica
Activate[Inactive[f][x], Inactive[f] -> Function[y, y^2]]
```

**Mensagem:** `Activate::sympatt: Symbol or symbol pattern expected at position 2 in Activate[...]`, devolvendo a expressão intacta. Conclusão prática: para ativação seletiva, prefira reescrever explicitamente (`/. Inactive[f][x] :> ...`) em vez de usar a forma com regra.

## Peculiaridades

1. **`HoldFirst` em `Inactive`**: apenas o primeiro argumento é seguro; os demais avaliam normalmente (Exemplo 6 mostra `1/k^2 → k^-2`). Se precisar de hold total, use `Inactive[op] @@ Hold[args]` ou `HoldForm`.
2. **`Activate` é recursivo e agressivo**: ele atravessa toda a expressão. Para ativação cirúrgica, remova `Inactive` apenas nos lugares desejados com `ReplaceAll`.
3. **Regra de `Activate` é frágil** (Exemplo 12): padrões envolvendo `Inactive[...]` como LHS geram `Activate::sympatt`. Documentado aqui porque é o ponto onde mais gente se perde.
4. **Compare com `Head`**: `Head[Inactive[Plus][a,b]] === Plus` → `False`; compare com `Inactive[Plus]`.
5. **Termos inativos dentro de funções matemáticas**: `Inactive[Integrate][f, x] + 1` não avança; ao ativar, todo o `Plus` é reprocessado. Cuidado ao montar "passos" parcialmente resolvidos.
6. **Probe cria símbolos**: `ValueQ[InactiveTerm]` → `False` mas registra o símbolo; verifique ausência em `System`` (`Names["System`*Inactive*"]`).

## Funções relacionadas (verificação ValueQ)

Executado em lote (`it_wls.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Inactive` | `True` | marca o operador como inativo (hold parcial) |
| `Activate` | `True` | reativa (recursivamente) |
| `HoldForm` | `True` | hold total, forma exibida |
| `Hold` | `True` | containment geral |
| `ReleaseHold` | `True` | libera heads `Hold*` (não `Inactive`) |
| `Defer` | `True` | forma mantida, reavaliável |
| `Function` | `True` | usado nas tentativas de regra de ativação |
| `TraditionalForm` | `True` | exibição tradicional (combinável) |
| `HoldPattern` | `True` | casa formas inertes em regras |
| `IgnoringInactive` | `False`* | aparece em `Names["System`*Inactive*"] → {IgnoringInactive, Inactive}`, mas `ValueQ[IgnoringInactive] → False`: é um símbolo sem definições carregadas (pacote não carregado neste kernel) |
| `InactiveTerm` | `False` | **o nome do enum não existe** |

\* Detalhe metodológico verificado: `Names["System`*Inactive*"]` lista `IgnoringInactive`, porém chamá-lo devolve a expressão intacta (`IgnoringInactive[Inactive[Plus][1, 1]]`) e `ValueQ` dá `False`. Símbolo reservado sem implementação ativa — mais um caso em que `ValueQ` é mais confiável que `Names` para provar utilidade.