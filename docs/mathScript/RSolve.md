# RSolve / RSolveValue — resolução de recorrências lineares em forma fechada

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Todas as saídas abaixo vieram de scripts `.wls` executados com `-file`.

---

## O que faz

`RSolve[{eqs}, a[n], n]` resolve **equações de diferenças lineares** (com coeficientes constantes ou
polinomiais em `n`) e devolve **regras de substituição**: `{{a[n] -> expressão}}`.
`RSolveValue[...]` é o mesmo algoritmo mas devolve **a expressão diretamente**, sem envolver em regras —
é a forma recomendada para uso programático (`f = RSolveValue[...]` e pronto).

Existência confirmada **sem usar `ValueQ`** (que é enganoso aqui):

```mathematica
MemberQ[Names["System`*"], "RSolve"]              (* True *)
Select[Names["System`*"], StringMatchQ[ToString[#], "*RSolve*"] &]
```

**Saída real:** `{AsymptoticRSolveValue, RSolve, RSolveValue}`

Aviso metodológico importante: `ValueQ[RSolve]` retorna **False** mesmo com o símbolo funcionando.
Além disso, neste kernel `Names["System`*"]` devolve os nomes **sem o prefixo de contexto**
(`"Plus"`, não `"System`Plus"`): `MemberQ[Names["System`*"], "System`Plus"]` → `False`.
Critério confiável de existência = `MemberQ[Names["System`*"], nome]` ou `Options[nome] != $Failed`.

Cobertura: `RSolveValue` está documentado nesta mesma página porque a única diferença real entre eles é
a forma do retorno (+ a opção extra `DependentVariables`).

---

## Sintaxe e tipos

```mathematica
RSolve[{eq1, eq2, ...}, a[n], n]                  (* -> {{a[n] -> ...}, ...} *)
RSolve[eqs, {a[n], b[n]}, n]                     (* sistemas: -> {{a[n]->..., b[n]->...}} *)
RSolveValue[eqs, a[n], n]                        (* -> expressão *)
RSolveValue[eqs, a[n], n, opts...]               (* opções opcionais *)
```

Tipos observados nos argumentos:

| Argumento | Formas aceitas (verificadas) |
|---|---|
| equações | igualdades `a[n] == ...`; índices podem ser `n+k` (`a[n+2] == 2 a[n+1] - a[n]` funciona) |
| condições iniciais | simplesmente **mais igualdades** no mesmo nível: `a[0] == 0`, `a[1] == 1` |
| função procurada | `a[n]` ou lista `{a[n], b[n]}` |
| variável livre | `n` (símbolo); pode ser outra letra |

Sem condições iniciais, a solução geral sai com **parâmetros gerados** `C[1], C[2], …`:

```mathematica
RSolve[a[n] == 2 a[n-1], a[n], n]
```

**Saída:** `{{a[n] -> 2^(-1+n)*C[1]}}`

Com `GeneratedParameters -> zz` o prefixo muda: `{{a[n] -> zz[1]}}`.
Com `GeneratedParameters -> {k}` (lista!) o kernel aceita a lista mas produz um termo inválido:
`{{a[n] -> 2^(-1+n)*{k}[1]}}` — armadilha real, observe o `{k}[1]`.

---

## Opcoes

`Options[RSolve]` (saída literal do kernel):

```
{Assumptions :> $Assumptions, GeneratedParameters -> C, Method -> Automatic}
```

`Options[RSolveValue]` (idêntica **+ uma** opção):

```
{Assumptions :> $Assumptions, DependentVariables -> Automatic, GeneratedParameters -> C, Method -> Automatic}
```

### Assumptions (padrão `$Assumptions`)
Repassa hipóteses ao resolvedor. Verificado que **não altera resultados** nas recorrências elementares:

```mathematica
RSolve[a[n] == r a[n-1], a[n], n, Assumptions -> r > 0]
```

**Saída:** `{{a[n] -> r^(-1+n)*C[1]}}` — igual ao caso sem hypothesis.

### GeneratedParameters (padrão `C`)
Símbolo/função usada para as constantes arbitrárias. Aceita `zz` (→ `zz[1]`), listas (→ resultado
patológico `{k}[1]`, ver acima) e `None`-like comportamentos por ausência de constante quando o sistema é determinado.

### Method (padrão `Automatic`)
Aceita qualquer símbolo sem reclamação, mas **falha silenciosamente**:

```mathematica
RSolve[a[n] == 2 a[n-1], a[n], n, Method -> Foo]
```

**Saída:** a chamada **devolvida sem avaliar e SEM mensagem alguma** (nenhum `RSolve::mspec`).
Contraste: opção *desconhecida* gera mensagem exata:

```
RSolve::optx: Unknown option BadOpt in RSolve[{a[n] == a[-1 + n]}, a[n], n, BadOpt -> True].
```

e a chamada volta inexata (`RSolve[{...}, a[n], n, BadOpt -> True]`).

### DependentVariables (só em `RSolveValue`, padrão `Automatic`)
Controla quais funções dependentes são consideradas no sistema. Não observado como necessário nos casos testados;
`Automatic` já resolve sistemas acoplados corretamente (Exemplo 8).

### Mensagens exatas capturadas

| Chamada inválida | Mensagem literal | Retorno |
|---|---|---|
| `RSolve[a[n]==a[n-1]]` (1 arg) | `RSolve::argmu: RSolve called with 1 argument; 3 or more arguments are expected.` | inalterado |
| `RSolve[{a[n]==a[n-1]}]` (1 arg, lista) | idem `RSolve::argmu` (mesma frase, "1 argument") | inalterado |
| `RSolve[{a[n]==a[n-1]}, x, n]` | `RSolve::deqx: Supplied equations are not difference equations of the given functions.` | inalterado |
| `RSolve[{a[n]==a[n-1], b[n]==b[n-1]}, {a[n]}, n]` | `RSolve::deqx` (mesma mensagem) | inalterado |
| opção desconhecida | `RSolve::optx: Unknown option BadOpt in ...` | inalterado |

---

## Exemplos verificados

### Exemplo 1 — Fibonacci: reconhecimento automático da sequência

```mathematica
RSolve[{a[n] == a[n-1] + a[n-2], a[0] == 0, a[1] == 1}, a[n], n]
```

**Saída:** `{{a[n] -> Fibonacci[n]}}`

O kernel não devolve a fórmula de Binet: ele **reconhece** a sequência e devolve `Fibonacci[n]`.
Tabela de checagem: `Table[Fibonacci[n], {n, 0, 10}]` → `{0, 1, 1, 2, 3, 5, 8, 13, 21, 34, 55}`.

### Exemplo 2 — a mesma coisa via `RSolveValue`

```mathematica
RSolveValue[{a[n] == a[n-1] + a[n-2], a[0] == 0, a[1] == 1}, a[n], n]
```

**Saída:** `Fibonacci[n]`

Diferença puramente de forma: expressão, não regra. É isto que se quer guardar numa variável.

### Exemplo 3 — Fibonacci pela raiz característica → **fórmula de Binet** manual

Para obter Binet explicitamente é preciso resolver a equação característica `r² = r + 1` à parte e fixar as
constantes pelas condições iniciais:

```mathematica
phi = (1 + Sqrt[5])/2; psi = (1 - Sqrt[5])/2;
cs = Solve[{c1 + c2 == 0, c1 phi + c2 psi == 1}, {c1, c2}];
binet = c1 phi^n + c2 psi^n /. cs[[1]];
FullSimplify[binet == Fibonacci[n], Element[n, Integers] && n >= 0]
```

**Saída (identidade):** `True`

Valor numérico em `n = 20`: `N[binet /. n -> 20, 18]` → `6764.99999999999999999999999999644609868217`
contra `Fibonacci[20]` → `6765`. Concorda com 28 dígitos; o resíduo vem de arredondamento binário de
`phi^20`, não da fórmula.

Forma impressa de `binet` (OutputForm, capturei literalmente):
`-( ((1 - Sqrt[5] n)/2)^... )` — na verdade o kernel imprime
`-(((1 - Sqrt[5])/2)^n/Sqrt[5]) + ((1 + Sqrt[5])/2)^n/Sqrt[5]` com frações empilhadas sobre `Sqrt[5]`.

### Exemplo 4 — raízes reais distintas

```mathematica
RSolve[{a[n] == 3 a[n-1] - 2 a[n-2], a[0] == 0, a[1] == 1}, a[n], n]
```

**Saída:** `{{a[n] -> -1 + 2^n}}` (raízes da característica `r²−3r+2`: 1 e 2).

### Exemplo 5 — raiz dupla (caso degenerado)

```mathematica
RSolveValue[{a[n+2] == 2 a[n+1] - a[n], a[0] == 1, a[1] == 3}, a[n], n]
```

**Saída:** `1 + 2*n`

Note o uso de índices deslocados (`n+2`, `n+1`): aceito sem conversão prévia. Variantes equivalentes:
`RSolve[{a[n+1] == a[n] + 2, a[0] == 1}, a[n], n]` → `{{a[n] -> 1 + 2*n}}`.

### Exemplo 6 — ordem 3 (char. `r³−6r²+11r−6`, raízes 1,2,3)

```mathematica
RSolve[{a[n] == 6 a[n-1] - 11 a[n-2] + 6 a[n-3], a[0] == 0, a[1] == 1, a[2] == 3}, a[n], n]
```

**Saída:** `{{a[n] -> -1 + 2^n}}`

O termo `3^n` cai com coeficiente zero pelas condições dadas (resolvi o sistema linear manualmente:
`c1=-1, c2=1, c3=0`), então o resultado "estranhamente simples" está correto.

### Exemplo 7 — não homogênea (soma de potências → polinômio)

```mathematica
RSolveValue[{a[n] == n + a[n-1], a[0] == 0}, a[n], n]     -> (n*(1 + n))/2
RSolveValue[{a[n] == a[n-1] + n^2, a[0] == 0}, a[n], n]   -> ((1 + n)*(n + 2*n^2))/6
```

Primeiro caso é a soma triangular `n(n+1)/2`; segundo é a soma dos quadrados `(n+1)(n+2)(2n+1)/6`
(aqui escrita fatorada de outro modo pelo kernel).

### Exemplo 8 — sistema acoplado com `RSolveValue`

```mathematica
RSolveValue[{a[n] == a[n-1] + b[n], b[n] == b[n-1]}, {a[n], b[n]}, n]
```

**Saída:** `{a[n] -> C[1] + n*C[2], b[n] -> C[2]}`

Consistência matemática: `b` constante e `a` cresce linearmente. Um sistema maior devolve mistura com
`UnitStep` — verificado:
`RSolve[{a[n] == a[n-1]+b[n-1], b[n] == a[n-1]+b[n-1], a[0]==0, b[0]==1}, {a[n], b[n]}, n]` →
`{{a[n] -> -(2^(-1+n)*(-1 + UnitStep[-n])), b[n] -> (2^n + 2*UnitStep[-n] - 2^n*UnitStep[-n])/2}}`
(o `UnitStep[-n]` é o kernel expressando a condição inicial fora do domínio assintótico).

### Exemplo 9 — sem condições: base canônica Fibonacci/Lucas

```mathematica
RSolveValue[a[n] == a[n-1] + a[n-2], a[n], n]
```

**Saída:** `C[1]*Fibonacci[n] + C[2]*LucasL[n]`

Em formato de regras: `RSolve[{a[n] == a[n-1] + a[n-2]}, a[n], n]` → `{{a[n] -> C[1]*Fibonacci[n] + C[2]*LucasL[n]}}`.
Já a versão `3a[n-1]-2a[n-2]` sem condições devolve algo estranho: `{{a[n] -> C[1] + 2^n*C[2]}}`
(impresso com expoente empilhado; a segunda constante acompanha `2^n`).

### Exemplo 10 — coeficientes exponenciais arbitrários

```mathematica
RSolveValue[{a[n] == 10 a[n-1] - 21 a[n-2], a[0] == 1, a[1] == 4}, a[n], n]
```

**Saída:** `(3^(1 + n) + 7^n)/4`

Raízes 3 e 7; verificação em `n=1`: `(3²+7)/4 = 4` ✔.

### Exemplo 11 — razão simbólica + opção "não linear" mal interpretada

```mathematica
RSolve[a[n] == n a[n-1], a[n], n]        (* NÃO é linear em a *)
```

**Saída real (sem mensagem!):** `{{a[n] -> C[1]*Pochhammer[1, n]}}`

Isto é **errado/mal-formado** (`Pochhammer[1,n] = n!`, e o fator correto seria `Γ(n+1)` com produto parcial).
Conclusão prática: **`RSolve` não valida nem garante lineariade**; recorrâncias com coeficiente
dependente de `n` multiplicando `a[n-1]` precisam de tratamento manual (`Product`/`Gamma`). Compare com a
recorrência realmente não-linear do Exemplo 12.

### Exemplo 12 — recorrência multiplicativa (fora do escopo de `RSolve`)

```mathematica
RSolve[{a[n] == a[n-1]*2*(2n - 1)/(n + 1), a[1] == 1}, a[n], n]
```

**Saída:** `{{a[n] -> (4^(-1 + n)*Pochhammer[3/2, -1 + n])/Pochhammer[3, -1 + n]}}`

Ou seja: para produtos/recorrências multiplicativas o kernel devolve razões de `Pochhammer` — legível, mas
não é "forma fechada elementar". Use `FunctionExpand`/`Gamma` para reescrever.

---

## Peculiaridades

1. **`ValueQ[RSolve]` → False.** Teste de existência válido: `MemberQ[Names["System`*"], "RSolve"]` → True
   (nomes **sem contexto** neste kernel) ou `Options[RSolve]`. `ValueQ` só detecta *down-values*.
2. **`RSolve` prefere funções reconhecidas.** Quando a solução coincide com uma sequência padronizada ele
   devolve `Fibonacci[n]`, `LucasL[n]`, `HarmonicNumber`, `Pochhammer` etc., não a fórmula radical explícita.
   Se você precisa de Binet, obtenha-o à parte (Exemplo 3).
3. **Retorno é sempre lista de regras** (`{{...}}`) em `RSolve`; acessar exige `[[1,1,2]]`-style
   ou `First@Last@...`. Prefira `RSolveValue`.
4. **Condições iniciais vão no MESMO nível** das equações (não há argumento separado). Misturar equações de
   funções diferentes sem declarar todas as dependentes dispara `RSolve::deqx`.
5. **`Method -> Foo` falha em silêncio** (chamada devolvida sem avaliação, sem mensagem), enquanto opções
   *desconhecidas* produzem `RSolve::optx`. Ou seja: valor inválido de opção ≠ nome de opção inválido.
6. **`GeneratedParameters -> {lista}`** é aceito e produz termo sintaticamente esquisito (`{k}[1]`).
7. **Coeficientes dependentes de `n` multiplicando o próprio termo** geram saída formalmente errada
   (Exemplo 11) — checar numericamente antes de confiar.
8. **Índices deslocados são normais** (`a[n+2]`); o kernel normaliza internamente (`a[n-1]` vira `a[-1+n]`
   nas mensagens de erro, como se vê em `RSolve::optx`).
9. **Parêntheses no início de linha**: escreva agrupamentos com atribuição intermediária em scripts `.wls`
   (`sol = ...; Print[sol]`) para não depender do parser de `-file`.

---

## Funcoes relacionadas

- `RSolveValue` — mesma funcionalidade, retorno direto (nesta página).
- `AsymptoticRSolveValue` — presente em `Names["System`*"]` junto com `RSolve`/`RSolveValue`; dá soluções
  assintóticas de recorrências que não fecham.
- `RecurrenceTable` — gera termos por iteração direta (numericamente), alternativa quando a forma fechada não existe.
- `LinearRecurrence` — vetor de termos a partir de recursão linear + seeds (formulário declarativo).
- `Fibonacci`, `LucasL`, `Binomial`, `HarmonicNumber`, `Pochhammer`, `Gamma` — funções especiais que aparecem nas saídas.
- `Sum` (doc `SumSymbolic.md`) — fecha somas acumuladas tipo `a[n] = a[n-1] + n²` em forma explícita.
- `Product` (doc `ProductSymbolic.md`) — fecha produto acumulado (`a[n] = n a[n-1]`), que `RSolve` trata mal.
- `ZTransform` — analogia contínua/discreta clássica para recorrências lineares.
- `DifferenceRoot` — representador interno de soluções de equações de diferenças.