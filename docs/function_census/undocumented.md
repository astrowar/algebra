# Funcoes sem `///` (censo automatico)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> Lista todas as funcoes (declaracoes e definicoes) sem comentario `///`/`//!` adjacente. `//` em prosa conta como `doc_kind: prose` e aparece marcado.

## algebra (7)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::expand_power_base` | `src/algebra/expand.cpp:97` | 27 | `std::optional<Expression> expand_power_base(const Expression& base, const Expression& exponent, const Assumptions& assumptions) {` |
| `symmath::expand` | `src/algebra/expand.cpp:558` | 24 | `Expression expand(const Expression& expression, const Assumptions& assumptions) {` |
| `symmath::rat_divrem` | `src/algebra/polynomial.cpp:1027` | 22 | `rat_divrem(const std::vector<Rational>& numerator, const std::vector<Rational>& denominator) {` |
| `symmath::squarefree_classes` | `src/algebra/polynomial.cpp:1277` | 27 | `squarefree_classes(const std::vector<Rational>& primitive) {` |
| `symmath::replace_deep` | `src/algebra/structural.cpp:102` | 102 | `Expression replace_deep(const Expression& expression, const std::vector<Replacement>& replacements) {` |
| `symmath::replace_children` | `src/algebra/structural.cpp:264` | 18 | `Expression replace_children(const Expression& expression, const std::vector<Replacement>& replacements) {` |
| `symmath::substitute` | `src/algebra/structural.cpp:525` | 4 | `Expression substitute(const Expression& expression, FnKind from, FnKind to) {` |

## calculus (201)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::calc_detail::confirms_antiderivative` | `src/calculus/calc_detail.cpp:244` | 34 | `bool confirms_antiderivative(const Expression& integrand, const Expression& primitive, const Expression& var) {` |
| `symmath::calc_detail::affine_shape` | `src/calculus/calc_detail.cpp:279` | 29 | `std::optional<AffineShape> affine_shape(const Expression& expr, const Expression& var) {` |
| `symmath::calc_detail::is_closed_form` | `src/calculus/calc_detail.cpp:348` | 1 | `bool is_closed_form(const Expression& value) { return closed_form_node(value); }` |
| `symmath::continuity_class_name` | `src/calculus/continuity.cpp:43` | 11 | `const char* continuity_class_name(ContinuityClass kind) {` |
| `symmath::classify_from_sides` | `src/calculus/continuity.cpp:55` | 22 | `ContinuityClass classify_from_sides(const Expression& from_below_value, const Expression& from_above_value, const Expression& value_at_point) {` |
| `symmath::classify_continuity_at` | `src/calculus/continuity.cpp:78` | 41 | `ContinuityReport classify_continuity_at(const Expression& f, const Expression& variable, const Expression& point) {` |
| `symmath::contains_log_node` | `src/calculus/continuity.cpp:197` | 9 | `bool contains_log_node(const Expression& expression) {` |
| `symmath::residue` | `src/calculus/continuity.cpp:208` | 59 | `ResidueResult residue(const Expression& f, const Expression& variable, const Expression& point) {` |
| `symmath::diff_core` | `src/calculus/diff_detail.cpp:558` | 42 | `std::optional<Expression> diff_core(const Expression& expression, const Expression& variable, const Assumptions& assumptions) {` |
| `symmath::classify_component_block` | `src/calculus/diff_detail.cpp:742` | 4 | `ComponentBlockCause classify_component_block(const Expression& expression, const Expression& variable) {` |
| `symmath::differentiate` | `src/calculus/differentiate.cpp:107` | 3 | `Expression differentiate(const Expression& expression, const Expression& variable) {` |
| `symmath::differentiate` | `src/calculus/differentiate.cpp:111` | 7 | `Expression differentiate(const Expression& expression, const Expression& variable, const Assumptions& assumptions) {` |
| `symmath::differentiate_with_reason` | `src/calculus/differentiate.cpp:168` | 8 | `Expression differentiate_with_reason(const Expression& expression, const Expression& variable, const Assumptions& assumptions, const char** reason) {` |
| `symmath::differentiate` | `src/calculus/differentiate.cpp:188` | 9 | `Result<Expression> differentiate(const Expression& expression, const Expression& variable, long long order) {` |
| `symmath::differentiate` | `src/calculus/differentiate.cpp:198` | 18 | `Result<Expression> differentiate(const Expression& expression, std::initializer_list<DiffVar> variables) {` |
| `symmath::differentiate` | `src/calculus/differentiate.cpp:217` | 8 | `Expression differentiate(const Expression& expression, const Expression& variable, const RewriteTable& user_rules) {` |
| `symmath::derivative_of` | `src/calculus/differentiate.cpp:226` | 7 | `Result<Expression> derivative_of(const Expression& function_term, const std::vector<long long>& orders) {` |
| `symmath::is_derivative_operator` | `src/calculus/differentiate.cpp:234` | 1 | `bool is_derivative_operator(const Expression& expression) { return is_derivative(expression); }` |
| `symmath::derivative_orders` | `src/calculus/differentiate.cpp:236` | 16 | `std::vector<long long> derivative_orders(const Expression& expression) {` |
| `symmath::total_order` | `src/calculus/differentiate.cpp:253` | 5 | `long long total_order(const Expression& operator_expression) {` |
| `symmath::operator_form` | `src/calculus/differentiate.cpp:298` | 5 | `ExprFunction operator_form(const Expression& operator_expression) {` |
| `symmath::refused` | `src/calculus/finite_sum.cpp:21` | 6 | `FiniteSumOutcome refused(FailureKind failure) {` |
| `symmath::closed` | `src/calculus/finite_sum.cpp:28` | 7 | `FiniteSumOutcome closed(Expression value) {` |
| `symmath::int_literal` | `src/calculus/finite_sum.cpp:36` | 5 | `bool int_literal(const Expression& e, long long& out) {` |
| `symmath::is_index` | `src/calculus/finite_sum.cpp:42` | 1 | `bool is_index(const Expression& e, const Expression& index) { return expr_equal(e, index); }` |
| `symmath::polynomial_value` | `src/calculus/finite_sum.cpp:115` | 17 | `std::optional<Expression> polynomial_value(const std::array<Rational, 4>& coeff, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `symmath::GeometricMatch::geometric_match` | `src/calculus/finite_sum.cpp:135` | 20 | `std::optional<GeometricMatch> geometric_match(const Expression& term, const Expression& index) {` |
| `symmath::GeometricMatch::is_shifted_index` | `src/calculus/finite_sum.cpp:156` | 15 | `bool is_shifted_index(const Expression& e, const Expression& index) {` |
| `symmath::GeometricMatch::telescope_match` | `src/calculus/finite_sum.cpp:172` | 14 | `bool telescope_match(const Expression& term, const Expression& index) {` |
| `symmath::finite_sum_status_name` | `src/calculus/finite_sum.cpp:189` | 7 | `const char* finite_sum_status_name(FiniteSumStatus status) {` |
| `symmath::finite_sum` | `src/calculus/finite_sum.cpp:197` | 54 | `FiniteSumOutcome finite_sum(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `symmath::calc_integ::closure_antiderivative` | `src/calculus/integ_closure.cpp:271` | 10 | `std::optional<Expression> closure_antiderivative(const Expression& integrand, const Expression& var) {` |
| `symmath::calc_integ::split_improper` | `src/calculus/integ_detail.cpp:1182` | 24 | `std::optional<ImproperSplit> split_improper(const Expression& numerator, const Expression& denominator, const Expression& var) {` |
| `symmath::calc_integ::plan_proper_rational` | `src/calculus/integ_detail.cpp:1235` | 21 | `std::optional<ProperPlan> plan_proper_rational(const Expression& numerator, const Expression& denominator, const Expression& var) {` |
| `symmath::calc_integ::quadratic_antiderivative` | `src/calculus/integ_detail.cpp:1353` | 11 | `std::optional<Expression> quadratic_antiderivative(const ProperPlan& plan, const Expression& var) {` |
| `symmath::calc_integ::liate_rank` | `src/calculus/integ_detail.cpp:1486` | 19 | `std::optional<int> liate_rank(const Expression& factor, const Expression& var) {` |
| `symmath::calc_integ::pole_conditions` | `src/calculus/integ_detail.cpp:1512` | 7 | `std::optional<Assumptions> pole_conditions(const Expression& integrand, const Expression& var) {` |
| `symmath::calc_integ::has_interior_pole` | `src/calculus/integ_detail.cpp:1563` | 4 | `bool has_interior_pole(const Expression& integrand, const Expression& var, const Rational& lower, const Rational& upper) {` |
| `symmath::calc_integ::ray_pole_status` | `src/calculus/integ_detail.cpp:1604` | 4 | `RayPoleStatus ray_pole_status(const Expression& integrand, const Expression& var, const Rational& edge, bool below) {` |
| `symmath::calc_integ::audit_poles` | `src/calculus/integ_detail.cpp:1685` | 6 | `PoleAudit audit_poles(const Expression& integrand, const Expression& var, const Rational& lower, const Rational& upper) {` |
| `symmath::calc_integ::principal_value_form` | `src/calculus/integ_detail.cpp:1763` | 16 | `std::optional<Expression> principal_value_form(const Expression& integrand, const Expression& var, const Rational& lower, const Rational& upper, const PoleAudit& audit) {` |
| `symmath::calc_integ::pv_definite_route` | `src/calculus/integ_detail.cpp:2052` | 34 | `PvRouteOutcome pv_definite_route(const Expression& integrand, const Expression& var, const Rational& lower, const Rational& upper) {` |
| `symmath::calc_integ::expr_poly_read` | `src/calculus/integ_detail.cpp:2088` | 4 | `std::optional<ExprPoly> expr_poly_read(const Expression& e, const Expression& var) {` |
| `symmath::calc_integ::expr_poly_render` | `src/calculus/integ_detail.cpp:2093` | 10 | `Expression expr_poly_render(const ExprPoly& coeffs, const Expression& var) {` |
| `symmath::calc_integ::param_divide` | `src/calculus/integ_detail.cpp:2125` | 19 | `std::optional<ImproperSplit> param_divide(const ExprPoly& numerator, const ExprPoly& denominator, const Expression& var) {` |
| `symmath::calc_integ::symbolic_square_root` | `src/calculus/integ_detail.cpp:2145` | 27 | `std::optional<Expression> symbolic_square_root(const Expression& radicand) {` |
| `symmath::calc_integ::read_param_quadratic` | `src/calculus/integ_detail.cpp:2173` | 24 | `std::optional<ParamQuadratic> read_param_quadratic(const Expression& base, const Expression& var) {` |
| `symmath::calc_integ::reduce_param_quotient` | `src/calculus/integ_detail.cpp:2198` | 14 | `std::optional<Expression> reduce_param_quotient(const Expression& numerator, const Expression& denominator) {` |
| `symmath::calc_integ::symmetric_odd_value` | `src/calculus/integ_detail.cpp:2235` | 14 | `std::optional<Expression> symmetric_odd_value(const Expression& integrand, const IteratedRange& range, const Assumptions& hypotheses) {` |
| `symmath::calc_integ::ray_pole_status_pi` | `src/calculus/integ_detail.cpp:2548` | 4 | `RayPoleStatus ray_pole_status_pi(const Expression& integrand, const Expression& var, const Rational& coeff) {` |
| `symmath::calc_integ::transcendental_pole_verdict` | `src/calculus/integ_detail.cpp:2553` | 13 | `TransPoleVerdict transcendental_pole_verdict(const Expression& integrand, const Expression& var, const Rational& lower, const Rational& upper) {` |
| `symmath::calc_integ::has_catalog_pole_risk` | `src/calculus/integ_detail.cpp:2567` | 5 | `bool has_catalog_pole_risk(const Expression& integrand) {` |
| `symmath::calc_integ::radical_forms_equal` | `src/calculus/integ_radical.cpp:358` | 28 | `bool radical_forms_equal(const Expression& left_in, const Expression& right_in, const Expression& var, CanonBudget& budget) {` |
| `symmath::integrate_node` | `src/calculus/integrate.cpp:222` | 2 | `std::optional<Expression> integrate_node(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::collapse_tower` | `src/calculus/integrate.cpp:224` | 1 | `Expression collapse_tower(const Expression& node);` |
| `symmath::row_exponent_combine` | `src/calculus/integrate.cpp:225` | 2 | `std::optional<Expression> row_exponent_combine(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::row_affine_power_reduce` | `src/calculus/integrate.cpp:227` | 2 | `std::optional<Expression> row_affine_power_reduce(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::row_power_reduction` | `src/calculus/integrate.cpp:229` | 2 | `std::optional<Expression> row_power_reduction(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::row_sqrt_quadratic` | `src/calculus/integrate.cpp:231` | 2 | `std::optional<Expression> row_sqrt_quadratic(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::row_reciprocal_split` | `src/calculus/integrate.cpp:233` | 2 | `std::optional<Expression> row_reciprocal_split(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::row_rational` | `src/calculus/integrate.cpp:1542` | 2 | `std::optional<Expression> row_rational(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);` |
| `symmath::gr_binom` | `src/calculus/integrate.cpp:2218` | 6 | `Rational gr_binom(long long n, long long k) {` |
| `symmath::gr_fact` | `src/calculus/integrate.cpp:2224` | 5 | `Rational gr_fact(long long n) {` |
| `symmath::gr_pow_x` | `src/calculus/integrate.cpp:2237` | 3 | `Expression gr_pow_x(const Expression& x, long long n) {` |
| `symmath::row_arcsin_power` | `src/calculus/integrate.cpp:2242` | 36 | `std::optional<Expression> row_arcsin_power(const Expression& e, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail) {` |
| `symmath::row_arctan_sqrt_one_minus` | `src/calculus/integrate.cpp:2466` | 34 | `std::optional<Expression> row_arctan_sqrt_one_minus(const Expression& e, const Expression& x) {` |
| `symmath::row_arctan_x2_over_one_plus` | `src/calculus/integrate.cpp:2501` | 29 | `std::optional<Expression> row_arctan_x2_over_one_plus(const Expression& e, const Expression& x) {` |
| `symmath::row_arctan_over_sqrt_cubed` | `src/calculus/integrate.cpp:2531` | 52 | `std::optional<Expression> row_arctan_over_sqrt_cubed(const Expression& e, const Expression& x) {` |
| `symmath::integrate_node` | `src/calculus/integrate.cpp:2680` | 24 | `std::optional<Expression> integrate_node(const Expression& e_in, const Expression& x, int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options) {` |
| `symmath::TRACE_STEP` | `src/calculus/integrate.cpp:3107` | 2 | `TRACE_STEP("", e, *candidate, "");` |
| `symmath::TRACE_STEP` | `src/calculus/integrate.cpp:3116` | 2 | `TRACE_STEP("", e, *candidate, "");` |
| `symmath::TRACE_STEP` | `src/calculus/integrate.cpp:3127` | 2 | `TRACE_STEP("", e, *candidate, "");` |
| `symmath::TRACE_STEP` | `src/calculus/integrate.cpp:3132` | 2 | `TRACE_STEP("", e, Expression(), "");` |
| `constant_policy_name` | `src/calculus/integrate.cpp:3390` | 8 | `const char* constant_policy_name(ConstantPolicy policy) {` |
| `antiderivative_domain_name` | `src/calculus/integrate.cpp:3399` | 7 | `const char* antiderivative_domain_name(AntiderivativeDomain domain) {` |
| `integration_status_name` | `src/calculus/integrate.cpp:3407` | 13 | `const char* integration_status_name(IntegrationStatus status) {` |
| `integrate` | `src/calculus/integrate.cpp:3421` | 34 | `IntegrationResult integrate(const Expression& expression, const Expression& variable, const Assumptions& assumptions, const IntegrateOptions& options) {` |
| `PvTransOutcome::pv_transcendental_simple` | `src/calculus/integrate.cpp:3491` | 74 | `PvTransOutcome pv_transcendental_simple(const Expression& expression, const Expression& var, const Rational& lower, const Rational& upper) {` |
| `PoleWalkBudget::integrate_definite` | `src/calculus/integrate.cpp:4826` | 176 | `IntegrationResult integrate_definite(const Expression& expression, const IteratedRange& range, const Assumptions& assumptions, const IntegrateOptions& options) {` |
| `PoleWalkBudget::laplace_mentions` | `src/calculus/integrate.cpp:5256` | 7 | `bool laplace_mentions(const Expression& e, const Expression& var) {` |
| `PoleWalkBudget::laplace_free_of` | `src/calculus/integrate.cpp:5263` | 3 | `bool laplace_free_of(const Expression& e, const Expression& var) {` |
| `PoleWalkBudget::laplace_flatten` | `src/calculus/integrate.cpp:5266` | 4 | `std::vector<Expression> laplace_flatten(const Expression& e, NodeIdentity head) {` |
| `LinearArg::laplace_factorial` | `src/calculus/integrate.cpp:5321` | 5 | `Expression laplace_factorial(long long n) {` |
| `LinearArg::parse_laplace_term` | `src/calculus/integrate.cpp:5336` | 50 | `LaplaceTerm parse_laplace_term(const Expression& term, const Expression& var) {` |
| `LinearArg::laplace_mul_nonunit` | `src/calculus/integrate.cpp:5387` | 11 | `Expression laplace_mul_nonunit(std::vector<Expression> factors) {` |
| `LinearArg::laplace_is_unit` | `src/calculus/integrate.cpp:5398` | 4 | `bool laplace_is_unit(const Expression& e) {` |
| `LinearArg::laplace_term_candidate` | `src/calculus/integrate.cpp:5403` | 26 | `std::optional<Expression> laplace_term_candidate(const LaplaceTerm& parsed, const Expression& s, LaplaceRefusal& refusal_out) {` |
| `LinearArg::laplace_matches_integral` | `src/calculus/integrate.cpp:5430` | 7 | `bool laplace_matches_integral(const Expression& from_integral, const Expression& candidate) {` |
| `LinearArg::laplace_verified_by_integral` | `src/calculus/integrate.cpp:5465` | 49 | `bool laplace_verified_by_integral(const Expression& f, const Expression& var, const Expression& s, const Expression& candidate, const Assumptions& assumptions) {` |
| `PoleWalkBudget::laplace_refusal_name` | `src/calculus/integrate.cpp:5517` | 15 | `const char* laplace_refusal_name(LaplaceRefusal refusal) {` |
| `PoleWalkBudget::laplace_transform` | `src/calculus/integrate.cpp:5533` | 51 | `LaplaceResult laplace_transform(const Expression& expression, const Expression& variable, const Expression& transform_variable, const Assumptions& assumptions) {` |
| `IntegrationResult::IntegrationResult` | `src/calculus/integrate.cpp:5593` | 1 | `IntegrationResult::IntegrationResult() = default;` |
| `IntegrationResult::~IntegrationResult` | `src/calculus/integrate.cpp:5594` | 1 | `IntegrationResult::~IntegrationResult() = default;` |
| `IntegrationResult::IntegrationResult` | `src/calculus/integrate.cpp:5595` | 1 | `IntegrationResult::IntegrationResult(const IntegrationResult&) = default;` |
| `IntegrationResult::IntegrationResult` | `src/calculus/integrate.cpp:5596` | 1 | `IntegrationResult::IntegrationResult(IntegrationResult&&) noexcept = default;` |
| `symmath::operator=` | `src/calculus/integrate.cpp:5597` | 1 | `IntegrationResult& IntegrationResult::operator=(const IntegrationResult&) = default;` |
| `symmath::operator=` | `src/calculus/integrate.cpp:5598` | 1 | `IntegrationResult& IntegrationResult::operator=(IntegrationResult&&) noexcept = default;` |
| `symmath::direction_kind_name` | `src/calculus/limit.cpp:145` | 10 | `const char* direction_kind_name(DirectionKind kind) {` |
| `symmath::limit_status_name` | `src/calculus/limit.cpp:156` | 9 | `const char* limit_status_name(LimitStatus status) {` |
| `symmath::limit` | `src/calculus/limit.cpp:181` | 52 | `LimitResult limit(const Expression& expression, const LimitPoint& point, const Assumptions&, const LimitOptions& options) {` |
| `symmath::limit_nested` | `src/calculus/limit.cpp:234` | 14 | `LimitResult limit_nested(const Expression& expression, const std::vector<LimitPoint>& points, const Assumptions&, const LimitOptions& options) {` |
| `symmath::limit_multivariate` | `src/calculus/limit.cpp:249` | 8 | `LimitResult limit_multivariate(const Expression&, const std::vector<LimitPoint>&, const Assumptions&, const LimitOptions&) {` |
| `LimitResult::LimitResult` | `src/calculus/limit.cpp:286` | 1 | `LimitResult::LimitResult() = default;` |
| `LimitResult::~LimitResult` | `src/calculus/limit.cpp:287` | 1 | `LimitResult::~LimitResult() = default;` |
| `LimitResult::LimitResult` | `src/calculus/limit.cpp:288` | 1 | `LimitResult::LimitResult(const LimitResult&) = default;` |
| `LimitResult::LimitResult` | `src/calculus/limit.cpp:289` | 1 | `LimitResult::LimitResult(LimitResult&&) noexcept = default;` |
| `symmath::operator=` | `src/calculus/limit.cpp:290` | 1 | `LimitResult& LimitResult::operator=(const LimitResult&) = default;` |
| `symmath::operator=` | `src/calculus/limit.cpp:291` | 1 | `LimitResult& LimitResult::operator=(LimitResult&&) noexcept = default;` |
| `symmath::limit_detail::parse_expr` | `src/calculus/limit_detail.cpp:333` | 2 | `std::optional<Parts> parse_expr(const Expression& expression, const Expression& var, AtomId var_atom, CanonBudget& budget);` |
| `symmath::limit_detail::collapse_factors` | `src/calculus/limit_detail.cpp:784` | 2 | `std::optional<FactorMono> collapse_factors(const std::vector<Expression>& factors, const Expression& var);` |
| `symmath::limit_detail::split_rat` | `src/calculus/limit_detail.cpp:1256` | 13 | `std::optional<RatParts> split_rat(const Expression& expression, const Expression& variable, CanonBudget& budget) {` |
| `symmath::limit_detail::lhopital_symbolic` | `src/calculus/limit_detail.cpp:1432` | 3 | `std::optional<PointResult> lhopital_symbolic(const Expression& expression, const Expression& variable, const Expression& target, DirectionKind direction, CanonBudget& budget, int depth);` |
| `symmath::limit_detail::affine_slope_sign` | `src/calculus/limit_detail.cpp:1692` | 1 | `std::optional<int> affine_slope_sign(const Expression& argument, const Expression& variable);` |
| `symmath::limit_detail::known_positive_constant` | `src/calculus/limit_detail.cpp:1863` | 1 | `bool known_positive_constant(const Expression& expression);` |
| `symmath::limit_detail::infinite_limit` | `src/calculus/limit_detail.cpp:2568` | 170 | `PointResult infinite_limit(const Expression& expression, const Expression& variable, ExtendedKind kind, CanonBudget& budget) {` |
| `symmath::limit_detail::oscillatory` | `src/calculus/limit_detail.cpp:2908` | 7 | `bool oscillatory(const Expression& expression, const Expression& variable) {` |
| `symmath::horizontal_asymptote_case_name` | `src/calculus/rational_shape.cpp:40` | 10 | `const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k) {` |
| `symmath::real_root_completeness_name` | `src/calculus/rational_shape.cpp:51` | 10 | `const char* real_root_completeness_name(RealRootCompleteness k) {` |
| `symmath::analyze_rational` | `src/calculus/rational_shape.cpp:160` | 145 | `RationalShapeReport analyze_rational(const Expression& numerator, const Expression& denominator, const Expression& variable) {` |
| `symmath::analyze_rational` | `src/calculus/rational_shape.cpp:306` | 16 | `RationalShapeReport analyze_rational(const Expression& ratio, const Expression& variable) {` |
| `symmath::series` | `src/calculus/series.cpp:657` | 47 | `SeriesData series(const Expression& expression, const Expression& variable, long long order, const Expression& expansion_point) {` |
| `symmath::taylor` | `src/calculus/series.cpp:705` | 3 | `SeriesData taylor(const Expression& expression, const Expression& variable, long long order) {` |
| `symmath::normal_series` | `src/calculus/series.cpp:845` | 5 | `Expression normal_series(const SeriesData& data) {` |
| `symmath::big_o` | `src/calculus/series.cpp:894` | 5 | `Result<Expression> big_o(const Expression& term, long long order) {` |
| `symmath::integrate_series` | `src/calculus/series.cpp:903` | 42 | `SeriesData integrate_series(const SeriesData& data) {` |
| `symmath::differentiate_series` | `src/calculus/series.cpp:946` | 44 | `SeriesData differentiate_series(const SeriesData& data) {` |
| `symmath::series_coefficient` | `src/calculus/series.cpp:991` | 10 | `Result<Expression> series_coefficient(const SeriesData& data, long long k) {` |
| `symmath::series_sum` | `src/calculus/series.cpp:1436` | 26 | `SeriesSumOutcome series_sum(const Expression& term, const Expression& index, const Expression& lower, const Assumptions& hypotheses) {` |
| `symmath::order_term` | `src/calculus/series_extensions.cpp:23` | 1 | `Result<Expression> order_term(const Expression& term, long long order) { return big_o(term, order); }` |
| `symmath::asymptotic_series` | `src/calculus/series_extensions.cpp:25` | 51 | `SeriesData asymptotic_series(const Expression& expression, const Expression& variable, long long order) {` |
| `symmath::multivariate_series` | `src/calculus/series_extensions.cpp:77` | 47 | `SeriesData multivariate_series(const Expression& expression, const std::vector<Expression>& variables, long long order) {` |
| `symmath::radius_of_convergence` | `src/calculus/series_extensions.cpp:199` | 71 | `RadiusOfConvergenceResult radius_of_convergence(const Expression& coefficient, const Expression& index, const Assumptions& hypotheses) {` |
| `symmath::series_convergence` | `src/calculus/series_extensions.cpp:310` | 46 | `ConvergenceReport series_convergence(const Expression& term, const Expression& index, const Expression& about_var) {` |
| `symmath::product_node` | `src/calculus/sum_product.cpp:1086` | 10 | `Result<Expression> product_node(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `symmath::binomial` | `src/calculus/sum_product.cpp:1097` | 5 | `Result<Expression> binomial(const Expression& n, const Expression& k) {` |
| `symmath::harmonic_number` | `src/calculus/sum_product.cpp:1103` | 5 | `Result<Expression> harmonic_number(const Expression& x) {` |
| `symmath::harmonic_number` | `src/calculus/sum_product.cpp:1109` | 5 | `Result<Expression> harmonic_number(const Expression& x, const Expression& p) {` |
| `symmath::zeta` | `src/calculus/sum_product.cpp:1115` | 4 | `Result<Expression> zeta(const Expression& p) {` |
| `symmath::zeta_deriv` | `src/calculus/sum_product.cpp:1120` | 10 | `Result<Expression> zeta_deriv(const Expression& k, const Expression& s) {` |
| `symmath::polygamma` | `src/calculus/sum_product.cpp:1131` | 5 | `Result<Expression> polygamma(const Expression& n, const Expression& z) {` |
| `symmath::digamma` | `src/calculus/sum_product.cpp:1137` | 1 | `Result<Expression> digamma(const Expression& z) { return polygamma(number(0), z); }` |
| `symmath::is_sum_node` | `src/calculus/sum_product.cpp:1167` | 1 | `bool is_sum_node(const Expression& expression) { return range_node(expression, CalculusNodeType::Sum); }` |
| `symmath::is_product_node` | `src/calculus/sum_product.cpp:1168` | 1 | `bool is_product_node(const Expression& expression) { return range_node(expression, CalculusNodeType::Product); }` |
| `symmath::is_binomial` | `src/calculus/sum_product.cpp:1169` | 4 | `bool is_binomial(const Expression& expression) {` |
| `symmath::sum_term` | `src/calculus/sum_product.cpp:1173` | 1 | `Expression sum_term(const Expression& node) { return is_sum_node(node) ? ast_arg_at(node, 0) : Expression(); }` |
| `symmath::sum_index` | `src/calculus/sum_product.cpp:1174` | 1 | `Expression sum_index(const Expression& node) { return range_part(node, CalculusNodeType::Sum, 0); }` |
| `symmath::sum_lower` | `src/calculus/sum_product.cpp:1175` | 1 | `Expression sum_lower(const Expression& node) { return range_part(node, CalculusNodeType::Sum, 1); }` |
| `symmath::sum_upper` | `src/calculus/sum_product.cpp:1176` | 1 | `Expression sum_upper(const Expression& node) { return range_part(node, CalculusNodeType::Sum, 2); }` |
| `symmath::product_term` | `src/calculus/sum_product.cpp:1177` | 1 | `Expression product_term(const Expression& node) { return is_product_node(node) ? ast_arg_at(node, 0) : Expression(); }` |
| `symmath::product_index` | `src/calculus/sum_product.cpp:1178` | 1 | `Expression product_index(const Expression& node) { return range_part(node, CalculusNodeType::Product, 0); }` |
| `symmath::product_lower` | `src/calculus/sum_product.cpp:1179` | 1 | `Expression product_lower(const Expression& node) { return range_part(node, CalculusNodeType::Product, 1); }` |
| `symmath::product_upper` | `src/calculus/sum_product.cpp:1180` | 1 | `Expression product_upper(const Expression& node) { return range_part(node, CalculusNodeType::Product, 2); }` |
| `symmath::evaluate_sum_multi` | `src/calculus/sum_product.cpp:1266` | 55 | `SumOutcome evaluate_sum_multi(const Expression& term, const std::vector<SumRange>& ranges, const Assumptions& hypotheses) {` |
| `symmath::evaluate_product` | `src/calculus/sum_product.cpp:1672` | 31 | `ProductOutcome evaluate_product(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `convergence_analysis` | `src/calculus/sum_product.cpp:1748` | 106 | `ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper, const Assumptions& hypotheses) {` |
| `convergence_verdict_name` | `src/calculus/sum_product.cpp:1855` | 9 | `const char* convergence_verdict_name(ConvergenceVerdict verdict) {` |
| `convergence_test_name` | `src/calculus/sum_product.cpp:1865` | 13 | `const char* convergence_test_name(ConvergenceTest test) {` |
| `finite_difference` | `src/calculus/sum_product.cpp:1888` | 16 | `Result<Expression> finite_difference(const Expression& f, const Expression& variable, const Expression& step, long long order) {` |
| `guess` | `src/calculus/sum_product.cpp:1915` | 8 | `GuessOutcome guess(const Expression& term, const Expression& index) {` |
| `euclidean_mod` | `src/calculus/sum_product.cpp:1929` | 5 | `Integer euclidean_mod(const Integer& value, const Integer& modulus) {` |
| `ExtendedGcd::extended_gcd` | `src/calculus/sum_product.cpp:1937` | 21 | `ExtendedGcd extended_gcd(Integer a, Integer b) {` |
| `ExtendedGcd::modular_inverse_internal` | `src/calculus/sum_product.cpp:1959` | 5 | `std::optional<Integer> modular_inverse_internal(const Integer& a_reduced, const Integer& modulus) {` |
| `ExtendedGcd::binomial_core` | `src/calculus/sum_product.cpp:1965` | 28 | `BinomialResult binomial_core(const Integer& n, const Integer& k) {` |
| `ExtendedGcd::factorial_core` | `src/calculus/sum_product.cpp:1994` | 13 | `FactorialResult factorial_core(const Integer& n) {` |
| `ExtendedGcd::multinomial_core` | `src/calculus/sum_product.cpp:2008` | 36 | `MultinomialResult multinomial_core(const Integer& n, const std::vector<Integer>& parts) {` |
| `binomial_coefficient` | `src/calculus/sum_product.cpp:2047` | 1 | `BinomialResult binomial_coefficient(const Integer& n, const Integer& k) { return binomial_core(n, k); }` |
| `binomial_coefficient` | `src/calculus/sum_product.cpp:2048` | 3 | `BinomialResult binomial_coefficient(long long n, long long k) {` |
| `factorial` | `src/calculus/sum_product.cpp:2051` | 1 | `FactorialResult factorial(const Integer& n) { return factorial_core(n); }` |
| `factorial` | `src/calculus/sum_product.cpp:2052` | 1 | `FactorialResult factorial(long long n) { return factorial_core(Integer(n)); }` |
| `multinomial_coefficient` | `src/calculus/sum_product.cpp:2053` | 3 | `MultinomialResult multinomial_coefficient(const Integer& n, const std::vector<Integer>& parts) {` |
| `multinomial_coefficient` | `src/calculus/sum_product.cpp:2056` | 5 | `MultinomialResult multinomial_coefficient(const std::vector<Integer>& parts) {` |
| `multinomial_coefficient` | `src/calculus/sum_product.cpp:2061` | 6 | `MultinomialResult multinomial_coefficient(long long n, const std::vector<long long>& parts) {` |
| `multinomial_coefficient` | `src/calculus/sum_product.cpp:2067` | 8 | `MultinomialResult multinomial_coefficient(const std::vector<long long>& parts) {` |
| `mod_pow` | `src/calculus/sum_product.cpp:2076` | 24 | `PowModResult mod_pow(const Integer& base, const Integer& exponent, const Integer& modulus) {` |
| `mod_pow` | `src/calculus/sum_product.cpp:2100` | 3 | `PowModResult mod_pow(long long base, long long exponent, long long modulus) {` |
| `primeQ` | `src/calculus/sum_product.cpp:2104` | 37 | `PrimalityReport primeQ(const Integer& n) {` |
| `primeQ` | `src/calculus/sum_product.cpp:2141` | 1 | `PrimalityReport primeQ(long long n) { return primeQ(Integer(n)); }` |
| `is_prime` | `src/calculus/sum_product.cpp:2142` | 4 | `bool is_prime(const Integer& n) {` |
| `is_prime` | `src/calculus/sum_product.cpp:2146` | 1 | `bool is_prime(long long n) { return is_prime(Integer(n)); }` |
| `modular_inverse` | `src/calculus/sum_product.cpp:2148` | 18 | `ModularInverseResult modular_inverse(const Integer& a, const Integer& n) {` |
| `modular_inverse` | `src/calculus/sum_product.cpp:2166` | 3 | `ModularInverseResult modular_inverse(long long a, long long n) {` |
| `euler_phi` | `src/calculus/sum_product.cpp:2170` | 29 | `EulerPhiResult euler_phi(const Integer& n) {` |
| `euler_phi` | `src/calculus/sum_product.cpp:2199` | 1 | `EulerPhiResult euler_phi(long long n) { return euler_phi(Integer(n)); }` |
| `chinese_remainder` | `src/calculus/sum_product.cpp:2201` | 49 | `CrtResult chinese_remainder(const std::vector<Integer>& residues, const std::vector<Integer>& moduli) {` |
| `chinese_remainder` | `src/calculus/sum_product.cpp:2250` | 10 | `CrtResult chinese_remainder(const std::vector<long long>& residues, const std::vector<long long>& moduli) {` |
| `symmath::hessian_certainty_name` | `src/calculus/vector_ops.cpp:154` | 7 | `const char* hessian_certainty_name(HessianCertainty certainty) {` |
| `symmath::scalar_curl_2d` | `src/calculus/vector_ops.cpp:381` | 8 | `Expression scalar_curl_2d(const Expression& p, const Expression& q, const Expression& x, const Expression& y) {` |
| `symmath::critical_point_class_name` | `src/calculus/vector_ops.cpp:390` | 11 | `const char* critical_point_class_name(CriticalPointClass klass) {` |
| `symmath::gradient` | `src/calculus/vector_ops.cpp:529` | 3 | `GradientResult gradient(const Expression& f, const std::vector<DiffVar>& vars) {` |
| `symmath::jacobian` | `src/calculus/vector_ops.cpp:532` | 3 | `JacobianResult jacobian(const Expression& field_or_list, const std::initializer_list<DiffVar>& vars) {` |
| `symmath::jacobian` | `src/calculus/vector_ops.cpp:535` | 3 | `JacobianResult jacobian(const Expression& field_or_list, const std::vector<DiffVar>& vars) {` |
| `symmath::hessian` | `src/calculus/vector_ops.cpp:538` | 3 | `HessianResult hessian(const Expression& f, const std::initializer_list<DiffVar>& vars) {` |
| `symmath::hessian` | `src/calculus/vector_ops.cpp:541` | 3 | `HessianResult hessian(const Expression& f, const std::vector<DiffVar>& vars) {` |
| `symmath::divergence` | `src/calculus/vector_ops.cpp:544` | 3 | `VectorFieldOutcome divergence(const Expression& field, const std::initializer_list<DiffVar>& vars) {` |
| `symmath::divergence` | `src/calculus/vector_ops.cpp:547` | 3 | `VectorFieldOutcome divergence(const Expression& field, const std::vector<DiffVar>& vars) {` |
| `symmath::curl` | `src/calculus/vector_ops.cpp:550` | 3 | `VectorFieldOutcome curl(const Expression& field, const std::initializer_list<DiffVar>& vars) {` |
| `symmath::curl` | `src/calculus/vector_ops.cpp:553` | 3 | `VectorFieldOutcome curl(const Expression& field, const std::vector<DiffVar>& vars) {` |
| `symmath::classify_critical_point` | `src/calculus/vector_ops.cpp:556` | 4 | `CriticalPointReport classify_critical_point(const Expression& f, const Vector& point, const std::initializer_list<DiffVar>& vars) {` |
| `symmath::classify_critical_point` | `src/calculus/vector_ops.cpp:560` | 4 | `CriticalPointReport classify_critical_point(const Expression& f, const Vector& point, const std::vector<DiffVar>& vars) {` |
| `symmath::definiteness_name` | `src/calculus/vector_ops.cpp:565` | 11 | `const char* definiteness_name(Definiteness kind) {` |
| `symmath::classify_quadratic_form` | `src/calculus/vector_ops.cpp:577` | 96 | `QuadraticFormReport classify_quadratic_form(const Matrix& a) {` |

## core (413)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::Node::numeric_value_ref` | `include/symmath/core/expression.hpp:505` | 1 | `NumericValue& numeric_value_ref();` |
| `symmath::operator\|` | `include/symmath/core/node/node_properties.hpp:37` | 4 | `constexpr NodeProperty operator\|(NodeProperty lhs, NodeProperty rhs) {` |
| `symmath::predicate_kind_name` | `src/core/assumptions.cpp:13` | 25 | `const char* predicate_kind_name(PredicateKind kind) {` |
| `Assumptions::with` | `src/core/assumptions.cpp:39` | 5 | `Assumptions Assumptions::with(const Assumption& item) const {` |
| `Assumptions::has_real` | `src/core/assumptions.cpp:45` | 8 | `bool Assumptions::has_real(const Expression& x) const {` |
| `Assumptions::has_integer` | `src/core/assumptions.cpp:54` | 5 | `bool Assumptions::has_integer(const Expression& n) const {` |
| `Assumptions::has_negative` | `src/core/assumptions.cpp:73` | 12 | `bool Assumptions::has_negative(const Expression& x) const {` |
| `Assumptions::has_nonzero` | `src/core/assumptions.cpp:86` | 8 | `bool Assumptions::has_nonzero(const Expression& x) const {` |
| `Assumptions::has_even` | `src/core/assumptions.cpp:120` | 4 | `bool Assumptions::has_even(const Expression& f) const {` |
| `Assumptions::has_odd` | `src/core/assumptions.cpp:125` | 4 | `bool Assumptions::has_odd(const Expression& f) const {` |
| `Assumptions::has_increasing` | `src/core/assumptions.cpp:137` | 4 | `bool Assumptions::has_increasing(const Expression& f) const {` |
| `Assumptions::has_decreasing` | `src/core/assumptions.cpp:142` | 4 | `bool Assumptions::has_decreasing(const Expression& f) const {` |
| `Assumptions::has_imaginary` | `src/core/assumptions.cpp:172` | 10 | `bool Assumptions::has_imaginary(const Expression& x) const {` |
| `Assumptions::has_equal` | `src/core/assumptions.cpp:186` | 6 | `bool Assumptions::has_equal(const Expression& lhs, const Expression& rhs) const {` |
| `symmath::conjunction` | `src/core/assumptions.cpp:193` | 5 | `Assumptions conjunction(const Assumptions& a, const Assumptions& b) {` |
| `symmath::operator&&` | `src/core/assumptions.cpp:199` | 3 | `Assumptions operator&&(const Assumptions& a, const Assumptions& b) {` |
| `symmath::fname` | `src/core/assumptions.cpp:204` | 6 | `Assumption fname(const Expression& x) { \` |
| `symmath::even` | `src/core/assumptions.cpp:238` | 1 | `Result<Assumption> even(const Expression& f) { return make_function_parity(PredicateKind::Even, f); }` |
| `symmath::odd` | `src/core/assumptions.cpp:239` | 1 | `Result<Assumption> odd(const Expression& f) { return make_function_parity(PredicateKind::Odd, f); }` |
| `symmath::increasing_on` | `src/core/assumptions.cpp:286` | 3 | `Result<Assumption> increasing_on(const Expression& f, const Expression& lo, const Expression& hi) {` |
| `symmath::decreasing_on` | `src/core/assumptions.cpp:289` | 3 | `Result<Assumption> decreasing_on(const Expression& f, const Expression& lo, const Expression& hi) {` |
| `symmath::greater` | `src/core/assumptions.cpp:327` | 7 | `Assumption greater(const Expression& lhs, const Expression& rhs) {` |
| `symmath::less` | `src/core/assumptions.cpp:335` | 7 | `Assumption less(const Expression& lhs, const Expression& rhs) {` |
| `symmath::equal` | `src/core/assumptions.cpp:343` | 7 | `Assumption equal(const Expression& lhs, const Expression& rhs) {` |
| `symmath::assumptions` | `src/core/assumptions.cpp:351` | 1 | `Assumptions assumptions(std::initializer_list<Assumption> items) { return Assumptions(items); }` |
| `symmath::condition_policy_name` | `src/core/assumptions.cpp:353` | 9 | `const char* condition_policy_name(ConditionPolicy policy) {` |
| `Assumptions::Assumptions` | `src/core/assumptions.cpp:366` | 1 | `Assumptions::Assumptions(std::initializer_list<Assumption> items) : items_(items) {}` |
| `symmath::attribute_name` | `src/core/attributes.cpp:8` | 15 | `const char* attribute_name(Attribute attribute) {` |
| `SymbolAttributes::has` | `src/core/attributes.cpp:24` | 3 | `bool SymbolAttributes::has(Attribute attribute) const {` |
| `SymbolAttributes::with` | `src/core/attributes.cpp:28` | 6 | `SymbolAttributes SymbolAttributes::with(Attribute attribute) const {` |
| `SymbolAttributes::without` | `src/core/attributes.cpp:35` | 7 | `SymbolAttributes SymbolAttributes::without(Attribute attribute) const {` |
| `symmath::attributes` | `src/core/attributes.cpp:43` | 3 | `SymbolAttributes attributes(std::initializer_list<Attribute> list) {` |
| `symmath::attributes_` | `src/core/attributes.cpp:49` | 1 | `: attributes_(std::move(attributes)) {}` |
| `symmath::attributes_` | `src/core/attributes.cpp:52` | 1 | `: attributes_(attributes) {}` |
| `symmath::node_count_cost` | `src/core/complexity.cpp:14` | 5 | `ComplexityFunction node_count_cost() {` |
| `symmath::leaf_count_cost` | `src/core/complexity.cpp:20` | 4 | `ComplexityFunction leaf_count_cost() {` |
| `symmath::with_penalty` | `src/core/complexity.cpp:25` | 8 | `ComplexityFunction with_penalty(ComplexityFunction base, std::function<long long(const Expression&)> penalty) {` |
| `symmath::evaluate_cost` | `src/core/complexity.cpp:34` | 3 | `long long evaluate_cost(const ComplexityFunction& cost, const Expression& expression) {` |
| `symmath::estimate_footprint` | `src/core/complexity.cpp:74` | 98 | `std::size_t estimate_footprint(const Expression& expression) {` |
| `symmath::is_constant_named` | `src/core/constants.cpp:6` | 4 | `bool is_constant_named(const Expression& expression, std::string_view name) {` |
| `symmath::equivalent` | `src/core/equivalence.cpp:229` | 3 | `bool equivalent(const Expression& left, const Expression& right) {` |
| `symmath::equivalent` | `src/core/equivalence.cpp:233` | 3 | `bool equivalent(const Expression& left, const Expression& right, const Assumptions& assumptions) {` |
| `symmath::contains_zero_pow_zero` | `src/core/equivalence.cpp:239` | 10 | `bool contains_zero_pow_zero(const Expression& e) {` |
| `symmath::equivalent` | `src/core/equivalence.cpp:251` | 25 | `bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {` |
| `symmath::compare_values` | `src/core/equivalence.cpp:277` | 19 | `OrderResult compare_values(const Expression& left, const Expression& right) {` |
| `symmath::order_result_name` | `src/core/equivalence.cpp:297` | 9 | `const char* order_result_name(OrderResult result) {` |
| `symmath::structural_order` | `src/core/equivalence.cpp:463` | 32 | `int structural_order(const Expression& left, const Expression& right) {` |
| `symmath::structural_less` | `src/core/equivalence.cpp:496` | 3 | `bool structural_less(const Expression& left, const Expression& right) {` |
| `symmath::mix_hash` | `src/core/equivalence.cpp:501` | 3 | `std::size_t mix_hash(std::size_t hash, std::uint64_t value) {` |
| `symmath::mix_text` | `src/core/equivalence.cpp:504` | 4 | `void mix_text(std::size_t& hash, std::string_view text) {` |
| `symmath::hash_identifier` | `src/core/equivalence.cpp:508` | 4 | `void hash_identifier(std::size_t& hash, const Identifier& id) {` |
| `symmath::hash_expression_impl` | `src/core/equivalence.cpp:512` | 112 | `std::size_t hash_expression_impl(const Expression& expression) {` |
| `symmath::expression_hash` | `src/core/equivalence.cpp:626` | 1 | `std::size_t expression_hash(const Expression& expression) { return hash_expression_impl(expression); }` |
| `symmath::symbol_alpha_equal` | `src/core/equivalence.cpp:630` | 7 | `bool symbol_alpha_equal(const Expression& left, const Expression& right, const std::vector<Binding>& bindings) {` |
| `symmath::payload_alpha_equal` | `src/core/equivalence.cpp:637` | 101 | `bool payload_alpha_equal(const Expression& left, const Expression& right) {` |
| `symmath::alpha_impl` | `src/core/equivalence.cpp:738` | 164 | `bool alpha_impl(const Expression& left, const Expression& right, const std::vector<Binding>& bindings) {` |
| `symmath::alpha_equivalent` | `src/core/equivalence.cpp:904` | 3 | `bool alpha_equivalent(const Expression& left, const Expression& right) {` |
| `symmath::node_category` | `src/core/expression.cpp:33` | 84 | `NodeCategory node_category(NodeIdentity type) {` |
| `symmath::node_category_name` | `src/core/expression.cpp:118` | 10 | `const char* node_category_name(NodeCategory category) {` |
| `symmath::extended_kind_name` | `src/core/expression.cpp:129` | 9 | `const char* extended_kind_name(ExtendedKind kind) {` |
| `symmath::fn_kind_name` | `src/core/expression.cpp:139` | 38 | `std::string_view fn_kind_name(FnKind kind) {` |
| `symmath::catalog_fn_names` | `src/core/expression.cpp:178` | 8 | `std::vector<std::string_view> catalog_fn_names() {` |
| `symmath::fn_kind_of` | `src/core/expression.cpp:187` | 13 | `FnKind fn_kind_of(std::string_view name) {` |
| `symmath::node_destroy_payload` | `src/core/expression.cpp:322` | 82 | `void node_destroy_payload(Node* node) {` |
| `symmath::reject_wrong_payload` | `src/core/expression.cpp:409` | 4 | `[[noreturn]] void reject_wrong_payload(NodeIdentity type, const char* member) {` |
| `Node::numeric_value_ref` | `src/core/expression.cpp:416` | 5 | `const NumericValue& Node::numeric_value_ref() const {` |
| `Node::numeric_value_ref` | `src/core/expression.cpp:421` | 5 | `NumericValue& Node::numeric_value_ref() {` |
| `Node::symbol_id_ref` | `src/core/expression.cpp:426` | 5 | `const Identifier& Node::symbol_id_ref() const {` |
| `Node::symbol_id_ref` | `src/core/expression.cpp:431` | 5 | `Identifier& Node::symbol_id_ref() {` |
| `Node::fn_payload_ref` | `src/core/expression.cpp:436` | 4 | `const FnPayload& Node::fn_payload_ref() const {` |
| `Node::fn_payload_ref` | `src/core/expression.cpp:440` | 4 | `FnPayload& Node::fn_payload_ref() {` |
| `Node::extended_ref` | `src/core/expression.cpp:444` | 4 | `ExtendedKind& Node::extended_ref() {` |
| `Node::extended_ref` | `src/core/expression.cpp:448` | 4 | `ExtendedKind Node::extended_ref() const {` |
| `Node::relation_ref` | `src/core/expression.cpp:452` | 5 | `RelationKind& Node::relation_ref() {` |
| `Node::relation_ref` | `src/core/expression.cpp:457` | 5 | `RelationKind Node::relation_ref() const {` |
| `Node::boolean_value_ref` | `src/core/expression.cpp:462` | 4 | `bool& Node::boolean_value_ref() {` |
| `Node::boolean_value_ref` | `src/core/expression.cpp:466` | 4 | `bool Node::boolean_value_ref() const {` |
| `Node::Node` | `src/core/expression.cpp:471` | 3 | `Node::Node(NodeIdentity node_type) : type(node_type) {` |
| `Node::Node` | `src/core/expression.cpp:475` | 88 | `Node::Node(const Node& other) : type(other.type), depth(other.depth), args(other.args) {` |
| `Node::Node` | `src/core/expression.cpp:564` | 88 | `Node::Node(Node&& other) noexcept : type(other.type), depth(other.depth), args(std::move(other.args)) {` |
| `Node::~Node` | `src/core/expression.cpp:653` | 23 | `Node::~Node() {` |
| `Expression::symbol_identity` | `src/core/expression.cpp:686` | 4 | `Identifier Expression::symbol_identity() const {` |
| `Expression::fn_kind` | `src/core/expression.cpp:691` | 4 | `FnKind Expression::fn_kind() const {` |
| `Expression::try_rational` | `src/core/expression.cpp:696` | 4 | `std::optional<Rational> Expression::try_rational() const {` |
| `Expression::try_symbol_identity` | `src/core/expression.cpp:701` | 6 | `std::optional<Identifier> Expression::try_symbol_identity() const {` |
| `Expression::try_fn_kind` | `src/core/expression.cpp:708` | 4 | `std::optional<FnKind> Expression::try_fn_kind() const {` |
| `Expression::args` | `src/core/expression.cpp:722` | 8 | `std::vector<Expression> Expression::args() const {` |
| `symmath::operator==` | `src/core/expression.cpp:731` | 3 | `bool Expression::operator==(const Expression& other) const {` |
| `Expression::Expression` | `src/core/expression.cpp:739` | 1 | `Expression::Expression(const Expression&) = default;` |
| `Expression::Expression` | `src/core/expression.cpp:740` | 1 | `Expression::Expression(Expression&&) = default;` |
| `symmath::operator=` | `src/core/expression.cpp:741` | 1 | `Expression& Expression::operator=(const Expression&) = default;` |
| `symmath::operator=` | `src/core/expression.cpp:742` | 1 | `Expression& Expression::operator=(Expression&&) = default;` |
| `symmath::symbol` | `src/core/expression.cpp:824` | 15 | `Expression symbol(std::string_view name) {` |
| `symmath::symbol` | `src/core/expression.cpp:840` | 5 | `Expression symbol(const Identifier& id) {` |
| `symmath::constant` | `src/core/expression.cpp:846` | 5 | `Expression constant(std::string_view name) {` |
| `symmath::approximate` | `src/core/expression.cpp:852` | 7 | `Expression approximate(Numeric value) {` |
| `symmath::is_approximate` | `src/core/expression.cpp:860` | 3 | `bool is_approximate(const Expression& value) {` |
| `symmath::numeric_value_of` | `src/core/expression.cpp:864` | 4 | `Numeric numeric_value_of(const Expression& value) {` |
| `symmath::complex_number` | `src/core/expression.cpp:869` | 5 | `Expression complex_number(const Expression& real_part, const Expression& imaginary_part) {` |
| `symmath::is_complex_number` | `src/core/expression.cpp:875` | 3 | `bool is_complex_number(const Expression& value) {` |
| `symmath::complex_real_part` | `src/core/expression.cpp:879` | 4 | `std::optional<Expression> complex_real_part(const Expression& value) {` |
| `symmath::complex_imaginary_part` | `src/core/expression.cpp:884` | 4 | `std::optional<Expression> complex_imaginary_part(const Expression& value) {` |
| `symmath::number` | `src/core/expression.cpp:889` | 11 | `Expression number(long long value) {` |
| `symmath::rational` | `src/core/expression.cpp:901` | 6 | `Expression rational(long long numerator, long long denominator) {` |
| `symmath::rational` | `src/core/expression.cpp:915` | 5 | `Expression rational(const Integer& numerator, const Integer& denominator) {` |
| `symmath::make_add` | `src/core/expression.cpp:921` | 1 | `Expression make_add(const std::vector<Expression>& terms) { return build_add(terms); }` |
| `symmath::make_mul` | `src/core/expression.cpp:923` | 1 | `Expression make_mul(const std::vector<Expression>& factors) { return build_mul(factors); }` |
| `symmath::make_pow` | `src/core/expression.cpp:925` | 4 | `Expression make_pow(const Expression& base, const Expression& exponent) {` |
| `symmath::make_fn` | `src/core/expression.cpp:930` | 3 | `Expression make_fn(FnKind kind, const std::vector<Expression>& args) {` |
| `symmath::lambda` | `src/core/expression.cpp:934` | 11 | `Expression lambda(const std::vector<Identifier>& parameters, const Expression& body) {` |
| `symmath::apply_function` | `src/core/expression.cpp:946` | 7 | `Expression apply_function(const Expression& function_term, const std::vector<Expression>& arguments) {` |
| `symmath::expression_head` | `src/core/expression.cpp:954` | 4 | `NodeIdentity expression_head(const Expression& expression) {` |
| `symmath::add` | `src/core/expression.cpp:959` | 3 | `Expression add(std::initializer_list<Expression> terms) {` |
| `symmath::mul` | `src/core/expression.cpp:963` | 3 | `Expression mul(std::initializer_list<Expression> factors) {` |
| `symmath::operator+` | `src/core/expression.cpp:969` | 1 | `Expression operator+(Expression a) { return a; }` |
| `symmath::operator-` | `src/core/expression.cpp:970` | 1 | `Expression operator-(const Expression& a) { return mul({number(-1), a}); }` |
| `symmath::operator+` | `src/core/expression.cpp:972` | 1 | `Expression operator+(const Expression& a, const Expression& b) { return add({a, b}); }` |
| `symmath::operator-` | `src/core/expression.cpp:973` | 1 | `Expression operator-(const Expression& a, const Expression& b) { return add({a, -b}); }` |
| `symmath::operator*` | `src/core/expression.cpp:974` | 1 | `Expression operator*(const Expression& a, const Expression& b) { return mul({a, b}); }` |
| `symmath::operator/` | `src/core/expression.cpp:975` | 3 | `Expression operator/(const Expression& a, const Expression& b) {` |
| `symmath::operator^` | `src/core/expression.cpp:978` | 1 | `Expression operator^(const Expression& a, const Expression& b) { return pow(a, b); }` |
| `symmath::pow` | `src/core/expression.cpp:980` | 3 | `Expression pow(const Expression& base, const Expression& exponent) {` |
| `symmath::pow` | `src/core/expression.cpp:984` | 3 | `Expression pow(const Expression& base, long long exponent) {` |
| `symmath::fname` | `src/core/expression.cpp:989` | 1 | `Expression fname(const Expression& x) { return make_fn(FnKind::kind, {x}); }` |
| `symmath::beta` | `src/core/expression.cpp:1014` | 1 | `Expression beta(const Expression& a, const Expression& b) { return make_fn(FnKind::Beta, {a, b}); }` |
| `symmath::bessel_j` | `src/core/expression.cpp:1016` | 3 | `Expression bessel_j(const Expression& order, const Expression& argument) {` |
| `symmath::bessel_y` | `src/core/expression.cpp:1020` | 3 | `Expression bessel_y(const Expression& order, const Expression& argument) {` |
| `symmath::sqrt` | `src/core/expression.cpp:1024` | 1 | `Expression sqrt(const Expression& x) { return pow(x, rational(1, 2)); }` |
| `symmath::csc` | `src/core/expression.cpp:1030` | 1 | `Expression csc(const Expression& x) { return pow(sin(x), number(-1)); }` |
| `symmath::sech` | `src/core/expression.cpp:1031` | 1 | `Expression sech(const Expression& x) { return pow(cosh(x), number(-1)); }` |
| `symmath::csch` | `src/core/expression.cpp:1032` | 1 | `Expression csch(const Expression& x) { return pow(sinh(x), number(-1)); }` |
| `symmath::coth` | `src/core/expression.cpp:1033` | 3 | `Expression coth(const Expression& x) {` |
| `symmath::is_equal` | `src/core/expression.cpp:1044` | 3 | `bool is_equal(const std::optional<Expression>& a, const Expression& b) {` |
| `symmath::is_equal` | `src/core/expression.cpp:1048` | 3 | `bool is_equal(const Expression& a, const std::optional<Expression>& b) {` |
| `symmath::is_equal` | `src/core/expression.cpp:1052` | 3 | `bool is_equal(const std::optional<Expression>& a, const std::optional<Expression>& b) {` |
| `symmath::expr_equal` | `src/core/expression.cpp:1056` | 103 | `bool expr_equal(const Expression& a, const Expression& b) {` |
| `symmath::count_nodes` | `src/core/expression.cpp:1160` | 6 | `std::size_t count_nodes(const Expression& e) {` |
| `symmath::failure_kind_name` | `src/core/failure.cpp:6` | 9 | `const char* failure_kind_name(FailureKind kind) {` |
| `symmath::is_failure` | `src/core/failure.cpp:16` | 1 | `bool is_failure(FailureKind kind) { return kind != FailureKind::None; }` |
| `symmath::failure_family_name` | `src/core/failure_matrix.cpp:54` | 5 | `const char* failure_family_name(FailureFamily family) {` |
| `symmath::failure_matrix_lookup` | `src/core/failure_matrix.cpp:60` | 6 | `const FailureMatrixEntry* failure_matrix_lookup(const char* reason) {` |
| `symmath::failure_matrix_as_text` | `src/core/failure_matrix.cpp:67` | 8 | `std::string failure_matrix_as_text() {` |
| `symmath::dump_arguments` | `src/core/format.cpp:34` | 1 | `void dump_arguments(const Expression& expression, Buffer& out);` |
| `symmath::dump` | `src/core/format.cpp:35` | 1 | `void dump(const Expression& expression, Buffer& out);` |
| `symmath::format` | `src/core/format.cpp:610` | 5 | `std::string format(const Expression& expression) {` |
| `symmath::format_into` | `src/core/format.cpp:868` | 7 | `std::size_t format_into(const Expression& expression, char* buffer, std::size_t capacity) {` |
| `symmath::format` | `src/core/format.cpp:876` | 9 | `std::string format(const Assumption& assumption) {` |
| `symmath::format` | `src/core/format.cpp:886` | 30 | `std::string format(const Assumptions& assumptions) {` |
| `symmath::format_into` | `src/core/format.cpp:917` | 4 | `std::size_t format_into(const Assumptions& assumptions, char* buffer, std::size_t capacity) {` |
| `symmath::join` | `src/core/format.cpp:922` | 10 | `std::string join(const std::initializer_list<Expression>& expressions, const std::string& separator) {` |
| `symmath::operator<<` | `src/core/format.cpp:934` | 6 | `std::ostream& operator<<(std::ostream& os, const Expression& expression) {` |
| `GaussianValue::~GaussianValue` | `src/core/gaussian_value.cpp:10` | 1 | `GaussianValue::~GaussianValue() = default;` |
| `GaussianValue::GaussianValue` | `src/core/gaussian_value.cpp:11` | 1 | `GaussianValue::GaussianValue(const GaussianValue&) = default;` |
| `GaussianValue::GaussianValue` | `src/core/gaussian_value.cpp:12` | 1 | `GaussianValue::GaussianValue(GaussianValue&&) noexcept = default;` |
| `symmath::operator=` | `src/core/gaussian_value.cpp:13` | 1 | `GaussianValue& GaussianValue::operator=(const GaussianValue&) = default;` |
| `symmath::operator=` | `src/core/gaussian_value.cpp:14` | 1 | `GaussianValue& GaussianValue::operator=(GaussianValue&&) noexcept = default;` |
| `symmath::operator==` | `src/core/gaussian_value.cpp:16` | 3 | `bool operator==(const GaussianValue& left, const GaussianValue& right) {` |
| `symmath::real_` | `src/core/gaussian_value.cpp:21` | 1 | `: real_(std::move(real_part)), imaginary_(std::move(imaginary_part)) {}` |
| `symmath::gaussian_value` | `src/core/gaussian_value.cpp:23` | 3 | `GaussianValue gaussian_value(Rational real_part, Rational imaginary_part) {` |
| `symmath::gaussian_neg` | `src/core/gaussian_value.cpp:48` | 3 | `GaussianValue gaussian_neg(const GaussianValue& value) {` |
| `symmath::gaussian_add` | `src/core/gaussian_value.cpp:52` | 3 | `GaussianValue gaussian_add(const GaussianValue& left, const GaussianValue& right) {` |
| `symmath::gaussian_sub` | `src/core/gaussian_value.cpp:56` | 3 | `GaussianValue gaussian_sub(const GaussianValue& left, const GaussianValue& right) {` |
| `symmath::gaussian_mul` | `src/core/gaussian_value.cpp:60` | 3 | `GaussianValue gaussian_mul(const GaussianValue& left, const GaussianValue& right) {` |
| `symmath::gaussian_div` | `src/core/gaussian_value.cpp:64` | 6 | `std::optional<GaussianValue> gaussian_div(const GaussianValue& numerator, const GaussianValue& denominator) {` |
| `symmath::gaussian_pow` | `src/core/gaussian_value.cpp:71` | 5 | `std::optional<GaussianValue> gaussian_pow(const GaussianValue& base, unsigned long long exponent) {` |
| `symmath::gaussian_pow_signed` | `src/core/gaussian_value.cpp:77` | 9 | `std::optional<GaussianValue> gaussian_pow_signed(const GaussianValue& base, long long exponent) {` |
| `symmath::gaussian_collapsed_rational` | `src/core/gaussian_value.cpp:87` | 3 | `std::optional<Rational> gaussian_collapsed_rational(const GaussianValue& value) {` |
| `symmath::gaussian_to_double` | `src/core/gaussian_value.cpp:91` | 7 | `std::optional<double> gaussian_to_double(const GaussianValue& value) {` |
| `Head::structural` | `src/core/head.cpp:9` | 6 | `Head Head::structural(NodeIdentity type) {` |
| `Head::symbolic` | `src/core/head.cpp:16` | 6 | `Head Head::symbolic(Identifier symbol) {` |
| `Head::functional` | `src/core/head.cpp:23` | 6 | `Head Head::functional(const Expression& term) {` |
| `Head::structural_type` | `src/core/head.cpp:30` | 3 | `NodeIdentity Head::structural_type() const {` |
| `Head::symbolic_name` | `src/core/head.cpp:34` | 3 | `Identifier Head::symbolic_name() const {` |
| `Head::functional_term` | `src/core/head.cpp:38` | 3 | `Expression Head::functional_term() const {` |
| `symmath::operator==` | `src/core/head.cpp:42` | 9 | `bool Head::operator==(const Head& other) const {` |
| `symmath::head_kind_name` | `src/core/head.cpp:52` | 8 | `std::string_view head_kind_name(HeadKind kind) {` |
| `symmath::head` | `src/core/head.cpp:61` | 95 | `Head head(const Expression& expression) {` |
| `Identifier::Identifier` | `src/core/identifier.cpp:10` | 14 | `Identifier::Identifier(std::string_view text, Origin origin) {` |
| `symmath::identifier_text` | `src/core/identifier.cpp:25` | 1 | `std::string_view identifier_text(const Identifier& id) { return id.text(); }` |
| `Identifier::empty` | `src/core/identifier.cpp:30` | 1 | `SYMMATH_API bool Identifier::empty() const { return length_ == 0; }` |
| `Identifier::origin` | `src/core/identifier.cpp:32` | 1 | `SYMMATH_API Identifier::Origin Identifier::origin() const { return origin_; }` |
| `Identifier::generated` | `src/core/identifier.cpp:34` | 1 | `SYMMATH_API bool Identifier::generated() const { return origin_ == Origin::Generated; }` |
| `Identifier::length` | `src/core/identifier.cpp:36` | 1 | `SYMMATH_API std::uint16_t Identifier::length() const { return length_; }` |
| `Identifier::text` | `src/core/identifier.cpp:38` | 1 | `SYMMATH_API std::string_view Identifier::text() const { return std::string_view(data_, length_); }` |
| `Identifier::data` | `src/core/identifier.cpp:40` | 1 | `SYMMATH_API const char* Identifier::data() const { return data_; }` |
| `symmath::operator==` | `src/core/identifier.cpp:42` | 4 | `SYMMATH_API bool operator==(const Identifier& a, const Identifier& b) {` |
| `symmath::operator!=` | `src/core/identifier.cpp:47` | 1 | `SYMMATH_API bool operator!=(const Identifier& a, const Identifier& b) { return !(a == b); }` |
| `symmath::operator<` | `src/core/identifier.cpp:49` | 6 | `SYMMATH_API bool operator<(const Identifier& a, const Identifier& b) {` |
| `std::origin` | `src/core/identifier.cpp:60` | 1 | `static_cast<std::size_t>(static_cast<int>(id.origin()));` |
| `IdentifierGenerator::generate` | `src/core/identifier_generator.cpp:13` | 17 | `Identifier IdentifierGenerator::generate() const {` |
| `IdentifierGenerator::advance` | `src/core/identifier_generator.cpp:31` | 3 | `IdentifierGenerator IdentifierGenerator::advance() const {` |
| `symmath::index_kind_name` | `src/core/index.cpp:6` | 9 | `const char* index_kind_name(IndexKind kind) {` |
| `symmath::index_equal` | `src/core/index.cpp:16` | 3 | `bool index_equal(const Index& left, const Index& right) {` |
| `Limbs::~Limbs` | `src/core/integer.cpp:20` | 1 | `Limbs::~Limbs() { delete[] heap_words_; }` |
| `Limbs::discard_heap` | `src/core/integer.cpp:22` | 5 | `void Limbs::discard_heap() {` |
| `Limbs::grow_to` | `src/core/integer.cpp:28` | 19 | `void Limbs::grow_to(std::size_t count) {` |
| `Limbs::Limbs` | `src/core/integer.cpp:48` | 19 | `Limbs::Limbs(const Limbs& other) : meta_(other.meta_) {` |
| `Limbs::Limbs` | `src/core/integer.cpp:68` | 12 | `Limbs::Limbs(Limbs&& other) noexcept : meta_(other.meta_) {` |
| `symmath::operator=` | `src/core/integer.cpp:81` | 28 | `Limbs& Limbs::operator=(const Limbs& other) {` |
| `symmath::operator=` | `src/core/integer.cpp:110` | 30 | `Limbs& Limbs::operator=(Limbs&& other) noexcept {` |
| `Limbs::at` | `src/core/integer.cpp:141` | 6 | `std::uint32_t& Limbs::at(std::size_t index) {` |
| `Limbs::at` | `src/core/integer.cpp:148` | 4 | `const std::uint32_t& Limbs::at(std::size_t index) const {` |
| `Limbs::back` | `src/core/integer.cpp:153` | 1 | `std::uint32_t Limbs::back() const { return at(size() - 1); }` |
| `Limbs::pop_back` | `src/core/integer.cpp:155` | 4 | `void Limbs::pop_back() {` |
| `Limbs::push_back` | `src/core/integer.cpp:160` | 5 | `void Limbs::push_back(std::uint32_t limb) {` |
| `Limbs::resize` | `src/core/integer.cpp:166` | 6 | `void Limbs::resize(std::size_t count, std::uint32_t fill) {` |
| `Integer::Integer` | `src/core/integer.cpp:299` | 1 | `Integer::Integer(const Integer&) = default;` |
| `Integer::Integer` | `src/core/integer.cpp:300` | 1 | `Integer::Integer(Integer&&) = default;` |
| `symmath::operator=` | `src/core/integer.cpp:301` | 1 | `Integer& Integer::operator=(const Integer&) = default;` |
| `symmath::operator=` | `src/core/integer.cpp:302` | 1 | `Integer& Integer::operator=(Integer&&) = default;` |
| `Integer::Integer` | `src/core/integer.cpp:304` | 12 | `Integer::Integer(long long value) {` |
| `Integer::Integer` | `src/core/integer.cpp:317` | 4 | `Integer::Integer(long long magnitude, bool negative) : Integer(magnitude) {` |
| `Integer::from_decimal` | `src/core/integer.cpp:322` | 21 | `Integer Integer::from_decimal(std::string_view digits) {` |
| `Integer::sign` | `src/core/integer.cpp:344` | 1 | `int Integer::sign() const { return is_zero() ? 0 : (magnitude_.is_negative() ? -1 : 1); }` |
| `Integer::bit_length` | `src/core/integer.cpp:346` | 10 | `int Integer::bit_length() const {` |
| `Integer::fits_long_long` | `src/core/integer.cpp:357` | 11 | `bool Integer::fits_long_long() const {` |
| `Integer::to_long_long` | `src/core/integer.cpp:369` | 12 | `long long Integer::to_long_long() const {` |
| `Integer::compare` | `src/core/integer.cpp:382` | 6 | `int Integer::compare(const Integer& other) const {` |
| `symmath::operator-` | `src/core/integer.cpp:471` | 5 | `Integer Integer::operator-() const {` |
| `symmath::operator+` | `src/core/integer.cpp:477` | 22 | `Integer Integer::operator+(const Integer& other) const {` |
| `symmath::operator*` | `src/core/integer.cpp:500` | 7 | `Integer Integer::operator*(const Integer& other) const {` |
| `Integer::divmod` | `src/core/integer.cpp:508` | 121 | `IntegerDivision Integer::divmod(const Integer& divisor) const {` |
| `Integer::pow` | `src/core/integer.cpp:634` | 11 | `Integer Integer::pow(unsigned exponent) const {` |
| `symmath::gcd` | `src/core/integer.cpp:646` | 8 | `Integer gcd(Integer a, Integer b) {` |
| `Integer::to_decimal` | `src/core/integer.cpp:655` | 53 | `std::string Integer::to_decimal() const {` |
| `symmath::hash_integer` | `src/core/integer.cpp:709` | 6 | `std::size_t hash_integer(const Integer& value) noexcept {` |
| `symmath::operator<<` | `src/core/integer.cpp:717` | 3 | `std::ostream& operator<<(std::ostream& os, const Integer& value) {` |
| `Limbs::empty` | `src/core/integer.cpp:727` | 1 | `bool Limbs::empty() const { return size() == 0; }` |
| `Limbs::size` | `src/core/integer.cpp:729` | 1 | `std::size_t Limbs::size() const { return meta_ & kSizeMask; }` |
| `symmath::operator[]` | `src/core/integer.cpp:731` | 1 | `std::uint32_t& Limbs::operator[](std::size_t index) { return at(index); }` |
| `symmath::operator[]` | `src/core/integer.cpp:733` | 1 | `const std::uint32_t& Limbs::operator[](std::size_t index) const { return at(index); }` |
| `Limbs::set_negative` | `src/core/integer.cpp:737` | 1 | `void Limbs::set_negative(bool negative) { meta_ = (meta_ & ~kSignBit) \| (negative ? kSignBit : 0u); }` |
| `Limbs::clear_sign` | `src/core/integer.cpp:739` | 1 | `void Limbs::clear_sign() { meta_ &= ~kSignBit; }` |
| `Limbs::begin` | `src/core/integer.cpp:741` | 1 | `const std::uint32_t* Limbs::begin() const { return data(); }` |
| `Limbs::begin` | `src/core/integer.cpp:743` | 1 | `std::uint32_t* Limbs::begin() { return data(); }` |
| `Limbs::end` | `src/core/integer.cpp:745` | 1 | `const std::uint32_t* Limbs::end() const { return data() + size(); }` |
| `Limbs::end` | `src/core/integer.cpp:747` | 1 | `std::uint32_t* Limbs::end() { return data() + size(); }` |
| `Limbs::data` | `src/core/integer.cpp:749` | 1 | `std::uint32_t* Limbs::data() { return heap_words_ ? heap_words_ : inline_words_; }` |
| `Limbs::data` | `src/core/integer.cpp:751` | 1 | `const std::uint32_t* Limbs::data() const { return heap_words_ ? heap_words_ : inline_words_; }` |
| `Integer::is_zero` | `src/core/integer.cpp:753` | 1 | `SYMMATH_API bool Integer::is_zero() const { return magnitude_.empty(); }` |
| `Integer::is_negative` | `src/core/integer.cpp:755` | 1 | `SYMMATH_API bool Integer::is_negative() const { return magnitude_.is_negative(); }` |
| `Integer::limbs` | `src/core/integer.cpp:757` | 1 | `SYMMATH_API std::size_t Integer::limbs() const { return magnitude_.size(); }` |
| `symmath::operator-` | `src/core/integer.cpp:759` | 1 | `SYMMATH_API Integer Integer::operator-(const Integer& other) const { return *this + (-other); }` |
| `symmath::operator==` | `src/core/integer.cpp:763` | 1 | `SYMMATH_API bool operator==(const Integer& a, const Integer& b) { return a.compare(b) == 0; }` |
| `symmath::operator!=` | `src/core/integer.cpp:765` | 1 | `SYMMATH_API bool operator!=(const Integer& a, const Integer& b) { return !(a == b); }` |
| `symmath::operator>` | `src/core/integer.cpp:771` | 1 | `SYMMATH_API bool operator>(const Integer& a, const Integer& b) { return b < a; }` |
| `symmath::operator>=` | `src/core/integer.cpp:773` | 1 | `SYMMATH_API bool operator>=(const Integer& a, const Integer& b) { return b <= a; }` |
| `symmath::interval_refusal_name` | `src/core/interval.cpp:29` | 9 | `const char* interval_refusal_name(IntervalRefusal refusal) {` |
| `RationalInterval::build` | `src/core/interval.cpp:39` | 7 | `std::optional<RationalInterval> RationalInterval::build(Rational lower, Rational upper) {` |
| `symmath::interval_order_valid` | `src/core/interval.cpp:47` | 1 | `bool interval_order_valid(const Rational& lower, const Rational& upper) { return !(upper < lower); }` |
| `RationalInterval::add` | `src/core/interval.cpp:49` | 8 | `RationalInterval RationalInterval::add(const RationalInterval& other) const {` |
| `RationalInterval::neg` | `src/core/interval.cpp:58` | 6 | `RationalInterval RationalInterval::neg() const {` |
| `RationalInterval::sub` | `src/core/interval.cpp:65` | 3 | `RationalInterval RationalInterval::sub(const RationalInterval& other) const {` |
| `RationalInterval::mul` | `src/core/interval.cpp:69` | 15 | `RationalInterval RationalInterval::mul(const RationalInterval& other) const {` |
| `RationalInterval::scale` | `src/core/interval.cpp:85` | 6 | `RationalInterval RationalInterval::scale(const Rational& factor) const {` |
| `RationalInterval::pow` | `src/core/interval.cpp:98` | 14 | `std::optional<RationalInterval> RationalInterval::pow(long long exponent) const {` |
| `RationalInterval::div` | `src/core/interval.cpp:113` | 11 | `std::optional<RationalInterval> RationalInterval::div(const RationalInterval& other) const {` |
| `RationalInterval::sqrt` | `src/core/interval.cpp:125` | 9 | `std::optional<RationalInterval> RationalInterval::sqrt() const {` |
| `RationalInterval::disjoint` | `src/core/interval.cpp:135` | 4 | `bool RationalInterval::disjoint(const RationalInterval& other) const {` |
| `RationalInterval::overlaps` | `src/core/interval.cpp:140` | 1 | `bool RationalInterval::overlaps(const RationalInterval& other) const { return !disjoint(other); }` |
| `RationalInterval::intersection` | `src/core/interval.cpp:142` | 7 | `std::optional<RationalInterval> RationalInterval::intersection(const RationalInterval& other) const {` |
| `RationalInterval::contains` | `src/core/interval.cpp:150` | 3 | `bool RationalInterval::contains(const Rational& point) const {` |
| `symmath::machine_precision_measure_binary64` | `src/core/machine_precision.cpp:53` | 12 | `MachinePrecision machine_precision_measure_binary64() {` |
| `symmath::machine_precision_from_ieee` | `src/core/machine_precision.cpp:66` | 11 | `MachinePrecision machine_precision_from_ieee(unsigned mantissa_bits, unsigned exponent_bits) {` |
| `symmath::machine_precision` | `src/core/machine_precision.cpp:78` | 1 | `const MachinePrecision& machine_precision() { return g_machine_precision; }` |
| `symmath::set_machine_precision` | `src/core/machine_precision.cpp:80` | 5 | `void set_machine_precision(MachinePrecision precision) {` |
| `symmath::machine_eps` | `src/core/machine_precision.cpp:86` | 1 | `double machine_eps() { return g_machine_precision.eps; }` |
| `symmath::machine_decimal_digits` | `src/core/machine_precision.cpp:88` | 1 | `std::size_t machine_decimal_digits() { return g_machine_precision.decimal_digits; }` |
| `symmath::machine_working_digits` | `src/core/machine_precision.cpp:90` | 5 | `long long machine_working_digits() {` |
| `symmath::machine_default_tolerance` | `src/core/machine_precision.cpp:96` | 6 | `double machine_default_tolerance() {` |
| `symmath::machine_power_of_ten` | `src/core/machine_precision.cpp:103` | 1 | `double machine_power_of_ten(long long exponent) { return power_table_lookup(exponent); }` |
| `symmath::DescriptorStore::DescriptorStore` | `src/core/node/node_descriptor.cpp:24` | 14 | `DescriptorStore() {` |
| `symmath::store` | `src/core/node/node_descriptor.cpp:40` | 4 | `const DescriptorStore& store() {` |
| `symmath::describe` | `src/core/node/node_descriptor.cpp:47` | 6 | `const NodeDescriptor* describe(NodeIdentity identity) {` |
| `symmath::all_node_descriptors` | `src/core/node/node_descriptor.cpp:54` | 6 | `std::vector<const NodeDescriptor*> all_node_descriptors() {` |
| `symmath::is_valid_properties` | `src/core/node/node_descriptor.cpp:61` | 33 | `bool is_valid_properties(NodeIdentity identity, NodeProperty properties) {` |
| `symmath::family_subtype_count` | `src/core/node/node_identity.cpp:14` | 16 | `std::size_t family_subtype_count(NodeFamily family) {` |
| `symmath::identity_in_range` | `src/core/node/node_identity.cpp:31` | 4 | `bool identity_in_range(NodeIdentity identity) {` |
| `symmath::family_is_valid` | `src/core/node/node_identity.cpp:36` | 4 | `bool family_is_valid(NodeFamily family) {` |
| `symmath::subtype_in_range` | `src/core/node/node_identity.cpp:41` | 7 | `bool subtype_in_range(NodeFamily family, std::uint16_t subtype) {` |
| `symmath::family_of` | `src/core/node/node_identity.cpp:51` | 3 | `NodeFamily family_of(const Expression& expression) {` |
| `symmath::node_identity_count` | `src/core/node/node_identity.cpp:55` | 3 | `std::size_t node_identity_count(NodeFamily family) {` |
| `symmath::node_family_name` | `src/core/node/node_identity.cpp:59` | 16 | `const char* node_family_name(NodeFamily family) {` |
| `symmath::node_subtype_name` | `src/core/node/node_identity.cpp:76` | 90 | `std::string_view node_subtype_name(NodeIdentity identity) {` |
| `symmath::node_identity_name` | `src/core/node/node_identity.cpp:167` | 5 | `std::string node_identity_name(NodeIdentity identity) {` |
| `symmath::is_valid_family` | `src/core/node/node_identity.cpp:173` | 1 | `bool is_valid_family(NodeFamily family) { return family_is_valid(family); }` |
| `symmath::is_valid_subtype` | `src/core/node/node_identity.cpp:175` | 3 | `bool is_valid_subtype(NodeFamily family, std::uint16_t subtype) {` |
| `symmath::is_valid` | `src/core/node/node_identity.cpp:179` | 3 | `bool is_valid(NodeIdentity identity) {` |
| `symmath::is_reserved_identity` | `src/core/node/node_identity.cpp:183` | 17 | `bool is_reserved_identity(NodeIdentity identity) {` |
| `symmath::is_constructible_identity` | `src/core/node/node_identity.cpp:201` | 3 | `bool is_constructible_identity(NodeIdentity identity) {` |
| `symmath::numeric_properties` | `src/core/node/node_properties.cpp:11` | 17 | `NodeProperty numeric_properties(NumericNodeType subtype) {` |
| `symmath::atomic_properties` | `src/core/node/node_properties.cpp:29` | 11 | `NodeProperty atomic_properties(AtomicNodeType subtype) {` |
| `symmath::algebraic_properties` | `src/core/node/node_properties.cpp:41` | 19 | `NodeProperty algebraic_properties(AlgebraicNodeType subtype) {` |
| `symmath::functional_properties` | `src/core/node/node_properties.cpp:61` | 14 | `NodeProperty functional_properties(FunctionalNodeType subtype) {` |
| `symmath::evaluation_properties` | `src/core/node/node_properties.cpp:76` | 13 | `NodeProperty evaluation_properties(EvaluationNodeType subtype) {` |
| `symmath::structural_properties` | `src/core/node/node_properties.cpp:90` | 13 | `NodeProperty structural_properties(StructuralNodeType subtype) {` |
| `symmath::calculus_properties` | `src/core/node/node_properties.cpp:104` | 18 | `NodeProperty calculus_properties(CalculusNodeType subtype) {` |
| `symmath::linear_algebra_properties` | `src/core/node/node_properties.cpp:123` | 10 | `NodeProperty linear_algebra_properties(LinearAlgebraNodeType subtype) {` |
| `symmath::logic_properties` | `src/core/node/node_properties.cpp:134` | 12 | `NodeProperty logic_properties(LogicNodeType subtype) {` |
| `symmath::getNodeProperties` | `src/core/node/node_properties.cpp:149` | 31 | `NodeProperty getNodeProperties(NodeIdentity identity) {` |
| `symmath::hasProperty` | `src/core/node/node_properties.cpp:181` | 4 | `bool hasProperty(NodeIdentity identity, NodeProperty property) {` |
| `symmath::is_list_of` | `src/core/node_invariants.cpp:16` | 3 | `bool is_list_of(const Expression& expression, std::size_t count) {` |
| `symmath::hold_mode_is_typed` | `src/core/node_invariants.cpp:20` | 12 | `bool hold_mode_is_typed(const Expression& expression) {` |
| `symmath::invariants_hold` | `src/core/node_invariants.cpp:33` | 150 | `bool invariants_hold(const Expression& expression) {` |
| `symmath::node_invariants_hold` | `src/core/node_invariants.cpp:186` | 4 | `bool node_invariants_hold(const Expression& expression) {` |
| `symmath::invariant_violation` | `src/core/node_invariants.cpp:191` | 4 | `const char* invariant_violation(const Expression& expression) {` |
| `symmath::hold_kind_name` | `src/core/nodes.cpp:15` | 9 | `const char* hold_kind_name(HoldKind kind) {` |
| `symmath::hold` | `src/core/nodes.cpp:24` | 9 | `Expression hold(HoldKind kind, const std::vector<Expression>& arguments) {` |
| `symmath::hold_kind_of` | `src/core/nodes.cpp:34` | 12 | `HoldKind hold_kind_of(const Expression& expression) {` |
| `symmath::is_held` | `src/core/nodes.cpp:47` | 3 | `bool is_held(const Expression& expression) {` |
| `symmath::list` | `src/core/nodes.cpp:50` | 3 | `Expression list(std::initializer_list<Expression> elements) {` |
| `symmath::list` | `src/core/nodes.cpp:54` | 5 | `Expression list(const std::vector<Expression>& elements) {` |
| `symmath::is_list` | `src/core/nodes.cpp:60` | 3 | `bool is_list(const Expression& expression) {` |
| `symmath::rebuild` | `src/core/nodes.cpp:64` | 5 | `Expression rebuild(NodeIdentity head, const std::vector<Expression>& arguments) {` |
| `symmath::derivative_term` | `src/core/nodes.cpp:70` | 15 | `Expression derivative_term(const Expression& function_term, const std::vector<long long>& orders) {` |
| `symmath::is_derivative` | `src/core/nodes.cpp:86` | 3 | `bool is_derivative(const Expression& expression) {` |
| `symmath::positive_infinity` | `src/core/nodes.cpp:100` | 1 | `Expression positive_infinity() { return make_extended(ExtendedKind::PosInfinity); }` |
| `symmath::negative_infinity` | `src/core/nodes.cpp:101` | 1 | `Expression negative_infinity() { return make_extended(ExtendedKind::NegInfinity); }` |
| `symmath::complex_infinity` | `src/core/nodes.cpp:102` | 1 | `Expression complex_infinity() { return make_extended(ExtendedKind::ComplexInfinity); }` |
| `symmath::indeterminate` | `src/core/nodes.cpp:103` | 1 | `Expression indeterminate() { return make_extended(ExtendedKind::Indeterminate); }` |
| `symmath::is_extended` | `src/core/nodes.cpp:105` | 3 | `bool is_extended(const Expression& expression) {` |
| `symmath::extended_kind_of` | `src/core/nodes.cpp:109` | 4 | `ExtendedKind extended_kind_of(const Expression& expression) {` |
| `symmath::is_custom_function` | `src/core/nodes.cpp:156` | 4 | `bool is_custom_function(const Expression& expression) {` |
| `symmath::custom_function_name` | `src/core/nodes.cpp:166` | 4 | `Identifier custom_function_name(const Expression& expression) {` |
| `symmath::inactive` | `src/core/nodes.cpp:171` | 5 | `Expression inactive(const Expression& expression) {` |
| `symmath::is_inactive` | `src/core/nodes.cpp:177` | 3 | `bool is_inactive(const Expression& expression) {` |
| `symmath::piecewise` | `src/core/nodes.cpp:181` | 9 | `Expression piecewise(const std::vector<Expression>& condition_value_pairs, const Expression& otherwise) {` |
| `symmath::is_piecewise` | `src/core/nodes.cpp:191` | 3 | `bool is_piecewise(const Expression& expression) {` |
| `symmath::apply_to_args` | `src/core/nodes.cpp:195` | 5 | `Expression apply_to_args(const Expression& function_term, const Expression& target) {` |
| `symmath::cond_equal` | `src/core/nodes.cpp:226` | 3 | `Expression cond_equal(const Expression& left, const Expression& right) {` |
| `symmath::cond_not_equal` | `src/core/nodes.cpp:230` | 3 | `Expression cond_not_equal(const Expression& left, const Expression& right) {` |
| `symmath::cond_less` | `src/core/nodes.cpp:234` | 3 | `Expression cond_less(const Expression& left, const Expression& right) {` |
| `symmath::cond_greater` | `src/core/nodes.cpp:238` | 3 | `Expression cond_greater(const Expression& left, const Expression& right) {` |
| `symmath::cond_leq` | `src/core/nodes.cpp:247` | 3 | `Expression cond_leq(const Expression& left, const Expression& right) {` |
| `symmath::cond_and` | `src/core/nodes.cpp:251` | 3 | `Expression cond_and(std::initializer_list<Expression> operands) {` |
| `symmath::cond_or` | `src/core/nodes.cpp:255` | 3 | `Expression cond_or(std::initializer_list<Expression> operands) {` |
| `symmath::cond_not` | `src/core/nodes.cpp:259` | 3 | `Expression cond_not(const Expression& operand) {` |
| `symmath::is_conditional` | `src/core/nodes.cpp:263` | 4 | `bool is_conditional(const Expression& expression) {` |
| `symmath::relation_kind_of` | `src/core/nodes.cpp:268` | 5 | `std::optional<RelationKind> relation_kind_of(const Expression& expression) {` |
| `symmath::logic_op_of` | `src/core/nodes.cpp:274` | 5 | `std::optional<RelationKind> logic_op_of(const Expression& expression) {` |
| `symmath::boolean_literal` | `src/core/nodes.cpp:280` | 5 | `Expression boolean_literal(bool value) {` |
| `symmath::is_boolean` | `src/core/nodes.cpp:286` | 3 | `bool is_boolean(const Expression& expression) {` |
| `symmath::bool_value_of` | `src/core/nodes.cpp:290` | 3 | `bool bool_value_of(const Expression& expression) {` |
| `symmath::make_sum` | `src/core/nodes.cpp:294` | 7 | `Expression make_sum(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `symmath::make_product` | `src/core/nodes.cpp:302` | 7 | `Expression make_product(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper) {` |
| `symmath::integral_term` | `src/core/nodes.cpp:310` | 6 | `Expression integral_term(const Expression& integrand, const Expression& variable) {` |
| `symmath::limit_term` | `src/core/nodes.cpp:317` | 6 | `Expression limit_term(const Expression& expression, const Expression& variable) {` |
| `symmath::is_limit` | `src/core/nodes.cpp:324` | 3 | `bool is_limit(const Expression& expression) {` |
| `symmath::integral_term` | `src/core/nodes.cpp:328` | 9 | `Expression integral_term(const Expression& integrand, const Expression& variable, const Expression& lower, const Expression& upper) {` |
| `symmath::series_term` | `src/core/nodes.cpp:338` | 9 | `Expression series_term(const Expression& expression, const Expression& variable, const Expression& expansion_point, long long order) {` |
| `symmath::matrix_node` | `src/core/nodes.cpp:348` | 5 | `Expression matrix_node(const std::vector<std::vector<Expression>>& rows) {` |
| `symmath::is_matrix_node` | `src/core/nodes.cpp:354` | 3 | `bool is_matrix_node(const Expression& expression) {` |
| `symmath::root_of` | `src/core/nodes.cpp:358` | 6 | `Expression root_of(const Expression& polynomial, long long index) {` |
| `symmath::is_root_object` | `src/core/nodes.cpp:365` | 3 | `bool is_root_object(const Expression& expression) {` |
| `symmath::numeric_kind_name` | `src/core/numeric_core.cpp:15` | 8 | `const char* numeric_kind_name(NumericKind kind) {` |
| `symmath::numeric_origin_of` | `src/core/numeric_core.cpp:35` | 3 | `NumericOrigin numeric_origin_of(const NumericValue& value) {` |
| `NumericValue::NumericValue` | `src/core/numeric_core.cpp:44` | 1 | `NumericValue::NumericValue(long long value) : storage_(Rational(value)) {}` |
| `NumericValue::NumericValue` | `src/core/numeric_core.cpp:46` | 1 | `NumericValue::NumericValue(Rational value) : storage_(std::move(value)) {}` |
| `NumericValue::NumericValue` | `src/core/numeric_core.cpp:48` | 1 | `NumericValue::NumericValue(double value) : storage_(value) {}` |
| `NumericValue::integer` | `src/core/numeric_core.cpp:50` | 1 | `NumericValue NumericValue::integer(long long value) { return NumericValue(value); }` |
| `NumericValue::rational` | `src/core/numeric_core.cpp:52` | 1 | `NumericValue NumericValue::rational(Rational value) { return NumericValue(std::move(value)); }` |
| `NumericValue::machine` | `src/core/numeric_core.cpp:54` | 1 | `NumericValue NumericValue::machine(double value) { return NumericValue(value); }` |
| `NumericValue::kind` | `src/core/numeric_core.cpp:69` | 1 | `NumericKind NumericValue::kind() const { return derived_kind(storage_); }` |
| `NumericValue::to_rational` | `src/core/numeric_core.cpp:71` | 5 | `std::optional<Rational> NumericValue::to_rational() const {` |
| `symmath::numeric_sub` | `src/core/numeric_core.cpp:117` | 8 | `std::optional<NumericValue> numeric_sub(const NumericValue& left, const NumericValue& right) {` |
| `symmath::numeric_mul` | `src/core/numeric_core.cpp:126` | 8 | `std::optional<NumericValue> numeric_mul(const NumericValue& left, const NumericValue& right) {` |
| `symmath::numeric_div` | `src/core/numeric_core.cpp:135` | 19 | `std::optional<NumericValue> numeric_div(const NumericValue& left, const NumericValue& right) {` |
| `symmath::numeric_neg` | `src/core/numeric_core.cpp:155` | 8 | `std::optional<NumericValue> numeric_neg(const NumericValue& value) {` |
| `symmath::numeric_accepts` | `src/core/numeric_core.cpp:164` | 8 | `NumericFacadeBoundary numeric_accepts(const Rational& exact) {` |
| `symmath::numeric_refusal_name` | `src/core/numeric_core.cpp:175` | 9 | `const char* numeric_refusal_name(NumericRefusal refusal) {` |
| `symmath::numeric_from_expression` | `src/core/numeric_core.cpp:185` | 108 | `NumericFromExpression numeric_from_expression(const Expression& expression) {` |
| `symmath::expression_from_numeric` | `src/core/numeric_core.cpp:294` | 13 | `std::optional<Expression> expression_from_numeric(const NumericValue& value) {` |
| `symmath::recognize_rational` | `src/core/numeric_core.cpp:310` | 83 | `RationalRecognition recognize_rational(double value, double tolerance, long long max_denominator) {` |
| `Numeric::to_string` | `src/core/numeric_value.cpp:11` | 5 | `std::string Numeric::to_string(unsigned decimals) const {` |
| `symmath::proof_origin_name` | `src/core/proof_origin.cpp:8` | 12 | `const char* proof_origin_name(ProofOrigin origin) {` |
| `Rational::Rational` | `src/core/rational_value.cpp:12` | 1 | `Rational::Rational(const Rational&) = default;` |
| `Rational::Rational` | `src/core/rational_value.cpp:13` | 1 | `Rational::Rational(Rational&&) = default;` |
| `symmath::operator=` | `src/core/rational_value.cpp:14` | 1 | `Rational& Rational::operator=(const Rational&) = default;` |
| `symmath::operator=` | `src/core/rational_value.cpp:15` | 1 | `Rational& Rational::operator=(Rational&&) = default;` |
| `Rational::is_zero` | `src/core/rational_value.cpp:21` | 1 | `bool Rational::is_zero() const { return numerator_.is_zero(); }` |
| `Rational::is_one` | `src/core/rational_value.cpp:22` | 3 | `bool Rational::is_one() const {` |
| `Rational::is_negative` | `src/core/rational_value.cpp:25` | 1 | `bool Rational::is_negative() const { return numerator_.is_negative(); }` |
| `Rational::is_integer` | `src/core/rational_value.cpp:26` | 1 | `bool Rational::is_integer() const { return denominator_ == Integer{1}; }` |
| `Rational::sign` | `src/core/rational_value.cpp:27` | 1 | `int Rational::sign() const { return numerator_.sign(); }` |
| `symmath::operator==` | `src/core/rational_value.cpp:29` | 3 | `bool operator==(const Rational& a, const Rational& b) {` |
| `symmath::operator!=` | `src/core/rational_value.cpp:32` | 1 | `bool operator!=(const Rational& a, const Rational& b) { return !(a == b); }` |
| `Rational::Rational` | `src/core/rational_value.cpp:41` | 17 | `Rational::Rational(const Integer& numerator, const Integer& denominator) {` |
| `symmath::igcd` | `src/core/rational_value.cpp:64` | 1 | `Integer igcd(const Integer& a, const Integer& b) { return gcd(a, b); }` |
| `symmath::operator<<` | `src/core/rational_value.cpp:67` | 4 | `std::ostream& operator<<(std::ostream& os, const Rational& value) {` |
| `Rational::numerator` | `src/core/rational_value.cpp:78` | 1 | `SYMMATH_API const Integer& Rational::numerator() const { return numerator_; }` |
| `Rational::denominator` | `src/core/rational_value.cpp:80` | 1 | `SYMMATH_API const Integer& Rational::denominator() const { return denominator_; }` |
| `symmath::operator<=` | `src/core/rational_value.cpp:82` | 1 | `SYMMATH_API bool operator<=(const Rational& a, const Rational& b) { return !(b < a); }` |
| `symmath::operator>` | `src/core/rational_value.cpp:84` | 1 | `SYMMATH_API bool operator>(const Rational& a, const Rational& b) { return b < a; }` |
| `symmath::operator>=` | `src/core/rational_value.cpp:86` | 1 | `SYMMATH_API bool operator>=(const Rational& a, const Rational& b) { return !(a < b); }` |
| `std::denominator` | `src/core/rational_value.cpp:92` | 1 | `(std::hash<symmath::Integer>{}(value.denominator()) << 1u);` |
| `symmath::fn_kind_index` | `src/core/serialization.cpp:21` | 13 | `std::size_t fn_kind_index(FnKind kind) {` |
| `symmath::fn_kind_from_index` | `src/core/serialization.cpp:35` | 11 | `std::optional<FnKind> fn_kind_from_index(std::size_t index) {` |
| `symmath::append_payload` | `src/core/serialization.cpp:47` | 116 | `void append_payload(std::string& out, const Expression& expression) {` |
| `symmath::append_node` | `src/core/serialization.cpp:164` | 14 | `void append_node(std::string& out, const Expression& expression) {` |
| `symmath::Parser::skip_ws` | `src/core/serialization.cpp:182` | 3 | `void skip_ws() {` |
| `symmath::Parser::consume` | `src/core/serialization.cpp:185` | 8 | `bool consume(char c) {` |
| `symmath::Parser::read_token` | `src/core/serialization.cpp:193` | 8 | `std::string_view read_token() {` |
| `symmath::parse_decimal_integer` | `src/core/serialization.cpp:203` | 9 | `bool parse_decimal_integer(std::string_view text, Integer& out) {` |
| `symmath::parse_index` | `src/core/serialization.cpp:213` | 10 | `bool parse_index(std::string_view text, std::size_t& out) {` |
| `symmath::parse_identifier_payload` | `src/core/serialization.cpp:224` | 11 | `bool parse_identifier_payload(std::string_view token, Identifier& out) {` |
| `symmath::parse_node` | `src/core/serialization.cpp:236` | 232 | `std::optional<Expression> parse_node(Parser& parser, int depth = 0) {` |
| `symmath::serialize_expression` | `src/core/serialization.cpp:471` | 5 | `std::string serialize_expression(const Expression& expression) {` |
| `symmath::deserialize_expression` | `src/core/serialization.cpp:477` | 8 | `std::optional<Expression> deserialize_expression(std::string_view text) {` |
| `symmath::is_symbol` | `src/core/symbol.cpp:6` | 3 | `bool is_symbol(const Expression& expression) {` |
| `symmath::symbol_of` | `src/core/symbol.cpp:10` | 3 | `Identifier symbol_of(const Expression& expression) {` |
| `symmath::reject` | `src/core/trap.cpp:34` | 1 | `void reject(const char* context) { trap(context, 0); }` |
| `symmath::reject` | `src/core/trap.cpp:36` | 4 | `void reject(std::string_view context) {` |
| `symmath::reject_overflow` | `src/core/trap.cpp:41` | 1 | `void reject_overflow(const char* context) { trap(context, 1); }` |

## engine (98)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::apply_term` | `src/engine/composition.cpp:326` | 8 | `ExprFunction apply_term(const Expression& function_term) {` |
| `symmath::apply_term_report` | `src/engine/composition.cpp:335` | 18 | `CompositionOutcome apply_term_report(const Expression& function_term, const Expression& argument) {` |
| `symmath::map_terms` | `src/engine/composition.cpp:354` | 3 | `std::optional<Expression> map_terms(const Expression& expression, ExprFunction function) {` |
| `symmath::map_at_levels` | `src/engine/composition.cpp:358` | 24 | `std::optional<Expression> map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels) {` |
| `symmath::compose` | `src/engine/composition.cpp:383` | 8 | `std::optional<Expression> compose(const Expression& expression, const std::initializer_list<ExprFunction>& steps) {` |
| `symmath::compose_functions` | `src/engine/composition.cpp:392` | 5 | `ExprFunction compose_functions(ExprFunction outer, ExprFunction inner) {` |
| `symmath::nest` | `src/engine/composition.cpp:398` | 6 | `Expression nest(const Expression& expression, long long times, ExprFunction function) {` |
| `symmath::nest_list` | `src/engine/composition.cpp:405` | 7 | `std::vector<Expression> nest_list(const Expression& expression, long long times, ExprFunction function) {` |
| `symmath::nest_while` | `src/engine/composition.cpp:413` | 4 | `Expression nest_while(const Expression& expression, ExpressionPredicate keep_going, ExprFunction function) {` |
| `symmath::nest_while_report` | `src/engine/composition.cpp:418` | 4 | `CompositionOutcome nest_while_report(const Expression& expression, ExpressionPredicate keep_going, ExprFunction function) {` |
| `symmath::fold_left` | `src/engine/composition.cpp:423` | 6 | `Expression fold_left(const Expression& initial, const std::vector<Expression>& elements, ExprBinary operation) {` |
| `symmath::compose_report` | `src/engine/composition.cpp:496` | 4 | `CompositionOutcome compose_report(const Expression& expression, const std::initializer_list<ExprFunction>& steps) {` |
| `symmath::nest_list_report` | `src/engine/composition.cpp:501` | 4 | `CompositionOutcome nest_list_report(const Expression& expression, long long times, ExprFunction function, std::vector<Expression>& history) {` |
| `symmath::fold_left_report` | `src/engine/composition.cpp:506` | 5 | `CompositionOutcome fold_left_report(const Expression& initial, const std::vector<Expression>& elements, ExprBinary operation) {` |
| `symmath::fixed_point` | `src/engine/composition.cpp:512` | 3 | `Expression fixed_point(const Expression& expression, ExprFunction function) {` |
| `symmath::fixed_point_report` | `src/engine/composition.cpp:516` | 3 | `CompositionOutcome fixed_point_report(const Expression& expression, ExprFunction function) {` |
| `symmath::select_subexpressions` | `src/engine/composition.cpp:520` | 6 | `std::vector<Expression> select_subexpressions(const Expression& expression, ExpressionPredicate predicate) {` |
| `symmath::try_select_subexpressions` | `src/engine/composition.cpp:527` | 11 | `bool try_select_subexpressions(const Expression& expression, ExpressionPredicate predicate, std::vector<Expression>& matches, FrontierReport& report) {` |
| `symmath::try_select_subexpressions` | `src/engine/composition.cpp:548` | 11 | `bool try_select_subexpressions(const Expression& expression, const Pattern& pattern, std::vector<Expression>& matches, FrontierReport& report) {` |
| `symmath::map_thread` | `src/engine/composition.cpp:560` | 7 | `std::optional<Expression> map_thread(ExprMultiFunction function, const std::initializer_list<Expression>& operand_lists) {` |
| `symmath::try_map_thread` | `src/engine/composition.cpp:568` | 14 | `bool try_map_thread(ExprMultiFunction function, const std::initializer_list<Expression>& operand_lists, std::vector<Expression>& results, FrontierReport& report) {` |
| `symmath::map_list` | `src/engine/composition.cpp:620` | 6 | `std::optional<Expression> map_list(ExprFunction fn, const Expression& seq) {` |
| `symmath::try_map_list` | `src/engine/composition.cpp:627` | 11 | `bool try_map_list(ExprFunction fn, const Expression& seq, std::vector<Expression>& results, FrontierReport& report) {` |
| `symmath::map_term` | `src/engine/composition.cpp:639` | 10 | `std::optional<Expression> map_term(const Expression& function_term, const Expression& seq) {` |
| `symmath::apply_fn` | `src/engine/composition.cpp:650` | 5 | `std::optional<Expression> apply_fn(const Expression& function_term, const Expression& args) {` |
| `symmath::try_apply_fn` | `src/engine/composition.cpp:656` | 16 | `bool try_apply_fn(const Expression& function_term, const Expression& args, FrontierReport& report) {` |
| `symmath::evaluation_strategy_name` | `src/engine/definitions.cpp:226` | 8 | `const char* evaluation_strategy_name(EvaluationStrategy strategy) {` |
| `symmath::rule_immediate` | `src/engine/definitions.cpp:235` | 9 | `RewriteRule rule_immediate(RuleId id, Pattern left, const Expression& replacement) {` |
| `symmath::rule_delayed` | `src/engine/definitions.cpp:245` | 9 | `RewriteRule rule_delayed(RuleId id, Pattern left, std::function<Expression(const MatchResult&)> builder) {` |
| `RewriteTable::with_rule` | `src/engine/definitions.cpp:255` | 12 | `RewriteTable RewriteTable::with_rule(const Identifier& subject, RewriteRule rule) const {` |
| `RewriteTable::rules_for` | `src/engine/definitions.cpp:268` | 5 | `std::vector<RewriteRule> RewriteTable::rules_for(const Identifier& subject) const {` |
| `symmath::rewrite` | `src/engine/definitions.cpp:286` | 4 | `RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table) {` |
| `symmath::rewrite` | `src/engine/definitions.cpp:291` | 6 | `RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table, const RewriteOptions& options) {` |
| `symmath::rewrite` | `src/engine/definitions.cpp:298` | 4 | `RewriteOutcome rewrite(const Expression& expression, const RewriteTable& table, const RewriteOptions& options, LevelSpec levels) {` |
| `symmath::limit_exceeded_name` | `src/engine/limits.cpp:14` | 10 | `const char* limit_exceeded_name(LimitExceeded reason) {` |
| `symmath::default_limits` | `src/engine/limits.cpp:25` | 1 | `ResourceLimits default_limits() { return g_default_limits; }` |
| `symmath::set_default_limits` | `src/engine/limits.cpp:27` | 1 | `void set_default_limits(const ResourceLimits& limits) { g_default_limits = limits; }` |
| `ResourceLimits::exceeds` | `src/engine/limits.cpp:36` | 1 | `SYMMATH_API bool ResourceLimits::exceeds(std::size_t nodes) const { return nodes > max_nodes; }` |
| `ResourceLimits::exceeds_memory` | `src/engine/limits.cpp:38` | 3 | `SYMMATH_API bool ResourceLimits::exceeds_memory(std::size_t estimated_bytes) const {` |
| `ResourceLimits::exceeds_memory_estimate` | `src/engine/limits.cpp:42` | 3 | `SYMMATH_API bool ResourceLimits::exceeds_memory_estimate(std::size_t footprint_bytes) const {` |
| `symmath::pattern_kind_name` | `src/engine/patterns.cpp:46` | 18 | `const char* pattern_kind_name(PatternKind kind) {` |
| `symmath::any` | `src/engine/patterns.cpp:65` | 5 | `Pattern any() {` |
| `symmath::of_type` | `src/engine/patterns.cpp:71` | 6 | `Pattern of_type(NodeIdentity target) {` |
| `symmath::variable` | `src/engine/patterns.cpp:78` | 6 | `Pattern variable(Identifier name) {` |
| `symmath::conditional` | `src/engine/patterns.cpp:85` | 8 | `Pattern conditional(Pattern inner, const NamedPredicate& predicate) {` |
| `symmath::alternative` | `src/engine/patterns.cpp:94` | 6 | `Pattern alternative(std::initializer_list<Pattern> branches) {` |
| `symmath::optional` | `src/engine/patterns.cpp:101` | 7 | `Pattern optional(Pattern inner, Expression fallback) {` |
| `symmath::sequence_any` | `src/engine/patterns.cpp:109` | 5 | `Pattern sequence_any() {` |
| `symmath::satisfying` | `src/engine/patterns.cpp:115` | 7 | `Pattern satisfying(const NamedPredicate& predicate) {` |
| `symmath::headed` | `src/engine/patterns.cpp:123` | 7 | `Pattern headed(Identifier head, std::initializer_list<Pattern> args) {` |
| `symmath::literal` | `src/engine/patterns.cpp:131` | 6 | `Pattern literal(Expression value) {` |
| `symmath::named` | `src/engine/patterns.cpp:138` | 7 | `Pattern named(Identifier name, Pattern inner) {` |
| `symmath::except` | `src/engine/patterns.cpp:146` | 6 | `Pattern except(Pattern exception) {` |
| `symmath::except` | `src/engine/patterns.cpp:153` | 7 | `Pattern except(Pattern exception, Pattern inner) {` |
| `symmath::sequence` | `src/engine/patterns.cpp:161` | 11 | `Pattern sequence(Pattern element, long long min_count, long long max_count, Identifier name, bool longest) {` |
| `symmath::sequence_one_or_more` | `src/engine/patterns.cpp:173` | 3 | `Pattern sequence_one_or_more(Pattern element, Identifier name, bool longest) {` |
| `symmath::sequence_zero_or_more` | `src/engine/patterns.cpp:177` | 3 | `Pattern sequence_zero_or_more(Pattern element, Identifier name, bool longest) {` |
| `symmath::repeated` | `src/engine/patterns.cpp:181` | 4 | `Pattern repeated(Pattern element, long long min_count, long long max_count, Identifier name, bool longest) {` |
| `symmath::pattern_equality` | `src/engine/patterns.cpp:203` | 11 | `PatternEquality pattern_equality(const Pattern& left, const Pattern& right) {` |
| `symmath::pattern_equality_name` | `src/engine/patterns.cpp:215` | 8 | `const char* pattern_equality_name(PatternEquality equality) {` |
| `symmath::match_node` | `src/engine/patterns.cpp:273` | 1 | `bool match_node(const Expression& expression, const Pattern& pattern, Bindings& bindings);` |
| `symmath::match_parts` | `src/engine/patterns.cpp:374` | 2 | `bool match_parts(const std::vector<Expression>& args, std::size_t ai, const std::vector<Pattern>& parts, std::size_t pi, Bindings& bindings);` |
| `MatchResult::bind` | `src/engine/patterns.cpp:519` | 4 | `void MatchResult::bind(Identifier name, Expression value) {` |
| `MatchResult::has` | `src/engine/patterns.cpp:524` | 6 | `bool MatchResult::has(const Identifier& name) const {` |
| `MatchResult::bound` | `src/engine/patterns.cpp:531` | 5 | `std::optional<Expression> MatchResult::bound(const Identifier& name) const {` |
| `symmath::match_with_bindings` | `src/engine/patterns.cpp:547` | 5 | `MatchResult match_with_bindings(const Expression& expression, const Pattern& pattern) {` |
| `symmath::match` | `src/engine/patterns.cpp:553` | 3 | `bool match(const Expression& expression, const Pattern& pattern) {` |
| `symmath::match_flat_parts` | `src/engine/patterns.cpp:560` | 18 | `bool match_flat_parts(const std::vector<Expression>& args, const std::vector<bool>& used, const std::vector<Pattern>& parts, std::size_t part_idx, Bindings& bindings) {` |
| `symmath::match_flat` | `src/engine/patterns.cpp:580` | 13 | `std::optional<MatchResult> match_flat(const Expression& expression, const Pattern& pattern) {` |
| `symmath::replace_list_walk` | `src/engine/patterns.cpp:595` | 7 | `void replace_list_walk(const Expression& expression, const Pattern& pattern, std::vector<MatchResult>& out) {` |
| `symmath::replace_list` | `src/engine/patterns.cpp:604` | 5 | `std::vector<MatchResult> replace_list(const Expression& expression, const Pattern& pattern) {` |
| `symmath::replace_all` | `src/engine/patterns.cpp:727` | 3 | `Expression replace_all(const Expression& expression, const std::initializer_list<RewriteRule>& rules) {` |
| `symmath::replace_part` | `src/engine/patterns.cpp:782` | 8 | `Result<Expression> replace_part(const Expression& expression, const Index& index, const Expression& replacement) {` |
| `symmath::replace_at_levels` | `src/engine/patterns.cpp:791` | 4 | `Expression replace_at_levels(const Expression& expression, const std::initializer_list<RewriteRule>& rules, LevelSpec levels) {` |
| `symmath::apply_at_levels` | `src/engine/patterns.cpp:796` | 6 | `Expression apply_at_levels(const Expression& function_term, const Expression& expression, LevelSpec levels) {` |
| `symmath::format` | `src/engine/patterns.cpp:803` | 14 | `std::string format(const MatchResult& result) {` |
| `symmath::without` | `src/engine/rules.cpp:307` | 1 | `without(e.args(), [drop](const Expression& f) { return drop(f); });` |
| `RuleSet::with_rule` | `src/engine/rules.cpp:568` | 5 | `RuleSet RuleSet::with_rule(Rule rule) const {` |
| `symmath::algebraic_rules` | `src/engine/rules.cpp:574` | 3 | `RuleSet algebraic_rules() {` |
| `symmath::polynomial_rules` | `src/engine/rules.cpp:578` | 1 | `RuleSet polynomial_rules() { return RuleSet({pow_one_rule(), pow_zero_rule()}); }` |
| `symmath::rational_rules` | `src/engine/rules.cpp:580` | 1 | `RuleSet rational_rules() { return RuleSet({reciprocal_cancel_rule()}); }` |
| `symmath::trigonometric_rules` | `src/engine/rules.cpp:582` | 5 | `RuleSet trigonometric_rules() {` |
| `symmath::complex_rules` | `src/engine/rules.cpp:588` | 1 | `RuleSet complex_rules() { return RuleSet({complex_real_rule()}); }` |
| `symmath::special_function_rules` | `src/engine/rules.cpp:590` | 5 | `RuleSet special_function_rules() {` |
| `symmath::operator\|` | `src/engine/rules.cpp:609` | 1 | `RuleSet operator\|(const RuleSet& left, const RuleSet& right) { return union_of(left, right); }` |
| `symmath::transformation_rules` | `src/engine/rules.cpp:611` | 5 | `RuleSet transformation_rules(std::initializer_list<RuleSet> sets) {` |
| `symmath::stop_reason_name` | `src/engine/rules.cpp:617` | 13 | `const char* stop_reason_name(StopReason reason) {` |
| `symmath::transform` | `src/engine/rules.cpp:637` | 4 | `TransformResult transform(const Expression& expression, const RuleSet& rules) {` |
| `symmath::transform` | `src/engine/rules.cpp:642` | 4 | `TransformResult transform(const Expression& expression, const RuleSet& rules, const TransformOptions& options) {` |
| `symmath::transform` | `src/engine/rules.cpp:647` | 50 | `TransformResult transform(const Expression& expression, const RuleSet& rules, const TransformOptions& options, const Assumptions& assumptions) {` |
| `symmath::declared_operations` | `src/engine/status.cpp:34` | 28 | `std::vector<Operation> declared_operations() {` |
| `symmath::operation_name` | `src/engine/status.cpp:63` | 104 | `const char* operation_name(Operation operation) {` |
| `symmath::operation_is_stub` | `src/engine/status.cpp:167` | 129 | `bool operation_is_stub(Operation operation) {` |
| `symmath::subst_node` | `src/engine/term_apply.cpp:54` | 1 | `Expression subst_node(const Expression& expression, SubstituteCtx& ctx);` |
| `symmath::beta_reduce` | `src/engine/term_apply.cpp:241` | 3 | `Expression beta_reduce(const Expression& application) {` |
| `symmath::term_apply` | `src/engine/term_apply.cpp:245` | 11 | `std::optional<Expression> term_apply(const Expression& function_term, const Expression& argument) {` |
| `symmath::term_apply_outcome` | `src/engine/term_apply.cpp:257` | 15 | `TermApplyOutcome term_apply_outcome(const Expression& function_term, const Expression& argument) {` |
| `symmath::level_spec_equal` | `src/engine/traversal.cpp:6` | 3 | `bool level_spec_equal(const LevelSpec& left, const LevelSpec& right) {` |

## inequalities (38)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::eval_double_add` | `src/inequalities/analysis.cpp:247` | 9 | `std::optional<double> eval_double_add(const Expression& expression) {` |
| `symmath::eval_double_mul` | `src/inequalities/analysis.cpp:257` | 9 | `std::optional<double> eval_double_mul(const Expression& expression) {` |
| `symmath::eval_double_pow` | `src/inequalities/analysis.cpp:267` | 7 | `std::optional<double> eval_double_pow(const Expression& expression) {` |
| `symmath::eval_double` | `src/inequalities/analysis.cpp:275` | 116 | `std::optional<double> eval_double(const Expression& expression) {` |
| `symmath::sign_name` | `src/inequalities/analysis.cpp:764` | 12 | `std::string_view sign_name(Sign sign) {` |
| `symmath::sign_implies` | `src/inequalities/analysis.cpp:777` | 23 | `bool sign_implies(Sign known, Sign wanted) {` |
| `symmath::sign_of` | `src/inequalities/analysis.cpp:801` | 3 | `Sign sign_of(const Expression& expression, const Assumptions& hypotheses) {` |
| `symmath::relation_verdict_name` | `src/inequalities/analysis.cpp:805` | 8 | `const char* relation_verdict_name(RelationVerdict verdict) {` |
| `symmath::verify_relation` | `src/inequalities/analysis.cpp:814` | 74 | `RelationWitness verify_relation(const Expression& relation, const std::vector<Replacement>& bindings) {` |
| `symmath::verify_constraint` | `src/inequalities/analysis.cpp:889` | 10 | `RelationWitness verify_constraint(const InequalityConstraint& constraint, const std::vector<Replacement>& bindings) {` |
| `symmath::relation_symbol` | `src/inequalities/inequality.cpp:9` | 11 | `std::string_view relation_symbol(Relation relation) {` |
| `symmath::relation_to_expression` | `src/inequalities/inequality.cpp:21` | 13 | `std::optional<Expression> relation_to_expression(Relation relation, const Expression& lhs, const Expression& rhs) {` |
| `symmath::relation_from_expression` | `src/inequalities/inequality.cpp:35` | 17 | `std::optional<Relation> relation_from_expression(const Expression& expression) {` |
| `symmath::relation_is_strict` | `src/inequalities/inequality.cpp:53` | 3 | `bool relation_is_strict(Relation relation) {` |
| `symmath::relation_reverse` | `src/inequalities/inequality.cpp:57` | 12 | `Relation relation_reverse(Relation relation) {` |
| `symmath::relation_negate` | `src/inequalities/inequality.cpp:70` | 11 | `Relation relation_negate(Relation relation) {` |
| `symmath::is_valid_constraint` | `src/inequalities/inequality.cpp:82` | 3 | `bool is_valid_constraint(const InequalityConstraint& constraint) {` |
| `symmath::make_constraint` | `src/inequalities/inequality.cpp:86` | 8 | `InequalityConstraint make_constraint(const Expression& lhs, Relation relation, const Expression& rhs) {` |
| `symmath::constraint_to_expression` | `src/inequalities/inequality.cpp:95` | 3 | `std::optional<Expression> constraint_to_expression(const InequalityConstraint& constraint) {` |
| `symmath::constraint_from_expression` | `src/inequalities/inequality.cpp:99` | 5 | `std::optional<InequalityConstraint> constraint_from_expression(const Expression& expression) {` |
| `symmath::system_from_expression` | `src/inequalities/inequality.cpp:140` | 21 | `std::optional<InequalitySystem> system_from_expression(const Expression& expression) {` |
| `symmath::system_to_expression` | `src/inequalities/inequality.cpp:162` | 19 | `std::optional<Expression> system_to_expression(const InequalitySystem& system) {` |
| `symmath::operator!=` | `src/inequalities/inequality.cpp:187` | 3 | `bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b) {` |
| `symmath::inequality_solve_impl` | `src/inequalities/inequality_solve.cpp:613` | 191 | `std::variant<InequalityReductionResult, const char*> inequality_solve_impl( const Expression& relation_node, const Expression& variable) {` |
| `symmath::reduce_inequality_system` | `src/inequalities/inequality_solve.cpp:1012` | 57 | `InequalityReductionResult reduce_inequality_system( const std::vector<Expression>& relations, const Expression& variable) {` |
| `symmath::reduce_inequality` | `src/inequalities/inequality_solve.cpp:1070` | 16 | `InequalityReductionResult reduce_inequality(const Expression& relation, const Expression& variable) {` |
| `symmath::transitive_chain` | `src/inequalities/transformations.cpp:90` | 18 | `RuleOutcome transitive_chain(const InequalityConstraint& first, const InequalityConstraint& second) {` |
| `symmath::add_both_sides` | `src/inequalities/transformations.cpp:109` | 11 | `RuleOutcome add_both_sides(const InequalityConstraint& constraint, const Expression& value) {` |
| `symmath::multiply_both_sides` | `src/inequalities/transformations.cpp:180` | 4 | `RuleOutcome multiply_both_sides(const InequalityConstraint& constraint, const Expression& multiplier, const Assumptions& hypotheses) {` |
| `symmath::divide_both_sides` | `src/inequalities/transformations.cpp:185` | 8 | `RuleOutcome divide_both_sides(const InequalityConstraint& constraint, const Expression& divisor, const Assumptions& hypotheses) {` |
| `symmath::combine_additive` | `src/inequalities/transformations.cpp:194` | 14 | `RuleOutcome combine_additive(const InequalityConstraint& first, const InequalityConstraint& second) {` |
| `symmath::combine_multiplicative` | `src/inequalities/transformations.cpp:209` | 32 | `RuleOutcome combine_multiplicative(const InequalityConstraint& first, const InequalityConstraint& second, const Assumptions& hypotheses) {` |
| `symmath::normalize_linear` | `src/inequalities/transformations.cpp:256` | 118 | `RuleOutcome normalize_linear(const InequalityConstraint& constraint, const Expression& var, const Assumptions& hypotheses) {` |
| `symmath::power_odd_exponent` | `src/inequalities/transformations.cpp:377` | 14 | `RuleOutcome power_odd_exponent(const InequalityConstraint& constraint, long long exponent) {` |
| `symmath::power_even_exponent` | `src/inequalities/transformations.cpp:392` | 32 | `RuleOutcome power_even_exponent(const InequalityConstraint& constraint, long long exponent, const Assumptions& hypotheses) {` |
| `symmath::reciprocal_transform` | `src/inequalities/transformations.cpp:425` | 24 | `RuleOutcome reciprocal_transform(const InequalityConstraint& constraint, const Assumptions& hypotheses) {` |
| `symmath::exp_monotone` | `src/inequalities/transformations.cpp:450` | 9 | `RuleOutcome exp_monotone(const InequalityConstraint& constraint) {` |
| `symmath::absolute_value_expansion` | `src/inequalities/transformations.cpp:460` | 70 | `RuleOutcome absolute_value_expansion(const InequalityConstraint& constraint, const Assumptions& hypotheses) {` |

## internal (21)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::identifier_in` | `src/internal/ast_args.cpp:335` | 5 | `bool identifier_in(const std::vector<Identifier>& ids, const Identifier& id) {` |
| `symmath::mentions_symbol_bound` | `src/internal/ast_args.cpp:455` | 47 | `bool mentions_symbol_bound(const Expression& expr, const Expression& symbol, const std::vector<Identifier>& bound) {` |
| `symmath::has_free_symbol_bound` | `src/internal/ast_args.cpp:502` | 32 | `bool has_free_symbol_bound(const Expression& expr, const std::vector<Identifier>& bound) {` |
| `symmath::mentions_symbol` | `src/internal/ast_args.cpp:536` | 3 | `bool mentions_symbol(const Expression& expr, const Expression& symbol) {` |
| `symmath::calculus_binder` | `src/internal/binders.hpp:21` | 127 | `inline bool calculus_binder(const Expression& expr, BinderInfo& out) {` |
| `symmath::new_node` | `src/internal/node_build.cpp:78` | 11 | `MutableNode new_node(NodeIdentity type) {` |
| `symmath::push_operand` | `src/internal/node_build.hpp:30` | 2 | `void push_operand(const MutableNode& node, const Expression& operand, const char* context);` |
| `symmath::internal::TwelfthMark::kTwelfthSin` | `src/internal/notable_angles.cpp:83` | 5 | `const TwelfthMark* kTwelfthSin() {` |
| `symmath::internal::TwelfthMark::kTwelfthCos` | `src/internal/notable_angles.cpp:88` | 5 | `const TwelfthMark* kTwelfthCos() {` |
| `symmath::internal::TwelfthMark::twelfth_value` | `src/internal/notable_angles.cpp:93` | 5 | `Expression twelfth_value(const TwelfthMark& mark) {` |
| `symmath::internal::TwelfthMark::twelfth_hit` | `src/internal/notable_angles.cpp:98` | 5 | `std::optional<Expression> twelfth_hit(const Rational& residue, const TwelfthMark* marks, int count) {` |
| `symmath::internal::TwelfthMark::twelfth_tan` | `src/internal/notable_angles.cpp:103` | 7 | `std::optional<Expression> twelfth_tan(const Rational& residue) {` |
| `symmath::append_args_key` | `src/internal/poly_canon.cpp:139` | 2 | `bool append_args_key(const Expression& expr, CanonBudget& budget, int depth, std::string& out);` |
| `symmath::canon_tower_read` | `src/internal/poly_canon.cpp:1067` | 8 | `canon_tower_read(const Expression& expr, const Rational& outer_exponent) {` |
| `symmath::canon_poly_div` | `src/internal/poly_canon.cpp:1100` | 11 | `canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, CanonBudget& budget) {` |
| `symmath::rat_of` | `src/internal/poly_canon.cpp:1291` | 2 | `std::optional<CanonRatForm> rat_of(const Expression& expr, const Assumptions& assumptions, CanonBudget& budget, CanonAtoms* registry);` |
| `symmath::canon_tower_read` | `src/internal/poly_canon.hpp:232` | 1 | `canon_tower_read(const Expression& expr, const Rational& outer_exponent);` |
| `symmath::canon_poly_div` | `src/internal/poly_canon.hpp:291` | 1 | `canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, CanonBudget& budget);` |
| `symmath::internal::poly_divrem_dense` | `src/internal/poly_divrem.hpp:41` | 32 | `poly_divrem_dense(const std::vector<Coeff>& a, const std::vector<Coeff>& b, Div div, Sub sub, Mul mul, IsZero is_zero, const Coeff& zero) {` |
| `symmath::atom_key_of` | `src/internal/rat_z.cpp:71` | 1 | `std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget);` |
| `symmath::special_value_rule` | `src/internal/special_values.cpp:581` | 28 | `std::optional<Expression> special_value_rule(const Expression& node) {` |

## linalg (63)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::RadicalSplit::route_residual_rational` | `src/linalg/eigen.cpp:879` | 2 | `bool route_residual_rational(const DensePoly& residual, const Expression& lambda, std::vector<Rational>* found);` |
| `symmath::eigensystem` | `src/linalg/eigen.cpp:983` | 38 | `EigenResult eigensystem(const Matrix& matrix, ClosedFormPolicy) {` |
| `symmath::characteristic_polynomial` | `src/linalg/eigen.cpp:1088` | 28 | `Result<Expression> characteristic_polynomial(const Matrix& matrix, const Expression& variable) {` |
| `symmath::diagonalize` | `src/linalg/eigen.cpp:1117` | 62 | `DiagonalizationReport diagonalize(const Matrix& matrix) {` |
| `symmath::constraint_sense_name` | `src/linalg/linear_programming.cpp:591` | 8 | `const char* constraint_sense_name(ConstraintSense sense) {` |
| `symmath::lp_status_name` | `src/linalg/linear_programming.cpp:600` | 9 | `const char* lp_status_name(LpStatus status) {` |
| `symmath::linear_programming` | `src/linalg/linear_programming.cpp:610` | 21 | `LpResult linear_programming(const LinearProgram& program, const LinalgOptions&) {` |
| `symmath::detail::build_standard_form` | `src/linalg/lp_detail.cpp:162` | 26 | `SimplexTableau build_standard_form(const RatGrid& a, const RatVec& rhs, const std::vector<ConstraintSense>& senses) {` |
| `symmath::detail::run_simplex` | `src/linalg/lp_detail.cpp:189` | 9 | `LpOutcome run_simplex(SimplexTableau& tableau, const RatVec& objective) {` |
| `symmath::detail::remove_artificials` | `src/linalg/lp_detail.cpp:199` | 18 | `void remove_artificials(SimplexTableau& tableau) {` |
| `symmath::detail::read_solution` | `src/linalg/lp_detail.cpp:218` | 8 | `std::optional<RatVec> read_solution(const SimplexTableau& tableau) {` |
| `symmath::detail::evaluate_objective` | `src/linalg/lp_detail.cpp:227` | 8 | `Rational evaluate_objective(const SimplexTableau& tableau, const RatVec& cost) {` |
| `Matrix::from_rows` | `src/linalg/matrix.cpp:74` | 16 | `Result<Matrix> Matrix::from_rows(const std::vector<Vector>& rows) {` |
| `Matrix::from_function` | `src/linalg/matrix.cpp:113` | 7 | `Result<Matrix> Matrix::from_function(long long rows, long long cols, const std::function<Expression(long long, long long)>& build) {` |
| `Matrix::identity` | `src/linalg/matrix.cpp:121` | 7 | `Result<Matrix> Matrix::identity(long long size) {` |
| `Matrix::diagonal` | `src/linalg/matrix.cpp:129` | 11 | `Matrix Matrix::diagonal(const Vector& entries) {` |
| `Matrix::at` | `src/linalg/matrix.cpp:141` | 6 | `Result<Expression> Matrix::at(long long row, long long column) const {` |
| `Matrix::try_at` | `src/linalg/matrix.cpp:148` | 5 | `std::optional<Expression> Matrix::try_at(long long row, long long column) const {` |
| `Matrix::with_entry` | `src/linalg/matrix.cpp:154` | 9 | `Result<Matrix> Matrix::with_entry(long long row, long long column, const Expression& value) const {` |
| `Matrix::block` | `src/linalg/matrix.cpp:164` | 40 | `Result<Matrix> Matrix::block(const Index& rows, const Index& columns) const {` |
| `Matrix::transpose` | `src/linalg/matrix.cpp:205` | 10 | `Matrix Matrix::transpose() const {` |
| `symmath::to_expression` | `src/linalg/matrix.cpp:216` | 16 | `Expression to_expression(const Matrix& matrix) {` |
| `symmath::try_matrix_report` | `src/linalg/matrix.cpp:269` | 12 | `MatrixReadReport try_matrix_report(const Expression& value) {` |
| `symmath::try_matrix` | `src/linalg/matrix.cpp:282` | 3 | `std::optional<Matrix> try_matrix(const Expression& value) {` |
| `symmath::matmul` | `src/linalg/matrix.cpp:286` | 16 | `Result<Matrix> matmul(const Matrix& left, const Matrix& right) {` |
| `symmath::matvec` | `src/linalg/matrix.cpp:303` | 17 | `Result<Vector> matvec(const Matrix& matrix, const Vector& vector) {` |
| `symmath::dot` | `src/linalg/matrix.cpp:321` | 11 | `Result<Expression> dot(const Vector& left, const Vector& right) {` |
| `symmath::trace` | `src/linalg/matrix.cpp:333` | 10 | `Result<Expression> trace(const Matrix& matrix) {` |
| `symmath::matrix_power` | `src/linalg/matrix.cpp:344` | 33 | `Result<Matrix> matrix_power(const Matrix& matrix, long long exponent) {` |
| `symmath::matrix_add` | `src/linalg/matrix.cpp:425` | 6 | `Result<Matrix> matrix_add(const Matrix& left, const Matrix& right) {` |
| `symmath::matrix_sub` | `src/linalg/matrix.cpp:432` | 8 | `Result<Matrix> matrix_sub(const Matrix& left, const Matrix& right) {` |
| `symmath::matrix_scale` | `src/linalg/matrix.cpp:441` | 8 | `Result<Matrix> matrix_scale(const Expression& scalar, const Matrix& matrix) {` |
| `symmath::matrix_negate` | `src/linalg/matrix.cpp:450` | 7 | `Result<Matrix> matrix_negate(const Matrix& matrix) {` |
| `symmath::commutator` | `src/linalg/matrix.cpp:458` | 13 | `Result<Matrix> commutator(const Matrix& left, const Matrix& right) {` |
| `symmath::zero_kind_name` | `src/linalg/solve.cpp:1053` | 8 | `const char* zero_kind_name(ZeroKind kind) {` |
| `symmath::default_zero_test` | `src/linalg/solve.cpp:1062` | 7 | `ZeroKind default_zero_test(const Expression& value) {` |
| `symmath::consistency_name` | `src/linalg/solve.cpp:1070` | 8 | `const char* consistency_name(Consistency consistency) {` |
| `symmath::linear_solve` | `src/linalg/solve.cpp:1079` | 28 | `LinearSolution linear_solve(const Matrix& matrix, const Vector& rhs, const LinalgOptions&) {` |
| `symmath::least_squares` | `src/linalg/solve.cpp:1108` | 49 | `LeastSquaresResult least_squares(const Matrix& design, const Vector& y, const LinalgOptions& options) {` |
| `LinearSolution::unique` | `src/linalg/solve.cpp:1158` | 8 | `bool LinearSolution::unique() const {` |
| `symmath::row_reduce` | `src/linalg/solve.cpp:1167` | 12 | `RowReduceResult row_reduce(const Matrix& matrix, const LinalgOptions&) {` |
| `symmath::lu_factor` | `src/linalg/solve.cpp:1180` | 26 | `LUFactors lu_factor(const Matrix& matrix, const LinalgOptions&) {` |
| `symmath::lu_solve` | `src/linalg/solve.cpp:1207` | 17 | `LinearSolution lu_solve(const LUFactors& factors, const Vector& rhs) {` |
| `symmath::coefficient_arrays` | `src/linalg/solve.cpp:1225` | 16 | `LinearSystem coefficient_arrays(const std::vector<Expression>& equations, const std::vector<Expression>& unknowns) {` |
| `symmath::matrix_status_name` | `src/linalg/solve.cpp:1242` | 9 | `const char* matrix_status_name(MatrixStatus status) {` |
| `symmath::inverse` | `src/linalg/solve.cpp:1252` | 12 | `InverseResult inverse(const Matrix& matrix, const LinalgOptions&) {` |
| `symmath::determinant` | `src/linalg/solve.cpp:1291` | 32 | `DetResult determinant(const Matrix& matrix, const LinalgOptions&) {` |
| `symmath::rank` | `src/linalg/solve.cpp:1326` | 6 | `Result<long long> rank(const Matrix& matrix, const LinalgOptions& options) {` |
| `symmath::minor` | `src/linalg/solve.cpp:1333` | 16 | `Result<Matrix> minor(const Matrix& matrix, long long row, long long column) {` |
| `symmath::cofactor` | `src/linalg/solve.cpp:1350` | 13 | `Result<Expression> cofactor(const Matrix& matrix, long long row, long long column) {` |
| `symmath::adjugate` | `src/linalg/solve.cpp:1364` | 16 | `Result<Matrix> adjugate(const Matrix& matrix, [[maybe_unused]] const LinalgOptions& options) {` |
| `symmath::permanent` | `src/linalg/solve.cpp:1381` | 24 | `Result<Expression> permanent(const Matrix& matrix) {` |
| `symmath::nullspace` | `src/linalg/solve.cpp:1406` | 20 | `Result<std::vector<Vector>> nullspace(const Matrix& matrix) {` |
| `symmath::columnspace` | `src/linalg/solve.cpp:1427` | 12 | `Result<std::vector<Vector>> columnspace(const Matrix& matrix) {` |
| `symmath::rowspace` | `src/linalg/solve.cpp:1440` | 14 | `Result<std::vector<Vector>> rowspace(const Matrix& matrix) {` |
| `symmath::cross` | `src/linalg/vector_geometry.cpp:341` | 13 | `Result<Vector> cross(const Vector& a, const Vector& b) {` |
| `symmath::norm_sq` | `src/linalg/vector_geometry.cpp:355` | 5 | `Result<Expression> norm_sq(const Vector& v) {` |
| `symmath::norm` | `src/linalg/vector_geometry.cpp:361` | 13 | `Result<Expression> norm(const Vector& v) {` |
| `symmath::angle_cos` | `src/linalg/vector_geometry.cpp:375` | 20 | `AngleCosResult angle_cos(const Vector& a, const Vector& b) {` |
| `symmath::project_onto` | `src/linalg/vector_geometry.cpp:396` | 27 | `ProjectionResult project_onto(const Vector& v, const Vector& axis, const LinalgOptions& options) {` |
| `symmath::vector_add` | `src/linalg/vector_geometry.cpp:424` | 11 | `Result<Vector> vector_add(const Vector& a, const Vector& b) {` |
| `symmath::vector_sub` | `src/linalg/vector_geometry.cpp:436` | 11 | `Result<Vector> vector_sub(const Vector& a, const Vector& b) {` |
| `symmath::gram_schmidt` | `src/linalg/vector_geometry.cpp:448` | 92 | `GramSchmidtResult gram_schmidt(const std::vector<Vector>& vecs, const LinalgOptions& options) {` |

## numeric (119)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::trace_panel` | `src/numeric/integrate.cpp:175` | 12 | `void trace_panel(const QuadKernel& kernel, const Rational& a, const Rational& b, const Rational& mid, bool accepted, long long depth, double gap) {` |
| `symmath::trace_panel` | `src/numeric/integrate.cpp:188` | 2 | `inline void trace_panel(const QuadKernel&, const Rational&, const Rational&, const Rational&, bool, long long, double) {}` |
| `symmath::n_integrate_ndim` | `src/numeric/integrate.cpp:604` | 4 | `NIntegrationResult n_integrate_ndim(const Expression& integrand, const std::function<Numeric(const std::vector<Numeric>&)>* black_box, const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options);` |
| `symmath::n_integrate` | `src/numeric/integrate.cpp:610` | 31 | `NIntegrationResult n_integrate(const Expression& integrand, const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options) {` |
| `symmath::n_integrate_black_box` | `src/numeric/integrate.cpp:665` | 19 | `NIntegrationResult n_integrate_black_box( const std::function<Numeric(const std::vector<Numeric>&)>& sample_fn, const std::vector<IteratedRange>& ranges, const NIntegrateOptions& options) {` |
| `symmath::run_dimension` | `src/numeric/integrate.cpp:945` | 1 | `std::optional<double> run_dimension(MultiState& state, std::size_t depth);` |
| `symmath::gauss_is_zero_val` | `src/numeric/integrate.cpp:1114` | 1 | `bool gauss_is_zero_val(const ContourGauss& g) { return g.re.is_zero() && g.im.is_zero(); }` |
| `symmath::poly_trim` | `src/numeric/integrate.cpp:1115` | 3 | `void poly_trim(std::vector<ContourGauss>& p) {` |
| `symmath::poly_add_c` | `src/numeric/integrate.cpp:1118` | 6 | `std::vector<ContourGauss> poly_add_c(const std::vector<ContourGauss>& a, const std::vector<ContourGauss>& b) {` |
| `symmath::poly_mul_c` | `src/numeric/integrate.cpp:1124` | 7 | `std::vector<ContourGauss> poly_mul_c(const std::vector<ContourGauss>& a, const std::vector<ContourGauss>& b) {` |
| `symmath::poly_pow_c` | `src/numeric/integrate.cpp:1131` | 11 | `std::optional<std::vector<ContourGauss>> poly_pow_c(const std::vector<ContourGauss>& base, unsigned long long k) {` |
| `symmath::poly_eval` | `src/numeric/integrate.cpp:1142` | 5 | `std::optional<ContourGauss> poly_eval(const std::vector<ContourGauss>& p, const ContourGauss& z) {` |
| `symmath::RatFunc::parse_rat_func` | `src/numeric/integrate.cpp:1148` | 53 | `std::optional<RatFunc> parse_rat_func(const Expression& e, const Expression& var, int depth) {` |
| `symmath::GaussInt::gauss_int_divides` | `src/numeric/integrate.cpp:1241` | 8 | `bool gauss_int_divides(const GaussInt& d, const GaussInt& c, GaussInt& q) {` |
| `symmath::GaussInt::gauss_int_divisors` | `src/numeric/integrate.cpp:1249` | 12 | `std::vector<GaussInt> gauss_int_divisors(const GaussInt& c) {` |
| `symmath::GaussInt::integer_form` | `src/numeric/integrate.cpp:1261` | 15 | `std::optional<std::vector<GaussInt>> integer_form(const std::vector<ContourGauss>& p) {` |
| `symmath::GaussInt::find_one_gauss_root` | `src/numeric/integrate.cpp:1276` | 19 | `std::optional<ContourGauss> find_one_gauss_root(const std::vector<ContourGauss>& p) {` |
| `symmath::GaussInt::deflate_by` | `src/numeric/integrate.cpp:1295` | 8 | `std::optional<std::vector<ContourGauss>> deflate_by(const std::vector<ContourGauss>& p, const ContourGauss& a) {` |
| `symmath::GaussInt::factor_denominator` | `src/numeric/integrate.cpp:1303` | 16 | `std::optional<std::vector<std::pair<ContourGauss, std::size_t>>> factor_denominator( const std::vector<ContourGauss>& den) {` |
| `symmath::GaussInt::cross2` | `src/numeric/integrate.cpp:1319` | 3 | `Rational cross2(const ContourGauss& a, const ContourGauss& b) {` |
| `symmath::GaussInt::pole_on_boundary` | `src/numeric/integrate.cpp:1322` | 10 | `bool pole_on_boundary(const ContourGauss& a, const std::vector<ContourGauss>& verts) {` |
| `symmath::GaussInt::pole_inside` | `src/numeric/integrate.cpp:1332` | 13 | `bool pole_inside(const ContourGauss& a, const std::vector<ContourGauss>& verts) {` |
| `symmath::n_integrate_contour` | `src/numeric/integrate.cpp:1347` | 46 | `ComplexApproximation n_integrate_contour(const Expression& integrand, const Expression& variable, const std::vector<Expression>& waypoints, const NIntegrateOptions& options) {` |
| `symmath::num_detail::lambert_w_principal` | `src/numeric/num_detail.cpp:103` | 30 | `std::optional<double> lambert_w_principal(double arg) {` |
| `symmath::num_detail::lambert_w_minus1` | `src/numeric/num_detail.cpp:134` | 32 | `std::optional<double> lambert_w_minus1(double arg) {` |
| `symmath::num_detail::zeta_value` | `src/numeric/num_detail.cpp:167` | 21 | `std::optional<double> zeta_value(double arg) {` |
| `symmath::num_detail::harmonic_number_value` | `src/numeric/num_detail.cpp:189` | 15 | `std::optional<double> harmonic_number_value(double arg) {` |
| `symmath::num_detail::fn_notable_value` | `src/numeric/num_detail.cpp:270` | 16 | `std::optional<Rational> fn_notable_value(FnKind kind, const Rational& argument) {` |
| `symmath::num_detail::exact_power` | `src/numeric/num_detail.cpp:287` | 18 | `std::optional<Rational> exact_power(const Rational& base, long long exponent) {` |
| `symmath::num_detail::exact_rational_power` | `src/numeric/num_detail.cpp:332` | 15 | `std::optional<Rational> exact_rational_power(const Rational& base, const Rational& exponent) {` |
| `symmath::num_detail::digamma_real` | `src/numeric/num_detail.cpp:414` | 9 | `std::optional<double> digamma_real(double z) {` |
| `symmath::num_detail::polygamma_real` | `src/numeric/num_detail.cpp:424` | 40 | `std::optional<double> polygamma_real(int order, double z) {` |
| `symmath::num_detail::trigamma_real` | `src/numeric/num_detail.cpp:465` | 4 | `std::optional<double> trigamma_real(double z) {` |
| `symmath::num_detail::zeta_fact` | `src/numeric/num_detail.cpp:595` | 5 | `double zeta_fact(int n) {` |
| `symmath::num_detail::zeta_comb` | `src/numeric/num_detail.cpp:600` | 6 | `double zeta_comb(int n, int k) {` |
| `symmath::num_detail::bessel_j_series` | `src/numeric/num_detail.cpp:795` | 17 | `std::optional<double> bessel_j_series(double nu, double x) {` |
| `symmath::num_detail::fn_double_2arg_bessel_j` | `src/numeric/num_detail.cpp:861` | 9 | `FnDigitization fn_double_2arg_bessel_j(double nu, double x) {` |
| `symmath::num_detail::fn_double_2arg_bessel_y` | `src/numeric/num_detail.cpp:871` | 19 | `FnDigitization fn_double_2arg_bessel_y(double nu, double x) {` |
| `symmath::num_detail::fn_double_2arg` | `src/numeric/num_detail.cpp:891` | 42 | `FnDigitization fn_double_2arg(FnKind kind, double a, double b) {` |
| `symmath::num_detail::sample_node` | `src/numeric/num_detail.cpp:1203` | 3 | `std::optional<double> sample_node(const Expression& expr, const Expression& var, const Rational& point, const std::vector<std::pair<Expression, Rational>>* bindings = nullptr);` |
| `symmath::num_detail::rational_to_double` | `src/numeric/num_detail.cpp:1372` | 7 | `std::optional<double> rational_to_double(const Rational& value) {` |
| `symmath::num_detail::effective_digits` | `src/numeric/num_detail.cpp:1380` | 7 | `long long effective_digits(const NumericOptions& options) {` |
| `symmath::num_detail::eval_exact` | `src/numeric/num_detail.cpp:1388` | 4 | `std::optional<Rational> eval_exact(const Expression& expr, const Expression& var, const Rational& point) {` |
| `symmath::num_detail::sample_double` | `src/numeric/num_detail.cpp:1393` | 4 | `std::optional<double> sample_double(const Expression& expr, const Expression& var, const Rational& point) {` |
| `symmath::num_detail::sample_double_with` | `src/numeric/num_detail.cpp:1398` | 5 | `std::optional<double> sample_double_with(const Expression& expr, const Expression& var, const Rational& point, const std::vector<std::pair<Expression, Rational>>& bindings) {` |
| `symmath::num_detail::equation_as_function` | `src/numeric/num_detail.cpp:1404` | 7 | `std::optional<Expression> equation_as_function(const Expression& entry) {` |
| `symmath::num_detail::free_symbol_ids` | `src/numeric/num_detail.cpp:1412` | 4 | `std::vector<Identifier> free_symbol_ids(const Expression& expression) {` |
| `symmath::num_detail::eval_gauss` | `src/numeric/num_detail.cpp:1564` | 4 | `std::optional<GaussianValue> eval_gauss(const Expression& expression) {` |
| `symmath::num_detail::rational_of_double` | `src/numeric/num_detail.cpp:1569` | 15 | `std::optional<Rational> rational_of_double(double value, long long digits) {` |
| `symmath::num_detail::decimal_unit` | `src/numeric/num_detail.cpp:1590` | 4 | `Rational decimal_unit(long long digits) {` |
| `symmath::ode_method_name` | `src/numeric/ode.cpp:61` | 13 | `const char* ode_method_name(OdeMethod method) {` |
| `symmath::shrink_after_pole` | `src/numeric/ode.cpp:350` | 1 | `Advance shrink_after_pole(WalkState& walk, const Rational& step);` |
| `symmath::n_ode_solve` | `src/numeric/ode.cpp:1069` | 27 | `OdeSolution n_ode_solve(const OdeSystem& system, const OdeRange& range, const OdeOptions& options) {` |
| `symmath::interpolate` | `src/numeric/ode.cpp:1142` | 24 | `Result<Approximation> interpolate(const Interpolant& solution, long long component, const Rational& point) {` |
| `symmath::ode_advanced_face_name` | `src/numeric/ode_advanced.cpp:19` | 9 | `const char* ode_advanced_face_name(OdeAdvancedFace face) {` |
| `symmath::ode_advanced_absence_reason` | `src/numeric/ode_advanced.cpp:29` | 13 | `const char* ode_advanced_absence_reason(OdeAdvancedFace face) {` |
| `symmath::ode_advanced_available` | `src/numeric/ode_advanced.cpp:43` | 14 | `bool ode_advanced_available(OdeAdvancedFace face) {` |
| `symmath::locate_ode_events` | `src/numeric/ode_advanced.cpp:90` | 38 | `OdeEventsOutcome locate_ode_events(const OdeSystem& system, const OdeRange& range, const std::vector<OdeEvent>& events) {` |
| `symmath::bvp_shooting` | `src/numeric/ode_advanced.cpp:129` | 36 | `ShootingOutcome bvp_shooting(const BvpProblem& problem, const OdeOptions& options) {` |
| `symmath::stiffness_diagnosis` | `src/numeric/ode_advanced.cpp:166` | 19 | `StiffnessDiagnosis stiffness_diagnosis(const OdeSystem& system, const OdeRange& range) {` |
| `symmath::ode_jacobian` | `src/numeric/ode_advanced.cpp:186` | 14 | `JacobianOutcome ode_jacobian(const OdeSystem& system) {` |
| `symmath::optimization_scope_name` | `src/numeric/optimize.cpp:32` | 7 | `const char* optimization_scope_name(OptimizationScope scope) {` |
| `symmath::eval_constraint` | `src/numeric/optimize.cpp:84` | 24 | `ConstraintStatus eval_constraint(const Expression& constraint, const std::vector<Expression>& vars, const std::vector<Rational>& point) {` |
| `symmath::point_feasible` | `src/numeric/optimize.cpp:129` | 7 | `bool point_feasible(const std::vector<Expression>& constraints, const std::vector<Expression>& vars, const std::vector<Rational>& point) {` |
| `symmath::constraint_form_supported` | `src/numeric/optimize.cpp:137` | 12 | `bool constraint_form_supported(const Expression& constraint) {` |
| `symmath::start_scan_candidates` | `src/numeric/optimize.cpp:241` | 48 | `std::vector<std::vector<Rational>> start_scan_candidates(const std::vector<Rational>& origin) {` |
| `symmath::run_pattern_search` | `src/numeric/optimize.cpp:290` | 4 | `PatternSearchOutcome run_pattern_search(const Expression& objective, const std::vector<StartPoint>& starts, const NumericOptions& options, const std::vector<Expression>& constraints = {}) {` |
| `symmath::push_back` | `src/numeric/optimize.cpp:302` | 1 | `state.vars.push_back(start.variable);` |
| `symmath::push_back` | `src/numeric/optimize.cpp:304` | 1 | `state.step.push_back(Rational(1));` |
| `symmath::objective_at` | `src/numeric/optimize.cpp:325` | 2 | `continue; const auto value = objective_at(objective, state.vars, candidate);` |
| `find_minimum` | `src/numeric/optimize.cpp:381` | 15 | `OptimizationResult find_minimum(const Expression& objective, const std::vector<StartPoint>& starts, const std::vector<Expression>& constraints, const NumericOptions& options) {` |
| `n_minimize` | `src/numeric/optimize.cpp:407` | 5 | `OptimizationResult n_minimize(const Expression& objective, const std::vector<Expression>& variables, const std::vector<Expression>& constraints, const NumericOptions& options) {` |
| `find_maximum` | `src/numeric/optimize.cpp:441` | 5 | `OptimizationResult find_maximum(const Expression& objective, const std::vector<StartPoint>& starts, const std::vector<Expression>& constraints, const NumericOptions& options) {` |
| `n_maximize` | `src/numeric/optimize.cpp:447` | 5 | `OptimizationResult n_maximize(const Expression& objective, const std::vector<Expression>& variables, const std::vector<Expression>& constraints, const NumericOptions& options) {` |
| `symmath::numerical_method_name` | `src/numeric/result.cpp:11` | 14 | `const char* numerical_method_name(NumericalMethod method) {` |
| `symmath::results_from_find_root` | `src/numeric/result.cpp:57` | 13 | `std::vector<NumericalResult> results_from_find_root(const FindRootResult& witness) {` |
| `symmath::results_from_roots` | `src/numeric/result.cpp:71` | 10 | `std::vector<NumericalResult> results_from_roots(const RootsResult& witness) {` |
| `symmath::result_from_n_integration` | `src/numeric/result.cpp:84` | 11 | `NumericalResult result_from_n_integration(const NIntegrationResult& witness) {` |
| `symmath::result_from_optimization` | `src/numeric/result.cpp:96` | 9 | `NumericalResult result_from_optimization(const OptimizationResult& witness) {` |
| `symmath::result_from_n_sum` | `src/numeric/result.cpp:106` | 15 | `NumericalResult result_from_n_sum(const NSumResult& witness) {` |
| `symmath::results_from_complex` | `src/numeric/result.cpp:122` | 7 | `std::vector<NumericalResult> results_from_complex(const ComplexApproximation& witness, NumericStatus status, FailureKind failure) {` |
| `symmath::result_from_approximation` | `src/numeric/result.cpp:130` | 8 | `NumericalResult result_from_approximation(const Approximation& value, NumericStatus status, FailureKind failure) {` |
| `symmath::trace_bisection` | `src/numeric/roots.cpp:106` | 8 | `void trace_bisection(bool on, const Rational& lo, const Rational& hi, const Rational& mid, const std::optional<Rational>& fmid, const char* note) {` |
| `symmath::trace_bisection` | `src/numeric/roots.cpp:115` | 2 | `inline void trace_bisection(bool, const Rational&, const Rational&, const Rational&, const std::optional<Rational>&, const char*) {}` |
| `symmath::univariate_view` | `src/numeric/roots.cpp:177` | 18 | `univariate_view(const Expression& polynomial, const Expression& variable) {` |
| `symmath::n_roots` | `src/numeric/roots.cpp:784` | 68 | `RootsResult n_roots(const Expression& polynomial, const Expression& variable, ClosedFormPolicy, const NumericOptions& options) {` |
| `symmath::n_roots_system` | `src/numeric/roots.cpp:907` | 26 | `RootsResult n_roots_system(const std::vector<Expression>& polynomials, const std::vector<Expression>& variables, const NumericOptions& options) {` |
| `symmath::find_root` | `src/numeric/roots.cpp:1001` | 40 | `FindRootResult find_root(const std::vector<Expression>& equations_or_functions, const std::vector<StartPoint>& starts, const NumericOptions& options) {` |
| `symmath::find_root_bracketed` | `src/numeric/roots.cpp:1042` | 56 | `FindRootResult find_root_bracketed(const Expression& function, const Expression& variable, const Rational& lower, const Rational& upper, const NumericOptions& options) {` |
| `symmath::sum_method_name` | `src/numeric/sum.cpp:40` | 10 | `const char* sum_method_name(SumMethod method) {` |
| `symmath::em_refusal` | `src/numeric/sum.cpp:383` | 6 | `NSumResult em_refusal(const char* reason) {` |
| `symmath::sample_at` | `src/numeric/sum.cpp:390` | 6 | `std::optional<double> sample_at(const Expression& expression, const Expression& index, const Rational& point) {` |
| `symmath::euler_maclaurin_sum` | `src/numeric/sum.cpp:397` | 104 | `NSumResult euler_maclaurin_sum(const Expression& term, const Expression& index, const Rational& first, const Rational& step, const NSumOptions& options) {` |
| `symmath::n_sum` | `src/numeric/sum.cpp:555` | 4 | `NSumResult n_sum(const Expression& term, const Expression& index, const Expression& first_expr, const Expression& last_expr, const Expression& step_expr, const NSumOptions& options) {` |
| `symmath::n_product` | `src/numeric/sum.cpp:560` | 6 | `NSumResult n_product(const Expression& factor, const Expression& index, const Expression& first_expr, const Expression& last_expr, const Expression& step_expr, const NSumOptions&) {` |
| `symmath::transcendent_refusal_name` | `src/numeric/transcendent.cpp:29` | 7 | `const char* transcendent_refusal_name(TranscendentRefusal refusal) {` |
| `symmath::transcendental_digits` | `src/numeric/transcendent.cpp:201` | 63 | `TranscendentDigits transcendental_digits(const Expression& expression, long long requested_digits) {` |
| `symmath::numv_leaf` | `src/numeric/transcendent.cpp:671` | 1 | `NumvStep numv_leaf(const Expression& node, NumvContext& ctx);` |
| `symmath::numv_evaluate_node` | `src/numeric/transcendent.cpp:672` | 1 | `NumvStep numv_evaluate_node(const Expression& node, NumvContext& ctx);` |
| `symmath::numv_fractional_power` | `src/numeric/transcendent.cpp:673` | 1 | `NumvStep numv_fractional_power(const NumvTrack& base, const Rational& exponent);` |
| `symmath::lipschitz_bound` | `src/numeric/transcendent.cpp:982` | 5 | `FnErrorBound lipschitz_bound(double value) {` |
| `symmath::fn_error_bound` | `src/numeric/transcendent.cpp:1036` | 61 | `FnErrorBound fn_error_bound(FnKind kind, double x, double delta) {` |
| `symmath::numv_evaluate_complex` | `src/numeric/transcendent.cpp:1103` | 1 | `NumvStep numv_evaluate_complex(const Expression& node, NumvContext& ctx);` |
| `symmath::numv_evaluate_fn` | `src/numeric/transcendent.cpp:1104` | 1 | `NumvStep numv_evaluate_fn(const Expression& node, NumvContext& ctx);` |
| `symmath::numv_evaluate_fn_2arg` | `src/numeric/transcendent.cpp:1105` | 1 | `NumvStep numv_evaluate_fn_2arg(const Expression& node, NumvContext& ctx, FnKind kind);` |
| `symmath::numv_evaluate_fn_1arg` | `src/numeric/transcendent.cpp:1106` | 1 | `NumvStep numv_evaluate_fn_1arg(const Expression& node, NumvContext& ctx, FnKind kind);` |
| `symmath::numv_evaluate_pow` | `src/numeric/transcendent.cpp:1107` | 27 | `NumvStep numv_evaluate_pow(const Expression& node, NumvContext& ctx) {` |
| `symmath::numv_evaluate_complex` | `src/numeric/transcendent.cpp:1135` | 16 | `NumvStep numv_evaluate_complex(const Expression& node, NumvContext& ctx) {` |
| `symmath::numv_evaluate_fn_2arg` | `src/numeric/transcendent.cpp:1273` | 83 | `NumvStep numv_evaluate_fn_2arg(const Expression& node, NumvContext& ctx, FnKind kind) {` |
| `symmath::numv_evaluate_fn_1arg` | `src/numeric/transcendent.cpp:1456` | 44 | `NumvStep numv_evaluate_fn_1arg(const Expression& node, NumvContext& ctx, FnKind kind) {` |
| `symmath::numv_evaluate_fn` | `src/numeric/transcendent.cpp:1501` | 11 | `NumvStep numv_evaluate_fn(const Expression& node, NumvContext& ctx) {` |
| `symmath::numv_evaluate_node` | `src/numeric/transcendent.cpp:1514` | 93 | `NumvStep numv_evaluate_node(const Expression& node, NumvContext& ctx) {` |
| `symmath::numv_eval` | `src/numeric/transcendent.cpp:1610` | 10 | `NumvEvaluated numv_eval(const Expression& root, long long requested_digits, const std::vector<Replacement>* bindings) {` |
| `symmath::bound_kind_name` | `src/numeric/value.cpp:17` | 8 | `const char* bound_kind_name(BoundKind kind) {` |
| `symmath::numeric_status_name` | `src/numeric/value.cpp:26` | 13 | `const char* numeric_status_name(NumericStatus status) {` |
| `symmath::numeric_warning_name` | `src/numeric/value.cpp:40` | 11 | `const char* numeric_warning_name(NumericWarning warning) {` |
| `symmath::trusted_value` | `src/numeric/value.cpp:72` | 4 | `std::optional<Rational> trusted_value(const Approximation& approximation) {` |
| `symmath::n_value` | `src/numeric/value.cpp:77` | 19 | `Result<Approximation> n_value(const Expression& expression, long long digits, const Assumptions&) {` |
| `symmath::n_value_complex` | `src/numeric/value.cpp:97` | 24 | `Result<ComplexApproximation> n_value_complex(const Expression& expression, long long digits, const Assumptions&) {` |

## solver (111)

| Funcao | Local | Linhas | Assinatura |
|---|---|---:|---|
| `symmath::algebraic_refusal_name` | `src/solver/algebraic.cpp:109` | 9 | `const char* algebraic_refusal_name(AlgebraicRefusal refusal) {` |
| `AlgebraicNumber::to_expression` | `src/solver/algebraic.cpp:119` | 9 | `std::optional<Expression> AlgebraicNumber::to_expression() const {` |
| `AlgebraicNumber::equals` | `src/solver/algebraic.cpp:129` | 4 | `bool AlgebraicNumber::equals(const AlgebraicNumber& other) const {` |
| `symmath::algebraic_from_expression` | `src/solver/algebraic.cpp:134` | 41 | `AlgebraicFromExpression algebraic_from_expression(const Expression& expression) {` |
| `symmath::algebraic_numbers_equal` | `src/solver/algebraic.cpp:176` | 3 | `bool algebraic_numbers_equal(const AlgebraicNumber& left, const AlgebraicNumber& right) {` |
| `symmath::algebraic_order_name` | `src/solver/algebraic.cpp:180` | 8 | `const char* algebraic_order_name(AlgebraicOrder order) {` |
| `AlgebraicNumber::refine_by_sign` | `src/solver/algebraic.cpp:189` | 8 | `void AlgebraicNumber::refine_by_sign(const std::vector<Integer>& poly) {` |
| `symmath::algebraic_compare` | `src/solver/algebraic.cpp:198` | 35 | `AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left, const AlgebraicNumber& right) {` |
| `symmath::solver_detail::probe_rational_root` | `src/solver/cardano_detail.cpp:216` | 41 | `RationalProbe probe_rational_root(const DensePoly& poly, const RationalTriedSet& tried, std::size_t trial_limit) {` |
| `symmath::solver_detail::depress_cubic` | `src/solver/cardano_detail.cpp:258` | 15 | `std::optional<DepressedCubic> depress_cubic(const DensePoly& coeffs) {` |
| `symmath::solver_detail::classify_cubic` | `src/solver/cardano_detail.cpp:274` | 5 | `CubicCase classify_cubic(const DepressedCubic& form) {` |
| `symmath::solver_detail::cubic_three_real_roots` | `src/solver/cardano_detail.cpp:299` | 14 | `std::vector<Expression> cubic_three_real_roots(const DepressedCubic& form) {` |
| `symmath::solver_detail::cubic_one_real_root` | `src/solver/cardano_detail.cpp:351` | 6 | `std::optional<Expression> cubic_one_real_root(const DepressedCubic& form) {` |
| `symmath::solver_detail::cubic_multiple_roots` | `src/solver/cardano_detail.cpp:382` | 14 | `std::vector<Expression> cubic_multiple_roots(const DepressedCubic& form) {` |
| `symmath::solver_detail::is_even_quartic` | `src/solver/cardano_detail.cpp:397` | 3 | `bool is_even_quartic(const DensePoly& coeffs) {` |
| `symmath::solver_detail::even_quartic_roots` | `src/solver/cardano_detail.cpp:491` | 18 | `std::optional<std::vector<Expression>> even_quartic_roots(const DensePoly& coeffs, bool real_only) {` |
| `symmath::solver_detail::ferrari_rational_factorization` | `src/solver/cardano_detail.cpp:586` | 22 | `std::optional<std::vector<Expression>> ferrari_rational_factorization( const DensePoly& coeffs, std::size_t trial_limit) {` |
| `symmath::solver_detail::certify_polynomial_structure` | `src/solver/cardano_detail.cpp:714` | 30 | `PolyStructure certify_polynomial_structure(const DensePoly& coeffs, std::size_t trial_limit) {` |
| `symmath::solver_detail::rational_quartic_factor_roots` | `src/solver/cardano_detail.cpp:803` | 15 | `std::optional<std::vector<Expression>> rational_quartic_factor_roots( const DensePoly& coeffs, std::size_t trial_limit) {` |
| `symmath::solver_detail::rational_quartic_q_factors` | `src/solver/cardano_detail.cpp:819` | 22 | `std::optional<RationalQuarticFactorization> rational_quartic_q_factors( const DensePoly& coeffs, std::size_t trial_limit) {` |
| `symmath::solver_detail::dense_to_expression` | `src/solver/cardano_detail.cpp:842` | 14 | `Expression dense_to_expression(const DensePoly& coeffs, const Expression& var) {` |
| `symmath::numeric::bounded_roots` | `src/solver/numeric.cpp:129` | 4 | `std::vector<BoundedValue> bounded_roots(const std::vector<Expression>& equations, const std::vector<Expression>& unknowns) {` |
| `symmath::numeric::bounded_roots_outcome` | `src/solver/numeric.cpp:134` | 33 | `BoundedRootsOutcome bounded_roots_outcome(const std::vector<Expression>& equations, const std::vector<Expression>& unknowns) {` |
| `symmath::numeric::bracketed_root` | `src/solver/numeric.cpp:168` | 27 | `BoundedValue bracketed_root(const Expression& equation, const Expression& unknown, const Expression& initial_estimate) {` |
| `symmath::numeric::definite_integral` | `src/solver/numeric.cpp:196` | 25 | `BoundedValue definite_integral(const Expression& expression, const Expression& variable, const Expression& from, const Expression& to) {` |
| `symmath::ode_classification_reason_name` | `src/solver/ode_classify.cpp:37` | 23 | `const char* ode_classification_reason_name(OdeClassificationReason reason) {` |
| `symmath::decide_ode_class` | `src/solver/ode_classify.cpp:879` | 199 | `void decide_ode_class(OdeClassificationResult& out, const OdeTermCollection& collection, const Expression& variable) {` |
| `symmath::nth_derivative` | `src/solver/ode_common.cpp:17` | 6 | `Expression nth_derivative(const Expression& expression, const Expression& variable, long long order) {` |
| `symmath::integrable_step` | `src/solver/ode_common.cpp:24` | 4 | `bool integrable_step(const IntegrationResult& step) {` |
| `symmath::residual_zero_basic` | `src/solver/ode_common.cpp:29` | 5 | `bool residual_zero_basic(const Expression& candidate) {` |
| `symmath::collect_ids` | `src/solver/ode_common.cpp:35` | 6 | `void collect_ids(const Expression& expression, std::vector<Identifier>& out) {` |
| `symmath::fresh_constants` | `src/solver/ode_common.cpp:42` | 17 | `std::vector<std::pair<Identifier, Expression>> fresh_constants( const std::vector<Expression>& scope, unsigned long long count) {` |
| `symmath::ode_class_name` | `src/solver/ode_exact.cpp:50` | 23 | `const char* ode_class_name(OdeClass kind) {` |
| `symmath::accumulate_exponent` | `src/solver/ode_exact.cpp:183` | 1 | `void accumulate_exponent(const Expression& argument, ExponentMap& exponents);` |
| `symmath::root_multiplicity` | `src/solver/ode_exact.cpp:1207` | 25 | `long long root_multiplicity(const Expression& polynomial, const Expression& symbol_r, const Expression& root, long long cap) {` |
| `symmath::constant_coeffs_residual_proven` | `src/solver/ode_exact.cpp:1703` | 27 | `bool constant_coeffs_residual_proven(const OdeSpec& spec, const Expression& family, const Expression& variable) {` |
| `symmath::binomial_basis` | `src/solver/ode_exact.cpp:1820` | 41 | `bool binomial_basis(const OdeSpec& spec, const Expression& variable, std::vector<Expression>& basis, std::vector<BinomialProof>& proofs) {` |
| `symmath::binomial_residual_proven` | `src/solver/ode_exact.cpp:1862` | 36 | `bool binomial_residual_proven(const OdeSpec& spec, const std::vector<BinomialProof>& proofs) {` |
| `symmath::binomial_fallback_publish` | `src/solver/ode_exact.cpp:1899` | 14 | `bool binomial_fallback_publish(const OdeSpec& spec, const Expression& variable, SymbolicOdeResult& result) {` |
| `symmath::cyclotomic_prime_fallback_publish` | `src/solver/ode_exact.cpp:1925` | 43 | `bool cyclotomic_prime_fallback_publish(const OdeSpec& spec, const Expression& variable, SymbolicOdeResult& result) {` |
| `symmath::ode_solve_exact` | `src/solver/ode_exact.cpp:3256` | 72 | `SymbolicOdeResult ode_solve_exact(const OdeSpec& spec) {` |
| `symmath::ode_solve_ivp` | `src/solver/ode_exact.cpp:3430` | 4 | `SymbolicIvResult ode_solve_ivp(const OdeSpec& spec, const std::vector<OdeInitialValue>& conditions) {` |
| `symmath::ode_family_name` | `src/solver/ode_families.cpp:30` | 22 | `const char* ode_family_name(OdeFamily family) {` |
| `symmath::ode_solution_method_name` | `src/solver/ode_families.cpp:53` | 17 | `const char* ode_solution_method_name(OdeSolutionMethod method) {` |
| `symmath::ode_problem_type_name` | `src/solver/ode_families.cpp:71` | 9 | `const char* ode_problem_type_name(OdeProblemType type) {` |
| `symmath::ode_support_status_name` | `src/solver/ode_families.cpp:81` | 9 | `const char* ode_support_status_name(OdeSupportStatus status) {` |
| `symmath::ode_support_status` | `src/solver/ode_families.cpp:134` | 19 | `OdeSupportStatus ode_support_status(const OdeSpec& spec, const SymbolicOdeResult& result) {` |
| `symmath::ode_family_of_class` | `src/solver/ode_families.cpp:154` | 33 | `OdeFamily ode_family_of_class(OdeClass kind) {` |
| `symmath::ode_solve_exact_differential` | `src/solver/ode_families.cpp:838` | 3 | `SymbolicOdeResult ode_solve_exact_differential(const OdeExactSpec& spec) {` |
| `symmath::ode_solve_homogeneous` | `src/solver/ode_families.cpp:842` | 3 | `SymbolicOdeResult ode_solve_homogeneous(const OdeHomogeneousSpec& spec) {` |
| `symmath::ode_solve_bernoulli` | `src/solver/ode_families.cpp:846` | 3 | `SymbolicOdeResult ode_solve_bernoulli(const OdeBernoulliSpec& spec) {` |
| `symmath::ode_solve_power_series` | `src/solver/ode_families.cpp:850` | 3 | `SymbolicSeriesSolution ode_solve_power_series(const OdePowerSeriesSpec& spec) {` |
| `symmath::ode_solve_ivp_laplace` | `src/solver/ode_families.cpp:854` | 4 | `SymbolicIvResult ode_solve_ivp_laplace(const OdeSpec& spec, const std::vector<OdeInitialValue>& conditions) {` |
| `symmath::ode_solve_logistic` | `src/solver/ode_families.cpp:859` | 3 | `SymbolicOdeResult ode_solve_logistic(const OdeLogisticSpec& spec) {` |
| `symmath::special_function_name` | `src/solver/ode_special.cpp:682` | 8 | `const char* special_function_name(SpecialFunction kind) {` |
| `symmath::special_function` | `src/solver/ode_special.cpp:691` | 7 | `Expression special_function(SpecialFunction kind, const Expression& order, const Expression& argument) {` |
| `symmath::is_special_function` | `src/solver/ode_special.cpp:707` | 3 | `bool is_special_function(const Expression& expression) {` |
| `symmath::special_function_kind` | `src/solver/ode_special.cpp:711` | 3 | `SpecialFunction special_function_kind(const Expression& expression) {` |
| `symmath::special_derivative` | `src/solver/ode_special.cpp:715` | 47 | `std::optional<Expression> special_derivative(const Expression& expression, const Expression& variable) {` |
| `symmath::special::solve_special_ode` | `src/solver/ode_special.cpp:1488` | 39 | `SymbolicOdeResult solve_special_ode(const OdeSpec& spec) {` |
| `symmath::recurrence_verdict_name` | `src/solver/recurrence.cpp:36` | 11 | `const char* recurrence_verdict_name(RecurrenceVerdict verdict) {` |
| `symmath::quad_mul` | `src/solver/recurrence.cpp:149` | 4 | `QuadElem quad_mul(QuadElem a, QuadElem b, const Rational& d) {` |
| `symmath::quad_div` | `src/solver/recurrence.cpp:153` | 10 | `std::optional<QuadElem> quad_div(QuadElem a, QuadElem b, const Rational& d) {` |
| `symmath::quad_to_expression` | `src/solver/recurrence.cpp:163` | 7 | `Expression quad_to_expression(const QuadElem& elem, const Rational& d) {` |
| `symmath::solve_quadratic_irrational` | `src/solver/recurrence.cpp:170` | 67 | `std::optional<RecurrenceSolutionResult> solve_quadratic_irrational( const RecurrenceSpec& spec, const std::vector<Rational>& initials, const std::vector<Rational>& terms, std::size_t verify_len, const std::optional<long long>& period) {` |
| `symmath::solve_quadratic_residual` | `src/solver/recurrence.cpp:255` | 112 | `std::optional<RecurrenceSolutionResult> solve_quadratic_residual( const RecurrenceSpec& spec, const std::vector<Rational>& initials, const std::vector<Rational>& terms, std::size_t verify_len, const std::optional<long long>& period, const densepoly::RootScanResult& scan) {` |
| `symmath::solve_linear_recurrence` | `src/solver/recurrence.cpp:370` | 200 | `RecurrenceSolutionResult solve_linear_recurrence(const RecurrenceSpec& spec) {` |
| `symmath::diophantine_verdict_name` | `src/solver/recurrence.cpp:571` | 8 | `const char* diophantine_verdict_name(DiophantineVerdict verdict) {` |
| `symmath::solve_diophantine_linear` | `src/solver/recurrence.cpp:580` | 68 | `DiophantineSolution solve_diophantine_linear(const Integer& a, const Integer& b, const Integer& c) {` |
| `symmath::root_isolation_refusal_name` | `src/solver/root_isolation.cpp:32` | 9 | `const char* root_isolation_refusal_name(RootIsolationRefusal refusal) {` |
| `symmath::Isolator::poly` | `src/solver/root_isolation.cpp:101` | 1 | `: poly(poly_in), options(options_in) {}` |
| `symmath::intersect_rational_roots` | `src/solver/solve.cpp:622` | 2 | `SolutionSet intersect_rational_roots(const std::vector<DensePoly>& polys, const Expression& var, SolveDomain domain, std::size_t trial_limit);` |
| `symmath::solve_domain_name` | `src/solver/solve.cpp:627` | 8 | `const char* solve_domain_name(SolveDomain domain) {` |
| `symmath::solve_status_name` | `src/solver/solve.cpp:636` | 9 | `const char* solve_status_name(SolveStatus status) {` |
| `symmath::closed_form_policy_name` | `src/solver/solve.cpp:658` | 8 | `const char* closed_form_policy_name(ClosedFormPolicy policy) {` |
| `symmath::monomial_has_symbol_or_approx` | `src/solver/solve.cpp:1007` | 7 | `bool monomial_has_symbol_or_approx(const Expression& node) {` |
| `symmath::monomial_is_rational_zero` | `src/solver/solve.cpp:1014` | 4 | `bool monomial_is_rational_zero(const Expression& node) {` |
| `symmath::parametric_monomial_set` | `src/solver/solve.cpp:1049` | 59 | `std::optional<SolutionSet> parametric_monomial_set(const Expression& difference, const Expression& var, SolveDomain domain) {` |
| `symmath::solve_linear` | `src/solver/solve.cpp:2582` | 22 | `LinearPairSolution solve_linear(const std::vector<Expression>& equations, const std::vector<Expression>& unknowns) {` |
| `symmath::solve_values_report` | `src/solver/solve.cpp:2843` | 7 | `std::vector<std::vector<Expression>> solve_values_report( const std::vector<Expression>& equations, const std::vector<Expression>& unknowns, const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance) {` |
| `symmath::find_instance_report` | `src/solver/solve.cpp:2851` | 7 | `std::optional<std::vector<Replacement>> find_instance_report( const std::vector<Expression>& equations, const std::vector<Expression>& unknowns, const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance) {` |
| `SolutionSet::SolutionSet` | `src/solver/solve.cpp:2863` | 1 | `SolutionSet::SolutionSet() = default;` |
| `SolutionSet::~SolutionSet` | `src/solver/solve.cpp:2864` | 1 | `SolutionSet::~SolutionSet() = default;` |
| `SolutionSet::SolutionSet` | `src/solver/solve.cpp:2865` | 1 | `SolutionSet::SolutionSet(const SolutionSet&) = default;` |
| `SolutionSet::SolutionSet` | `src/solver/solve.cpp:2866` | 1 | `SolutionSet::SolutionSet(SolutionSet&&) noexcept = default;` |
| `symmath::operator=` | `src/solver/solve.cpp:2867` | 1 | `SolutionSet& SolutionSet::operator=(const SolutionSet&) = default;` |
| `symmath::operator=` | `src/solver/solve.cpp:2868` | 1 | `SolutionSet& SolutionSet::operator=(SolutionSet&&) noexcept = default;` |
| `ReductionResult::ReductionResult` | `src/solver/solve.cpp:2870` | 1 | `ReductionResult::ReductionResult() = default;` |
| `ReductionResult::~ReductionResult` | `src/solver/solve.cpp:2871` | 1 | `ReductionResult::~ReductionResult() = default;` |
| `ReductionResult::ReductionResult` | `src/solver/solve.cpp:2872` | 1 | `ReductionResult::ReductionResult(const ReductionResult&) = default;` |
| `ReductionResult::ReductionResult` | `src/solver/solve.cpp:2873` | 1 | `ReductionResult::ReductionResult(ReductionResult&&) noexcept = default;` |
| `symmath::operator=` | `src/solver/solve.cpp:2874` | 1 | `ReductionResult& ReductionResult::operator=(const ReductionResult&) = default;` |
| `symmath::operator=` | `src/solver/solve.cpp:2875` | 1 | `ReductionResult& ReductionResult::operator=(ReductionResult&&) noexcept = default;` |
| `symmath::solver_detail::divisor_candidates` | `src/solver/solve_detail.cpp:21` | 16 | `std::optional<std::vector<Rational>> divisor_candidates(const Integer& value, std::size_t limit) {` |
| `symmath::solver_detail::signed_sqrt` | `src/solver/solve_detail.cpp:69` | 19 | `std::optional<Expression> signed_sqrt(const Rational& coeff, const Rational& radicand) {` |
| `symmath::solver_detail::quadratic_roots` | `src/solver/solve_detail.cpp:119` | 29 | `std::vector<Expression> quadratic_roots(const Rational& a, const Rational& b, const Rational& c) {` |
| `symmath::solver_detail::read_poly_monomials` | `src/solver/solve_detail.cpp:205` | 1 | `std::optional<Monomials> read_poly_monomials(const Expression& node, const Expression& var);` |
| `symmath::solver_detail::parametric_quadratic_roots` | `src/solver/solve_detail.cpp:516` | 11 | `std::optional<std::vector<Expression>> parametric_quadratic_roots(const Expression& expr, const Expression& var) {` |
| `symmath::solver_detail::cased_quadratic_roots` | `src/solver/solve_detail.cpp:709` | 27 | `std::optional<CasedQuadratic> cased_quadratic_roots(const Expression& expr, const Expression& var, const Assumptions& assumptions) {` |
| `symmath::solver_detail::parametric_formal_conditions` | `src/solver/solve_detail.cpp:737` | 13 | `std::optional<Assumptions> parametric_formal_conditions(const Expression& expr, const Expression& var) {` |
| `symmath::solver_detail::rational_equation_form` | `src/solver/solve_detail.cpp:919` | 16 | `std::optional<RationalEquationForm> rational_equation_form(const Expression& difference, const Expression& var) {` |
| `symmath::solver_detail::deflate_by_root` | `src/solver/solve_detail.cpp:941` | 6 | `std::optional<DensePoly> deflate_by_root(DensePoly poly, const Rational& root) {` |
| `symmath::solver_detail::normalize_monic` | `src/solver/solve_detail.cpp:950` | 9 | `std::optional<DensePoly> normalize_monic(DensePoly poly) {` |
| `symmath::solver_detail::root_of_parts` | `src/solver/solve_detail.cpp:960` | 11 | `std::optional<RootOfParts> root_of_parts(const Expression& node) {` |
| `symmath::solver_detail::root_of_degree` | `src/solver/solve_detail.cpp:992` | 9 | `std::optional<long long> root_of_degree(const Expression& node) {` |
| `symmath::solver_detail::rational_residual_status` | `src/solver/solve_detail.cpp:1002` | 7 | `PolynomialResidue rational_residual_status(const Expression& expr, const Expression& var, const Rational& candidate) {` |
| `symmath::solver_detail::compare_root_of_families` | `src/solver/solve_detail.cpp:1010` | 17 | `RootOfComparison compare_root_of_families(const Expression& left, const Expression& right) {` |
| `symmath::solver_detail::exact_sqrt` | `src/solver/solve_detail.cpp:1033` | 3 | `std::optional<Rational> exact_sqrt(const Rational& value) {` |
| `symmath::solver_detail::isqrt_floor` | `src/solver/solve_detail.cpp:1037` | 1 | `Integer isqrt_floor(const Integer& value) { return detail::isqrt_floor(value); }` |
| `symmath::solver_detail::SymbolicLinear::trig_linear_family_folder` | `src/solver/trig_solve.cpp:866` | 61 | `std::optional<SolutionSet> trig_linear_family_folder(const Expression& difference, const Expression& unknown, FnKind kind, const std::vector<Expression>& extra_params) {` |
| `symmath::solver_detail::trig_family_solution` | `src/solver/trig_solve.cpp:1026` | 24 | `std::optional<SolutionSet> trig_family_solution(const Expression& difference, const Expression& unknown, SolveDomain domain) {` |
