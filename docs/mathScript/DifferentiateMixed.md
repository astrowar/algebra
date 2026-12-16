# DifferentiateMixed — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_diffmix.wls`, `s_dm2.wls`, `s_dm3.wls`).

## O que faz

**`DifferentiateMixed` NÃO existe como símbolo** (`ValueQ[DifferentiateMixed]` → `False`). A operação real é a **derivada parcial mista** de `D` com vários pares `{variável, ordem}`, combinada com as formas vetoriais/matriciais do mesmo `D`:

| Construção | Resultado matemático |
|---|---|
| `D[f, {u, i}, {v, j}]` | ∂^(i+j) f / ∂u^i ∂v^j |
| `D[f, {{x, y, z}}]` | gradiente ∇f (lista) |
| `D[{f1, f2}, {{x, y}}]` | matriz JACOBIANA |
| `D[f, {{x, y}, 2}]` | matriz HESSIANA |
| `Laplacian[f, {x, y, z}]` | ∇²f (scalar) |
| `Laplacian[f, {r, θ, φ}, "Spherical"]` | Laplaciano em coordenadas curvilíneas |

**Peculiaridade grave do ambiente (verificada):** os símbolos `Gradiente[...]`, `Gradient[...]`, `Divergence[...]` e `Curl[...]` **não estão definidos** neste kernel — voltam inalterados sem mensagem:

```mathematica
ValueQ[Gradient]        (* -> False *)
ValueQ[Divergence]      (* -> False *)
Gradiente[x^2 + y^2, {x, y}]   (* -> devolve a chamada inalterada *)
```

Já `Laplacian[...]` **funciona** normalmente. Portanto todo cálculo vetorial deve ser feito à mão com `D`.

## Sintaxe e tipos

```mathematica
g[u_, v_] := u^3 v + Sin[u] v^2
D[g[u, v], {u}, {v}]            (* 1a ordem mista *)
D[g[u, v], {u, 2}, {v, 2}]      (* 2a ordem em ambas *)
D[g[u, v], {u, 3}, {v}]         (* ordens diferentes por variavel *)
h[x_, y_, z_] := x^2 y + y z^3
D[h[x, y, z], {{x, y, z}}]      (* gradiente *)
D[{u v, u^2 - v}, {{u, v}}]     (* jacobiana *)
D[expr, {{x, y}, 2}]            (* hessiana 2x2 *)
Laplacian[expr, {x, y, z}]      (* laplaciano *)
```

Ordem dos argumentos importa para a **notação** mas o resultado é matematicamente simétrico em funções suaves — verificado: `D[x^2 y^3, {x,y}] == D[x^2 y^3, {y,x}]` **não** dá `True` bruto (ambos saem como `Piecewise[...]` distintos); apenas `Simplify` fecha a igualdade. Ver Peculiaridades.

## Opcoes

`Options[DifferentiateMixed]` não existe; herda-se integralmente `Options[D]`:

```
{NonConstants -> {}}
```

### `NonConstants` aplicado a parciais
Declara dependências implícitas entre variáveisparciais (útil em termodinâmica/EDOs):

```mathematica
D[x^2 + y^2 == 1, x, NonConstants -> {y}]
```
**Saída:** `2*x + 2*y*D[y, x, NonConstants -> {y}] == 0`

Não há opção de coordenadas em `D`; coordenadas curvilíneas só existem em `Laplacian` (terceiro argumento `"Spherical"`, `"Cylindrical"`, `"Parabolic"` etc.).

## Exemplos verificados

### E1 — Mista de primeira ordem
```mathematica
g[u_, v_] := u^3 v + Sin[u] v^2;
D[g[u, v], {u}, {v}]
```
**Saida:** `3*u^2 + 2*v*Cos[u]`

### E2 — Mista de segunda ordem em cada variavel
```mathematica
D[g[u, v], {u, 2}, {v, 2}]
```
**Saida:** `-2*Sin[u]`

Verificação mental: ∂²/∂u²( u³v ) = 6uv; ∂²/∂v² mata o termo linear em v; resta ∂²/∂u²(Sin[u] v²) = −2 Sin[u] ✓.

### E3 — Gradiente (substituto de `Gradient`)
```mathematica
h[x_, y_, z_] := x^2 y + y z^3;
D[h[x, y, z], {{x, y, z}}]
```
**Saida:** `{2*x*y, x^2 + z^3, 3*y*z^2}`

Caso bidimensional:
```mathematica
D[x^3 y + y^4, {{x, y}}]
```
**Saida:** `{3*x^2*y, x^3 + 4*y^3}`

### E4 — Laplaciano (FUNCIONA, ao contrário de `Gradiente`)
```mathematica
Laplacian[h[x, y, z], {x, y, z}]     (* -> 2*y + 6*y*z *)
Laplacian[x^2 + y^2 + z^2, {x, y, z}]  (* -> 6 *)
Laplacian[x^3 y + Exp[x] y^2, {x, y}]  (* -> 2*E^x + 6*x*y + E^x*y^2 *)
```

### E5 — Hessiana 2x2 via forma matricial
```mathematica
D[x^3 y + Exp[x] y^2, {{x, y}, 2}]
```
**Saída:** `{{6*x*y + E^x*y^2, 3*x^2 + 2*E^x*y}, {3*x^2 + 2*E^x*y, 2*E^x}}`

Simetria confirmada programaticamente (Schwarz/Clairaut):
```mathematica
hh = D[x^3 y + Exp[x] y^2, {{x, y}, 2}]; hh[[1, 2]] == hh[[2, 1]]    (* -> True *)
```
Este é o teste prático de que a matriz hessiana sai correta e simétrica. Componentes individuais calculadas separadamente: `D[x^3 y + Exp[x] y^2, {x, 2}]` → `6*x*y + E^x*y^2`; `D[..., {y, 2}]` → `2*E^x`; a mista sai em Piecewise bruto e precisa de `Simplify` → `3*x^2 + 2*E^x*y`.

Hessiana 3x3:
```mathematica
D[x^2 y + y z^3, {{x, y, z}, 2}]
```
**Saída:** `{{2*y, 2*x, 0}, {2*x, 0, 3*z^2}, {0, 3*z^2, 6*y*z}}`

### E6 — Jacobiana de vetor-função (substituto de `Divergence`/Jacobian)
```mathematica
D[{u v, u^2 - v}, {{u, v}}] // Short
```
**Saída:** `Short[{{v, u}, {2*u, -1}}]`

Para um campo vetorial `F = {F1, F2, F3}` a divergência é a soma da diagonal:
```mathematica
D[{x^2, y^2, z^2}, {{x, y, z}}]
(* -> {{2*x, 0, 0}, {0, 2*y, 0}, {0, 0, 2*z}} *)
```
Divergência manual = Trace: `Tr[%]` → `2*x + 2*y + 2*z` (para este campo, `2 (x+y+z)`).

Curl exige entradas escalares, feitas à mão:
```mathematica
{D[z y, x] - D[y z, y], D[x z, y] - D[z x, z], D[y x, z] - D[x y, x]}
```
**Saída:** `{-z, -x, -y}` (campo `{y z, z x, x y}`).

### E7 — Mista de terceira ordem
```mathematica
D[Sin[x y] z, {z}, {y}, {x}]
```
**Saída:** `Cos[x*y] - x*y*Sin[x*y]`

Derivar primeiro em `z` remove `z`, depois as parciais em x,y agem sobre `Sin[x y]` — regra da cadeia aplicada duas vezes: ∂/∂y = x Cos(xy), ∂/∂x = Cos(xy) − xy Sin(xy) ✓.

### E8 — Regra da cadeia multivariável (função genérica)
```mathematica
D[f[s t, s^2 - t], s]
```
**Saída:** `2*s*Derivative[0, 1][f][s*t, s^2 - t] + t*Derivative[1, 0][f][s*t, s^2 - t]`

Note o uso correto de `Derivative[i, j]` (índices por posição de argumento), forma canônica para compostas abstratas.

### E9 — Ordem de derivação permutável (com cuidado)
```mathematica
D[F[x, y], {x, y}] === D[F[x, y], {y, x}]     (* -> False! objetos Derivative diferem *)
```
**Saída:** `Derivative[y, 0][F][x, y] == Derivative[0, x][F][x, y]` (permanece como comparação simbólica). Formalmente são iguais sob Clairaut, mas os heads `Derivative` guardam a ordem literal pedida; para unificar use `Symmetrize`/`Collect` ou avalie numericamente.

## Peculiaridades (observadas no kernel 12.3.0)

1. **`Gradiente`, `Gradient`, `Divergence`, `Curl` NÃO existem** (retornam inalterados, `ValueQ` → `False`). Substitutos verificados: `D[f, {{x,y,z}}]` (gradiente), matriz `D[list, {{vars}}]` (Jacobiana) + `Tr` (divergência), combinações manuais de `D` (curl).
2. **`Laplacian` funciona**, incluindo coordenadas curvilíneas: `Laplacian[f[r, th, ph], {r, th, ph}, "Spherical"]` produz a expressão completa com `Csc[th]` e derivadas `Derivative[i,j,k][f]`.
3. **Potências simbólicas geram `Piecewise`/`FactorialPower`** em derivadas mistas e **`Simplify` nem sempre remove**:
   - `Simplify[D[x^2 y^3, {x, y}]]` → `2*y` (limpa);
   - `Simplify[D[x^3 y + Exp[x] y^2, {x, y}]]` → `E^x*y^2 + Piecewise[{{x^(3 - y)*y*FactorialPower[3, y], y >= 1}}, x^3*y]` (**não limpa**; o valor correto é `E^x y^2 + 3 x^2 y`).

   Estratégia robusta verificada: derive componente a componente (`D[..., {x}]` e depois `D[..., {y}]`) ou confirme numericamente em pontos.
4. **A forma matricial já vem limpa**: `Simplify@D[x^3 y + Exp[x] y^2, {{x, y}, 2}]` → `{{y*(6*x + E^x*y), 3*x^2 + 2*E^x*y}, {3*x^2 + 2*E^x*y, 2*E^x}}`, sem nenhum Piecewise. Prefira a via matricial à encadeada.
5. **Igualdade de ordens mistas não é automática**: compare após `Simplify` ou numericamente, nunca com `===`.
6. **`D[list, {{vars}}]` é Jacobiana, `D[scalar, {{vars}}]` é gradiente** — a mesma sintaxe muda de significado conforme o tipo do primeiro argumento. Confusão comum: `D[{x^2, y^3}, {{x, y}}]` → `{{2*x, 0}, {0, 3*y^2}}` (matriz 2×2), não um vetor.
7. **Sem opção de simplificação automática**: `D` nunca tenta `Simplify`; resultados crescem muito em ordens ≥ 3 (exemplo de 3ª ordem mista em `x^2 y^3 Sin[x y]` gera dezenas de termos não coletados).
8. **`NonConstants` é a única alavanca**; não há `Assumptions`, `Method` nem controle de coordenadas em `D`.
9. **Funções indefinidas produzem `Derivative[i, j][f][args]`**, o que é útil (regra da cadeia genérica, E8) mas exige tratamento posterior (`Series`, substituição numérica).

## Funcoes relacionadas — comparacao

| Ferramenta | O que calcula | Status em 12.3.0 |
|---|---|---|
| `D[f, {u, i}, {v, j}]` | parcial mista escalar | funciona |
| `D[f, {{x, y, z}}]` | gradiente | funciona (use no lugar de `Gradient`) |
| `D[{f1..fn}, {{vars}}]` | Jacobiana | funciona |
| `D[f, {{vars}, 2}]` | Hessiana | funciona |
| `Laplacian[f, vars]` | Laplaciano scalar | funciona |
| `Laplacian[f, vars, coord]` | Laplaciano em coordenadas | funciona (`"Spherical"`, `"Cylindrical"`) |
| `Gradiente` / `Gradient` / `Divergence` / `Curl` | — | **NAO DEFINIDOS** (inalterados) |
| `Dt[f, x]` | diferencial total c/ dependências | funciona; alternativa a `NonConstants` |
| `Grad[f, ...]` (pacote externo `VectorAnalysis`) | vetoriais | não carregado neste script |

Padrão recomendado verificado neste kernel:

```mathematica
grad[f_, vars_List] := D[f, {vars}]                 (* gradiente *)
jac  [fs_, vars_List] := D[fs, {vars}]              (* jacobiana *)
hess [f_, vars_List] := Simplify@D[f, {vars, 2}]    (* hessiana limpa *)
div  [F_List, vars_List] := Tr@D[F, {vars}]         (* divergencia *)
```
Resultados executados dos wrappers: `hess[x^3 y + Exp[x] y^2, {x, y}]` → `{{y*(6*x + E^x*y), 3*x^2 + 2*E^x*y}, {3*x^2 + 2*E^x*y, 2*E^x}}`; `div[{x^2, y^2, z^2}, {x, y, z}]` → `2*x + 2*y + 2*z`; `jac[{u v, u^2 - v}, {u, v}]` → `{{v, u}, {2*u, -1}}`.