# Candidatos a duplicacao (revisar — nao e prova)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> O censo e sintatico: hash do corpo normalizado / esqueleto estrutural / nome / assinatura. Grupos podem ser overloads legitimos, wrappers ou portabilidade intencional. **Nada aqui foi removido nem unificado.**

## 1. Corpo identico normalizado (alta confianca)

Definicoes com >= 5 linhas e mesmo `body_hash` (comentarios e espacos removidos, literais preservados).

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
Nenhum grupo.
## 2. Mesmo esqueleto estrutural (media confianca)

Definicoes com >= 10 linhas e mesmo `structural_hash` (identificadores e literais substituidos por placeholders). Podem ser variacoes legitimas do mesmo padrao.

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::groebner_status_name` | `src/algebra/groebner.cpp:1067` | 12 | `const char* groebner_status_name(GroebnerStatus status) {` |
| `symmath::proof_origin_name` | `src/core/proof_origin.cpp:8` | 12 | `const char* proof_origin_name(ProofOrigin origin) {` |

| `symmath::groebner_verification_name` | `src/algebra/groebner.cpp:1485` | 16 | `const char* groebner_verification_name(GroebnerVerification verdict) {` |
| `integration_refusal_name` | `src/calculus/integrate.cpp:3488` | 27 | `const char* integration_refusal_name(IntegrationRefusal cause) {` |
| `symmath::node_family_name` | `src/core/node/node_identity.cpp:59` | 16 | `const char* node_family_name(NodeFamily family) {` |

| `symmath::continuity_class_name` | `src/calculus/continuity.cpp:43` | 11 | `const char* continuity_class_name(ContinuityClass kind) {` |
| `symmath::critical_point_class_name` | `src/calculus/vector_ops.cpp:392` | 11 | `const char* critical_point_class_name(CriticalPointClass klass) {` |
| `symmath::definiteness_name` | `src/calculus/vector_ops.cpp:567` | 11 | `const char* definiteness_name(Definiteness kind) {` |
| `symmath::numeric_warning_name` | `src/numeric/value.cpp:40` | 11 | `const char* numeric_warning_name(NumericWarning warning) {` |
| `symmath::recurrence_verdict_name` | `src/solver/recurrence.cpp:36` | 11 | `const char* recurrence_verdict_name(RecurrenceVerdict verdict) {` |

| `integration_status_name` | `src/calculus/integrate.cpp:3533` | 13 | `const char* integration_status_name(IntegrationStatus status) {` |
| `convergence_test_name` | `src/calculus/sum_product.cpp:2047` | 13 | `const char* convergence_test_name(ConvergenceTest test) {` |
| `symmath::property_name` | `src/core/assumptions.cpp:730` | 13 | `const char* property_name(Property prop) {` |
| `symmath::stop_reason_name` | `src/engine/rules.cpp:617` | 13 | `const char* stop_reason_name(StopReason reason) {` |
| `symmath::numeric_status_name` | `src/numeric/value.cpp:26` | 13 | `const char* numeric_status_name(NumericStatus status) {` |

| `PoleWalkBudget::laplace_refusal_name` | `src/calculus/integrate.cpp:5987` | 15 | `const char* laplace_refusal_name(LaplaceRefusal refusal) {` |
| `symmath::attribute_name` | `src/core/attributes.cpp:8` | 15 | `const char* attribute_name(Attribute attribute) {` |
| `symmath::numv_refusal_name` | `src/numeric/transcendent.cpp:267` | 15 | `const char* numv_refusal_name(NumvRefusal refusal) {` |

| `symmath::direction_kind_name` | `src/calculus/limit.cpp:145` | 10 | `const char* direction_kind_name(DirectionKind kind) {` |
| `symmath::horizontal_asymptote_case_name` | `src/calculus/rational_shape.cpp:40` | 10 | `const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k) {` |
| `symmath::real_root_completeness_name` | `src/calculus/rational_shape.cpp:51` | 10 | `const char* real_root_completeness_name(RealRootCompleteness k) {` |
| `symmath::node_category_name` | `src/core/expression.cpp:118` | 10 | `const char* node_category_name(NodeCategory category) {` |
| `symmath::limit_exceeded_name` | `src/engine/limits.cpp:14` | 10 | `const char* limit_exceeded_name(LimitExceeded reason) {` |
| `symmath::sum_method_name` | `src/numeric/sum.cpp:40` | 10 | `const char* sum_method_name(SumMethod method) {` |

| `symmath::limit_detail::eval_add` | `src/calculus/limit_detail.cpp:73` | 11 | `EvVal eval_add(const std::vector<Expression>& terms, const Expression& var, const Rational& target) {` |
| `symmath::limit_detail::eval_mul` | `src/calculus/limit_detail.cpp:92` | 11 | `EvVal eval_mul(const std::vector<Expression>& factors, const Expression& var, const Rational& target) {` |

| `symmath::sum_node` | `src/calculus/sum_product.cpp:1081` | 10 | `Result<Expression> sum_node(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `symmath::product_node` | `src/calculus/sum_product.cpp:1092` | 10 | `Result<Expression> product_node(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |

| `symmath::injective` | `src/core/assumptions.cpp:806` | 11 | `Result<Assumption> injective(const Expression& f, const Expression& domain) {` |
| `symmath::function_of` | `src/core/assumptions.cpp:856` | 11 | `Result<Assumption> function_of(const Expression& f, const Expression& variable) {` |

| `symmath::relation_reverse` | `src/inequalities/inequality.cpp:57` | 12 | `Relation relation_reverse(Relation relation) {` |
| `symmath::relation_negate` | `src/inequalities/inequality.cpp:70` | 11 | `Relation relation_negate(Relation relation) {` |

| `symmath::vector_add` | `src/linalg/vector_geometry.cpp:424` | 11 | `Result<Vector> vector_add(const Vector& a, const Vector& b) {` |
| `symmath::vector_sub` | `src/linalg/vector_geometry.cpp:436` | 11 | `Result<Vector> vector_sub(const Vector& a, const Vector& b) {` |

| `symmath::ode_method_name` | `src/numeric/ode.cpp:61` | 17 | `const char* ode_method_name(OdeMethod method) {` |
| `symmath::ode_solution_method_name` | `src/solver/ode_families.cpp:56` | 17 | `const char* ode_solution_method_name(OdeSolutionMethod method) {` |

| `symmath::airy_token` | `src/solver/ode_special.cpp:101` | 17 | `std::string_view airy_token(SpecialFunction kind) {` |
| `symmath::airy_prime_token` | `src/solver/ode_special.cpp:124` | 17 | `std::string_view airy_prime_token(SpecialFunction kind) {` |

## 3. Mesma assinatura em arquivos diferentes (baixa confianca)

Definicoes distintas (qualified_name diferente, >= 3 linhas) com mesmo tipo de retorno, nome e aridade em arquivos diferentes. Revisar se e alias, overload distribuido ou copia.

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::DerivativeVectorResult::complete` | `include/symmath/calculus/differentiate.hpp:129` | 3 | `SYMMATH_API bool complete() const {` |
| `LimitVectorResult::complete` | `include/symmath/calculus/limit.hpp:170` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::GradientResult::complete` | `include/symmath/calculus/vector_ops.hpp:79` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::JacobianResult::complete` | `include/symmath/calculus/vector_ops.hpp:116` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::ChangeOfVariables2dResult::complete` | `include/symmath/calculus/vector_ops.hpp:359` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::JacobianOutcome::complete` | `include/symmath/numeric/ode_advanced.hpp:211` | 3 | `SYMMATH_API bool complete() const {` |

| `symmath::integrate` | `include/symmath/calculus/integrate.hpp:241` | 3 | `SYMMATH_API IntegrationResult integrate(const Expression& expression, const Expression& variable, const Assumptions& assumptions = {}, const IntegrateOptions& options = {});` |
| `integrate` | `src/calculus/integrate.cpp:3585` | 4 | `IntegrationResult integrate(const Expression& expression, const Expression& variable, const Assumptions& assumptions, const IntegrateOptions& options) {` |

| `symmath::integrate_definite` | `include/symmath/calculus/integrate.hpp:260` | 3 | `SYMMATH_API IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range, const Assumptions& assumptions = {}, const IntegrateOptions& options = {});` |
| `PoleWalkBudget::integrate_definite` | `src/calculus/integrate.cpp:5450` | 5 | `IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range, const Assumptions& assumptions, const IntegrateOptions& options) {` |

| `symmath::integrate_iterated` | `include/symmath/calculus/integrate.hpp:281` | 4 | `SYMMATH_API IntegrationResult integrate_iterated(const Expression& expression, const std::vector<IteratedRange>& ranges, const Assumptions& assumptions = {}, const IntegrateOptions& options = {});` |
| `PoleWalkBudget::integrate_iterated` | `src/calculus/integrate.cpp:5706` | 6 | `IntegrationResult integrate_iterated(const Expression& expression, const std::vector<IteratedRange>& ranges, const Assumptions& assumptions, const IntegrateOptions& options) {` |

| `symmath::laplace_transform` | `include/symmath/calculus/integrate.hpp:325` | 3 | `SYMMATH_API LaplaceResult laplace_transform(const Expression& expression, const Expression& variable, const Expression& transform_variable = symbol(""), const Assumptions& assumptions = {});` |
| `PoleWalkBudget::laplace_transform` | `src/calculus/integrate.cpp:6003` | 55 | `LaplaceResult laplace_transform(const Expression& expression, const Expression& variable, const Expression& transform_variable, const Assumptions& assumptions) {` |

| `limit_nested` | `include/symmath/calculus/limit.hpp:136` | 3 | `SYMMATH_API LimitResult limit_nested(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions& assumptions = {}, const LimitOptions& options = {});` |
| `symmath::limit_nested` | `src/calculus/limit.cpp:234` | 14 | `LimitResult limit_nested(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions&, const LimitOptions& options) {` |

| `limit_multivariate` | `include/symmath/calculus/limit.hpp:144` | 4 | `SYMMATH_API LimitResult limit_multivariate(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions& assumptions = {}, const LimitOptions& options = {});` |
| `symmath::limit_multivariate` | `src/calculus/limit.cpp:249` | 8 | `LimitResult limit_multivariate(const Expression&, const std::vector<LimitPoint>&, const Assumptions&, const LimitOptions&) {` |

| `limit_vector` | `include/symmath/calculus/limit.hpp:181` | 4 | `SYMMATH_API LimitVectorResult limit_vector(const Expression& vector_expression, const LimitPoint& point, const Assumptions& assumptions = {}, const LimitOptions& options = {});` |
| `symmath::limit_vector` | `src/calculus/limit.cpp:263` | 18 | `LimitVectorResult limit_vector(const Expression& vector_expression, const LimitPoint& point, const Assumptions& assumptions, const LimitOptions& options) {` |

| `symmath::convergence_analysis` | `include/symmath/calculus/sum_product.hpp:315` | 4 | `SYMMATH_API ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index, const Expression& lower = number(1), const Expression& upper = positive_infinity(), const Assumptions& hypotheses = {});` |
| `convergence_analysis` | `src/calculus/sum_product.cpp:1930` | 106 | `ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper, const Assumptions& hypotheses) {` |

| `symmath::operator==` | `include/symmath/core/expression.hpp:406` | 4 | `bool operator==(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {` |
| `symmath::PowerPair::operator==` | `src/calculus/series.cpp:113` | 3 | `friend bool operator==(const PowerPair& left, const PowerPair& right) {` |
| `symmath::operator==` | `src/core/gaussian_value.cpp:16` | 3 | `bool operator==(const GaussianValue& left, const GaussianValue& right) {` |
| `symmath::operator==` | `src/core/identifier.cpp:42` | 4 | `SYMMATH_API bool operator==(const Identifier& a, const Identifier& b) {` |
| `symmath::operator==` | `src/core/rational_value.cpp:31` | 3 | `bool operator==(const Rational& a, const Rational& b) {` |
| `symmath::operator==` | `src/inequalities/inequality.cpp:183` | 3 | `bool operator==(const InequalityConstraint& a, const InequalityConstraint& b) {` |
| `symmath::flat_ordered_map::operator==` | `src/internal/canon_flat_map.hpp:344` | 3 | `friend bool operator==(const flat_ordered_map& left, const flat_ordered_map& right) {` |
| `symmath::operator==` | `src/internal/poly_canon.cpp:1705` | 6 | `bool operator==(const MonoKey& left, const MonoKey& right) {` |

| `symmath::operator!=` | `include/symmath/core/expression.hpp:416` | 4 | `bool operator!=(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {` |
| `symmath::operator!=` | `src/inequalities/inequality.cpp:187` | 3 | `bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b) {` |
| `symmath::flat_ordered_map::operator!=` | `src/internal/canon_flat_map.hpp:351` | 3 | `friend bool operator!=(const flat_ordered_map& left, const flat_ordered_map& right) {` |

| `symmath::NIntegrationResult::converged` | `include/symmath/numeric/integrate.hpp:46` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::OdeSolution::converged` | `include/symmath/numeric/ode.hpp:118` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::OptimizationResult::converged` | `include/symmath/numeric/optimize.hpp:68` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::NumericalResult::converged` | `include/symmath/numeric/result.hpp:71` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::RootsResult::converged` | `include/symmath/numeric/roots.hpp:50` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::FindRootResult::converged` | `include/symmath/numeric/roots.hpp:79` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::NSumResult::converged` | `include/symmath/numeric/sum.hpp:49` | 3 | `SYMMATH_API bool converged() const {` |

| `symmath::find_minimum` | `include/symmath/numeric/optimize.hpp:90` | 4 | `SYMMATH_API OptimizationResult find_minimum(const Expression& objective, const std::vector<StartPoint>& starts, const std::vector<Expression>& constraints = {}, const NumericOptions& options = {});` |
| `find_minimum` | `src/numeric/optimize.cpp:531` | 20 | `OptimizationResult find_minimum(const Expression& objective, const std::vector<StartPoint>& starts, const std::vector<Expression>& constraints, const NumericOptions& options) {` |

| `symmath::n_minimize` | `include/symmath/numeric/optimize.hpp:103` | 4 | `SYMMATH_API OptimizationResult n_minimize(const Expression& objective, const std::vector<Expression>& variables, const std::vector<Expression>& constraints = {}, const NumericOptions& options = {});` |
| `n_minimize` | `src/numeric/optimize.cpp:562` | 5 | `OptimizationResult n_minimize(const Expression& objective, const std::vector<Expression>& variables, const std::vector<Expression>& constraints, const NumericOptions& options) {` |

| `symmath::find_maximum` | `include/symmath/numeric/optimize.hpp:114` | 4 | `SYMMATH_API OptimizationResult find_maximum(const Expression& objective, const std::vector<StartPoint>& starts, const std::vector<Expression>& constraints = {}, const NumericOptions& options = {});` |
| `find_maximum` | `src/numeric/optimize.cpp:600` | 5 | `OptimizationResult find_maximum(const Expression& objective, const std::vector<StartPoint>& starts, const std::vector<Expression>& constraints, const NumericOptions& options) {` |

| `symmath::n_maximize` | `include/symmath/numeric/optimize.hpp:125` | 4 | `SYMMATH_API OptimizationResult n_maximize(const Expression& objective, const std::vector<Expression>& variables, const std::vector<Expression>& constraints = {}, const NumericOptions& options = {});` |
| `n_maximize` | `src/numeric/optimize.cpp:606` | 5 | `OptimizationResult n_maximize(const Expression& objective, const std::vector<Expression>& variables, const std::vector<Expression>& constraints, const NumericOptions& options) {` |

| `symmath::calc_detail::scale_by` | `src/algebra/arith_fold.cpp:994` | 6 | `Expression scale_by(const Expression& coeff, const Expression& body) {` |
| `symmath::solver_detail::scale_by` | `src/solver/cardano_detail.cpp:115` | 4 | `Expression scale_by(const Expression& coeff, const Expression& factor) {` |

| `symmath::ef::rebuild` | `src/algebra/expand_factor_detail.cpp:740` | 6 | `Expression rebuild(const CanonPoly& poly, const CanonAtoms& atoms) {` |
| `symmath::rebuild` | `src/core/nodes.cpp:67` | 5 | `Expression rebuild(NodeIdentity head, const std::vector<Expression>& arguments) {` |

| `symmath::calc_integ::division_step` | `src/calculus/integ_detail.cpp:2128` | 15 | `bool division_step(ExprPoly& remainder, ExprPoly& quotient, const ExprPoly& denominator, long long den_degree) {` |
| `symmath::division_step` | `src/internal/poly_canon.cpp:1080` | 14 | `bool division_step(CanonPoly& quotient, CanonPoly& remainder, const CanonPoly& denominator, CanonBudget& budget) {` |

| `symmath::rational_to_double` | `src/calculus/vector_ops.cpp:1437` | 6 | `std::optional<double> rational_to_double(const Rational& value) {` |
| `symmath::num_detail::rational_to_double` | `src/numeric/num_detail.cpp:1375` | 7 | `std::optional<double> rational_to_double(const Rational& value) {` |

| `SymbolAttributes::has` | `src/core/attributes.cpp:24` | 3 | `bool SymbolAttributes::has(Attribute attribute) const {` |
| `MatchResult::has` | `src/engine/patterns.cpp:525` | 6 | `bool MatchResult::has(const Identifier& name) const {` |

| `symmath::free_symbols_of` | `src/core/free_symbols.cpp:10` | 3 | `std::vector<Identifier> free_symbols_of(const Expression& expression) {` |
| `symmath::internal::free_symbols_of` | `src/internal/free_symbols.hpp:162` | 5 | `inline std::vector<Identifier> free_symbols_of(const Expression& expression) {` |

| `symmath::operator<` | `src/core/identifier.cpp:49` | 6 | `SYMMATH_API bool operator<(const Identifier& a, const Identifier& b) {` |
| `symmath::operator<` | `src/core/rational_value.cpp:37` | 3 | `bool operator<(const Rational& a, const Rational& b) {` |
| `symmath::flat_ordered_map::operator<` | `src/internal/canon_flat_map.hpp:358` | 9 | `friend bool operator<(const flat_ordered_map& left, const flat_ordered_map& right) {` |
| `symmath::operator<` | `src/internal/poly_canon.cpp:1690` | 10 | `bool operator<(const MonoKey& left, const MonoKey& right) {` |

| `symmath::detail::exact_sqrt` | `src/internal/sqrt_detail.cpp:31` | 8 | `std::optional<Rational> exact_sqrt(const Rational& value) {` |
| `symmath::solver_detail::exact_sqrt` | `src/solver/solve_detail.cpp:1033` | 3 | `std::optional<Rational> exact_sqrt(const Rational& value) {` |

| `symmath::collect_mul_factors` | `src/solver/ode_exact.cpp:3209` | 10 | `void collect_mul_factors(const Expression& node, std::vector<Expression>& out) {` |
| `symmath::solver_detail::SymbolicLinear::collect_mul_factors` | `src/solver/trig_solve.cpp:746` | 9 | `void collect_mul_factors(const Expression& node, std::vector<Expression>& out) {` |
