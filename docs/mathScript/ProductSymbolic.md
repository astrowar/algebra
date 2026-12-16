# ProductSymbolic — produtos fechados (finitos simbólicos, telescópicos e infinitos)

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`. Existência confirmada por
`MemberQ[Names["System`*"], "Product"]` → `True` (**nunca** `ValueQ`, que devolve `False`).

---

## O que faz

`Product[f, {n, nmin, nmax}]` é o análogo multiplicativo de `Sum`:

- limites numéricos finitos → valor exato (`Product[n,{n,1,5}]` → `120`);
- limite superior **simbólico** → forma fechada quando existe (`n!`, potências, razão telescópica);
- infinito sem parâmetro livre → fechado se convergente (`Product[(1-1/n^2),{n,2,Infinity}]` → `1/2`);
- infinito com parâmetro → **não fecha**, mesmo com hypothesis; devolve a chamada inalterada;
- divergência → mensagem `Product::div` + chamada inalterada.

O suporte simbólico forte está nos **produtos finitos**; o infinito é tratamento de segundo grau (e às vezes
cai em `QPochhammer`). Por isso o padrão de uso prático é: produtize em `n` finito, depois tome limite com
`Limit` ou feche pela identidade conhecida.

---

## Sintaxe e tipos

Assinaturas verificadas:

```mathematica
Product[f, {n, nmin, nmax}]      (* finita *)
Product[f, {n, m}]               (* -> n = m .. Infinity *)
Product[f, {n, 1, Infinity}]     (* infinita *)
Product[f, {i, ...}, {j, ...}]   (* duplo/aninhado *)
Product[f, {n, 1, m}, opts...]   (* Assumptions / GenerateConditions / VerifyConvergence / ... *)
```

| Item | Formas verificadas |
|---|---|
| fator | inteiro (`n`), potência (`q^n`, `2^n`), razão (`n/(n+1)`), binomial-like (`(n-k)/k`) |
| limites | inteiros (`{n,1,5}`), símbolo (`{n,1,m}`), `Infinity`, 2-args `{n,m}` |
| resultado | `Integer`, potência de expoente triangular, `n!`, `Gamma[1+n]`, `Pochhammer[...]`, `QPochhammer[q,q]`, `ConditionalExpression[...]`, ou a chamada inalterada |

Exemplo verificado de aninhamento: `Product[Product[i*j, {j, 1, 3}], {i, 1, 3}]` → `46656`.
Detecção de falha: `MatchQ[res, Product[__, ___]]` → `True` quando não fechou.

---

## Opcoes

`Options[Product]` — saída literal do kernel, **espelho exato** da lista de `Sum`
(comparação verificada no doc `SumSymbolic.md`):

```
{Assumptions :> $Assumptions, GenerateConditions -> False, GeneratedParameters -> None,
 Method -> Automatic, Regularization -> None, VerifyConvergence -> True}
```

### Assumptions (padrão `$Assumptions`)
Testado exaustivamente no caso difícil (produto infinito com base paramétrica):

```mathematica
Product[q^n, {n, 1, Infinity}]
Product[q^n, {n, 1, Infinity}, Assumptions -> Abs[q] < 1]
```

**Saídas:** ambas devolvem a chamada **inalterada**, silenciosamente:
`Product[q^n, {n, 1, Infinity}]` e `Product[q^n, {n, 1, Infinity}, Assumptions -> Inequality[Abs[q], Less, 1]]`.

Este é o achado central do doc: **hypothesis não salva produto infinito paramétrico em 12.3**. Diferentemente
de `Sum`, onde `Assumptions -> Abs[r] < 1` produz `(1-r)^(-1)` sem condição explícita, aqui nem com a
hipótese certa o kernel responde. Não há mensagem — apenas silêncio.

### GenerateConditions (padrão `False`)
Funciona e expõe a condição de validade dos índices:

```mathematica
Product[1/k, {k, 1, n}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[n!^(-1), Element[n, Integers] && n >= 1]`

Com factor multiplicativo constante:

```mathematica
Product[r k, {k, 1, n}, GenerateConditions -> True]
```

**Saída:** `ConditionalExpression[r^n*Gamma[1 + n], Element[n, Integers] && n >= 1]`

Note a troca `n!` → `Gamma[1+n]` quando há fator externo: mesma coisa, escrita de forma diferente.
Casos numéricos convergentes **não** acrescentam condição:
`Product[(1 - 1/n^2), {n, 2, Infinity}, GenerateConditions -> True]` → `1/2` (sem `ConditionalExpression`).

Valores inválidos são ignorados em silêncio: `Product[k, {k, 1, n}, GenerateConditions -> MaybeTrue]` → `n!`,
sem mensagem.

### GeneratedParameters (padrão `None`)
Análogo ao de `Sum`; não observado gerar constantes nos casos testados (produtos não introduzem integração).

### Regularization (padrão `None`)
Novamente inoperante em 12.3:

```mathematica
Product[(-1)^n, {n, 1, Infinity}, Regularization -> "Abelian"]
```

**Saída:** `Product::div: Product does not converge.` + chamada inalterada — igual ao padrão.

### VerifyConvergence (padrão `True`)
Com `False` a checagem é desligada e o kernel devolve o **limite dos produtos parciais**, quando existir:

```mathematica
Product[1/k, {k, 1, Infinity}, VerifyConvergence -> False]
```

**Saída:** `0`

Matematicamente defensável: os produtos parciais são `1/n!` → `0`. Este é o uso mais surpreendente da opção —
transformar uma divergência sinalizada em `0`. Para somas o análogo não muda nada visível
(`Sum[1/n^p,{n,1,Infinity},VerifyConvergence->False]` → `Zeta[p]`, igual ao padrão).

### Mensagens exatas capturadas

| Chamada | Mensagem literal | Retorno |
|---|---|---|
| `Product[n, {n, 1, Infinity}]` | `Product::div: Product does not converge.` | `Product[n, {n, 1, Infinity}]` |
| `Product[4n²/(n²−1), {n, 2, Infinity}]` | `Product::div: Product does not converge.` | chamada inalterada (**divergência genuína**, verificada por produto parcial — Exemplo 5) |
| `Product[(-1)^n, {n,1,Infinity}]` | `Product::div: Product does not converge.` | inalterado |
| `Product[k, {k,1,3}, Nope -> 1]` | `Product::optx: Unknown option Nope in Product[k, {k, 1, 3}, Nope -> 1].` | inalterado |

As mensagens repetem a chamada **normalizada** (`a[-1+n]`-style em recursões), útil para depurar.

---

## Exemplos verificados

### Exemplo 1 — produto finito numérico

```mathematica
Product[n, {n, 1, 5}]        -> 120
Product[2^n, {n, 0, 5}]      -> 32768
```

Verificação: `5! = 120` ✔; `2^(0+1+…+5) = 2^15 = 32768` ✔.

### Exemplo 2 — limite superior simbólico (fatorial)

```mathematica
Product[k, {k, 1, n}]
```

**Saída:** `n!`

Identidade verificada automaticamente:

```mathematica
Simplify[Product[k, {k, 1, n}] == n!, Element[n, Integers] && n >= 0]
```

**Saída:** `True`

### Exemplo 3 — produto geométrico finito

```mathematica
Product[q^n, {n, 1, m}]       -> q^((m*(1 + m))/2)
Product[r^k, {k, 0, n}]       -> r^((n*(1 + n))/2)
```

Expoente triangular `m(m+1)/2` ✔. Note a assimetria sutil entre as duas formas: `q^n` de 1 a `m` e `r^k` de 0 a `n`
dão a *mesma* fórmula porque o termo `q^0 = 1` é neutro. Comparação com `Sum`: análogo direto é
`Sum[n*k, {k,1,n}]`-like → veja `SumSymbolic.md`.

### Exemplo 4 — produto telescópico

```mathematica
Product[n/(n + 1), {n, 1, m}]
```

**Saída:** `(1 + m)^(-1)`

Telescopia clássica: `Π_{n=1..m} n/(n+1) = 1/(m+1)` ✔. Checagem automática:

```mathematica
Simplify[Product[k/(k + 1), {k, 1, n}] == 1/(n + 1), n > 0 && Element[n, Integers]]
```

**Saída:** `True`

### Exemplo 5 — divergência real confirmada por produto parcial

```mathematica
Product[4*n^2/(n^2 - 1), {n, 2, Infinity}]
```

**Saída:** `Product::div: Product does not converge.` e a chamada devolvida inalterada.

Antes de assumir que se trata de um falso negativo, testei o produto parcial:

```mathematica
N[Product[4 n^2/(n^2 - 1), {n, 2, 2000}], 10]
```

**Saída:** `6.5877266038527891059664657383``10.*^1203` — cresce sem limite. Logo `Product::div` está
**correto**: o fator é `4n²/((n−1)(n+1)) = (2n/(n−1))·(2n/(n+1))`, e `Π 2n/(n−1)` já contém `2^(N-1) N!`.

Receita de auditoria usada aqui: calcule `N[Product[f, {n, nmin, N}] , 10]` para `N` grande antes de confiar
no verificador automático — em ambos os sentidos (falso positivo *e* falso negativo) ele depende da forma
algébrica do somando, não apenas da matemática.

A forma **corretamente escrita** do produto de Wallis fecha perfeitamente (Exemplo 6).

### Exemplo 6 — infinitos convergentes fechados (Wallis e Euler)

```mathematica
Product[4 n^2/(4 n^2 - 1), {n, 1, Infinity}]
```

**Saída:** `Pi/2`

Produto de Wallis na forma certa. Conferência numérica: produto parcial até 500 dá
`1.5700119093002986298``8.` contra `N[Pi/2, 8] = 1.5707963267948966193``8.` — converge lentamente mas bate ✔.
Comparação direta com o Exemplo 5: basta mover um único dígito no denominador (`n²−1` → `4n²−1`) para sair
da divergência para a forma fechada.

Outro infinito fechado:

```mathematica
Product[(1 - 1/n^2), {n, 2, Infinity}]
```

**Saída:** `1/2`

Fórmula de Euler: `Π_{n≥2}(1 − 1/n²) = 1/2` ✔ (parcial até 500 dá `0.501``8.`).

```mathematica
Product[(1 - 1/n^2), {n, 2, Infinity}, GenerateConditions -> True]
```

**Saída:** `1/2` — nenhuma condição adicional é gerada (o produto já converge absolutamente).

### Exemplo 7 — infinito com parâmetro NÃO fecha

```mathematica
Product[q^n, {n, 1, Infinity}]
Product[q^n, {n, 1, Infinity}, Assumptions -> Abs[q] < 1]
```

**Saídas:** as chamadas **inalteradas**, ambas, sem mensagem. Mesmo quando a resposta correta é óbvia
(`1/(1−q)` para `|q| < 1`, via soma geométrica dos expoentes). Compare com `Sum[r^n,{n,0,Infinity},
Assumptions -> Abs[r]<1]` → `(1-r)^(-1)`: `Sum` fecha, `Product` não.

Caminho alternativo verificado conceitualmente: some os expoentes e chame `Sum`/`Limit` sobre eles —
`Product[q^n,{n,1,m}]` → `q^(m(m+1)/2)` (Exemplo 3), então o infinito é só um `Limit[..., m -> Infinity]`.

### Exemplo 8 — `QPochhammer`: forma especial reconhecida

```mathematica
Product[1 - q^k, {k, 1, Infinity}]
```

**Saída:** `QPochhammer[q, q]`

O kernel reconhece o produto-q-Pochhammer formal `(q;q)_∞` e devolve o símbolo especializado, sem tentativa de
avaliar. É a única forma "infinita com parâmetro" que ele fecha — e fecha **como nome**, não como valor.
Para valores numéricos use `N[QPochhammer[q, q], 20]` com `q` numérico.

### Exemplo 9 — binomiais via `Pochhammer`

```mathematica
Product[(n - k)/k, {k, 1, m}]
```

**Saída:** `((-1)^m*Pochhammer[1 - n, m])/m!`

Resultado correto mas não elementar: contém `Pochhammer[1-n, m]` (que vale `(1-n)(2-n)…(m-n)` para inteiros) e
`(-1)^m`. Passar por `FunctionExpand`/`FullSimplify` com hipóteses inteiras converte para binomiais.

### Exemplo 10 — produtos aninhados/duplos

```mathematica
Product[Product[i*j, {j, 1, 3}], {i, 1, 3}]      (* -> 46656 *)
Product[Sum[k, {k, 1, m}], {m, 1, 4}]            (* -> 180 *)
```

Verificação do primeiro: `Π_i Π_j i j = (Π_i i)²·(Π_j j)³`? Calculando direto: interno `i³·3! = 6i³`;
externo `6³·(1·2·3)³ = 216·216 = 46656` ✔. Segundo: `Π_{m=1..4} m(m+1)/2 = 1·3·6·10 = 180` ✔ (soma triangular).

Produtos misturados com `Sum` funcionam bem quando todos os limites são numéricos; com limites simbólicos o
kernel tende a devolver a expressão inerte.

### Exemplo 11 — verificação simbólica automatizada (receita)

Padrão usado neste repo para validar fechamentos:

```mathematica
Simplify[Product[k/(k + 1), {k, 1, n}] == 1/(n + 1), n > 0 && Element[n, Integers]]   (* True *)
Simplify[Product[k, {k, 1, n}] == n!, Element[n, Integers] && n >= 0]                 (* True *)
```

Ambos `True`. Recomendação: sempre inclua `Element[n, Integers]` — sem ela o `Simplify` não consegue provar
identidades com `n!`/`Pochhammer` e devolve a equação sem reduzir.

### Exemplo 12 — opção desconhecida e valor inválido

```mathematica
Check[Product[k, {k, 1, 3}, Nope -> 1], "E_OPT"]
```

**Saída:** mensagem `Product::optx: Unknown option Nope in Product[k, {k, 1, 3}, Nope -> 1].` e a chamada
devolvida inexata ("E_OPT"). Contraste: opção válida com valor bobo (`GenerateConditions -> MaybeTrue`) passa
batido e devolve `n!` sem aviso (§ GenerateConditions).

---

## Peculiaridades

1. **Produtos infinitos com parâmetro não fecham**, nem com `Assumptions` corretas — devolvem a chamada
   inalterada em silêncio. Planeje o fluxo como "finito simbólico + `Limit`".
2. **Audite divergências com produto parcial.** `Product::div` estava correto no Exemplo 5 (crescimento
   verificado até `10^1203`), mas a fronteira entre "forma que fecha" e "forma que não fecha" é puramente
   algébrica: `4n²/(n²−1)` diverge e `4n²/(4n²−1)` vale `π/2`.
3. **`VerifyConvergence -> False` devolve o limite dos parciais** — inclusive `0` para produtos que decaem
   (`1/n!`). Útil para saber "para onde vai", perigoso para afirmar convergência.
4. **`Regularization` inoperante** em 12.3 (mesmo comportamento de `Sum`).
5. **Formas reconhecidas viram símbolos especializados**: `QPochhammer[q,q]`, `Pochhammer[...]`, `Gamma[1+n]`,
   `n!`. Faça `FunctionExpand` para voltar a forma elementar.
6. **Espelho exato das opções de `Sum`** — mesma lista, mesmas mensagens-análogas (`::optx`, `::div`), o que
   facilita memorizar: qualquer idiom de `Sum` funciona em `Product` e vice-versa.
7. **Divergência não é exceção**: teste `MatchQ[res, Product[__, __]]` para detectar falha.
8. **Índice vs limite**: não reutilize a letra (mesmo risco documentado em `SumSymbolic.md`).
9. **Sem mensagem para produto indefinido/inerte**: se o resultado volta com head `Product`, algo não fechou —
   e você não receberá aviso algum nesse caso (só em divergência declarada).

---

## Funcoes relacionadas

- `SumSymbolic.md` — análogo aditivo; opções e mensagens gêmeas.
- `GenerateConditions.md` — conceito transversal (`ConditionalExpression` em `Sum`/`Product`/`Integrate`).
- `Product`-adjacent: `Factorial`, `Binomial`, `Pochhammer`, `QBinomial`, `QPochhammer`, `Gamma`, `Beta`.
- `RSolve.md` — recorrências multiplicativas (`a[n] = n a[n-1]`) cujo fechamento natural é exatamente
  `Product[k,{k,1,n}] = n!` (o próprio `RSolve` devolve `Pochhammer`, ver lá).
- `SeriesCoefficient` / `SeriesBigOArithmetic.md` — produtos infinitos como geradores de séries (`1/(1-q)`).
- `Limit` — fechamento de produtos infinitos via produtos parciais simbólicos.
- `NProduct` — existe em `Names["System`*"]` (verificado: `True`) e é o análogo numérico; some logaritmos
  (`NSum[Log[f]]` + `Exp`) quando quiser diagnósticos mais informativos.
- `Times`, `Fold[Times, ...]` — alternativa programática quando o produto não fecha.