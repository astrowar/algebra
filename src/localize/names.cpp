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
  // REVIEW(contract)[CONFIRMED]: static_cast<ComponentBlockCause>(999) -> "unknown", the same literal as ComponentBlockCause::Unknown; expected a distinct out-of-range literal so an invalid value stays detectable.
  return "unknown";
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
  // REVIEW(contract)[CONFIRMED]: static_cast<ContinuityClass>(999) -> "undetermined", the same literal as ContinuityClass::Undetermined (alias documented in names.hpp); expected a distinct out-of-range literal so an invalid value stays detectable.
  return "undetermined";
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
  // REVIEW(contract)[CONFIRMED]: static_cast<ElementarityVerdict>(999) -> "undecided", the same literal as ElementarityVerdict::Undecided (alias documented in names.hpp); expected a distinct out-of-range literal so an invalid value stays detectable.
  return "undecided";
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
  // REVIEW(contract)[CONFIRMED]: static_cast<Parity>(999) -> "unknown", the same literal as Parity::Unknown (names.hpp states only "never null", no fallback); expected a distinct out-of-range literal so an invalid value stays detectable.
  return "unknown";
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
  // REVIEW(contract)[CONFIRMED]: static_cast<RelationVerdict>(999) -> "undecided", the same literal as RelationVerdict::Undecided (alias documented in names.hpp); expected a distinct out-of-range literal so an invalid value stays detectable.
  return "undecided";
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
  // REVIEW(contract)[CONFIRMED]: static_cast<SolveRefusal>(999) -> "unclassified_solve_refusal", but names.hpp promises "?" for out-of-table values; expected header and code to agree on one fallback.
  return "unclassified_solve_refusal";   // fora de faixa: nome honesto, nunca string nula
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
  // REVIEW(defect)[CONFIRMED]: dispatch keys only on detail.code, ignoring family/kind, and has no case 0 -> FailureDetail::None returns "?" and {Count,None,1} returns the code-1 literal; expected lookup by full (family,kind,code) with a literal for None.
  switch (detail.code) {
    // REVIEW(defect)[CONFIRMED]: codes 1-110 return Portuguese prose with spaces/non-ASCII (105 of 110), not the ASCII snake_case token the failure-matrix norm requires, and 18 literals exceed the 63 usable bytes of SYM_UI_MAX_QUAL; expected snake_case literals of at most 63 bytes.
    case 1: return "adjugate: matriz quadrada não-vazia exigida";
    case 2: return "big_o: ordem negativa é entrada inválida";
    case 3: return "binomial: argumentos não-nulos exigidos";
    case 4: return "characteristic_polynomial: a variavel precisa ser um Symbol";
    case 5: return "characteristic_polynomial: charpoly fora do teto";
    case 6: return "characteristic_polynomial: exige matriz quadrada";
    case 7: return "characteristic_polynomial: fora do dominio racional/simbolico";
    case 8: return "characteristic_polynomial: variavel colide com simbolo da matriz";
    case 9: return "cofactor: determinante do menor indisponível";
    case 10: return "columnspace: redução não decidível para esta matriz";
    case 11: return "commutator: exige os dois lados quadrados de mesma ordem";
    case 12: return "cross: exige exatamente 3 entradas em cada vetor";
    case 13: return "derivative_of: ordem negativa nao significa integral neste projeto";
    case 14: return "dot: vetores de tamanhos diferentes nao tem produto interno definido";
    case 15: return "even/odd: sujeito precisa ser funcao abstrata (Fn com identidade)";
    case 16: return "finite_difference: iteracao sem forma";
    case 17: return "finite_difference: operando nulo";
    case 18: return "finite_difference: ordem acima do teto local 64";
    case 19: return "finite_difference: ordem negativa";
    case 20: return "function_of: sujeito nulo";
    case 21: return "function_of: variavel obrigatoria (dependencia sem alvo eh claim vazio)";
    case 22: return "harmonic_number: argumento não-nulo exigido";
    case 23: return "harmonic_number: argumentos não-nulos exigidos";
    case 24: return "hyperexpand_c_pole";
    case 25: return "hyperexpand_degree_over_budget";
    case 26: return "hyperexpand_invalid_expression";
    case 27: return "hyperexpand_parameters_not_rational";
    case 28: return "hyperexpand_series_not_terminating";
    case 29: return "increasing_on: intervalo exige os dois limites nao-nulos";
    case 30: return "increasing_on: sujeito nulo";
    case 31: return "injective: dominio explicito obrigatorio (claim global sem escopo recusada)";
    case 32: return "injective: sujeito nulo";
    case 33: return "integrate_monomial: polo simples fora da família";
    case 34: return "interpolate: componente fora do alcance";
    case 35: return "interpolate: interpolante sem nós";
    case 36: return "interpolate: nós não-monotônicos (direção de marcha ambígua)";
    case 37: return "interpolate: ponto fora do domínio dos nós (sem extrapolação silenciosa)";
    case 38: return "matmul: colunas do lado esquerdo precisam igualar linhas do lado direito";
    case 39: return "matrix_add: exige dimensoes identicas (nao ha broadcast implicito)";
    case 40: return "Matrix::at: coordenada fora do alcance (indice e base 1)";
    case 41: return "Matrix::block: coluna fora do alcance";
    case 42: return "Matrix::block: linha fora do alcance";
    case 43: return "Matrix::from_function: dimensoes positivas e funcao de construcao exigidas";
    case 44: return "Matrix::from_rows: linhas com comprimentos diferentes nao formam matriz";
    case 45: return "Matrix::identity: tamanho positivo exigido";
    case 46: return "matrix_power: exige matriz quadrada";
    case 47: return "matrix_power: expoente negativo exige matriz invertivel";
    case 48: return "matrix_power: -exponent estoura o intervalo de long long";
    case 49: return "matrix_scale: escalar ausente nao multiplica matriz";
    case 50: return "matrix_sub: exige dimensoes identicas (nao ha broadcast implicito)";
    case 51: return "Matrix::with_entry: coordenada fora do alcance (indice e base 1)";
    case 52: return "matvec: tamanho do vetor precisa igualar o numero de colunas";
    case 53: return "minor: índice fora do intervalo (1-based)";
    case 54: return "mixed_partial_of: ordem fracionária/simbólica/fora-do-intervalo";
    case 55: return "mixed_partial_of: ordem negativa — use integrate()";
    case 56: return "mixed_partial_of: par (variável, ordem) ilegível";
    case 57: return "n_value: ApplyNotSupported";
    case 58: return "n_value_complex: dígitos deve ser positivo";
    case 59: return "n_value_complex: fora da aritmetica exata em Q(i)";
    case 60: return "n_value: dígitos deve ser positivo";
    case 61: return "n_value: fora da aritmetica exata";
    case 62: return "n_value: PiecewiseNotSupported";
    case 63: return "norm_sq: exige ao menos uma coordenada";
    case 64: return "nullspace: entradas não-racionais";
    case 65: return "part All: raiz atomica sem partes";
    case 66: return "part: especie de indice desconhecida";
    case 67: return "part: posicao a partir do fim fora de alcance";
    case 68: return "part: posicao fora de alcance";
    case 69: return "part: span fora de alcance";
    case 70: return "periodic: periodo racional precisa ser positivo";
    case 71: return "periodic: sujeito precisa ser funcao abstrata (Fn com identidade)";
    case 72: return "permanent: entradas não-racionais";
    case 73: return "permanent: matriz quadrada não-vazia com n <= 12 (Ryser O(n·2^n))";
    case 74: return "polygamma: argumentos não-nulos exigidos";
    case 75: return "product_node: termo e limites devem ser expressões não-nulas";
    case 76: return "rank: redução não decidível para esta matriz";
    case 77: return "replace_part[Index]: All seleciona multiplas partes — use Position/FromEnd";
    case 78: return "replace_part[Index]: especie de indice desconhecida";
    case 79: return "replace_part[Index]: posicao a partir do fim fora do alcance";
    case 80: return "replace_part[Index]: posicao fora do alcance da arvore";
    case 81: return "replace_part[Index]: Span seleciona multiplas partes — use Position/FromEnd";
    case 82: return "replace_part: substituto nulo";
    case 83: return "rowspace: redução não decidível para esta matriz";
    case 84: return "series_coefficient: coeficiente ausente";
    case 85: return "series_coefficient: índice negativo é entrada inválida";
    case 86: return "series_coefficient: série inexistente (ausência)";
    case 87: return "special_polynomial: alpha deve ser racional >= 0";
    case 88: return "special_polynomial: argumentos não-nulos exigidos";
    case 89: return "special_polynomial: n acima do teto local 64";
    case 90: return "special_polynomial: n deve ser inteiro >= 0";
    case 91: return "special_polynomial: n negativo";
    case 92: return "special_polynomial: recorrência sem forma";
    case 93: return "special_polynomial: variável não-nula exigida";
    case 94: return "sum_node: termo e limites devem ser expressões não-nulas";
    case 95: return "trace: so matrices quadradas tem traco";
    case 96: return "truncate_to_order: ordem negativa é entrada inválida";
    case 97: return "vector geometry: vetores precisam ter a mesma dimensao positiva";
    case 98: return "zeta: argumento não-nulo exigido";
    case 99: return "zeta_deriv: argumentos não-nulos exigidos";
    case 100: return "zeta_deriv: ordem k deve ser inteiro >= 0";
    case 101: return "recusa de differentiate: fora das regras de derivacao";
    case 102: return "recusa de differentiate: ordem fracionaria/simbolica";
    case 103: return "recusa de differentiate: ordem negativa";
    case 104: return "recusa de differentiate: cadeia indeterminavel";
    case 105: return "recusa de differentiate: hipotese de sinal nao declarada";
    case 106: return "greater_checked: termino nulo";
    case 107: return "less_checked: termino nulo";
    case 108: return "equal_checked: termino nulo";
    case 109: return "decreasing_on: sujeito nulo";
    case 110: return "decreasing_on: intervalo exige os dois limites nao-nulos";
    case 111: return "abs_pattern_expected";
    case 112: return "addend_absent";
    case 113: return "angle_cos_dimension_mismatch";
    case 114: return "angle_cos_zero_norm";
    case 115: return "apply_fn_null_term";
    case 116: return "apply_fn_target_not_a_list";
    case 117: return "assignment_budget_exceeded";
    case 118: return "basis_poly_mismatch";
    case 119: return "basis_size_mismatch";
    case 120: return "beta reduction reached the internal round ceiling (kBetaRounds)";
    case 121: return "binding_incomplete";
    case 122: return "binomial_division_not_exact";
    case 123: return "binomial_negative_argument";
    case 124: return "budget_exhausted";
    case 125: return "bvp_backend_not_implemented";
    case 126: return "candidate_contains_zero";
    case 127: return "candidate_not_monic";
    case 128: return "candidate_search_truncated";
    case 129: return "chain_direction_conflict";
    case 130: return "change_of_variables_needs_first_order_vars";
    case 131: return "change_of_variables_needs_two_components";
    case 132: return "change_of_variables_needs_two_vars";
    case 133: return "change_of_variables_singular_jacobian";
    case 134: return "classify_critical_point: dimensao do ponto != numero de variaveis";
    case 135: return "classify_critical_point: vars vazias";
    case 136: return "coefficient_outside_long_long";
    case 137: return "coefficient_vanishes";
    case 138: return "collect_render_failed";
    case 139: return "comparison_within_machine_tolerance";
    case 140: return "component_out_of_range";
    case 141: return "compose_empty_step_list";
    case 142: return "compose_null_functor";
    case 143: return "compose_step_returns_absence";
    case 144: return "constraint_invalid";
    case 145: return "constraint_not_evaluable";
    case 146: return "continuity_null_operand";
    case 147: return "crt_empty";
    case 148: return "crt_insoluble";
    case 149: return "crt_inverse_unavailable";
    case 150: return "crt_nonpositive_modulus";
    case 151: return "crt_size_mismatch";
    case 152: return "curl_needs_3_vars";
    case 153: return "degree_ceiling_exceeded";
    case 154: return "degree_out_of_range";
    case 155: return "denominator_base_not_matched";
    case 156: return "derivative_chain_undetermined";
    case 157: return "design_row_length_mismatch";
    case 158: return "diagonalize_real_only";
    case 159: return "diff_order_not_positive_int";
    case 160: return "direction_out_of_range";
    case 161: return "divisor_absent";
    case 162: return "divisor_enumeration_over_budget";
    case 163: return "divisor_sign_unknown";
    case 164: return "eigensystem_basis_incomplete";
    case 165: return "eigensystem_failed";
    case 166: return "eliminated_variable_not_declared";
    case 167: return "em_bound_uncertified";
    case 168: return "em_derivative_unavailable";
    case 169: return "em_step_unsupported";
    case 170: return "empty_design";
    case 171: return "empty_event_list";
    case 172: return "empty_formula";
    case 173: return "euler_phi_nonpositive";
    case 174: return "exponent_not_even_positive";
    case 175: return "exponent_not_odd";
    case 176: return "expression_not_a_list";
    case 177: return "factorial_negative";
    case 178: return "factorization_incomplete";
    case 179: return "find_root_start_not_rational";
    case 180: return "fixed_point_functor_returns_absence";
    case 181: return "fixed_point_iteration_ceiling_exceeded";
    case 182: return "fixed_point_memory_budget_exceeded";
    case 183: return "fixed_point_node_ceiling_exceeded";
    case 184: return "fixed_point_structural_cycle";
    case 185: return "fold_left_iteration_ceiling_exceeded";
    case 186: return "fold_left_memory_budget_exceeded";
    case 187: return "fold_left_null_element";
    case 188: return "fold_left_null_initial";
    case 189: return "fold_left_null_operation";
    case 190: return "fold_left_operation_returns_absence";
    case 191: return "gauss_theorem_cube_bound_null";
    case 192: return "gauss_theorem_cube_needs_three_components";
    case 193: return "gauss_theorem_cube_variable_null";
    case 194: return "gauss_theorem_ellipsoid_needs_three_components";
    case 195: return "gauss_theorem_ellipsoid_offset_center_not_rational";
    case 196: return "gauss_theorem_ellipsoid_offset_needs_three_components";
    case 197: return "gauss_theorem_ellipsoid_offset_radius_not_positive";
    case 198: return "gauss_theorem_ellipsoid_offset_variable_null";
    case 199: return "gauss_theorem_ellipsoid_radius_not_positive";
    case 200: return "gauss_theorem_ellipsoid_variable_null";
    case 201: return "gauss_theorem_paraboloid_needs_three_components";
    case 202: return "gauss_theorem_paraboloid_radius_not_positive";
    case 203: return "gauss_theorem_paraboloid_variable_null";
    case 204: return "gauss_theorem_sphere_needs_three_components";
    case 205: return "gauss_theorem_sphere_radius_not_positive";
    case 206: return "gauss_theorem_sphere_variable_null";
    case 207: return "gcd_euclid_over_budget";
    case 208: return "gcd_no_shared_atom";
    case 209: return "gcd_parametric_render_failed";
    case 210: return "gcd_parametric_split_failed";
    case 211: return "gcd_render_failed";
    case 212: return "gcd_unit_not_published";
    case 213: return "generator_remainder_nonzero";
    case 214: return "gosper_budget_exceeded";
    case 215: return "gosper_factorization_failed";
    case 216: return "gosper_no_telescoping_certificate";
    case 217: return "gosper_non_symbol_index";
    case 218: return "gosper_not_hypergeometric";
    case 219: return "gosper_null_operand";
    case 220: return "gosper_telescoping_found";
    case 221: return "gosper_verification_failed";
    case 222: return "gosper_zero_ratio";
    case 223: return "gosper_zero_term";
    case 224: return "green_theorem_bound_null";
    case 225: return "groebner_not_zero_dimensional";
    case 226: return "groebner_overflow";
    case 227: return "groebner_resource_limit";
    case 228: return "gs_dimension_mismatch";
    case 229: return "gs_empty_input";
    case 230: return "gs_input_linearly_dependent";
    case 231: return "guess_null_operand";
    case 232: return "guess_outside_slice";
    case 233: return "hessian_symmetry_unchecked";
    case 234: return "inequality_intersection_unreadable";
    case 235: return "integrate_iterated_with_change_of_variables_needs_two_ranges";
    case 236: return "integrate_iterated_with_change_of_variables_variable_null";
    case 237: return "interval_layer_critical_points_incomplete";
    case 238: return "interval_layer_critical_root_not_verified";
    case 239: return "interval_layer_isolation_incomplete";
    case 240: return "interval_layer_non_rational";
    case 241: return "interval_layer_non_univariate";
    case 242: return "interval_layer_sample_not_decidable";
    case 243: return "lagrange_kkt_inequalities_constraint_value_not_rational";
    case 244: return "lagrange_kkt_inequalities_needs_constraints";
    case 245: return "lagrange_kkt_inequalities_needs_vars";
    case 246: return "lagrange_kkt_inequality_constraint_value_not_rational";
    case 247: return "lagrange_kkt_inequality_needs_vars";
    case 248: return "lagrange_multiplier_constraint_value_not_rational";
    case 249: return "lagrange_multiplier_cubic_constraint_value_not_rational";
    case 250: return "lagrange_multiplier_cubic_needs_two_vars";
    case 251: return "lagrange_multiplier_multi_constraint_value_not_rational";
    case 252: return "lagrange_multiplier_multi_needs_constraints";
    case 253: return "lagrange_multiplier_n_constraint_value_not_rational";
    case 254: return "lagrange_multiplier_n_needs_vars";
    case 255: return "lagrange_multiplier_needs_two_vars";
    case 256: return "lagrange_multiplier_newton_constraint_value_not_rational";
    case 257: return "lagrange_multiplier_newton_initial_point_not_rational";
    case 258: return "lagrange_multiplier_newton_multi_constraint_value_not_rational";
    case 259: return "lagrange_multiplier_newton_multi_initial_point_not_rational";
    case 260: return "lagrange_multiplier_newton_multi_needs_vars";
    case 261: return "lagrange_multiplier_newton_n_constraint_value_not_rational";
    case 262: return "lagrange_multiplier_newton_n_initial_point_not_rational";
    case 263: return "lagrange_multiplier_newton_n_needs_vars";
    case 264: return "lagrange_multiplier_newton_needs_two_vars";
    case 265: return "lagrange_multiplier_quad_constraint_value_not_rational";
    case 266: return "lagrange_multiplier_quad_needs_two_vars";
    case 267: return "line_integral_needs_two_components";
    case 268: return "line_integral_variable_null";
    case 269: return "list_without_matrix_origin_tag";
    case 270: return "map_list_element_returns_absence";
    case 271: return "map_list_null_functor";
    case 272: return "map_list_operand_not_a_list";
    case 273: return "map_term_null_function_term";
    case 274: return "map_thread_lists_length_mismatch";
    case 275: return "map_thread_operand_not_a_list";
    case 276: return "matrix_tag_payload_malformed";
    case 277: return "middle_term_mismatch";
    case 278: return "missing_boundary_conditions";
    case 279: return "mod_pow_nonpositive_modulus";
    case 280: return "modular_inverse_nonpositive_modulus";
    case 281: return "modulus_denominator_not_invertible";
    case 282: return "modulus_le_one";
    case 283: return "modulus_not_prime";
    case 284: return "multi_inequality_atom_not_proved";
    case 285: return "multi_inequality_non_strict_atom";
    case 286: return "multinomial_empty";
    case 287: return "multinomial_negative_part";
    case 288: return "multinomial_negative_total";
    case 289: return "multinomial_sum_mismatch";
    case 290: return "multiplier_absent";
    case 291: return "multiplier_sign_unknown";
    case 292: return "negative_exponent_needs_inverse";
    case 293: return "nest_list_functor_returns_absence";
    case 294: return "nest_list_iteration_ceiling_exceeded";
    case 295: return "nest_list_memory_budget_exceeded";
    case 296: return "nest_list_negative_times";
    case 297: return "nest_list_null_functor";
    case 298: return "nest_while_memory_budget_exceeded";
    case 299: return "nest_while_predicate_holds_at_iteration_limit";
    case 300: return "no_event_detection_hook";
    case 301: return "no_feasible_start";
    case 302: return "no_sign_change_in_bracket";
    case 303: return "no_unique_symbol";
    case 304: return "non_affine_in_variable";
    case 305: return "non_atomic_variable";
    case 306: return "non_elementary_decision_incomplete";
    case 307: return "non_elementary_elliptic_cubic";
    case 308: return "non_elementary_erf_polynomial";
    case 309: return "non_elementary_exp_exp_tower";
    case 310: return "non_elementary_exp_polynomial";
    case 311: return "non_elementary_exp_rational";
    case 312: return "non_elementary_exp_trig_polynomial";
    case 313: return "non_elementary_fractional_power";
    case 314: return "non_elementary_hermite_sqrt";
    case 315: return "non_elementary_hyperelliptic";
    case 316: return "non_elementary_hyperelliptic_high_degree";
    case 317: return "non_elementary_log_log_tower";
    case 318: return "non_elementary_trig_exp_polynomial";
    case 319: return "non_elementary_trig_polynomial";
    case 320: return "non_gaussian_root_pair";
    case 321: return "non_polynomial_inequality";
    case 322: return "non_rational_interval_bounds";
    case 323: return "non_strict_interval_critical_not_classified";
    case 324: return "non_strict_sign_not_proved";
    case 325: return "nonlinear_constant";
    case 326: return "normal_equations_failed";
    case 327: return "normal_equations_inconsistent";
    case 328: return "normal_matrix_failed";
    case 329: return "normal_rhs_failed";
    case 330: return "not_coprime";
    case 331: return "not_diagonalizable";
    case 332: return "not_in_non_elementary_class";
    case 333: return "not_propositional";
    case 334: return "not_rationalizable";
    case 335: return "null_boundary_value";
    case 336: return "null_condition";
    case 337: return "null_expression";
    case 338: return "numerator_not_univariate";
    case 339: return "ordering_not_decidable";
    case 340: return "orientation_mismatch";
    case 341: return "outside_polynomial_domain";
    case 342: return "outside_trig_family";
    case 343: return "parity_conflict_even_odd";
    case 344: return "parity_form_outside_rational_domain";
    case 345: return "parity_not_proved";
    case 346: return "parity_null_operand";
    case 347: return "partial_fractions_failed";
    case 348: return "pole_shape_unsupported";
    case 349: return "poles_not_distinct";
    case 350: return "poly_division_failed";
    case 351: return "power_even_requires_nonnegative";
    case 352: return "primeq_budget_exceeded";
    case 353: return "primeq_negative";
    case 354: return "project_onto_dimension_mismatch";
    case 355: return "project_onto_zero_axis";
    case 356: return "quadratic_form_minor_undecided";
    case 357: return "quadratic_form_non_symmetric_input";
    case 358: return "quadratic_form_not_square";
    case 359: return "rebuild_failed";
    case 360: return "reciprocal_sign_premise_missing";
    case 361: return "reduce_failed";
    case 362: return "relation_expected";
    case 363: return "relation_is_equation_use_solve";
    case 364: return "relation_neq_unsupported";
    case 365: return "relation_not_an_atom";
    case 366: return "residual_failed";
    case 367: return "residue_derivative_unavailable";
    case 368: return "residue_limit_unknown";
    case 369: return "residue_log_not_meromorphic";
    case 370: return "residue_null_operand";
    case 371: return "residue_pole_order_above_cap";
    case 372: return "root_candidate_cap_exceeded";
    case 373: return "s_polynomial_remainder_nonzero";
    case 374: return "scan_interrupted_by_budget";
    case 375: return "select_null_expression";
    case 376: return "sign_premise_missing";
    case 377: return "singularities_denominator_zero";
    case 378: return "singularities_not_rational";
    case 379: return "singularities_null_operand";
    case 380: return "singularities_solve_partial";
    case 381: return "square_free_deflation_failed";
    case 382: return "square_free_degree_below_one";
    case 383: return "square_free_non_atomic_variable";
    case 384: return "square_free_outside_polynomial_domain";
    case 385: return "square_free_render_failed";
    case 386: return "square_free_scalar_quotient_failed";
    case 387: return "state_back_substitution_not_implemented";
    case 388: return "stiffness_measure_not_implemented";
    case 389: return "stokes_theorem_disk_radius_not_positive";
    case 390: return "stokes_theorem_graph_bound_null";
    case 391: return "stokes_theorem_graph_needs_three_components";
    case 392: return "stokes_theorem_graph_variable_null";
    case 393: return "stokes_theorem_hemisphere_needs_three_components";
    case 394: return "stokes_theorem_hemisphere_radius_not_positive";
    case 395: return "stokes_theorem_hemisphere_variable_null";
    case 396: return "stokes_theorem_paraboloid_needs_three_components";
    case 397: return "stokes_theorem_paraboloid_radius_not_positive";
    case 398: return "stokes_theorem_paraboloid_variable_null";
    case 399: return "stokes_theorem_triangle_needs_three_components";
    case 400: return "stokes_theorem_triangle_variable_null";
    case 401: return "strict_sign_not_proved";
    case 402: return "system_without_unknowns";
    case 403: return "system_without_variable";
    case 404: return "term_divisible_by_other_leading";
    case 405: return "total_scan_work_over_budget";
    case 406: return "trailing_input";
    case 407: return "trig_lattice_argument_not_affine";
    case 408: return "trig_lattice_cell_not_decided";
    case 409: return "trig_lattice_no_trig_term";
    case 410: return "trig_lattice_non_univariate";
    case 411: return "trig_lattice_period_too_large";
    case 412: return "trig_lattice_poly_argument_not_polynomial";
    case 413: return "trig_lattice_poly_mixed_arguments";
    case 414: return "trig_lattice_poly_mixed_partition_incomplete";
    case 415: return "trig_lattice_poly_mixed_too_many_arguments";
    case 416: return "trig_lattice_poly_partition_incomplete";
    case 417: return "trig_lattice_term_not_supported";
    case 418: return "trig_lattice_unsupported_function";
    case 419: return "unsupported_constraint_form";
    case 420: return "variable_absent_from_denominator";
    case 421: return "variable_not_in_relation";
    case 422: return "variable_not_present";
    case 423: return "vector_field_length_mismatch";
    case 424: return "vector_field_not_a_list";
    case 425: return "vector_ops_empty_vars";
    case 426: return "zero_divisor";
    case 427: return "zero_multiplier_collapse";
    case 428: return "zero_polynomial_has_no_factors";
    case 429: return "zero_polynomial_in_s_polynomial";
    case 430: return "zero_pow_zero";
    case 431: return "condition_contains_constant";
    case 432: return "derivative_absent";
    case 433: return "evaluation_absent";
    case 434: return "condition_undecided";
    case 435: return "non_rational_coefficient";
    case 436: return "substitution_absent";
    case 437: return "unclassified_relation_witness_refusal";
    case 438: return "em_antiderivative_unavailable";
    case 439: return "em_term_not_evaluable";
    case 440: return "critical_value_not_digitizable";
    case 441: return "critical_isolation_incomplete";
    case 442: return "critical_points_not_rational";
    case 443: return "critical_isolation_over_budget";
    case 444: return "constant_order_not_decidable";
    case 445: return "arity_invariant";
    case 446: return "bad_payload";
    case 447: return "depth_budget";
    case 448: return "empty_name";
    case 449: return "missing_children_list";
    case 450: return "missing_family_separator";
    case 451: return "null_child";
    case 452: return "reserved_identity";
    case 453: return "unknown_family";
    case 454: return "unknown_subtype";
    case 455: return "unterminated_children";
    case 456: return "modulus_primality_budget_exceeded";
    case 457: return "coefficient_not_in_field";
    case 458: return "coefficient_overflow";
    case 459: return "duplicate_variable";
    case 460: return "exponent_not_integer";
    case 461: return "exponent_not_nonnegative_integer";
    case 462: return "exponent_overflow";
    case 463: return "exponent_too_large";
    case 464: return "malformed_equation";
    case 465: return "malformed_pow";
    case 466: return "max_basis_elements";
    case 467: return "max_coefficient_bits";
    case 468: return "max_degree";
    case 469: return "max_pairs_processed";
    case 470: return "max_reduction_steps";
    case 471: return "max_total_terms";
    case 472: return "non_polynomial_expression";
    case 473: return "parse_depth";
    case 474: return "timeout";
    case 475: return "undeclared_variable";
    case 476: return "variable_not_symbol";
    case 477: return "non_prime_modulus";
    case 478: return "reduced_basis_empty";
    case 479: return "critical_isol_match_overflow";
    case 480: return "groebner_univariate_unsolved";
    case 481: return "inequality_roots_absent";
    case 482: return "critical_points_not_complete";
    case 483: return "critical_root_not_verified";
    case 484: return "critical_isolation_refused";
    case 485: return "critical_isol_count_mismatch";
    case 486: return "critical_isol_match_ambiguous";
    case 487: return "relation_form_lost";
    case 488: return "sample_sign_not_decidable";
    case 489: return "inequality_solve_refused";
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
