// Diagnostico do build: relacao das operacoes publicas e seu estado.
#include "symmath/engine/status.hpp"

namespace symmath {

// [META-LEGACY] Bump 0.2.0-skeleton -> 0.3.0: a era das features completas (solver-engine,
// funcoes abstratas, familias trig) encerra o estagio esqueleto. Dupla origem da mudanca:
// todo-audit/META-LEGACY (probe executável por operacao) + lote fix-demo-apis (achado
// independente em operation_is_stub). Historico preservado em docs/archive/.
// Bump 0.3.0 -> 0.4.0: alinhado à tag v0.4.0 (milestone da sessão 2026-12-16: unificação
// de API classes A+B, faces ODE novas, integrais definidas com semântica WL de três canais,
// slimming de tamanho -16.6% e REPL nível-Python em ui/). Ver docs/size_ledger.md §§8-13.
// Bump 0.4.0 -> 0.4.2 (ordem do dono, dez/2026): marco "Numeric Core estável" — consolidação
// pós-arbitragem de alocação (INLINE-LIMBS/R1/R3/R5: churn -97%, solve ×5.5), memória com budget
// estruturado de 256KB (R4), Q(i) cidadão tático (Gaussian/n_value/find_root honesto/roots reticulado),
// digitacao de transcendentes distributiva com NumericOrigin, FTC paramétrico, desigualdades completas
// (spec do dono), Airy paramétrico + families EDO ampliadas (OdeSupportStatus, OAS-001) e corpus REPL
// triple-validado (golden+GT Wolfram). Ver docs/arbitragem_rodada_consolidacao.md.
// Bump 0.4.2 -> 0.5.0 (ordem do dono, dez/2026): era das OPERAÇÕES COMPLETAS — diferenciação
// de primeira classe (átomos Derivative estruturais + hypothesis FunctionOf + Leibniz), declaração
// first-class y=function(x) com escopo-local dsolve(e,y,x), separador ';' unificado stdin/-c,
// paridade NDSolve (tolerâncias nomeadas com testemunha + validação GT externo), campanhas
// adversariais consolidadas (DAS-001/DAS-comb/COMB-001/integrações trig+recorrência+N2 backlog),
// ProofOrigin nos Results, analyze_rational, recorrências lineares, faces list/map/apply/at/plot,
// numv distributivo com Q(i) e FTC paramétrico, desigualdades completas (spec §14 do dono).
const char* symmath_version() { return "0.6.0"; }

// [META-LEGACY] Semantica honesta: NAO ha mais esqueleto fiel algum no catalogo apos os
// lotes reais; o estado TRUE por operacao vive em declared_operations()/operation_is_stub().
// A funcao PERMANECE para diagnosticos de builds futuros parcialmente-stub. Assinatura
// intocada (compatibilidade aditiva); arbitragem do orquestrador registrada no relatorio.
bool is_debug_stub_build() { return false; }

std::vector<Operation> declared_operations() {
  return {
      Operation::Expand, Operation::ExpandAll, Operation::Factor, Operation::FactorTerms,
      Operation::FactorList, Operation::FactorComplete, Operation::FactorContentAndPrimitive, Operation::Simplify,
      Operation::Refine, Operation::CandidateForms, Operation::BestCandidate, Operation::FullSimplify,
      Operation::Together, Operation::Apart, Operation::Cancel, Operation::DomainRestrictions,
      Operation::Collect, Operation::Coefficient, Operation::CoefficientList, Operation::CoefficientRules,
      Operation::MonomialList, Operation::TermsList, Operation::Exponent, Operation::Degree,
      Operation::PolynomialQuotient, Operation::PolynomialRemainder, Operation::PolynomialGcd, Operation::Numerator,
      Operation::Denominator, Operation::Part, Operation::First, Operation::Last,
      Operation::PartPath, Operation::Length, Operation::Substitute, Operation::TrigExpand,
      Operation::TrigFactor, Operation::TrigReduce, Operation::TrigToExp, Operation::ExpToTrig,
      Operation::FunctionExpand, Operation::ComplexExpand, Operation::PowerExpand, Operation::MatchQ,
      Operation::ReplaceAll, Operation::ReplacePart, Operation::ReplaceAtLevels, Operation::HeadOf,
      Operation::Hold, Operation::IsHeld, Operation::MapAtLevels, Operation::MapThread,
      Operation::ApplyToArgs, Operation::ApplyAtLevels, Operation::RebuildNode, Operation::Nest,
      Operation::NestList, Operation::NestWhile, Operation::FoldLeft, Operation::SelectSubexpressions,
      Operation::MapTerms, Operation::ComposeFunctions, Operation::DerivativeOperator, Operation::IsDerivative,
      Operation::DerivativeOrders, Operation::TotalOrder, Operation::OperatorForm, Operation::ExtendedValue,
      Operation::CustomFunction, Operation::InactiveTerm, Operation::PiecewiseTerm, Operation::DifferentiateMixed,
      Operation::LimitNested, Operation::LimitMultivariate, Operation::IntegrateIterated, Operation::Solve,
      Operation::SolveValues, Operation::ReduceEquations, Operation::FindInstance, Operation::NRoots,
      Operation::RootOf, Operation::NIntegrate, Operation::Differentiate, Operation::IntegrateWithOptions,
      Operation::IntegrateOverRegion, Operation::Integrate, Operation::DefiniteIntegral, Operation::Limit,
      Operation::TaylorSeries, Operation::NormalSeries, Operation::ComposeSeries, Operation::HasResidualTerm,
      Operation::SeriesExpansion, Operation::EvaluateNumeric, Operation::Transform
  };
}

const char* operation_name(Operation operation) {
  switch (operation) {
    case Operation::Expand: return "expand";
    case Operation::ExpandAll: return "expand_all";
    case Operation::Factor: return "factor";
    case Operation::FactorTerms: return "factor_terms";
    case Operation::FactorList: return "factor_list";
    case Operation::FactorComplete: return "factor_complete";
    case Operation::FactorContentAndPrimitive: return "factor_content_and_primitive";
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
    case Operation::SelectSubexpressions: return "select_subexpressions";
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
    case Operation::NRoots: return "n_roots";
    case Operation::RootOf: return "root_of";
    case Operation::NIntegrate: return "n_integrate";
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
    case Operation::EvaluateNumeric: return "n_evaluate";
    case Operation::Transform: return "transform";
  }
  return "?";
}

bool operation_is_stub(Operation operation) {
  // [META-LEGACY] Tabela MEDIDA por probe executavel por operacao (resolve ou nao?) na arvore
  // atual, substituindo a tabela da era esqueleto. Dupla origem independente: todo-audit /
  // META-LEGACY (95 ops com caso discriminante proprio) e lote fix-demo-apis (achado em
  // expand/factor/solve). Regra: stub=TRUE somente quando o probe NAO encontrou evidencia de
  // resolucao/transformacao real -- ausencia honesta (NotSupported estruturado) conta como
  // stub porque o motor ainda nao resolve; construtores/introspecao de no sao funcionais.
  switch (operation) {
    case Operation::ExpToTrig:         // identidade medida em e^{ix}: sem conversao observavel
    case Operation::FunctionExpand:    // identidade em gamma(1/2): sem expansao de especiais
    case Operation::ComplexExpand:     // identidade/null nos casos discriminantes
    // [BATCH-engine-diag / SHC-206] DefiniteIntegral and IntegrateIterated LEFT this list: the table
    // claimed absence while representative integrals resolve exactly on the current tree (measured
    // witnesses probe evidence/probe_ed_m2.*: definite integral of x over [0,1] = 1/2 closed; iterated
    // integral of x*y over [0,1]x[0,1] = 1/4 closed — both sympy-exact per the cycle-41 auditor).
    // The stale entries dated from before the calculus layer landed; the diagnostic must match the
    // measured truth. Control leg verified separately: LimitMultivariate stays stub (genuinely
    // unsupported) and IntegrateOverRegion keeps its documented no-public-API gap.
    case Operation::LimitMultivariate:     // failure=NotSupported (control leg re-verified)
    case Operation::IntegrateOverRegion:   // SEM API publica -- gap formal documentado
      return true;
    default:
      return false;
  }
}

}  // namespace symmath
