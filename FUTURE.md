# FUTURE — não-equivalências SymPy → SymMath

> Registro unificado de pendências: `docs/PENDENCIAS.md` (C-F01…F22). Este doc guarda o detalhe; o estado vive lá.

> **Concluídos e removidos das seções abaixo (2026-12-27):**
> §1 (two-sided polo ímpar → `complex_infinity()`, `3809eea5`), > §4 (ramo log de quadrática `disc<0`, `0e761d26`), > §8 (`solve_linear` + reticulado `Complex`/`Imaginary`, `0e761d26`), > §12 (`expand_power_base`, `14f44a3f`), §16 (π/12, múltiplos, > `sin(atan x)`, `14f44a3f`), §13 (meia-inteiro sobre `Add`), > §14 (`expand_log` sob positividade), §17 (padrão de `Mul` achatado) — > todos em `a48c588a`, suíte 48/48. Estado vivo em `docs/PENDENCIAS.md`.

> **Concluídos e removidos das seções abaixo (2026-12-25, HEAD `32b52bad`):**
> §15 `Permanent` de matriz — implementado por Ryser em `src/linalg/solve.cpp:1135`
> (`3d238ff6`). §29 (zeta/derivadas) já estava marcado como implementado.
> Dobra simbólica de `gamma`/`beta`/`digamma`/`zeta_deriv` k=1–2 e faces
> de REPL de autovalores/LP/ndsolve etc. constam como "Feito" nas seções
> correspondentes (§21).

Casos lidos nos testes do SymPy (master `1526a2d`) que **não são equivalentes**
no motor SymMath: ou o comportamento diverge por decisão de contrato, ou a
capacidade ainda não existe. Não viram pin verde em `tests/sympy_parity_test.cpp`
— quando implementados, o caso sai daqui e vira análogo.

Inventário completo e progresso: `docs/sympy_parity_tracker.md`.

## 2. `simplify` não junta frações sozinho — `together` é explícito

- SymPy (`test_simplify_expr`): `simplify(1/x + 1/y) == (x + y)/(x*y)`.
- SymMath: `simplify(1/x+1/y)` permanece `x^(-1) + y^(-1)`; só `together`
  produz a forma única.
- Natureza: `DECISAO DE CONTRATO` (não bug) — **decisão adotada 2026-12-27
  (C-F21)**: `simplify != together`. `together_transform` fica SOMENTE no
  preset `Extended` (`full_simplify`, `src/algebra/simplify.cpp:606-620`);
  o preset `Automatic` de `simplify` não a contém. Mesmo em `Extended`, a
  forma juntada `(x+y)/(x*y)` perde por custo (`apply_choice`,
  `src/algebra/simplify.cpp:686-699`) contra a forma `Pow(-1)` de menor custo.
  A forma única é contrato da face explícita `together()` (e, como candidata
  apenas, de `full_simplify`). Promover `together_transform` a `Automatic`
  exigiria mudar o modelo de custo e re-pin de goldens — não é feito. Contrato
  registrado em `include/symmath/algebra/simplify.hpp` (cabeçalho + faces) e
  pinado em `tests/sympy_parity_test.cpp` (`[C-F21]`).

## 3. Cancelamento `(x²−1)/(x−1)` sem hipótese

- SymPy: `simplify((x**2-1)/(x-1)) == x + 1`.
- SymMath: permanece `(x²−1)·(x−1)^(−1)`; `cancel` exige cobertura de
  denominadores (guarda S05).
- Natureza: `CAPABILITY_GAP` de contrato — cancelamento sob hipótese
  `nonzero(x−1)` gerada como condição (precedente: política `Always` de
  limites). **Futuro:** `simplify` com condições geradas para cancelamento
  racional seguro.

## 5. Limites de funções especiais (`gamma`, `AccumBounds`)

- SymPy: `limit(gamma(1/x + 3), x, oo) == 2`; `limit(tan(x), x, oo)` →
  `AccumBounds(-oo, oo)` (intervalo de acumulação).
- SymMath: limites de `gamma` não implementados; limites oscilatórios
  devolvem apenas `Bounded`, sem intervalo.
- Natureza: `CAPABILITY_GAP`. **Futuro:** cauda de `gamma` (assintótica de
  Stirling) e `AccumBounds` como valor de `LimitResult`.

## 6. Construtores de números decimais — política exata-only

- SymPy (`test_numbers.py`): `Rational('3/4')`, `Rational('.76').limit_denominator(4)`,
  `Float` com precisão arbitrária.
- SymMath: `Rational` é exata (Integer arbitrário); não há tipo `Float`
  nem parsing decimal com teto de denominador.
- Natureza: `ARCHITECTURAL_DECISION` (exatidão por construção). Não é gap:
  o análogo seria `Rational` de string `"3/4"` — avaliar se entra como
  fábrica de conveniência.

## 7. Objetos não-avaliados vs resultado tipado

- SymPy: `Integral(0, x) != 0` — o objeto `Integral` unevaluated existe
  como valor de primeira classe.
- SymMath: `integrate` devolve `IntegrationResult` tipado
  (`Closed`/`Unresolved`/`Divergent`...), nunca um nó de integral pendente.
- Natureza: `ARCHITECTURAL_DECISION`. Não portar; o canal de recusa
  nomeada substitui o objeto unevaluated.

## 9. Integrais multivariadas e `Poly`

- SymPy: `integrate(Poly(x + x**2*y + y**3, x, y), x)` devolve `Poly`
  com `gens` preservadas; integrais iteradas com limites simbólicos.
- SymMath: `integrate_iterated` existe, mas sem representação `Poly`
  como valor de retorno.
- Natureza: `CAPABILITY_GAP` parcial. **Futuro:** avaliar se o análogo
  precisa de tipo `Poly` ou se `Expression` basta.

## 10. Diferenças de contrato (não são gaps)

- `solve(sin(x)==0)`: SymPy devolve `[0, pi]` (representantes); SymMath
  devolve a família completa `{2πk, π+2πk}` com `integer(k)` — **mais**
  completo. Manter o contrato SymMath.
- `limit((1+x)**oo, x, 0)`: SymPy devolve o objeto `Limit` não avaliado;
  SymMath devolve `Unknown` honesto. Manter.

## 11. `expand` sem flags `multinomial`/`deep`/`force`/`modulus`

- SymPy (`test_expand.py`): `expand(multinomial=False)` preserva `(1+x)^4`;
  `expand(modulus=11)` colapsa `(x+y)^11` em `x^11+y^11`.
- SymMath: `expand` já distribui recursivamente (o par `expand`/`expand_all`
  coincide nos casos sondados); não há flags de profundidade nem expansão
  módulo `p`.
- Natureza: `ARCHITECTURAL_DECISION` parcial (profundidade única) + `CAPABILITY_GAP`
  (modulus). Os pins de `sympy_parity` afirmam igualdade de **valor**
  (`equivalent`), não a forma parcial do SymPy.

## 18. Substituição por nome de função

- SymPy (`test_trigonometric`): `exp(pi).subs(exp, sin) == 0`,
  `cos(exp(pi)).subs(exp, sin) == 1` — substituição sobre o *nome* da
  função, não sobre uma subexpressão.
- SymMath (medido): `substitute` é sobre expressões; a chamada é no-op
  (devolve `exp(pi)` intacto).
- Natureza: `CAPABILITY_GAP` de conveniência. **Futuro:** sobrecarga de
  `substitute` por `FnKind` (ou `replace_all` por predicado de função).

## 19. Produtos racionais e somas com passo

- SymPy (`test_sums_products.py`): `Product((n+1)/(n-1), n=a..b) ==
  b(1+b)/(a(a-1))` (via `combsimp`/gamma), `Product(1+1/n, n=a..b) ==
  (1+b)/a`, `Product(n^3, n=1..b) == b!^3`, Wallis, e somas com passo
  (`Sum(x, Range(1, 11, 2)) == 25`).
- SymMath (medido): `evaluate_product` preserva o nó (`UnevaluatedPreserved`)
  nos três produtos racionais e em `n^3`; `evaluate_sum`/`evaluate_product`
  aceitam só `lower`/`upper` — sem `step`.
- Natureza: `CAPABILITY_GAP`. **Futuro:** produtos racionais por cofatores
  de gamma (domínio declarado) e parâmetro `step` em `SumRange`.


## 20. Valores especiais literais de `floor`/`sign`/`exp`/`log` e inversos exp/log

- SymPy (`test_integers.py`, `test_exponential.py`): `floor(3/2) == 1`,
  `floor(-3/2) == -2`, `sign(-3) == -1`, `exp(pi*I/2) == I`, `exp(pi*I) == -1`,
  `log(-1) == I*pi`, `log(I) == I*pi/2`, `exp(log(x)) == x`, `log(exp(x)) == x`.
- SymMath (medido): `simplify`/`equivalent` dobram `exp(0), exp(1), exp(-oo),
  log(1), log(e), sinh/cosh/tanh(0)` mas **não** `floor`/`sign` de literais,
  múltiplos imaginários de `pi`, nem as composições inversas exp/log.
  `ceiling`, `frac`, `Min`/`Max` não têm fábrica pública.
- Natureza: `CAPABILITY_GAP`. **Futuro:** dobra de `floor`/`sign`/`ceiling`
  sobre racionais, valores de `exp`/`log` em `Q(i)·pi`, e regras de inversas
  sob hipóteses declaradas.
- **Feito:** dobra de `floor`/`sign` de racionais em `simplify` (ao lado de
  `abs`, em `simplify_candidate.cpp`); `floor(7/2) → 3`, `sign(-3) → -1`
  pinados em `tools/repl_coverage_test.py`.

## 21. Funções especiais como átomos sem dobra de valores

- SymPy (`test_gamma_functions.py`, `test_error_functions.py`, `test_bessel.py`,
  `test_beta_functions.py`, `test_spec_polynomials.py`): `gamma(5) == 24`,
  `gamma(1/2) == sqrt(pi)`, `zeta(2) == pi^2/6`, `beta(2,3) == 1/12`,
  `erf(1)`, `besselj(0, 0) == 1`, `legendre(2, x) == (3x^2-1)/2`.
- SymMath (medido): `gamma`, `zeta`, `beta`, `binomial`, `erf` são nós
  `FnKind` que `simplify` não dobra (`gamma(5)`, `zeta(2)`, `beta(2,3)`
  permanecem átomos; só `erf(0) == 0`). Não há fábrica de Bessel,
  Legendre/Chebyshev/Bernoulli, `erfc`/`erfi`, `lowergamma`/`uppergamma`,
  `hyperexpand` nem funções elípticas.
- **Core numérico (feito):** `numv_eval`/`n_evaluate` agora digitizam
  `zeta` (Euler–Maclaurin, erro de máquina p/ s≥1.1), `beta` e `binomial`
  (bivariados via `fn_double_2arg`) e `HarmonicNumber` inteiro — pins em
  `tests/transcendent_test.cpp` `[NUMV-ZETA]/[NUMV-2ARG]/[NUMV-HARMONIC]`.
  `PolyGamma(0,·)` e `Ei` também digitizam; `Si` corrigido (a recorrência
  antiga era a do sin — `Si(1)` saía 0.8414). Dobra simbólica de
  `binomial(n,k)` para inteiros 0≤k≤n≤2000 (produto multiplicativo com
  redução por gcd em `special_values.cpp`).
- **Dobra simbólica de ζ inteira (feita):** `simplify(zeta(2m))` em π^{2m}
  e `zeta(-n) = -B_{n+1}/(n+1)` via Bernoulli exatos (Akiyama–Tanigawa),
  `zeta(0)=-1/2`, zeros triviais; `zeta(1)` (polo) e ímpares positivos
  (`zeta(3)`, `zeta(5)`) permanecem átomos. Numérico: Euler–Maclaurin vale
  p/ todo s≠1 (função, não a série).
- Natureza: `CAPABILITY_GAP` restante. **Feito desde então:** dobras de
  `gamma`/`beta` em racionais (inteiros e meios-inteiros), `zeta_deriv`
  simbólico e numérico k=1 e k=2, `digamma` simbólico e numérico
  (`polygamma(0, z)`), `HarmonicNumber` fracionário via ψ. **Feito (REPL):**
  faces `eigenvalues`/`eigenvectors`/`charpoly`, `lp_minimize`/`lp_maximize`,
  `ode_series`, `logistic`, `transform`, `ndsolve`, `groebner`, `roots_system`,
  `find_maximum` e `gcd`/`numerator`/`denominator`/`degree`/`coefficient`/
  `collect`/`part` — gramática em `ui/docs/grammar.md`, medição em
  `docs/repl_coverage.md`. **Futuro:**
  equação funcional como regra de simplificação orientada (só p/ levar a
  valor conhecido — nunca nos dois sentidos), `zeta_deriv(k>=3)`, ordens
  >=1 de `polygamma`, e catálogo de polinômios especiais/Bessel.

## 22. `powdenest` / distribuição de potências sobre produtos

- SymPy (`test_powsimp.py`): `(x*y)^2 == x^2*y^2`, `sqrt(2)*sqrt(3) == sqrt(6)`.
- SymMath (medido): `simplify`/`full_simplify` deixam `(x*y)^2` e
  `sqrt(2)*sqrt(3)` intactos (só potências do MESMO fator dobram).
- Natureza: `CAPABILITY_GAP`. **Futuro:** `powdenest` sob hipóteses de
  positividade declaradas (precedente: `power_expand` exige `Assumptions`).

## 23. Equações diofantinas e recorrências de raízes irracionais

- SymPy (`test_diophantine.py`, `test_recurr.py`): `diophantine(x^2 + y^2 == 1)`
  e solução de Fibonacci em termos de φ/ψ.
- SymMath (medido): não há API diofantina; `solve_linear_recurrence` recusa
  Fibonacci com `CharacteristicRootsIncomplete` (raízes da característica
  irracionais fora da fatia).
- Natureza: `CAPABILITY_GAP`. **Futuro:** recorrências com raízes em Q(√d)
  (Cardano já existe em `solve`) e solver diofantino paramétrico.

## 24. Transformada de Laplace / Fourier

- SymPy (`integrals/tests/test_laplace.py`, `test_transforms.py`): `laplace_transform`,
  `inverse_laplace_transform`, `fourier_transform`.
- SymMath (medido): não há transformada de Laplace/Fourier como função
  (só `ode_solve_ivp_laplace`, rota de EDO via Laplace).
- Natureza: `CAPABILITY_GAP`. **Futuro:** `laplace_transform` sobre as
  famílias de `integrate` (exponenciais/polinômios/trigonometria).

## 25. Singularidades, Euler-Maclaurin, finite differences, AccumBounds, Delta/Gosper/Guess

- SymPy (`test_singularities.py`, `test_euler.py`, `test_finite_diff.py`,
  `test_accumulationbounds.py`, `concrete/test_delta.py`, `test_gosper.py`,
  `test_guess.py`): `singularities(f, x)` (raízes de denominadores),
  Euler-Maclaurin, pesos de diferenças finitas, intervalos de acumulação,
  produto de delta de Kronecker, algoritmo de Gosper e adivinhação de
  somas por padrões.
- SymMath (medido): não há `singularities()` (só `classify_continuity_at`
  por laterais); Euler-Maclaurin para somas infinitas segue adiado em `docs/gaps.md` §B5
  (a Euler–Maclaurin de `zeta`/`zeta_deriv` já existe em `num_detail.cpp`);
  AccumBounds registrado em §5; sem finite-diff, Delta,
  Gosper ou Guess.
- Natureza: `CAPABILITY_GAP`. **Futuro:** `singularities` via raízes de
  denominadores (solver já existe) e os itens de B5.

## 26. Domínios sem superfície de API no SymMath (disposição `⛔`)

Marcados `⛔` no tracker após verificação de API (grep em `include/`), não por
não-leitura: `sets/` (sem tipo Set/Interval simbólico — só `interval.hpp`
numérico sobre Q), `assumptions/` SAT/ask (`Assumptions` é lista de
predicados, sem solver SAT), `logic/`, `categories/`, `diffgeom/`,
`holonomic/` (D-finito), `plotting/`/`interactive/` (sem lambdify/codegen),
`strategies/`/`unify/`/`multipledispatch/`, `crypto/`, `sandbox/`,
`testing/` (metateste do próprio SymPy), e a maquinaria interna de `core/`
(`test_args`, `test_cache`, `test_sympify`, `test_kind`, `test_facts`,
`test_rules`, `test_singleton`, `test_priority`, `test_random`,
`test_noncommutative`, `test_multidimensional`, `test_typing_subs`,
`test_constructor_postprocessor`, `test_compatibility`, `test_eval`,
`test_expr`, `test_exprtools`, `test_basic`, `test_operations`, `test_var`).
Natureza: `ARCHITECTURAL_DECISION` / sem análogo — não são gaps de motor;
reabrir só se o SymMath ganhar a superfície correspondente.

## 27. Internals de `polys`, camada simbólica de matrizes e métodos de integração

- `polys/*` restantes: aritmética densa/esparsa interna, anéis/domínios
  (QQ/ZZ/GF), orderings, heuristicgcd, zippel, RootOf/Puiseux, agca.
  O SymMath expõe as **faces matemáticas** (gcd/divisão/resultante/
  discriminante/Groebner/fatoração — pinadas em `scenario_polynomials`),
  mas não o tipo `Poly` nem a maquinaria interna.
- `matrices/expressions/*` restantes: camada simbólica `MatrixExpr`
  (Identity, Determinant, Transpose, MatMul, BlockMatrix...). O SymMath
  trabalha com `Matrix` concreto (valores), não expressões simbólicas de
  matriz.
- `integrals/*` restantes (heurisch, risch, meijerint, manual, prde, rde,
  delta/singularity functions): internals de métodos; os **resultados**
  fechados são pinados via `integrate`/`confirms_antiderivative` em
  `scenario_integrals*`.
- Natureza: `ARCHITECTURAL_DECISION` / sem análogo. Reabrir só se o SymMath
  ganhar `Poly` como valor ou expressão simbólica de matriz.

## 28. Funções especiais, séries e simplify restantes

- `functions/special/*` restantes: Bessel, elípticas, hipergeométrica,
  Mathieu, esféricas, splines, delta/singularidade, tensor — sem fábrica
  (ver §21). `series/*` restantes: resíduos, Gruntz, Kauers, demidovich,
  approximants, aseries, sequences, limitseq, formal — sem API de
  resíduos/sequências; Taylor/series pinados em `scenario_series`.
- `simplify/*` restantes: CSE, FU, gammasimp, hyperexpand, sqrtdenest,
  epathtools — sem análogo (ver §§20-22). `solvers/*` restantes:
  solveset (retorna conjuntos — sem tipo Set), decompogen, pde, polysys,
  constantsimp; `solvers/ode/*` restantes: lie_group, riccati, systems,
  subscheck — famílias além das pinadas em `scenario_ode_classify`.
- Natureza: `CAPABILITY_GAP` de catálogo/famílias. **Futuro:** por
  prioridade de uso (Bessel e resíduos antes de elípticas/Matemática
  D-finita).

## 29. Zeta e derivadas — implementado (DLMF §25.2), decisões do dono

- **API canônica:** `zeta_deriv(k, s)` (FnKind::ZetaDeriv, append-only) é a
  única representação interna de d^k/ds^k ζ(s). `differentiate(zeta(u))`
  produz `zeta_deriv(1, u)·u′`; `differentiate(zeta_deriv(k, u))` sobe a
  ordem. `zeta_deriv(0, s)` dobra para `zeta(s)` na fábrica. Só regras
  locais de cadeia — sem reformular a diferenciação de outras funções
  especiais. Distinção pinada: `d/ds ζ(0) == 0` (argumento constante).
- **Reflexão só p/ inteiros negativos exatos, via Bernoulli** (não via
  equação funcional no simplificador — sem risco de ciclo): `zeta(0)`,
  `zeta(-2n)=0`, `zeta(-(2n-1)) = -B_{2n}/(2n)`. A equação funcional fica
  reservada a transformação explícita/cálculo numérico.
- **Orçamento, não teto:** 20 é o padrão provisório para regras que precisam
  de Bernoulli (alvo ~1 MB de ROM); pares negativos viram 0 sem consultar
  Bernoulli (qualquer magnitude). Excesso de orçamento/overflow preserva a
  expressão exata — nunca cai silenciosamente para `double`. Subir p/ 50 só
  após medir ROM e intermediários. **Feito:** budget 20 → 50 medido
  (`cb20762e`); zeta numérica via reflexão p/ s<0 no mesmo lote.
- **Polo:** a Euler–Maclaurin separa o polo como `1/h + expm1(-h·ln N)/h`
  (h=s−1), sem subtrair números enormes; a cota numérica inclui a
  propagação da quantização do argumento double (`|ζ′|~1/h²`), e
  `effective_digits` cai em vez de mentir. `zeta(1)`/`zeta'(1)`: ausência
  nomeada (polo).
- **Valores simbólicos:** `ζ′(0) = -½·ln(2π)`; `ζ′(-2n) = (-1)^n (2n)! /
  (2(2π)^{2n}) · ζ(2n+1)`. Numérico: ζ′ k=1 pela derivada da Euler–Maclaurin
  (s≥0) e pela reflexão com ψ (digamma) p/ s<0 — a EM derivada direta em
  s<0 cancela ~1e5:1 (medido). k≥2: ausência nomeada.
- **F5/F6:** contrato `EvalResult` (value/abs_error/ErrorKind/EvalStatus)
  decidido em `docs/numeric_architecture_adaptation.md` §7; a união do
  `Node` e a aritmética intervalar vêm depois de `zeta_deriv` e `gamma`.
  Erro é `estimated`/`unknown` até certificação rigorosa — o piso 64·eps
  de ζ′ é meta de projeto, não prova.
- Natureza: `DONE` (exceto `zeta_deriv(k>=3)` e ordens >=1 de `polygamma`).
  **Futuro:** `zeta_deriv(k>=3)` numérico; equação funcional orientada só
  p/ valor conhecido.
