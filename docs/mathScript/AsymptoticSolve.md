# AsymptoticSolve — solução assintótica de equações implícitas (incl. Puiseux)

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`.

Confirmação de existência (**sem `ValueQ`, que devolve `False` aqui**):

```mathematica
MemberQ[Names["System`*"], "AsymptoticSolve"]      (* True *)
Options[AsymptoticSolve]                           (* lista completa abaixo *)
Select[Names["System`*"], StringMatchQ[ToString[#], "*RSolve*"] &]
(* -> {AsymptoticRSolveValue, RSolve, RSolveValue} — vizinho direto é AsymptoticRSolveValue *)
```

---

## O que faz

`AsymptoticSolve[eq, {y, y0}, {x, x0, ord}]` resolve **implicitamente** a equação `eq(x,y) = 0` ao redor de um
ponto conhecido `{y, y0}` quando `x = x0`, e devolve a série de `y` em potências de `(x − x0)` até ordem `ord`.

É o complemento natural de `Series`: quando `y` não está explícito (`x² + y² = 1`), `Series[y, ...]` não existe,
mas `AsymptoticSolve` sim. Retorna **sempre uma lista de ramos**, porque a equação pode ter várias soluções
que coincidem no ponto dado:

```mathematica
AsymptoticSolve[y^2 == x, {y, 0}, {x, 0, 4}]
```

**Saída:** `{{y -> -Sqrt[x]}, {y -> Sqrt[x]}}`

Dois ramos (raízes quadrada), cada um com sua própria série — e note que são séries de **Puiseux**
(expoente `1/2`), não Taylor. Este é o caso canônico do doc.

Casos em que não encontra série simples retornam **`{}`** (lista vazia), sem mensagem alguma — limitação real
documentada nos Exemplos 7 e 8, e crucial para código defensivo (`First[...]` sobre `{}` dispara erro).

---

## Sintaxe e tipos

```mathematica
AsymptoticSolve[eq, {y, y0}, {x, x0, ord}]        (* forma básica, 3 args *)
AsymptoticSolve[eq, {y, y0}, {x, x0, ord}, opts]  (* forma com opções, 4 args *)
```

Tipos observados:

| Argumento | Formas verificadas | Observação |
|---|---|---|
| `eq` | igualdade algébrica; `Exp[y] == x`; `Sin[y] == x`; `Log[y] == x` | aceita funções transcendentes |
| `{y, y0}` | par `{função-dependente, valor}`; `y0` pode ser ≠ 0 | `{y,1}`, `{y,2}`, `{y,0}` testados |
| `{x, x0, ord}` | `x0` numérico (0 ou 1 testados); `ord` inteiro ≥ 0 | `x0 = Infinity` → `{}` (Exemplo 12) |
| retorno | `{{y -> série}, {y -> outra}}` | sempre lista de listas |

Aridade esperada: **3 ou 4 argumentos**. Verificado com chamada de 1 argumento:

```
AsymptoticSolve::argtu: AsymptoticSolve called with 1 argument; 3 or 4 arguments are expected.
```

E com segunda especificação malformada (`{{y,0}}` em vez de `{y,0}`):

```
AsymptoticSolve::ivar: 0 is not a valid variable.
```

ou seja, ele tenta interpretar o elemento interno como variável — mensagem pouco informativa para esse erro.

---

## Opcoes

`Options[AsymptoticSolve]` — saída literal do kernel:

```
{Assumptions :> $Assumptions, Direction -> Automatic, GenerateConditions -> Automatic,
 Method -> Automatic, PerformanceGoal :> $PerformanceGoal, SeriesTermGoal -> Automatic}
```

### Assumptions (padrão `$Assumptions`)
Não observado alterar resultados nos casos elementares testados (círculo, cúbica, `Exp[y] == x`).

### Direction (padrão `Automatic`)
Aceita valores inteiros sem reclamação:

```mathematica
AsymptoticSolve[y^2 == x, {y, 0}, {x, 0, 2}, Direction -> 1]
```

**Saída:** `{{y -> -Sqrt[x]}, {y -> Sqrt[x]}}` — idêntico ao padrão. Sem efeito visível nos testes.

### GenerateConditions (padrão `Automatic`)
Atenção: **não produz `ConditionalExpression`** e não altera resultados nos casos testados:

```mathematica
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}]                                  (* -> {} *)
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}, GenerateConditions -> True]      (* -> {} *)
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}, GenerateConditions -> False]     (* -> {} *)
AsymptoticSolve[y^2 == x + a, {y, 0}, {x, 0, 2}, GenerateConditions -> Automatic] (* -> {} *)
```

Todas as quatro políticas devolvem `{}`: o vazio vem do **parâmetro simbólico `a`**, não da opção
(teste controlado). Em compenso, com ponto explícito dependente do parâmetro a solução sai:

```mathematica
AsymptoticSolve[y^2 - a == x, {y, Sqrt[a]}, {x, 0, 2}]
```

**Saída:** `{{y -> Sqrt[a] + x/(2*Sqrt[a]) - x^2/(8*a^(3/2))}}`

E sem parâmetro a opção é inocua: `GenerateConditions -> True` em `x² + y² = 1` devolve `{{y -> 1 - x^2/2}}`
com `Head` → `List`. Conclusão prática: a opção não interfere; o que destrava casos paramétricos é fornecer
`y0` explícito em função do parâmetro.

### PerformanceGoal (padrão `$PerformanceGoal`)
Aceita `"Speed"` sem mensagem; `Head` do resultado continua `List`, mesmo conteúdo nos testes.

### SeriesTermGoal (padrão `Automatic`)
Também inoperante em 12.3 para cortar termos:

```mathematica
AsymptoticSolve[x^2 + y^2 == 1, {y, 1}, {x, 0, 6}, SeriesTermGoal -> 3]
```

**Saída:** `{{y -> 1 - x^2/2 - x^4/8 - x^6/16}}` — série completa até `x^6`, ignorando o pedido de 3 termos.
Igual ao comportamento observado em `Series` (ver `SeriesBigOArithmetic.md`, Exemplo 9). Controle a ordem
apenas pelo terceiro campo de `{x, x0, ord}`.

### Method (padrão `Automatic`)
Sem mensagens capturadas para valores arbitrários; teste `Method -> Foo` não produziu aviso nem mudança
visível no caso `y^2 == x` (devolveu as duas raízes normalmente). Diferente de `RSolve`, onde opção
desconhecida gera `RSolve::optx`.

### Mensagens exatas capturadas

| Chamada inválida | Mensagem literal | Retorno |
|---|---|---|
| `AsymptoticSolve[y^2 == x]` (1 arg) | `AsymptoticSolve::argtu: AsymptoticSolve called with 1 argument; 3 or 4 arguments are expected.` | inexato |
| `AsymptoticSolve[y^2==x, {y,0}, {x,0,2}, Nope -> 1]` | `AsymptoticSolve::optx: Unknown option Nope in AsymptoticSolve[y^2 == x, {y, 0}, {x, 0, 2}, Nope -> 1].` | inexato |
| `AsymptoticSolve[y^2==x, {{y,0}}, {x,0,2}]` | `AsymptoticSolve::ivar: 0 is not a valid variable.` | inexato |
| ponto que **não** satisfaz a equação (`{y,2}` no círculo) | *(nenhuma)* | `{}` |

A última linha é a mais perigosa da API: erro de modelagem vira lista vazia silenciosa.

---

## Exemplos verificados

### Exemplo 1 — círculo (ramo superior)

```mathematica
AsymptoticSolve[x^2 + y^2 == 1, {y, 1}, {x, 0, 3}]
AsymptoticSolve[x^2 + y^2 == 1, {y, 1}, {x, 0, 5}]
```

**Saídas:** `{{y -> 1 - x^2/2}}` e `{{y -> 1 - x^2/2 - x^4/8}}`

`= sqrt(1 - x²) = 1 − x²/2 − x⁴/8 − …` ✔ (binomial de Newton). Ordem 3 e ordem 5 dão o mesmo polinômio
até `x²` mais o termo `x⁴` na segunda — só aparecem potências pares, pois a solução é par em `x`.

### Exemplo 2 — verificação por resíduo (receita recomendada)

Monte a série, substitua na equação e meça a ordem do resíduo:

```mathematica
sol = First[AsymptoticSolve[x^2 + y^2 == 1, {y, 1}, {x, 0, 5}]];
InputForm[List @@ Series[((y /. sol)^2 + x^2 - 1), {x, 0, 6}]]
```

**Saída:** `SeriesData[x, 0, {1/8}, 6, 7, 1]`

Resíduo `= x⁶/8`, isto é `O(x⁶)` — exatamente o esperado para uma solução correta até ordem 5 (o próximo termo
da expansão é `−x⁶/16`, e o resíduo quadraticamente vem em ordem superior). Esta checagem é o teste unitário
ideal para qualquer uso de `AsymptoticSolve` em pipeline.

### Exemplo 3 — cúbica (simétrico ao círculo, grau 3)

```mathematica
AsymptoticSolve[x^3 + y^3 == 1, {y, 1}, {x, 0, 3}]
```

**Saída:** `{{y -> 1 - x^3/3}}`

`= (1 − x³)^{1/3} = 1 − x³/3 − …` ✔. Só aparece a potência `x³`: a curva é simétrica sob `x ↔ y`.

### Exemplo 4 — Puiseux: `y² = x`

```mathematica
AsymptoticSolve[y^2 == x, {y, 0}, {x, 0, 4}]
```

**Saída:** `{{y -> -Sqrt[x]}, {y -> Sqrt[x]}}`

Dois ramos, expoente `1/2` — Puiseux puro. Não há série de Taylor em `x = 0` (a derivada diverge), e o kernel
resolve mesmo assim. Avaliação numérica de um ramo em `x = 0.5` para `y² = 2x`:

```mathematica
N[AsymptoticSolve[y^2 == 2x, {y, 0}, {x, 0, 2}][[2]] /. x -> 0.5]
```

**Saída:** `{y -> 1.0000000000000002}` (= √2 ✔, com erro de ponto flutuante típico).

### Exemplo 5 — Puiseux cúbico: três ramos

```mathematica
AsymptoticSolve[y^3 == x, {y, 0}, {x, 0, 4}]
```

**Saída:** `{{y -> x^(1/3)}, {y -> -((-1)^(1/3)*x^(1/3))}, {y -> (-1)^(2/3)*x^(1/3)}}`

Três ramos em expoente `1/3`, escritos com raízes complexas principais (`(-1)^(1/3)`, `(-1)^(2/3)`). Aqui a
série **não é truncada pela ordem pedida** (cada ramo é um único monômio), o que é correto: a solução é
exatamente `x^{1/3}`.

Coeficiente ≠ 1 dentro da raíz não quebra nada:

```mathematica
AsymptoticSolve[y^2 == 2 x, {y, 0}, {x, 0, 2}]
```

**Saída:** `{{y -> -(Sqrt[2]*Sqrt[x])}, {y -> Sqrt[2]*Sqrt[x]}}`

### Exemplo 6 — ponto de expansão com `y0 ≠ 0` e múltiplos ramos

```mathematica
AsymptoticSolve[y^2 - y - x == 0, {y, 1}, {x, 0, 2}]     (* -> {{y -> 1 + x - x^2}} *)
AsymptoticSolve[y^2 - 5y + 6 == x, {y, 2}, {x, 0, 2}]    (* -> {{y -> 2 - x + x^2}} *)
AsymptoticSolve[y^2 - 5y + 6 == x, {y, 3}, {x, 0, 2}]    (* -> {{y -> 3 + x - x^2}} *)
```

Os dois últimos casos mostram que **o segundo argumento escolhe o ramo**: a equação tem raízes `y = 2` e `y = 3`
em `x = 0`, e cada chamado devolve a série do ramo escolhido — nunca ambos de uma vez. Se você quer todos,
chame duas vezes (verificado: `{{...}}, {{...}}` separadamente).

Verificação do primeiro: `(1+x−x²)² − (1+x−x²) − x`, expandido e reexpandido:

```mathematica
s = First[AsymptoticSolve[y^2 - y - x == 0, {y, 1}, {x, 0, 2}]];
InputForm[List @@ Series[Expand[(y /. s)^2 - (y /. s) - x], {x, 0, 4}]]
```

**Saída:** `{x, 0, {-2, 1}, 3, 5, 1}` — resíduo `-2x³ + x⁴`, isto é `O(x³)` ✔, coerente com a ordem pedida 2.
À mão: `(1+x−x²)² = 1 + 2x − x² − 2x³ + x⁴`, subtraindo `(1+x−x²)` e depois `x` resta `-2x³ + x⁴`. ✔

### Exemplo 7 — LIMITAÇÃO: `{}` em sistema degenerado

```mathematica
AsymptoticSolve[y^3 - x y - x == 0, {y, 1}, {x, 0, 3}]
```

**Saída:** `{}`

Sem mensagem. Em `x = 0` a equação dá `y³ = 0`, raiz tripla: ponto singular (derivada parcial em `y` nula),
onde não existe série de Potências simples — o teorema da função implícita falha. Por isso o `{}`.
Testado também com `ord = 2`: mesmo `{}`.

### Exemplo 8 — LIMITAÇÃO: `{}` quando a equação não é algébrica-polinomial na forma esperada

```mathematica
AsymptoticSolve[1/(1 + y) + y == x, {y, 1}, {x, 1, 3}]
```

**Saída:** `{}`

Outro caso de singularidade local: em `y = 1`, `∂/∂y [1/(1+y) + y] = −1/4 + 1 = 3/4 ≠ 0`, então a solução
analítica *existe*; o `{}` aqui é limitação do resolvedor em 12.3, não matemática. Alternativa trabalhável:
multiplicar por `(1+y)` para tornar polinomial
(`1 + (1+y)y − x(1+y) = 0`) e tentar novamente, ou usar `Series`+`InverseSeries`.

### Exemplo 9 — transcendentais funcionam bem

```mathematica
AsymptoticSolve[Exp[y] == x, {y, 0}, {x, 1, 3}]
```

**Saída:** `{{y -> -1 - (-1 + x)^2/2 + (-1 + x)^3/3 + x}}`

Reescrevendo com `u = x − 1`: `log(1+u) = u − u²/2 + u³/3` e o termo `+ x` compensa o deslocamento — o kernel
entrega a série em potências de `(x−1)` com o termo linear escrito como `x` (forma não normalizada).
Conferência numérica verificada em `x = 1.1`:

```mathematica
Normal[y /. First[AsymptoticSolve[Exp[y] == x, {y, 0}, {x, 1, 3}]]] /. x -> 1.1
N[Log[1.1], 20]
```

**Saídas:** `0.09533333333333327` contra `0.09531017980432493` — erro ≈ `2.3·10⁻⁵`, consistente com truncamento
em ordem 3 de uma série alternada em `u = 0.1`.

Outros transcendentais verificados:

```mathematica
AsymptoticSolve[Log[y] == x, {y, 1}, {x, 0, 3}]   (* -> {{y -> 1 + x + x^2/2 + x^3/6}} *)
AsymptoticSolve[Sin[y] == x, {y, 0}, {x, 0, 3}]   (* -> {{y -> x + x^3/6}} *)
AsymptoticSolve[y^3 + y == x, {y, 0}, {x, 0, 3}]  (* -> {{y -> x - x^3}} *)
AsymptoticSolve[y^3 - y - x == 0, {y, 1}, {x, 0, 3}] (* -> {{y -> 1 + x/2 - (3*x^2)/8 + x^3/2}} *)
```

Note `Sin[y] == x` → `y = arcsen x = x + x³/6` ✔; e a última é exatamente a resolução Cardano-local em torno de
`y = 1` para `y³ − y = x`. Todos estes casos **funcionam**, mostrando que o `{}` dos Exemplos 7–8 é sobre
singularidades/formas específicas, não sobre transcendenciais.

### Exemplo 10 — dependência implícita de `x` dentro da expressão

```mathematica
AsymptoticSolve[x + y == Sin[x], {y, 0}, {x, 0, 3}]
```

**Saída:** `{{y -> -1/6*x^3}}`

Como `y = sin x − x = −x³/6 + O(x⁵)` ✔. Caso importante verificado: pedir **ordem menor** que a do termo líder
**não** devolve `{}`, e sim a série cortada em zero:
`AsymptoticSolve[x + y == Sin[x], {y, 0}, {x, 0, 2}]` → `{{y -> 0}}`. Logo `{}` só ocorre nos casos das seções
Limitações / ponto inválido.

### Exemplo 11 — opções realmente testadas

```mathematica
AsymptoticSolve[y^2 == x, {y, 0}, {x, 0, 2}, Method -> Foo]
AsymptoticSolve[y^2 == x, {y, 0}, {x, 0, 2}, PerformanceGoal -> "Speed"]
```

**Saída (ambas):** `{{y -> -Sqrt[x]}, {y -> Sqrt[x]}}` — sem mensagem e sem mudança de conteúdo.
Ou seja, valores arbitrários de `Method`/`PerformanceGoal` são aceitos quietamente; nenhum aviso de
"método desconhecido" existe nesta versão.

### Exemplo 12 — ponto infinito devolve `{}`

```mathematica
AsymptoticSolve[y^2 == x, {y, 0}, {x, Infinity, 2}]
```

**Saída:** `{}`

Para expansões em torno de ∞ use `SeriesAtInfinity.md` (`Series[f, {x, Infinity, n}]`) ou troque `x → 1/u`.
`AsymptoticSolve` é estritamente local em torno de um `x0` finito.

---

## Peculiaridades

1. **Retorno é SEMPRE uma lista** (`{{y -> ...}}`), mesmo com um ramo só; e pode ser `{}`. Nunca faça
   `First@AsymptoticSolve[...]` sem antes checar `res =!= {}`.
2. **`{}` é o modo de falha silencioso.** Nas quatro situações observadas (ponto singular triplo, forma racional
  complicada, ponto que não satisfaz a equação, `x0 = Infinity`) não há mensagem nenhuma. Escreva
  `If[res === {}, warn, ...]`.
3. **Ramo escolhido explicitamente pelo par `{y, y0}`**; ramos diferentes exigem chamadas diferentes
   (Exemplo 6). Não há opção "todos os ramos".
4. **Puiseux é suportado de verdade** (`y^2 == x` → `±Sqrt[x]`; `y^3 == x` → 3 ramos de expoente 1/3), mas as
   expressões saem com potências complexas (`(-1)^(1/3)`); use `PowerExpand`/`FullSimplify` para leitura.
5. **`GenerateConditions` é inerte** (verificado nas três políticas) e nunca produz `ConditionalExpression`;
   quem destrava casos paramétricos é escolher `y0` explícito em função do parâmetro.
6. **`SeriesTermGoal` é ignorado** (mesmo bug de `Series` em 12.3): controle a ordem só por `ord`.
7. **Ordem menor que a ordem do termo líder dá série-zero**, não `{}`: `x + y == Sin[x]` com `ord = 2`
   devolve `{{y -> 0}}` (verificado). `{}` fica restrito às situações singulares/listadas acima.
8. **Forma de saída não normalizada**: termos lineares podem aparecer como `x` em vez de `(-1 + x)`
   (Exemplo 9). Normalize com `Collect[expr, x]` ou `Series[expr, {x, x0, ord}]` depois de substituir.
9. **Erros de aridade/spec dão mensagens pouco úteis** (`AsymptoticSolve::ivar: 0 is not a valid variable.`
   para `{{y,0}}` mal aninhado).
10. **Checagem automática recomendada**: monte o resíduo com `Series[resíduo, {x,x0,ord+1}]` e confira se o
    primeiro expoente é `≥ ord+1` (receita do Exemplo 2).

---

## Funcoes relacionadas

- `Series`, `SeriesData` (docs `SeriesBigOArithmetic.md`, `SeriesAtInfinity.md`) — base das séries devolvidas.
- `SeriesAtInfinity.md` — alternativa para expansões em ∞, onde `AsymptoticSolve` devolve `{}`.
- `InverseSeries` — reversal manual quando `AsymptoticSolve` falha (Exemplo 8 trabalhada).
- `Solve`, `Reduce` — solução exata; `AsymptoticSolve` é o análogo assintótico local.
- `Limit`, `SeriesCoefficient` — verificação pontual do resíduo.
- `ImplicitD`-style: `Dt`, `D` com equação implícita — derivação termo a termo como checagem independente.
- `AsymptoticRSolveValue` — vizinho em nome e em escopo (recorrências assintóticas), confirmado em `Names`.
- `FunctionExpand`, `PowerExpand`, `Collect` — normalização das formas com `(-1)^(1/3)` e termos não centrados.