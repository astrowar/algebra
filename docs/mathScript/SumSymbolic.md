# SumSymbolic — `Sum` com limites simbólicos, hipóteses e divergência

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`. Existência confirmada por
`MemberQ[Names["System`*"], "Sum"]` → `True` (**não** usar `ValueQ`, que devolve `False`).

---

## O que faz

`Sum[f, {n, nmin, nmax}]` é o somatório com avaliação **simbólica**:

- limites numéricos finitos → valor exato (`Sum[k,{k,1,5}]` → `15`);
- limite superior **simbólico** → forma fechada em função especial (`HarmonicNumber[n]`);
- limite `Infinity` → tenta soma fechada: constantes zeta, `E`, logaritmos;
- não converge → mensagem `Sum::div` e a chamada é **devolvida inalterada** (não é erro fatal).

É a ferramenta usada nos docs vizinhos para fechar soluções de recorrências acumuladas (ver `RSolve.md`)
e, quando `GenerateConditions -> True`, para expor a região de convergência como `ConditionalExpression`
(ver doc dedicado `GenerateConditions.md`).

---

## Sintaxe e tipos

Assinaturas aceitas (todas verificadas):

```mathematica
Sum[f, {n, nmin, nmax}]              (* finita, limites numéricos ou simbólicos *)
Sum[f, {n, m}]                       (* -> n = m .. Infinity *)
Sum[f, {n, 1, Infinity}]             (* infinita *)
Sum[f, {i, ...}, {j, ...}]           (* aninhada/múltipla *)
Sum[f, {n, 1, nmax}, opts...]        (* Assumptions / GenerateConditions / ... *)
```

| Item | Formas verificadas |
|---|---|
| sumando | inteiro, racional, potência (`x^n`), função especial (`Floor`, `Pochhammer`), outra soma |
| limites | inteiros (`{k,1,5}`), símbolos (`{k,0,m}`), `Infinity`, 2-args `{k,m}` (= até ∞) |
| resultado | ver tabela abaixo |

Tipos observados de resultado: inteiro racional, expressão elementar (`E^x`, `-Log[2]`),
função especial (`Zeta[p]`, `HarmonicNumber[n]`, `Pochhammer`), `ConditionalExpression[...]`,
ou a própria chamada `Sum[...]` inexata (caso divergente).

Detecção de falha: `MatchQ[res, Sum[__, ___]]` → `True` exatamente quando o somatório **não** fechou.

---

## Opcoes

`Options[Sum]` — saída literal do kernel:

```
{Assumptions :> $Assumptions, GenerateConditions -> False, GeneratedParameters -> None,
 Method -> Automatic, Regularization -> None, VerifyConvergence -> True}
```

### Assumptions (padrão `$Assumptions`)
Hipóteses sobre parâmetros. Não apenas enriquece a resposta: **decide entre dar resposta e abortar**.

```mathematica
Sum[r^n, {n, 0, Infinity}]                                -> (1 - r)^(-1)          (* SEM condição *)
Sum[r^n, {n, 0, Infinity}, Assumptions -> Abs[r] < 1]     -> (1 - r)^(-1)
Sum[1/n^p, {n, 1, Infinity}]                              -> Zeta[p]               (* região formal *)
Sum[1/n^p, {n, 1, Infinity}, Assumptions -> p > 1]        -> Zeta[p]
Sum[1/n^p, {n, 1, Infinity}, Assumptions -> 0 < p <= 1]   -> Sum::div + retorno inalterado
```

Note o padrão **otimista**: sem hypothesis, `Sum[r^n,{n,0,Infinity}]` responde `1/(1-r)` mesmo para `|r| >= 1`.
A hypothesis só é *necessária* quando o kernel precisa escolher um ramo — caso contrário ele ignora-a
(`Assumptions -> p > 1` dá exatamente o mesmo `Zeta[p]` do caso sem hypothesis).

### GenerateConditions (padrão **False**)
Quando `True`, a resposta é embrulhada em `ConditionalExpression[val, cond]`:

```mathematica
Sum[r^n, {n, 0, Infinity}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[(1 - r)^(-1), Abs[r] < 1]`

Mesmo efeito em somas finitas com limite simbólico (condição de validade dos índices):

```mathematica
Sum[r^k, {k, 0, m}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[(-1 + r^(1 + m))/(-1 + r), Element[m, Integers] && m >= 0]`

```mathematica
Sum[a^(n-k) b^k, {k, 0, n}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[(a^(1+n) - b^(1+n))/(a - b), a != 0 && a != b && Element[n, Integers] && n >= 0]`

Observação crítica: valores **inválidos** são ignorados silenciosamente.
`Sum[k, {k, 1, n}, GenerateConditions -> MaybeTrue]` → `(n*(1 + n))/2`, sem nenhuma mensagem.

### GeneratedParameters (padrão `None`)
Nome para constantes arbitrárias geradas na soma. Verificado:
`Sum[C[k], {k, 1, n}, GeneratedParameters -> a]` → a chamada volta **inalterada**
(`Sum[C[k], {k, 1, n}, GeneratedParameters -> a]`), porque o sumando passa a ser interpretado como constante gerada.
Padrão `None` significa "não gerar nenhum".

### Regularization (padrão `None`)
Em 12.3 **não salva somas divergentes elementares**:

```mathematica
Sum[(-1)^n, {n, 1, Infinity}, Regularization -> "Abelian"]
```

**Saída:** `Sum::div: Sum does not converge.` e a chamada inalterada — idêntico ao padrão.
`Regularization -> Grandi` também falha (`Sum[n,{n,1,Infinity}]` → `Sum::div`). Ou seja: o canhoto existe
nas opções mas não produz Abel/Cesàro nesta versão.

### VerifyConvergence (padrão `True`)
Com `False` desliga a checagem e devolve o **limite dos produtos parciais** quando ele existir:

```mathematica
Product[1/k, {k, 1, Infinity}, VerifyConvergence -> False]     (* análogo: -> 0 *)
Sum[1/n^p, {n, 1, Infinity}, VerifyConvergence -> False]       -> Zeta[p]
```

### Mensagens exatas capturadas

| Chamada | Mensagem literal | Retorno |
|---|---|---|
| `Sum[1/n, {n, 1, Infinity}]` | `Sum::div: Sum does not converge.` | `Sum[n^(-1), {n, 1, Infinity}]` |
| `Sum[1/n^p, {n,1,Infinity}, Assumptions -> 0<p<=1]` | `Sum::div: Sum does not converge.` | chamada completa, com as options impressas dentro |
| `Sum[(-1)^n, {n,1,Infinity}]` | `Sum::div: Sum does not converge.` | inalterado |
| `Sum[k]` (1 argumento) | `Sum::argmu: Sum called with 1 argument; 2 or more arguments are expected.` | inalterado |
| `Sum[k, {k, 1, n}, NoSuchOption -> 1]` | `Sum::optx: Unknown option NoSuchOption in Sum[k, {k, 1, n}, NoSuchOption -> 1].` | inalterado |
| faixa inválida (`p<=1`) | `Sum::div` | ver acima |

O retorno divergente mostra **como o kernel normalizou a entrada**: `Sum[1/n^p,...]` aparece como
`Sum[n^(-p), {n, 1, Infinity}, Assumptions -> Inequality[0, Less, p, LessEqual, 1]]` — útil para depurar
por que uma hypothesis foi reinterpretada.

---

## Exemplos verificados

### Exemplo 1 — série zeta(2)

```mathematica
Sum[1/n^2, {n, 1, Infinity}]
N[%, 18]
```

**Saídas:** `Pi^2/6` e `1.64493406684822643647241516664602518955``18.`

### Exemplo 2 — séries exponenciais fechadas

```mathematica
Sum[1/n!, {n, 0, Infinity}]      -> E
Sum[x^n/n!, {n, 0, Infinity}]    -> E^x
```

Note que o segundo caso devolve `E^x` **sem** nenhuma condição sobre `x` (converte para todo `x` complexo,
portanto a condição seria trivial — coerente com `GenerateConditions -> False` por padrão).

### Exemplo 3 — série condicional convergente

```mathematica
Sum[(-1)^n/n, {n, 1, Infinity}]                             -> -Log[2]
Sum[(-1)^n/n, {n, 1, Infinity}, GenerateConditions -> True] -> -Log[2]
```

Sem `Sum::div`: converge condicionalmente, e `GenerateConditions` não acrescenta nada visível.
Contraste com `Sum[(-1)^n, ...]` (Exemplo 10), que diverge.

### Exemplo 4 — limite superior simbólico → número harmônico

```mathematica
Sum[1/k, {k, 1, n}]                                  -> HarmonicNumber[n]
Sum[1/k, {k, 1, n}, GenerateConditions -> True]      -> ConditionalExpression[HarmonicNumber[n], Element[n, Integers] && n >= 1]
```

Este é o padrão típico de soluções de recorrências (`a[n] = a[n-1] + 1/n`).

### Exemplo 5 — geométrica finita com limite simbólico

```mathematica
Sum[r^k, {k, 0, m}]
```

**Saída:** `(-1 + r^(1 + m))/(-1 + r)`

Forma válida também para `r = 1` no limite algébrico? Não — há polo real em `r = 1`; o kernel não avisa
(a menos de `GenerateConditions -> True`, que devolve apenas a condição de índice, ver seção de opções).

### Exemplo 6 — somas aninhadas

```mathematica
Sum[Sum[1, {k, 1, n}], {n, 1, 5}]     -> 15
```

Interpretado como soma dupla triangular (`Σ_{n=1..5} n`). Trocar os limites externos por símbolos exige
hipótese de positividade para o kernel responder de forma limpa.

### Exemplo 7 — funções de piso no sumando

```mathematica
Sum[Floor[k/2], {k, 1, 7}]     -> 12
```

Verificação manual: 0+1+1+2+2+3+3 = 12 ✔. Somas com `Floor`/`Ceiling`/`Mod` fecham quando o limite é finito.

### Exemplo 8 — divergência explícita (série harmônica)

```mathematica
Sum[1/n, {n, 1, Infinity}]
```

**Saída:** mensagem `Sum::div: Sum does not converge.` e depois `Sum[n^(-1), {n, 1, Infinity}]`.

Importante: **não é exceção**. O script continua rodando; o valor é a própria expressão simbólica.
Código defensivo: envolva em `Quiet`/`Check` ou teste `Head[res] === Sum` antes de usar o resultado.

### Exemplo 9 — auto-referência nos limites (quirk real)

```mathematica
Sum[k, {k, 1, k}]
```

**Saída:** `(k*(1 + k))/2`

Ou seja, o kernel aplica a fórmula de Gauss usando o símbolo `k` também como limite superior, ignorando o
choque de nomes. Resultado matematicamente sem sentido — sempre use nome distinto para o índice e o limite.

### Exemplo 10 — oscilante divergente

```mathematica
Sum[(-1)^n, {n, 1, Infinity}]
```

**Saída:** `Sum::div: Sum does not converge.` + chamada inalterada. Nenhum regularization em 12.3 salva (§ Regularization).

### Exemplo 11 — divergência sob hypothesis contra-testada

```mathematica
Sum[1/n^p, {n, 1, Infinity}, Assumptions -> 0 < p <= 1]
```

**Saída:** `Sum::div: Sum does not converge.` e retorno
`Sum[n^(-p), {n, 1, Infinity}, Assumptions -> Inequality[0, Less, p, LessEqual, 1]]`.

Este é o uso mais valioso de `Assumptions`: transformar uma resposta enganosa (`Zeta[p]`) em um fracasso
explícito e auditável.

### Exemplo 12 — condição de convergência exposta via `Zeta` paramétrica

```mathematica
Sum[1/n^p, {n, 1, Infinity}]                          -> Zeta[p]                     (* otimista *)
Sum[1/n^p, {n, 1, Infinity}, GenerateConditions->True] -> ConditionalExpression[Zeta[p], Re[p] > 1]
```

Comparação direta entre as duas políticas de resposta — o núcleo conceitual deste doc e de `GenerateConditions.md`.

---

## Peculiaridades

1. **Padrão otimista.** Sem flags, `Sum` responde como se a convergência existisse
   (`1/(1-r)` sem `Abs[r]<1`; `Zeta[p]` sem `Re[p]>1`). Para produção, prefira `GenerateConditions -> True`
   ou fixe `Assumptions`.
2. **Divergência não é erro.** `Sum::div` + chamada devolvida. Teste `MatchQ[res, Sum[__, __]]` para detectar.
3. **`Assumptions` pode mudar a política**, não só a forma: com hypothesis incompatível você ganha
   `Sum::div`; sem ela ganha `Zeta[p]`.
4. **Opções com valor inválido são silenciosas** (`GenerateConditions -> MaybeTrue`, `Method -> X`); opções
   **desconhecidas** produzem `Sum::optx`. Não conte com aviso para validar valores.
5. **`Regularization` inoperante em 12.3** para somas elementares divergentes.
6. **Índice e limite podem colidir** (Exemplo 9) — nunca reutilize a mesma letra.
7. **Limites normalizados nas mensagens**: `Sum[k,{k,1,n}]` pode aparecer como `Sum[k,{k,1,n}]` ou com
   ordens de argumentos reorganizadas (`a[-1+n]`); compare com `SameQ` depois de `StandardForm`, não literalmente.
8. **Resultados em função especial exigem `FunctionExpand`/`FullSimplify`** para formas elementares
   (`HarmonicNumber[n]`, `Zeta[p]`, `Pochhammer`).
9. **Parêntheses/linhas longas em `.wls`:** mantenha uma expressão por linha e prefira atribuições
   intermediárias; chamadas muito longas com muitas opções já provocaram parsing estranho do `-file`.

---

## Funcoes relacionadas

- `GenerateConditions.md` — opção tratada como conceito próprio, cruzando `Sum`/`Integrate`/`Product`.
- `Integrate` (doc `Integrate.md`) — análogo integral; seu padrão de `GenerateConditions` é `Automatic`,
  portanto **mais** condicionado que o `Sum`.
- `Product` (doc `ProductSymbolic.md`) — espelho multiplicativo; `Options[Product]` é idêntica à de `Sum`.
- `SeriesCoefficient`, `SeriesData` (doc `SeriesBigOArithmetic.md`) — coeficientes de somas de potências.
- `RSolve`/`RecurrenceTable` (doc `RSolve.md`) — somas acumuladas como solução de recorrência.
- `NSum`, `NSumValues` — versão numérica, sem tentativa de forma fechada; útil para verificar divergência.
- `Limit`, `AsymptoticSolve` — comportamento assintótico do somatório parcial.
- `Zeta`, `HarmonicNumber`, `PolyLog`, `QPolyGamma` — funções especiais que aparecem nos resultados fechados.