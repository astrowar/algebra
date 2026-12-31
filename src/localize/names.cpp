// Definicoes dos helpers *_name — ver include/symmath/localize/names.hpp.
#include "symmath/localize/names.hpp"
#include "symmath/algebra/simplify.hpp"  // TransformationScope
#include "symmath/core/failure_matrix.hpp"  // FailureMatrixEntry, failure_matrix_as_text
#include "symmath/linalg/solve.hpp"      // ZeroKind (fora do guarda-chuva)

namespace symmath {

const char* algebraic_order_name(AlgebraicOrder order) {
  switch (order) {
    case AlgebraicOrder::Less: return "less";
    case AlgebraicOrder::Equal: return "equal";
    case AlgebraicOrder::Greater: return "greater";
  }
  return "?";
}

const char* algebraic_refusal_name(AlgebraicRefusal refusal) {
  switch (refusal) {
    case AlgebraicRefusal::Accepted: return "aceito";
    case AlgebraicRefusal::NaoRadicalPuro: return "nao_radical_puro";
    case AlgebraicRefusal::BaseNaoPositiva: return "base_nao_positiva";
    case AlgebraicRefusal::ExpoenteInvalido: return "expoente_invalido";
  }
  return "?";
}

const char* antiderivative_domain_name(AntiderivativeDomain domain) {
  switch (domain) {
    case AntiderivativeDomain::Complex: return "complex";
    case AntiderivativeDomain::Real: return "real";
  }
  return "?";
}

const char* attribute_name(Attribute attribute) {
  switch (attribute) {
    case Attribute::HoldAll: return "HoldAll";
    case Attribute::HoldFirst: return "HoldFirst";
    case Attribute::HoldRest: return "HoldRest";
    case Attribute::SequenceHold: return "SequenceHold";
    case Attribute::Protected: return "Protected";
    case Attribute::Orderless: return "Orderless";
    case Attribute::Flat: return "Flat";
    case Attribute::OneIdentity: return "OneIdentity";
    case Attribute::NumericFunction: return "NumericFunction";
    case Attribute::Listable: return "Listable";
  }
  return "?";
}

const char* bound_kind_name(BoundKind kind) {
  switch (kind) {
    case BoundKind::Rigorous: return "rigorous";
    case BoundKind::Estimated: return "estimated";
    case BoundKind::Unknown: return "unknown";
  }
  return "?";
}

const char* closed_form_policy_name(ClosedFormPolicy policy) {
  switch (policy) {
    case ClosedFormPolicy::Radicals: return "radicals";
    case ClosedFormPolicy::RootObjects: return "root-objects";
    case ClosedFormPolicy::Auto: return "auto";
  }
  return "?";
}

const char* component_block_cause_name(ComponentBlockCause cause) {
  switch (cause) {
    case ComponentBlockCause::Unknown: return "unknown";
    case ComponentBlockCause::OutsideDerivationRules: return "outside_derivation_rules";
    case ComponentBlockCause::SignHypothesisUndeclared: return "sign_hypothesis_undeclared";
  }
  return "unclassified_component_block_cause";
}

const char* condition_policy_name(ConditionPolicy policy) {
  switch (policy) {
    case ConditionPolicy::Automatic: return "automatic";
    case ConditionPolicy::Always: return "always";
    case ConditionPolicy::Never: return "never";
    case ConditionPolicy::RejectConditional: return "reject-conditional";
  }
  return "?";
}

const char* consistency_name(Consistency consistency) {
  switch (consistency) {
    case Consistency::Consistent: return "consistent";
    case Consistency::Inconsistent: return "inconsistent";
    case Consistency::Unknown: return "unknown";
  }
  return "?";
}

const char* constant_policy_name(ConstantPolicy policy) {
  switch (policy) {
    case ConstantPolicy::NamedConstant: return "named-constant";   // GeneratedParameters -> C
    case ConstantPolicy::IndexedConstants: return "indexed";       // GeneratedParameters -> C[i]
    case ConstantPolicy::None: return "none";                      // GeneratedParameters -> None
  }
  return "?";
}

const char* constraint_sense_name(ConstraintSense sense) {
  switch (sense) {
    case ConstraintSense::AtLeast: return "at-least";
    case ConstraintSense::Equal: return "equal";
    case ConstraintSense::AtMost: return "at-most";
  }
  return "?";
}

const char* continuity_class_name(ContinuityClass kind) {
  switch (kind) {
    case ContinuityClass::Continuous: return "continuous";
    case ContinuityClass::Removable: return "removable";
    case ContinuityClass::Jump: return "jump";
    case ContinuityClass::Infinite: return "infinite";
    case ContinuityClass::Oscillatory: return "oscillatory";
    case ContinuityClass::Undetermined: return "undetermined";
  }
  return "unclassified_continuity_class";
}

const char* convergence_verdict_name(ConvergenceVerdict verdict) {
  switch (verdict) {
    case ConvergenceVerdict::Converges: return "converges";
    case ConvergenceVerdict::ConvergesAbsolutely: return "converges_absolutely";
    case ConvergenceVerdict::Diverges: return "diverges";
    case ConvergenceVerdict::Unknown: return "unknown";
  }
  return "?";
}

const char* critical_point_class_name(CriticalPointClass klass) {
  switch (klass) {
    case CriticalPointClass::StrictMin: return "strict_min";
    case CriticalPointClass::StrictMax: return "strict_max";
    case CriticalPointClass::Saddle: return "saddle";
    case CriticalPointClass::Degenerate: return "degenerate";
    case CriticalPointClass::NotACriticalPoint: return "not_a_critical_point";
    case CriticalPointClass::Unverified: return "unverified";
  }
  return "?";
}

const char* definite_refusal_name(IntegrationRefusal cause) {
  return integration_refusal_name(cause);
}

const char* definiteness_name(Definiteness kind) {
  switch (kind) {
    case Definiteness::PositiveDefinite: return "positive_definite";
    case Definiteness::NegativeDefinite: return "negative_definite";
    case Definiteness::PositiveSemidefinite: return "positive_semidefinite";
    case Definiteness::NegativeSemidefinite: return "negative_semidefinite";
    case Definiteness::Indefinite: return "indefinite";
    case Definiteness::Undecided: return "undecided";
  }
  return "?";
}

const char* deserialization_refusal_name(DeserializationRefusal refusal) {
  switch (refusal) {
    case DeserializationRefusal::None: return "none";
    case DeserializationRefusal::DepthBudget: return "depth_budget";
    case DeserializationRefusal::UnknownIdentity: return "unknown_identity";
    case DeserializationRefusal::BadPayload: return "bad_payload";
    case DeserializationRefusal::Arity: return "arity";
  }
  return "?";
}

const char* diophantine_verdict_name(DiophantineVerdict verdict) {
  switch (verdict) {
    case DiophantineVerdict::Solved: return "solved";
    case DiophantineVerdict::NoSolution: return "no_solution";
    case DiophantineVerdict::Degenerate: return "degenerate";
  }
  return "?";
}

const char* direction_kind_name(DirectionKind kind) {
  switch (kind) {
    case DirectionKind::TwoSided: return "two-sided";
    case DirectionKind::FromAbove: return "from-above";
    case DirectionKind::FromBelow: return "from-below";
    case DirectionKind::Complex: return "complex";
    case DirectionKind::Angle: return "angle";
  }
  return "?";
}

const char* eigen_gate_kind_name(EigenGateKind kind) {
  switch (kind) {
    case EigenGateKind::ResidualZero: return "residual-zero";
    case EigenGateKind::Multiplicity: return "multiplicity";
    case EigenGateKind::Distinctness: return "distinctness";
  }
  return "?";
}

const char* eigen_gate_outcome_name(EigenGateOutcome outcome) {
  switch (outcome) {
    case EigenGateOutcome::Proven: return "proven";
    case EigenGateOutcome::Refuted: return "refuted";
    case EigenGateOutcome::BudgetExhausted: return "budget-exhausted";
    case EigenGateOutcome::Undecided: return "undecided";
  }
  return "?";
}

const char* elementarity_verdict_name(ElementarityVerdict verdict) {
  switch (verdict) {
    case ElementarityVerdict::Undecided: return "undecided";
    case ElementarityVerdict::NotInClass: return "not-in-class";
    case ElementarityVerdict::ProvenNonElementary: return "proven-non-elementary";
    case ElementarityVerdict::HasElementaryForm: return "has-elementary-form";
  }
  return "unclassified_elementarity_verdict";
}

const char* evaluation_strategy_name(EvaluationStrategy strategy) {
  switch (strategy) {
    case EvaluationStrategy::Sequential: return "sequential";
    case EvaluationStrategy::LeftmostOutermost: return "leftmost-outermost";
    case EvaluationStrategy::LeftmostInnermost: return "leftmost-innermost";
  }
  return "?";
}

const char* exact_sqrt_refusal_name(ExactSqrtRefusal refusal) {
  switch (refusal) {
    case ExactSqrtRefusal::None: return "none";
    case ExactSqrtRefusal::NegativeRadicand: return "negative_radicand";
    case ExactSqrtRefusal::NotPerfectSquare: return "not_perfect_square";
  }
  return "?";
}

const char* factorization_status_name(FactorizationStatus status) {
  switch (status) {
    case FactorizationStatus::Factored: return "factored";
    case FactorizationStatus::Singular: return "singular";
    case FactorizationStatus::Undecided: return "undecided";
  }
  return "?";
}

const char* finite_sum_status_name(FiniteSumStatus status) {
  switch (status) {
    case FiniteSumStatus::ClosedExact: return "closed_exact";
    case FiniteSumStatus::RefusedOutOfFamily: return "refused_out_of_family";
  }
  return "?";
}

const char* fix_constants_verdict_name(FixConstantsVerdict verdict) {
  switch (verdict) {
    case FixConstantsVerdict::Determined: return "determined";
    case FixConstantsVerdict::Inconsistent: return "inconsistent";
    case FixConstantsVerdict::Underdetermined: return "underdetermined";
  }
  return "?";
}

const char* groebner_order_name(GroebnerOrder order) {
  switch (order) {
    case GroebnerOrder::Lex: return "lex";
    case GroebnerOrder::Grlex: return "grlex";
    case GroebnerOrder::Grevlex: return "grevlex";
  }
  return "unknown";
}

const char* groebner_status_name(GroebnerStatus status) {
  switch (status) {
    case GroebnerStatus::Ok: return "ok";
    case GroebnerStatus::InvalidInput: return "invalid_input";
    case GroebnerStatus::Unsupported: return "unsupported";
    case GroebnerStatus::ResourceLimit: return "resource_limit";
    case GroebnerStatus::Overflow: return "overflow";
    case GroebnerStatus::Cancelled: return "cancelled";
    case GroebnerStatus::InternalError: return "internal_error";
  }
  return "unknown";
}

const char* groebner_verification_name(GroebnerVerification verdict) {
  switch (verdict) {
    case GroebnerVerification::Valid: return "valid";
    case GroebnerVerification::InvalidInput: return "invalid_input";
    case GroebnerVerification::ResourceLimit: return "resource_limit";
    case GroebnerVerification::Overflow: return "overflow";
    case GroebnerVerification::Unsupported: return "unsupported";
    case GroebnerVerification::ZeroPolynomial: return "zero_polynomial";
    case GroebnerVerification::NotMonic: return "not_monic";
    case GroebnerVerification::NotReduced: return "not_reduced";
    case GroebnerVerification::GeneratorNotInIdeal: return "generator_not_in_ideal";
    case GroebnerVerification::SPolynomialNonzero: return "s_polynomial_nonzero";
    case GroebnerVerification::BasisMismatch: return "basis_mismatch";
  }
  return "unknown";
}

const char* hessian_certainty_name(HessianCertainty certainty) {
  switch (certainty) {
    case HessianCertainty::VerifiedSymmetric: return "verified_symmetric";
    case HessianCertainty::ReportedUnverified: return "reported_unverified";
  }
  return "?";
}

const char* hold_kind_name(HoldKind kind) {
  switch (kind) {
    case HoldKind::None: return "none";
    case HoldKind::All: return "all";
    case HoldKind::First: return "first";
    case HoldKind::Rest: return "rest";
  }
  return "?";
}

const char* horizontal_asymptote_case_name(HorizontalAsymptoteCase k) {
  switch (k) {
    case HorizontalAsymptoteCase::Unmeasured: return "unmeasured";
    case HorizontalAsymptoteCase::ZeroLine: return "zero_line";
    case HorizontalAsymptoteCase::NonzeroConstant: return "nonzero_constant";
    case HorizontalAsymptoteCase::NoneByDegree: return "none_by_degree";
    case HorizontalAsymptoteCase::SlantReplaces: return "slant_replaces";
  }
  return "?";
}

const char* index_kind_name(IndexKind kind) {
  switch (kind) {
    case IndexKind::Position: return "position";
    case IndexKind::FromEnd: return "from-end";
    case IndexKind::All: return "all";
    case IndexKind::Span: return "span";
  }
  return "?";
}

const char* interval_refusal_name(IntervalRefusal refusal) {
  switch (refusal) {
    case IntervalRefusal::Accepted: return "aceito";
    case IntervalRefusal::OrdemInvalida: return "ordem_invalida";
    case IntervalRefusal::ZeroNoIntervalo: return "zero_no_intervalo";
    case IntervalRefusal::RaizNaoPerfeita: return "raiz_nao_perfeita";
    case IntervalRefusal::ExpoenteNegativo: return "expoente_negativo";
    case IntervalRefusal::ExpoenteAcimaDoTeto: return "expoente_acima_do_teto";
    case IntervalRefusal::InterseccaoVazia: return "interseccao_vazia";
  }
  return "?";
}

const char* kkt_verdict_name(KktVerdict verdict) {
  switch (verdict) {
    case KktVerdict::Unique: return "unique";
    case KktVerdict::NonUnique: return "non-unique";
    case KktVerdict::Inconsistent: return "inconsistent";
  }
  return "?";
}

const char* lagrange_extremum_kind_name(LagrangeExtremumKind kind) {
  switch (kind) {
    case LagrangeExtremumKind::LocalMaximum: return "local_maximum";
    case LagrangeExtremumKind::LocalMinimum: return "local_minimum";
    case LagrangeExtremumKind::StationaryOnly: return "stationary_only";
  }
  return "?";
}

const char* laplace_refusal_name(LaplaceRefusal refusal) {
  switch (refusal) {
    case LaplaceRefusal::None: return "none";
    case LaplaceRefusal::InvalidInput: return "laplace_invalid_input";
    case LaplaceRefusal::OutOfTable: return "laplace_out_of_table";
    case LaplaceRefusal::ExpArgumentNotLinear: return "laplace_exp_argument_not_linear";
    case LaplaceRefusal::TrigArgumentNotLinear: return "laplace_trig_argument_not_linear";
    case LaplaceRefusal::TrigPhaseUnsupported: return "laplace_trig_phase_unsupported";
    case LaplaceRefusal::NegativePower: return "laplace_negative_power";
    case LaplaceRefusal::NonIntegerPower: return "laplace_non_integer_power";
    case LaplaceRefusal::PowerTooLarge: return "laplace_power_too_large";
    case LaplaceRefusal::DifferentiateFailed: return "laplace_differentiate_failed";
  }
  // REVIEW(contract)[UNCERTAIN]: names.hpp declares laplace_refusal_name with no @return/fallback contract, unlike neighbouring *_name functions; expected the header to state the "unclassified_laplace_refusal" out-of-range literal.
  return "unclassified_laplace_refusal";
}

const char* limit_status_name(LimitStatus status) {
  switch (status) {
    case LimitStatus::Exists: return "exists";
    case LimitStatus::DoesNotExist: return "does-not-exist";
    case LimitStatus::Bounded: return "bounded";
    case LimitStatus::Unknown: return "unknown";
  }
  return "?";
}

const char* lp_status_name(LpStatus status) {
  switch (status) {
    case LpStatus::Optimal: return "optimal";
    case LpStatus::Infeasible: return "infeasible";
    case LpStatus::Unbounded: return "unbounded";
    case LpStatus::Unknown: return "unknown";
  }
  return "?";
}

const char* matrix_status_name(MatrixStatus status) {
  switch (status) {
    case MatrixStatus::Invertible: return "invertible";
    case MatrixStatus::ConditionallyInvertible: return "conditionally-invertible";
    case MatrixStatus::Singular: return "singular";
    case MatrixStatus::Unknown: return "unknown";
  }
  return "?";
}

const char* node_category_name(NodeCategory category) {
  switch (category) {
    case NodeCategory::Atom: return "atom";
    case NodeCategory::Algebraic: return "algebraic";
    case NodeCategory::Function: return "function";
    case NodeCategory::Structure: return "structure";
    case NodeCategory::Wrapper: return "wrapper";
  }
  return "?";
}

const char* numeric_kind_name(NumericKind kind) {
  switch (kind) {
    case NumericKind::Integer: return "integer";
    case NumericKind::Rational: return "rational";
    case NumericKind::MachineReal: return "machine-real";
  }
  return "?";
}

const char* numeric_origin_name(NumericOrigin origin) {
  switch (origin) {
    case NumericOrigin::Exact: return "exact";
    case NumericOrigin::MachineApproximation: return "machine-approximation";
    case NumericOrigin::ArbitraryApproximation: return "arbitrary-approximation";
  }
  return "?";
}

const char* numeric_refusal_name(NumericRefusal refusal) {
  switch (refusal) {
    case NumericRefusal::Accepted: return "aceito";
    case NumericRefusal::NaoNumerico: return "nao_numerico";
    case NumericRefusal::ForaDeLongLong: return "fora_de_long_long";
    case NumericRefusal::Estendido: return "estendido";
  }
  return "?";
}

const char* numeric_status_name(NumericStatus status) {
  switch (status) {
    case NumericStatus::Converged: return "converged";
    case NumericStatus::GoalNotReached: return "goal-not-reached";
    case NumericStatus::EvaluationLimit: return "evaluation-limit";
    case NumericStatus::RecursionLimit: return "recursion-limit";
    case NumericStatus::NonIntegrableSingularity: return "non-integrable-singularity";
    case NumericStatus::StepTooSmall: return "step-too-small";
    case NumericStatus::Diverged: return "diverged";
    case NumericStatus::NotConverged: return "not-converged";
  }
  return "?";
}

const char* numeric_warning_name(NumericWarning warning) {
  switch (warning) {
    case NumericWarning::InteriorSingularity: return "interior-singularity";
    case NumericWarning::GoalAboveWorkingPrecision: return "goal-above-working-precision";
    case NumericWarning::ConvergenceNotVerified: return "convergence-not-verified";
    case NumericWarning::ExtrapolationUsed: return "extrapolation-used";
    case NumericWarning::SlowConvergence: return "slow-convergence";
    case NumericWarning::BoundaryDigitized: return "boundary-digitized";
  }
  return "?";
}

const char* numerical_method_name(NumericalMethod method) {
  switch (method) {
    case NumericalMethod::Unspecified: return "unspecified";
    case NumericalMethod::Bisection: return "bisection";
    case NumericalMethod::Newton: return "newton";
    case NumericalMethod::AdaptiveQuadrature: return "adaptive-quadrature";
    case NumericalMethod::MultistepPECE: return "multistep-pece";
    case NumericalMethod::RungeKuttaDormandPrince: return "runge-kutta-dormand-prince";
    case NumericalMethod::PatternSearch: return "pattern-search";
    case NumericalMethod::WynnEpsilon: return "wynn-epsilon";
    case NumericalMethod::LinearInterpolation: return "linear-interpolation";
  }
  return "?";
}



const char* ode_advanced_face_name(OdeAdvancedFace face) {
  switch (face) {
    case OdeAdvancedFace::Events: return "events";
    case OdeAdvancedFace::BoundaryValue: return "boundary-value";
    case OdeAdvancedFace::StiffnessDiagnosis: return "stiffness-diagnosis";
    case OdeAdvancedFace::AutomaticJacobian: return "automatic-jacobian";
  }
  return "unknown-face";   // enum fora de faixa: diagnostico honesto, nunca UB por string nula
}

const char* ode_class_name(OdeClass kind) {
  switch (kind) {
    case OdeClass::Unspecified: return "unspecified";
    case OdeClass::DirectIntegrate: return "direct-integrate";
    case OdeClass::Separable: return "separable";
    case OdeClass::FirstOrderLinear: return "first-order-linear";
    case OdeClass::ConstantCoefficients: return "constant-coefficients";
    case OdeClass::SpecialODE: return "special-ode";
    case OdeClass::CauchyEuler: return "cauchy-euler";      // EDO-010
    case OdeClass::Clairaut: return "clairaut";             // EDO-010
    case OdeClass::Riccati: return "riccati";               // EDO-010
    case OdeClass::Autonomous: return "autonomous";         // EDO-010
    case OdeClass::Lagrange: return "lagrange";             // EDO-010: sem face (recusa nomeada)
    case OdeClass::OrderReduction: return "order-reduction";  // EDO-010: sem face (recusa nomeada)
    case OdeClass::GreenFunction: return "green-function";  // EDO-010: sem face (recusa nomeada)
    case OdeClass::ParametricCoefficients: return "parametric-coefficients";   // quântico-1d ITEM 1
    case OdeClass::HermiteEigenfunction: return "hermite-eigenfunction";       // quântico-1d ITEM 2b
    case OdeClass::Bernoulli: return "bernoulli";
    case OdeClass::HomogeneousFirstOrder: return "homogeneous-first-order";
    case OdeClass::ExactDifferential: return "exact-differential";
  }
  return "?";
}

const char* ode_classification_reason_name(OdeClassificationReason reason) {
  switch (reason) {
    case OdeClassificationReason::Direct: return "direct";
    case OdeClassificationReason::ConstantCoefficients: return "constcoef";
    case OdeClassificationReason::CauchyEuler: return "cauchy-euler";
    case OdeClassificationReason::HermiteEigenfunction: return "hermite-eigenfunction";
    case OdeClassificationReason::SpecialODE: return "special-ode";
    case OdeClassificationReason::AiryParametric: return "airy-parametric";
    case OdeClassificationReason::ParametricCoefficients: return "parametric-coefficients";
    case OdeClassificationReason::FirstOrderLinear: return "linear";
    case OdeClassificationReason::Separable: return "separable";
    case OdeClassificationReason::HomogeneousFirstOrder: return "homogeneous";
    case OdeClassificationReason::Bernoulli: return "bernoulli";
    case OdeClassificationReason::ExactDifferential: return "exact";
    case OdeClassificationReason::NonconstantFactorUnderDerivative:
      return "nonconstant_factor_under_derivative";
    case OdeClassificationReason::NoDerivativeTerms: return "no_derivative_terms";
    case OdeClassificationReason::NonlinearDependentTerm: return "nonlinear_dependent_term";
    case OdeClassificationReason::OrderOrTermUnsupported: return "order_or_term_unsupported";
    case OdeClassificationReason::CoefficientUnsupportedForm: return "coefficient_unsupported_form";
  }
  return "?";
}

const char* ode_family_name(OdeFamily family) {
  switch (family) {
    case OdeFamily::Unspecified: return "unspecified";
    case OdeFamily::ExactDifferential: return "exact-differential";
    case OdeFamily::HomogeneousFirstOrder: return "homogeneous-first-order";
    case OdeFamily::Bernoulli: return "bernoulli";
    case OdeFamily::PowerSeriesLocal: return "power-series-local";
    case OdeFamily::LaplaceInitialValue: return "laplace-initial-value";
    // Extensão append-only da ENUMERAÇÃO AMPLIADA (spec do dono) — literais novos; os acima não mudam.
    case OdeFamily::Separable: return "separable";
    case OdeFamily::LinearFirstOrder: return "linear-first-order";   // ⇔ classe "first-order-linear"
    case OdeFamily::Riccati: return "riccati";
    case OdeFamily::Clairaut: return "clairaut";
    case OdeFamily::Lagrange: return "lagrange";
    case OdeFamily::Logistic: return "logistic";
    case OdeFamily::LinearHigherOrder: return "linear-higher-order";
    case OdeFamily::ConstantCoefficients: return "constant-coefficients";
    case OdeFamily::VariableCoefficients: return "variable-coefficients";
    case OdeFamily::CauchyEuler: return "cauchy-euler";
  }
  return "?";
}

const char* ode_method_name(OdeMethod method) {
  switch (method) {
    case OdeMethod::Auto: return "auto";
    case OdeMethod::Adams: return "adams";
    case OdeMethod::BDF: return "bdf";
    case OdeMethod::ExplicitRungeKutta: return "explicit-runge-kutta";
    case OdeMethod::ImplicitRungeKutta: return "implicit-runge-kutta";
    case OdeMethod::Extrapolation: return "extrapolation";
    case OdeMethod::AdaptiveRungeKutta: return "adaptive-runge-kutta";
    case OdeMethod::RungeKuttaFehlberg45: return "runge-kutta-fehlberg-45";   // EDO-R-MULT (DEC-35)
    case OdeMethod::Euler: return "euler";   // [L-ODE-NUM] ordem 1, um estágio
    case OdeMethod::Heun: return "heun";     // [L-ODE-NUM] trapezoidal explícito, ordem 2
    case OdeMethod::RK2: return "rk2";       // [L-ODE-NUM] ponto médio, ordem 2
    case OdeMethod::RK3: return "rk3";       // [L-ODE-NUM] Kutta clássico de 3 estágios, ordem 3
    case OdeMethod::BDF1: return "bdf1";      // [L-ODE-NUM/BDF1] Euler implícito, ordem 1
    case OdeMethod::BDF2: return "bdf2";      // [L-ODE-NUM/BDF2] dois passos, ordem 2
    case OdeMethod::BDF3: return "bdf3";      // [L-ODE-NUM/BDF3] três passos, ordem 3
    case OdeMethod::Rosenbrock: return "rosenbrock";   // [L-ODE-NUM/Rosenbrock] dois estágios, ordem 2
  }
  return "?";
}

const char* ode_problem_type_name(OdeProblemType type) {
  switch (type) {
    case OdeProblemType::Unspecified: return "unspecified";
    case OdeProblemType::InitialValueProblem: return "initial-value-problem";
    case OdeProblemType::BoundaryValueProblem: return "boundary-value-problem";
    case OdeProblemType::EigenvalueProblem: return "eigenvalue-problem";
  }
  return "?";
}

const char* ode_solution_method_name(OdeSolutionMethod method) {
  switch (method) {
    case OdeSolutionMethod::Unspecified: return "unspecified";
    case OdeSolutionMethod::DirectIntegration: return "direct-integration";
    case OdeSolutionMethod::SeparationOfVariables: return "separation-of-variables";
    case OdeSolutionMethod::IntegratingFactor: return "integrating-factor";
    case OdeSolutionMethod::Substitution: return "substitution";
    case OdeSolutionMethod::ReductionOfOrder: return "reduction-of-order";
    case OdeSolutionMethod::VariationOfParameters: return "variation-of-parameters";
    case OdeSolutionMethod::UndeterminedCoefficients: return "undetermined-coefficients";
    case OdeSolutionMethod::PowerSeries: return "power-series";
    case OdeSolutionMethod::Frobenius: return "frobenius";
    case OdeSolutionMethod::LaplaceTransform: return "laplace-transform";
    case OdeSolutionMethod::GreenFunction: return "green-function";
  }
  return "?";
}

const char* ode_support_status_name(OdeSupportStatus status) {
  switch (status) {
    case OdeSupportStatus::Unsupported: return "unsupported";
    case OdeSupportStatus::Recognized: return "recognized";
    case OdeSupportStatus::Solvable: return "solvable";
    case OdeSupportStatus::Solved: return "solved";
  }
  return "?";
}

const char* optimization_scope_name(OptimizationScope scope) {
  switch (scope) {
    case OptimizationScope::Local: return "local";
    case OptimizationScope::GlobalAttempt: return "global-attempt";
  }
  return "?";
}

const char* order_result_name(OrderResult result) {
  switch (result) {
    case OrderResult::Less: return "less";
    case OrderResult::Equal: return "equal";
    case OrderResult::Greater: return "greater";
    case OrderResult::NotComparable: return "not-comparable";
  }
  return "?";
}

const char* parity_name(Parity parity) {
  switch (parity) {
    case Parity::Even: return "even";
    case Parity::Odd: return "odd";
    case Parity::Neither: return "neither";
    case Parity::Unknown: return "unknown";
  }
  return "unclassified_parity";
}

const char* pattern_equality_name(PatternEquality equality) {
  switch (equality) {
    case PatternEquality::Equal: return "equal";
    case PatternEquality::Different: return "different";
    case PatternEquality::Indeterminate: return "indeterminate";
  }
  return "?";
}

const char* pattern_kind_name(PatternKind kind) {
  switch (kind) {
    case PatternKind::Any: return "any";
    case PatternKind::OfType: return "of-type";
    case PatternKind::Variable: return "variable";
    case PatternKind::Conditional: return "conditional";
    case PatternKind::Alternative: return "alternative";
    case PatternKind::OptionalPart: return "optional-part";
    case PatternKind::SequenceAny: return "sequence-any";
    case PatternKind::Satisfying: return "satisfying";
    case PatternKind::Headed: return "headed";
    case PatternKind::Literal: return "literal";
    case PatternKind::Named: return "named";
    case PatternKind::Except: return "except";
    case PatternKind::Sequence: return "sequence";
  }
  return "?";
}

const char* proof_origin_name(ProofOrigin origin) {
  switch (origin) {
    case ProofOrigin::Unverified: return "unverified";
    case ProofOrigin::ExactComputation: return "exact_computation";
    case ProofOrigin::VerificationBySubstitution: return "verification_by_substitution";
    case ProofOrigin::RewritingProved: return "rewriting_proved";
    case ProofOrigin::ExhaustiveEnumeration: return "exhaustive_enumeration";
    case ProofOrigin::StructuralInduction: return "structural_induction";
    case ProofOrigin::UserAssumed: return "user_assumed";
  }
  return "?";
}

const char* property_name(Property prop) {
  switch (prop) {
    case Property::Positive: return "positive";
    case Property::Negative: return "negative";
    case Property::NonNegative: return "nonnegative";
    case Property::NonPositive: return "nonpositive";
    case Property::NonZero: return "nonzero";
    case Property::Real: return "real";
    case Property::Integer: return "integer";
    case Property::Defined: return "defined";
  }
  return "?";
}

const char* rational_shape_verdict_name(RationalShapeVerdict verdict) {
  switch (verdict) {
    case RationalShapeVerdict::Analyzed: return "analyzed";
    case RationalShapeVerdict::NotARationalRatio: return "not_a_rational_ratio";
    case RationalShapeVerdict::OutOfBudget: return "out_of_budget";
  }
  return "?";
}

const char* real_root_completeness_name(RealRootCompleteness k) {
  switch (k) {
    case RealRootCompleteness::Unknown: return "unknown";
    case RealRootCompleteness::CompleteRationalSplit: return "complete_rational_split";
    case RealRootCompleteness::CompleteNoRealRoots: return "complete_no_real_roots";
    case RealRootCompleteness::IrrationalRealRootsExist: return "irrational_real_roots_exist";
    case RealRootCompleteness::ResidualOutOfScanScope: return "residual_out_of_scan_scope";
  }
  return "?";
}

const char* rectangle_integration_refusal_name(RectangleIntegrationRefusal refusal) {
  switch (refusal) {
    case RectangleIntegrationRefusal::None: return "none";
    case RectangleIntegrationRefusal::InvalidInput: return "rectangle_invalid_input";
    case RectangleIntegrationRefusal::BoundDependsOnVariable: return "rectangle_bound_mentions_variable";
    case RectangleIntegrationRefusal::InnerIntegralFailed: return "rectangle_inner_integral_failed";
    case RectangleIntegrationRefusal::OuterIntegralFailed: return "rectangle_outer_integral_failed";
  }
  return "unclassified_rectangle_refusal";
}

const char* recurrence_verdict_name(RecurrenceVerdict verdict) {
  switch (verdict) {
    case RecurrenceVerdict::Solved: return "solved";
    case RecurrenceVerdict::InitialCountMismatch: return "initial_count_mismatch";
    case RecurrenceVerdict::OrderUnsupported: return "order_unsupported";
    case RecurrenceVerdict::CharacteristicRootsIncomplete: return "characteristic_roots_incomplete";
    case RecurrenceVerdict::LinearSystemUndetermined: return "linear_system_undetermined";
    case RecurrenceVerdict::NonRationalInitialValue: return "non_rational_initial_value";
    case RecurrenceVerdict::ForcingUnsupported: return "forcing_unsupported";
  }
  return "?";
}

const char* relation_verdict_name(RelationVerdict verdict) {
  switch (verdict) {
    case RelationVerdict::True_: return "true";
    case RelationVerdict::False_: return "false";
    case RelationVerdict::Undecided: return "undecided";
  }
  return "unclassified_relation_verdict";
}

const char* root_isolation_refusal_name(RootIsolationRefusal refusal) {
  switch (refusal) {
    case RootIsolationRefusal::None: return "none";
    case RootIsolationRefusal::NotAPolynomial: return "not_a_polynomial";
    case RootIsolationRefusal::ZeroPolynomial: return "zero_polynomial";
    case RootIsolationRefusal::SturmOverBudget: return "sturm_over_budget";
  }
  return "?";
}

const char* solve_domain_name(SolveDomain domain) {
  switch (domain) {
    case SolveDomain::Complex: return "complex";
    case SolveDomain::Real: return "real";
    case SolveDomain::Integer: return "integer";
  }
  return "?";
}

const char* solve_refusal_name(SolveRefusal refusal) {
  switch (refusal) {
    case SolveRefusal::None: return "none";
    case SolveRefusal::NonlinearSystemOutsideSlice: return "nonlinear_system_out_of_slice";
    case SolveRefusal::RelationNotAnEquation: return "relation_not_an_equation";
    case SolveRefusal::ExpTrigNoClosedForm: return "exp_trig_no_closed_form";
  }
  return "?";
}

const char* solve_status_name(SolveStatus status) {
  switch (status) {
    case SolveStatus::Complete: return "complete";
    case SolveStatus::Generic: return "generic";
    case SolveStatus::BranchLimited: return "branch-limited";
    case SolveStatus::Unknown: return "unknown";
  }
  return "?";
}



const char* stop_reason_name(StopReason reason) {
  switch (reason) {
    case StopReason::FixedPoint: return "fixed-point";
    case StopReason::MaxIterations: return "max-iterations";
    case StopReason::NodeLimit: return "node-limit";
    case StopReason::RecursionLimit: return "recursion-limit";
    case StopReason::CycleDetected: return "cycle-detected";
    case StopReason::TimeBudget: return "time-budget";
    case StopReason::NoRules: return "no-rules";
    case StopReason::MemoryBudget: return "memory-budget";
  }
  return "?";
}

const char* sum_method_name(SumMethod method) {
  switch (method) {
    case SumMethod::Auto: return "auto";
    case SumMethod::Direct: return "direct";
    case SumMethod::EulerMaclaurin: return "euler-maclaurin";
    case SumMethod::WynnEpsilon: return "wynn-epsilon";
    case SumMethod::AlternatingSigns: return "alternating-signs";
  }
  return "?";
}



const char* transformation_scope_name(TransformationScope scope) {
  switch (scope) {
    case TransformationScope::Automatic: return "automatic";
    case TransformationScope::Extended: return "extended";
  }
  return "?";
}

const char* zero_kind_name(ZeroKind kind) {
  switch (kind) {
    case ZeroKind::Zero: return "zero";
    case ZeroKind::NonZero: return "non-zero";
    case ZeroKind::Unknown: return "unknown";
  }
  return "?";
}

const char* failure_detail_name(FailureDetail detail) {
  // Lookup by full (family, kind, code): each code is guarded against its
  // canonical FailureDetail constant, whose equality compares all three
  // fields, so a bare code with the wrong family/kind returns "?".
  switch (detail.code) {
    case 0:
      if (detail != FailureDetail::None) return "?";
      return "none";
    case 1:
      if (detail != FailureDetail::AdjugateMatrizQuadradaNaoVaziaExigida) return "?";
      return "adjugate_requires_nonempty_square_matrix";
    case 2:
      if (detail != FailureDetail::BigOOrdemNegativaEEntradaInvalida) return "?";
      return "big_o_negative_order_invalid";
    case 3:
      if (detail != FailureDetail::BinomialArgumentosNaoNulosExigidos) return "?";
      return "binomial_requires_nonnull_arguments";
    case 4:
      if (detail != FailureDetail::CharacteristicPolynomialAVariavelPrecisaSerUmSymbol) return "?";
      return "characteristic_polynomial_variable_must_be_symbol";
    case 5:
      if (detail != FailureDetail::CharacteristicPolynomialCharpolyForaDoTeto) return "?";
      return "characteristic_polynomial_charpoly_over_ceiling";
    case 6:
      if (detail != FailureDetail::CharacteristicPolynomialExigeMatrizQuadrada) return "?";
      return "characteristic_polynomial_requires_square_matrix";
    case 7:
      if (detail != FailureDetail::CharacteristicPolynomialForaDoDominioRacionalSimbolico) return "?";
      return "characteristic_polynomial_outside_rational_symbolic_domain";
    case 8:
      if (detail != FailureDetail::CharacteristicPolynomialVariavelColideComSimboloDaMatriz) return "?";
      return "characteristic_polynomial_variable_collides_with_matrix_symbol";
    case 9:
      if (detail != FailureDetail::CofactorDeterminanteDoMenorIndisponivel) return "?";
      return "cofactor_minor_determinant_unavailable";
    case 10:
      if (detail != FailureDetail::ColumnspaceReducaoNaoDecidivelParaEstaMatriz) return "?";
      return "columnspace_reduction_not_decidable";
    case 11:
      if (detail != FailureDetail::CommutatorExigeOsDoisLadosQuadradosDeMesmaOrdem) return "?";
      return "commutator_requires_both_sides_square_same_order";
    case 12:
      if (detail != FailureDetail::CrossExigeExatamente3EntradasEmCadaVetor) return "?";
      return "cross_requires_three_entries_per_vector";
    case 13:
      if (detail != FailureDetail::DerivativeOfOrdemNegativaNaoSignificaIntegralNesteProjeto) return "?";
      return "derivative_of_negative_order_not_integral";
    case 14:
      if (detail != FailureDetail::DotVetoresDeTamanhosDiferentesNaoTemProdutoInternoDefinido) return "?";
      return "dot_vectors_different_sizes_no_inner_product";
    case 15:
      if (detail != FailureDetail::EvenOddSujeitoPrecisaSerFuncaoAbstrataFnComIdentidade) return "?";
      return "even_odd_requires_fn_with_identity";
    case 16:
      if (detail != FailureDetail::FiniteDifferenceIteracaoSemForma) return "?";
      return "finite_difference_iteration_no_form";
    case 17:
      if (detail != FailureDetail::FiniteDifferenceOperandoNulo) return "?";
      return "finite_difference_null_operand";
    case 18:
      if (detail != FailureDetail::FiniteDifferenceOrdemAcimaDoTetoLocal64) return "?";
      return "finite_difference_order_above_local_ceiling_64";
    case 19:
      if (detail != FailureDetail::FiniteDifferenceOrdemNegativa) return "?";
      return "finite_difference_negative_order";
    case 20:
      if (detail != FailureDetail::FunctionOfSujeitoNulo) return "?";
      return "function_of_null_subject";
    case 21:
      if (detail != FailureDetail::FunctionOfVariavelObrigatoriaDependenciaSemAlvoEhClaimVazio) return "?";
      return "function_of_variable_required";
    case 22:
      if (detail != FailureDetail::HarmonicNumberArgumentoNaoNuloExigido) return "?";
      return "harmonic_number_requires_nonnull_argument";
    case 23:
      if (detail != FailureDetail::HarmonicNumberArgumentosNaoNulosExigidos) return "?";
      return "harmonic_number_requires_nonnull_arguments";
    case 24:
      if (detail != FailureDetail::HyperexpandCPole) return "?";
      return "hyperexpand_c_pole";
    case 25:
      if (detail != FailureDetail::HyperexpandDegreeOverBudget) return "?";
      return "hyperexpand_degree_over_budget";
    case 26:
      if (detail != FailureDetail::HyperexpandInvalidExpression) return "?";
      return "hyperexpand_invalid_expression";
    case 27:
      if (detail != FailureDetail::HyperexpandParametersNotRational) return "?";
      return "hyperexpand_parameters_not_rational";
    case 28:
      if (detail != FailureDetail::HyperexpandSeriesNotTerminating) return "?";
      return "hyperexpand_series_not_terminating";
    case 29:
      if (detail != FailureDetail::IncreasingOnIntervaloExigeOsDoisLimitesNaoNulos) return "?";
      return "increasing_on_interval_requires_both_nonnull_bounds";
    case 30:
      if (detail != FailureDetail::IncreasingOnSujeitoNulo) return "?";
      return "increasing_on_null_subject";
    case 31:
      if (detail != FailureDetail::InjectiveDominioExplicitoObrigatorioClaimGlobalSemEscopoRecusada) return "?";
      return "injective_requires_explicit_domain";
    case 32:
      if (detail != FailureDetail::InjectiveSujeitoNulo) return "?";
      return "injective_null_subject";
    case 33:
      if (detail != FailureDetail::IntegrateMonomialPoloSimplesForaDaFamilia) return "?";
      return "integrate_monomial_simple_pole_outside_family";
    case 34:
      if (detail != FailureDetail::InterpolateComponenteForaDoAlcance) return "?";
      return "interpolate_component_out_of_range";
    case 35:
      if (detail != FailureDetail::InterpolateInterpolanteSemNos) return "?";
      return "interpolate_interpolant_without_nodes";
    case 36:
      if (detail != FailureDetail::InterpolateNosNaoMonotonicosDirecaoDeMarchaAmbigua) return "?";
      return "interpolate_nonmonotonic_nodes_ambiguous_direction";
    case 37:
      if (detail != FailureDetail::InterpolatePontoForaDoDominioDosNosSemExtrapolacaoSilenciosa) return "?";
      return "interpolate_point_outside_node_domain_no_extrapolation";
    case 38:
      if (detail != FailureDetail::MatmulColunasDoLadoEsquerdoPrecisamIgualarLinhasDoLadoDireito) return "?";
      return "matmul_left_columns_must_equal_right_rows";
    case 39:
      if (detail != FailureDetail::MatrixAddExigeDimensoesIdenticasNaoHaBroadcastImplicito) return "?";
      return "matrix_add_requires_identical_dimensions";
    case 40:
      if (detail != FailureDetail::MatrixAtCoordenadaForaDoAlcanceIndiceEBase1) return "?";
      return "matrix_at_coordinate_out_of_range";
    case 41:
      if (detail != FailureDetail::MatrixBlockColunaForaDoAlcance) return "?";
      return "matrix_block_column_out_of_range";
    case 42:
      if (detail != FailureDetail::MatrixBlockLinhaForaDoAlcance) return "?";
      return "matrix_block_row_out_of_range";
    case 43:
      if (detail != FailureDetail::MatrixFromFunctionDimensoesPositivasEFuncaoDeConstrucaoExigidas) return "?";
      return "matrix_from_function_requires_positive_dimensions_and_function";
    case 44:
      if (detail != FailureDetail::MatrixFromRowsLinhasComComprimentosDiferentesNaoFormamMatriz) return "?";
      return "matrix_from_rows_rows_different_lengths";
    case 45:
      if (detail != FailureDetail::MatrixIdentityTamanhoPositivoExigido) return "?";
      return "matrix_identity_requires_positive_size";
    case 46:
      if (detail != FailureDetail::MatrixPowerExigeMatrizQuadrada) return "?";
      return "matrix_power_requires_square_matrix";
    case 47:
      if (detail != FailureDetail::MatrixPowerExpoenteNegativoExigeMatrizInvertivel) return "?";
      return "matrix_power_negative_exponent_requires_invertible";
    case 48:
      if (detail != FailureDetail::MatrixPowerExponentEstouraOIntervaloDeLongLong) return "?";
      return "matrix_power_negative_exponent_overflows_long_long";
    case 49:
      if (detail != FailureDetail::MatrixScaleEscalarAusenteNaoMultiplicaMatriz) return "?";
      return "matrix_scale_requires_scalar";
    case 50:
      if (detail != FailureDetail::MatrixSubExigeDimensoesIdenticasNaoHaBroadcastImplicito) return "?";
      return "matrix_sub_requires_identical_dimensions";
    case 51:
      if (detail != FailureDetail::MatrixWithEntryCoordenadaForaDoAlcanceIndiceEBase1) return "?";
      return "matrix_with_entry_coordinate_out_of_range";
    case 52:
      if (detail != FailureDetail::MatvecTamanhoDoVetorPrecisaIgualarONumeroDeColunas) return "?";
      return "matvec_vector_size_must_equal_column_count";
    case 53:
      if (detail != FailureDetail::MinorIndiceForaDoIntervalo1Based) return "?";
      return "minor_index_out_of_range_1_based";
    case 54:
      if (detail != FailureDetail::MixedPartialOfOrdemFracionariaSimbolicaForaDoIntervalo) return "?";
      return "mixed_partial_of_order_fractional_symbolic_or_out_of_range";
    case 55:
      if (detail != FailureDetail::MixedPartialOfOrdemNegativaUseIntegrate) return "?";
      return "mixed_partial_of_negative_order_use_integrate";
    case 56:
      if (detail != FailureDetail::MixedPartialOfParVariavelOrdemIlegivel) return "?";
      return "mixed_partial_of_variable_order_pair_unreadable";
    case 57:
      if (detail != FailureDetail::NValueApplyNotSupported) return "?";
      return "n_value_apply_not_supported";
    case 58:
      if (detail != FailureDetail::NValueComplexDigitosDeveSerPositivo) return "?";
      return "n_value_complex_digits_must_be_positive";
    case 59:
      if (detail != FailureDetail::NValueComplexForaDaAritmeticaExataEmQI) return "?";
      return "n_value_complex_outside_exact_gaussian_rational_arithmetic";
    case 60:
      if (detail != FailureDetail::NValueDigitosDeveSerPositivo) return "?";
      return "n_value_digits_must_be_positive";
    case 61:
      if (detail != FailureDetail::NValueForaDaAritmeticaExata) return "?";
      return "n_value_outside_exact_arithmetic";
    case 62:
      if (detail != FailureDetail::NValuePiecewiseNotSupported) return "?";
      return "n_value_piecewise_not_supported";
    case 63:
      if (detail != FailureDetail::NormSqExigeAoMenosUmaCoordenada) return "?";
      return "norm_sq_requires_at_least_one_coordinate";
    case 64:
      if (detail != FailureDetail::NullspaceEntradasNaoRacionais) return "?";
      return "nullspace_requires_rational_entries";
    case 65:
      if (detail != FailureDetail::PartAllRaizAtomicaSemPartes) return "?";
      return "part_all_atomic_root_has_no_parts";
    case 66:
      if (detail != FailureDetail::PartEspecieDeIndiceDesconhecida) return "?";
      return "part_unknown_index_kind";
    case 67:
      if (detail != FailureDetail::PartPosicaoAPartirDoFimForaDeAlcance) return "?";
      return "part_position_from_end_out_of_range";
    case 68:
      if (detail != FailureDetail::PartPosicaoForaDeAlcance) return "?";
      return "part_position_out_of_range";
    case 69:
      if (detail != FailureDetail::PartSpanForaDeAlcance) return "?";
      return "part_span_out_of_range";
    case 70:
      if (detail != FailureDetail::PeriodicPeriodoRacionalPrecisaSerPositivo) return "?";
      return "periodic_rational_period_must_be_positive";
    case 71:
      if (detail != FailureDetail::PeriodicSujeitoPrecisaSerFuncaoAbstrataFnComIdentidade) return "?";
      return "periodic_requires_fn_with_identity";
    case 72:
      if (detail != FailureDetail::PermanentEntradasNaoRacionais) return "?";
      return "permanent_requires_rational_entries";
    case 73:
      if (detail != FailureDetail::PermanentMatrizQuadradaNaoVaziaComN12RyserON2N) return "?";
      return "permanent_requires_nonempty_square_matrix_n_le_12";
    case 74:
      if (detail != FailureDetail::PolygammaArgumentosNaoNulosExigidos) return "?";
      return "polygamma_requires_nonnull_arguments";
    case 75:
      if (detail != FailureDetail::ProductNodeTermoELimitesDevemSerExpressoesNaoNulas) return "?";
      return "product_node_term_and_bounds_must_be_nonnull";
    case 76:
      if (detail != FailureDetail::RankReducaoNaoDecidivelParaEstaMatriz) return "?";
      return "rank_reduction_not_decidable";
    case 77:
      if (detail != FailureDetail::ReplacePartIndexAllSelecionaMultiplasPartesUsePositionFromEnd) return "?";
      return "replace_part_index_all_selects_multiple_use_position_from_end";
    case 78:
      if (detail != FailureDetail::ReplacePartIndexEspecieDeIndiceDesconhecida) return "?";
      return "replace_part_index_unknown_index_kind";
    case 79:
      if (detail != FailureDetail::ReplacePartIndexPosicaoAPartirDoFimForaDoAlcance) return "?";
      return "replace_part_index_position_from_end_out_of_range";
    case 80:
      if (detail != FailureDetail::ReplacePartIndexPosicaoForaDoAlcanceDaArvore) return "?";
      return "replace_part_index_position_out_of_range";
    case 81:
      if (detail != FailureDetail::ReplacePartIndexSpanSelecionaMultiplasPartesUsePositionFromEnd) return "?";
      return "replace_part_index_span_multiple_use_position_from_end";
    case 82:
      if (detail != FailureDetail::ReplacePartSubstitutoNulo) return "?";
      return "replace_part_null_substitute";
    case 83:
      if (detail != FailureDetail::RowspaceReducaoNaoDecidivelParaEstaMatriz) return "?";
      return "rowspace_reduction_not_decidable";
    case 84:
      if (detail != FailureDetail::SeriesCoefficientCoeficienteAusente) return "?";
      return "series_coefficient_coefficient_absent";
    case 85:
      if (detail != FailureDetail::SeriesCoefficientIndiceNegativoEEntradaInvalida) return "?";
      return "series_coefficient_negative_index_invalid";
    case 86:
      if (detail != FailureDetail::SeriesCoefficientSerieInexistenteAusencia) return "?";
      return "series_coefficient_series_absent";
    case 87:
      if (detail != FailureDetail::SpecialPolynomialAlphaDeveSerRacional0) return "?";
      return "special_polynomial_alpha_must_be_rational_nonnegative";
    case 88:
      if (detail != FailureDetail::SpecialPolynomialArgumentosNaoNulosExigidos) return "?";
      return "special_polynomial_requires_nonnull_arguments";
    case 89:
      if (detail != FailureDetail::SpecialPolynomialNAcimaDoTetoLocal64) return "?";
      return "special_polynomial_n_above_local_ceiling_64";
    case 90:
      if (detail != FailureDetail::SpecialPolynomialNDeveSerInteiro0) return "?";
      return "special_polynomial_n_must_be_nonnegative_integer";
    case 91:
      if (detail != FailureDetail::SpecialPolynomialNNegativo) return "?";
      return "special_polynomial_negative_n";
    case 92:
      if (detail != FailureDetail::SpecialPolynomialRecorrenciaSemForma) return "?";
      return "special_polynomial_recurrence_no_form";
    case 93:
      if (detail != FailureDetail::SpecialPolynomialVariavelNaoNulaExigida) return "?";
      return "special_polynomial_requires_nonnull_variable";
    case 94:
      if (detail != FailureDetail::SumNodeTermoELimitesDevemSerExpressoesNaoNulas) return "?";
      return "sum_node_term_and_bounds_must_be_nonnull";
    case 95:
      if (detail != FailureDetail::TraceSoMatricesQuadradasTemTraco) return "?";
      return "trace_requires_square_matrix";
    case 96:
      if (detail != FailureDetail::TruncateToOrderOrdemNegativaEEntradaInvalida) return "?";
      return "truncate_to_order_negative_order_invalid";
    case 97:
      if (detail != FailureDetail::VectorGeometryVetoresPrecisamTerAMesmaDimensaoPositiva) return "?";
      return "vector_geometry_requires_same_positive_dimension";
    case 98:
      if (detail != FailureDetail::ZetaArgumentoNaoNuloExigido) return "?";
      return "zeta_requires_nonnull_argument";
    case 99:
      if (detail != FailureDetail::ZetaDerivArgumentosNaoNulosExigidos) return "?";
      return "zeta_deriv_requires_nonnull_arguments";
    case 100:
      if (detail != FailureDetail::ZetaDerivOrdemKDeveSerInteiro0) return "?";
      return "zeta_deriv_k_must_be_nonnegative_integer";
    case 101:
      if (detail != FailureDetail::DifferentiateOutsideRules) return "?";
      return "differentiate_outside_derivation_rules";
    case 102:
      if (detail != FailureDetail::DifferentiateFractionalOrder) return "?";
      return "differentiate_fractional_or_symbolic_order";
    case 103:
      if (detail != FailureDetail::DifferentiateNegativeOrder) return "?";
      return "differentiate_negative_order";
    case 104:
      if (detail != FailureDetail::DifferentiateChainUndetermined) return "?";
      return "differentiate_undetermined_chain";
    case 105:
      if (detail != FailureDetail::DifferentiateSignHypothesisUndeclared) return "?";
      return "differentiate_sign_hypothesis_undeclared";
    case 106:
      if (detail != FailureDetail::GreaterCheckedNullTerm) return "?";
      return "greater_checked_null_term";
    case 107:
      if (detail != FailureDetail::LessCheckedNullTerm) return "?";
      return "less_checked_null_term";
    case 108:
      if (detail != FailureDetail::EqualCheckedNullTerm) return "?";
      return "equal_checked_null_term";
    case 109:
      if (detail != FailureDetail::DecreasingOnSujeitoNulo) return "?";
      return "decreasing_on_null_subject";
    case 110:
      if (detail != FailureDetail::DecreasingOnIntervaloExigeOsDoisLimitesNaoNulos) return "?";
      return "decreasing_on_interval_requires_both_nonnull_bounds";
    case 111:
      if (detail != FailureDetail::AbsPatternExpected) return "?";
      return "abs_pattern_expected";
    case 112:
      if (detail != FailureDetail::AddendAbsent) return "?";
      return "addend_absent";
    case 113:
      if (detail != FailureDetail::AngleCosDimensionMismatch) return "?";
      return "angle_cos_dimension_mismatch";
    case 114:
      if (detail != FailureDetail::AngleCosZeroNorm) return "?";
      return "angle_cos_zero_norm";
    case 115:
      if (detail != FailureDetail::ApplyFnNullTerm) return "?";
      return "apply_fn_null_term";
    case 116:
      if (detail != FailureDetail::ApplyFnTargetNotAList) return "?";
      return "apply_fn_target_not_a_list";
    case 117:
      if (detail != FailureDetail::AssignmentBudgetExceeded) return "?";
      return "assignment_budget_exceeded";
    case 118:
      if (detail != FailureDetail::BasisPolyMismatch) return "?";
      return "basis_poly_mismatch";
    case 119:
      if (detail != FailureDetail::BasisSizeMismatch) return "?";
      return "basis_size_mismatch";
    case 120:
      if (detail != FailureDetail::BetaReductionReachedTheInternalRoundCeilingKBetaRounds) return "?";
      return "beta_reduction_reached_internal_round_ceiling";
    case 121:
      if (detail != FailureDetail::BindingIncomplete) return "?";
      return "binding_incomplete";
    case 122:
      if (detail != FailureDetail::BinomialDivisionNotExact) return "?";
      return "binomial_division_not_exact";
    case 123:
      if (detail != FailureDetail::BinomialNegativeArgument) return "?";
      return "binomial_negative_argument";
    case 124:
      if (detail != FailureDetail::BudgetExhausted) return "?";
      return "budget_exhausted";
    case 125:
      if (detail != FailureDetail::BvpBackendNotImplemented) return "?";
      return "bvp_backend_not_implemented";
    case 126:
      if (detail != FailureDetail::CandidateContainsZero) return "?";
      return "candidate_contains_zero";
    case 127:
      if (detail != FailureDetail::CandidateNotMonic) return "?";
      return "candidate_not_monic";
    case 128:
      if (detail != FailureDetail::CandidateSearchTruncated) return "?";
      return "candidate_search_truncated";
    case 129:
      if (detail != FailureDetail::ChainDirectionConflict) return "?";
      return "chain_direction_conflict";
    case 130:
      if (detail != FailureDetail::ChangeOfVariablesNeedsFirstOrderVars) return "?";
      return "change_of_variables_needs_first_order_vars";
    case 131:
      if (detail != FailureDetail::ChangeOfVariablesNeedsTwoComponents) return "?";
      return "change_of_variables_needs_two_components";
    case 132:
      if (detail != FailureDetail::ChangeOfVariablesNeedsTwoVars) return "?";
      return "change_of_variables_needs_two_vars";
    case 133:
      if (detail != FailureDetail::ChangeOfVariablesSingularJacobian) return "?";
      return "change_of_variables_singular_jacobian";
    case 134:
      if (detail != FailureDetail::ClassifyCriticalPointDimensaoDoPontoNumeroDeVariaveis) return "?";
      return "classify_critical_point_point_dimension_mismatch";
    case 135:
      if (detail != FailureDetail::ClassifyCriticalPointVarsVazias) return "?";
      return "classify_critical_point_empty_vars";
    case 136:
      if (detail != FailureDetail::CoefficientOutsideLongLong) return "?";
      return "coefficient_outside_long_long";
    case 137:
      if (detail != FailureDetail::CoefficientVanishes) return "?";
      return "coefficient_vanishes";
    case 138:
      if (detail != FailureDetail::CollectRenderFailed) return "?";
      return "collect_render_failed";
    case 139:
      if (detail != FailureDetail::ComparisonWithinMachineTolerance) return "?";
      return "comparison_within_machine_tolerance";
    case 140:
      if (detail != FailureDetail::ComponentOutOfRange) return "?";
      return "component_out_of_range";
    case 141:
      if (detail != FailureDetail::ComposeEmptyStepList) return "?";
      return "compose_empty_step_list";
    case 142:
      if (detail != FailureDetail::ComposeNullFunctor) return "?";
      return "compose_null_functor";
    case 143:
      if (detail != FailureDetail::ComposeStepReturnsAbsence) return "?";
      return "compose_step_returns_absence";
    case 144:
      if (detail != FailureDetail::ConstraintInvalid) return "?";
      return "constraint_invalid";
    case 145:
      if (detail != FailureDetail::ConstraintNotEvaluable) return "?";
      return "constraint_not_evaluable";
    case 146:
      if (detail != FailureDetail::ContinuityNullOperand) return "?";
      return "continuity_null_operand";
    case 147:
      if (detail != FailureDetail::CrtEmpty) return "?";
      return "crt_empty";
    case 148:
      if (detail != FailureDetail::CrtInsoluble) return "?";
      return "crt_insoluble";
    case 149:
      if (detail != FailureDetail::CrtInverseUnavailable) return "?";
      return "crt_inverse_unavailable";
    case 150:
      if (detail != FailureDetail::CrtNonpositiveModulus) return "?";
      return "crt_nonpositive_modulus";
    case 151:
      if (detail != FailureDetail::CrtSizeMismatch) return "?";
      return "crt_size_mismatch";
    case 152:
      if (detail != FailureDetail::CurlNeeds3Vars) return "?";
      return "curl_needs_3_vars";
    case 153:
      if (detail != FailureDetail::DegreeCeilingExceeded) return "?";
      return "degree_ceiling_exceeded";
    case 154:
      if (detail != FailureDetail::DegreeOutOfRange) return "?";
      return "degree_out_of_range";
    case 155:
      if (detail != FailureDetail::DenominatorBaseNotMatched) return "?";
      return "denominator_base_not_matched";
    case 156:
      if (detail != FailureDetail::DerivativeChainUndetermined) return "?";
      return "derivative_chain_undetermined";
    case 157:
      if (detail != FailureDetail::DesignRowLengthMismatch) return "?";
      return "design_row_length_mismatch";
    case 158:
      if (detail != FailureDetail::DiagonalizeRealOnly) return "?";
      return "diagonalize_real_only";
    case 159:
      if (detail != FailureDetail::DiffOrderNotPositiveInt) return "?";
      return "diff_order_not_positive_int";
    case 160:
      if (detail != FailureDetail::DirectionOutOfRange) return "?";
      return "direction_out_of_range";
    case 161:
      if (detail != FailureDetail::DivisorAbsent) return "?";
      return "divisor_absent";
    case 162:
      if (detail != FailureDetail::DivisorEnumerationOverBudget) return "?";
      return "divisor_enumeration_over_budget";
    case 163:
      if (detail != FailureDetail::DivisorSignUnknown) return "?";
      return "divisor_sign_unknown";
    case 164:
      if (detail != FailureDetail::EigensystemBasisIncomplete) return "?";
      return "eigensystem_basis_incomplete";
    case 165:
      if (detail != FailureDetail::EigensystemFailed) return "?";
      return "eigensystem_failed";
    case 166:
      if (detail != FailureDetail::EliminatedVariableNotDeclared) return "?";
      return "eliminated_variable_not_declared";
    case 167:
      if (detail != FailureDetail::EmBoundUncertified) return "?";
      return "em_bound_uncertified";
    case 168:
      if (detail != FailureDetail::EmDerivativeUnavailable) return "?";
      return "em_derivative_unavailable";
    case 169:
      if (detail != FailureDetail::EmStepUnsupported) return "?";
      return "em_step_unsupported";
    case 170:
      if (detail != FailureDetail::EmptyDesign) return "?";
      return "empty_design";
    case 171:
      if (detail != FailureDetail::EmptyEventList) return "?";
      return "empty_event_list";
    case 172:
      if (detail != FailureDetail::EmptyFormula) return "?";
      return "empty_formula";
    case 173:
      if (detail != FailureDetail::EulerPhiNonpositive) return "?";
      return "euler_phi_nonpositive";
    case 174:
      if (detail != FailureDetail::ExponentNotEvenPositive) return "?";
      return "exponent_not_even_positive";
    case 175:
      if (detail != FailureDetail::ExponentNotOdd) return "?";
      return "exponent_not_odd";
    case 176:
      if (detail != FailureDetail::ExpressionNotAList) return "?";
      return "expression_not_a_list";
    case 177:
      if (detail != FailureDetail::FactorialNegative) return "?";
      return "factorial_negative";
    case 178:
      if (detail != FailureDetail::FactorizationIncomplete) return "?";
      return "factorization_incomplete";
    case 179:
      if (detail != FailureDetail::FindRootStartNotRational) return "?";
      return "find_root_start_not_rational";
    case 180:
      if (detail != FailureDetail::FixedPointFunctorReturnsAbsence) return "?";
      return "fixed_point_functor_returns_absence";
    case 181:
      if (detail != FailureDetail::FixedPointIterationCeilingExceeded) return "?";
      return "fixed_point_iteration_ceiling_exceeded";
    case 182:
      if (detail != FailureDetail::FixedPointMemoryBudgetExceeded) return "?";
      return "fixed_point_memory_budget_exceeded";
    case 183:
      if (detail != FailureDetail::FixedPointNodeCeilingExceeded) return "?";
      return "fixed_point_node_ceiling_exceeded";
    case 184:
      if (detail != FailureDetail::FixedPointStructuralCycle) return "?";
      return "fixed_point_structural_cycle";
    case 185:
      if (detail != FailureDetail::FoldLeftIterationCeilingExceeded) return "?";
      return "fold_left_iteration_ceiling_exceeded";
    case 186:
      if (detail != FailureDetail::FoldLeftMemoryBudgetExceeded) return "?";
      return "fold_left_memory_budget_exceeded";
    case 187:
      if (detail != FailureDetail::FoldLeftNullElement) return "?";
      return "fold_left_null_element";
    case 188:
      if (detail != FailureDetail::FoldLeftNullInitial) return "?";
      return "fold_left_null_initial";
    case 189:
      if (detail != FailureDetail::FoldLeftNullOperation) return "?";
      return "fold_left_null_operation";
    case 190:
      if (detail != FailureDetail::FoldLeftOperationReturnsAbsence) return "?";
      return "fold_left_operation_returns_absence";
    case 191:
      if (detail != FailureDetail::GaussTheoremCubeBoundNull) return "?";
      return "gauss_theorem_cube_bound_null";
    case 192:
      if (detail != FailureDetail::GaussTheoremCubeNeedsThreeComponents) return "?";
      return "gauss_theorem_cube_needs_three_components";
    case 193:
      if (detail != FailureDetail::GaussTheoremCubeVariableNull) return "?";
      return "gauss_theorem_cube_variable_null";
    case 194:
      if (detail != FailureDetail::GaussTheoremEllipsoidNeedsThreeComponents) return "?";
      return "gauss_theorem_ellipsoid_needs_three_components";
    case 195:
      if (detail != FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational) return "?";
      return "gauss_theorem_ellipsoid_offset_center_not_rational";
    case 196:
      if (detail != FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents) return "?";
      return "gauss_theorem_ellipsoid_offset_needs_three_components";
    case 197:
      if (detail != FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive) return "?";
      return "gauss_theorem_ellipsoid_offset_radius_not_positive";
    case 198:
      if (detail != FailureDetail::GaussTheoremEllipsoidOffsetVariableNull) return "?";
      return "gauss_theorem_ellipsoid_offset_variable_null";
    case 199:
      if (detail != FailureDetail::GaussTheoremEllipsoidRadiusNotPositive) return "?";
      return "gauss_theorem_ellipsoid_radius_not_positive";
    case 200:
      if (detail != FailureDetail::GaussTheoremEllipsoidVariableNull) return "?";
      return "gauss_theorem_ellipsoid_variable_null";
    case 201:
      if (detail != FailureDetail::GaussTheoremParaboloidNeedsThreeComponents) return "?";
      return "gauss_theorem_paraboloid_needs_three_components";
    case 202:
      if (detail != FailureDetail::GaussTheoremParaboloidRadiusNotPositive) return "?";
      return "gauss_theorem_paraboloid_radius_not_positive";
    case 203:
      if (detail != FailureDetail::GaussTheoremParaboloidVariableNull) return "?";
      return "gauss_theorem_paraboloid_variable_null";
    case 204:
      if (detail != FailureDetail::GaussTheoremSphereNeedsThreeComponents) return "?";
      return "gauss_theorem_sphere_needs_three_components";
    case 205:
      if (detail != FailureDetail::GaussTheoremSphereRadiusNotPositive) return "?";
      return "gauss_theorem_sphere_radius_not_positive";
    case 206:
      if (detail != FailureDetail::GaussTheoremSphereVariableNull) return "?";
      return "gauss_theorem_sphere_variable_null";
    case 207:
      if (detail != FailureDetail::GcdEuclidOverBudget) return "?";
      return "gcd_euclid_over_budget";
    case 208:
      if (detail != FailureDetail::GcdNoSharedAtom) return "?";
      return "gcd_no_shared_atom";
    case 209:
      if (detail != FailureDetail::GcdParametricRenderFailed) return "?";
      return "gcd_parametric_render_failed";
    case 210:
      if (detail != FailureDetail::GcdParametricSplitFailed) return "?";
      return "gcd_parametric_split_failed";
    case 211:
      if (detail != FailureDetail::GcdRenderFailed) return "?";
      return "gcd_render_failed";
    case 212:
      if (detail != FailureDetail::GcdUnitNotPublished) return "?";
      return "gcd_unit_not_published";
    case 213:
      if (detail != FailureDetail::GeneratorRemainderNonzero) return "?";
      return "generator_remainder_nonzero";
    case 214:
      if (detail != FailureDetail::GosperBudgetExceeded) return "?";
      return "gosper_budget_exceeded";
    case 215:
      if (detail != FailureDetail::GosperFactorizationFailed) return "?";
      return "gosper_factorization_failed";
    case 216:
      if (detail != FailureDetail::GosperNoTelescopingCertificate) return "?";
      return "gosper_no_telescoping_certificate";
    case 217:
      if (detail != FailureDetail::GosperNonSymbolIndex) return "?";
      return "gosper_non_symbol_index";
    case 218:
      if (detail != FailureDetail::GosperNotHypergeometric) return "?";
      return "gosper_not_hypergeometric";
    case 219:
      if (detail != FailureDetail::GosperNullOperand) return "?";
      return "gosper_null_operand";
    case 220:
      if (detail != FailureDetail::GosperTelescopingFound) return "?";
      return "gosper_telescoping_found";
    case 221:
      if (detail != FailureDetail::GosperVerificationFailed) return "?";
      return "gosper_verification_failed";
    case 222:
      if (detail != FailureDetail::GosperZeroRatio) return "?";
      return "gosper_zero_ratio";
    case 223:
      if (detail != FailureDetail::GosperZeroTerm) return "?";
      return "gosper_zero_term";
    case 224:
      if (detail != FailureDetail::GreenTheoremBoundNull) return "?";
      return "green_theorem_bound_null";
    case 225:
      if (detail != FailureDetail::GroebnerNotZeroDimensional) return "?";
      return "groebner_not_zero_dimensional";
    case 226:
      if (detail != FailureDetail::GroebnerOverflow) return "?";
      return "groebner_overflow";
    case 227:
      if (detail != FailureDetail::GroebnerResourceLimit) return "?";
      return "groebner_resource_limit";
    case 228:
      if (detail != FailureDetail::GsDimensionMismatch) return "?";
      return "gs_dimension_mismatch";
    case 229:
      if (detail != FailureDetail::GsEmptyInput) return "?";
      return "gs_empty_input";
    case 230:
      if (detail != FailureDetail::GsInputLinearlyDependent) return "?";
      return "gs_input_linearly_dependent";
    case 231:
      if (detail != FailureDetail::GuessNullOperand) return "?";
      return "guess_null_operand";
    case 232:
      if (detail != FailureDetail::GuessOutsideSlice) return "?";
      return "guess_outside_slice";
    case 233:
      if (detail != FailureDetail::HessianSymmetryUnchecked) return "?";
      return "hessian_symmetry_unchecked";
    case 234:
      if (detail != FailureDetail::InequalityIntersectionUnreadable) return "?";
      return "inequality_intersection_unreadable";
    case 235:
      if (detail != FailureDetail::IntegrateIteratedWithChangeOfVariablesNeedsTwoRanges) return "?";
      return "integrate_iterated_with_change_of_variables_needs_two_ranges";
    case 236:
      if (detail != FailureDetail::IntegrateIteratedWithChangeOfVariablesVariableNull) return "?";
      return "integrate_iterated_with_change_of_variables_variable_null";
    case 237:
      if (detail != FailureDetail::IntervalLayerCriticalPointsIncomplete) return "?";
      return "interval_layer_critical_points_incomplete";
    case 238:
      if (detail != FailureDetail::IntervalLayerCriticalRootNotVerified) return "?";
      return "interval_layer_critical_root_not_verified";
    case 239:
      if (detail != FailureDetail::IntervalLayerIsolationIncomplete) return "?";
      return "interval_layer_isolation_incomplete";
    case 240:
      if (detail != FailureDetail::IntervalLayerNonRational) return "?";
      return "interval_layer_non_rational";
    case 241:
      if (detail != FailureDetail::IntervalLayerNonUnivariate) return "?";
      return "interval_layer_non_univariate";
    case 242:
      if (detail != FailureDetail::IntervalLayerSampleNotDecidable) return "?";
      return "interval_layer_sample_not_decidable";
    case 243:
      if (detail != FailureDetail::LagrangeKktInequalitiesConstraintValueNotRational) return "?";
      return "lagrange_kkt_inequalities_constraint_value_not_rational";
    case 244:
      if (detail != FailureDetail::LagrangeKktInequalitiesNeedsConstraints) return "?";
      return "lagrange_kkt_inequalities_needs_constraints";
    case 245:
      if (detail != FailureDetail::LagrangeKktInequalitiesNeedsVars) return "?";
      return "lagrange_kkt_inequalities_needs_vars";
    case 246:
      if (detail != FailureDetail::LagrangeKktInequalityConstraintValueNotRational) return "?";
      return "lagrange_kkt_inequality_constraint_value_not_rational";
    case 247:
      if (detail != FailureDetail::LagrangeKktInequalityNeedsVars) return "?";
      return "lagrange_kkt_inequality_needs_vars";
    case 248:
      if (detail != FailureDetail::LagrangeMultiplierConstraintValueNotRational) return "?";
      return "lagrange_multiplier_constraint_value_not_rational";
    case 249:
      if (detail != FailureDetail::LagrangeMultiplierCubicConstraintValueNotRational) return "?";
      return "lagrange_multiplier_cubic_constraint_value_not_rational";
    case 250:
      if (detail != FailureDetail::LagrangeMultiplierCubicNeedsTwoVars) return "?";
      return "lagrange_multiplier_cubic_needs_two_vars";
    case 251:
      if (detail != FailureDetail::LagrangeMultiplierMultiConstraintValueNotRational) return "?";
      return "lagrange_multiplier_multi_constraint_value_not_rational";
    case 252:
      if (detail != FailureDetail::LagrangeMultiplierMultiNeedsConstraints) return "?";
      return "lagrange_multiplier_multi_needs_constraints";
    case 253:
      if (detail != FailureDetail::LagrangeMultiplierNConstraintValueNotRational) return "?";
      return "lagrange_multiplier_n_constraint_value_not_rational";
    case 254:
      if (detail != FailureDetail::LagrangeMultiplierNNeedsVars) return "?";
      return "lagrange_multiplier_n_needs_vars";
    case 255:
      if (detail != FailureDetail::LagrangeMultiplierNeedsTwoVars) return "?";
      return "lagrange_multiplier_needs_two_vars";
    case 256:
      if (detail != FailureDetail::LagrangeMultiplierNewtonConstraintValueNotRational) return "?";
      return "lagrange_multiplier_newton_constraint_value_not_rational";
    case 257:
      if (detail != FailureDetail::LagrangeMultiplierNewtonInitialPointNotRational) return "?";
      return "lagrange_multiplier_newton_initial_point_not_rational";
    case 258:
      if (detail != FailureDetail::LagrangeMultiplierNewtonMultiConstraintValueNotRational) return "?";
      return "lagrange_multiplier_newton_multi_constraint_value_not_rational";
    case 259:
      if (detail != FailureDetail::LagrangeMultiplierNewtonMultiInitialPointNotRational) return "?";
      return "lagrange_multiplier_newton_multi_initial_point_not_rational";
    case 260:
      if (detail != FailureDetail::LagrangeMultiplierNewtonMultiNeedsVars) return "?";
      return "lagrange_multiplier_newton_multi_needs_vars";
    case 261:
      if (detail != FailureDetail::LagrangeMultiplierNewtonNConstraintValueNotRational) return "?";
      return "lagrange_multiplier_newton_n_constraint_value_not_rational";
    case 262:
      if (detail != FailureDetail::LagrangeMultiplierNewtonNInitialPointNotRational) return "?";
      return "lagrange_multiplier_newton_n_initial_point_not_rational";
    case 263:
      if (detail != FailureDetail::LagrangeMultiplierNewtonNNeedsVars) return "?";
      return "lagrange_multiplier_newton_n_needs_vars";
    case 264:
      if (detail != FailureDetail::LagrangeMultiplierNewtonNeedsTwoVars) return "?";
      return "lagrange_multiplier_newton_needs_two_vars";
    case 265:
      if (detail != FailureDetail::LagrangeMultiplierQuadConstraintValueNotRational) return "?";
      return "lagrange_multiplier_quad_constraint_value_not_rational";
    case 266:
      if (detail != FailureDetail::LagrangeMultiplierQuadNeedsTwoVars) return "?";
      return "lagrange_multiplier_quad_needs_two_vars";
    case 267:
      if (detail != FailureDetail::LineIntegralNeedsTwoComponents) return "?";
      return "line_integral_needs_two_components";
    case 268:
      if (detail != FailureDetail::LineIntegralVariableNull) return "?";
      return "line_integral_variable_null";
    case 269:
      if (detail != FailureDetail::ListWithoutMatrixOriginTag) return "?";
      return "list_without_matrix_origin_tag";
    case 270:
      if (detail != FailureDetail::MapListElementReturnsAbsence) return "?";
      return "map_list_element_returns_absence";
    case 271:
      if (detail != FailureDetail::MapListNullFunctor) return "?";
      return "map_list_null_functor";
    case 272:
      if (detail != FailureDetail::MapListOperandNotAList) return "?";
      return "map_list_operand_not_a_list";
    case 273:
      if (detail != FailureDetail::MapTermNullFunctionTerm) return "?";
      return "map_term_null_function_term";
    case 274:
      if (detail != FailureDetail::MapThreadListsLengthMismatch) return "?";
      return "map_thread_lists_length_mismatch";
    case 275:
      if (detail != FailureDetail::MapThreadOperandNotAList) return "?";
      return "map_thread_operand_not_a_list";
    case 276:
      if (detail != FailureDetail::MatrixTagPayloadMalformed) return "?";
      return "matrix_tag_payload_malformed";
    case 277:
      if (detail != FailureDetail::MiddleTermMismatch) return "?";
      return "middle_term_mismatch";
    case 278:
      if (detail != FailureDetail::MissingBoundaryConditions) return "?";
      return "missing_boundary_conditions";
    case 279:
      if (detail != FailureDetail::ModPowNonpositiveModulus) return "?";
      return "mod_pow_nonpositive_modulus";
    case 280:
      if (detail != FailureDetail::ModularInverseNonpositiveModulus) return "?";
      return "modular_inverse_nonpositive_modulus";
    case 281:
      if (detail != FailureDetail::ModulusDenominatorNotInvertible) return "?";
      return "modulus_denominator_not_invertible";
    case 282:
      if (detail != FailureDetail::ModulusLeOne) return "?";
      return "modulus_le_one";
    case 283:
      if (detail != FailureDetail::ModulusNotPrime) return "?";
      return "modulus_not_prime";
    case 284:
      if (detail != FailureDetail::MultiInequalityAtomNotProved) return "?";
      return "multi_inequality_atom_not_proved";
    case 285:
      if (detail != FailureDetail::MultiInequalityNonStrictAtom) return "?";
      return "multi_inequality_non_strict_atom";
    case 286:
      if (detail != FailureDetail::MultinomialEmpty) return "?";
      return "multinomial_empty";
    case 287:
      if (detail != FailureDetail::MultinomialNegativePart) return "?";
      return "multinomial_negative_part";
    case 288:
      if (detail != FailureDetail::MultinomialNegativeTotal) return "?";
      return "multinomial_negative_total";
    case 289:
      if (detail != FailureDetail::MultinomialSumMismatch) return "?";
      return "multinomial_sum_mismatch";
    case 290:
      if (detail != FailureDetail::MultiplierAbsent) return "?";
      return "multiplier_absent";
    case 291:
      if (detail != FailureDetail::MultiplierSignUnknown) return "?";
      return "multiplier_sign_unknown";
    case 292:
      if (detail != FailureDetail::NegativeExponentNeedsInverse) return "?";
      return "negative_exponent_needs_inverse";
    case 293:
      if (detail != FailureDetail::NestListFunctorReturnsAbsence) return "?";
      return "nest_list_functor_returns_absence";
    case 294:
      if (detail != FailureDetail::NestListIterationCeilingExceeded) return "?";
      return "nest_list_iteration_ceiling_exceeded";
    case 295:
      if (detail != FailureDetail::NestListMemoryBudgetExceeded) return "?";
      return "nest_list_memory_budget_exceeded";
    case 296:
      if (detail != FailureDetail::NestListNegativeTimes) return "?";
      return "nest_list_negative_times";
    case 297:
      if (detail != FailureDetail::NestListNullFunctor) return "?";
      return "nest_list_null_functor";
    case 298:
      if (detail != FailureDetail::NestWhileMemoryBudgetExceeded) return "?";
      return "nest_while_memory_budget_exceeded";
    case 299:
      if (detail != FailureDetail::NestWhilePredicateHoldsAtIterationLimit) return "?";
      return "nest_while_predicate_holds_at_iteration_limit";
    case 300:
      if (detail != FailureDetail::NoEventDetectionHook) return "?";
      return "no_event_detection_hook";
    case 301:
      if (detail != FailureDetail::NoFeasibleStart) return "?";
      return "no_feasible_start";
    case 302:
      if (detail != FailureDetail::NoSignChangeInBracket) return "?";
      return "no_sign_change_in_bracket";
    case 303:
      if (detail != FailureDetail::NoUniqueSymbol) return "?";
      return "no_unique_symbol";
    case 304:
      if (detail != FailureDetail::NonAffineInVariable) return "?";
      return "non_affine_in_variable";
    case 305:
      if (detail != FailureDetail::NonAtomicVariable) return "?";
      return "non_atomic_variable";
    case 306:
      if (detail != FailureDetail::NonElementaryDecisionIncomplete) return "?";
      return "non_elementary_decision_incomplete";
    case 307:
      if (detail != FailureDetail::NonElementaryEllipticCubic) return "?";
      return "non_elementary_elliptic_cubic";
    case 308:
      if (detail != FailureDetail::NonElementaryErfPolynomial) return "?";
      return "non_elementary_erf_polynomial";
    case 309:
      if (detail != FailureDetail::NonElementaryExpExpTower) return "?";
      return "non_elementary_exp_exp_tower";
    case 310:
      if (detail != FailureDetail::NonElementaryExpPolynomial) return "?";
      return "non_elementary_exp_polynomial";
    case 311:
      if (detail != FailureDetail::NonElementaryExpRational) return "?";
      return "non_elementary_exp_rational";
    case 312:
      if (detail != FailureDetail::NonElementaryExpTrigPolynomial) return "?";
      return "non_elementary_exp_trig_polynomial";
    case 313:
      if (detail != FailureDetail::NonElementaryFractionalPower) return "?";
      return "non_elementary_fractional_power";
    case 314:
      if (detail != FailureDetail::NonElementaryHermiteSqrt) return "?";
      return "non_elementary_hermite_sqrt";
    case 315:
      if (detail != FailureDetail::NonElementaryHyperelliptic) return "?";
      return "non_elementary_hyperelliptic";
    case 316:
      if (detail != FailureDetail::NonElementaryHyperellipticHighDegree) return "?";
      return "non_elementary_hyperelliptic_high_degree";
    case 317:
      if (detail != FailureDetail::NonElementaryLogLogTower) return "?";
      return "non_elementary_log_log_tower";
    case 318:
      if (detail != FailureDetail::NonElementaryTrigExpPolynomial) return "?";
      return "non_elementary_trig_exp_polynomial";
    case 319:
      if (detail != FailureDetail::NonElementaryTrigPolynomial) return "?";
      return "non_elementary_trig_polynomial";
    case 320:
      if (detail != FailureDetail::NonGaussianRootPair) return "?";
      return "non_gaussian_root_pair";
    case 321:
      if (detail != FailureDetail::NonPolynomialInequality) return "?";
      return "non_polynomial_inequality";
    case 322:
      if (detail != FailureDetail::NonRationalIntervalBounds) return "?";
      return "non_rational_interval_bounds";
    case 323:
      if (detail != FailureDetail::NonStrictIntervalCriticalNotClassified) return "?";
      return "non_strict_interval_critical_not_classified";
    case 324:
      if (detail != FailureDetail::NonStrictSignNotProved) return "?";
      return "non_strict_sign_not_proved";
    case 325:
      if (detail != FailureDetail::NonlinearConstant) return "?";
      return "nonlinear_constant";
    case 326:
      if (detail != FailureDetail::NormalEquationsFailed) return "?";
      return "normal_equations_failed";
    case 327:
      if (detail != FailureDetail::NormalEquationsInconsistent) return "?";
      return "normal_equations_inconsistent";
    case 328:
      if (detail != FailureDetail::NormalMatrixFailed) return "?";
      return "normal_matrix_failed";
    case 329:
      if (detail != FailureDetail::NormalRhsFailed) return "?";
      return "normal_rhs_failed";
    case 330:
      if (detail != FailureDetail::NotCoprime) return "?";
      return "not_coprime";
    case 331:
      if (detail != FailureDetail::NotDiagonalizable) return "?";
      return "not_diagonalizable";
    case 332:
      if (detail != FailureDetail::NotInNonElementaryClass) return "?";
      return "not_in_non_elementary_class";
    case 333:
      if (detail != FailureDetail::NotPropositional) return "?";
      return "not_propositional";
    case 334:
      if (detail != FailureDetail::NotRationalizable) return "?";
      return "not_rationalizable";
    case 335:
      if (detail != FailureDetail::NullBoundaryValue) return "?";
      return "null_boundary_value";
    case 336:
      if (detail != FailureDetail::NullCondition) return "?";
      return "null_condition";
    case 337:
      if (detail != FailureDetail::NullExpression) return "?";
      return "null_expression";
    case 338:
      if (detail != FailureDetail::NumeratorNotUnivariate) return "?";
      return "numerator_not_univariate";
    case 339:
      if (detail != FailureDetail::OrderingNotDecidable) return "?";
      return "ordering_not_decidable";
    case 340:
      if (detail != FailureDetail::OrientationMismatch) return "?";
      return "orientation_mismatch";
    case 341:
      if (detail != FailureDetail::OutsidePolynomialDomain) return "?";
      return "outside_polynomial_domain";
    case 342:
      if (detail != FailureDetail::OutsideTrigFamily) return "?";
      return "outside_trig_family";
    case 343:
      if (detail != FailureDetail::ParityConflictEvenOdd) return "?";
      return "parity_conflict_even_odd";
    case 344:
      if (detail != FailureDetail::ParityFormOutsideRationalDomain) return "?";
      return "parity_form_outside_rational_domain";
    case 345:
      if (detail != FailureDetail::ParityNotProved) return "?";
      return "parity_not_proved";
    case 346:
      if (detail != FailureDetail::ParityNullOperand) return "?";
      return "parity_null_operand";
    case 347:
      if (detail != FailureDetail::PartialFractionsFailed) return "?";
      return "partial_fractions_failed";
    case 348:
      if (detail != FailureDetail::PoleShapeUnsupported) return "?";
      return "pole_shape_unsupported";
    case 349:
      if (detail != FailureDetail::PolesNotDistinct) return "?";
      return "poles_not_distinct";
    case 350:
      if (detail != FailureDetail::PolyDivisionFailed) return "?";
      return "poly_division_failed";
    case 351:
      if (detail != FailureDetail::PowerEvenRequiresNonnegative) return "?";
      return "power_even_requires_nonnegative";
    case 352:
      if (detail != FailureDetail::PrimeqBudgetExceeded) return "?";
      return "primeq_budget_exceeded";
    case 353:
      if (detail != FailureDetail::PrimeqNegative) return "?";
      return "primeq_negative";
    case 354:
      if (detail != FailureDetail::ProjectOntoDimensionMismatch) return "?";
      return "project_onto_dimension_mismatch";
    case 355:
      if (detail != FailureDetail::ProjectOntoZeroAxis) return "?";
      return "project_onto_zero_axis";
    case 356:
      if (detail != FailureDetail::QuadraticFormMinorUndecided) return "?";
      return "quadratic_form_minor_undecided";
    case 357:
      if (detail != FailureDetail::QuadraticFormNonSymmetricInput) return "?";
      return "quadratic_form_non_symmetric_input";
    case 358:
      if (detail != FailureDetail::QuadraticFormNotSquare) return "?";
      return "quadratic_form_not_square";
    case 359:
      if (detail != FailureDetail::RebuildFailed) return "?";
      return "rebuild_failed";
    case 360:
      if (detail != FailureDetail::ReciprocalSignPremiseMissing) return "?";
      return "reciprocal_sign_premise_missing";
    case 361:
      if (detail != FailureDetail::ReduceFailed) return "?";
      return "reduce_failed";
    case 362:
      if (detail != FailureDetail::RelationExpected) return "?";
      return "relation_expected";
    case 363:
      if (detail != FailureDetail::RelationIsEquationUseSolve) return "?";
      return "relation_is_equation_use_solve";
    case 364:
      if (detail != FailureDetail::RelationNeqUnsupported) return "?";
      return "relation_neq_unsupported";
    case 365:
      if (detail != FailureDetail::RelationNotAnAtom) return "?";
      return "relation_not_an_atom";
    case 366:
      if (detail != FailureDetail::ResidualFailed) return "?";
      return "residual_failed";
    case 367:
      if (detail != FailureDetail::ResidueDerivativeUnavailable) return "?";
      return "residue_derivative_unavailable";
    case 368:
      if (detail != FailureDetail::ResidueLimitUnknown) return "?";
      return "residue_limit_unknown";
    case 369:
      if (detail != FailureDetail::ResidueLogNotMeromorphic) return "?";
      return "residue_log_not_meromorphic";
    case 370:
      if (detail != FailureDetail::ResidueNullOperand) return "?";
      return "residue_null_operand";
    case 371:
      if (detail != FailureDetail::ResiduePoleOrderAboveCap) return "?";
      return "residue_pole_order_above_cap";
    case 372:
      if (detail != FailureDetail::RootCandidateCapExceeded) return "?";
      return "root_candidate_cap_exceeded";
    case 373:
      if (detail != FailureDetail::SPolynomialRemainderNonzero) return "?";
      return "s_polynomial_remainder_nonzero";
    case 374:
      if (detail != FailureDetail::ScanInterruptedByBudget) return "?";
      return "scan_interrupted_by_budget";
    case 375:
      if (detail != FailureDetail::SelectNullExpression) return "?";
      return "select_null_expression";
    case 376:
      if (detail != FailureDetail::SignPremiseMissing) return "?";
      return "sign_premise_missing";
    case 377:
      if (detail != FailureDetail::SingularitiesDenominatorZero) return "?";
      return "singularities_denominator_zero";
    case 378:
      if (detail != FailureDetail::SingularitiesNotRational) return "?";
      return "singularities_not_rational";
    case 379:
      if (detail != FailureDetail::SingularitiesNullOperand) return "?";
      return "singularities_null_operand";
    case 380:
      if (detail != FailureDetail::SingularitiesSolvePartial) return "?";
      return "singularities_solve_partial";
    case 381:
      if (detail != FailureDetail::SquareFreeDeflationFailed) return "?";
      return "square_free_deflation_failed";
    case 382:
      if (detail != FailureDetail::SquareFreeDegreeBelowOne) return "?";
      return "square_free_degree_below_one";
    case 383:
      if (detail != FailureDetail::SquareFreeNonAtomicVariable) return "?";
      return "square_free_non_atomic_variable";
    case 384:
      if (detail != FailureDetail::SquareFreeOutsidePolynomialDomain) return "?";
      return "square_free_outside_polynomial_domain";
    case 385:
      if (detail != FailureDetail::SquareFreeRenderFailed) return "?";
      return "square_free_render_failed";
    case 386:
      if (detail != FailureDetail::SquareFreeScalarQuotientFailed) return "?";
      return "square_free_scalar_quotient_failed";
    case 387:
      if (detail != FailureDetail::StateBackSubstitutionNotImplemented) return "?";
      return "state_back_substitution_not_implemented";
    case 388:
      if (detail != FailureDetail::StiffnessMeasureNotImplemented) return "?";
      return "stiffness_measure_not_implemented";
    case 389:
      if (detail != FailureDetail::StokesTheoremDiskRadiusNotPositive) return "?";
      return "stokes_theorem_disk_radius_not_positive";
    case 390:
      if (detail != FailureDetail::StokesTheoremGraphBoundNull) return "?";
      return "stokes_theorem_graph_bound_null";
    case 391:
      if (detail != FailureDetail::StokesTheoremGraphNeedsThreeComponents) return "?";
      return "stokes_theorem_graph_needs_three_components";
    case 392:
      if (detail != FailureDetail::StokesTheoremGraphVariableNull) return "?";
      return "stokes_theorem_graph_variable_null";
    case 393:
      if (detail != FailureDetail::StokesTheoremHemisphereNeedsThreeComponents) return "?";
      return "stokes_theorem_hemisphere_needs_three_components";
    case 394:
      if (detail != FailureDetail::StokesTheoremHemisphereRadiusNotPositive) return "?";
      return "stokes_theorem_hemisphere_radius_not_positive";
    case 395:
      if (detail != FailureDetail::StokesTheoremHemisphereVariableNull) return "?";
      return "stokes_theorem_hemisphere_variable_null";
    case 396:
      if (detail != FailureDetail::StokesTheoremParaboloidNeedsThreeComponents) return "?";
      return "stokes_theorem_paraboloid_needs_three_components";
    case 397:
      if (detail != FailureDetail::StokesTheoremParaboloidRadiusNotPositive) return "?";
      return "stokes_theorem_paraboloid_radius_not_positive";
    case 398:
      if (detail != FailureDetail::StokesTheoremParaboloidVariableNull) return "?";
      return "stokes_theorem_paraboloid_variable_null";
    case 399:
      if (detail != FailureDetail::StokesTheoremTriangleNeedsThreeComponents) return "?";
      return "stokes_theorem_triangle_needs_three_components";
    case 400:
      if (detail != FailureDetail::StokesTheoremTriangleVariableNull) return "?";
      return "stokes_theorem_triangle_variable_null";
    case 401:
      if (detail != FailureDetail::StrictSignNotProved) return "?";
      return "strict_sign_not_proved";
    case 402:
      if (detail != FailureDetail::SystemWithoutUnknowns) return "?";
      return "system_without_unknowns";
    case 403:
      if (detail != FailureDetail::SystemWithoutVariable) return "?";
      return "system_without_variable";
    case 404:
      if (detail != FailureDetail::TermDivisibleByOtherLeading) return "?";
      return "term_divisible_by_other_leading";
    case 405:
      if (detail != FailureDetail::TotalScanWorkOverBudget) return "?";
      return "total_scan_work_over_budget";
    case 406:
      if (detail != FailureDetail::TrailingInput) return "?";
      return "trailing_input";
    case 407:
      if (detail != FailureDetail::TrigLatticeArgumentNotAffine) return "?";
      return "trig_lattice_argument_not_affine";
    case 408:
      if (detail != FailureDetail::TrigLatticeCellNotDecided) return "?";
      return "trig_lattice_cell_not_decided";
    case 409:
      if (detail != FailureDetail::TrigLatticeNoTrigTerm) return "?";
      return "trig_lattice_no_trig_term";
    case 410:
      if (detail != FailureDetail::TrigLatticeNonUnivariate) return "?";
      return "trig_lattice_non_univariate";
    case 411:
      if (detail != FailureDetail::TrigLatticePeriodTooLarge) return "?";
      return "trig_lattice_period_too_large";
    case 412:
      if (detail != FailureDetail::TrigLatticePolyArgumentNotPolynomial) return "?";
      return "trig_lattice_poly_argument_not_polynomial";
    case 413:
      if (detail != FailureDetail::TrigLatticePolyMixedArguments) return "?";
      return "trig_lattice_poly_mixed_arguments";
    case 414:
      if (detail != FailureDetail::TrigLatticePolyMixedPartitionIncomplete) return "?";
      return "trig_lattice_poly_mixed_partition_incomplete";
    case 415:
      if (detail != FailureDetail::TrigLatticePolyMixedTooManyArguments) return "?";
      return "trig_lattice_poly_mixed_too_many_arguments";
    case 416:
      if (detail != FailureDetail::TrigLatticePolyPartitionIncomplete) return "?";
      return "trig_lattice_poly_partition_incomplete";
    case 417:
      if (detail != FailureDetail::TrigLatticeTermNotSupported) return "?";
      return "trig_lattice_term_not_supported";
    case 418:
      if (detail != FailureDetail::TrigLatticeUnsupportedFunction) return "?";
      return "trig_lattice_unsupported_function";
    case 419:
      if (detail != FailureDetail::UnsupportedConstraintForm) return "?";
      return "unsupported_constraint_form";
    case 420:
      if (detail != FailureDetail::VariableAbsentFromDenominator) return "?";
      return "variable_absent_from_denominator";
    case 421:
      if (detail != FailureDetail::VariableNotInRelation) return "?";
      return "variable_not_in_relation";
    case 422:
      if (detail != FailureDetail::VariableNotPresent) return "?";
      return "variable_not_present";
    case 423:
      if (detail != FailureDetail::VectorFieldLengthMismatch) return "?";
      return "vector_field_length_mismatch";
    case 424:
      if (detail != FailureDetail::VectorFieldNotAList) return "?";
      return "vector_field_not_a_list";
    case 425:
      if (detail != FailureDetail::VectorOpsEmptyVars) return "?";
      return "vector_ops_empty_vars";
    case 426:
      if (detail != FailureDetail::ZeroDivisor) return "?";
      return "zero_divisor";
    case 427:
      if (detail != FailureDetail::ZeroMultiplierCollapse) return "?";
      return "zero_multiplier_collapse";
    case 428:
      if (detail != FailureDetail::ZeroPolynomialHasNoFactors) return "?";
      return "zero_polynomial_has_no_factors";
    case 429:
      if (detail != FailureDetail::ZeroPolynomialInSPolynomial) return "?";
      return "zero_polynomial_in_s_polynomial";
    case 430:
      if (detail != FailureDetail::ZeroPowZero) return "?";
      return "zero_pow_zero";
    case 431:
      if (detail != FailureDetail::ConditionContainsConstant) return "?";
      return "condition_contains_constant";
    case 432:
      if (detail != FailureDetail::DerivativeAbsent) return "?";
      return "derivative_absent";
    case 433:
      if (detail != FailureDetail::EvaluationAbsent) return "?";
      return "evaluation_absent";
    case 434:
      if (detail != FailureDetail::ConditionUndecided) return "?";
      return "condition_undecided";
    case 435:
      if (detail != FailureDetail::NonRationalCoefficient) return "?";
      return "non_rational_coefficient";
    case 436:
      if (detail != FailureDetail::SubstitutionAbsent) return "?";
      return "substitution_absent";
    case 437:
      if (detail != FailureDetail::UnclassifiedRelationWitnessRefusal) return "?";
      return "unclassified_relation_witness_refusal";
    case 438:
      if (detail != FailureDetail::EmAntiderivativeUnavailable) return "?";
      return "em_antiderivative_unavailable";
    case 439:
      if (detail != FailureDetail::EmTermNotEvaluable) return "?";
      return "em_term_not_evaluable";
    case 440:
      if (detail != FailureDetail::CriticalValueNotDigitizable) return "?";
      return "critical_value_not_digitizable";
    case 441:
      if (detail != FailureDetail::CriticalIsolationIncomplete) return "?";
      return "critical_isolation_incomplete";
    case 442:
      if (detail != FailureDetail::CriticalPointsNotRational) return "?";
      return "critical_points_not_rational";
    case 443:
      if (detail != FailureDetail::CriticalIsolationOverBudget) return "?";
      return "critical_isolation_over_budget";
    case 444:
      if (detail != FailureDetail::ConstantOrderNotDecidable) return "?";
      return "constant_order_not_decidable";
    case 445:
      if (detail != FailureDetail::ArityInvariant) return "?";
      return "arity_invariant";
    case 446:
      if (detail != FailureDetail::BadPayload) return "?";
      return "bad_payload";
    case 447:
      if (detail != FailureDetail::DepthBudget) return "?";
      return "depth_budget";
    case 448:
      if (detail != FailureDetail::EmptyName) return "?";
      return "empty_name";
    case 449:
      if (detail != FailureDetail::MissingChildrenList) return "?";
      return "missing_children_list";
    case 450:
      if (detail != FailureDetail::MissingFamilySeparator) return "?";
      return "missing_family_separator";
    case 451:
      if (detail != FailureDetail::NullChild) return "?";
      return "null_child";
    case 452:
      if (detail != FailureDetail::ReservedIdentity) return "?";
      return "reserved_identity";
    case 453:
      if (detail != FailureDetail::UnknownFamily) return "?";
      return "unknown_family";
    case 454:
      if (detail != FailureDetail::UnknownSubtype) return "?";
      return "unknown_subtype";
    case 455:
      if (detail != FailureDetail::UnterminatedChildren) return "?";
      return "unterminated_children";
    case 456:
      if (detail != FailureDetail::ModulusPrimalityBudgetExceeded) return "?";
      return "modulus_primality_budget_exceeded";
    case 457:
      if (detail != FailureDetail::CoefficientNotInField) return "?";
      return "coefficient_not_in_field";
    case 458:
      if (detail != FailureDetail::CoefficientOverflow) return "?";
      return "coefficient_overflow";
    case 459:
      if (detail != FailureDetail::DuplicateVariable) return "?";
      return "duplicate_variable";
    case 460:
      if (detail != FailureDetail::ExponentNotInteger) return "?";
      return "exponent_not_integer";
    case 461:
      if (detail != FailureDetail::ExponentNotNonnegativeInteger) return "?";
      return "exponent_not_nonnegative_integer";
    case 462:
      if (detail != FailureDetail::ExponentOverflow) return "?";
      return "exponent_overflow";
    case 463:
      if (detail != FailureDetail::ExponentTooLarge) return "?";
      return "exponent_too_large";
    case 464:
      if (detail != FailureDetail::MalformedEquation) return "?";
      return "malformed_equation";
    case 465:
      if (detail != FailureDetail::MalformedPow) return "?";
      return "malformed_pow";
    case 466:
      if (detail != FailureDetail::MaxBasisElements) return "?";
      return "max_basis_elements";
    case 467:
      if (detail != FailureDetail::MaxCoefficientBits) return "?";
      return "max_coefficient_bits";
    case 468:
      if (detail != FailureDetail::MaxDegree) return "?";
      return "max_degree";
    case 469:
      if (detail != FailureDetail::MaxPairsProcessed) return "?";
      return "max_pairs_processed";
    case 470:
      if (detail != FailureDetail::MaxReductionSteps) return "?";
      return "max_reduction_steps";
    case 471:
      if (detail != FailureDetail::MaxTotalTerms) return "?";
      return "max_total_terms";
    case 472:
      if (detail != FailureDetail::NonPolynomialExpression) return "?";
      return "non_polynomial_expression";
    case 473:
      if (detail != FailureDetail::ParseDepth) return "?";
      return "parse_depth";
    case 474:
      if (detail != FailureDetail::Timeout) return "?";
      return "timeout";
    case 475:
      if (detail != FailureDetail::UndeclaredVariable) return "?";
      return "undeclared_variable";
    case 476:
      if (detail != FailureDetail::VariableNotSymbol) return "?";
      return "variable_not_symbol";
    case 477:
      if (detail != FailureDetail::NonPrimeModulus) return "?";
      return "non_prime_modulus";
    case 478:
      if (detail != FailureDetail::ReducedBasisEmpty) return "?";
      return "reduced_basis_empty";
    case 479:
      if (detail != FailureDetail::CriticalIsolMatchOverflow) return "?";
      return "critical_isol_match_overflow";
    case 480:
      if (detail != FailureDetail::GroebnerUnivariateUnsolved) return "?";
      return "groebner_univariate_unsolved";
    case 481:
      if (detail != FailureDetail::InequalityRootsAbsent) return "?";
      return "inequality_roots_absent";
    case 482:
      if (detail != FailureDetail::CriticalPointsNotComplete) return "?";
      return "critical_points_not_complete";
    case 483:
      if (detail != FailureDetail::CriticalRootNotVerified) return "?";
      return "critical_root_not_verified";
    case 484:
      if (detail != FailureDetail::CriticalIsolationRefused) return "?";
      return "critical_isolation_refused";
    case 485:
      if (detail != FailureDetail::CriticalIsolCountMismatch) return "?";
      return "critical_isol_count_mismatch";
    case 486:
      if (detail != FailureDetail::CriticalIsolMatchAmbiguous) return "?";
      return "critical_isol_match_ambiguous";
    case 487:
      if (detail != FailureDetail::RelationFormLost) return "?";
      return "relation_form_lost";
    case 488:
      if (detail != FailureDetail::SampleSignNotDecidable) return "?";
      return "sample_sign_not_decidable";
    case 489:
      if (detail != FailureDetail::InequalitySolveRefused) return "?";
      return "inequality_solve_refused";
  }
  return "?";
}
std::string failure_matrix_as_text() {
  std::string out("family | kind | reason | producer\n");
  for_each_failure_matrix_entry([&out](const FailureMatrixEntry& entry) {
    std::string line;
    line += failure_family_name(entry.family);
    line += " | ";
    line += failure_kind_name(entry.kind);
    line += " | ";
    // REVIEW(contract)[UNCERTAIN]: entry.reason != None uses full (family,kind,code) equality, so a code-0 reason with a non-Count family/kind would reach failure_detail_name and print "?"; expected a code-based None check or a "?"-free fallback for code 0.
    line += entry.reason != FailureDetail::None ? failure_detail_name(entry.reason)
                                               : "(canal tipado)";
    line += " | ";
    line += entry.producer != nullptr ? entry.producer : "";
    out += line;
    out += '\n';
  });
  return out;
}

}  // namespace symmath
