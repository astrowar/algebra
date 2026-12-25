# numeric/ — valor±raio, resultados unificados, raízes, integração, somas, otimização, EDO

Fontes: `numeric/{value,result,roots,integrate,sum,optimize,ode,ode_advanced}.hpp`.
Filosofia do módulo (DEC-07=B): o TIPO diz quanto se sabe — ausência antes de precisão fingida.
Faces aproximadas opt-in usam prefixo `n_`; avisos são DADOS (`std::vector<NumericWarning>`), nunca texto impresso.

## value (`numeric/value.hpp`) — Approximation com rastreio de erro `[hub→RESULT]`

O resultado NÃO traz só o número: traz quanto vale e COMO se sabe. Valor é RATIONAL exato com raio —
a perda de precisão fica visível no crescimento do denominador.

- `BoundKind {Rigorous, Estimated, Unknown}` (+ `bound_kind_name`): PROVADA (bisseção racional) vs
  estimativa adaptativa vs nada alegável.
- `NumericStatus {Converged, GoalNotReached, EvaluationLimit, RecursionLimit,
  NonIntegrableSingularity, StepTooSmall, Diverged, NotConverged}` (+ name). Separado de
  FailureKind: este diz SOBRE O MÉTODO, aquele sobre o SUPORTE da operação. StopReason continua
  restrito ao motor de regras.
- `NumericWarning {InteriorSingularity, GoalAboveWorkingPrecision, ConvergenceNotVerified,
  ExtrapolationUsed, SlowConvergence}` (+ name).
- `Approximation{value, error, bound}`: \|verdadeiro−value\| ≤ error; error zero + Rigorous == EXATO;
  `trustworthy()` = bound≠Unknown; `exact()` = Rigorous+error zero.
- **`trusted_value(approx)` → optional<Rational>**: o ÚNICO caminho sonoro de saída; devolve nullopt
  em toda aproximação não-confiável (default `Approximation{}` carrega value=Rational() = zero-mágico;
  pinado em goldens: default ⇒ nullopt). Saída real: `(3 ± 0, Rigorous)` → presente; default → nulo.
- `ComplexApproximation{re, im}`: mesma disciplina por componente.
- `Goals{precision_digits?, accuracy_digits?}`: nullopt = "ignorar" (Infinity da Wolfram).
- `NumericLimits{min_recursion=0, max_recursion=256, max_evaluations=100000, resources}`;
  `NumericOptions{working_digits=16, goals, limits, record_trace=false}` (tracing module-level sob
  `-DSYMMATH_TRACE=ON`, contrato C1 fora disso).
- **`n_value(expr, digits, assumptions={})` → Approximation**: avaliação N[expr,n]. NÃO é stub:
  trajetória EXATA em Q ⇒ Rigorous com error 0; fora da aritmética exata (π, √2, transcendentes em
  pontos racionais) ⇒ AUSENÇA honesta (absent/Unknown) em vez de fabricar valor. digits ≤ 0 →
  exceção ("dígitos deve ser positivo"). Saída real: `n_value(√2, 20)` → exato=nao confiavel=nao
  cota=unknown; `n_value(4/3, 16)` → `4/3` exato=sim cota=rigorous.

## result (`numeric/result.hpp`) — NumericalResult `[RESULT]` canônico

Contrato UNIFICADO de saída de algoritmo numérico; construído POR PONTE dos witnesses existentes
(nada recalcula). `value: optional<Approximation>` (ausência tipada; raio viaja dentro); status e
failure REUSAM NumericStatus/FailureKind (sem enum paralelo); `residual` opcional genuíno; warnings dados.

- `NumericalMethod {Unspecified, Bisection, Newton, AdaptiveQuadrature, MultistepPECE,
  RungeKuttaDormandPrince, PatternSearch, WynnEpsilon, LinearInterpolation}` (+ name). Unspecified =
  ponte transporta witness sem declarar método (honestidade acima de rótulo).
- `converged()` exige os TRÊS: valor presente ∧ status Converged ∧ failure None.
  `trusted_value()` delega à leitura sonora única.
- Pontes aditivas (transporte puro): `results_from_find_root(w)` (uma entrada por componente real),
  `results_from_roots(w)` (PRIMEIRA raiz ou ausência honesta; multiplicidade/completude continuam
  responsabilidade de RootsResult), `result_from_n_integration/optimization/n_sum(w)` (espelham
  status/failure/warnings SEM reinterpretar; convergence_verified ausente vira aviso DADO, nunca silêncio),
  `results_from_complex(w, status, failure)` (status EXPLÍCITO — witnesses ComplexApproximation não
  carregam status próprio; inventar Converged seria a mentira que a casa recusa),
  `result_from_approximation(v, status, failure)` (genérica: n_value, interpolate, tails…).
- Trajetórias (OdeSolution/Interpolant) NÃO viram NumericalResult — são dados de curva; valor pontual
  usa `interpolate()` + ponte genérica.

## roots (`numeric/roots.hpp`) — NSolve vs FindRoot como TIPOS

- `RootsResult{roots[], multiplicities[], points[], complete, status, failure}`: `complete` = nº de
  raízes == grau PROVADO (Σ multiplicidades == grau após deflation — cobre raízes múltiplas);
  `points[]` para sistemas multivariados (vazio no caso univariado). Multiplicidade: raízes exatas
  (erro zero) computadas por divisão sintética; testemunhas aproximadas contam 1.
- `FindRootResult{point[], status, iterations, evaluations, failure}`: UMA testemunha dependente do
  ponto inicial — não promete mais que isso.
- `StartPoint{variable, start}`: start complexo faz a busca ser complexa.

| Função | Garantia | Domínio/recusa |
|---|---|---|
| `n_roots(pol, var[, closed_form=RootObjects, options])` | completo quando Σmult==grau | formas fora do alcance ⇒ ausência com motivo |
| `n_roots_system(polys, vars[, options])` | idem multivariado | preenche `points` |
| `find_root(eqs_or_funcs, starts[, options])` | Estimated/Unknown por construção | depende do ponto inicial |
| **`find_root_bracketed(f, var, lower, upper[, options])`** | ÚNICO caminho RIGOROSO do módulo: mudança de sinal + continuidade ⇒ bisseção racional com cota rigorosa | lower/upper DEVEM ser racionais com sinal trocado nas bordas |

Saídas reais: bisseção de x²−2 em [1,2]: converged, 50 iterações, `val=3184525836262887/2251799813685248`,
`erro≤1/2251799813685248`, cota rigorous; `n_roots(x³−x)` completo=true, raízes `(-1,0),(0,0),(1,0)`,
multiplicities soma 3.

## integrate (`numeric/integrate.hpp`) — numérica com avisos como dados

Reusa `IteratedRange` de calculus (primeira entrada = mais externa; limites internos dependem das externas).

| Função | Semântica | Nota |
|---|---|---|
| `n_integrate(integrand, ranges[, options])` | ladder adaptativo; `NIntegrationResult{value, status, warnings[], evaluations, failure}` | `NIntegrateOptions::breakpoints`: singularidades conhecidas REAIS (tipo separado dos vértices de contorno — a ambiguidade da Wolfram evitada) |
| `n_integrate_black_box(sample, ranges[, options])` | o chamador fornece avalições pontuais (`Numeric(vector<Numeric>)`) | sem pré-processamento possível, todo resultado é Estimated no melhor dos casos |
| `n_integrate_contour(f, var, waypoints[, options])` | plano complexo; waypoints são VÉRTICES (fecha o laço repetindo o primeiro) | deviation da Wolfram: breakpoints ≠ vértices, são tipos separados |

Saída real: `∫₀¹ e^{−x²} = 186706033203107/250000000000000` converged, 3657 avaliações, warning
`goal-above-working-precision`; intervalo ℝ (−∞,+∞) → `not-converged` + `not-supported` (fora do
estágio atual: AUSÊNCIA com motivo).

## sum (`numeric/sum.hpp`) — somas/produtos com método declarado

Euler–Maclaurin/Wynn/sinais alternados assumem propriedades dos termos; quando falham na Wolfram
ficam ERRADOS sem sinalizar. Aqui `method_used` + `warnings` + `convergence_verified` permitem
desconfiar do número. Lacuna registrada: não há nó Sum na AST — as funções aceitam Expressões genéricas.

- `SumMethod {Auto, Direct, EulerMaclaurin, WynnEpsilon, AlternatingSigns}` (+ name).
- `NSumOptions : NumericOptions{method=Auto, explicit_terms=15, verify_convergence=true}`.
- `NSumResult{value, method_used, convergence_verified, status, warnings[], failure}`.
- `n_sum(term, index, first, last, step=1[, options])` / `n_product(...)`: bounds como Expressões
  genéricas (racionais ou símbolos).

Saída real: Basel 1/k² até k=100 → converged, verificação=sim, método direct, fração EXATA de 97
dígitos; `∏(1/2)^k, k∈[1,10]` = `1/1024` exato converged.

## optimize (`numeric/optimize.hpp`) — escopo LOCAL declarado no resultado

FindMinimum acha mínimo LOCAL; n_minimize jamais devolve BoundKind::Rigorous (não existe prova de
otimalidade por amostragem). `OptimizationScope {Local, GlobalAttempt}` (+ name).

| Função | Assinatura | Nota |
|---|---|---|
| `find_minimum(obj, starts[], constraints={}, options={})` | StartPoints explícitos | parâmetro livre não-descartável recusa estruturada |
| `n_minimize(obj, vars[], constraints={}, options={})` | variáveis simbólicas | escopo Local no resultado |
| `find_maximum` / `n_maximize` | projeções finas (maximizar = minimizar o negativo) | existem separadas só por legibilidade |

`OptimizationResult{value: Approximation, point[], scope, status, failure, warnings[]}`.

Saídas reais: `min (x−3)²` → val 0/1 converged escopo=local; `find_minimum((x−3)², {StartPoint{x,0}})`
→ pt=3/1; paramétrico `x²−b·x` → not-converged, is_failure=sim, pontos=0 (RECUSA descartar b como neutro).

## ode (`numeric/ode.hpp`) — IVP vetorial RK/Adams em racionais (NUM-03)

Escopo declarado: problema de VALOR INICIAL. EDP/contorno/DAE/atraso estão FORA (contorno tem face
declarada própria em ode_advanced.hpp). Só PVI com condições SUFICIENTES; falta vira estado, não erro mudo.

- `OdeSystem{equations[], conditions[], unknowns[], variable}`: convenção pública do integrador —
  componentes aparecem como `custom_function(nome_y, {x})` e derivadas como
  `derivative_term(y, {1})` igualadas.
- `OdeRange{lower, upper}` (racionais).
- `OdeMethod {Auto, Adams, BDF, ExplicitRungeKutta, ImplicitRungeKutta, Extrapolation,
  AdaptiveRungeKutta(DP5(4)7M), RungeKuttaFehlberg45}` (+ name; append-only DEC-35 — BDF devolve
  ausência estruturada em n_ode_solve por method-honesty NUM-03).
- `OdeOptions : NumericOptions{method, difference_order=0(auto), max_steps=0(sem teto),
  starting_step?, max_step?, abs_tol?, rel_tol?}`: tolerâncias do ADAPTATIVO (RK DP5 e RKF45) são
  explícitas POR CHAMADA; norma controlada `max_i |erro_local_i|/(abs_tol+rel_tol·|y_i|) ≤ 1`;
  não-finitas/não-positivas declaradas ⇒ InvalidArgument estruturado. Métodos fixos (RK4, Adams) não
  prometem tolerância nenhuma.
- `Interpolant{nodes[], values[][], derivs[][]}`: nós RACIONAIS por componente com Approximation em
  cada valor; `derivs` (EDO-004) habilitam Hermite cúbica densa; vazias/desalinhadas ⇒ interpolate
  cai na corda linear histórica.
- `OdeSolution{branches[], status, reached, steps, evaluations, failure}`: perto de singularidade o
  passo encolhe até parar (y'=−1/x²) — ai vira StepTooSmall com solução parcial preservada e `reached`
  indicando até onde foi.
- `n_ode_solve(system, range[, options])`.
- Face REPL: `ndsolve(f, y, x, x0, x1, y0)` — RHS `y'=f(x,y)` em y/x puros (tradução
  `y → y(x)` via `substitute` na borda); devolve lista de pares `[x_i, y_i]` por nó;
  sistemas com listas `[f1, f2], [y, z], ..., [y0, z0]`.
- `interpolate(interpolant, component, Rational point)` → Approximation: FORA do domínio dos nós é
  ENTRADA INVÁLIDA → exceção real "ponto fora do domínio dos nós (sem extrapolação silenciosa)".
  Saída real da cota em y(1): interpolation porta `bound=unknown` (valor rastreado mas sem certificação).

Saída real: `y'=y, y(0)=1` em [0,1]: converged, 50 passos, reached=1/1, 51 nós; `y(1)` =
`2718281824894561/1000000000000000` (≈ e dentro de 1e-9).

## ode_advanced (`numeric/ode_advanced.hpp`) — SUPERFÍCIE DECLARADA das lacunas (recusas nomeadas)

Tipos + funções que existem, linkam e respondem; corpo devolve AUSÊNCIA NOMEADA até os cards
(EDO-002b eventos, SOLV-F4b contorno, EDO-005 rigidez, ROAD-012 jacobiana) landing. ORDEM DE CHECAGEM
única: validação estrutural ANTES da capacidade — entrada fora do domínio ⇒ InvalidArgument com motivo
próprio; bem-formada sem corpo ⇒ NotSupported + literal de `ode_advanced_absence_reason`. As faces
NUNCA lançam (funcionam igual nos dois perfis de compilação).

- `OdeAdvancedFace {Events, BoundaryValue, StiffnessDiagnosis, AutomaticJacobian}`;
  `ode_advanced_face_name` → "events"/"boundary-value"/…; `ode_advanced_available(face)` hoje SEMPRE
  false (declaração executável, pinada por teste); `ode_advanced_absence_reason(face)` → literais
  `no_event_detection_hook`, `bvp_backend_not_implemented`, `stiffness_measure_not_implemented`,
  `state_back_substitution_not_implemented` (saída real confirmada).
- `locate_ode_events(system, range, events)` → `OdeEventsOutcome{crossings[], status, failure, reason}`:
  evento lido como `g(x,y)==0`; `direction ∈ {-1,0,+1}` (outro ⇒ InvalidArgument); terminal=true
  interrompe a integração. Gates reais: lista vazia → `"empty_event_list"`; condition nula →
  `"null_condition"`; direction inválida → `"direction_out_of_range"`; depois NotSupported.
- `bvp_shooting(problem, options={})` → `ShootingOutcome{solution, residual?(opcional genuíno),
  integrated=false, status, failure, reason}`: gates InvalidArgument na ordem — system sem equações/
  unknowns (`"system_without_unknowns"`), variable nula (`"system_without_variable"`), condições vazias
  (`"missing_boundary_conditions"`), componente fora de unknowns (`"component_out_of_range"`), borda nula
  (`"null_boundary_value"`), bordas não-racionais (`"non_rational_interval_bounds"`); senão NotSupported.
  Um chute de slope produziria número plausível e errado — recusa em vez disso.
- `stiffness_diagnosis(system, range)` → `StiffnessDiagnosis{fastest_scale?, slowest_scale?,
  ratio_estimate?, sampled_nodes=0, stiff_declared=false, …}`: rigidez é propriedade MEDIDA (razão de
  escalas), nunca inferida do nome do método; campos opcionais vazios até haver corpo.
- `ode_jacobian(system)` → `JacobianOutcome{rows[][], components, failure, …}`: ∂gᵢ/∂yⱼ line-major;
  `complete()` exige rows.size()==components>0 (hoje falso por construção); recusa base: conversão
  custom_function↔símbolo livre ainda não tem face pública testada.

## Notas do auditor

1. `n_value(√2, 20)` retorna AUSÊNCIA (Unknown) — surprisingly para quem vem de CAS, N[] só publica
   quando a trajetória é exatamente avaliável em Q. Está no header e é decisão, mas merece destaque
   para o usuário final: o caminho numérico de irracionais ainda não landea.
2. `interpolate` entrega Approximation com `bound=Unknown` mesmo em trajetória convergida — o valor é
   rastreado, porém ainterpolação Hermite/cordal não certifica erro. Distinga "converged" do método
   de "cota deste valor pontual".
3. `OdeMethod::BDF` aparece no enum mas devolve ausência estruturada em `n_ode_solve` — enum publicamente
   visível com corpo intencionalmente ausente (method-honesty); documentar sempre junto.
4. `RootsResult::points` duplica informação do caso univariado (vazio) vs sistema (preenchido) — o
   consumidor deve checar qual campo usar pelo tipo de problema, não por tamanho.
5. NumericalResult.residual e results_from_* têm paridade por construção, mas nenhum engine presente
   preenche `residual` hoje — campo genuíno e opcional, publicado vazio sem fabulação.