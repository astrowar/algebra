// Diagnostico do build: relacao das operacoes publicas e seu estado.
#include "symmath/engine/status.hpp"

namespace symmath {

const char* symmath_version() { return "0.2.0-skeleton"; }

bool is_debug_stub_build() { return true; }

std::vector<Operation> declared_operations() {
  return {
      Operation::Expand,         Operation::ExpandAll,
      Operation::Factor,         Operation::FactorTerms,
      Operation::FactorList,     Operation::FactorComplete,
      Operation::FactorTermsList, Operation::Simplify,
      Operation::FullSimplify,   Operation::Refine,
      Operation::CandidateForms, Operation::BestCandidate,
      Operation::Together,
      Operation::Apart,          Operation::Cancel,
      Operation::DomainRestrictions, Operation::Collect,
      Operation::Coefficient,    Operation::CoefficientList,
      Operation::CoefficientRules, Operation::MonomialList,
      Operation::TermsList,      Operation::Exponent,
      Operation::Degree,         Operation::PolynomialQuotient,
      Operation::PolynomialRemainder, Operation::PolynomialGcd,
      Operation::Numerator,      Operation::Denominator,
      Operation::Part,           Operation::First,
      Operation::Last,           Operation::PartPath,
      Operation::Length,
      Operation::Substitute,     Operation::TrigExpand,
      Operation::TrigFactor,     Operation::TrigReduce,
      Operation::TrigToExp,      Operation::ExpToTrig,
      Operation::FunctionExpand, Operation::ComplexExpand,
      Operation::PowerExpand,    Operation::MatchQ,
      Operation::ReplaceAll,     Operation::ReplacePart,
      Operation::ReplaceAtLevels, Operation::HeadOf,
      Operation::Hold,           Operation::IsHeld,
      Operation::MapTerms,       Operation::ComposeFunctions,
      Operation::Nest,           Operation::NestList,
      Operation::NestWhile,      Operation::FoldLeft,
      Operation::CollectSubexpressions, Operation::RebuildNode,
      Operation::MapAtLevels,     Operation::MapThread,
      Operation::ApplyToArgs,     Operation::ApplyAtLevels,
      Operation::ExtendedValue,     Operation::CustomFunction,
      Operation::InactiveTerm,      Operation::PiecewiseTerm,
      Operation::DifferentiateMixed, Operation::LimitNested,
      Operation::LimitMultivariate, Operation::IntegrateIterated,
      Operation::Solve,           Operation::SolveValues,
      Operation::ReduceEquations, Operation::FindInstance,
      Operation::NRoots,          Operation::RootOf,
      Operation::NIntegrate,
      Operation::DerivativeOperator, Operation::IsDerivative,
      Operation::DerivativeOrders, Operation::TotalOrder,
      Operation::OperatorForm,
      Operation::Differentiate,   Operation::Integrate,
      Operation::IntegrateWithOptions, Operation::IntegrateOverRegion,
      Operation::DefiniteIntegral, Operation::Limit,
      Operation::TaylorSeries,    Operation::NormalSeries,
      Operation::ComposeSeries,   Operation::HasResidualTerm,
      Operation::SeriesExpansion,
      Operation::EvaluateNumeric,
      Operation::Transform};
}

const char* operation_name(Operation operation) {
  switch (operation) {
    case Operation::Expand: return "expand";
    case Operation::ExpandAll: return "expand_all";
    case Operation::Factor: return "factor";
    case Operation::FactorTerms: return "factor_terms";
    case Operation::FactorList: return "factor_list";
    case Operation::FactorComplete: return "factor_complete";
    case Operation::FactorTermsList: return "factor_terms_list";
    case Operation::Simplify: return "simplify";
    case Operation::FullSimplify: return "full_simplify";
    case Operation::Refine: return "refine";
    case Operation::CandidateForms: return "candidate_forms";
    case Operation::BestCandidate: return "best_candidate";
    case Operation::Together: return "together";
    case Operation::Apart: return "apart";
    case Operation::Cancel: return "cancel";
    case Operation::DomainRestrictions: return "domain_restrictions";
    case Operation::Collect: return "collect";
    case Operation::Coefficient: return "coefficient";
    case Operation::CoefficientList: return "coefficient_list";
    case Operation::CoefficientRules: return "coefficient_rules";
    case Operation::MonomialList: return "monomial_list";
    case Operation::TermsList: return "terms_list";
    case Operation::Exponent: return "exponent";
    case Operation::Degree: return "degree";
    case Operation::PolynomialQuotient: return "polynomial_quotient";
    case Operation::PolynomialRemainder: return "polynomial_remainder";
    case Operation::PolynomialGcd: return "polynomial_gcd";
    case Operation::Numerator: return "numerator";
    case Operation::Denominator: return "denominator";
    case Operation::Part: return "part";
    case Operation::First: return "first";
    case Operation::Last: return "last";
    case Operation::PartPath: return "part_path";
    case Operation::Length: return "length";
    case Operation::Substitute: return "substitute";
    case Operation::TrigExpand: return "trig_expand";
    case Operation::TrigFactor: return "trig_factor";
    case Operation::TrigReduce: return "trig_reduce";
    case Operation::TrigToExp: return "trig_to_exp";
    case Operation::ExpToTrig: return "exp_to_trig";
    case Operation::FunctionExpand: return "function_expand";
    case Operation::ComplexExpand: return "complex_expand";
    case Operation::PowerExpand: return "power_expand";
    case Operation::MatchQ: return "match_q";
    case Operation::ReplaceAll: return "replace_all";
    case Operation::ReplacePart: return "replace_part";
    case Operation::ReplaceAtLevels: return "replace_at_levels";
    case Operation::HeadOf: return "expression_head";
    case Operation::Hold: return "hold";
    case Operation::IsHeld: return "is_held";
    case Operation::MapTerms: return "map_terms";
    case Operation::ComposeFunctions: return "compose_functions";
    case Operation::RebuildNode: return "rebuild";
    case Operation::MapAtLevels: return "map_at_levels";
    case Operation::MapThread: return "map_thread";
    case Operation::ApplyToArgs: return "apply_to_args";
    case Operation::ApplyAtLevels: return "apply_at_levels";
    case Operation::Nest: return "nest";
    case Operation::NestList: return "nest_list";
    case Operation::NestWhile: return "nest_while";
    case Operation::FoldLeft: return "fold_left";
    case Operation::CollectSubexpressions: return "collect_subexpressions";
    case Operation::ExtendedValue: return "positive_infinity/indeterminate/...";
    case Operation::CustomFunction: return "custom_function";
    case Operation::InactiveTerm: return "inactive";
    case Operation::PiecewiseTerm: return "piecewise";
    case Operation::DifferentiateMixed: return "differentiate(mistas)";
    case Operation::LimitNested: return "limit_nested";
    case Operation::LimitMultivariate: return "limit_multivariate";
    case Operation::IntegrateIterated: return "integrate_iterated";
    case Operation::Solve: return "solve";
    case Operation::SolveValues: return "solve_values";
    case Operation::ReduceEquations: return "reduce_equations";
    case Operation::FindInstance: return "find_instance";
    case Operation::NRoots: return "nroots";
    case Operation::RootOf: return "root_of";
    case Operation::NIntegrate: return "nintegrate";
    case Operation::Differentiate: return "differentiate";
    case Operation::DerivativeOperator: return "derivative_operator";
    case Operation::IsDerivative: return "is_derivative_operator";
    case Operation::DerivativeOrders: return "derivative_orders";
    case Operation::TotalOrder: return "total_order";
    case Operation::OperatorForm: return "operator_form";
    case Operation::Integrate: return "integrate";
    case Operation::IntegrateWithOptions: return "integrate(options)";
    case Operation::IntegrateOverRegion: return "integrate_over";
    case Operation::DefiniteIntegral: return "integrate_definite";
    case Operation::Limit: return "limit";
    case Operation::TaylorSeries: return "taylor";
    case Operation::NormalSeries: return "normal_series";
    case Operation::ComposeSeries: return "compose_series";
    case Operation::HasResidualTerm: return "has_residual_term";
    case Operation::SeriesExpansion: return "series";
    case Operation::EvaluateNumeric: return "evaluate_numeric";
    case Operation::Transform: return "transform";
  }
  return "?";
}

bool operation_is_stub(Operation operation) {
  // Operacoes com implementacao matematica REAL neste estagio:
  //   * engine-runtime (composition/traversal/rules/status/definitions): map/nest/fold/select
  //     e os dois motores (transform por RuleSet, rewrite por RewriteTable);
  //   * demais operacoes seguem sem implementacao ate as fases posteriores.
  switch (operation) {
    case Operation::Length:            // conta operandos da AST (core)
    case Operation::Transform:         // ponto fixo por regras (rules.cpp)
    case Operation::MapTerms:          // map_terms/map_at_levels (composition.cpp)
    case Operation::MapAtLevels:
    case Operation::MapThread:
    case Operation::ComposeFunctions:  // compose/compose_functions
    case Operation::Nest:
    case Operation::NestList:
    case Operation::NestWhile:
    case Operation::FoldLeft:
    case Operation::CollectSubexpressions:  // select_subexpressions
      return false;
    default:
      return true;
  }
}

}  // namespace symmath
