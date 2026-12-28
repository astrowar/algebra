# C-G02 — Integrais sem primitiva elementar: avaliação de redesenho

> §8 (lote atual) acrescenta exp(P racional) e produtos de >2 fatores.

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
forma (polinômio racional ou racional `A/D` em `Q`) × (`exp(P)` |
`sin(P)` | `cos(P)` | `erf(P)` | `sin/cos(exp(P))` |
`exp(P)·sin/cos(Q)`), com `P`/`Q` polinômios racionais de uma variável.
Fora dessa classe (argumento não-polinomial, mais de dois fatores
transcendentais, ...) devolve `NotInClass` — nunca um veredito de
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
  com `Q` antiderivada de `R` (constante `2/√π` irrelevante): reduz ao
  caso `exp(−P²)`. Assim `erf(x²)` é `ProvenNonElementary` porque
  `x²·e^(−x⁴)` não tem `S` polinomial. `erf` afim fica `NotInClass` (linha
  afim do catálogo). Coeficiente polinomial ⇒ `Q` polinomial; coeficiente
  racional ⇒ `Q` racional quando existe (§7).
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

Residual restante (atualizado no §7): `sin/cos(exp(P))` com coeficiente
não-constante, `erf` de argumento não-polinomial, produtos de mais de
dois fatores transcendentais e qualquer Risch geral — todos
`NotInClass`/`Undecided` nomeados. Pins em
`tests/gaps_refusals_test.cpp` (`test_b2_non_elementary_decision`).

## 7. Fatia contida entregue (lote 28): `erf` com coeficiente racional e lacuna Risch restante

`erf(P)` com coeficiente **racional** `R = A/D` (`deg(P) ≥ 2`) agora usa a
mesma redução por partes de §6, mas com a antiderivada **racional** de `R`:

- **`ne_rational_antiderivative(R)`** — busca `Q = U/D` com
  `deg(U) ≤ deg(A)+1` (o grau de `Q` em infinito é `≤ deg(A)−deg(D)+1`, logo
  `U = Q·D` tem esse teto; se existe antiderivada racional, `U` é
  polinomial com esse denominador). Equação polinomial
  `U'·D − U·D' = A·D`, resolvida exatamente por `rat_gauss_solve`.
  Consistente ⇒ `Q` é antiderivada genuína de `R` (a equação é a
  definição de `Q'`); inconsistente ⇒ nenhuma antiderivada racional existe
  para o `D` dado (a ansatz é completa), logo `Q` é logarítmica/outra e a
  redução por partes sai da classe racional ⇒ `NotInClass`.
- **Redução** — com `Q` racional, o coeficiente reduzido é `Q·P'`
  (racional) e o caso `exp(−P²)` é decidido por
  `ne_solve_exp_rational` (ansatz `S = U/D`, limpeza de `D²`, já em §6).
  Inconsistente ⇒ `ProvenNonElementary` (`non_elementary_erf_polynomial`).
  Consistente só é `HasElementaryForm` no caso trivial coeficiente
  reduzido nulo (o termo `Q·erf(P)` em si não é elementar); qualquer outro
  `Consistent` seria inesperado e cai em `Undecided`, nunca em palpite.

Pins novos (`tests/gaps_refusals_test.cpp`):

- `∫erf(x²)/x²` ⇒ `ProvenNonElementary` (`Q = −1/x` racional, coeficiente
  reduzido `−2` para `exp(−x⁴)`); idem `∫erf(x³)/x²`.
- `∫erf(x²)/x` e `∫erf(x)/x` ⇒ `NotInClass` (`Q = log`, não racional —
  a redução por partes não fica na classe racional; `erf(x)/x` também tem
  `deg(P) = 1`).
- Coeficiente racional de `exp`: `∫(x²−2)/x³·exp(x)` e
  `∫(2x²−1)/x²·exp(x²+1)` ⇒ `HasElementaryForm` (`S = (x+1)/x²` e
  `S = 1/x`, respectivamente). Correção de exemplo: `∫2x/x²·exp(x²)`
  (`= (2/x)·exp(x²)`) é `ProvenNonElementary` — a primitiva `exp(x²)/x`
  tem derivada `(2 − 1/x²)·exp(x²)`, não `(2/x)·exp(x²)`.

### Lacuna Risch restante (não entregue)

- **Exponenciais de função racional**: `exp(P)` com `P` racional não
  polinomial (ex.: `exp(1/x)`, `exp(x/(x+1))`) — o argumento de Liouville
  de polo (polo de `S` amplificado por `S' + P'·S`) não se aplica quando
  `P'` tem polos; exige a análise de polos de `P`/`P'` e a redução de
  Risch para expoentes racionais (tarefa de Hermite/Risch-Nevanlinna).
- **Produtos de mais de dois fatores transcendentais** (ex.:
  `exp(P)·sin(Q)·cos(R)`, `erf(P)·exp(Q)`): o sistema pareado de dois
  fatores não se generaliza por acréscimo de colunas sem a teoria de
  torres de Liouville/Risch (relações algébricas entre expoentes).
- **`erf` de argumento não-polinomial** (ex.: `erf(sin(x))`, `erf(1/x)`):
  a redução por partes produz `exp(−P²)` com `P` não-polinomial, fora do
  caso `exp` decidido; `erf` também não é função de Liouville padrão.
- **`sin/cos(exp(P))` com coeficiente não-constante** e casos `deg(P) < 2`:
  o limiar `deg ≥ 2` e a completude da ansatz polinomial/racional não
  cobrem o grau baixo (decisão fica `Undecided`/`NotInClass`).
- **Risch geral**: funções algébricas, logaritmos, torres de expoentes
  aninhados, integração em termos finitos completa (redução de Hermite,
  integrais de Risch para extensões de Liouville, teste de
  elementaridade via diferenciação de torres) e construção da primitiva
  (hoje a decisão só nomeia o veredito; `integrate()` segue `Unevaluated`
  nos casos provados).

## 8. Fatia contida entregue (lote 29): `exp(P)` com P racional e produtos de >2 fatores

`decide_integral_elementarity` (`src/calculus/integrate.cpp`,
`include/symmath/calculus/integrate.hpp`) ganha duas extensões; o
veredito continua não alterando `integrate()`.

### 8.1 Exponenciais de função racional (`ne_solve_exp_rational_p`)

Para `R·exp(P)`, `P = Ap/Dp` racional não polinomial e `R = A/D`:
ansatz `S = U/D` e limpeza `D²·Dp²`:
`U'·(D·Dp²) − U·(D'·Dp²) + U·((Ap'·Dp − Ap·Dp')·D) = A·D·Dp²`.
Completude sem limiar de grau: um polo de `S` de ordem `m` num polo de
ordem `r≥1` de `P` dá polo de ordem `m+r+1` em `P'·S` (dominante sobre
`m+1` em `S'`); logo `m+r+1 ≤` ordem do polo de `R`, e sem polo de `P`
`m+1 ≤` ordem do polo de `R` — em ambos os casos `m ≤ s−1`, o
`denominador` reduzido de `S` divide `D`. Em infinito, `deg(P')≥0`
dá `deg(U) ≤ deg(A)` e `deg(P')≤−2` (o termo `x⁻¹` de uma derivada
racional é resíduo zero) dá `deg(U) ≤ max(deg(A)+1, deg(D))`. Portanto
inconsistência do sistema exato em `Q` é `ProvenNonElementary` com o
motivo `non_elementary_exp_rational`; consistência é
`HasElementaryForm`. `P` constante (`P'=0`) segue `Undecided`.

Pins (`tests/gaps_refusals_test.cpp`,
`test_b2_non_elementary_rational_p_and_multi`): `exp(1/x)`,
`x·exp(1/x)`, `exp(x²/(x²+1))`, `exp(−1/x)` e `exp(1/x)/x` ⇒
`ProvenNonElementary`; `(x+1)/x·exp(−1/x)` ⇒ `HasElementaryForm`
(`S = x`).

### 8.2 Produtos de >2 fatores (`ne_reduce_trig_products`)

`exp(A)·exp(B)` funde-se em `exp(A+B)` (argumentos polinomiais) e
produtos de `sin/cos` reduzem par a par por soma de produtos
(`sin A·sin B`, `cos A·cos B`, `sin A·cos B`, `cos A·sin B` → soma de
termos com no máximo um fator trig); cada somando final decide pelo
sistema pareado de ≤1 fator trig já existente (exp·trig / trig puro /
exp puro, coeficiente polinomial ou racional). Todos consistentes ⇒
`HasElementaryForm`; um somando inconsistente com `deg≥2` ⇒
`ProvenNonElementary` (motivo por tipo de somando). Os somandos
duplicados são fundidos, de modo que os expoentes `exp(P ± iQ)` finais
são distintos — a afirmação de que um somando sem forma elementar
torna a soma sem forma elementar usa a independência de Liouville
para expoentes distintos (decisão de design deste lote, registrada
aqui; `sin(0)` descarta o somando, `cos(0)=1` o deixa sem fator trig).

Pins: `exp(x)·sin(x)·cos(x)` ⇒ `HasElementaryForm` (`= ½·exp(x)·sin(2x)`);
`sin(x)·cos(x)` e `exp(x)·sin(x)²` ⇒ `HasElementaryForm`;
`exp(x²)·sin(x)·cos(x)` e `sin(x²)·cos(x)` ⇒ `ProvenNonElementary`.

### 8.3 Lacuna Risch restante (não entregue, após o lote 29)

- **`sin/cos` de `exp(P)` com coeficiente não-constante** e `deg(P) < 2`:
  o limiar `deg≥2` dos sistemas polinomiais permanece; `exp(P)` com `P`
  racional e `sin/cos(P)` com `P` racional também ficam de fora (só
  `exp` de `P` racional é decidido).
- **`erf` de argumento não-polinomial** (ex.: `erf(sin(x))`, `erf(1/x)`):
  a redução por partes produz `exp(−P²)` com `P` não-polinomial, fora
dos casos decididos; `erf` com outro fator transcendente segue
  `NotInClass`.
- **Produtos com fatores de tipos mistos além de exp·trig** (ex.:
  `erf(P)·exp(Q)`, `sin(exp(P))·cos(Q)`, potências transcendentais
  `sin(Q)²` como fator único de ordem >1 em vez de produto, logaritmos
  como fator): a redução por soma de produtos só cobre `sin/cos` de
  polinômios e `exp` de polinômios; relações algébricas entre expoentes
  distintos (`exp(P)·exp(Q)` com `P−Q` constante, etc.) não são
  tratadas além da fusão `exp(A)·exp(B)=exp(A+B)`.
- **Risch geral**: funções algébricas, logaritmos, torres de expoentes
  aninhados, redução de Hermite, teste de elementaridade por
  diferenciação de torres e construção da primitiva (hoje só o
  veredito é nomeado; `integrate()` segue `Unevaluated` nos provados).

## 9. Fatia contida entregue (lote 30): logaritmos e raízes de quadrática

`decide_integral_elementarity` (`src/calculus/integrate.cpp`,
`include/symmath/calculus/integrate.hpp`) ganha duas fatias antes do
despacho `exp`/`trig`/`erf`; o veredito continua não alterando
`integrate()`.

### 9.1 Logaritmos: `R(x)·log(x)^k` (`ne_try_log_power`)

Para `R` polinomial em `Q` e `k` inteiro `>= 0`, a decisão é
`HasElementaryForm`. Não é uma asserção pelo grau: `ne_log_power_elementary`
**constrói** o sistema de redução por partes. Uma primitiva da forma
`sum_j P_j(x)·log(x)^j` tem derivada `sum_j P_j'·log^j + sum_{j>=1}
j·P_j/x·log^(j-1)`; igualar coeficientes de `log^j` dá `P_k' = R` e
`P_j' + (j+1)·P_{j+1}/x = 0`. Escolhendo cada `P_j` com constante de
integração zero (`P_j(0)=0`), a divisão por `x` é sempre polinomial e o
sistema fecha de cima para baixo. Pins em
`tests/gaps_refusals_test.cpp` (`test_b2_log_and_sqrt_quad_decision`):
`log(x)`, `log(x)^2`, `x·log(x)`, `x·log(x)^2`, `(x^2-1)·log(x)^3` e
`log(x)·log(x)` ⇒ `HasElementaryForm`. Fora da fatia (⇒ `NotInClass`):
`k < 0` (ex.: `1/log(x)`, integral logarítmica `li`), `log` de argumento
otro que `x` (ex.: `log(x+1)`) e `log` combinado a outro fator
transcendente (ex.: `log(x)·exp(x)`).

### 9.2 Algébricas: `R(x)/sqrt(Q)` e `R(x)·sqrt(Q)` (`ne_try_sqrt_quadratic`)

Para `Q` polinomial de grau 1 ou 2 (coeficiente dominante não nulo) e
`R` polinomial, a decisão é `HasElementaryForm` pela substituição de
Euler: a integral se reduz a uma integral racional na nova variável,
logo elementar para todo `Q` de grau `<= 2`. A forma `R·sqrt(Q)` é
rebaixada a `(R·Q)/sqrt(Q)`. Aceitam-se também as grafias
`Pow(Q, -1/2)`, `Pow(Q, 1/2)` e `Pow(Pow(Q, 1/2), -1)`. Pins:
`1/sqrt(x^2+1)`, `x/sqrt(x^2+1)`, `sqrt(x^2+1)`, `1/sqrt((x-1)^2)`,
`1/sqrt(2x+1)` ⇒ `HasElementaryForm`. Fora da fatia (⇒ `NotInClass`):
`Q` de grau `>= 3`, potência de `sqrt(Q)` distinta de `+/-1/2` (ex.:
`1/(x^2+1)^(3/2)`) e mais de um fator radical.

### 9.3 Lacuna Risch restante (não entregue, após o lote 30)

- **Logaritmos gerais**: `log` de função não-constante (ex.:
  `log(x+1)`, `log(x^2+1)`), potências negativas de `log` (`li`),
  coeficientes racionais `A/D` (não só polinomiais) vezes `log^k`, e
  `log` em torres com `exp`/`sin`/`cos`.
- **Algébricas gerais**: `Q` de grau `>= 3`, potências fracionárias
  `Q^(p/q)` com `q > 2` ou `p` fora de `{+/-1}`, dois ou mais radicais
  distintos, e funções algébricas compostas (`sqrt(x+sqrt(x))`, etc.).
- **Torres transcendentais**: `exp`/`sin`/`cos` de funções que já são
  `log`/`sqrt` (ex.: `exp(log(x)^2)`, `sin(sqrt(x))`), torres de
  expoentes aninhados (`exp(exp(x))`), e a redução de Hermite para
  funções racionais em extensões algébricas.
- **Construção da primitiva**: as fatias 9.1–9.2 decidem o veredito
  (`HasElementaryForm`); `integrate()` não ganhou linhas de primitiva
  para elas neste lote (a decisão é nomeada, não a antiderivada).
- **Risch geral**: teste de elementaridade por diferenciação de
  torres completo, extensão de Liouville arbitrária e integração em
  termos finitos completos seguem residuais — este documento continua
  não fechando C-G02.

## 10. Fatia contida entregue: `log(g(x))`, torres `exp(exp(...))` e cúbica elíptica

`decide_integral_elementarity` (`src/calculus/integrate.cpp`,
`include/symmath/calculus/integrate.hpp`) ganha três fatias estreitas;
o veredito continua não alterando `integrate()` (casos provados
continuam `value` nulo + `Unevaluated`). Pins em
`tests/gaps_refusals_test.cpp`
(`test_b2_log_general_tower_elliptic_cubic`):

### 10.1 Logaritmos de argumento polinomial: `R(x)·log(g(x))^k` (`ne_try_log_general`)

Para `R` polinomial em `Q`, `g` polinomial não constante e `k` inteiro
`>= 1` (um único argumento `g`; `g` constante, dois argumentos
distintos ou coeficiente racional ficam `NotInClass`):

- **`k = 1` — sempre `HasElementaryForm`.** Por partes uma vez, com `Q`
  antiderivada polinomial de `R`: `∫R·log(g) = Q·log(g) − ∫ Q·g'/g`.
  O segundo termo é uma integral **racional** (`Q·g'/g` tem denominador
  `g`), logo elementar por frações parciais (logaritmos de fatores
  lineares e `arctan` de quadráticas sobre `C`). Não se usa a forma
  `sum_j P_j·log(g)^j` neste caso: ela exigiria `P_1·g'/g` polinomial,
  o que falha, por exemplo, para `g = x²+1` (`(x+c)·2x/(x²+1)` nunca é
  polinomial), embora a integral seja elementar. Pins: `log(x²)`,
  `log(1+x)`, `x·log(1+x)`, `log(x²+1)` ⇒ `HasElementaryForm`.
- **`k >= 2` — construção polinomial.** Ansatz `sum_j P_j(x)·log(g)^j`
  com `P_j` polinomiais; derivar dá `P_k' = R` e
  `P_j' + (j+1)·P_{j+1}·g'/g = 0` (`j < k`). De cima para baixo, a
  constante de integração de `P_{j+1}` é escolhida (sistema linear de
  uma incógnita em `Q`, por restos módulo `g` de `P_{j+1}·g'` e de `g'`;
  sem fatorar `g`) para que `P_{j+1}·g'` seja **divisível por `g`**,
  o que torna o passo seguinte polinomial. Sucesso da construção é a
  prova. Cobre potências de um polinômio linear (`g = a·(x−b)^m`:
  `log(1+x)²`, `x·log(1+x)²`, `(x²−1)·log(1+x)³`, `log(2x+1)³`) e
  `log(x²)²`. Falha da construção **não** prova nada ⇒ `NotInClass`:
  `log(x²+1)²` fica `NotInClass` (a ansaz polinomial não fecha; a
  expansão complexa `log(x²+1) = log(x+i)+log(x−i)` gera termos
  cruzados do tipo dilogarítmico, fora desta fatia — não se afirma
  aqui nem elementaridade nem não-elementaridade para esse caso).

### 10.2 Torres de exponenciais: `exp(H)` (`ne_is_exp_tower_argument`)

Com coeficiente **constante** racional apenas, `exp(H)` é
`ProvenNonElementary` (motivo `non_elementary_exp_exp_tower`) quando
`H` é torre não constante em `exp(P)` com `P` polinomial não constante:
`H = exp(P)` (ex.: `exp(exp(x))`, `exp(exp(x²))`, `exp(exp(2x))`),
`H` polinomial em um único átomo `exp(P)` (ex.: `exp(exp(x)²)`,
`exp(2·exp(x)+1)`) ou `H = exp(H')` com `H'` torre (`exp(exp(exp(x)))`).
Esboço: com `u = exp(P)`, `∫exp(Q(u))·(du/u)·(dx/du)` reduz a integrais
`∫exp(Q(u))/u du` com `Q` polinômio não constante — `Q` afim dá a
função `Ei`, `deg(Q) >= 2` dá o caso `exp` de polinômio de grau `>= 2`
de §6, ambos sem primitiva elementar pelo teste de torre de Liouville
para extensões exponenciais. Coeficiente não constante (ex.:
`x·exp(exp(x))`), `exp` de constante (`exp(exp(1))`), `exp(exp(1/x))`,
`sin/cos` de torre e expoentes mistos com `x` ficam `NotInClass` —
coeficiente proporcional a `P'` pode fechar por substituição, e a
fatia não decide esses casos. `integrate()` segue `Unevaluated` nos
casos provados.

### 10.3 Cúbica elíptica estreita: `1/sqrt(Q)`, `deg(Q) = 3` (`ne_try_elliptic_cubic`)

Só com **coeficiente constante não nulo** e `Q` **livre de quadrados**
(`mdc(Q, Q')` constante, conferido por divisão euclidiana em `Q`):
`ProvenNonElementary` (motivo `non_elementary_elliptic_cubic`). A curva
`y² = Q` é de gênero 1 e `dx/y` é um diferencial holomorfo não nulo;
`∫dx/sqrt(Q)` é integral elíptica de primeira espécie, sem primitiva
elementar — é a redução elíptica, não uma redução de Hermite
geral. Pins: `1/sqrt(x³+1)`, `2/sqrt(x³+1)`, `1/sqrt(x³+x)` ⇒
`ProvenNonElementary`. Fora (⇒ `NotInClass`): `R` não constante (ex.:
`x/sqrt(x³+1)`; e `x²/sqrt(x³+1)` é elementar, por `u = x³+1`),
fator repetido (ex.: `1/sqrt(x³)`, `1/sqrt((x−1)²(x+1))` — gênero 0),
expoente `1/2` (`sqrt(x³+1)`) ou `≠ −1/2`.

### 10.4 Lacuna Risch restante (não entregue, após esta fatia)

- **Hermite / algébricas gerais**: redução de Hermite em extensões
  algébricas (funções racionais em `sqrt(Q)` para `deg(Q) >= 3`,
  potências fracionárias `Q^(p/q)`, `q > 2`, vários radicais,
  `sqrt(x+sqrt(x))`, etc.); apenas o caso estreito 10.3 é decidido.
- **Logaritmos gerais**: `R` racional (não só polinomial) vezes
  `log(g)^k` com `k >= 2`, `k < 0` (`li`), produtos de `log` de
  argumentos distintos, `log` em torres com `exp`/`sin`/`cos`, e
  construção das primitivas (as fatias 10.1–10.3 só nomeiam o
  veredito).
- **Torres e transcendentes gerais**: `exp`/`sin`/`cos` de funções
  que já são `log`/`sqrt` (ex.: `exp(log(x)²)`, `sin(sqrt(x))`),
  torres com coeficiente não constante, `erf` de argumento
  não-polinomial e produtos de tipos mistos além das reduções
  existentes.
- **Risch geral**: teste de elementaridade por diferenciação de
  torres completo, extensão de Liouville arbitrária, redução de
  Hermite e integração em termos finitos completos seguem residuais —
  este documento continua não fechando C-G02.

## 11. Fatia contida entregue (hiperelíptica graus 4-5 e Hermite para racionais)

`decide_integral_elementarity` (`src/calculus/integrate.cpp`,
`include/symmath/calculus/integrate.hpp`) ganha duas fatias; o
veredito continua não alterando `integrate()` (casos provados seguem
`value` nulo + `Unevaluated`). Pins em `tests/gaps_refusals_test.cpp`
(`test_b2_hyperelliptic_and_hermite_rational`).

### 11.1 Hiperelíptica: `1/sqrt(Q)`, `deg(Q) = 4` ou `5`

Generalização do núcleo de §10.3 (`ne_try_inv_sqrt_squarefree`,
compartilhado com a cúbica elíptica, que mantém o motivo
`non_elementary_elliptic_cubic`). Só com **coeficiente constante não
nulo** e `Q` **livre de quadrados** (`mdc(Q, Q')` constante, por
divisão euclidiana em `Q`): `ProvenNonElementary` com o motivo
distinto `non_elementary_hyperelliptic`. A curva `y² = Q` tem gênero
`g = floor((deg(Q)-1)/2)` — `deg 4` ⇒ `g = 1`, `deg 5` ⇒ `g = 2` — e
`dx/y` é um diferencial holomorfo não nulo sobre uma curva de gênero
`>= 1`, sem primitiva elementar. Pins:
`1/sqrt(x⁴+1)`, `2/sqrt(x⁴+1)`, `1/sqrt(x⁴-x)`,
`1/sqrt(x⁵+1)` ⇒ `ProvenNonElementary`. Fora (⇒ `NotInClass`):
coeficiente não constante (ex.: `x/sqrt(x⁴+1)`), fator repetido
(ex.: `1/sqrt(x⁴)` — gênero 0), grau `>= 6`, expoente `1/2` ou
`!= -1/2`. Grau 6+ também é não-elementar na teoria (gênero `>= 2`),
mas fica fora desta fatia contida para não estender o teto sem
pin dedicado.

### 11.2 Hermite para racionais: `R = A/D` em `Q`

`ne_try_rational_hermite`, aplicado a integrandos racionais puros com
denominador não constante (antes do despacho transcendente):

1. **Parte polinomial.** Divisão polinomial `A = Q·D + A0`
   (`deg(A0) < deg(D)`): a primitiva de `Q` é polinomial; só
   `A0/D` precisa de redução.
2. **Passo de Hermite (núcleo livre de quadrados).** Com
   `G = mdc(D, D')` (mônico) e `S = D/G`: se
   `D = ∏ pᵢ^{eᵢ}`, então `G = ∏ pᵢ^{eᵢ-1}` e
   `S = ∏ pᵢ` é livre de quadrados — dividir o denominador pelo seu
   mdc com a derivada deixa exatamente esse núcleo. Busca-se
   `U` (`deg < deg(G)`) e `A1` (`deg < deg(S)`) com
   `A0/D = (U/G)' + A1/S`, i.e. em polinômios
   `A0·G = S·(U'·G − U·G') + A1·G²`, resolvido exatamente em `Q`
   por Gauss. Sistema consistente ⇒ denominador reduzido a `S`
   livre de quadrados, cuja primitiva é elementar por frações
   parciais (logs de fatores lineares, `arctan` de quadráticas
   sobre `C`) e o termo `(U/G)'` já é primitiva: `HasElementaryForm`.
   Pins: `1/(x²+1)` (arctan), `1/(x³-1)`, `1/x`, `x/(x²+1)`,
   `1/(x²+1)²` e `1/((x-1)²(x+1))` (fator repetido), `x³/(x²+1)`
   (parte polinomial).

   **Nunca `ProvenNonElementary` para racionais**: toda integral de
   função racional tem primitiva elementar sobre `C`. Sistema
   inconsistente ou teto de grau (`deg <= 16`, `max_k <= 64`) cai em
   `Undecided` (`Incomplete`), nunca em prova de não-elementaridade.
   Decisão de design: denominador constante (polinômio puro) fica
   `NoMatch` → `NotInClass`, preservando o pin histórico de
   `x²`; a parte polinomial de um racional *com* denominador não
   constante é removida no passo 1.

### 11.3 Lacuna Risch restante (não entregue, após esta fatia)

- **Algébricas gerais**: `1/sqrt(Q)` com `deg(Q) >= 6`, `R` não
  constante sobre `sqrt(Q)` de grau `>= 3`, potências fracionárias
  `Q^(p/q)` com `q > 2` ou `p != -1`, dois ou mais radicais, e
  redução de Hermite **em extensões algébricas** (racionais em
  `sqrt(Q)`), não só em `Q(x)`. O passo de Hermite de §11.2 é só
  para `Q(x)`.
- **Logaritmos em torres / racionais**: `R` racional vezes
  `log(g)^k` com `k >= 2`, `k < 0` (`li`), produtos de `log` de
  argumentos distintos e `log` em torres com `exp`/`sin`/`cos`.
- **Torres e transcendentes gerais**: `exp`/`sin`/`cos` de
  `log`/`sqrt`, torres com coeficiente não constante,
  `erf`/`sin`/`cos` de argumento racional não polinomial, e
  produtos mistos além das reduções existentes.
- **Construção da primitiva**: §11.1-11.2 (como as fatias
  anteriores) só nomeiam o veredito; `integrate()` não ganhou
  linhas de primitiva para elas, e o passo de Hermite só *prova*
  que a primitiva existe — não a publica.
- **Risch geral**: teste de elementaridade por diferenciação de
  torres completo, extensão de Liouville arbitrária e integração
  em termos finitos completos seguem residuais — este documento
  continua não fechando C-G02.

## 12. Fatia contida entregue (hiperelíptica grau >= 6, torre `log(log(x))` e quadrática via Euler)

`decide_integral_elementarity` (`src/calculus/integrate.cpp`,
`include/symmath/calculus/integrate.hpp`) ganha duas fatias e um
pin de via de decisão; o veredito continua não alterando
`integrate()` (casos provados seguem `value` nulo + `Unevaluated`).
Pins em `tests/gaps_refusals_test.cpp`
(`test_b2_high_degree_hyperelliptic_log_tower_quadratic`). Atualiza
a primeira bala de §11.3 (grau `>= 6` deixa de ser residual para
coeficiente constante e `Q` livre de quadrados).

### 12.1 Hiperelíptica: `1/sqrt(Q)`, `deg(Q) >= 6` (`ne_try_hyperelliptic_high_degree`)

Mesmo núcleo de §10.3/§11.1 (`ne_try_inv_sqrt_squarefree`), com
faixa `6..16` e motivo distinto `non_elementary_hyperelliptic_high_degree`.
Só com **coeficiente constante não nulo** e `Q` **livre de quadrados**
(`mdc(Q, Q')` constante): `ProvenNonElementary`. A curva `y² = Q`
tem gênero `g = floor((deg(Q)-1)/2)` — correção de leitura: `deg 6`
dá `g = 2` e `deg >= 7` dá `g >= 3` (não `>= 3` já no grau 6) — e
`dx/y` é um diferencial holomorfo não nulo sobre uma curva de
gênero `>= 1`, sem primitiva elementar. Pins:
`1/sqrt(x⁶+1)`, `1/sqrt(x⁷+1)`, `1/sqrt(x⁸+1)`, `2/sqrt(x⁶+1)` ⇒
`ProvenNonElementary` (com `integrate()` `Unevaluated`). Fora
(⇒ `NotInClass`): coeficiente não constante (ex.:
`x/sqrt(x⁶+1)`), fator repetido (ex.: `1/sqrt(x⁶)` — gênero cai),
expoente `1/2`, e `deg(Q) > 16` (teto `kNeMaxDegree` do leitor de
polinômios: `Pow(x, n)` com `n > 16` não é lido; a teoria continua
valendo, mas a fatia não decide acima do teto).

### 12.2 Torre logarítmica: `log(log(x))` (`ne_try_log_log_tower`)

Só `Log(Log(x))` com **coeficiente constante não nulo**:
`ProvenNonElementary` (motivo `non_elementary_log_log_tower`).
Por partes, `d/dx[x·log(log(x))] = log(log(x)) + 1/log(x)`, logo
`∫log(log(x)) dx = x·log(log(x)) − li(x)`. Se a primitiva fosse
elementar, `li(x) = x·log(log(x)) − F(x)` seria elementar (diferença
de funções elementares), contra o teorema de Liouville para a
integral logarítmica `∫dx/log(x)`. Fora (⇒ `NotInClass`):
coeficiente não constante (ex.: `x·log(log(x))` — o resto por
partes `∫R/(x·log(x))` não é `li`), profundidade `> 2`
(`log(log(log(x)))`), `log(log(g))` com `g != x` (ex.:
`log(log(x+1))`) e potências (`log(log(x))²`).

### 12.3 Quadrática em extensão: decisão pela linha de Euler (sem solver novo)

`1/sqrt(x²+1)` e `x/sqrt(x²+1)` já decidiam `HasElementaryForm`
antes desta fatia — via `ne_try_sqrt_quadratic` (substituição de
Euler, §9.2), hit **antes** do Hermite racional e das fatias
hiperelípticas em `decide_integral_elementarity`. Não há solver
novo de Hermite em `Q(x, sqrt(x²+1))`: para `Q` de grau `<= 2`,
a redução de Euler já cobre todo `R` polinomial, subsumindo o que
um passo de Hermite quadrático provaria. A fatia §12.3 só **pinna**
a via: decisão `HasElementaryForm` **e** `integrate()` resolve as
duas (primitiva publicada, ao contrário das fatias de decisão).

### 12.4 Lacuna Risch restante (não entregue, após esta fatia)

- **Algébricas gerais**: `1/sqrt(Q)` com `deg(Q) > 16` (teto do
  leitor), `R` não constante sobre `sqrt(Q)` de grau `>= 3`
  (ex.: `x/sqrt(x⁶+1)`; em geral exige redução de Hermite em
  `Q(x, sqrt(Q))` para reduzir a denominador livre de quadrados),
  potências fracionárias `Q^(p/q)` com `q > 2` ou `p != -1`, dois
  ou mais radicais, e funções algébricas compostas. §12.3 não é
  Hermite em extensão: é só Euler para grau `<= 2`.
- **Logaritmos em torres**: `log(log(g))` com `g` polinomial
  diferente de `x`, profundidade `>= 3`, `log(log(x))^k` com
  `k >= 2`, coeficientes não constantes, `R` racional vezes
  `log(g)^k`, `k < 0` (`li` direta), produtos de `log` de
  argumentos distintos e `log` em torres com `exp`/`sin`/`cos`.
- **Torres e transcendentes gerais**: `exp`/`sin`/`cos` de
  `log`/`sqrt`, torres com coeficiente não constante,
  `erf`/`sin`/`cos` de argumento racional não polinomial, e
  produtos mistos além das reduções existentes.
- **Construção da primitiva**: §12.1–12.2 só nomeiam o veredito;
  `integrate()` não ganhou linhas de primitiva para elas (o
  contrário de §12.3, que já publica).
- **Risch geral**: teste de elementaridade por diferenciação de
  torres completo, extensão de Liouville arbitrária, redução de
  Hermite em extensões algébricas e integração em termos finitos
  completos seguem residuais — este documento continua não
  fechando C-G02.

## 13. Fatia contida entregue: Hermite em `Q(x, sqrt(Q))` (graus 3–4) e potências fracionárias `q = 3, 4`

`decide_integral_elementarity` (`src/calculus/integrate.cpp`,
`include/symmath/calculus/integrate.hpp`) ganha duas fatias; o
veredito continua não alterando `integrate()` (casos provados
seguem `value` nulo + `Unevaluated`, e os casos
`HasElementaryForm` destas fatias só nomeiam o veredito — não
publicam primitiva). Pins em `tests/gaps_refusals_test.cpp`
(`test_b2_hermite_sqrt_deg34_and_fractional_power`). Atualiza
parcialmente a primeira bala de §12.4: `R` não constante sobre
`sqrt(Q)` de grau 3 ou 4 deixa de ser residual para expoente
`-1/2` e `Q` livre de quadrados; potências fracionárias
`q = 3, 4`, `p = -1`, `deg(Q) >= 3` e coeficiente constante
também deixam de ser residual. Graus `>= 5` com `R` não constante
e o restante de §13.3 continuam residuais.

### 13.1 Hermite em extensão quadrática: `R(x)/sqrt(Q)`, `deg(Q) = 3` ou `4`

`ne_try_hermite_sqrt_deg34`, aplicado **depois** das fatias de
coeficiente constante (§10.3, §11.1, §12.1), que mantêm seus
motivos (`non_elementary_elliptic_cubic`,
`non_elementary_hyperelliptic`,
`non_elementary_hyperelliptic_high_degree`). Só com `Q` livre de
quadrados — `mdc(Q, Q')` constante por divisão euclidiana em
`Q` —, `R` polinomial em `Q` e expoente `-1/2` (também na grafia
`Pow(Pow(Q, 1/2), -1)`). O passo de Hermite aqui é a redução de
**grau do numerador**, não a redução de denominador do caso
racional (§11.2): com `y = sqrt(Q)`,

    (U(x)·y)' = (2·Q·U' + Q'·U) / (2·y),

logo `R/y - (U·y)' = R0/y` com `R0 = R - (2·Q·U' + Q'·U)/2`.
Para `deg(R) >= deg(Q)-1` escolhe-se `deg(U) = deg(R) - deg(Q) + 1`
e resolve-se o sistema linear exato em `Q` (`rat_gauss_solve`)
para os coeficientes de `U`, nas equações dos graus
`deg(Q)-1 .. deg(R)`. O sistema é triangular (a equação de
grau mais alto envolve só o coeficiente dominante de `U`, com
coeficiente `a_d·(2·deg(U) + deg(Q))/2 ≠ 0`), logo sempre
consistente dentro dos tetos; o grau cai para
`deg(R0) <= deg(Q)-2`. O resto é a forma canônica:

- **Resto nulo** ⇒ a primitiva é `U·y` (algébrica):
  `HasElementaryForm`. Pins: `x²/sqrt(x³+1)` (`U = 2/3`),
  `x³/sqrt(x⁴+1)`.
- **Grau 3, resto `a + b·x` não nulo** ⇒ `ProvenNonElementary`
  (motivo `non_elementary_hermite_sqrt`): `a·dx/y` é um
  diferencial holomorfo não nulo sobre uma curva de gênero 1 e
  `x·dx/y` é de segunda espécie (polo de ordem 2 no infinito).
  Pins: `x/sqrt(x³+1)`, `(x²+1)/sqrt(x³+1)` (resto `1`).
- **Grau 4, resto `a + b·x + c·x²` com `a ≠ 0` ou `c ≠ 0`** ⇒
  `ProvenNonElementary` (mesmo motivo): `a` é a parte holomorfa
  e `c` a parte de segunda espécie. Pins: `x²/sqrt(x⁴+1)`,
  `(1+x)/sqrt(x⁴+1)` (resto `1+x`).
- **Grau 4, resto puro `b·x`** ⇒ terceira espécie (só polos
  simples no infinito): o argumento de gênero **não** prova
  não-elementaridade. Se `Q` é par (`Q(x) = Q2(x²)`,
  `deg Q2 = 2`), a substituição `u = x²` reduz a um radical
  quadrático e a decisão é `HasElementaryForm` — pin:
  `x/sqrt(x⁴+1) = (1/2)·asinh(x²)`. Se `Q` não é par, fica
  `NotInClass` (residual): pin `x/sqrt(x⁴+x³+1)`.

  **Correção registrada de um pin do briefing.** O briefing
  desta fatia listava `int(x/sqrt(x⁴+1), x)` como
  `ProvenNonElementary`. Isso é **matematicamente falso**:
  `d/dx[(1/2)·asinh(x²)] = x/sqrt(x⁴+1)`. A decisão implementada
  é `HasElementaryForm`, com a prova acima (resto puro `x` +
  `Q` par). Publicar `ProvenNonElementary` aqui seria o mesmo
  erro que as fatias anteriores evitavam ao manter
  `x/sqrt(x⁴+1)` como `NotInClass` (§11.1). A fatia Hermite
  não "fecha" esse caso por palpite: ela o distingue pelo
  resto puro `x` e pela paridade de `Q`.

Fora da fatia (⇒ `NotInClass`): `Q` com fator repetido
(ex.: `1/sqrt(x³)`, `1/sqrt((x-1)²(x+1))` — o gênero cai),
expoente `+1/2` (`sqrt(x³+1)`, `R·sqrt(Q)`), expoentes
`≠ -1/2`, `deg(Q) >= 5` com `R` não constante
(ex.: `x/sqrt(x⁶+1)`), mais de um fator radical e `R` racional
(não polinomial). `1/sqrt(x²+1)` continua `HasElementaryForm`
pela via de Euler (§12.3), antes desta fatia.

### 13.2 Potências fracionárias: `Q^(-1/3)` e `Q^(-1/4)`, `deg(Q) >= 3`

`ne_try_fractional_power`: só coeficiente **constante** não
nulo, `Q` livre de quadrados (`mdc(Q, Q')` constante),
`deg(Q) >= 3` (teto `kNeMaxDegree = 16` do leitor) e expoente
`-1/3` ou `-1/4` (também na grafia `Pow(Pow(Q, 1/q), -1)`).
⇒ `ProvenNonElementary` (motivo
`non_elementary_fractional_power`). A curva `y^q = Q(x)` tem
gênero `>= 1` em todos os casos (`(q, deg) = (3, 3)`:
gênero 1; `(4, 4)`: gênero 3; demais: a fórmula de
Riemann–Hurwitz dá gênero `>= 1`). O diferencial `dx/y` é
holomorfo em todo ponto finito (raiz simples de `Q`: ordem
`q-2 >= 1`), e no infinito é holomorfo exceto em três casos,
todos tratados: `(q, deg) = (3, 3)` e `(4, 4)` têm polos
simples no infinito com resíduos em razão uma raiz da unidade
(não racionais — não são `c` vezes inteiros, como exigiria um
diferencial de logaritmo), e `(4, 3)` tem polo de ordem 2 no
infinito (segunda espécie sobre gênero `>= 1`). Pins:
`1/cbrt(x³+1)`, `2/cbrt(x³+1)`, `1/(x⁴+1)^(1/3)`,
`1/(x³+1)^(1/4)`, `1/(x⁴+1)^(1/4)`, `1/(x⁵+1)^(1/3)`,
`1/cbrt(x³+x)`.

Fora da fatia (⇒ `NotInClass`): `R` não constante
(ex.: `x/cbrt(x³+1)`), `p != -1` (ex.: `(x³+1)^(-2/3)`),
`q >= 5` (ex.: `(x³+1)^(-1/5)`), `deg(Q) < 3`
(ex.: `1/cbrt(x²+1)` — a fatia não decide, mesmo que a teoria
possa valer), `Q` com fator repetido (ex.: `1/cbrt(x³)`) e
expoente `+1/q` (`cbrt(x³+1)`).

### 13.3 Lacuna Risch restante (não entregue, após esta fatia)

- **Hermite em extensões algébricas gerais**: `R/sqrt(Q)` com
  `deg(Q) >= 5` e `R` não constante; `R` racional (não só
  polinomial) sobre `sqrt(Q)`; `R·sqrt(Q)` e expoentes
  `-3/2, -5/2, ...`; `Q` com fator repetido (reduzir primeiro
  por `mdc(Q, Q')`); potências fracionárias com `R` não
  constante, `p != -1` ou `q >= 5`; dois ou mais radicais
  distintos; radicais aninhados (`sqrt(x + sqrt(x))`, etc.).
- **Construção da primitiva**: §13.1–13.2 só nomeiam o
  veredito. `integrate()` não ganhou linhas de primitiva para
  elas — em particular, o `U` resolvido pela redução de grau
  não é publicado como primitiva, e a substituição `u = x²`
  de §13.1 não virou linha de `integrate()`.
- **Torres e transcendentes gerais**: como em §12.4
  (`exp`/`sin`/`cos` de `log`/`sqrt`, torres com coeficiente
  não constante, `erf`/`sin`/`cos` de argumento racional não
  polinomial, produtos mistos além das reduções existentes).
- **Risch geral**: teste de elementaridade por diferenciação
  de torres completo, extensão de Liouville arbitrária,
  redução de Hermite em extensões algébricas gerais e
  integração em termos finitos completos seguem residuais —
  este documento continua não fechando C-G02.
