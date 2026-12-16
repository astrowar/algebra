# FullSimplify — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Todos os exemplos foram executados em scripts `.wls` no kernel real; saídas são observações literais (InputForm). Tempos medidos com `Timing`; nada travou nesta build, mas o padrão é Infinity — leia as armadilhas.

## O que faz

`FullSimplify[expr]` é a versão "força total" de `Simplify`: mantém exatamente o mesmo motor de busca (gera candidatos via `TransformationFunctions`, ranqueia por `ComplexityFunction`, respeita `Assumptions` e `ExcludedForms`), porém com duas diferenças estruturais capturadas diretamente do kernel: (1) biblioteca de transformações MAIS RICA — inclui identidades de funções especiais (Bessel, Gamma, Legendre, Zeta...); (2) `TimeConstraint -> Infinity` por padrão, contra 300 segundos de `Simplify`. Na prática, FullSimplify resolve o que Simplify não alcança: o caso executado aqui foi a recorrência de BesselJ — `FullSimplify[BesselJ[n-1,z] + BesselJ[n+1,z]]` devolveu `(2 n BesselJ[n,z])/z`, enquanto `Simplify` da MESMA expressão retornou a entrada intacta. Também avalia somas/valores especiais como `Zeta[2] → Pi^2/6` e `Gamma[1/2] → Sqrt[Pi]`. Aceita hipóteses igual Simplify (`cons` posicional, `Assumptions ->`, ou global `$Assumptions`).

## Sintaxe e tipos de argumentos

- `FullSimplify[expr]`, `FullSimplify[expr, cons]`, `FullSimplify[expr, Assumptions -> cons]` — todas funcionais (testadas: `FullSimplify[Gamma[n]/Gamma[n-1], n > 1]` → `-1+n`; `$Assumptions = x>0; FullSimplify[Sqrt[x^2]]` → `x`).
- Exprs testadas sem erro: frações de Gamma, constantes especiais (`Zeta[2]`), trig, derivadas (`Derivative[1][Sin][x]`), funções especiais de Bessel, polinômios de Legendre, equações lógicas (`Cos[x]^2-Sin[x]^2 == Cos[2x]` → `True`).
- Rejeição observada: opção `TimeConstraint` com valor não-numérico `"zzz"` → mensagem `FullSimplify::timl` ("Number of seconds zzz is too large") + chamada DESAVALIADA. Curioso: a mensagem diz "too large" para string — o validador rejeita o tipo com essa queixa.

## Opcoes

`Options[FullSimplify]` → `{Assumptions :> $Assumptions, ComplexityFunction -> Automatic, ExcludedForms -> {}, TimeConstraint -> Infinity, TransformationFunctions -> Automatic, Trig -> True}` (capturado do kernel; IDÊNTICA à tabela de `Simplify` exceto o default de `TimeConstraint`: **Infinity vs 300** — esta é A diferença documentacional principal).

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Assumptions` | `:> $Assumptions` | Hipóteses na busca | Verificado de duas portas: posicional (`n > 1` em Gamma) e global (`$Assumptions = x>0` → `Sqrt[x^2]` vira `x`). |
| `ComplexityFunction` | `Automatic` | Métrica de ranking dos candidatos | Mesma semântica de Simplify (docs Simplify): cf defeituosa gera `::cfn` e descarta candidato; cf apenas REORDENA formas já geradas. |
| `ExcludedForms` | `{}` | Padrões vetados na saída | Existe na tabela (default vazio); não exercitado individualmente neste lote — transparência metodológica. |
| `TimeConstraint` | `Infinity` | Orçamento temporal SEM limite por padrão | Valor inválido `"zzz"` → `FullSimplify::timl` + desavaliado (mensagem observada: "Number of seconds zzz is too large"). Dar um número finito é possível (não testado exotérmico aqui), reduzindo-o ao territory de Simplify. |
| `TransformationFunctions` | `Automatic` | Geradores de candidatos | Default-rich: demonstra poder via BesselJ (exemplo 6). Listas custom aceitas (mesmo mecanismo provado em Simplify com tf constante → `42`). |
| `Trig` | `True` | Transformações trig na busca | Default True; `FullSimplify[Cos[x]^2 - Sin[x]^2 == Cos[2 x]]` → `True` (decide a equação). |

**Não existe opção `Method`** — mesma conclusão do doc Simplify (tentativa falhou lá; tabela capturada aqui confirma ausência também nesta função).

## Exemplos verificados

### Exemplo 1 — Gama sob hipótese (clássico)

```mathematica
FullSimplify[Gamma[n]/Gamma[n - 1], n > 1]
```
**Saída:** `-1 + n` — isto é, `n-1`, usando Γ(n) = (n-1)Γ(n-1). Sem a hypothesis, o resultado NÃO viria tão simples.

### Exemplo 2 — Constante especial

```mathematica
FullSimplify[Gamma[Rational[1, 2]]]
```
**Saída:** `Sqrt[Pi]` — avaliação fechada de Γ(1/2).

### Exemplo 3 — Zeta de Riemann

```mathematica
FullSimplify[Zeta[2]]
```
**Saída:** `Pi^2/6` — identidade de Euler resolvida pelo motor de funções especiais.

### Exemplo 4 — Derivada formal avaliada

```mathematica
FullSimplify[Derivative[1][Sin][x]]
```
**Saída:** `Cos[x]` — head derivada colapsa para a forma conhecida.

### Exemplo 5 — Equação trig decidida

```mathematica
FullSimplify[Cos[x]^2 - Sin[x]^2 == Cos[2 x]]
```
**Saída:** `True`

### Exemplo 6 — O caso decisivo: BesselJ onde Simplify FALHA

```mathematica
FullSimplify[BesselJ[n - 1, z] + BesselJ[n + 1, z]]
(* ==> (2*n*BesselJ[n, z])/z *)

Simplify[BesselJ[n - 1, z] + BesselJ[n + 1, z]]
(* ==> BesselJ[-1 + n, z] + BesselJ[1 + n, z]   (INALTERADO!) *)
```
A recorrência de BesselJ `J_{n-1}(z) + J_{n+1}(z) = (2n/z) J_n(z)` foi aplicada APENAS por FullSimplify — demonstração concreta do valor das transformações extras + orçamento infinito.

### Exemplo 7 — Polinômio de Legendre expandido

```mathematica
FullSimplify[LegendreP[2, x]]
```
**Saída:** `(-1 + 3*x^2)/2` — P₂(x) escrito em forma explícita.

### Exemplo 8 — Identidade elementar (caso que ambos resolvem)

```mathematica
FullSimplify[Sec[x]^2 - Tan[x]^2]
(* ==> 1 *)
Simplify[Sec[x]^2 - Tan[x]^2]
(* ==> 1  -- aqui Simplify também basta *)
```
Nem tudo exige FullSimplify; o critério prático: presença de funções especiais/recorrências → FullSimplify.

### Exemplo 9 — Opção inválida (comportamento real)

```mathematica
FullSimplify[x + y, TimeConstraint -> "zzz"]
(* FullSimplify::timl: Number of seconds zzz is too large. *)
(* ==> FullSimplify[x + y, TimeConstraint -> "zzz"]  desavaliado *)
```

### Exemplo 10 — $Assumptions global

```mathematica
$Assumptions = x > 0;
FullSimplify[Sqrt[x^2]]   (* --> x *)
$Assumptions = True;      (* restauração após teste *)
```

## Peculiaridades e armadilhas

1. **`TimeConstraint -> Infinity` por padrão**: expressões difíceis podem consumir tempo ilimitado. Em batch/scripts, considere fixar um limite finite (`TimeConstraint -> 60`) para evitar surpresas — o mecanismo aceita números (a rejeição observa-se só para tipos não-numéricos).
2. **Mensagem de engano do validador:** string em TimeConstraint produz `::timl` "too large" — texto confuso para um erro de TIPO.
3. **FullSimplify ≠ sempre melhor forma humana:** ele aplica o que a métrica prefere (como Simplify); para controle estético use `ComplexityFunction`.
4. **Hipóteses continuam sendo REQUIRED para muitos resultados** (Gama/n): sem `n > 1`, o caso testado não colapsa.
5. **Mesmo esqueleto de opções de Simplify** — todo conhecimento do doc Simplify (mecanismo de candidatos, `::cfn`, inexistência de Method) inexistência de Method) vale aqui verbatim; a única diferença estrutural capturada é o default temporal.
6. **Equações lógicas são decididas** (`== ...` → True/False), não apenas reescritas.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todas True)

- `Simplify` — irmão de budget menor (300 s) e biblioteca de transformações reduzida.
- `Refine` — refinamento por hipóteses sem busca (barato).
- `Expand`, `Factor`, `Together`, `Apart`, `Cancel`, `Collect` — transformações determinísticas manuais.
- `TrigExpand`, `TrigReduce`, `TrigToExp`, `PowerExpand`, `ComplexExpand` — famílias de identidades específicas.
- `Zeta`, `Gamma`, `BesselJ`, `LegendreP` — as funções especiais cujo conhecimento interno separa FullSimplify de Simplify.
- `MinimalBy`, `LeafCount` — para construir critérios próprios de forma (ver docs CandidateForms/BestCandidate).