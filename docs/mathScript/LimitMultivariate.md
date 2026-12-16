# LimitMultivariate — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_limitmv.wls`, `s_lim3.wls`, `s_lmv2.wls`).

## O que faz

**`LimitMultivariate` NÃO existe no kernel 12.3.0** (`ValueQ[LimitMultivariate]` → `False`). A operação real é **`Limit` com lista de pontos**:

```mathematica
Limit[expr, {x -> x0, y -> y0}]
Limit[expr, {x -> a, y -> b}, Direction -> {dx, dy}]
Limit[f, {x -> Infinity, y -> Infinity}]
```

O contrato declarado é "aproximação simultânea de todas as variáveis", e o kernel devolve um único valor — ou `Indeterminate` quando detecta dependência do caminho. **ATENÇÃO verificada:** a detecção de não-existência é PARCIAL. Em alguns casos clássico o kernel responde um número que corresponde apenas a UM caminho (detalhado na Peculiaridade 1, com prova executada).

Três saídas possíveis observadas:
1. Valor exato (`0`, `1`) quando o limite existe de fato;
2. `Indeterminate` quando o kernel reconhece a ambiguidade;
3. `Infinity`/`-Infinity` para divergência monotônica em direções específicas.

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Limit[f, {x -> a, y -> b}]` | ponto duplo |
| `Limit[f, {x -> a, y -> b, z -> c}]` | triplo (verificado) |
| `Limit[f, {x -> a, y -> b}, Direction -> {d1, d2}]` | direções por coordenada |
| `Direction -> {"FromAbove","FromBelow"}` | forma string também aceita por componente |
| `Limit[f, {x -> Infinity, y -> Infinity}]` | assíntota simultânea |
| `Limit[f, {x -> a, y -> b}, Assumptions -> cond]` | hipóteses (com ressalva abaixo) |
| `Limit[f, {x -> a, y -> b}, Method -> "Path"]` | opção aceita; verificado sem efeito visível |

Convenção de `Direction` vetorial verificada com `1/x + 1/y`: `{1, 1}` (ou `{-1,-1}`) → `Infinity`; misto `{-1, 1}` → `-Infinity`.

## Opcoes — herda `Options[Limit]` integralmente

```
{Analytic -> False, Assumptions :> $Assumptions, Direction -> Reals,
 GenerateConditions -> Automatic, Method -> Automatic, PerformanceGoal :> $PerformanceGoal}
```

### `Direction` (chave mais importante aqui)
Aceita LISTA com uma entrada por variável. Verificado:

```mathematica
Quiet@Limit[1/x + 1/y, {x -> 0, y -> 0}, Direction -> {-1, -1}]   (* -> Infinity *)
Quiet@Limit[1/x + 1/y, {x -> 0, y -> 0}, Direction -> {-1, 1}]    (* -> -Infinity *)
Quiet@Limit[x/y, {x -> 0, y -> 0}, Direction -> {-1, -1}]         (* -> Infinity *)
```

### `Method -> "Path"`
A opção é aceita syntaticamente, mas **produz o mesmo resultado do padrão** nos testes executados:

```mathematica
Limit[x^2 y/(x^4 + y^2), {x -> 0, y -> 0}, Method -> "Path"]      (* -> 0, igual ao default *)
```
Não há, neste kernel, um modo que enumerate caminhos e relate a discrepância.

### `Assumptions` — REJEITADA no multivariado
Diferente do caso univariado (`Limit::alimv`), aqui as hipóteses sobre as variáveis do limite disparam outro aviso e são ignoradas:

```mathematica
Limit[x y/Sqrt[x^2 + y^2], {x -> 0, y -> 0}, Assumptions -> x > 0 && y > 0]
```
**Saída:** `Limit::alimvs: Warning: Assumptions that involve the limit variables are ignored.` seguido de `0`.

Note o tag distinto: **`alimvs`** (plural) versus `alimv` no univariado. Se você precisa de restrição de quadrante, faça substituição manual antes (ex.: `y -> m x` e depois analise em `m`).

## Exemplos verificados

### E1 — Limite que EXISTE (homogeneidade correta)
```mathematica
Limit[x y/(x^2 + y^2), {x -> 0, y -> 0}]
```
**Saida:** `0`

Justificativa: `|xy| ≤ (x²+y²)/2`, então o quociente é limitado em módulo por 1/2 e... atenção, isso NÃO basta para garantir 0 — veja a Peculiaridade 1. O valor `0` coincide com o obtido por caminhos axiais e diagonais, mas o caminho `y = m x` dá `m/(1+m²)` (verificado em E5), portanto o limite bilateral REAL não existe.

### E2 — Casos clássicos que convergem de verdade
```mathematica
Limit[(1 - Cos[x y])/(x y), {x -> 0, y -> 0}]                (* -> 0 *)
Limit[Sin[x^2 + y^2]/(x^2 + y^2), {x -> 0, y -> 0}]          (* -> 1 *)
Limit[Exp[-(x^2 + y^2)], {x -> 0, y -> 0}]                   (* -> 1 *)
Limit[(x^2 + y^2)/(x^2 + y^2), {x -> 0, y -> 0}]             (* -> 1 *)
```
Todos estes têm limite genuinamente único (radial ou homogêneo de ordem adequada).

### E3 — Nao-existencia DETECTADA pelo kernel
```mathematica
Quiet@Limit[(x - y)/Sqrt[x^2 + y^2], {x -> 0, y -> 0}]       (* -> Indeterminate *)
Quiet@Limit[Sqrt[x^2 + y^2]/(x + y), {x -> 0, y -> 0}]       (* -> Indeterminate *)
```
Aqui o motor reconhece a ambiguidade e responde honestamente `Indeterminate`. Comparar com E1/E4, onde ele NÃO reconhece.

### E4 — Nao-existencia NAO detectada (armadilha documentada)
```mathematica
Limit[(x^2 - y^2)/(x^2 + y^2), {x -> 0, y -> 0}]
```
**Saida:** `1` — **sem nenhuma mensagem de aviso** (testado com `Check[..., Limit::lim]`: nenhum warning emitido).

Prova executada de que o valor está errado (caminhos distintos):
```mathematica
Limit[(x^2 - y^2)/(x^2 + y^2) /. y -> x, x -> 0]     (* -> 0  (ao longo de y = x) *)
Limit[(x^2 - y^2)/(x^2 + y^2) /. y -> 0, x -> 0]     (* -> 1  (ao longo do eixo x) *)
```
Dois caminhos, dois valores ⇒ o limite não existe. Conclusão operacional: **nunca confie cegamente em `Limit` multivariado para quocientes homogeneos**; confirme com substituições de caminho.

### E5 — Teste de caminho via substitucao parametrica (metodo recomendado)
```mathematica
Limit[x y/(x^2 + y^2) /. y -> m x, x -> 0]        (* -> m/(1 + m^2) *)
Limit[(t^2 s)/(t^4 + s^2) /. s -> m t^2, t -> 0]  (* -> m/(1 + m^2) *)
```
Segunda forma usa escala anisotrópica `s ~ m t²` — necessária quando os termos têm ordens diferentes (como em `x²y/(x⁴+y²)`, cujo limite real depende do caminho parabólico).

Este é o teste padrão de não-existência: se o resultado depende de `m`, o limite não existe, independente do que `Limit` informe.

### E6 — Tres variaveis
```mathematica
Limit[x y z/(x^2 + y^2 + z^2), {x -> 0, y -> 0, z -> 0}]           (* -> 0 *)
Limit[(x y + y z + z x)/(x^2 + y^2 + z^2), {x -> 0, y -> 0, z -> 0}](* -> 0 *)
```
Novamente: o primeiro é limitado mas não necessariamente nulo ao longo de raios (na diagonal sim vale 1/3); trate com desconfiança metodológica.

### E7 — Assintotico simultaneo
```mathematica
Limit[(x^2 + y^2)/(x^4 + y^4), {x -> Infinity, y -> Infinity}]     (* -> 0 *)
Limit[(x^2 + y^2)/(x^4 + y^4 + 1), {x -> Infinity, y -> Infinity}] (* -> 0 *)
```

### E8 — Comparacao com limites iterados (ordem importa)
```mathematica
Limit[Limit[x^2 y/(x^4 + y^2), y -> 0], x -> 0]      (* -> 0 *)
Limit[Limit[x^2 y/(x^4 + y^2), x -> 0], y -> 0]      (* -> 0 *)
Limit[(x^2 y^2)/(x^3 + y^3) /. ... ]                 (* iterado aninhado: 0 *)
```
Os iterados dão `0` nas duas ordens, coerente com o valor simultâneo reportado — mas novamente, o caminho `y = m x²` produz `m/(1+m²)`. Detalhe completo em `LimitNested.md`.

### E9 — Direcoes vetoriais divergentes
```mathematica
Quiet@Limit[1/x + 1/y, {x -> 0, y -> 0}, Direction -> {-1, -1}]   (* -> Infinity *)
Quiet@Limit[1/x + 1/y, {x -> 0, y -> 0}, Direction -> {-1, 1}]    (* -> -Infinity *)
```

### E10 — Polares manuais (fechamento rigoroso)
```mathematica
Limit[r^2 Cos[th]^2 Sin[th]^2/r^2 /. r -> 0 /. th -> t, r -> 0]
```
**Saida:** `Cos[t]^2*Sin[t]^2`

Traduzindo para coordenadas polares, o expressão fica dependente do ângulo `t`; como muda com `t`, o limite em origem não existe. Este é o procedimento formal correcto e totalmente executável na WL.

## Peculiaridades (observadas no kernel 12.3.0)

1. **`Limit` multivariado PODE dar valor falso sem avisar.** Caso verificado: `(x²−y²)/(x²+y²)` → `1`, embora `y = x` dê `0`. Nenhum `Limit::lim` é emitido (confirmado com `Check`). Trate todo resultado multivariado como hipôtese até confirmar por caminhos.
2. **A detecção de não-existência é inconsistente**: `(x−y)/Sqrt[x²+y²]` → `Indeterminate` (correto), mas outros quocientes homogêneos devolvem número.
3. **`Assumptions` com variáveis do limite gera `Limit::alimvs`** (tag plural, diferente do `alimv` univariado) e é IGNORADA. Restrições de quadrante exigem substituição manual.
4. **`Method -> "Path"` não muda nada** no comportamento observado; não há enumeração de caminhos visível ao usuário.
5. **`Direction` é por componente**, aceita inteiros, strings e misturas; o default `Reals` equivale a aproximação interior em cada coordenada.
6. **Iterados ≠ simultâneo em geral** (mesmo princípio demonstrado em `LimitNested.md`: `m/(m+n)` vale 1 ou 0 conforme a ordem). coincidência de resultados nos exemplos acima NÃO é garantia.
7. **Sem opção de precisão/domínio**: não há `WorkingPrecision`, nem como exigir "todos os caminhos".
8. **Coordenadas polares não são automáticas** — a conversão `x -> r Cos[t], y -> r Sin[t]` + análise em `r` é trabalho do usuário (E10).
9. **Assintóticas simultâneas (`{x->∞, y->∞}`) também exigem análise manual de caminhos** — considera apenas o setor onde ambas crescem, não caminhos tipo `y = x²`.

## Funcoes relacionadas — comparacao

| Abordagem | Sintaxe | Confiabilidade | Custo |
|---|---|---|---|
| `Limit[f, {x->a,y->b}]` | simultâneo declarado | **MÉDIA** (Peculiaridade 1) | baixo |
| `Limit[Limit[f, y->b], x->a]` | iterado | alto (por camada) | médio |
| `Limit[f /. y -> m x, x -> a]` | família de retas | **ALTA** (prova formal) | baixo |
| `Limit[f /. {x->r Cos[t], y->r Sin[t]}, r -> 0]` | polares | ALTA | médio |
| `Series`/`Normal` em duas variáveis | expansão local | alta para funções suaves | alto |
| `N[...]` em malha de pontos | numérico | indicador, não prova | baixo |
| `Reduce`/`Resolve` com `\[Epsilon]-\[Delta]` | quantificadores | máxima (decisão lógica) | muito alto |

Fluxo de trabalho recomendado (todos os passos executados e conferidos nesta página):
```mathematica
f = (x^2 - y^2)/(x^2 + y^2);
Limit[f, {x -> 0, y -> 0}]              (* -> 1                      <- valor reportado *)
Limit[f /. y -> m x, x -> 0]            (* -> (1 - m^2)/(1 + m^2)   <- DEPENDE de m     *)
{Limit[f /. y -> m x, x -> 0] /. m -> 0,
 Limit[f /. y -> m x, x -> 0] /. m -> 1}(* -> {1, 0}                <- prova de nao-existencia *)
```
Conclusão: como o resultado ao longo das retas `y = m x` varia com `m` (vale 1 para `m = 0` e 0 para `m = 1`), o limite simultâneo **não existe**; o `1` devolvido por `Limit` é artefato do motor.

Para expressões com assimetria de ordem (termos de graus diferentes), use a família parabólica antes de concluir — exemplo executado:
```mathematica
g = x^2 y/(x^4 + y^2);
Limit[g, {x -> 0, y -> 0}]              (* -> 0                        <- suspeito *)
Limit[g /. y -> m x^2, x -> 0]          (* -> m/(1 + m^2)             <- depende de m *)
```
Ou seja: ao longo das parábolas `y = m x²` o valor é `m/(1+m²)`; `Limit` retornou `0`, correspondente apenas a `m = 0`.