# GenerateConditions — o controle de condições de validade em somas, produtos, integrais e limites

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`. Este doc trata a opção como **conceito transversal**,
cruzando `Sum`, `Product`, `Integrate`, `Limit`, `Series` e `AsymptoticSolve`.

Existência dos nomes testada por `MemberQ[Names["System`*"], nome]` (`ValueQ` devolve `False` para built-ins
neste kernel): `Sum`, `Product`, `Integrate`, `Limit` → todos `True`.

---

## O que faz

`GenerateConditions` decide se a resposta de um operador analítico vem **pura** ou embrulhada em
`ConditionalExpression[valor, condição]`. A condição é a região de parâmetros/índices onde o resultado vale
(convergência da soma/integral, validade dos índices, ausência de polos).

Estrutura verificada:

```mathematica
ce = Sum[r^n, {n, 0, Infinity}, GenerateConditions -> True];
{Head[ce], First[ce], Last[ce]}
```

**Saída:** `ConditionalExpression[(1 - r)^(-1), Abs[r] < 1]`, com `First[ce]` → `(1 - r)^(-1)` e
`Last[ce]` → `Abs[r] < 1`.

Três políticas existem no kernel e **os padrões diferem entre operadores** — este é o ponto conceitual central:

| Operador | Padrão observado | Comportamento do padrão |
|---|---|---|
| `Sum` | `GenerateConditions -> False` | resposta **otimista**, sem condição |
| `Product` | `GenerateConditions -> False` | idem |
| `Integrate` | `GenerateConditions -> Automatic` | age **como se fosse `True`**: devolve `ConditionalExpression` |
| `Limit` | `GenerateConditions -> Automatic` | devolve `ConditionalExpression` |
| `AsymptoticSolve` | `GenerateConditions -> Automatic` | não gera `ConditionalExpression`; inerte (verificado) |
| `Series` | *(não está em `Options[Series]`)* | aceita a chave em silêncio, sem efeito |

Verificações literais das listas:

```mathematica
Options[Sum]      (* -> {..., GenerateConditions -> False, ...} *)
Options[Product]  (* -> {..., GenerateConditions -> False, ...} *)
Options[Integrate] (* -> {Assumptions :> $Assumptions, GenerateConditions -> Automatic, GeneratedParameters -> None, PrincipalValue -> False} *)
Options[Limit]     (* -> {Analytic -> False, Assumptions :> $Assumptions, Direction -> Reals, GenerateConditions -> Automatic, Method -> Automatic, PerformanceGoal :> $PerformanceGoal} *)
Keys[Options[Series]] contains GenerateConditions -> False   (* verificado: False *)
```

Ou seja: **`Sum`/`Product` são silenciosamente otimistas por padrão; `Integrate`/`Limit` já vêm conditionados.**
Escrever código que assume "sem `ConditionalExpression`" funciona com `Sum` e quebra com `Integrate`.

---

## Sintaxe e tipos

```mathematica
Sum[f, {n, a, b}, GenerateConditions -> True|False]
Product[f, {n, a, b}, GenerateConditions -> True|False]
Integrate[f, {x, a, b}, GenerateConditions -> True|False|Automatic]
Limit[expr, x -> a, GenerateConditions -> True|False|Automatic]
AsymptoticSolve[eq, {y, y0}, {x, x0, n}, GenerateConditions -> True|Automatic]
```

Tipos observados:

- valores aceitos: `True`, `False`, `Automatic` (`Integrate`, `Limit`, `AsymptoticSolve`).
- valores **inválidos são ignorados sem mensagem** (verificado):
  `Sum[k,{k,1,n},GenerateConditions -> MaybeTrue]` → `(n*(1+n))/2`;
  `Product[k,{k,1,n},GenerateConditions -> MaybeTrue]` → `n!`.
  Não há aviso nem erro — a opção simplesmente não tem efeito.
- resultado: `ConditionalExpression[val, cond]` com `cond` uma expressão lógica (`Abs[r] < 1`,
  `Re[p] > -1`, `Element[n, Integers] && n >= 1`, disjunções tipo `Im[a] != 0 || Re[a] >= 0`).
- campos acessíveis por `First`/`Last` (ou `[[1]]`/`[[2]]`) — verificado.

Manipulação posterior verificada:

```mathematica
Refine[Abs[r] < 1, Abs[r] < 1/2]                          (* -> True *)
Reduce[Abs[r] < 1, Reals]                                (* -> Abs[r] < 1 *)
Simplify[ConditionalExpression[(1 - r)^(-1), Abs[r] < 1], Abs[r] < 1]   (* -> (1 - r)^(-1) *)
```

Isto é: `Simplify[..., hipótese]` **dispensa** o invólucro quando a hipótese implica a condição — o padrão
de "descarregar" condições em pipeline.

---

## Opcoes

A opção existe com **nomes e padrões diferentes por operador**. Tabela compilada das saídas literais de
`Options[...]` no kernel 12.3 (apenas o par relevante foi extraído para legibilidade):

| Operador | Padrão de `GenerateConditions` | Lista completa de opções |
|---|---|---|
| `Sum` | `False` | `{Assumptions :> $Assumptions, GenerateConditions -> False, GeneratedParameters -> None, Method -> Automatic, Regularization -> None, VerifyConvergence -> True}` |
| `Product` | `False` | idêntica à de `Sum` (espelho verificado) |
| `Integrate` | `Automatic` | `{Assumptions :> $Assumptions, GenerateConditions -> Automatic, GeneratedParameters -> None, PrincipalValue -> False}` |
| `Limit` | `Automatic` | `{Analytic -> False, Assumptions :> $Assumptions, Direction -> Reals, GenerateConditions -> Automatic, Method -> Automatic, PerformanceGoal :> $PerformanceGoal}` |
| `AsymptoticSolve` | `Automatic` | `{Assumptions, Direction, GenerateConditions, Method, PerformanceGoal, SeriesTermGoal}` (todas `Automatic`/`:>`-variável) |
| `Series` | *(não existe)* | `{Analytic -> True, Assumptions :> $Assumptions, SeriesTermGoal -> Automatic}` |

### Valores aceitos e rejeitados

- `True` / `False`: aceitos em todos os operadores listados acima.
- `Automatic`: aceito em `Integrate`, `Limit`, `AsymptoticSolve`; nos docs verificados equivale a `True`
  para `Integrate`/`Limit`. Em `Sum`/`Product` testar `Automatic` não é necessário (o padrão já é `False`).
- Qualquer outro símbolo (`MaybeTrue`, etc.): **silêncio absoluto**, resultado igual ao padrão.
  Verificado em `Sum` → `(n*(1+n))/2` e `Product` → `n!`, ambos sem mensagem.
- Chave ausente na função: `Series` aceita `GenerateConditions -> True` sem erro nem efeito
  (Exemplo 9), enquanto `Sum` responde `Sum::optx: Unknown option NoSuchOption in Sum[k, {k, 1, n}, NoSuchOption -> 1].`
  para uma chave inventada qualquer.

### Opções vizinhas que também afetam "condições"

| Opção | Onde | Efeito verificado |
|---|---|---|
| `Assumptions` | todos | resolve a ambiguidade para dentro; pode forçar `::div`/`::idiv` |
| `VerifyConvergence` | `Sum`, `Product` (padrão `True`) | `False` desliga a checagem; `Product[1/k,{k,1,Infinity}]` → `0` |
| `Regularization` | `Sum`, `Product` (padrão `None`) | inoperante em 12.3 (mesmo `"Abelian"` → `::div`) |
| `PrincipalValue` | `Integrate` (padrão `False`) | `Integrate[1/x,{x,-1,1},PrincipalValue->True]` → `0` |

---

## Exemplos verificados

### Exemplo 1 — o contraste fundamental em `Sum`

```mathematica
Sum[r^n, {n, 0, Infinity}]
```

**Saída:** `(1 - r)^(-1)` — **nenhuma** condição de convergência, embora a série diverja para `|r| >= 1`.

```mathematica
Sum[r^n, {n, 0, Infinity}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[(1 - r)^(-1), Abs[r] < 1]`

Mesmo valor, política diferente. Este par é a demonstração mínima de que a resposta "otimista" não significa
que o kernel ignora a convergência — ele só não te entrega a condição por padrão.

### Exemplo 2 — `Assumptions` como alternativa ao `GenerateConditions`

```mathematica
Sum[r^n, {n, 0, Infinity}, Assumptions -> Abs[r] < 1]        -> (1 - r)^(-1)
Sum[x^n, {n, 0, Infinity}, Assumptions -> Element[x, Reals] && x > 0 && x < 1]  -> (1 - x)^(-1)
```

Duas rotas para o mesmo objetivo: `Assumptions` resolve a ambiguidade *dentro* do cálculo;
`GenerateConditions` expõe a ambiguidade *fora* dela. Use `Assumptions` quando você conhece a região,
`GenerateConditions` quando quer descobrir qual é.

### Exemplo 3 — condição de convergência paramétrica que existe e não é exibida

```mathematica
Sum[1/n^p, {n, 1, Infinity}]
```

**Saída:** `Zeta[p]` — enganadora para `p <= 1`.

```mathematica
Sum[1/n^p, {n, 1, Infinity}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[Zeta[p], Re[p] > 1]`

A informação correta estava disponível o tempo todo. Terceira via, ainda melhor: force a divergência com
hypothesis incompatível e obtenha falha explícita — `Sum[1/n^p, {n,1,Infinity}, Assumptions -> 0 < p <= 1]`
→ `Sum::div: Sum does not converge.` + chamada inalterada (doc `SumSymbolic.md`).

### Exemplo 4 — `Integrate` já vem conditionado por padrão

```mathematica
Integrate[Exp[-a x], {x, 0, Infinity}]                       (* -> ConditionalExpression[a^(-1), Re[a] > 0] *)
Integrate[Exp[-a x], {x, 0, Infinity}, GenerateConditions -> True]   (* -> ConditionalExpression[a^(-1), Re[a] > 0] *)
Integrate[Exp[-a x], {x, 0, Infinity}, GenerateConditions -> False]  (* -> a^(-1) *)
Integrate[Exp[-a x], {x, 0, Infinity}, Assumptions -> a > 0]         (* -> a^(-1) *)
```

Leitura: nas integrais o **padrão equivale a `True`**; quem quer o valor puro deve pedir
`GenerateConditions -> False` ou fixar `Assumptions`. Note que `Assumptions -> a > 0` (real) é suficiente
para dispensar a condição complexa `Re[a] > 0`.

### Exemplo 5 — desligar condições em `Integrate` produz respostas falsas

```mathematica
Integrate[x^p, {x, 0, 1}]                          (* -> ConditionalExpression[(1 + p)^(-1), Re[p] > -1] *)
Integrate[x^p, {x, 0, 1}, GenerateConditions -> False]  (* -> (1 + p)^(-1)  SEM condição *)
Integrate[1/x^p, {x, 0, 1}]                       (* -> ConditionalExpression[(1 - p)^(-1), Re[p] < 1] *)
Integrate[1/x^p, {x, 0, 1}, GenerateConditions -> False]  (* -> (1 - p)^(-1) *)
```

Com `GenerateConditions -> False` a integral fica "errada" para `p >= 1` / `p >= 1` respectivamente, mas o
kernel responde igualmente. Este é exatamente o inverso do caso `Sum`: em `Integrate` você precisa **pedir**
otimismo; em `Sum` você recebe otimismo de graça.

### Exemplo 6 — condições não-triviais com partes imaginárias

```mathematica
Integrate[1/(x^2 + a), {x, 0, Infinity}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[Pi/(2*Sqrt[a]), Im[a] != 0 || Re[a] >= 0]`

Condição **disjuntiva** e envolvendo parte imaginary — mostra que `ConditionalExpression` não se limita a
desigualdades reais. Para usar em código, trate a condição como objeto lógico opaco e resolva com
`Reduce[cond, Reals]` quando quiser uma forma real.

Caso ainda mais simples, com parte real apenas:

```mathematica
Integrate[x^p, {x, 0, 1}, GenerateConditions -> True]   (* -> ConditionalExpression[(1 + p)^(-1), Re[p] > -1] *)
```

Ou seja, a condição usa sempre a **parte real** do expoente complexo (`Re[p]`, não `Abs[p]`).

### Exemplo 7 — `Product` sob as duas políticas

```mathematica
Product[1/k, {k, 1, n}]                                   (* -> n!^(-1)  (sem condição) *)
Product[1/k, {k, 1, n}, GenerateConditions -> True]        (* -> ConditionalExpression[n!^(-1), Element[n, Integers] && n >= 1] *)
Product[r k, {k, 1, n}, GenerateConditions -> True]       (* -> ConditionalExpression[r^n*Gamma[1 + n], Element[n, Integers] && n >= 1] *)
Product[(1 - 1/n^2), {n, 2, Infinity}, GenerateConditions -> True]  (* -> 1/2  (nenhuma condição gerada) *)
```

Note a última linha: quando a condição é trivialmente satisfeita (produto numérico convergente), o kernel
**não** embrulha. Ou seja, `GenerateConditions -> True` não garante a presença de `ConditionalExpression` —
seu código deve lidar com os dois formatos (`If[Head[res] === ConditionalExpression, ...]`).

### Exemplo 8 — `Limit` também condiciona

```mathematica
Limit[r^n, n -> Infinity]                            (* -> ConditionalExpression[0, Log[r] < 0] *)
Limit[r^n, n -> Infinity, GenerateConditions -> True] (* -> ConditionalExpression[0, Log[r] < 0] *)
Limit[x^p, x -> 0, GenerateConditions -> True]       (* -> ConditionalExpression[0, p > 0] *)
```

Detalhe curioso verificado: a condição aparece como **`Log[r] < 0`**, não como `Abs[r] < 1`. É equivalente
para `r > 0`, mas menos legível e não cobre `r` negativo/complexo explicitamente. Aqui o padrão (`Automatic`)
já dá o resultado condicionado, tal como em `Integrate`.

### Exemplo 9 — `Series` NÃO tem a opção (e a aceita em silêncio)

```mathematica
Options[Series]   (* -> {Analytic -> True, Assumptions :> $Assumptions, SeriesTermGoal -> Automatic} *)
Series[1/(1 - x), {x, 0, 2}, GenerateConditions -> True]
```

**Saída:** `SeriesData[x, 0, {1, 1, 1}, 0, 3, 1]` — sem mensagem de opção desconhecida (contrastando com
`Sum::optx: Unknown option NoSuchOption in ...`). Conclusão: em `Series` a chave é consumida/ignorada
quietamente; não confunda "aceitou" com "respeitou". Verificação complementar feita:
a chave `GenerateConditions` não comparece em `Keys[Options[Series]]` → `False`.

A condição de validade em séries vive em outro lugar: a variável/ponto e a ordem, e a detecção de polos aparece
como termos Laurent (doc `SeriesBigOArithmetic.md`, Exemplo 6).

### Exemplo 10 — `AsymptoticSolve`: a opção é inerte (e não há `ConditionalExpression`)

```mathematica
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}]                              (* -> {} *)
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}, GenerateConditions -> True]   (* -> {} *)
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}, GenerateConditions -> False]  (* -> {} *)
AsymptoticSolve[x^2 + y^2 == 1, {y, 1}, {x, 0, 3}, GenerateConditions -> True] (* -> {{y -> 1 - x^2/2}}, Head -> List *)
```

Todas as políticas devolvem o mesmo: o vazio do caso paramétrico vem do parâmetro, **não** da opção. O que
resolve é dar o ponto explicitamente em função do parâmetro:

```mathematica
AsymptoticSolve[y^2 - a == x, {y, Sqrt[a]}, {x, 0, 2}]
```

**Saída:** `{{y -> Sqrt[a] + x/(2*Sqrt[a]) - x^2/(8*a^(3/2))}}` — série em `x/Sqrt[a]`, sem condição.
Ou seja, em `AsymptoticSolve` o mecanismo de condições simplesmente não existe; o retorno é sempre uma `List`
de regras (verificado: `Head` → `List`).

### Exemplo 11 — aninhamento: a condição desaparece nas camadas internas

```mathematica
Sum[Sum[r^k, {k, 0, m}], {m, 0, 2}, GenerateConditions -> True]
```

**Saída:** `3 + 2*r + r^2`

Como os limites externos são numéricos (0..2), a soma colapsa e a condição sobre `m` deixa de existir.
Lição: `GenerateConditions` só produz conteúdo quando há **parâmetros livres** na expressão final; resultados
totais numerizados nunca vêm conditionados. Análogo em `Integrate`:
`Integrate[Sin[a x], {x, 0, Pi}, GenerateConditions -> True]` → `(1 - Cos[a*Pi])/a`, sem condição visível.

### Exemplo 12 — interseção com divergência declarada (`::div`, `::idiv`)

Condição ausente ≠ divergência detectada. Os mecanismos são independentes:

```mathematica
Sum[1/n, {n, 1, Infinity}]     (* -> Sum::div: Sum does not converge. + chamada inalterada *)
Integrate[1/x, {x, 0, 1}]      (* -> Integrate::idiv: Integral of - does not converge on {0, 1}. *)
Integrate[1/x, {x, -1, 1}, PrincipalValue -> True]   (* -> 0 *)
```

Ou seja: `GenerateConditions` informa **quando** o resultado vale; as mensagens `::div`/`::idiv` informam
**que não há resultado**. E `PrincipalValue -> True` (das outras três opções de `Integrate`, junto com
`Assumptions`, `GenerateConditions`, `GeneratedParameters`) contorna a divergência simples e devolve `0`
(o valor principal de Cauchy).

### Exemplo 13 — descarga de condições em pipeline (receita recomendada)

```mathematica
res = Integrate[Exp[-a x], {x, 0, Infinity}];           (* ConditionalExpression[a^(-1), Re[a] > 0] *)
val = If[Head[res] === ConditionalExpression, First[res], res];
Simplify[val, a > 0]
```

Resultado esperado e coerente com os casos acima: `a^(-1)`. Padrão geral: sempre normalize o retorno antes de
usá-lo, pois a forma depende do operador e de sua política padrão.

---

## Peculiaridades

1. **Os padrões não são uniformes.** `Sum`/`Product` → `False`; `Integrate`/`Limit` → `Automatic` (que age como
   `True`). Código genérico sobre "somatórios" precisa normalizar a forma do retorno.
2. **`GenerateConditions -> True` nem sempre adiciona condição** (produtos numéricos convergentes, somas com
   limites totalmente numéricos, integrais elementares). Teste `Head[res] === ConditionalExpression`.
3. **Valores-inválidos da opção são ignorados silenciosamente** (`MaybeTrue`, etc.), diferentemente de opções
   inexistentes que produzem `<func>::optx`. Silêncio ⇒ não conte com validação.
4. **Em `AsymptoticSolve` a opção é inerte**: testado `True`/`False`/`Automatic`/padrão no caso
   `y² == x + a`, todos devolvendo `{}`; quem destrava o caso paramétrico é dar `y0` explícito
   (`{y, Sqrt[a]}` → série em `x/Sqrt[a]`). Em nenhum caso sai `ConditionalExpression`.
5. **`Series` não possui a opção**, mas não reclama: aceite silencioso sem efeito (Exemplo 9). Confie apenas
   em `Options[func]`/`Keys[Options[func]]` para saber se algo é suportado.
6. **Condições podem ser disjunções complexas** (`Im[a] != 0 || Re[a] >= 0`) ou formas pouco óbvias
   (`Log[r] < 0` em `Limit`). Normalifique com `Reduce[cond, Reals]` ou `Refine`.
7. **`Assumptions` vs `GenerateConditions`**: hypotheses resolvem para dentro (e podem forçar `::div`);
   a opção expõe para fora. A combinação recomendada: `GenerateConditions -> True` para descobrir, depois
   `Assumptions` para fixar e obter resposta limpa.
8. **Divergência é canal separado** (`Sum::div`, `Product::div`, `Integrate::idiv`), com retorno da chamada
   inalterada — não é exceção capturável por `Check[..., msg]` sem especificar a tag.
9. **`ConditionalExpression` tem 2 campos** acessíveis por `First`/`Last`; use isso em vez de parse textual.
10. **Somas/produtos paramétricos infinitos** podem não fechar **mesmo** com a condição certa
    (`Product[q^n,{n,1,Infinity},Assumptions->Abs[q]<1]` permanece inerte — doc `ProductSymbolic.md`).

---

## Funcoes relacionadas

- `SumSymbolic.md` — somas simbólicas; política padrão `False` e mensagens `Sum::div`.
- `ProductSymbolic.md` — produtos; mesma lista de opções, espelho de `Sum`.
- `Integrate.md`, `IntegrateWithOptions.md` — integrais; padrão `Automatic`, opção extra `PrincipalValue`.
- `Limit.md` — limites conditioned (`Log[r] < 0`).
- `AsymptoticSolve.md` — caso em que a opção é contraproducente.
- `SeriesBigOArithmetic.md` / `SeriesAtInfinity.md` — séries, onde a opção não existe.
- `ConditionalExpression`, `Refine`, `Simplify[..., assump]`, `Reduce`, `Assuming` — manipulação/descarte das condições.
- `Assumptions`, `$Assumptions` — variável global lida por todos estes operadores (campo `Assumptions :> $Assumptions`).
- `Regularization`, `VerifyConvergence` — opções vizinhas de `Sum`/`Product` que tratam divergência
  (detalhes e inoperância em 12.3 nos docs citados).