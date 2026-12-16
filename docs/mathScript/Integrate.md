# Integrate — referencia verificada (WolframScript kernel 12.3.0)

Ambiente: Windows, `wolframscript.exe` 12.3.0. Saídas REAIS (`-file`, scripts `C:/Users/astro/ref_scripts/docs/s_integrate.wls`, `s_int2.wls`, `s_i3.wls`, `s_i4.wls`).

## O que faz

`Integrate` **existe literalmente** e calcula integrais simbólicas exatas: indefinidas (primitivas), definidas (inclusive impróprias), iteradas, múltiplas e sobre regiões geométricas. Quando a convergência ou o valor dependem de parâmetros, devolve `ConditionalExpression[valor, condição]`.

Comportamentos verificados que definem a operação:

| Situação | Retorno observado |
|---|---|
| Convergente com parâmetro | `ConditionalExpression[Gamma[1 + a], Re[a] > -1]` |
| Divergente sem PV | mensagem `Integrate::idiv` + chamada **inalterada** |
| Divergente com `PrincipalValue -> True` | valor do Cauchy PV (`0`) |
| Convergência condicional | `Pi/2` para a integral de Dirichlet `Integrate[Sin[x]/x, {x, 0, Infinity}]` (integral de Dirichlet) |
| Oscilatória (Fresnel) | `Sqrt[Pi/2]/2` para a Fresnel `Integrate[Sin[x^2], {x, 0, Infinity}]` |
| Imprópria com singularidade no interior | exige `PrincipalValue` explicitamente |

## Sintaxe e tipos

| Forma | Significado |
|---|---|
| `Integrate[f, x]` | primitiva (sem constante de integração!) |
| `Integrate[f, {x, a, b}]` | definida própria ou imprópria |
| `Integrate[f, {x, a}, {y, b}` | iterada (limites podem depender de variáveis externas) |
| `Integrate[f, {x, y} \[Element] reg]` | região (`ImplicitRegion`, `Disk[]`, `Ball[]`, polígono) |
| `Assuming[cond, Integrate[...]]` | hipóteses via wrapper |
| `Integrate[..., PrincipalValue -> True]` | valor principal de Cauchy |
| `Integrate[..., GenerateConditions -> True/False]` | força/não gera condições |

Retornos possíveis: expressão exata, `ConditionalExpression[...]`, `Gamma[...]`/`Hypergeometric2F3[...]` para paramétricas, ou a chamada inalterada em caso de falha.

## Opcoes — `Options[Integrate]` (4 chaves)

```
{Assumptions :> $Assumptions, GenerateConditions -> Automatic,
 GeneratedParameters -> None, PrincipalValue -> False}
```

### 1. `Assumptions` (padrao `$Assumptions`) — a opção decisiva para integrais imprórias
Sem hipóteses, o kernel devolve a condição como parte da resposta; com elas, devolve valor limpo:

```mathematica
Integrate[Exp[-a x], {x, 0, Infinity}]                      (* sem hypothesis *)
```
**Saida:** `ConditionalExpression[a^(-1), Re[a] > 0]`

```mathematica
Integrate[Exp[-a x], {x, 0, Infinity}, Assumptions -> a > 0]
```
**Saida:** `a^(-1)`

Equivalentemente via wrapper global:
```mathematica
$Assumptions = a > 0;  Integrate[Exp[-a x], {x, 0, Infinity}]   (* -> a^(-1) *)
Assuming[a > 0, Integrate[Exp[-a x], {x, 0, Infinity}]]         (* -> a^(-1) *)
```
Verificado que `$Assumptions` é respeitado automaticamente (mesmo resultado).

### 2. `GenerateConditions` (padrao `Automatic`)
Controla se as condições de convergência são geradas ou suprimidas.

```mathematica
Quiet@Integrate[x^s, {x, 0, 1}, GenerateConditions -> True]
```
**Saida:** `ConditionalExpression[(1 + s)^(-1), Re[s] > -1]`

```mathematica
Quiet@Integrate[Sin[a x], {x, 0, b}, GenerateConditions -> False]
```
**Saida:** `(1 - Cos[a*b])/a` — condição suprimida, resposta "genérica". Útil quando você já garantiu a convergência e quer forma compacta.

Mais um caso verificado:
```mathematica
Quiet@Integrate[1/x^p, {x, 1, Infinity}, GenerateConditions -> True]   (* -> ConditionalExpression[(-1 + p)^(-1), Re[p] > 1] *)
Quiet@Integrate[x^n, {x, 0, Infinity}, GenerateConditions -> True]     (* -> Integrate::idiv ("does not converge on {0, Infinity}") *)
```

Observação prática: em integrales próprias elementares, `Automatic` já equivale a `False` (nenhuma condição aparece).

### 3. `GeneratedParameters` (padrao `None`)
Nome das constantes auxiliares que o motor introduz ao parametrizar soluções. Em todos os testes executados aqui (`Integrate[Exp[-x] x^n, {x,0,Infinity}]` com `None`, com `k`; e `x^s`) **o resultado foi idêntico**, porque nenhuma constante foi gerada — as condições vieram em termos dos próprios símbolos (`Re[a] > 0`, `Re[n] > -1`). A opção só se manifesta quando o solver interno cria parâmetros de decisão (`C[k]`-like); nesses casos renomeá-la evita colisão com `C` já em uso.

### 4. `PrincipalValue` (padrao `False`) — singularidades removíveis
Este é o controle mais importante da função. Verificado com três pares diverge/PV:

```mathematica
Integrate[Tan[x], {x, 0, Pi}]
```
**Saida:** `Integrate::idiv: Integral of Tan[x] does not converge on {0, Pi}.` seguido da chamada inalterada.

```mathematica
Integrate[Tan[x], {x, 0, Pi}, PrincipalValue -> True]
```
**Saida:** `0`

Outros casos verificados:
```mathematica
Integrate[Sec[x], {x, 0, Pi}]                                 (* -> Integrate::idiv + inalterado *)
Integrate[Sec[x], {x, 0, Pi}, PrincipalValue -> True]          (* -> 0, mas com PossibleZeroQ::ztest1 *)
Integrate[1/x, {x, -1, 1}, PrincipalValue -> True]             (* -> 0 *)
Integrate[1/x, {x, -1, 1}]                                    (* -> Integrate[x^(-1), {x, -1, 1}] inalterado *)
Integrate[1/(x - 2), {x, 0, 4}, PrincipalValue -> True]        (* -> 0 *)
Integrate[Cot[x], {x, 0, Pi/2}, PrincipalValue -> True]        (* -> Infinity *)
```
Note o aviso `PossibleZeroQ::ztest1: Unable to decide whether numeric quantity ... is equal to zero` no caso `Sec[x]`: o kernel devolve `0` assumindo por padrão que uma expressão complexa residual é nula. Para `Tan[x]` nenhum aviso aparece. Se rigor for essencial, confirme numericamente com `NIntegrate` simétrico ou manipule analiticamente.

**Atenção semântica**: `PrincipalValue -> True` também muda casos SEM singularidade? Não — em integrandos regulares o resultado é o mesmo; a opção apenas habilita o simetrizado em torno de pólos simples.

## Exemplos verificados

### E1 — Primitive basica (partes)
```mathematica
Integrate[x^2 Sin[x], x]
```
**Saida:** `-((-2 + x^2)*Cos[x]) + 2*x*Sin[x]`

Sem constante `+ C`: `Integrate` devolve UMA primitiva.

### E2 — Gaussiana completa
```mathematica
Integrate[Exp[-x^2], {x, -Infinity, Infinity}]      (* -> Sqrt[Pi] *)
Integrate[Exp[-x^2], {x, 0, Infinity}]              (* -> Sqrt[Pi]/2 *)
Integrate[1/Sqrt[1 - x^2], {x, 0, 1}]               (* -> Pi/2 (singular nas bordas, convergente) *)
Integrate[1/(1 + x^2), {x, -Infinity, Infinity}]    (* -> Pi *)
```

### E3 — Definida propria trigonométrica
```mathematica
Integrate[Cos[x], {x, 0, Pi/2}]      (* -> 1 *)
```

### E4 — Convergência condicional (Dirichlet)
```mathematica
Quiet@Integrate[Sin[x]/x, {x, 0, Infinity}]
```
**Saida:** `Pi/2`

Converge condicionalemente (não absolutamente): a integral absoluta diverge, mas o valor é `π/2`. Este é exatamente o tipo de caso pedido na documentação sobre convergência condicional — e `Integrate` acerta sem precisar de `Assumptions`.

### E5 — Integral oscillante (Fresnel)
```mathematica
Quiet@Integrate[Sin[x^2], {x, 0, Infinity}]
```
**Saida:** `Sqrt[Pi/2]/2`

Convergência por cancelamento oscilatório (critério de Van der Corput/Fresnel). Note que `NIntegrate[Sin[x^2], {x, 0, 1}]` → `0.310268301723383` trata outro intervalo; para o infinito, o símbolo é acessível.

### E6 — Parametrica com condicao explicita
```mathematica
Quiet@Integrate[Exp[-x] x^n, {x, 0, Infinity}, GenerateConditions -> True]
```
**Saida:** `ConditionalExpression[Gamma[1 + n], Re[n] > -1]`

Versão genérica confirmada: `Integrate[x^a Exp[-x], {x, 0, Infinity}, GenerateConditions -> True]` → `ConditionalExpression[Gamma[1 + a], Re[a] > -1]`.

### E7 — Dois parâmetros simultâneos
```mathematica
Quiet@Integrate[Exp[-a x] Sin[b x], {x, 0, Infinity}, Assumptions -> a > 0 && b > 0]
```
**Saida:** `b/(a^2 + b^2)` — as hipóteses eliminam o `ConditionalExpression`.

### E8 — Integrando por partes (Piecewise)
```mathematica
Integrate[Piecewise[{{x, x < 1}}, 2 x], {x, 0, 2}]
```
**Saida:** `7/2` (= área 1/2 de `[0,1]` + 3 de `[1,2]`)

### E9 — Iterada com limite-dependente
```mathematica
Integrate[x + y, {x, 0, 1}, {y, 0, x}]
```
**Saida:** `1/2`

### E10 — Sobre regiao geometrica
```mathematica
Integrate[1, {x, y} \[Element] Disk[{0, 0}, 2]]
```
**Saida:** `4*Pi` (detalhes em `IntegrateOverRegion.md`)

### E11 — Distribuição (Delta de Dirac)
```mathematica
Quiet@Integrate[DiracDelta[x - 3] Exp[-x^2], {x, -Infinity, Infinity}]
```
**Saida:** `E^(-9)` — o kernel suporta `DiracDelta` como functional dentro de integrais definidas.

## Peculiaridades (observadas no kernel 12.3.0)

1. **Divergência não é exceção: é mensagem + chamada inalterada.** `Integrate::idiv` aparece e o retorno é o próprio `Integrate[...]`. Código que assume número quebra silenciosamente — teste com `Head[%] === Integrate` ou envolva em `Check[..., _, Integrate::idiv]`.
2. **`PrincipalValue -> True` é obrigatório para pólos simples**, mesmo em intervalos onde a singularidade está simétrica (`1/x` em `{-1,1}` → `0` só com PV).
3. **PV pode devolver `0` com aviso `PossibleZeroQ::ztest1`** (caso `Sec[x]` em `[0,Pi]`): o zero é assumido, não demonstrado. Confirme independentemente.
4. **`GeneratedParameters -> None` não remove nada visível** nos casos testados; ele renomeia apenas constantes geradas internamente (nenhuma apareceu em `Exp[-x] x^n`, `x^s`, `x^a Exp[-x]`).
5. **Timeout real existe.** `Integrate[Abs[Sin[x]]/x^2, {x, 1, Infinity}]` ficou **mais de 400 s** em avaliação sem retornar (a integral converge, mas o motor não decide). Prática recomendada neste ambiente: rodar sempre com timeout externo (`timeout 120 wolframscript -file ...`) e ter versão numérica de respaldo (`NIntegrate`).
6. **Hipóteses sobre parâmetros mudam a FORMA da resposta**, não só sua validade: `ConditionalExpression[1/a, Re[a]>0]` vs `1/a`. Prefira `Assumptions` explícito a filtrar depois.
7. **Sem constante de integração** em primitivas: `Integrate[f, x]` devolve um representante arbitrário; compare primitivas com `Simplify[D[F, x] - f]`.
8. **Ordens de grandeza infinitas**: integrais com expoentes simbólicos geram `Gamma`/condições `Re[...]`, jamais respostas reais isoladas — filtrar com `Refine[..., assumptions]`.
9. **Regiões e limites implícitos**: `{x, y} \[Element] reg` exige `ImplicitRegion` bem-posta; `Disk[]` sem argumentos dá o disco unidade (`Pi`).
10. **`DiracDelta` funciona**, mas só em integrais definidas; indefinida devolve objeto formal.

## Funcoes relacionadas — comparacao

| Função | Resultado | Condições | Singularidades | Uso |
|---|---|---|---|---|
| `Integrate[f, {x,a,b}]` | exato ou `ConditionalExpression` | gera automaticamente | exige `PrincipalValue` | valor simbólico |
| `NIntegrate[f, {x,a,b}]` | float adaptativo | não verifica convergência | detecta e avisa | número rápido |
| `Integrate[..., PrincipalValue->True]` | PV de Cauchy | — | resolve pólo simples | simétrico |
| `Limit` + `Integrate` | família + limite | opcional | — | assíntotas → `LimitNested.md` |
| `Series` + termo a termo | expansão | — | — | aproximações |
| `Sum` | séries discretas | idem | — | análogo discreto |
| `RegionMeasure`/`Volume` | medida | — | — | integral de 1 |
| `Assuming` / `$Assumptions` | wrapper de hipóteses | — | — | simplifica saídas |

Comparação executada (mesma integral, dois motores):
```mathematica
Integrate[Exp[-x^2], {x, -Infinity, Infinity}]   (* -> Sqrt[Pi] *)
N[Integrate[Exp[-x^2], {x, -Infinity, Infinity}], 20]  (* -> 1.7724538509055160273 *)
NIntegrate[Exp[-x^2], {x, -Infinity, Infinity}]        (* -> ≈ 1.77245 *)
```
Regra prática: `Integrate` quando precisa de forma fechada e condições; `NIntegrate` quando só o número importa ou quando `Integrate` excede o tempo disponível.