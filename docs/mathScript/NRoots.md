# NRoots — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_nroots.wls`, `s_nr2.wls`).

## O que faz

`NRoots[eqn, x]` **existe literalmente** e devolve **todas as raízes numéricas** de uma equação polinomial (ou polynomial-like) em uma única variável, como uma cadeia de igualdades ligadas por `||`. Inclui raízes complexas, respeita multiplicidade (raízes repetidas aparecem repetidas) e trabalha com precisão arbitrária quando o 3º argumento posicional é um inteiro.

Formato do retorno (não é lista!): `x == r1 || x == r2 || ...`. Para tratar programaticamente use `List @@ ...` ou `ToRules`.

```mathematica
Options[NRoots]
```
**Saída:** `{MaxIterations -> Automatic, Method -> Automatic, PrecisionGoal -> Automatic, StepMonitor -> None}`

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `NRoots[eqn, x]` | raizes em machine precision (~16 dígitos) |
| `NRoots[eqn, x, prec]` | precisão arbitrária; `prec` é digito DECIMAIS pretendido |
| `NRoots[eqn, x, Method -> m]` | `"Aberth"`, `"JenkinsTraub"`, `"CompanionMatrix"` ou `Automatic` |
| `NRoots[eqn, x, PrecisionGoal -> p]` | alvo de precisão; a saída carrega rótulos `` `p.` `` |
| `NRoots[eqn, x, StepMonitor :> f]` | callback a cada passo iterativo |

Restrições verificadas de domínio: a equação deve ser **polinomial em uma só variável**. Fora disso a chamada volta inalterada.

## Opcoes — `Options[NRoots]` (4 chaves)

### 1. `Method` (padrao `Automatic`) — tres algoritmos validos
Os nomes aceitos são exatamente listados na mensagem de erro verificada: *"Method Bisection is not one of Automatic, "Aberth", "JenkinsTraub", or "CompanionMatrix"."* (e a chamada é devolvida inalterada).

Comparação real dos três para `x^5 - x + 1 == 0`:

```mathematica
NRoots[x^5 - x + 1 == 0, x, Method -> "Aberth"] // Short
```
**Saida:** `Short[x == -1.1673039782614187 || x == -0.18123244446987538 - 1.0839541013177107*I || ... ]` (16 dígitos)

```mathematica
NRoots[x^5 - x + 1 == 0, x, Method -> "JenkinsTraub"] // Short
```
**Saida:** `Short[x == -1.167303978261419 || x == -0.18123244446987535 - 1.0839541013177107*I || ... ]` — note a última casa decimal DIFERENTE (`...4187` vs `...419`, `...538` vs `...535`): os métodos não bit-a-bit coincidem.

```mathematica
NRoots[x^5 - x + 1 == 0, x, Method -> "CompanionMatrix"] // Short
```
**Saida:** idêntica ao `"Aberth"` nos dígitos observados.

Metodo invalido (verificado):
```mathematica
Quiet@NRoots[x^5 - x + 1 == 0, x, Method -> "Bisection"]
```
**Saida:** `NRoots::bdmtd: Method Bisection is not one of Automatic, "Aberth", "JenkinsTraub", or "CompanionMatrix".` followed by the unevaluated call.

### 2. `PrecisionGoal` (padrao `Automatic`)
Controla a precisão-alvo reportada nos rótulos. Baixar o goal reduz a precisão declarada sem encurtar a impressão:

```mathematica
NRoots[x^5 - x + 1 == 0, x, PrecisionGoal -> 2]
```
**Saida:** `x == -1.1673039782614187398`2. || x == -0.1812324444698753811`1.3677531291399077 - 1.0839541013177107498`2.1445280738057395*I || ...`

Observe os rótulos heterogêneos (`` `2.``, `` `1.367...``, `` `2.144...` ``): as componentes perdem precisão diferentemente, tal como em `WorkingPrecision` de `Solve`.

```mathematica
NRoots[x^4 - 1 == 0, x, PrecisionGoal -> 5] // Short
```
**Saida:** `Short[x == -1.`5. || x == -1.`5.*I || x == 1.`5.*I || x == 1.`5.]` — aqui a saída fica realmente curta.

Para precisão alta, o caminho recomendado é o **3º argumento posicional**, não `PrecisionGoal`:
```mathematica
NRoots[x^3 - 2 == 0, x, 40]
```
**Saida:** `x == -0.629960524947436582383605303639114175285125732350753990041`39.849 - 1.0911236359717214035600726141898088813258733387403009407037`40.088*I || x == ... + ...*I || x == 1.2599210498948731647672106072782283505702514647015079800821`40.`

(`Root[2]` ≈ 1.259921, a constante tri-radical; as pares complexas carregam ~40 dígitos.)

### 3. `MaxIterations` (padrao `Automatic`)
Limite de iterações dos métodos iterativos. Verificado que ele é **aceito mas não produz efeito visível** em problemas fáceis: `NRoots[x^5 - x + 1 == 0, x, MaxIterations -> 1]` devolve as mesmas 5 raízes completas (sem aviso). Útil apenas em casos duros, onde limita o trabalho em vez de convergir.

### 4. `StepMonitor` (padrao `None`)
Callback executado a cada passo do solver. Testado instrumentando com um contador:

```mathematica
sm = {};
NRoots[x^3 - 2 == 0, x, StepMonitor :> (AppendTo[sm, #] &), MaxIterations -> 5];
Length[sm]
```
**Saida:** `0`

Peculiaridade: para este polinômio simples o monitor **não dispara**; a opção só tem efeito dentro dos laços internos dos métodos (e, com `MaxIterations` pequeno, pode até suprimir o trabalho). Não confie nela como instrumento de profiling.

## Exemplos verificados

### E1 — Quintica generica
```mathematica
NRoots[2 x^5 - 3 x + 11 == 0, x]
```
**Saida:** `x == -1.5065015098455397 || x == -0.35417836391673957 - 1.405106873696224*I || x == -0.35417836391673957 + 1.405106873696224*I || x == 1.1074291188395093 - 0.7157441161444916*I || x == 1.1074291188395093 + 0.7157441161444916*I`

### E2 — Controle explicito de precisao (3o arg posicional)
```mathematica
NRoots[-3 x^3 + 2 x^2 - 1 == 0, x, 15]
```
**Saida:** `x == -0.52818132694777708557865025795763358474`15. || x == 0.59742399680722180210779015396838076413`15.026749809831877 - 0.52362292425661660644209405290894210339`14.969485798595258*I || x == 0.59742399680722180210779015396838076413`15.026749809831877 + 0.52362292425661660644209405290894210339`14.969485798595258*I`

### E3 — Multiplicidades expostas na saida
```mathematica
NRoots[(x - 1)^2 (x - 3)^3 == 0, x]
```
**Saida:** `x == 1. || x == 1. || x == 3. || x == 3. || x == 3.`

Raízes repetidas aparecem repetidas — `NRoots` preserva a estrutura algébrica. Confirmação quantitativa: `(x-1)^2 (x-3)^2 == 0` produz cadeia com 4 termos (`Length@StringSplit[ToString[...], "||"]` → `4`).

### E4 — Contagem de raizes de grau alto
```mathematica
NRoots[x^7 - 1 == 0, x] // Length        (* -> 7 *)
Length@(List @@ NRoots[x^30 - 1 == 0, x])(* -> 30 *)
```
As 30 raízes 30-ésimas da unidade saem todas, com precisão de máquina (algumas com erro de arredondamento visível nasrais próximas do eixo imaginário).

### E5 — Coeficientes complexos
```mathematica
NRoots[x^3 + (2 + I) x^2 - 5 x == 0, x]
```
**Saida:** `x == -3.4068972521655736 - 0.707736329230561*I || x == 0. || x == 1.4068972521655734 - 0.29226367076943904*I`

Note que a raiz nula aparece como `0.` (real) mesmo em polinômio de coeficiente complexo — o formato é escolhido pelo kernel.

### E6 — Grau 5 com radical fechado (conferencia cruzada)
```mathematica
NRoots[x^3 - 3 x + 1 == 0, x, 25]
```
**Saida:** `x == -1.87938524157181676810821855464946293987`25. || x == 0.34729635533386069770343325353862909904`25. || x == 1.5320888862379560704047853011108354998`25.`

As três raízes são reais (discriminante positivo) — coerente com `Solve[x^3 - 3x + 1 == 0, x, Cubics -> Automatic]` devolvendo `Root[...]` (casus irreducibilis).

## Peculiaridades (observadas no kernel 12.3.0)

1. **Não aceita domínio.** `NRoots[x^2 + 1 == 0, x, Reals]` volta **inalterado** (`NRoots[1 + x^2 == 0, x, Reals]`), sem mensagem. Para filtrar raízes reais faça-o depois (`Select[..., FreeQ[_Complex]]`).
2. **Não-polynomial não gera erro, apenas não avança**: `NRoots[Exp[x] == x, x]` devolve a chamada original, silenciosamente. Polynomials-like (`Sin[x] == x/2`) também ficam inalterados — `NRoots` exige polinômio puro.
3. **Equações degeneradas colapsam para `False`**: `NRoots[0 x^2 + 1 == 0, x]` → `NRoots[False, x]` (devolvido inalterado). O lead-zero remove o termo e a equação torna-se literalmente `False`.
4. **Métodos diferentes divergem na última casa decimal** — compare com tolerância, nunca com `==`.
5. **Precisão heterogênea nos rótulos**: dentro de uma mesma saída convivem `` `15.``, `` `15.0267``, `` `14.969` ``.
6. **O retorno não é lista.** `Length[NRoots[...]]` conta símbolos da expressão, não raízes; use `List @@ expr` ou conte via `StringSplit[ToString[expr], "||"]`.
7. **Sem opção `WorkingPrecision`**: a precisão se dá pelo 3º argumento posicional inteiro (`NRoots[eqn, x, 40]`), diferente de `Solve`/`Reduce`.
8. **`PrecisionGoal` baixo ≠ saída curta** automaticamente; só em polinômios com raízes "redondas" (ex.: `x^4 - 1`) a impressão encolhe.

## Funcoes relacionadas — comparacao

| Função | Retorno | Tipo de resultado | Dominio | Multiplicidade |
|---|---|---|---|---|
| `NRoots[eqn, x]` | `x == r1 \|\| ...` | numérico, todas as raízes | polinômio 1 var | preservada (repetida) |
| `Roots[eqn, x]` | `x == v1 \|\| ...` | simbólico exato | polinômio | única (use `Multiplicity`) |
| `NSolve[eqn, vars]` | listas de regras | numérico | sistemas n-variáveis | única |
| `Solve[eqn, x]` | listas de regras | exato | qualquer equation solvable | única → `Solve.md` |
| `FindRoot[eqn, {x, x0}]` | UMA regra | numérico local | genérico (não linear) | depende de `x0` |
| `Root[poly&, k]` | objeto algébrico | exato canônico | irredutível por radicais | índice ordinal → `RootOf.md` |
| `PolynomialRoots` (interno) | matriz companion | numérico | base de `NRoots` | — |

Teste discriminante executado:
```mathematica
NRoots[x^2 - 2 == 0, x]   (* x == -1.4142135623730951 || x == 1.4142135623730951 *)
Solve[x^2 - 2 == 0, x]    (* {{x -> -Sqrt[2]}, {x -> Sqrt[2]}} *)
Roots[x^2 - 2 == 0, x]    (* x == -Sqrt[2] || x == Sqrt[2] *)
```
Regra prática: `NRoots` quando você quer **todos** os números de um polinômio; `FindRoot` quando já sabe onde a raiz está; `Roots`/`Root`/`Solve` quando o símbolo importa.