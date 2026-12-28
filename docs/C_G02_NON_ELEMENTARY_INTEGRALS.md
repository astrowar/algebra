# C-G02 — Integrais sem primitiva elementar: avaliação de redesenho

> Avaliação de redesenho (pendência C-G02, `docs/PENDENCIAS.md` §C; citada em
> `FUTURE.md` como item "needs redesign"). Estado medido contra HEAD `277e1c1a`
> (branch `v2`), suíte `host-dev`. **Este documento não fecha C-G02**: ele
> registra o que falta, o que é aproveitável e o que foi entregue como fatia
> contida. `docs/PENDENCIAS.md` continua sendo o índice vivo (não editado aqui).

## 1. Estado atual (medido)

| Face | `∫sin(exp(x)) dx` | `∫erf(x²) dx` |
|---|---|---|
| `integrate()` | `Unevaluated`, `value` nulo (pin em `tests/gaps_refusals_test.cpp:76`) | `Unevaluated`, `value` nulo (pin `:81`) |
| `integrate_definite(..., 0..1)` | `Unevaluated` + `NotSupported` (sondado) | `Unevaluated` + `NotSupported` (sondado) |
| `n_integrate()` (numérica) | fora desta tabela: quadratura adaptativa em `double`, devolve `MachineApproximation` — valor numérico, **não** antiderivada | idem |

Ou seja: hoje a recusa é "nenhuma linha de `integrate.cpp` reconheceu a forma".
Não há prova de não-elementaridade: `IntegrationStatus::ProvenNonElementary`
existe (`include/symmath/calculus/integrate.hpp:70`) mas **nunca é produzido**
— só o nome canônico existe (`integration_status_name`, `src/calculus/integrate.cpp:3541`).
O rótulo "não elementar" nos testes é convenção de gap, não um veredito do motor.

## 2. "Não elementar" é o enquadramento errado para os dois casos

Pelo critério de Liouville/Risch, `sin(exp(x))` e `erf(x²)` não têm primitiva
**elementar**, mas ambos têm forma fechada no catálogo de funções especiais que
o motor já possui — falta a linha que as publica, não a função:

- `∫sin(exp(x)) dx = Si(exp(x))` (substituição `u = exp(x)`; `Si(u) = ∫₀^u sin(t)/t dt`).
  `FnKind::Si` já existe, com regra de derivação `sin(u)/u·u'` e avaliação
  numérica por Taylor (`src/numeric/num_detail.cpp:221`, `si_taylor`). Nenhuma
  linha de integração o usa.
- `∫erf(x²) dx = x·erf(x²) − erf(x) + (2x/√π)·e^(−x²)` (por partes:
  `d/dx[x·erf(x²)] = erf(x²) + (4x²/√π)e^(−x²)`, e `∫x²e^(−x²)dx` é momento
  gaussiano com `erf(x)` — linhas `row_erf_gauss` / `row_gauss_odd_moment` já
  existem para `∫e^(−x²)` e `∫x^(2n)e^(−x²)`).

Casos genuinamente sem forma fechada no catálogo (ex.: `∫exp(x³)dx`,
`∫arcsin(x)·cosh(x)dx` — já tratados como obsoletos em KF-2 na auditoria)
não se salvam por linha de catálogo: só por série ou quadratura.

## 3. O que está faltando (três frentes, não uma)

### 3.1 Antiderivadas de funções especiais (aproveitável, esforço M)

O que falta é uma camada de linhas de integração sobre o catálogo existente:

1. `sin/cos(exp(afim))` → `Si`/`Ci` de `exp(afim)` (a linha de `Si` é o caso
   `u' = u`); análogo `e^(afim)/afim` → `Ei` (`FnKind::Ei` já tem derivada
   `e^u/u·u'`).
2. Redução de `erf(polinômio)` por partes até momentos gaussianos
   `∫x^{2n}e^(−x²)dx` (já fechados), generalizando a linha afim atual de `erf`.
3. Verificação pelo oráculo já existente (`verified_primitive` /
   `confirmed_antiderivative`): cada linha nova é provada pela derivação da
   candidata, como as demais — sem confiança própria.

Sem isso, o motor continuará recusando formas que a própria matemática da
casa já expressa. **Isto é patch, não redesenho** — e é o próximo passo
recomendado (ver §5).

### 3.2 Decisão de não-elementaridade (redesenho, esforço L)

Para *provar* `ProvenNonElementary` seria preciso um procedimento à la Risch
(ou pelo menos uma decisão de classe para famílias parametrizadas: `∫f(g(x))`
com `g` transcendental, `∫e^{P(x)}`, …). Hoje o motor não tem nenhuma máquina
dessa natureza; inventá-la é o verdadeiro redesenho e está fora de qualquer
fatia contida. Até lá, a disciplina correta é a atual: recusa nomeada
(`Unevaluated` + `NotSupported`), nunca palpite.

### 3.3 Quadratura (existe, não confundir com antiderivada)

`n_integrate` (`include/symmath/numeric/integrate.hpp:56`) já integra
numericamente integrais definidas por Simpson adaptativo em `double`, com
origem rotulada (`MachineApproximation`). Ela responde "quanto vale
`∫₀¹ sin(exp(x))dx` aproximadamente", nunca "qual é a primitiva". Ampliar
precisão (multiprecisão) ou acoplá-la a `integrate_definite` como fallback
numérico com `Estimated` declarado é decisão de contrato separada — não é
parte desta fatia.

## 4. Fatia contida entregue: série da antiderivada (C-G02 parcial)

`antiderivative_series(expression, variable, order, expansion_point)` em
`include/symmath/calculus/series.hpp` / `src/calculus/series.cpp`: expande o
integrando com `series()` em um ponto **finito** e integra termo-a-termo com
`integrate_series()`. A primitiva publicada é a série que **se anula no ponto
de expansão**, com truncamento nomeado pelo residual `O(u^(order+1))`,
`u = x − x₀` (`order` é a ordem da expansão do integrando; a antiderivada
retem expoentes estritamente menores que `order+1`).

Para que `sin(exp(x))` em `x₀ = 1` funcionasse, `integrate_series` /
`differentiate_series` foram generalizados de coeficientes **racionais** para
**constantes fechadas exatas** (`calc_detail::is_closed_form`: sem variável
livre, sem log/potência fora de domínio — ex.: `sin(e)`, `cos(e)`, `e^k`).
A operação termo-a-termo só divide/multiplica por inteiros (`k+1`, `k`), logo
a exatidão se preserva; um coeficiente com variável livre continua recusando.
Pin atualizado: `differentiate_series(series(exp(x), x, 4, 1))` agora resolve
(antes recusava por "coeficiente e não-racional" — era artefato do parser
racional, não matemática).

Limites declarados da fatia (todos pinados em
`tests/calculus_sum_product_test.cpp`, cenário `antiderivada_em_serie_C_G02`):

- `sin(exp(x))` em `x₀ = 1` resolve (ordem 6 ⇒ antiderivada de ordem 7),
  some em `x = 1` e sua derivada recupera a série do integrando.
- `sin(exp(x))` em `x₀ = 0` **recusa nomeada**: o coeficiente `sin(1)` não
  dobra para racional no gate histórico de `series()` (apenas centros
  constantes não-nulos aceitam coeficientes `Fn`). É uma limitação de
  `series()`, não da integração termo-a-termo.
- Ponto no infinito / simbólico: ausência nomeada.
- O residual é truncatura formal, **não** cota de erro: a série de
  `sin(exp(x))` converge para todo `x` (função inteira), mas o motor não
  publica bound de resto — quem usa deve tratar `O(u^(order+1))` como
  truncamento, não como estimativa de erro.

`integrate()` e `integrate_definite()` continuam recusando os dois casos
originais — a fatia publica **só** a truncatura de série.

## 5. Recomendação de ordem

1. **Linhas de funções especiais** (§3.1): `Si`/`Ci` para `sin/cos(exp(afim))`
   e `erf(polinômio)` por momentos gaussianos — fecha os dois casos de C-G02
   em forma fechada, com verificação pelo oráculo. Esforço M, fatia por fatia.
2. **Série** (§4): entregue; estender o gate de `series()` em `x₀ = 0` para
   coeficientes fechados (não só racionais) é o passo natural se a série
   vier a ser usada rotineiramente em Maclaurin.
3. **Decisão Risch** (§3.2): redesenho próprio, só após (1)–(2) esgotarem as
   famílias com forma fechada no catálogo.

## 6. Fatia contida entregue (residual C-G02): decisão de classe estreita

`decide_integral_elementarity(expression, variable)` em
`include/symmath/calculus/integrate.hpp` / `src/calculus/integrate.cpp`
(`ElementarityVerdict` + `IntegralElementarityDecision`). É uma decisão de
**classe estreita**, não um algoritmo Risch completo: só decide integrais da
forma (polinômio racional em `Q`) × (`exp(P)` | `sin(P)` | `cos(P)` | `erf(P)` |
`sin/cos(exp(P))`), com `P` polinômio racional de uma variável. Fora dessa
classe (coeficiente racional não-polinomial, argumento não-polinomial, mais
de um fator transcendental) devolve `NotInClass` — nunca um veredito de
não-elementaridade por palpite.

Método, por família:

- **`R·exp(P)` e `R·sin(P)` / `R·cos(P)`** — resolve exatamente em `Q` o
  sistema de Liouville `S' + P'·S = R` (resp. o sistema pareado
  `S' + P'·T = target_sin`, `T' − P'·S = target_cos` para `S·sin(P) + T·cos(P)`),
  com `deg(S), deg(T) ≤ deg(R)`, por Gauss exata (`detail::rat_gauss_solve`).
  Solução ⇒ `HasElementaryForm` (ex.: `x·exp(x²)`, `x·sin(x²)`, `sin(x)`);
  sem solução e `deg(P) ≥ 2` ⇒ `ProvenNonElementary` (ex.: `exp(x²)`,
  `exp(x³)`, `sin(x²)`, `cos(x²)`). A completude do teste polinomial usa que
  um `S` racional com polo teria polo de ordem maior em `S' + P'·S` (com `P`
  polinomial), logo `R` polinomial força `S` polinomial; para `sin/cos` a
  forma exponencial `e^{±iP}` reduz ao mesmo argumento sobre `Q(i)`.
- **`erf(P)`, `deg(P) ≥ 2`** — por partes, `∫R·erf(P) = Q·erf(P) − ∫Q·P'·e^(−P²)`
  com `Q` antiderivada polinomial de `R` (constante `2/√π` irrelevante):
  reduz ao caso `exp(−P²)`. Assim `erf(x²)` é `ProvenNonElementary` porque
  `x²·e^(−x⁴)` não tem `S` polinomial. `erf` afim fica `NotInClass` (linha
  afim do catálogo).
- **`sin/cos(exp(P))` só com coeficiente constante racional e `deg(P) ≥ 2`**
  ⇒ `ProvenNonElementary` (ex.: `sin(exp(x²))`). Coeficiente proporcional a
  `P'` (substituição `w = exp(P)` que fecha em `Si`/`Ci`) e grau ≤ 1 ficam
  `NotInClass`.

Contrato preservado: o veredito **não** altera `integrate()` — casos
`ProvenNonElementary` sem forma especial continuam `value` nulo +
`Unevaluated` (ex.: `exp(x³)`, `sin(x²)`, `sin(exp(x²))`, `erf(x²)`). O caso
`exp(x²)` é `ProvenNonElementary` **no sentido elementar** apesar de o motor
publicar a forma especial `Erfi` — o veredito mede elementaridade no sentido
de Liouville, não ausência de forma no catálogo. Os motivos nomeados
(`non_elementary_exp_polynomial`, `non_elementary_trig_polynomial`,
`non_elementary_trig_exp_polynomial`, `non_elementary_erf_polynomial`,
`not_in_non_elementary_class`, `non_elementary_decision_incomplete`) são
literais diagnósticos do veredito — deliberadamente fora da matriz
normativa: a trava OAD-103 mantém `Calculus×NotSupported` como canal
tipado com zero literais.

Residual restante: `R` racional não-polinomial (ex.: `(1/x)·exp(x²)`),
`sin/cos(exp(P))` com coeficiente não-constante, `erf` de argumento
não-polinomial, produtos de dois fatores transcendentais e qualquer Risch
geral — todos `NotInClass`/`Undecided` nomeados. Pins em
`tests/gaps_refusals_test.cpp` (`test_b2_non_elementary_decision`).
