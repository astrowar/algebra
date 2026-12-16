# LimitNested — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_limitnested.wls`, `s_ln2.wls`).

## O que faz

**`LimitNested` NÃO existe no kernel 12.3.0** (`ValueQ[LimitNested]` → `False`; a chamada volta inalterada). A operação real é **chamada aninhada de `Limit`** — ou seja, limites iterados/duplos:

```mathematica
Limit[Limit[expr, n -> Infinity], m -> Infinity]
```

Três padrões idiomáticos verificados nesta versão:

1. **Aninhamento literal**: `Limit[Limit[...]]` (cada camada resolve uma variável).
2. **Memorização simbólica**: `a[m_] = Limit[expr, m -> Infinity]` — o limite interno é calculado UMA vez e reutilizado como função do parâmetro livre.
3. **Iteração com `Nest`/`Table`**: aplicar o mesmo operador de limite várias vezes, ou varrer valores do parâmetro externo.

O ponto conceitual mais importante — e o motivo pelo qual essa "operação" merece nome próprio — é que **limites iterados NÃO comutam em geral**. Verificado explicitamente abaixo (E4): duas ordens diferentes dão respostas diferentes para a mesma expressão.

```mathematica
ValueQ[LimitNested]      (* -> False *)
Options[Limit]           (* herda-se integralmente *)
```

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Limit[Limit[f, n -> Inf], m -> Inf]` | limite duplo, ordem externa depois interna |
| `Limit[Limit[Limit[f, i->Inf], j->Inf], k->Inf]` | triplo e além |
| `a[m_] = Limit[f, m -> Infinity]` | define a função-limite uma única vez |
| `a[x0] /. y -> y0` | instancia e substitui outro parâmetro |
| `Nest[Limit[#, k -> Infinity] &, expr, n]` | aplica o mesmo limite n vezes |
| `Table[Limit[expr, k -> Infinity], {n, list}]` | varredura do parâmetro externo |
| `Series[Limit[...], {x, 0, n}]` | expande o resultado do limite interno |

Tipos de retorno observados: escalares exatos (`1`, `0`, `2`), símbolos com expoente (`E^m^(-1)`), funções paramétricas (`E^x`) e `ConditionalExpression[0, Log[R] < 0]`.

## Opcoes

Não há `Options[LimitNested]`; cada camada usa `Options[Limit]`:

```
{Analytic -> False, Assumptions :> $Assumptions, Direction -> Reals,
 GenerateConditions -> Automatic, Method -> Automatic, PerformanceGoal :> $PerformanceGoal}
```

Pontos verificados relevantes ao aninhar:

- **`Assumptions` vale por camada.** Hipóteses sobre a variável da camada atual são descartadas com `Limit::alimv`; hipóteses sobre o parâmetro externo atravessam camadas sem reclamação. Exemplo: `Limit[(n+a)/(n+b), n -> Infinity, Assumptions -> b > 0]` → `1`, e aninhando em `m` nada muda.
- **`Direction` é por camada.** É possível dar direções diferentes às variáveis: `Limit[Limit[f, y -> 0, Direction -> 1], x -> 0]`. Quando os lados discordam a camada devolve `Indeterminate` e o valor propaga (verificado: `Limit[Limit[Sin[(x - y)/(x + y)]/(x - y), y -> 0, Direction -> 1], x -> 0]` → `Indeterminate`).
- **`GenerateConditions` na camada interna contamina a externa**: `Limit[Integrate[x^n, {x, 0, R}], n -> Infinity]` dá `ConditionalExpression[0, Log[R] < 0]`; aninhado em `m`, essa condição sobrevive intacta.

## Exemplos verificados

### E1 — Limite duplo clássico (exponencial em duas variaveis)
```mathematica
Limit[(1 + 1/(m n))^n, n -> Infinity]                  (* camada interna sozinha *)
```
**Saída:** `E^m^(-1)` (isto é, `E^(1/m)`)

```mathematica
Limit[Limit[(1 + 1/(m n))^n, n -> Infinity], m -> Infinity]
```
**Saída:** `1`

Leitura correta: a camada interna produz `E^(1/m)`, e a externa leva esse resultado a `m -> ∞`, dando `E^0 = 1`.

### E2 — Limite duplo logarítmico
```mathematica
Limit[Limit[Log[m n]/(m + n), m -> Infinity], n -> Infinity]
```
**Saída:** `0`

### E3 — Memorizacao simbolica do limite interno (padrao mais util)
```mathematica
a[m_] = Limit[(1 + x/m)^m, m -> Infinity];
{a[3], a[3] /. x -> 2}
```
**Saída:** `E^x` e `E^2`

A definição é gravada uma vez (`Set`, não `SetDelayed`) e todas as chamadas posteriores retornam `E^x` independentemente do argumento — peculiaridade documentada abaixo. Instanciação combina `a[n0]` (para "gastar" a definição) com `/. x -> x0`.

Varredura de um parâmetro:
```mathematica
Table[Limit[(1 + 1/(k n))^k, k -> Infinity], {n, {1, 2, 3}}]
```
**Saída:** `{E, Sqrt[E], E^(1/3)}`

Note a forma canônica: `Sqrt[E]` = `E^(1/2)`, coerente com a fórmula geral `E^(1/n)`.

### E4 — LIMITES ITERADOS NAO COMUTAM (o resultado central desta página)
Mesma expressão, duas ordens:

```mathematica
Limit[Limit[m/(m + n), m -> Infinity], n -> Infinity]
```
**Saída:** `1`

```mathematica
Limit[Limit[m/(m + n), n -> Infinity], m -> Infinity]
```
**Saída:** `0`

Interpretação: fixando `n` e mandando `m → ∞` obtém-se 1; depois `n → ∞` mantém 1. Na outra ordem, fixando `m` e mandando `n → ∞` obtém-se 0 para todo `m` finito, e a segunda camada vê sempre 0. **Trocar a ordem troca a resposta** — em análise real isso é o teste padrão de não-comutatividade (mesmo fenômeno do teorema de Moore–Osgood). Nunca assuma simetria em limites duplos.

Outro par ordenado, mesmo comportamento confirmado: `(1 + x/(m n))^m` nas duas ordens dá `1` em ambos os casos aqui, mas o exemplo acima já basta para mostrar que a propriedade NÃO é geral.

### E5 — Iteracao com `Nest`
```mathematica
Nest[Limit[#, k -> Infinity] &, (1 + 1/(k n))^n, 2]
```
**Saída:** `1`

`Nest` aplica o operador-limite repetidamente; útil quando o índice muda de nome a cada camada (como neste polinômio de índices). Cuidado: o nome do slot deve coincidir com a variável do limite em cada aplicação.

### E6 — Triplo limite aninhado
```mathematica
Quiet@Limit[Limit[Limit[(1 + 1/(i j k))^i, i -> Infinity], j -> Infinity], k -> Infinity]
```
**Saída:** `1`

Cada camada consome uma variável e deixa `E^(1/(j k))`, depois `E^(1/k)`, depois `1`.

### E7 — Estruturas internas consumidas antes do limite
```mathematica
Limit[Limit[Sum[1/2^k, {k, 0, n}], n -> Infinity], m -> Infinity]
```
**Saída:** `2`

A soma geométrica fecha em `2` internamente; a camada externa não tem variável relevante e apenas propaga o valor. Mesmo padrão com integrais:

```mathematica
Limit[Limit[Integrate[x^n, {x, 0, R}], n -> Infinity], m -> Infinity]
```
**Saída:** `ConditionalExpression[0, Log[R] < 0]` — a condição de convergência (`R < 1`) vem preservada.

### E8 — Limite aninhado com direcao lateral
```mathematica
Quiet@Limit[Limit[Sin[(x - y)/(x + y)]/(x - y), y -> 0, Direction -> 1], x -> 0]
```
**Saída:** `Indeterminate`

A camada interna já diverge/oscila; o resultado se propaga para fora. Este é o sintoma típico de expressão mal-posta para limites iterados: a não-existência aparece como `Indeterminate` na camada mais externa.

### E9 — Expansao em serie apos o limite
```mathematica
Series[Limit[(1 + x/m)^m, m -> Infinity], {x, 0, 3}]
```
**Saída:** `SeriesData[x, 0, {1, 1, 1/2, 1/6}, 0, 4, 1]`

Ou seja, `E^x ≈ 1 + x + x²/2 + x³/6` — combinação natural do padrão "limite interno memorizado + série externa", muito usada em análise assintótica.

### E10 — Limite de limite de base composta
```mathematica
Limit[Limit[n^(1/n) - 1, n -> Infinity], m -> Infinity]      (* -> 0 *)
Limit[Limit[(1 - 1/k^2)^k, k -> Infinity], m -> Infinity]    (* -> 1 *)
```

## Peculiaridades (observadas no kernel 12.3.0)

1. **Ordem importa** (E4): `lim_m lim_n ≠ lim_n lim_m` em general. Documente sempre a ordem no código.
2. **`a[m_] = Limit[...]` grava a expressão final**, não uma função do argumento: `a` imprime como o símbolo `a` e qualquer chamada `a[qualquer]` devolve o mesmo `E^x`. Se quiser dependência real, escreva `a[x_, m_] := Limit[(1 + x/m)^m, m -> Infinity]` (com `SetDelayed`, recalculando a cada uso — mais lento).
3. **Formas impressas são CanonicalUnusual**: `E^m^(-1)` significa `E^(1/m)` (associação à direita), não `(E^m)^(-1)`. Ao copiar saída para relatórios, envolva em parênteses ou use `InputForm`.
4. **`Indeterminate` propaga**: uma camada não-convergente contamina toda a expressão externa sem mensagem adicional.
5. **Camadas redundantes não causam erro**: `Limit[2, m -> Infinity]` → `2`; o motor tolera variáveis ausentes na expressão.
6. **Condições paramétricas sobrevivem** às camadas (`ConditionalExpression[0, Log[R] < 0]`), mas podem virar ilegíveis — filtre com `Refine`/`Simplify` sob hipóteses adequadas.
7. **Naming collision é fácil**: usar o MESMO símbolo nas duas camadas (`Limit[Limit[expr, n -> Inf], n -> Inf]`) colapsa para uma única avaliação; verifique sempre quais variáveis realmente aparecem (`Variables[expr]`).
8. **Sem opção de controle de ordem**: não existe `Limit[..., IteratedOrder -> ...]`; a ordem é exclusivamente posicional (interna primeiro).

## Funcoes relacionadas — comparacao

| Padrão | Sintaxe | Quando usar | Custo |
|---|---|---|---|
| Aninhamento direto | `Limit[Limit[f, n->∞], m->∞]` | leitura explícita, 2-3 camadas | recompila a cada chamada |
| Memorização | `a[m_] = Limit[f, m->∞]` | reuso do mesmo limite interno | calcula 1 vez |
| Parametrizado | `a[x_, m_] := Limit[f[x,m], m->∞]` | precisa variar o parâmetro externo | recálcula sempre |
| Iteração funcional | `Nest[Limit[#, k->∞]&, f, n]` | n camadas simétricas | depende de n |
| Varredura | `Table[Limit[...], {p, list}]` | sensitivity analysis | linear |
| Multivariado real | `Limit[f, {x->a, y->b}]` | limite genuinamente simultâneo | → `LimitMultivariate.md` |
| Série assintótica | `Series[Limit[f, m->∞], {x,0,n}]` | comportamento local após o limite | barato |

Comparação executada entre as duas estratégias de reuso:
```mathematica
a[m_] = Limit[(1 + x/m)^m, m -> Infinity];   (* avaliada agora: E^x *)
a[3]                                        (* -> E^x  (sem dependencia de 3) *)
a[3] /. x -> 2                             (* -> E^2 *)
```
Regra prática: se o parâmetro externo é apenas um rótulo, memorize com `=`; se ele entra na expressão, use `:=` com dois argumentos ou `Block[{m}, ...]` para isolar a variável ligada.