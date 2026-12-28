# Modulo: numeric — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 439 funcoes · 376 definicoes · 301 com `///` · 121 sem doc.

## Public (58)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::Approximation::exact` (bool · 0 param) | `include/symmath/numeric/value.hpp:95` | 1 | `/**` Verifica se a aproximação é exata. |
| `symmath::Approximation::trustworthy` (bool · 0 param) | `include/symmath/numeric/value.hpp:90` | 1 | `/**` Verifica se a aproximação tem rastreio de erro confiável. |
| `symmath::FindRootResult::converged` (bool · 0 param) | `include/symmath/numeric/roots.hpp:79` | 3 | `/**` Verifica se a busca de raiz convergiu sem falha tipada. |
| `symmath::JacobianOutcome::complete` (bool · 0 param) | `include/symmath/numeric/ode_advanced.hpp:211` | 3 | `/**` Verifica se a jacobiana está completa sem falha. |
| `symmath::NIntegrationResult::converged` (bool · 0 param) | `include/symmath/numeric/integrate.hpp:46` | 3 | `/**` Verifica se a integração convergiu sem falha tipada. |
| `symmath::NSumResult::converged` (bool · 0 param) | `include/symmath/numeric/sum.hpp:49` | 3 | `/**` Verifica se a soma convergiu sem falha tipada. |
| `symmath::NumericalResult::converged` (bool · 0 param) | `include/symmath/numeric/result.hpp:71` | 3 | `/**` Verifica se a convergência é afirmativa. |
| `symmath::NumericalResult::trusted_value` (std::optional<Rational> · 0 param) | `include/symmath/numeric/result.hpp:78` | 1 | `/**` Devolve o valor racional confiável do resultado. |
| `symmath::NumvEvaluated::refusal_name_or_empty` (const char* · 0 param) | `include/symmath/numeric/transcendent.hpp:124` | 3 | `/**` Devolve o nome da recusa, ou "" quando a avaliação está disponível. |
| `symmath::OdeEventsOutcome::resolved` (bool · 0 param) | `include/symmath/numeric/ode_advanced.hpp:105` | 3 | `/**` Verifica se há cruzamentos resolvidos sem falha. |
| `symmath::OdeSolution::converged` (bool · 0 param) | `include/symmath/numeric/ode.hpp:118` | 3 | `/**` Verifica se a solução convergiu sem falha tipada. |
| `symmath::OptimizationResult::converged` (bool · 0 param) | `include/symmath/numeric/optimize.hpp:68` | 3 | `/**` Verifica se a otimização convergiu sem falha tipada. |
| `symmath::RootsResult::converged` (bool · 0 param) | `include/symmath/numeric/roots.hpp:50` | 3 | `/**` Verifica se a varredura concluiu dentro do orçamento sem falha. |
| `symmath::ShootingOutcome::resolved` (bool · 0 param) | `include/symmath/numeric/ode_advanced.hpp:157` | 1 | `/**` Verifica se o resultado de shooting foi integrado sem falha. |
| `symmath::TranscendentDigits::refusal_name_or_empty` (const char* · 0 param) | `include/symmath/numeric/transcendent.hpp:58` | 3 | `/**` Devolve o nome da recusa, ou "" quando a digitalização está disponível. |
| `symmath::bound_kind_name` (const char* · 1 param) | `include/symmath/numeric/value.hpp:39` | 1 | `/**` Devolve o nome diagnóstico do tipo de cota de erro. |
| `symmath::bvp_shooting` (ShootingOutcome · 2 param) | `include/symmath/numeric/ode_advanced.hpp:165` | 1 | `/**` Resolve um problema de valor de contorno pelo método de shooting. |
| `symmath::find_maximum` (OptimizationResult · 4 param) | `include/symmath/numeric/optimize.hpp:114` | 4 | `/**` Encontra um máximo local da função objetivo a partir dos pontos iniciais. |
| `symmath::find_minimum` (OptimizationResult · 4 param) | `include/symmath/numeric/optimize.hpp:90` | 4 | `//` Encontra um mínimo local da função objetivo a partir dos pontos iniciais. |
| `symmath::find_root` (FindRootResult · 3 param) | `include/symmath/numeric/roots.hpp:108` | 3 | `/**` Encontra uma testemunha de raiz a partir dos pontos iniciais. |
| `symmath::find_root_bracketed` (FindRootResult · 5 param) | `include/symmath/numeric/roots.hpp:119` | 3 | `/**` Encontra uma raiz por bisseção num intervalo com sinal trocado. |
| `symmath::interpolate` (Result<Approximation> · 3 param) | `include/symmath/numeric/ode.hpp:138` | 2 | `/**` Interpola o valor de uma componente da solução num ponto. |
| `symmath::locate_ode_events` (OdeEventsOutcome · 3 param) | `include/symmath/numeric/ode_advanced.hpp:116` | 2 | `/**` Localiza cruzamentos de eventos ao longo da solução do sistema. |
| `symmath::n_integrate` (NIntegrationResult · 3 param) | `include/symmath/numeric/integrate.hpp:56` | 3 | `/**` Integra numericamente o integrando nas faixas iteradas. |
| `symmath::n_integrate_black_box` (NIntegrationResult · 3 param) | `include/symmath/numeric/integrate.hpp:67` | 3 | `/**` Integra numericamente uma função fornecida por amostras pontuais. |
| `symmath::n_integrate_contour` (ComplexApproximation · 4 param) | `include/symmath/numeric/integrate.hpp:77` | 4 | `/**` Integra numericamente o integrando ao longo de um contorno no plano complexo. |
| `symmath::n_maximize` (OptimizationResult · 4 param) | `include/symmath/numeric/optimize.hpp:125` | 4 | `/**` Encontra um máximo local da função objetivo a partir de zero em cada variável. |
| `symmath::n_minimize` (OptimizationResult · 4 param) | `include/symmath/numeric/optimize.hpp:103` | 4 | `/**` Encontra um mínimo local da função objetivo a partir de zero em cada variável. |
| `symmath::n_ode_solve` (OdeSolution · 3 param) | `include/symmath/numeric/ode.hpp:128` | 2 | `/**` Resolve um sistema de EDO de valor inicial. |
| `symmath::n_product` (NSumResult · 6 param) | `include/symmath/numeric/sum.hpp:72` | 4 | `/**` Calcula numericamente o produto do fator sobre o índice dado. |
| `symmath::n_roots` (RootsResult · 4 param) | `include/symmath/numeric/roots.hpp:89` | 3 | `/**` Encontra as raízes de um polinômio univariado. |
| `symmath::n_roots_system` (RootsResult · 3 param) | `include/symmath/numeric/roots.hpp:98` | 3 | `/**` Encontra as raízes de um sistema de polinômios. |
| `symmath::n_sum` (NSumResult · 6 param) | `include/symmath/numeric/sum.hpp:61` | 3 | `/**` Calcula numericamente a soma do termo sobre o índice dado. |
| `symmath::n_value` (Result<Approximation> · 3 param) | `include/symmath/numeric/value.hpp:147` | 2 | `/**` Avalia a expressão com dígitos declarados quando a trajetória é exata em Q. |
| `symmath::n_value_complex` (Result<ComplexApproximation> · 3 param) | `include/symmath/numeric/value.hpp:156` | 2 | `/**` Avalia a expressão com dígitos declarados quando a trajetória é exata em Q(i). |
| `symmath::numeric_status_name` (const char* · 1 param) | `include/symmath/numeric/value.hpp:59` | 1 | `/**` Devolve o nome diagnóstico do status numérico. |
| `symmath::numeric_warning_name` (const char* · 1 param) | `include/symmath/numeric/value.hpp:78` | 1 | `/**` Devolve o nome diagnóstico do aviso numérico. |
| `symmath::numerical_method_name` (const char* · 1 param) | `include/symmath/numeric/result.hpp:51` | 1 | `/**` Devolve o nome diagnóstico do método numérico. |
| `symmath::numv_eval` (NumvEvaluated · 3 param) | `include/symmath/numeric/transcendent.hpp:157` | 2 | `/**` Avalia a árvore estruturalmente propagando trilha exata e aproximada. |
| `symmath::numv_refusal_name` (const char* · 1 param) | `include/symmath/numeric/transcendent.hpp:115` | 1 | `/**` Devolve o nome canônico ASCII da recusa do avaliador numv. |
| `symmath::ode_advanced_absence_reason` (const char* · 1 param) | `include/symmath/numeric/ode_advanced.hpp:62` | 1 | `/**` Devolve o literal de ausência nomeada da face avançada de EDO. |
| `symmath::ode_advanced_available` (bool · 1 param) | `include/symmath/numeric/ode_advanced.hpp:68` | 1 | `/**` Indica se a capacidade da face avançada de EDO está disponível neste build. |
| `symmath::ode_advanced_face_name` (const char* · 1 param) | `include/symmath/numeric/ode_advanced.hpp:56` | 1 | `/**` Devolve o nome diagnóstico da face avançada de EDO. |
| `symmath::ode_jacobian` (JacobianOutcome · 1 param) | `include/symmath/numeric/ode_advanced.hpp:221` | 1 | `/**` Calcula a jacobiana simbólica do campo vetorial do sistema. |
| `symmath::ode_method_name` (const char* · 1 param) | `include/symmath/numeric/ode.hpp:55` | 1 | `/**` Devolve o nome diagnóstico do método de EDO. |
| `symmath::optimization_scope_name` (const char* · 1 param) | `include/symmath/numeric/optimize.hpp:44` | 1 | `/**` Devolve o nome diagnóstico do escopo de otimização. |
| `symmath::result_from_approximation` (NumericalResult · 3 param) | `include/symmath/numeric/result.hpp:129` | 2 | `/**` Converte uma aproximação genérica no contrato unificado. |
| `symmath::result_from_n_integration` (NumericalResult · 1 param) | `include/symmath/numeric/result.hpp:99` | 1 | `/**` Converte um witness de integração numérica no contrato unificado. |
| `symmath::result_from_n_sum` (NumericalResult · 1 param) | `include/symmath/numeric/result.hpp:111` | 1 | `/**` Converte um witness de soma numérica no contrato unificado. |
| `symmath::result_from_optimization` (NumericalResult · 1 param) | `include/symmath/numeric/result.hpp:105` | 1 | `/**` Converte um witness de otimização no contrato unificado. |
| `symmath::results_from_complex` (std::vector<NumericalResult> · 3 param) | `include/symmath/numeric/result.hpp:119` | 3 | `/**` Converte uma aproximação complexa em resultados por componente. |
| `symmath::results_from_find_root` (std::vector<NumericalResult> · 1 param) | `include/symmath/numeric/result.hpp:86` | 1 | `/**` Converte um witness de busca de raiz em resultados por componente. |
| `symmath::results_from_roots` (std::vector<NumericalResult> · 1 param) | `include/symmath/numeric/result.hpp:92` | 1 | `/**` Converte um witness de raízes em resultados, usando a primeira raiz. |
| `symmath::stiffness_diagnosis` (StiffnessDiagnosis · 2 param) | `include/symmath/numeric/ode_advanced.hpp:194` | 1 | `/**` Estima a rigidez do sistema sobre o intervalo. |
| `symmath::sum_method_name` (const char* · 1 param) | `include/symmath/numeric/sum.hpp:26` | 1 | `/**` Devolve o nome diagnóstico do método de soma. |
| `symmath::transcendent_refusal_name` (const char* · 1 param) | `include/symmath/numeric/transcendent.hpp:36` | 1 | `/**` Devolve o nome diagnóstico da recusa de transcendente. |
| `symmath::transcendental_digits` (TranscendentDigits · 2 param) | `include/symmath/numeric/transcendent.hpp:69` | 2 | `/**` Digitaliza uma constante bruta pi ou e com cota de erro honesta. |
| `symmath::trusted_value` (std::optional<Rational> · 1 param) | `include/symmath/numeric/value.hpp:103` | 1 | `/**` Devolve o valor racional de uma aproximação confiável. |

## Internal (381)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `NumericalResult::trusted_value` (std::optional<Rational> · 0 param) | `src/numeric/result.cpp:28` | 3 | `//` Qualificação explícita: o membro trusted_value() ESCONDE a função livre de mesmo nome na |
| `default_starts` (std::vector<StartPoint> · 1 param) | `src/numeric/optimize.cpp:556` | 5 | `/**` Cria os pontos iniciais padrão, com zero em cada variável. |
| `extremum_via_negation` (OptimizationResult · 4 param) | `src/numeric/optimize.cpp:575` | 22 | `/**` Encontra um máximo local minimizando o negativo da função objetivo. |
| `find_maximum` (OptimizationResult · 4 param) | `src/numeric/optimize.cpp:600` | 5 | ⚠️ **sem doc** |
| `find_minimum` (OptimizationResult · 4 param) | `src/numeric/optimize.cpp:531` | 20 | ⚠️ **sem doc** |
| `n_maximize` (OptimizationResult · 4 param) | `src/numeric/optimize.cpp:606` | 5 | ⚠️ **sem doc** |
| `n_minimize` (OptimizationResult · 4 param) | `src/numeric/optimize.cpp:562` | 5 | ⚠️ **sem doc** |
| `symmath::DpPair::abam_blend` (void · 4 param) | `src/numeric/ode.cpp:1024` | 9 | `/**` Aplica a combinação ponderada dos termos escalada por h/24. |
| `symmath::DpPair::abam_correct` (std::vector<double> · 4 param) | `src/numeric/ode.cpp:1068` | 8 | `/**` Corrige o estado por AM4 usando a reta do nó predito. |
| `symmath::DpPair::abam_predict` (std::vector<double> · 3 param) | `src/numeric/ode.cpp:1055` | 7 | `/**` Prediz o próximo estado por AB4 a partir das quatro retas do histórico. |
| `symmath::DpPair::adams_bootstrap_step` (bool · 3 param) | `src/numeric/ode.cpp:1098` | 17 | `/**` Executa um passo RK4 na grade multistep enquanto o histórico tem menos de quatro retas. |
| `symmath::DpPair::adams_commit` (void · 4 param) | `src/numeric/ode.cpp:1081` | 12 | `/**` Confirma um passo da grade uniforme, armazenando nó e reta. |
| `symmath::DpPair::adams_grid_size` (std::optional<long long> · 1 param) | `src/numeric/ode.cpp:1139` | 6 | `/**` Calcula o tamanho da grade uniforme como teto da razão span por passo nominal. |
| `symmath::DpPair::adams_pece_step` (bool · 3 param) | `src/numeric/ode.cpp:1120` | 14 | `/**` Executa um passo PECE com histórico cheio: prediz, avalia, corrige e reamostra. |
| `symmath::DpPair::adams_prime` (AdamsStart · 7 param) | `src/numeric/ode.cpp:1152` | 15 | `/**` Prepara a corrida Adams com grade uniforme e primeira reta do histórico. |
| `symmath::DpPair::adams_remember` (void · 2 param) | `src/numeric/ode.cpp:1046` | 4 | `/**` Acrecenta uma reta ao histórico Adams, mantendo no máximo quatro retas. |
| `symmath::DpPair::adaptive_attempt_cap` (long long · 3 param) | `src/numeric/ode.cpp:952` | 6 | `/**` Calcula o teto de tentativas adaptativas a partir do orçamento de avaliações. |
| `symmath::DpPair::advance_stepper` (Advance · 3 param) | `src/numeric/ode.cpp:892` | 28 | `/**` Executa um passo do integrador adaptativo, rejeitando ou confirmando pela razão de erro. |
| `symmath::DpPair::dp_commit` (void · 4 param) | `src/numeric/ode.cpp:827` | 11 | `/**` Confirma um passo aceito no estado completo e armazena o nó e a reta. |
| `symmath::DpPair::dp_control_factor` (double · 1 param) | `src/numeric/ode.cpp:843` | 4 | `/**` Calcula o fator do controlador adaptativo a partir da razão de erro. |
| `symmath::DpPair::dp_effective_step` (std::optional<double> · 2 param) | `src/numeric/ode.cpp:869` | 7 | `/**` Calcula o passo efetivo aparado para cair exatamente sobre o alvo. |
| `symmath::DpPair::dp_error_norm` (double · 4 param) | `src/numeric/ode.cpp:769` | 8 | `/**` Calcula a norma local escalada entre as soluções de ordem alta e do par embarcado. |
| `symmath::DpPair::dp_rat` (Rational · 2 param) | `src/numeric/ode.cpp:716` | 4 | `/**` Converte um numerador e denominador long long em Rational. |
| `symmath::DpPair::dp_resized_step` (Rational · 2 param) | `src/numeric/ode.cpp:858` | 5 | `/**` Redimensiona o passo por um fator como racional de denominador limitado. |
| `symmath::DpPair::dp_solution_vector` (std::vector<double> · 4 param) | `src/numeric/ode.cpp:752` | 12 | `/**` Aplica os pesos de solução ao estado e aos estágios. |
| `symmath::DpPair::dp_weight` (double · 1 param) | `src/numeric/ode.cpp:708` | 3 | `/**` Converte um DpPair em peso double. |
| `symmath::DpPair::read_tolerance` (bool · 2 param) | `src/numeric/ode.cpp:925` | 22 | `/**` Resolve as tolerâncias absolutas e relativas por chamada, com prioridade explícita, goal e deriva de dígitos. |
| `symmath::DpPair::right_slope_of` (std::optional<std::vector<double>> · 6 param) | `src/numeric/ode.cpp:815` | 7 | `/**` Devolve a reta nodal à direita do passo, usando o estágio FSAL quando disponível. |
| `symmath::DpPair::run_adams` (OdeSolution · 4 param) | `src/numeric/ode.cpp:1172` | 35 | `/**` Integra o sistema por Adams PECE AB4/AM4 com bootstrap RK4. |
| `symmath::DpPair::run_adaptive` (OdeSolution · 5 param) | `src/numeric/ode.cpp:963` | 43 | `/**` Integra o sistema por família adaptativa de Runge-Kutta com tolerâncias por chamada. |
| `symmath::DpPair::shrink_after_pole` (Advance · 2 param) | `src/numeric/ode.cpp:881` | 6 | `/**` Encolhe o passo pela metade após um polo e informa se ainda há marcha. |
| `symmath::DpPair::stage_node_time` (Rational · 4 param) | `src/numeric/ode.cpp:725` | 5 | `/**` Calcula o tempo racional exato do nó de um estágio. |
| `symmath::DpPair::stage_state_from_rows` (std::vector<double> · 5 param) | `src/numeric/ode.cpp:735` | 12 | `/**` Calcula o estado de um estágio combinando estágios anteriores pela família. |
| `symmath::DpPair::stepper_attempt` (std::optional<DpAttempt> · 8 param) | `src/numeric/ode.cpp:788` | 22 | `/**` Executa uma tentativa completa da família de Runge-Kutta adaptativo. |
| `symmath::GaussInt::cross2` (Rational · 2 param) | `src/numeric/integrate.cpp:1319` | 3 | ⚠️ **sem doc** |
| `symmath::GaussInt::deflate_by` (std::optional<std::vector<ContourGauss>> · 2 param) | `src/numeric/integrate.cpp:1295` | 8 | ⚠️ **sem doc** |
| `symmath::GaussInt::factor_denominator` (std::optional<std::vector<std::pair<ContourGauss, std::size_t>>> · 1 param) | `src/numeric/integrate.cpp:1303` | 16 | ⚠️ **sem doc** |
| `symmath::GaussInt::find_one_gauss_root` (std::optional<ContourGauss> · 1 param) | `src/numeric/integrate.cpp:1276` | 19 | ⚠️ **sem doc** |
| `symmath::GaussInt::gauss_int_divides` (bool · 3 param) | `src/numeric/integrate.cpp:1241` | 8 | ⚠️ **sem doc** |
| `symmath::GaussInt::gauss_int_divisors` (std::vector<GaussInt> · 1 param) | `src/numeric/integrate.cpp:1249` | 12 | ⚠️ **sem doc** |
| `symmath::GaussInt::integer_form` (std::optional<std::vector<GaussInt>> · 1 param) | `src/numeric/integrate.cpp:1261` | 15 | ⚠️ **sem doc** |
| `symmath::GaussInt::pole_inside` (bool · 2 param) | `src/numeric/integrate.cpp:1332` | 13 | ⚠️ **sem doc** |
| `symmath::GaussInt::pole_on_boundary` (bool · 2 param) | `src/numeric/integrate.cpp:1322` | 10 | ⚠️ **sem doc** |
| `symmath::LadderStep::constant_bounds` (std::optional<DigitizedBounds> · 2 param) | `src/numeric/integrate.cpp:592` | 6 | `/**` Digitaliza as duas bordas constantes de uma faixa iterada. |
| `symmath::LadderStep::digitize_approximate_bound` (std::optional<DigitizedBound> · 2 param) | `src/numeric/integrate.cpp:569` | 18 | `/**` Digitaliza uma borda racional ou constante pi/e pura. |
| `symmath::LadderStep::diverged_result` (NIntegrationResult · 1 param) | `src/numeric/integrate.cpp:430` | 7 | `/**` Monta o resultado divergente com o número de amostras consumidas. |
| `symmath::LadderStep::edge_scan_result` (NIntegrationResult · 6 param) | `src/numeric/integrate.cpp:442` | 25 | `/**` Integra por escada de cortes a partir de uma borda não avaliável. |
| `symmath::LadderStep::expr_probe` (std::optional<double> · 2 param) | `src/numeric/integrate.cpp:538` | 4 | `/**` Amostra o integrando expressional no ponto racional dado via contexto. |
| `symmath::LadderStep::integrate_kernel` (NIntegrationResult · 7 param) | `src/numeric/integrate.cpp:475` | 52 | `/**` Integra por Simpson adaptativo sobre [lo, hi]. |
| `symmath::LadderStep::ladder_step` (LadderStep · 3 param) | `src/numeric/integrate.cpp:382` | 11 | `/**` Avalia se um incremento da escada certifica a cauda geométrica. |
| `symmath::LadderStep::scan_ladder` (ScanVerdict · 7 param) | `src/numeric/integrate.cpp:398` | 26 | `/**` Percorre a escada de cortes até certificar a integral ou esgotar o teto. |
| `symmath::LevelRun::run_level` (LevelRun · 9 param) | `src/numeric/integrate.cpp:342` | 21 | `/**` Executa um degrau da escada entre os cortes do nível dado. |
| `symmath::RatFunc::parse_rat_func` (std::optional<RatFunc> · 3 param) | `src/numeric/integrate.cpp:1148` | 53 | ⚠️ **sem doc** |
| `symmath::RatFunc::poly_shift` (std::vector<ContourGauss> · 2 param) | `src/numeric/integrate.cpp:1202` | 17 | `//` Taylor shift: coefficients of P(a + t), ascending in t (binomial, exact in Q(i)). |
| `symmath::RatFunc::residue_at` (std::optional<ContourGauss> · 3 param) | `src/numeric/integrate.cpp:1220` | 20 | `//` Residue of P/Q at pole a, via series division of shifted polys. |
| `symmath::absent_named` (FindRootResult · 4 param) | `src/numeric/roots.cpp:92` | 6 | `/**` Monta um FindRootResult de ausência com motivo nomeado. |
| `symmath::absent_root` (FindRootResult · 3 param) | `src/numeric/roots.cpp:80` | 7 | `/**` Monta um FindRootResult de ausência sem ponto. |
| `symmath::absent_sum` (NSumResult · 0 param) | `src/numeric/sum.cpp:246` | 5 | `/**` Monta um resultado de ausência declarado. |
| `symmath::accelerated_sum` (NSumResult · 5 param) | `src/numeric/sum.cpp:506` | 30 | `/**` Roteia o caminho semi-infinito pelas rotas medidas de aceleração. |
| `symmath::accumulate` (Accumulator · 7 param) | `src/numeric/sum.cpp:73` | 12 | `/**` Acumula parcelas exatas de termo no intervalo racional dado. |
| `symmath::advance_low_order` (Advance · 3 param) | `src/numeric/ode.cpp:531` | 56 | `/**` Executa um passo explícito de baixa ordem sobre o estado completo. |
| `symmath::advance_once` (Advance · 2 param) | `src/numeric/ode.cpp:360` | 20 | `/**` Executa um passo RK4 sobre o estado completo, usando o passo efetivo aparado ao alvo. |
| `symmath::alternating_publication` (NSumResult · 4 param) | `src/numeric/sum.cpp:338` | 12 | `/**` Publica a rota AlternatingSigns com centro na última parcial e raio medido. |
| `symmath::append_node` (void · 4 param) | `src/numeric/ode.cpp:293` | 10 | `/**` Acrecenta um nó racional com os valores do estado ao interpolante. |
| `symmath::append_quadratic_pair` (void · 2 param) | `src/numeric/roots.cpp:521` | 8 | `/**` Acrecenta o par complexo conjugado de uma quadrática ao resultado. |
| `symmath::append_slope` (void · 3 param) | `src/numeric/ode.cpp:308` | 9 | `/**` Acrecenta derivadas nodais amostradas ao interpolante quando as linhas densas foram inicializadas. |
| `symmath::arctan_inverse` (std::pair<Frac, Frac> · 2 param) | `src/numeric/transcendent.cpp:133` | 14 | `/**` Calcula arctan(1/x) truncado na escala dada pela série de Leibniz. |
| `symmath::assemble_result` (OptimizationResult · 2 param) | `src/numeric/optimize.cpp:369` | 15 | `/**` Monta o resultado de otimização a partir do estado da busca. |
| `symmath::assemble_value` (Approximation · 3 param) | `src/numeric/integrate.cpp:237` | 6 | `/**` Monta uma Approximation Estimated a partir do acumulado e da soma de erros. |
| `symmath::bb_probe` (std::optional<double> · 2 param) | `src/numeric/integrate.cpp:650` | 6 | `/**` Amostra a função caixa-preta no ponto racional dado via contexto. |
| `symmath::below_resolution` (bool · 1 param) | `src/numeric/optimize.cpp:232` | 5 | `/**` Verifica se todos os passos da busca estão abaixo da resolução mínima. |
| `symmath::bisect` (BracketWitness · 8 param) | `src/numeric/roots.cpp:136` | 35 | `/**` Executa bisseção racional sobre intervalo com sinal trocado. |
| `symmath::bound_is_rational_shape` (bool · 1 param) | `src/numeric/integrate.cpp:791` | 17 | `/**` Verifica se a borda dependente está na forma aritmética racional composicional. |
| `symmath::bound_kind_name` (const char* · 1 param) | `src/numeric/value.cpp:17` | 8 | ↪ doc na declaração (header) |
| `symmath::bracket_index` (std::size_t · 2 param) | `src/numeric/ode.cpp:387` | 8 | `/**` Encontra o índice do passo que cerca o ponto em nós monótonos, em qualquer sentido de marcha. |
| `symmath::bridge_component` (NumericalResult · 5 param) | `src/numeric/result.cpp:39` | 15 | `/**` Converte um componente de aproximação no contrato unificado. |
| `symmath::bvp_shooting` (ShootingOutcome · 2 param) | `src/numeric/ode_advanced.cpp:129` | 36 | ⚠️ **sem doc** |
| `symmath::cauchy_bound` (std::optional<Rational> · 2 param) | `src/numeric/roots.cpp:200` | 9 | `/**` Calcula a cota de Cauchy dos coeficientes pelo núcleo denso único. |
| `symmath::classify` (void · 3 param) | `src/numeric/integrate.cpp:248` | 27 | `/**` Classifica o halt do kernel em status, falha e avisos do resultado. |
| `symmath::coeff_at` (Rational · 2 param) | `src/numeric/roots.cpp:217` | 4 | `/**` Devolve o coeficiente de um expoente, ou zero quando ausente. |
| `symmath::compute_kkt_certificate` (std::optional<KktCertificate> · 4 param) | `src/numeric/optimize.cpp:475` | 53 | ⚠️ **sem doc** |
| `symmath::constraint_form_supported` (bool · 1 param) | `src/numeric/optimize.cpp:143` | 12 | ⚠️ **sem doc** |
| `symmath::constraint_le_form` (std::optional<LeForm> · 1 param) | `src/numeric/optimize.cpp:423` | 14 | ⚠️ **sem doc** |
| `symmath::consume_sample` (void · 8 param) | `src/numeric/roots.cpp:450` | 18 | `/**` Consome uma amostra da grade: zero vira raiz exata e troca de sinal dispara bisseção. |
| `symmath::coordinate_witness` (ComplexApproximation · 2 param) | `src/numeric/optimize.cpp:357` | 5 | `/**` Monta a testemunha complexa de uma coordenada racional. |
| `symmath::coupled_shape` (std::optional<CoupledShape> · 1 param) | `src/numeric/ode.cpp:121` | 22 | `/**` Pareia cada unknown com exatamente uma equação de primeira ordem, na ordem declarada. |
| `symmath::cut_at` (Rational · 2 param) | `src/numeric/integrate.cpp:280` | 4 | `/**` Calcula o corte exato width / 4^level da escada. |
| `symmath::dense_available` (bool · 2 param) | `src/numeric/ode.cpp:1256` | 4 | `/**` Verifica se a linha densa da componente está alinhada aos nós. |
| `symmath::derivative_row_for` (bool · 2 param) | `src/numeric/ode.cpp:108` | 8 | `/**` Verifica se a equação é uma linha de primeira ordem para o unknown dado. |
| `symmath::diagonal_plan` (bool · 3 param) | `src/numeric/roots.cpp:980` | 18 | `/**` Verifica se as equações formam um plano diagonal, uma por variável distinta. |
| `symmath::direct_result` (NSumResult · 1 param) | `src/numeric/sum.cpp:232` | 9 | `/**` Monta o resultado exato de uma acumulação direta completa. |
| `symmath::double_accumulation` (NSumResult · 4 param) | `src/numeric/sum.cpp:284` | 26 | `/**` Acumula em double quando a avaliação exata não cobre o termo. |
| `symmath::double_of` (double · 1 param) | `src/numeric/ode.cpp:322` | 4 | `/**` Converte um racional em double, com zero quando não convertível. |
| `symmath::dp_effective_step` (std::optional<double> · 2 param) | `src/numeric/ode.cpp:353` | 1 | `//` Declaração adiantada: o CORTE DE FRONTEIRA é o MESMO mecanismo já validado nas famílias |
| `symmath::edge_signature_ok` (bool · 7 param) | `src/numeric/integrate.cpp:310` | 7 | `/**` Verifica a assinatura de decaimento nas bordas ruins do intervalo. |
| `symmath::em_refusal` (NSumResult · 1 param) | `src/numeric/sum.cpp:383` | 6 | ⚠️ **sem doc** |
| `symmath::estimated_result` (NSumResult · 4 param) | `src/numeric/sum.cpp:215` | 12 | `/**` Publica um resultado com cota Estimated a partir de centro e raio medidos. |
| `symmath::euler_maclaurin_sum` (NSumResult · 5 param) | `src/numeric/sum.cpp:397` | 104 | ⚠️ **sem doc** |
| `symmath::eval_all_constraints` (ConstraintStatus · 5 param) | `src/numeric/optimize.cpp:118` | 16 | `//` Avalia todas as restrições do ponto, registrando o que foi visto (uma |
| `symmath::eval_constraint` (ConstraintStatus · 3 param) | `src/numeric/optimize.cpp:90` | 24 | ⚠️ **sem doc** |
| `symmath::eval_dependent_bound` (std::optional<Rational> · 4 param) | `src/numeric/integrate.cpp:845` | 54 | `/**` Avalia exatamente uma borda dependente nas coordenadas já vinculadas. |
| `symmath::exact_at_point` (std::optional<Rational> · 3 param) | `src/numeric/optimize.cpp:390` | 7 | `//` Avaliação EXATA (nunca double): substitui o ponto racional e dobra com |
| `symmath::exact_real_trajectory` (std::optional<Rational> · 1 param) | `src/numeric/value.cpp:66` | 3 | `/**` Avalia a trajetória real exata compartilhada por n_value e n_value_complex. |
| `symmath::exact_trajectory` (std::optional<Rational> · 1 param) | `src/numeric/value.cpp:58` | 3 | `/**` Avalia a trajetória exata de uma expressão fechada em Q. |
| `symmath::exp_series` (std::pair<Frac, Frac> · 1 param) | `src/numeric/transcendent.cpp:152` | 16 | `/**` Calcula e pela série fatorial com cota rigorosa do resto. |
| `symmath::expr_refs_var` (bool · 2 param) | `src/numeric/integrate.cpp:757` | 7 | `/**` Verifica se a expressão referencia a variável dada recursivamente. |
| `symmath::extend_product` (void · 3 param) | `src/numeric/roots.cpp:890` | 14 | `/**` Amplia o produto cartesiano incremental com teto explícito de pontos. |
| `symmath::fadd` (Frac · 2 param) | `src/numeric/transcendent.cpp:62` | 3 | `/**` Soma duas frações normalizadas. |
| `symmath::fill_multiplicities` (void · 2 param) | `src/numeric/roots.cpp:390` | 18 | `/**` Preenche as multiplicidades das raízes a partir do polinômio original. |
| `symmath::find_root` (FindRootResult · 3 param) | `src/numeric/roots.cpp:1001` | 40 | ⚠️ **sem doc** |
| `symmath::find_root_bracketed` (FindRootResult · 5 param) | `src/numeric/roots.cpp:1042` | 56 | ⚠️ **sem doc** |
| `symmath::finite_accumulation` (NSumResult · 5 param) | `src/numeric/sum.cpp:315` | 8 | `/**` Acumula sobre operandos finitos, tentando o caminho exato e depois o double. |
| `symmath::finite_operands` (std::optional<std::array<Rational, 3>> · 4 param) | `src/numeric/sum.cpp:268` | 11 | `/**` Extrai os operandos finitos racionais de índice, extremos e passo. |
| `symmath::finite_sample` (std::optional<double> · 2 param) | `src/numeric/integrate.cpp:144` | 13 | `/**` Amostra um ponto finito, contando a avaliação no kernel. |
| `symmath::fmul` (Frac · 2 param) | `src/numeric/transcendent.cpp:78` | 3 | `/**` Multiplica duas frações normalizadas. |
| `symmath::fn_error_bound` (FnErrorBound · 3 param) | `src/numeric/transcendent.cpp:1036` | 61 | ⚠️ **sem doc** |
| `symmath::fn_error_bound_ei` (FnErrorBound · 2 param) | `src/numeric/transcendent.cpp:1029` | 4 | `//` Ei'(x) = e^x/x: singular em 0 (intervalo que toca 0 ⇒ recusa nomeada). |
| `symmath::fn_error_bound_gamma` (FnErrorBound · 2 param) | `src/numeric/transcendent.cpp:1000` | 11 | `//` Polo em inteiro ≤ 0 dentro do intervalo (ceil(lo) é o menor inteiro ≥ lo) |
| `symmath::fn_error_bound_lambert` (FnErrorBound · 3 param) | `src/numeric/transcendent.cpp:1013` | 14 | `//` W′(x) = W(x)/(x·(1+W(x))): ilimitada na ramificação x = −1/e e, p/ Wm1, em 0. |
| `symmath::fn_error_bound_tan` (FnErrorBound · 2 param) | `src/numeric/transcendent.cpp:989` | 7 | `//` Polo em π/2 + kπ: intervalo que contém um polo ⇒ erro ilimitado. |
| `symmath::frac_to_double` (double · 2 param) | `src/numeric/transcendent.cpp:118` | 4 | `/**` Converte a fração num/den em double pela divisão dos inteiros convertidos. |
| `symmath::frac_to_double` (double · 1 param) | `src/numeric/transcendent.cpp:127` | 1 | `/**` Converte uma Frac em double delegando à versão num/den. |
| `symmath::fsub` (Frac · 2 param) | `src/numeric/transcendent.cpp:70` | 3 | `/**` Subtrai duas frações normalizadas. |
| `symmath::gauss_coeff_at` (GaussianValue · 2 param) | `src/numeric/roots.cpp:284` | 4 | `/**` Devolve o coeficiente gaussiano de um expoente, ou zero gaussiano quando ausente. |
| `symmath::gauss_is_zero_val` (bool · 1 param) | `src/numeric/integrate.cpp:1114` | 1 | ⚠️ **sem doc** |
| `symmath::gauss_poly_value` (GaussianValue · 2 param) | `src/numeric/roots.cpp:293` | 7 | `/**` Avalia um polinômio gaussiano por Horner em Q(i). |
| `symmath::gauss_poly_value_rational` (GaussianValue · 2 param) | `src/numeric/roots.cpp:305` | 5 | `/**` Avalia um polinômio de coeficientes racionais em um ponto gaussiano. |
| `symmath::gaussian_quadratic_add_view` (std::optional<GaussianQuadratic> · 2 param) | `src/numeric/roots.cpp:599` | 26 | `/**` Lê um polinômio de grau exatamente 2 com coeficientes em Q(i). |
| `symmath::gaussian_quadratic_roots` (std::optional<GaussianQuadraticOutcome> · 1 param) | `src/numeric/roots.cpp:699` | 49 | `/**` Resolve a²x²+bx+c=0 em Q(i) por Bhaskara, exato quando possível. |
| `symmath::gaussian_sqrt_exact` (std::optional<GaussianValue> · 1 param) | `src/numeric/roots.cpp:630` | 12 | `/**` Raiz quadrada EXATA de um valor em Q(i), quando existe. |
| `symmath::gaussian_sqrt_interval` (std::optional<std::pair<GaussianValue, Rational>> · 1 param) | `src/numeric/roots.cpp:661` | 28 | `/**` Raiz quadrada aproximada em Q(i) com cota RIGOROSA em módulo. |
| `symmath::gradient_at` (std::optional<std::vector<Rational>> · 3 param) | `src/numeric/optimize.cpp:400` | 14 | `//` Gradiente exato via differentiate, avaliado em Q no ponto. differentiate |
| `symmath::halt_rank` (int · 1 param) | `src/numeric/integrate.cpp:715` | 10 | `/**` Atribui um posto de severidade ao halt da integração. |
| `symmath::has_rational_bounds` (bool · 1 param) | `src/numeric/ode_advanced.cpp:72` | 5 | `/**` Verifica se ambas as bordas do intervalo são racionais. |
| `symmath::hermite_segment` (Approximation · 4 param) | `src/numeric/ode.cpp:1265` | 20 | `/**` Interpola por Hermite cúbica no segmento entre nós consecutivos. |
| `symmath::init_kernel` (QuadKernel · 4 param) | `src/numeric/integrate.cpp:322` | 13 | `/**` Inicializa o kernel de Simpson adaptativo sobre [lo, hi]. |
| `symmath::int_to_double` (double · 1 param) | `src/numeric/transcendent.cpp:93` | 20 | `/**` Converte Integer em double cortando bits altos e somando o resíduo escalado. |
| `symmath::interpolate` (Result<Approximation> · 3 param) | `src/numeric/ode.cpp:1286` | 24 | ↪ doc na declaração (header) |
| `symmath::interval_width` (double · 2 param) | `src/numeric/integrate.cpp:102` | 4 | `/**` Calcula a largura do intervalo [a, b] em double. |
| `symmath::level_sample` (std::optional<double> · 2 param) | `src/numeric/integrate.cpp:951` | 6 | `/**` Vincula a coordenada de um nível e desce para a próxima dimensão ou amostra. |
| `symmath::linear_interpolation` (Approximation · 3 param) | `src/numeric/ode.cpp:401` | 17 | `/**` Interpola linearmente entre os nós que cercam o ponto em aritmética racional exata. |
| `symmath::lipschitz_bound` (FnErrorBound · 1 param) | `src/numeric/transcendent.cpp:982` | 5 | ⚠️ **sem doc** |
| `symmath::locate_ode_events` (OdeEventsOutcome · 3 param) | `src/numeric/ode_advanced.cpp:90` | 38 | ↪ doc na declaração (header) |
| `symmath::low_order_method_of` (LowOrderMethod · 1 param) | `src/numeric/ode.cpp:518` | 8 | `/**` Mapeia o OdeMethod público para o método interno de baixa ordem. |
| `symmath::low_order_stages` (int · 1 param) | `src/numeric/ode.cpp:504` | 9 | `/**` Devolve quantos estágios o método de baixa ordem amostra por passo. |
| `symmath::make_frac` (Frac · 2 param) | `src/numeric/transcendent.cpp:49` | 6 | `/**` Normaliza uma fração p/q com denominador positivo, reduzindo pelo gcd. |
| `symmath::mark_failure` (void · 3 param) | `src/numeric/integrate.cpp:162` | 4 | `/**` Classifica uma falha de amostra na borda ou no interior do domínio. |
| `symmath::measured_ratio_bound` (std::optional<Rational> · 1 param) | `src/numeric/sum.cpp:155` | 12 | `/**` Mede a última razão de módulos quando as razões são não crescentes e menores que 1. |
| `symmath::midpoint` (Rational · 2 param) | `src/numeric/integrate.cpp:111` | 1 | `/**` Calcula o ponto médio racional de a e b. |
| `symmath::monotone_nodes` (bool · 1 param) | `src/numeric/ode.cpp:1245` | 6 | `/**` Verifica se os nós são monótonos em ordem de marcha, ascendente ou descendente. |
| `symmath::multiple_root_deflation` (Expression · 2 param) | `src/numeric/roots.cpp:374` | 11 | `/**` Remove o fator comum com a derivada para expor raízes múltiplas como simples. |
| `symmath::multiplicity_of` (long long · 2 param) | `src/numeric/roots.cpp:255` | 15 | `/**` Conta quantas vezes (x - r) divide o polinômio, com teto de 64 passos. |
| `symmath::multiplicity_of_gauss` (long long · 2 param) | `src/numeric/roots.cpp:315` | 22 | `/**` Conta a multiplicidade de uma raiz gaussiana exata por síntese de Ruffini em Q(i). |
| `symmath::n_integrate` (NIntegrationResult · 3 param) | `src/numeric/integrate.cpp:610` | 31 | ⚠️ **sem doc** |
| `symmath::n_integrate_black_box` (NIntegrationResult · 3 param) | `src/numeric/integrate.cpp:665` | 19 | ⚠️ **sem doc** |
| `symmath::n_integrate_contour` (ComplexApproximation · 4 param) | `src/numeric/integrate.cpp:1347` | 46 | ⚠️ **sem doc** |
| `symmath::n_integrate_ndim` (NIntegrationResult · 4 param) | `src/numeric/integrate.cpp:604` | 4 | ⚠️ **sem doc** |
| `symmath::n_integrate_ndim` (NIntegrationResult · 4 param) | `src/numeric/integrate.cpp:659` | 4 | `//` Forward declarations da fatia [SPRINT-2/L2] (definições no bloco multidimensional abaixo): |
| `symmath::n_integrate_ndim` (NIntegrationResult · 4 param) | `src/numeric/integrate.cpp:1022` | 72 | `/**` Integra em várias dimensões por quadratura adaptativa aninhada. |
| `symmath::n_ode_solve` (OdeSolution · 3 param) | `src/numeric/ode.cpp:1210` | 30 | ⚠️ **sem doc** |
| `symmath::n_product` (NSumResult · 6 param) | `src/numeric/sum.cpp:560` | 6 | ⚠️ **sem doc** |
| `symmath::n_roots` (RootsResult · 4 param) | `src/numeric/roots.cpp:784` | 68 | ⚠️ **sem doc** |
| `symmath::n_roots_system` (RootsResult · 3 param) | `src/numeric/roots.cpp:907` | 26 | ⚠️ **sem doc** |
| `symmath::n_sum` (NSumResult · 6 param) | `src/numeric/sum.cpp:555` | 4 | ⚠️ **sem doc** |
| `symmath::n_value` (Result<Approximation> · 3 param) | `src/numeric/value.cpp:77` | 19 | ⚠️ **sem doc** |
| `symmath::n_value_complex` (Result<ComplexApproximation> · 3 param) | `src/numeric/value.cpp:97` | 24 | ⚠️ **sem doc** |
| `symmath::newton_component` (ComponentNewton · 5 param) | `src/numeric/roots.cpp:952` | 23 | `/**` Executa Newton por componente a partir de um ponto racional. |
| `symmath::newton_once` (NewtonStep · 6 param) | `src/numeric/roots.cpp:766` | 15 | `/**` Executa um passo de Newton racional exato. |
| `symmath::num_detail::bessel_j_series` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:798` | 17 | ⚠️ **sem doc** |
| `symmath::num_detail::bessel_j_series_positive` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:785` | 12 | `//` J_nu(x) = sum_m (-1)^m (x/2)^{2m+nu} / (m! Gamma(m+nu+1)), recorrencia de |
| `symmath::num_detail::bessel_y_integer_series` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:825` | 38 | `//` Y_n inteiro n >= 0, x > 0. Sementes Y_0/Y_1 por series de potencias com |
| `symmath::num_detail::bound_value_of` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:1214` | 6 | `/**` Busca o valor vinculado de um símbolo nos bindings. |
| `symmath::num_detail::combine` (std::optional<double> · 5 param) | `src/numeric/num_detail.cpp:1014` | 12 | `/**` Combina operandos com operador duplo em ordem de avaliação fixa. |
| `symmath::num_detail::decimal_unit` (Rational · 1 param) | `src/numeric/num_detail.cpp:1593` | 4 | ↪ doc na declaração (header) |
| `symmath::num_detail::decimal_unit` (Rational · 1 param) | `src/numeric/num_detail.hpp:155` | 1 | `/**` Calcula 10 elevado a menos dígitos como racional exato. |
| `symmath::num_detail::digamma_positive` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:402` | 14 | `/**` Calcula digamma psi(z) para z>0 por recorrência e assintótica. |
| `symmath::num_detail::digamma_real` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:417` | 9 | ↪ doc na declaração (header) |
| `symmath::num_detail::digamma_real` (std::optional<double> · 1 param) | `src/numeric/num_detail.hpp:58` | 1 | `/**` Calcula a função digamma psi(z) para z real fora dos polos. |
| `symmath::num_detail::digitize_fn` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:212` | 60 | `/**` Digitiza um FnKind de um argumento em double, distinguindo valor, erro de domínio e não-suporte. |
| `symmath::num_detail::digitize_fn` (FnDigitization · 2 param) | `src/numeric/num_detail.hpp:46` | 1 | `/**` Digitaliza uma função FnKind em double para o argumento dado. |
| `symmath::num_detail::double_product` (double · 2 param) | `src/numeric/num_detail.cpp:1204` | 1 | `/**` Multiplica dois valores double. |
| `symmath::num_detail::double_sum` (double · 2 param) | `src/numeric/num_detail.cpp:1199` | 1 | `/**` Soma dois valores double. |
| `symmath::num_detail::effective_digits` (long long · 1 param) | `src/numeric/num_detail.cpp:1383` | 7 | ↪ doc na declaração (header) |
| `symmath::num_detail::effective_digits` (long long · 1 param) | `src/numeric/num_detail.hpp:149` | 1 | `/**` Calcula os dígitos efetivos de NumericOptions. |
| `symmath::num_detail::ei_series` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:40` | 32 | `/**` Calcula Ei(x) por série direta ou fração continuada de Lentz. |
| `symmath::num_detail::equation_as_function` (std::optional<Expression> · 1 param) | `src/numeric/num_detail.cpp:1407` | 7 | ↪ doc na declaração (header) |
| `symmath::num_detail::equation_as_function` (std::optional<Expression> · 1 param) | `src/numeric/num_detail.hpp:131` | 1 | `/**` Lê uma entrada como função, convertendo igualdade em diferença. |
| `symmath::num_detail::eval_exact` (std::optional<Rational> · 3 param) | `src/numeric/num_detail.cpp:1391` | 4 | ↪ doc na declaração (header) |
| `symmath::num_detail::eval_exact` (std::optional<Rational> · 3 param) | `src/numeric/num_detail.hpp:82` | 2 | `/**` Avalia exatamente a expressão em var=ponto usando aritmética racional. |
| `symmath::num_detail::eval_fn_exact` (std::optional<Rational> · 3 param) | `src/numeric/num_detail.cpp:1061` | 8 | `/**` Avalia exatamente um nó Fn de um argumento por ponto notável. |
| `symmath::num_detail::eval_gauss` (std::optional<GaussianValue> · 1 param) | `src/numeric/num_detail.cpp:1567` | 4 | ↪ doc na declaração (header) |
| `symmath::num_detail::eval_gauss` (std::optional<GaussianValue> · 1 param) | `src/numeric/num_detail.hpp:143` | 1 | `/**` Avalia exatamente literais puros em Q(i). |
| `symmath::num_detail::eval_node` (std::optional<Rational> · 3 param) | `src/numeric/num_detail.cpp:1054` | 2 | `/**` Calcula Si(x) por série de Taylor. |
| `symmath::num_detail::eval_node` (std::optional<Rational> · 3 param) | `src/numeric/num_detail.cpp:1089` | 105 | `/**` Avalia exatamente um nó da árvore em var=ponto por recursão. |
| `symmath::num_detail::eval_pow_exact` (std::optional<Rational> · 3 param) | `src/numeric/num_detail.cpp:1074` | 10 | `/**` Avalia exatamente um nó Pow com expoente inteiro. |
| `symmath::num_detail::exact_power` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.cpp:290` | 18 | ↪ doc na declaração (header) |
| `symmath::num_detail::exact_power` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.hpp:119` | 1 | `/**` Calcula potência inteira exata de uma base racional. |
| `symmath::num_detail::exact_rational_power` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.cpp:335` | 15 | ↪ doc na declaração (header) |
| `symmath::num_detail::exact_rational_power` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.hpp:125` | 1 | `/**` Calcula potência racional exata quando a raiz da base é exata. |
| `symmath::num_detail::fn_double` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:1037` | 9 | `/**` Adaptador de `digitize_fn` para `std::optional<double>`: Value vira valor, ausência vira nullopt. |
| `symmath::num_detail::fn_double_2arg` (FnDigitization · 3 param) | `src/numeric/num_detail.cpp:894` | 42 | ↪ doc na declaração (header) |
| `symmath::num_detail::fn_double_2arg` (FnDigitization · 3 param) | `src/numeric/num_detail.hpp:52` | 1 | `/**` Digitaliza uma função bivariada FnKind em double. |
| `symmath::num_detail::fn_double_2arg_bessel_j` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:864` | 9 | ⚠️ **sem doc** |
| `symmath::num_detail::fn_double_2arg_bessel_y` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:874` | 19 | ⚠️ **sem doc** |
| `symmath::num_detail::fn_double_2arg_beta` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:732` | 14 | `/**` Avalia Beta(a, b) via lgamma; polos em inteiros <= 0 -> DomainError. |
| `symmath::num_detail::fn_double_2arg_binomial` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:750` | 14 | `/**` Avalia C(n, k) por produto iterado com simetria k <-> n-k. |
| `symmath::num_detail::fn_double_2arg_polygamma` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:768` | 7 | `/**` Avalia PolyGamma de ordem 0..10 (digamma e ordens >= 1 via polygamma_real). |
| `symmath::num_detail::fn_double_2arg_zeta_deriv` (FnDigitization · 2 param) | `src/numeric/num_detail.cpp:715` | 13 | `/**` Avalia zeta_deriv(k, s) para k=1..8 (EM/reflexao); k fora -> Unsupported. |
| `symmath::num_detail::fn_notable_value` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.cpp:273` | 16 | ↪ doc na declaração (header) |
| `symmath::num_detail::fn_notable_value` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.hpp:76` | 1 | `/**` Devolve o valor exato racional de FnKind em um ponto notável. |
| `symmath::num_detail::free_symbol_ids` (std::vector<Identifier> · 1 param) | `src/numeric/num_detail.cpp:1415` | 4 | ↪ doc na declaração (header) |
| `symmath::num_detail::free_symbol_ids` (std::vector<Identifier> · 1 param) | `src/numeric/num_detail.hpp:137` | 1 | `/**` Coleta os identificadores distintos dos nós Symbol da árvore. |
| `symmath::num_detail::gauss_flat_rational_real` (std::optional<Rational> · 1 param) | `src/numeric/num_detail.cpp:1427` | 7 | `/**` Achata um valor para parte real racional, aceitando Complex com imaginação zero. |
| `symmath::num_detail::gauss_lit` (std::optional<GaussianValue> · 2 param) | `src/numeric/num_detail.cpp:1439` | 125 | `/**` Reconhece recursivamente literais puros em Q(i) até profundidade máxima 8. |
| `symmath::num_detail::harmonic_number_value` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:189` | 15 | ⚠️ **sem doc** |
| `symmath::num_detail::integer_ratio_double` (double · 2 param) | `src/numeric/num_detail.cpp:957` | 35 | `/**` Converte a razão de inteiros em double sem teto long long. |
| `symmath::num_detail::integer_root` (std::optional<Integer> · 2 param) | `src/numeric/num_detail.cpp:315` | 17 | `/**` Calcula a raiz n-ésima inteira exata de um inteiro. |
| `symmath::num_detail::lambert_w_minus1` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:134` | 32 | ⚠️ **sem doc** |
| `symmath::num_detail::lambert_w_principal` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:103` | 30 | ⚠️ **sem doc** |
| `symmath::num_detail::polygamma_real` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:427` | 40 | ↪ doc na declaração (header) |
| `symmath::num_detail::polygamma_real` (std::optional<double> · 2 param) | `src/numeric/num_detail.hpp:70` | 1 | `/**` Calcula a função poligama psi_m(z) (m=0..10) para z real fora dos polos de Gamma. |
| `symmath::num_detail::rational_double` (double · 1 param) | `src/numeric/num_detail.cpp:997` | 11 | `/**` Converte um racional em double, usando divisão exata de Integer além da ilha long long. |
| `symmath::num_detail::rational_of_double` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.cpp:1572` | 15 | ↪ doc na declaração (header) |
| `symmath::num_detail::rational_of_double` (std::optional<Rational> · 2 param) | `src/numeric/num_detail.hpp:106` | 1 | `/**` Converte um double em representante racional com dígitos decimais. |
| `symmath::num_detail::rational_to_double` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:1375` | 7 | ↪ doc na declaração (header) |
| `symmath::num_detail::rational_to_double` (std::optional<double> · 1 param) | `src/numeric/num_detail.hpp:112` | 1 | `/**` Converte um racional em double quando o alcance permite. |
| `symmath::num_detail::same_symbol` (bool · 2 param) | `src/numeric/num_detail.cpp:944` | 8 | `/**` Verifica se node é o símbolo da variável, com guarda para nulo. |
| `symmath::num_detail::sample_double` (std::optional<double> · 3 param) | `src/numeric/num_detail.cpp:1396` | 4 | ↪ doc na declaração (header) |
| `symmath::num_detail::sample_double` (std::optional<double> · 3 param) | `src/numeric/num_detail.hpp:89` | 2 | `/**` Amostra a expressão em double em var=ponto. |
| `symmath::num_detail::sample_double_with` (std::optional<double> · 4 param) | `src/numeric/num_detail.cpp:1401` | 5 | ↪ doc na declaração (header) |
| `symmath::num_detail::sample_double_with` (std::optional<double> · 4 param) | `src/numeric/num_detail.hpp:97` | 3 | `/**` Amostra a expressão em double com símbolos parcialmente vinculados. |
| `symmath::num_detail::sample_fn` (std::optional<double> · 4 param) | `src/numeric/num_detail.cpp:1225` | 18 | `/**` Amostra um nó Fn com bindings opcionais. |
| `symmath::num_detail::sample_node` (std::optional<double> · 4 param) | `src/numeric/num_detail.cpp:1206` | 3 | ⚠️ **sem doc** |
| `symmath::num_detail::sample_node` (std::optional<double> · 4 param) | `src/numeric/num_detail.cpp:1262` | 110 | `/**` Amostra um nó da árvore em var=ponto por recursão, com bindings opcionais. |
| `symmath::num_detail::sample_pow` (std::optional<double> · 4 param) | `src/numeric/num_detail.cpp:1248` | 9 | `/**` Amostra um nó Pow com bindings opcionais. |
| `symmath::num_detail::si_taylor` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:22` | 13 | `/**` Calcula Si(x) por série de Taylor com recorrência de termos. |
| `symmath::num_detail::trigamma_real` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:468` | 4 | ↪ doc na declaração (header) |
| `symmath::num_detail::trigamma_real` (std::optional<double> · 1 param) | `src/numeric/num_detail.hpp:64` | 1 | `/**` Calcula a função trigamma psi1(z) para z real fora dos polos. |
| `symmath::num_detail::zeta_comb` (double · 2 param) | `src/numeric/num_detail.cpp:603` | 6 | ⚠️ **sem doc** |
| `symmath::num_detail::zeta_double_prime_euler_maclaurin` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:508` | 48 | `/**` Calcula a segunda derivada de zeta(s) pela segunda derivada da Euler–Maclaurin. |
| `symmath::num_detail::zeta_double_prime_reflected` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:561` | 35 | `/**` Calcula a segunda derivada de zeta(s) para s<0 por reflexão. |
| `symmath::num_detail::zeta_euler_maclaurin` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:77` | 23 | `/**` Calcula zeta(s) por Euler–Maclaurin com cauda assintótica. |
| `symmath::num_detail::zeta_fact` (double · 1 param) | `src/numeric/num_detail.cpp:598` | 5 | ⚠️ **sem doc** |
| `symmath::num_detail::zeta_kth_euler_maclaurin` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:618` | 41 | `/**` Derivada k-ésima (k=3..8) de zeta(s) pela derivada da Euler–Maclaurin, s>=0. |
| `symmath::num_detail::zeta_kth_reflected` (std::optional<double> · 2 param) | `src/numeric/num_detail.cpp:667` | 44 | `/**` Derivada k-ésima (k=3..8) de zeta(s) para s<0 pela equação funcional. |
| `symmath::num_detail::zeta_prime_euler_maclaurin` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:355` | 42 | `/**` Calcula a derivada de zeta(s) pela derivada da Euler–Maclaurin. |
| `symmath::num_detail::zeta_prime_reflected` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:477` | 26 | `/**` Calcula a derivada de zeta(s) para s<0 por reflexão. |
| `symmath::num_detail::zeta_value` (std::optional<double> · 1 param) | `src/numeric/num_detail.cpp:167` | 21 | ⚠️ **sem doc** |
| `symmath::numeric_status_name` (const char* · 1 param) | `src/numeric/value.cpp:26` | 13 | ↪ doc na declaração (header) |
| `symmath::numeric_warning_name` (const char* · 1 param) | `src/numeric/value.cpp:40` | 11 | ↪ doc na declaração (header) |
| `symmath::numerical_method_name` (const char* · 1 param) | `src/numeric/result.cpp:11` | 14 | ↪ doc na declaração (header) |
| `symmath::numv_assemble` (NumvEvaluated · 2 param) | `src/numeric/transcendent.cpp:518` | 12 | `/**` Monta o resultado final escolhendo a trilha exata, complexa ou aproximada. |
| `symmath::numv_combine` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:536` | 112 | `/**` Combina dois tracks por operador aritmético, preservando trilhas exata e aproximada. |
| `symmath::numv_complex_track` (NumvTrack · 5 param) | `src/numeric/transcendent.cpp:311` | 12 | `/**` Monta um track complexo a partir de re, im e cotas parciais. |
| `symmath::numv_denominator_indistinguishable_from_zero` (bool · 2 param) | `src/numeric/transcendent.cpp:421` | 4 | `/**` Verifica se o denominador é indistinguível de zero na resolução da configuração. |
| `symmath::numv_eval` (NumvEvaluated · 3 param) | `src/numeric/transcendent.cpp:1610` | 10 | ↪ doc na declaração (header) |
| `symmath::numv_evaluate_complex` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1103` | 1 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_complex` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1135` | 16 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_fn` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1104` | 1 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_fn` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1501` | 11 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_fn_1arg` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:1106` | 1 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_fn_1arg` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:1456` | 44 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_fn_2arg` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:1105` | 1 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_fn_2arg` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:1273` | 83 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_node` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:672` | 1 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_node` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1514` | 93 | ⚠️ **sem doc** |
| `symmath::numv_evaluate_pow` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1102` | 1 | `/**` Avalia um nó da árvore estruturalmente, despachando operadores, potências, complexos e Fn. |
| `symmath::numv_evaluate_pow` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:1107` | 27 | ↪ doc na declaração (header) |
| `symmath::numv_finish_approx` (NumvEvaluated · 4 param) | `src/numeric/transcendent.cpp:449` | 32 | `/**` Publica um resultado aproximado do avaliador numv com cota de erro. |
| `symmath::numv_finish_complex` (NumvEvaluated · 2 param) | `src/numeric/transcendent.cpp:486` | 27 | `/**` Publica um resultado complexo do avaliador numv a partir do track. |
| `symmath::numv_finish_exact` (NumvEvaluated · 3 param) | `src/numeric/transcendent.cpp:430` | 13 | `/**` Publica um resultado exato do avaliador numv. |
| `symmath::numv_fn_2arg_beta_bound` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:1164` | 24 | `/**` Calcula a cota de erro de Beta(a, b) por derivada (digamma de a, b e a+b). |
| `symmath::numv_fn_2arg_polygamma_bound` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:1201` | 23 | `/**` Calcula a cota de erro de polygamma(0, z) por derivada (trigamma), com piso de acumulação do digamma. |
| `symmath::numv_fn_2arg_zeta_deriv_error` (double · 4 param) | `src/numeric/transcendent.cpp:1239` | 33 | `/**` Calcula os pisos de erro de zeta_deriv(k, s): acumulação da Euler–Maclaurin, |
| `symmath::numv_fn_accumulation_floor` (double · 4 param) | `src/numeric/transcendent.cpp:1406` | 49 | `/**` Aplica os pisos de acumulação de arredondamento por espécie (digitização por soma): |
| `symmath::numv_fn_digitized_error` (double · 3 param) | `src/numeric/transcendent.cpp:1385` | 9 | `/**` Calcula o erro digitizado a partir da cota por derivada (fn_error_bound): legacy, salto (floor/sign) ou lipschitz. |
| `symmath::numv_fn_exp_complex` (NumvStep · 1 param) | `src/numeric/transcendent.cpp:1364` | 11 | `/**` Avalia exp de argumento complexo por Euler: e^re·(cos im + i·sin im), com cota \|d exp(z)/dz\| = \|exp(z)\|. |
| `symmath::numv_fold_children` (NumvStep · 3 param) | `src/numeric/transcendent.cpp:912` | 10 | `/**` Dobro os filhos de um operador combinando recursivamente. |
| `symmath::numv_fractional_power` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:673` | 1 | ⚠️ **sem doc** |
| `symmath::numv_fractional_power` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:679` | 23 | `/**` Calcula potência fracionária real para base positiva com intervalo de erro estritamente positivo. |
| `symmath::numv_integer_exponent` (NumvStep · 1 param) | `src/numeric/transcendent.cpp:896` | 11 | `/**` Valida um expoente inteiro dentro do teto de iteração. |
| `symmath::numv_leaf` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:671` | 1 | ⚠️ **sem doc** |
| `symmath::numv_leaf` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:744` | 147 | `/**` Avalia uma folha numv decidida pelo tipo do nó. |
| `symmath::numv_power` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:927` | 33 | `/**` Calcula potência inteira por produto iterado da base, com teto de workload. |
| `symmath::numv_principal_complex_power` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:707` | 32 | `/**` Calcula potência fracionária de ramo principal z^a = exp(a·Log z) para base geral. |
| `symmath::numv_product_bound` (double · 4 param) | `src/numeric/transcendent.cpp:401` | 4 | `/**` Calcula a cota de erro de produto por valores parciais. |
| `symmath::numv_quotient_bound` (double · 4 param) | `src/numeric/transcendent.cpp:410` | 6 | `/**` Calcula a cota de erro de quociente com arredondamento da máquina. |
| `symmath::numv_rational_is_double_exact` (bool · 1 param) | `src/numeric/transcendent.cpp:653` | 17 | `/**` Verifica se um racional converte em double sem perda, pela forma binária. |
| `symmath::numv_refusal_name` (const char* · 1 param) | `src/numeric/transcendent.cpp:267` | 15 | `//` Ver o contrato no header (homomorfismo do dono + propagação de erro documentada por operador). |
| `symmath::numv_refuse_eval` (NumvEvaluated · 2 param) | `src/numeric/transcendent.cpp:377` | 7 | `/**` Monta uma avaliação numv recusada com motivo nomeado. |
| `symmath::numv_step_exponent` (NumvStep · 1 param) | `src/numeric/transcendent.cpp:366` | 6 | `/**` Monta um passo numv bem-sucedido carregando um expoente inteiro. |
| `symmath::numv_step_fail` (NumvStep · 2 param) | `src/numeric/transcendent.cpp:343` | 7 | `/**` Monta um passo numv falho com recusa e nome de função opcional. |
| `symmath::numv_step_ok` (NumvStep · 1 param) | `src/numeric/transcendent.cpp:355` | 6 | `/**` Monta um passo numv bem-sucedido a partir de um track. |
| `symmath::numv_sum_bound` (double · 4 param) | `src/numeric/transcendent.cpp:389` | 7 | `/**` Calcula a cota de erro de soma com arredondamento da máquina. |
| `symmath::objective_at` (std::optional<double> · 3 param) | `src/numeric/optimize.cpp:74` | 7 | `/**` Amostra a função objetivo no ponto dado. |
| `symmath::objective_at` (continue; const auto value = · 3 param) | `src/numeric/optimize.cpp:331` | 2 | ⚠️ **sem doc** |
| `symmath::ode_advanced_absence_reason` (const char* · 1 param) | `src/numeric/ode_advanced.cpp:29` | 13 | ↪ doc na declaração (header) |
| `symmath::ode_advanced_available` (bool · 1 param) | `src/numeric/ode_advanced.cpp:43` | 14 | ↪ doc na declaração (header) |
| `symmath::ode_advanced_face_name` (const char* · 1 param) | `src/numeric/ode_advanced.cpp:19` | 9 | ↪ doc na declaração (header) |
| `symmath::ode_jacobian` (JacobianOutcome · 1 param) | `src/numeric/ode_advanced.cpp:186` | 14 | ↪ doc na declaração (header) |
| `symmath::ode_method_name` (const char* · 1 param) | `src/numeric/ode.cpp:61` | 17 | ↪ doc na declaração (header) |
| `symmath::optimization_scope_name` (const char* · 1 param) | `src/numeric/optimize.cpp:38` | 7 | ↪ doc na declaração (header) |
| `symmath::parse_condition` (std::optional<std::tuple<Identifier, Rational, Rational>> · 1 param) | `src/numeric/ode.cpp:148` | 11 | `/**` Lê uma condição como par identificador, âncora e valor racionais. |
| `symmath::parse_gaussian_term` (std::optional<std::pair<long long, GaussianValue>> · 2 param) | `src/numeric/roots.cpp:548` | 46 | `/**` Lê um termo (exponente ≤ 2, coeficiente em Q(i)) de um quadrático gaussiano. |
| `symmath::partial_sums_of` (std::vector<Rational> · 1 param) | `src/numeric/sum.cpp:121` | 9 | `/**` Calcula as somas parciais prefixo exatas dos termos medidos. |
| `symmath::point_feasible` (bool · 3 param) | `src/numeric/optimize.cpp:135` | 7 | ⚠️ **sem doc** |
| `symmath::poly_add_c` (std::vector<ContourGauss> · 2 param) | `src/numeric/integrate.cpp:1118` | 6 | ⚠️ **sem doc** |
| `symmath::poly_eval` (std::optional<ContourGauss> · 2 param) | `src/numeric/integrate.cpp:1142` | 5 | ⚠️ **sem doc** |
| `symmath::poly_mul_c` (std::vector<ContourGauss> · 2 param) | `src/numeric/integrate.cpp:1124` | 7 | ⚠️ **sem doc** |
| `symmath::poly_pow_c` (std::optional<std::vector<ContourGauss>> · 2 param) | `src/numeric/integrate.cpp:1131` | 11 | ⚠️ **sem doc** |
| `symmath::poly_trim` (void · 1 param) | `src/numeric/integrate.cpp:1115` | 3 | ⚠️ **sem doc** |
| `symmath::poly_value` (Rational · 2 param) | `src/numeric/roots.cpp:226` | 7 | `/**` Avalia um polinômio por Horner sobre o grau, tratando coeficientes ausentes como zero. |
| `symmath::pow2` (Integer · 1 param) | `src/numeric/transcendent.cpp:86` | 1 | `/**` Calcula 2 elevado a exponent como Integer. |
| `symmath::precision_capped` (bool · 1 param) | `src/numeric/integrate.cpp:94` | 3 | `/**` Verifica se a meta de precisão excede a precisão de trabalho da máquina. |
| `symmath::prepare_range` (PrepVerdict · 5 param) | `src/numeric/integrate.cpp:815` | 25 | `/**` Classifica uma faixa iterada como constante ou dependente. |
| `symmath::prepare_walk` (bool · 6 param) | `src/numeric/ode.cpp:423` | 31 | `/**` Prepara a marcha de integração a partir da âncora, do passo inicial e das opções. |
| `symmath::probe_side` (bool · 6 param) | `src/numeric/integrate.cpp:291` | 14 | `/**` Sonda o decaimento do peso eps·\|f\| ao longo da escada numa borda. |
| `symmath::push_back` (state.vars. · 1 param) | `src/numeric/optimize.cpp:308` | 1 | ⚠️ **sem doc** |
| `symmath::push_back` (state.step. · 1 param) | `src/numeric/optimize.cpp:310` | 1 | ⚠️ **sem doc** |
| `symmath::quadratic_complex_pair` (std::optional<std::pair<Rational, Rational>> · 1 param) | `src/numeric/roots.cpp:499` | 17 | `/**` Calcula o par complexo conjugado de uma quadrática quando a raiz do discriminante é racional. |
| `symmath::ratio` (Rational · 2 param) | `src/numeric/sum.cpp:96` | 3 | `/**` Calcula a razão a/b preservando o sinal. |
| `symmath::ratio_publication` (NSumResult · 5 param) | `src/numeric/sum.cpp:356` | 15 | `/**` Publica a rota de razão com cauda geométrica cotada. |
| `symmath::read_initial` (std::optional<InitialValues> · 2 param) | `src/numeric/ode.cpp:169` | 23 | `/**` Lê condições iniciais suficientes na mesma âncora racional, uma por componente. |
| `symmath::real_witness` (ComplexApproximation · 3 param) | `src/numeric/roots.cpp:55` | 5 | `/**` Monta uma testemunha real com parte imaginária exata zero. |
| `symmath::record_root` (void · 3 param) | `src/numeric/roots.cpp:439` | 5 | `/**` Registra uma raiz no estado da varredura, deduplicando a mesma célula. |
| `symmath::refine` (void · 7 param) | `src/numeric/integrate.cpp:197` | 34 | `/**` Refina um painel de Simpson adaptativo, aceitando-o ou subdividindo-o. |
| `symmath::resolution_floor` (Rational · 0 param) | `src/numeric/optimize.cpp:173` | 1 | `/**` Calcula a resolução mínima da busca de padrão. |
| `symmath::resolve_slot` (std::optional<std::pair<Rational, double>> · 4 param) | `src/numeric/integrate.cpp:962` | 8 | `/**` Resolve um slot de borda para valor racional e testemunha de digitalização. |
| `symmath::result_from_approximation` (NumericalResult · 3 param) | `src/numeric/result.cpp:130` | 8 | ↪ doc na declaração (header) |
| `symmath::result_from_n_integration` (NumericalResult · 1 param) | `src/numeric/result.cpp:84` | 11 | ↪ doc na declaração (header) |
| `symmath::result_from_n_sum` (NumericalResult · 1 param) | `src/numeric/result.cpp:106` | 15 | ↪ doc na declaração (header) |
| `symmath::result_from_optimization` (NumericalResult · 1 param) | `src/numeric/result.cpp:96` | 9 | ↪ doc na declaração (header) |
| `symmath::results_from_complex` (std::vector<NumericalResult> · 3 param) | `src/numeric/result.cpp:122` | 7 | ↪ doc na declaração (header) |
| `symmath::results_from_find_root` (std::vector<NumericalResult> · 1 param) | `src/numeric/result.cpp:57` | 13 | ↪ doc na declaração (header) |
| `symmath::results_from_roots` (std::vector<NumericalResult> · 1 param) | `src/numeric/result.cpp:71` | 10 | ↪ doc na declaração (header) |
| `symmath::rk4_stages` (RkStages · 6 param) | `src/numeric/ode.cpp:266` | 22 | `/**` Calcula os quatro estágios de RK4 do passo dado. |
| `symmath::rounded_double_from_positive_frac` (double · 1 param) | `src/numeric/transcendent.cpp:173` | 25 | `/**` Arredonda uma fração positiva para double por aritmética inteira, round-nearest. |
| `symmath::run_dimension` (std::optional<double> · 2 param) | `src/numeric/integrate.cpp:945` | 1 | ⚠️ **sem doc** |
| `symmath::run_dimension` (std::optional<double> · 2 param) | `src/numeric/integrate.cpp:975` | 40 | `/**` Executa a quadratura 1D de uma dimensão sobre as faixas já vinculadas. |
| `symmath::run_gauss_scan` (GaussScanOutcome · 4 param) | `src/numeric/roots.cpp:349` | 20 | `/**` Varre o reticulado gaussiano de passo 1/4 dentro da caixa de Cauchy. |
| `symmath::run_low_order` (OdeSolution · 5 param) | `src/numeric/ode.cpp:592` | 30 | `/**` Integra o sistema por um método explícito de baixa ordem com passo fixo aparado ao alvo. |
| `symmath::run_pattern_search` (PatternSearchOutcome · 4 param) | `src/numeric/optimize.cpp:296` | 4 | ⚠️ **sem doc** |
| `symmath::run_rk4` (OdeSolution · 4 param) | `src/numeric/ode.cpp:459` | 26 | `/**` Integra o sistema por RK4 clássico com passo fixo aparado ao alvo. |
| `symmath::run_scan` (ScanOutcome · 6 param) | `src/numeric/roots.cpp:474` | 20 | `/**` Varre sinais em grade racional de passo 1/4 dentro da caixa de Cauchy. |
| `symmath::sample_at` (std::optional<double> · 3 param) | `src/numeric/sum.cpp:390` | 6 | ⚠️ **sem doc** |
| `symmath::sample_point` (std::optional<double> · 1 param) | `src/numeric/integrate.cpp:920` | 19 | `/**` Amostra o integrando ou a caixa-preta no ponto completo da dimensão mais interna. |
| `symmath::sample_slopes` (std::optional<std::vector<double>> · 4 param) | `src/numeric/ode.cpp:225` | 19 | `/**` Amostra todas as retas g_i(x, estado) no nó dado. |
| `symmath::sample_window` (std::optional<std::vector<Rational>> · 5 param) | `src/numeric/sum.cpp:104` | 12 | `/**` Amostra termos exatos da janela inicial de aceleração. |
| `symmath::shows_growth` (bool · 1 param) | `src/numeric/sum.cpp:328` | 3 | `/**` Indica evidência medida de crescimento pela comparação do último termo com o primeiro. |
| `symmath::shrink_after_pole` (Advance · 2 param) | `src/numeric/ode.cpp:354` | 1 | ⚠️ **sem doc** |
| `symmath::single_unit_order` (std::optional<long long> · 1 param) | `src/numeric/ode.cpp:95` | 8 | `/**` Extrai a ordem única de um Derivative quando é inteira e cabe em long long. |
| `symmath::solve_unique_exact` (std::optional<std::vector<Rational>> · 2 param) | `src/numeric/optimize.cpp:441` | 33 | `//` Gauss–Jordan exato sobre Q: A (rows x cols) * mu = rhs, só com solução |
| `symmath::sqrt_floor_scaled` (std::optional<Rational> · 2 param) | `src/numeric/roots.cpp:647` | 6 | `/**` Maior racional m/S ≤ sqrt(r) (r ≥ 0), por raiz inteira de piso. |
| `symmath::start_scan_candidates` (std::vector<std::vector<Rational>> · 1 param) | `src/numeric/optimize.cpp:247` | 48 | ⚠️ **sem doc** |
| `symmath::state_plus` (std::vector<double> · 3 param) | `src/numeric/ode.cpp:249` | 7 | `/**` Aplica um fator escalar da reta ao estado componente a componente. |
| `symmath::status_to_halt` (Halt · 1 param) | `src/numeric/integrate.cpp:734` | 18 | `/**` Converte um NumericStatus em halt interno da integração. |
| `symmath::stiffness_diagnosis` (StiffnessDiagnosis · 2 param) | `src/numeric/ode_advanced.cpp:166` | 19 | ↪ doc na declaração (header) |
| `symmath::subst_points` (Expression · 3 param) | `src/numeric/optimize.cpp:60` | 9 | `/**` Substitui as variáveis pelo ponto racional dado na expressão. |
| `symmath::subst_symbol_state` (Expression · 4 param) | `src/numeric/ode.cpp:197` | 22 | `/**` Substitui estruturalmente a variável e os estados por valores racionais. |
| `symmath::sum_method_name` (const char* · 1 param) | `src/numeric/sum.cpp:40` | 10 | ↪ doc na declaração (header) |
| `symmath::sum_multiplicities` (long long · 1 param) | `src/numeric/roots.cpp:413` | 5 | `/**` Soma as multiplicidades registradas do resultado. |
| `symmath::sum_or_symbol_accelerated` (NSumResult · 6 param) | `src/numeric/sum.cpp:541` | 11 | `/**` Despacha entre acumulação finita e aceleração semi-infinita. |
| `symmath::sweep` (bool · 1 param) | `src/numeric/optimize.cpp:201` | 26 | `/**` Executa uma varredura coordenada completa, tentando passos em cada coordenada. |
| `symmath::sweep_coordinate` (CoordinateSweep · 4 param) | `src/numeric/roots.cpp:867` | 15 | `/**` Varre uma equação coordenada por varredura univariada com deflação. |
| `symmath::synth_divide` (std::optional<CoeffMap> · 2 param) | `src/numeric/roots.cpp:238` | 12 | `/**` Divide o polinômio por (x - r) por síntese de Ruffini. |
| `symmath::system_absence_reason` (std::optional<const char*> · 1 param) | `src/numeric/ode_advanced.cpp:82` | 5 | `/**` Devolve o motivo de ausência quando o sistema não está declarado. |
| `symmath::system_is_declared` (bool · 1 param) | `src/numeric/ode_advanced.cpp:64` | 3 | `/**` Verifica se o sistema de EDO está declarado com equações, unknowns e variável. |
| `symmath::trace_bisection` (void · 6 param) | `src/numeric/roots.cpp:106` | 8 | ⚠️ **sem doc** |
| `symmath::trace_bisection` (void · 6 param) | `src/numeric/roots.cpp:115` | 2 | ⚠️ **sem doc** |
| `symmath::trace_panel` (void · 7 param) | `src/numeric/integrate.cpp:175` | 12 | ⚠️ **sem doc** |
| `symmath::trace_panel` (void · 7 param) | `src/numeric/integrate.cpp:188` | 2 | ⚠️ **sem doc** |
| `symmath::transcendent_refusal_name` (const char* · 1 param) | `src/numeric/transcendent.cpp:29` | 7 | ↪ doc na declaração (header) |
| `symmath::transcendental_digits` (TranscendentDigits · 2 param) | `src/numeric/transcendent.cpp:201` | 63 | ↪ doc na declaração (header) |
| `symmath::trusted_value` (std::optional<Rational> · 1 param) | `src/numeric/value.cpp:72` | 4 | ↪ doc na declaração (header) |
| `symmath::try_candidate` (bool · 2 param) | `src/numeric/optimize.cpp:178` | 18 | `/**` Tenta um candidato completo: filtro de viabilidade primeiro (restrições), |
| `symmath::uncalled_sum` (NSumResult · 1 param) | `src/numeric/sum.cpp:202` | 6 | `/**` Monta um resultado de ausência com o status dado. |
| `symmath::univariate_view` (— · 2 param) | `src/numeric/roots.cpp:177` | 18 | ⚠️ **sem doc** |
| `symmath::validated_index_symbol_step` (std::optional<std::pair<Expression, Rational>> · 2 param) | `src/numeric/sum.cpp:256` | 7 | `/**` Valida índice símbolo e passo racional não zero. |
| `symmath::window_alternating_decreasing` (bool · 1 param) | `src/numeric/sum.cpp:135` | 15 | `/**` Verifica se a janela é estritamente alternante em sinal e decrescente em módulo. |
| `symmath::witness_result` (FindRootResult · 6 param) | `src/numeric/roots.cpp:65` | 10 | `/**` Monta um FindRootResult a partir de uma testemunha real. |
| `symmath::wynn_estimate` (std::optional<Rational> · 1 param) | `src/numeric/sum.cpp:172` | 24 | `/**` Estima a soma por extrapolação do algoritmo epsilon de Wynn sobre somas parciais exatas. |
