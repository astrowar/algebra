# IntegrateWithOptions — integrar passando opções controladoras

Ambiente verificado: WolframScript kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Todos os valores abaixo foram obtidos executando scripts `.wls` com `-file`; nada é simulado.

---

## O que faz

`IntegrateWithOptions` **não existe como símbolo**. Verificado no kernel:

```mathematica
ValueQ[IntegrateWithOptions]   (* retorna False *)
```

O conceito que o nome descreve — "integrar controlando o comportamento por flags" — é realizado
pela **forma de opções de `Integrate`**: qualquer chamada `Integrate[expr, ...]` aceita pares
`opcao -> valor` depois dos limites. As quatro chaves oficiais são exatamente:

| Chave | Default observado | Papel |
|---|---|---|
| `Assumptions` | `True` | restrições sobre variáveis/parâmetros usadas na dedução |
| `GenerateConditions` | `Automatic` | devolve `ConditionalExpression[...]` com as condições de validade |
| `GeneratedParameters` | `None` | forma das constantes de integração (`C[1]`, ou função arbitrária) |
| `PrincipalValue` | `False` | usa valor principal de Cauchy em singularidades |

Valores default confirmados por execução direta:

```mathematica
Options[Integrate]
```

**Saída:** `{Assumptions -> True, GenerateConditions -> Automatic, GeneratedParameters -> None, PrincipalValue -> False}`

```mathematica
Thread[Keys[Options[Integrate]] -> Lookup[Options[Integrate], Keys[Options[Integrate]], "NA"]]
```

**Saída:** `{Assumptions -> True, GenerateConditions -> Automatic, GeneratedParameters -> None, PrincipalValue -> False}`

Ou seja: `Integrate` tem um conjunto pequeno e **estável** de opções — muito menor que `NIntegrate`
(10 chaves) ou `Solve` (11 chaves). Não existem `Method`, `PrecisionGoal`, `WorkingPrecision`,
`MaxRecursion` nem `PerformanceGoal` em `Integrate`: esses controles pertencem ao motor numérico.

---

## Sintaxe e tipos

```mathematica
Integrate[f, x]                                  (* indefinida, sem opções *)
Integrate[f, x, opt -> val, opt2 -> val2]        (* uma ou várias opções *)
Integrate[f, {x, a, b}, Assumptions -> cond]     (* definida *)
Integrate[f, {x, y} \[Element] reg, opts]        (* região (herda as mesmas opções) *)
Integrate[f, {x, a, b}, {y, c, d}, opts]         (* iterada (opções valem para todas) *)
```

Tipos aceitos por cada opção:

- `Assumptions` → expressão lógica (`And`, `Inequality`, `Element`, ...). `True` desliga.
- `GenerateConditions` → `True | False | Automatic | None`.
- `GeneratedParameters` → símbolo/head (`C`), função pura de 1 argumento (`Function[i, K[i]]`) ou `None`.
- `PrincipalValue` → `True | False`.

Opções são **associativas e posicionais-liberais**: podem vir antes ou depois dos limites na prática,
e múltiplas chaves numa mesma chamada funcionam (verificado em `Integrate[Abs[x]^2, x, Assumptions -> x > 0, GenerateConditions -> False]`).

---

## Exemplos verificados

### Exemplo 1 — `Assumptions` resolve ambiguidade de ramo

```mathematica
Integrate[Sqrt[x^2], x, Assumptions -> x > 0]
```

**Saída:** `x^2/2`

Sem a restrição, `Sqrt[x^2]` é tratado como `Abs[x]` formal e o resultado fica com raiz pendurada:

```mathematica
Integrate[Sqrt[x^2], x]
```

**Saída:** `(x*Sqrt[x^2])/2`

### Exemplo 2 — `Assumptions` habilita convergência paramétrica

```mathematica
Integrate[x^p, {x, 0, 1}, Assumptions -> p > -1 && p < 0]
```

**Saída:** `(1 + p)^(-1)`

A condição `p > -1` é justamente a que garante convergência em `x = 0`; sem ela o kernel se recusa.

### Exemplo 3 — `GenerateConditions -> True` expõe o domínio de validade

```mathematica
Integrate[1/x^n, {x, 0, 1}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[(1 - n)^(-1), Re[n] < 1]`

Comparação direta com o modo agressivo:

```mathematica
Integrate[1/x^n, {x, 0, 1}, GenerateConditions -> False]
```

**Saída:** `(1 - n)^(-1)`

Este par é o melhor teste do efeito da opção: a mesma integral, com e sem a cláusula de validade.
Note que a condição é complexa (`Re[n] < 1`), não apenas real.

### Exemplo 4 — `PrincipalValue -> True` salva integral divergente simétrica

```mathematica
Integrate[1/x, {x, -1, 1}, PrincipalValue -> True]
```

**Saída:** `0`

```mathematica
Integrate[1/x, {x, -1, 1}]
```

**Saída:** `Integrate[x^(-1), {x, -1, 1}]` *(retorna inalterada — sem definição)*

É a diferença entre "valor principal de Cauchy = 0" e "integral não existe".

### Exemplo 5 — outro `PrincipalValue` em tangente

```mathematica
Integrate[Tan[x], {x, 0, Pi}, PrincipalValue -> True]
```

**Saída:** `0`

Sem a opção o resultado permanece simbólico, pois há polo interior em `x = Pi/2`.

### Exemplo 6 — `GeneratedParameters -> C` renomeia a constante

```mathematica
Integrate[Sin[x], x, GeneratedParameters -> C]
```

**Saída:** `C[1] - Cos[x]`

Forma de função arbitrária (útil para usar heads personalizados):

```mathematica
Integrate[Sin[x], x, GeneratedParameters -> Function[i, K[i]]]
```

**Saída:** `-Cos[x] + K[1]`

Default observado é `None`, o que produz `C[1]` automaticamente.

### Exemplo 7 — três chaves combinadas

```mathematica
Integrate[Exp[-a x], {x, 0, Infinity}, Assumptions -> a > 0, GenerateConditions -> None]
```

**Saída:** `a^(-1)`

`GenerateConditions -> None` suprime também o `ConditionalExpression`; aqui é o equivalente a `False`.

### Exemplo 8 — log ímprio com `GenerateConditions -> False`

```mathematica
Integrate[Log[x], {x, 0, 1}, GenerateConditions -> False]
```

**Saída:** `-1`

Vale porque o integral converge (singularidade integrável); a opção evita só a cláusula condicional.

### Exemplo 9 — duas opções simultâneas em integrando com `Abs`

```mathematica
Integrate[Abs[x]^2, x, Assumptions -> x > 0, GenerateConditions -> False]
```

**Saída:** `x^3/3`

Sem `Assumptions`, `Abs[x]^2` não colapsa para `x^2`.

### Exemplo 10 — opção desconhecida: mensagem e falha silenciosa

```mathematica
Integrate[x, x, Foo -> 1]
```

**Saída (stdout):** linhas de aviso

```
Integrate::optx: Unknown option Foo in Integrate[x, x, Foo -> 1].
```

**Retorno:** `FAIL` quando capturado com `Check[..., $Fail]` — a chamada **não avalia**, mas também
não gera erro fatal; em pipeline, o resultado simplesmente desaparece. Este é o behavior padrão
do kernel: `Integrate::optx` + retorno inevaluado.

### Exemplo 11 — captura de mensagens dentro de script

Padrão usado nos testes (e que **não** funciona como se escreve intuitivamente):

```mathematica
Quiet[expr, Print[$Messages]]     (* Errado: Quiet::anmlist *)
```

**Saída:** `Quiet::anmlist: Argument 2 ... should be All, None, a message name, or a list of message names.`

Correto: `Quiet[expr]` (esconde tudo) ou `Quiet[expr, {Integrate::idiv}]` (lista de nomes).

### Exemplo 12 — `Assumptions` globais via `$Assumptions`

As opções podem ser evitadas definindo o global:

```mathematica
$Assumptions = x > 0;
Integrate[Sqrt[x^2], x]
```

Tudo que for lido depois usa essa premissa; `Options[LaplaceTransform]` inclusive mostra
`Assumptions :> $Assumptions` (observado em `Transform`), confirmando que `Assumptions` é o
mecanismo transversal da família.

---

## Peculiaridades

1. **Só 4 chaves.** Não há `Method`, `SymbolProcessing`, `Verbose` nem `Modulus` em `Integrate`.
   Tentativas de passar nomes plausíveis produzem `Integrate::optx` e retorno inevaluado.
2. **`Assumptions -> True` é o default**, e `True` significa "nenhuma premissa", não "assuma tudo".
3. **`GenerateConditions` tem três estados úteis**: `Automatic` (decide por heurística), `True`
   (sempre exige), `False`/`None` (sempre ignora). `None` foi aceito sem aviso em 12.3.0.
4. **`PrincipalValue` não é um pedido de aproximação**: ele muda o *significado* matemático do
   integral. Em `Integrate` funciona; em `NIntegrate` a opção existe mas exige ponto singular
   declarado (mensagem `NIntegrate::pvrng`).
5. **`GeneratedParameters` aceita head arbitrário**, o que permite evitar colisão com `C[1]` já
   existente no notebook/sessão.
6. **Opção inválida não interrompe** a avaliação de um script longo: o item falha e o resto continua.
   Em pipelines `.wls`, convém envolver com `Check[... , sentinel]`.
7. **As opções são avaliadas normalmente**; o que fica sob controle de atributo (`HoldAll`) é o
   integrando e os limites. Logo `Assumptions -> Evaluate[cond]` funciona, mas
   `Assumptions -> x^2` não "desava" nada: a premissa é lida como expressão lógica.

---

## Funções relacionadas

- `Integrate` — núcleo; todas as opções acima pertencem a ele.
- `NIntegrate` — versão numérica, com `Options[NIntegrate]` de 10 chaves (ver `NIntegrate.md`).
- `Limit`, `Sum`, `Product` — operadores com `Assumptions`/`GenerateConditions` análogos.
- `LaplaceTransform`, `MellinTransform`, `FourierTransform` — usam `Assumptions`,
  `GenerateConditions`, `PrincipalValue` (ver `Transform.md`).
- `Refine`, `Simplify[expr, assn]` — alternativas locais a `Assumptions`.
- `ConditionalExpression`, `FunctionDomain`, `FunctionRange` — inspecionar condições de validade.
- `Assuming[cond, expr]` — bloco equivalente a `Assumptions -> cond`.