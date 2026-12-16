# SeriesAtInfinity — expansão de séries em torno de `x -> Infinity`

Ambiente verificado: **WolframScript kernel 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Saídas reais de scripts `.wls` executados com `-file`; campos internos lidos com `InputForm`.
Existência confirmada por `MemberQ[Names["System`*"], "Series"]` → `True`.

---

## O que faz

`Series[f, {x, Infinity, n}]` expande `f` em potências de `1/x` ao redor do ponto infinito, produzindo um
`SeriesData` cujo segundo campo é literalmente `Infinity`:

```mathematica
InputForm[List @@ Series[Sqrt[x^2 + x], {x, Infinity, 3}]]
```

**Saída:** `{x, Infinity, {1, 1/2, -1/8, 1/16, -5/128}, -1, 4, 1}`

Leitura dos campos (estrutura documentada em `SeriesBigOArithmetic.md`): variável `x`, ponto `Infinity`,
coeficientes `{1, 1/2, -1/8, 1/16, -5/128}` associados às potências de `nmin = -1` a `nmax-1 = 3`, passo 1.
Ou seja:

```
Sqrt[x^2+x] ≈ x + 1/2 - 1/(8x) + 1/(16x^2) - 5/(128x^3)
```

O ponto central deste doc é **onde isso funciona e onde não funciona**: o mecanismo só expande funções cujo
comportamento em ∞ é uma série em potências puras de `1/x`. Funções como `Log`, `Tanh`, `Sin`, `Gamma`
devolvem objetos parciais com `SeriesData` aninhado dentro — úteis, mas não "expandidos".

---

## Sintaxe e tipos

```mathematica
Series[f, {x, Infinity, n}]         (* potências de 1/x até ordem n *)
Series[f, {x, -Infinity, n}]        (* também aceito; ver Exemplo 9 *)
Normal[Series[f, {x, Infinity, n}]] (* polinômio em 1/x legível *)
Limit[expr, x -> Infinity]          (* complemento: só o valor limitesco *)
Series[expr /. x -> 1/u, {u, 0, n}] (* substituição manual u = 1/x: caminho alternativo *)
```

Tipos observados de resultado, três classes distintas:

| Classe | Exemplo verificado | Head do resultado |
|---|---|---|
| Expansão completa | `Series[1/(x^2+1), {x,Infinity,4}]` | `SeriesData` limpo |
| Coeficiente simbólico dentro | `Series[Log[1+x], {x,Infinity,3}]` | `SeriesData` com `Log[x]` no campo 3 |
| Não expandida | `Series[Tanh[x], {x,Infinity,3}]` | `Tanh[SeriesData[...]]` (função sobre série) |

A terceira classe é a mais importante na prática: **o resultado continua tendo o head da função original**,
portanto `Normal[]` nele não faz o que se espera.

---

## Opcoes

Não há opção específica de infinito: valem as de `Series` (saída literal verificada):

```
Options[Series] -> {Analytic -> True, Assumptions :> $Assumptions, SeriesTermGoal -> Automatic}
```

### Analytic (padrão `True`)
Funções não analíticas voltam inalteradas e em silêncio. Verificado em 0 (`Series[Abs[x],{x,0,3}]` → `Abs[x]`);
no ponto infinito o efeito equivalente aparece como a **terceira classe** da tabela acima
(`Tanh[SeriesData[...]]`, `Sin[SeriesData[...]]`, `E^SeriesData[...]`) — sem mensagem nenhuma.

### Assumptions (padrão `$Assumptions`)
É a alavanca relevante em ∞ para ramos e sinais: funções com `Log`/raiz dependem do sinal de `x` quando o
ponto é `-Infinity` (Exemplo 12). Fixar `Assumptions -> x > 0` (ou `< 0`) evita ambiguidade de ramo.
Nos casos elementares testados sem hypothesis, o kernel respondeu normalmente (sem aviso de ambiguidade).

### SeriesTermGoal (padrão `Automatic`)
Ao contrário do comportamento verificado em torno de 0 (doc `SeriesBigOArithmetic.md`, Exemplo 9), **aqui ele
age**: `Series[Sqrt[x^2+x], {x, Infinity, 6}, SeriesTermGoal -> 3]` devolve termos até `x^-6` com coeficientes
exatos (Exemplo 10 abaixo).

### Chaves desconhecidas
`Series` **não reclama** de opções que não estão na lista:

```mathematica
Series[Exp[x], {x, 0, 3}, NoSuchOption -> 1]
```

**Saída:** `SeriesData[x, 0, {1, 1, 1/2, 1/6}, 0, 4, 1]` — cálculo normal, **sem** mensagem `Series::optx`
(diferente de `Sum`, `Product`, `RSolve` e `AsymptoticSolve`, onde a opção desconhecida gera `<func>::optx`).
Ou seja: em `Series` qualquer chave extra é absorvida quietamente; ordens negativas também não geram erro
(devolvem série vazia ou o termo líder, Exemplo 11).

Nota: `GenerateConditions` não está em `Options[Series]`, mas é aceito silenciosamente
(ver `GenerateConditions.md`, Exemplo 9) — presença na chamada não implica suporte.

---

## Exemplos verificados

### Exemplo 1 — radicais fracionários (`span = 3`)

```mathematica
Series[Surd[x^2 + x + 1, 3], {x, Infinity, 3}]
```

**Saída:** `SeriesData[x, Infinity, {1, 0, 0, 1/3, 0, 0, 2/9, 0, 0, -13/81}, -2, 10, 3]`

Detalhe interessante: `nmin = -2`, `nmax = 10`, `span = 3`. As potências são
`(-2)/3, (-2+1)/3, …` em unidades de terços — o expoente global efetivo vai de `-2/3` a `8/3`. É exatamente o
comportamento esperado de `(x² + x + 1)^(1/3) = x^(2/3)(1 + … )`: o termo dominante é `x^(2/3)`.
Números racionais aparecem com periodicidade 3 porque só potências múltiplas de `x^{-1}` entram após fatorar `x^(2/3)`.

### Exemplo 2 — razão racional: expansão polinomial em `1/x`

```mathematica
Normal[Series[(x^3 + 2x)/(x^2 - 1), {x, Infinity, 2}]]
```

**Saída:** `3/x + x`

Verificação algébrica direta: `(x³+2x)/(x²−1) = x + 3x/(x²−1) = x + 3/x + O(x^-3)` ✔. Caso clássico em que
`Series` em ∞ devolve parte polynomial + correção decrecente.

### Exemplo 3 — raiz com série decrecente completa

```mathematica
InputForm[List @@ Series[Sqrt[x^2 + x], {x, Infinity, 3}]]
```

**Saída:** `{x, Infinity, {1, 1/2, -1/8, 1/16, -5/128}, -1, 4, 1}`

Cinco coeficientes para potências `x^1, x^0, x^-1, x^-2, x^-3` — note que o primeiro expoente é **+1**,
porque `nmin` conta potências de `1/x` e a série começa em `x`.

### Exemplo 4 — constantes transcendentes surgem naturalmente

```mathematica
InputForm[List @@ Series[ArcTan[x], {x, Infinity, 2}]]      (* -> {x, Infinity, {Pi/2, -1}, 0, 3, 1} *)
Normal[Series[ArcTan[x], {x, Infinity, 2}]]                  (* -> Pi/2 - x^(-1) *)
```

`= π/2 − 1/x + O(x^-3)` ✔ (consistente com `arctan x = π/2 − arctan(1/x)`). Este é o caso em que a
expansão em ∞ é *mais informativa* que em 0.

### Exemplo 5 — racional puro

```mathematica
InputForm[Normal[Series[1/(x^2 + 1), {x, Infinity, 4}]]]
```

**Saída:** `-x^(-4) + x^(-2)`

`= 1/x² − 1/x⁴` ✔ (série geométrica em `1/x²`). Termos ímpares ausentes, como esperado.

### Exemplo 6 — LIMITAÇÃO: `Log` não expande (coeficiente simbólico dentro do campo 3)

```mathematica
InputForm[List @@ Series[Log[1 + x], {x, Infinity, 3}]]
```

**Saída:** `{x, Infinity, {Log[x], 1, -1/2, 1/3}, 0, 4, 1}`

O campo 3 contém literalmente `Log[x]` como "primeiro coeficiente": `log(1+x) = log x + 1/x − 1/(2x²) + 1/(3x³)`.
É correto, mas **não é uma série em potências puras** — há um termo logarítmico. Consequências práticas:
`SeriesCoefficient` deixa de ser previsível e comparações com outras funções falham. O truque padrão é usar a
identidade antes:

```mathematica
Limit[Log[1 + x] - Log[x], x -> Infinity]     (* -> 0 *)
```

Que confirma `log(1+x) − log x → 0`, ou seja, o termo problemático é assintoticamente desprezível frente a
constante e pode ser removido à mão antes de pedir série.

### Exemplo 7 — LIMITAÇÃO: `Tanh` (e funções ímpares limitadas) simplesmente não expande

```mathematica
Series[Tanh[x], {x, Infinity, 3}]
```

**Saída real:** `Tanh[SeriesData[x, Infinity, {1}, -1, 4, 1]]`

O kernel aplicou `Tanh` a uma série-base `1/x` em vez de produzi-la expandida. Nada errado matematicamente
(`Tanh(∞) = 1`), mas o objeto não é um `SeriesData` utilizável: `Normal[%]` não colapsa e
`SeriesCoefficient` não se aplica. Mesmo padrão aparece em compostos exponenciais/oscilatórios:

```mathematica
Series[Exp[-x] Sin[x], {x, Infinity, 3}]
```

**Saída:** `E^SeriesData[x, Infinity, {-1}, -1, 4, 1]*Sin[SeriesData[x, Infinity, {1}, -1, 4, 1]]`

Alerta: `Series[Sin[x], {x, Infinity, 2}]` → `Sin[SeriesData[x, Infinity, {1}, -1, 3, 1]]` — `sin x` oscila em
∞, logo **não existe** expansão assintótica em potências de `1/x`; o comportamento honesto do kernel é devolver
a função aplicada à série. Teste de detecção: `MatchQ[res, _SeriesData]` → `False`.

### Exemplo 8 — LIMITAÇÃO parcial: funções especiais devolvem produto de séries

```mathematica
Series[Gamma[x], {x, Infinity, 2}]
```

**Saída:** `E^SeriesData[x, Infinity, {-1 + Log[x]}, -1, 3, 1]*SeriesData[x, Infinity, {Sqrt[2*Pi], 0, Sqrt[Pi/2]/6}, 1, 5, 2]`

Reconstruindo: Stirling `Γ(x) ≈ √(2π)·x^{x−1/2}·e^{−x}`, codificado como `E^{log x − 1 + …}` vezes uma série
com `span = 2`. Está correto, mas usa `span = 2` (meia potência) e mantém `Log[x]` dentro do expoente.
Outros casos observados:

```mathematica
Series[Zeta[x], {x, Infinity, 2}]   -> 1 + E^SeriesData[x, Infinity, {-Log[2]}, -1, 3, 1]
Series[Erf[x],  {x, Infinity, 2}]   -> 1 + E^SeriesData[x, Infinity, {-1}, -2, 3, 1]*SeriesData[x, Infinity, {-(1/Sqrt[Pi])}, 1, 3, 1]
```

Os três mostram o mesmo padrão: **parte constante + expoente com série/log dentro**. Para usar numericamente
é preciso converter com `Normal`, `PowerExpand` ou trocar a variável (Exemplo 9 / workaround abaixo).

### Exemplo 9 — workaround canônico: substituir `u = 1/x`

Quando a expansão direta falha por conter `Log[x]` ou `Tanh[x]`, expanda na origem usando a substituição:

```mathematica
InputForm[Normal[Series[Log[1 + 1/u], {u, 0, 3}] /. u -> 1/x]]
```

**Saída:** `SeriesData[x^(-1), 0, {Log[x], 1, -1/2, 1/3}, 0, 4, 1]`

Note o efeito colateral real: a variável do resultado virou `x^(-1)`, e o kernel **reescreveu os coeficientes
usando `x` original** (`Log[x]` reaparece). Portanto o truque resolve a forma, mas não apaga o logaritmo —
ele está na estrutura, não só no rótulo. Compare com o caso `ArcTan`, onde a identidade `π/2 − arctan(1/x)`
resolve de verdade (Exemplo 4).

Razões decrescentes também funcionam bem com este caminho:

```mathematica
InputForm[Normal[Series[Log[1 + x]/x, {x, Infinity, 3}]]]
```

**Saída:** `-1/2*1/x^3 + x^(-2) + Log[x]/x`

Mesmo conteúdo do Exemplo 6 reorganizado; o termo `Log[x]/x` é visível e domina sobre `1/x²` (decai mais lento) —
informação útil quando se monta uma estimativa assintótica.

### Exemplo 10 — `SeriesTermGoal` aqui **funciona** (e aumenta a precisão)

```mathematica
Normal[Series[Sqrt[x^2 + x], {x, Infinity, 6}, SeriesTermGoal -> 3]]
```

**Saída:** `1/2 + 33/(2048*x^6) - 21/(1024*x^5) + 7/(256*x^4) - 5/(128*x^3) + 1/(16*x^2) - 1/(8*x) + x`

Contraste forte com o doc `SeriesBigOArithmetic.md`, onde `SeriesTermGoal -> 3` em ordem 8 foi ignorado. Aqui o
resultado tem termos até `x^-6` com coeficientes exatos (`33/2048` etc.), ou seja, o controle de terminação age
sobre o algoritmo interno de expansão em ∞. Impresso fora de ordem (da ordem mais alta para a baixa) — use
`Collect[%, 1/x]` se precisar de leitura ordenada.

### Exemplo 11 — ordens degeneradas e termo líder isolado

```mathematica
InputForm[List @@ Series[1/(x - 1), {x, Infinity, 2}]]   (* -> {x, Infinity, {1, 1}, 1, 3, 1} *)
InputForm[List @@ Series[Exp[1/x], {x, Infinity, 0}]]    (* -> {x, Infinity, {1}, 0, 1, 1} *)
```

Primeiro: `1/(x−1) = 1/x + 1/x²` ✔ (`nmin = 1`, dois coeficientes). Segundo: ordem 0 devolve apenas o termo
dominante `{1}` — a série-truncatura em ordem zero retorna a constante líder sem erro. Utiliza-o para obter o
leading asymptotics rapidamente.

### Exemplo 12 — infinito negativo

```mathematica
InputForm[Normal[Series[1/(1 + x), {x, -Infinity, 3}]]]
```

**Saída:** `x^(-3) - x^(-2) + x^(-1)`

Sinais idênticos ao caso `+Infinity` (potências pares/ímpares de `1/x` com os mesmos coeficientes), pois a
expansão é algébrica. Diferença apenas conceitual: em funções com ramo/logaritmo, `x -> -Infinity` exige
hipótese de sinal (`Assumptions -> x < 0`).

---

## Peculiaridades

1. **Três resultados possíveis**, e só o primeiro é propriamente uma série: `SeriesData` limpo; `SeriesData` com
   coeficiente simbólico (`Log[x]`); ou função aplicada a `SeriesData` (`Tanh[...]`, `Sin[...]`, `E^[...]`).
   Teste rápido: `MatchQ[res, _SeriesData]` e depois `FreeQ[res, SeriesData]`.
2. **`Normal` não resolve a terceira classe.** `Normal[Tanh[SeriesData[...]]]` permanece engomado; é preciso
   reescrever a expressão (identidades trigonométricas/exponenciais) ou trocar variável.
3. **`span` diferente de 1 é normal em ∞** (`Surd` → `span 3`, `Gamma` → `span 2`). Os expoentes efetivos são
   `nmin/span ... `; ler sempre combinando `nmin`, `span`.
4. **`SeriesTermGoal` age aqui** (Exemplo 10), diferentemente do caso em 0 testado no doc de álgebra de `O`.
5. **Ordem 0 não é erro**: devolve o termo líder isolado.
6. **`Infinity` negativo funciona** para funções racionais, mas com `Log`/raízes o sinal importa
   (ramo complexo) — fixe `Assumptions`.
7. **Mensagem observada ao misturar pontos incompatíveis em aritmética entre séries**:
   `Series::icm: Series in x to be combined have unequal expansion points 0 and 1.`
   Ao combinar expansões em ∞ com expansões em 0 você esbarra exatamente nisso.
8. **Coeficientes podem sair fora de ordem** na impressão (Exemplo 10); não assuma monôtonia visual.
9. **Parêntheses longas em `.wls`:** prefira `sd = Series[...]` numa linha e `Print[InputForm[sd]]` noutra;
   expressões únicas muito longas já causaram problemas de parsing com `-file`.

---

## Funcoes relacionadas

- `Series` / `SeriesData` / `SeriesDataQ` — mecanismo base (campos detalhados em `SeriesBigOArithmetic.md`).
- `Normal`, `SeriesCoefficient` — extração de termos; inúteis na terceira classe (§ Peculiaridades 2).
- `AsymptoticSolve.md` — alternativa quando `y` é implícito e a expansão em ∞ não fecha.
- `Limit`, `SeriesTermGoal`-like via `Series` — para o comportamento limite sem série completa.
- `Expand`, `Collect[expr, 1/x]` — reordenação legível das potências decrecentes.
- `FunctionExpand`, `PowerExpand` — para desmontar `E^SeriesData[...]` e `Log` dentro de expoentes.
- `Stirling`-related: `Gamma`, `LogGamma`, `Erf`, `Zeta` — casos parciais documentados no Exemplo 8.
- `ComposeSeries.md` — composição de séries quando o argumento interno é ele próprio `SeriesData`.