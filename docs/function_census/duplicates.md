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
| `symmath::groebner_status_name` | `src/algebra/groebner.cpp:1023` | 12 | `const char* groebner_status_name(GroebnerStatus status) {` |
| `symmath::proof_origin_name` | `src/core/proof_origin.cpp:8` | 12 | `const char* proof_origin_name(ProofOrigin origin) {` |

| `symmath::groebner_verification_name` | `src/algebra/groebner.cpp:1453` | 16 | `const char* groebner_verification_name(GroebnerVerification verdict) {` |
| `integration_refusal_name` | `src/calculus/integrate.cpp:2949` | 27 | `const char* integration_refusal_name(IntegrationRefusal cause) {` |

| `symmath::algebra_detail::add_terms` | `src/algebra/simplify_detail.cpp:65` | 11 | `std::optional<RatFn> add_terms(const std::vector<Expression>& terms, const Assumptions& assumptions, CanonBudget& budget) {` |
| `symmath::algebra_detail::mul_factors` | `src/algebra/simplify_detail.cpp:84` | 11 | `std::optional<RatFn> mul_factors(const std::vector<Expression>& factors, const Assumptions& assumptions, CanonBudget& budget) {` |

| `symmath::expand_tree` | `src/algebra/trigonometric.cpp:197` | 14 | `Expression expand_tree(const Expression& expr) {` |
| `symmath::to_exp_tree` | `src/algebra/trigonometric.cpp:517` | 14 | `Expression to_exp_tree(const Expression& expr) {` |

| `symmath::continuity_class_name` | `src/calculus/continuity.cpp:35` | 11 | `const char* continuity_class_name(ContinuityClass kind) {` |
| `symmath::critical_point_class_name` | `src/calculus/vector_ops.cpp:388` | 11 | `const char* critical_point_class_name(CriticalPointClass klass) {` |
| `symmath::numeric_warning_name` | `src/numeric/value.cpp:40` | 11 | `const char* numeric_warning_name(NumericWarning warning) {` |
| `symmath::recurrence_verdict_name` | `src/solver/recurrence.cpp:34` | 11 | `const char* recurrence_verdict_name(RecurrenceVerdict verdict) {` |

| `integration_status_name` | `src/calculus/integrate.cpp:2994` | 13 | `const char* integration_status_name(IntegrationStatus status) {` |
| `convergence_test_name` | `src/calculus/sum_product.cpp:1753` | 13 | `const char* convergence_test_name(ConvergenceTest test) {` |
| `symmath::stop_reason_name` | `src/engine/rules.cpp:540` | 13 | `const char* stop_reason_name(StopReason reason) {` |
| `symmath::ode_method_name` | `src/numeric/ode.cpp:61` | 13 | `const char* ode_method_name(OdeMethod method) {` |
| `symmath::numeric_status_name` | `src/numeric/value.cpp:26` | 13 | `const char* numeric_status_name(NumericStatus status) {` |

| `symmath::direction_kind_name` | `src/calculus/limit.cpp:144` | 10 | `const char* direction_kind_name(DirectionKind kind) {` |
| `symmath::horizontal_asymptote_case_name` | `src/calculus/rational_shape.cpp:40` | 10 | `const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k) {` |
| `symmath::real_root_completeness_name` | `src/calculus/rational_shape.cpp:51` | 10 | `const char* real_root_completeness_name(RealRootCompleteness k) {` |
| `symmath::node_category_name` | `src/core/expression.cpp:73` | 10 | `const char* node_category_name(NodeCategory category) {` |
| `symmath::limit_exceeded_name` | `src/engine/limits.cpp:14` | 10 | `const char* limit_exceeded_name(LimitExceeded reason) {` |
| `symmath::sum_method_name` | `src/numeric/sum.cpp:35` | 10 | `const char* sum_method_name(SumMethod method) {` |

| `symmath::limit_detail::eval_add` | `src/calculus/limit_detail.cpp:72` | 11 | `EvVal eval_add(const std::vector<Expression>& terms, const Expression& var, const Rational& target) {` |
| `symmath::limit_detail::eval_mul` | `src/calculus/limit_detail.cpp:91` | 11 | `EvVal eval_mul(const std::vector<Expression>& factors, const Expression& var, const Rational& target) {` |

| `symmath::injective` | `src/core/assumptions.cpp:219` | 11 | `Result<Assumption> injective(const Expression& f, const Expression& domain) {` |
| `symmath::function_of` | `src/core/assumptions.cpp:269` | 11 | `Result<Assumption> function_of(const Expression& f, const Expression& variable) {` |

| `symmath::attribute_name` | `src/core/attributes.cpp:8` | 15 | `const char* attribute_name(Attribute attribute) {` |
| `symmath::numv_refusal_name` | `src/numeric/transcendent.cpp:267` | 15 | `const char* numv_refusal_name(NumvRefusal refusal) {` |

| `symmath::node_type_name` | `src/core/expression.cpp:31` | 23 | `const char* node_type_name(NodeType type) {` |
| `symmath::ode_class_name` | `src/solver/ode_exact.cpp:45` | 23 | `const char* ode_class_name(OdeClass kind) {` |

| `symmath::relation_reverse` | `src/inequalities/inequality.cpp:60` | 12 | `Relation relation_reverse(Relation relation) {` |
| `symmath::relation_negate` | `src/inequalities/inequality.cpp:73` | 11 | `Relation relation_negate(Relation relation) {` |

| `symmath::vector_add` | `src/linalg/vector_geometry.cpp:373` | 11 | `Result<Vector> vector_add(const Vector& a, const Vector& b) {` |
| `symmath::vector_sub` | `src/linalg/vector_geometry.cpp:385` | 11 | `Result<Vector> vector_sub(const Vector& a, const Vector& b) {` |

| `symmath::airy_token` | `src/solver/ode_special.cpp:98` | 17 | `std::string_view airy_token(SpecialFunction kind) {` |
| `symmath::airy_prime_token` | `src/solver/ode_special.cpp:121` | 17 | `std::string_view airy_prime_token(SpecialFunction kind) {` |

## 3. Mesma assinatura em arquivos diferentes (baixa confianca)

Definicoes distintas (qualified_name diferente, >= 3 linhas) com mesmo tipo de retorno, nome e aridade em arquivos diferentes. Revisar se e alias, overload distribuido ou copia.

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::DerivativeVectorResult::complete` | `include/symmath/calculus/differentiate.hpp:129` | 3 | `SYMMATH_API bool complete() const {` |
| `LimitVectorResult::complete` | `include/symmath/calculus/limit.hpp:155` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::GradientResult::complete` | `include/symmath/calculus/vector_ops.hpp:78` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::JacobianResult::complete` | `include/symmath/calculus/vector_ops.hpp:115` | 3 | `SYMMATH_API bool complete() const {` |
| `symmath::JacobianOutcome::complete` | `include/symmath/numeric/ode_advanced.hpp:211` | 3 | `SYMMATH_API bool complete() const {` |

| `symmath::integrate` | `include/symmath/calculus/integrate.hpp:236` | 3 | `SYMMATH_API IntegrationResult integrate(const Expression& expression, const Expression& variable, const Assumptions& assumptions = {}, const IntegrateOptions& options = {});` |
| `integrate` | `src/calculus/integrate.cpp:3008` | 34 | `IntegrationResult integrate(const Expression& expression, const Expression& variable, const Assumptions& assumptions, const IntegrateOptions& options) {` |

| `symmath::integrate_definite` | `include/symmath/calculus/integrate.hpp:255` | 3 | `SYMMATH_API IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range, const Assumptions& assumptions = {}, const IntegrateOptions& options = {});` |
| `PoleWalkBudget::integrate_definite` | `src/calculus/integrate.cpp:4308` | 170 | `IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range, const Assumptions& assumptions, const IntegrateOptions& options) {` |

| `symmath::integrate_iterated` | `include/symmath/calculus/integrate.hpp:266` | 4 | `SYMMATH_API IntegrationResult integrate_iterated(const Expression& expression, const std::vector<IteratedRange>& ranges, const Assumptions& assumptions = {}, const IntegrateOptions& options = {});` |
| `PoleWalkBudget::integrate_iterated` | `src/calculus/integrate.cpp:4680` | 48 | `IntegrationResult integrate_iterated(const Expression& expression, const std::vector<IteratedRange>& ranges, const Assumptions& assumptions, const IntegrateOptions& options) {` |

| `limit_nested` | `include/symmath/calculus/limit.hpp:121` | 3 | `SYMMATH_API LimitResult limit_nested(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions& assumptions = {}, const LimitOptions& options = {});` |
| `symmath::limit_nested` | `src/calculus/limit.cpp:230` | 14 | `LimitResult limit_nested(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions&, const LimitOptions& options) {` |

| `limit_multivariate` | `include/symmath/calculus/limit.hpp:129` | 4 | `SYMMATH_API LimitResult limit_multivariate(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions& assumptions = {}, const LimitOptions& options = {});` |
| `symmath::limit_multivariate` | `src/calculus/limit.cpp:245` | 8 | `LimitResult limit_multivariate(const Expression&, const std::vector<LimitPoint>&, const Assumptions&, const LimitOptions&) {` |

| `limit_vector` | `include/symmath/calculus/limit.hpp:166` | 4 | `SYMMATH_API LimitVectorResult limit_vector(const Expression& vector_expression, const LimitPoint& point, const Assumptions& assumptions = {}, const LimitOptions& options = {});` |
| `symmath::limit_vector` | `src/calculus/limit.cpp:259` | 18 | `LimitVectorResult limit_vector(const Expression& vector_expression, const LimitPoint& point, const Assumptions& assumptions, const LimitOptions& options) {` |

| `symmath::convergence_analysis` | `include/symmath/calculus/sum_product.hpp:246` | 4 | `SYMMATH_API ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index, const Expression& lower = number(1), const Expression& upper = positive_infinity(), const Assumptions& hypotheses = {});` |
| `convergence_analysis` | `src/calculus/sum_product.cpp:1636` | 106 | `ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper, const Assumptions& hypotheses) {` |

| `symmath::operator==` | `include/symmath/core/expression.hpp:388` | 4 | `bool operator==(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {` |
| `symmath::PowerPair::operator==` | `src/calculus/series.cpp:112` | 3 | `friend bool operator==(const PowerPair& left, const PowerPair& right) {` |
| `symmath::operator==` | `src/core/gaussian_value.cpp:16` | 3 | `bool operator==(const GaussianValue& left, const GaussianValue& right) {` |
| `symmath::operator==` | `src/core/identifier.cpp:42` | 4 | `SYMMATH_API bool operator==(const Identifier& a, const Identifier& b) {` |
| `symmath::operator==` | `src/core/rational_value.cpp:29` | 3 | `bool operator==(const Rational& a, const Rational& b) {` |
| `symmath::operator==` | `src/inequalities/inequality.cpp:167` | 3 | `bool operator==(const InequalityConstraint& a, const InequalityConstraint& b) {` |
| `symmath::flat_ordered_map::operator==` | `src/internal/canon_flat_map.hpp:344` | 3 | `friend bool operator==(const flat_ordered_map& left, const flat_ordered_map& right) {` |
| `symmath::operator==` | `src/internal/poly_canon.cpp:1512` | 6 | `bool operator==(const MonoKey& left, const MonoKey& right) {` |

| `symmath::operator!=` | `include/symmath/core/expression.hpp:398` | 4 | `bool operator!=(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {` |
| `symmath::operator!=` | `src/inequalities/inequality.cpp:171` | 3 | `bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b) {` |
| `symmath::flat_ordered_map::operator!=` | `src/internal/canon_flat_map.hpp:351` | 3 | `friend bool operator!=(const flat_ordered_map& left, const flat_ordered_map& right) {` |

| `symmath::NIntegrationResult::converged` | `include/symmath/numeric/integrate.hpp:46` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::OdeSolution::converged` | `include/symmath/numeric/ode.hpp:112` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::OptimizationResult::converged` | `include/symmath/numeric/optimize.hpp:43` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::NumericalResult::converged` | `include/symmath/numeric/result.hpp:71` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::RootsResult::converged` | `include/symmath/numeric/roots.hpp:50` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::FindRootResult::converged` | `include/symmath/numeric/roots.hpp:79` | 3 | `SYMMATH_API bool converged() const {` |
| `symmath::NSumResult::converged` | `include/symmath/numeric/sum.hpp:46` | 3 | `SYMMATH_API bool converged() const {` |

| `symmath::calc_detail::scale_by` | `src/algebra/arith_fold.cpp:908` | 6 | `Expression scale_by(const Expression& coeff, const Expression& body) {` |
| `symmath::solver_detail::scale_by` | `src/solver/cardano_detail.cpp:115` | 4 | `Expression scale_by(const Expression& coeff, const Expression& factor) {` |

| `symmath::ef::rebuild` | `src/algebra/expand_factor_detail.cpp:737` | 6 | `Expression rebuild(const CanonPoly& poly, const CanonAtoms& atoms) {` |
| `symmath::rebuild` | `src/core/nodes.cpp:64` | 5 | `Expression rebuild(NodeType head, const std::vector<Expression>& arguments) {` |

| `symmath::calc_integ::division_step` | `src/calculus/integ_detail.cpp:2004` | 15 | `bool division_step(ExprPoly& remainder, ExprPoly& quotient, const ExprPoly& denominator, long long den_degree) {` |
| `symmath::division_step` | `src/internal/poly_canon.cpp:955` | 14 | `bool division_step(CanonPoly& quotient, CanonPoly& remainder, const CanonPoly& denominator, CanonBudget& budget) {` |

| `SymbolAttributes::has` | `src/core/attributes.cpp:24` | 3 | `bool SymbolAttributes::has(Attribute attribute) const {` |
| `MatchResult::has` | `src/engine/patterns.cpp:516` | 6 | `bool MatchResult::has(const Identifier& name) const {` |

| `symmath::operator<` | `src/core/identifier.cpp:49` | 6 | `SYMMATH_API bool operator<(const Identifier& a, const Identifier& b) {` |
| `symmath::operator<` | `src/core/rational_value.cpp:35` | 3 | `bool operator<(const Rational& a, const Rational& b) {` |
| `symmath::flat_ordered_map::operator<` | `src/internal/canon_flat_map.hpp:358` | 9 | `friend bool operator<(const flat_ordered_map& left, const flat_ordered_map& right) {` |
| `symmath::operator<` | `src/internal/poly_canon.cpp:1497` | 10 | `bool operator<(const MonoKey& left, const MonoKey& right) {` |

| `symmath::detail::exact_sqrt` | `src/internal/sqrt_detail.cpp:31` | 8 | `std::optional<Rational> exact_sqrt(const Rational& value) {` |
| `symmath::solver_detail::exact_sqrt` | `src/solver/solve_detail.cpp:1032` | 3 | `std::optional<Rational> exact_sqrt(const Rational& value) {` |
