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
// Rollback 0.6.0 -> 0.4.3 (ordem do dono, 28/dez/2026): bumps 0.5.0/0.6.0 foram
// prematuros; a linha vigente e 0.4.x (ultimo release 0.4.2, patch 0.4.3).
const char* symmath_version() { return "0.4.3"; }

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
  // [R1] Tabela indexada pelo enum (antes: switch de 95 casos, pura consulta).
  // static_assert fixa o tamanho ao enum: um enumerador novo sem entrada quebra o build.
  static const char* const kNames[] = {
    "expand",  // Operation::Expand
    "expand_all",  // Operation::ExpandAll
    "factor",  // Operation::Factor
    "factor_terms",  // Operation::FactorTerms
    "factor_list",  // Operation::FactorList
    "factor_complete",  // Operation::FactorComplete
    "factor_content_and_primitive",  // Operation::FactorContentAndPrimitive
    "simplify",  // Operation::Simplify
    "refine",  // Operation::Refine
    "candidate_forms",  // Operation::CandidateForms
    "best_candidate",  // Operation::BestCandidate
    "full_simplify",  // Operation::FullSimplify
    "together",  // Operation::Together
    "apart",  // Operation::Apart
    "cancel",  // Operation::Cancel
    "domain_restrictions",  // Operation::DomainRestrictions
    "collect",  // Operation::Collect
    "coefficient",  // Operation::Coefficient
    "coefficient_list",  // Operation::CoefficientList
    "coefficient_rules",  // Operation::CoefficientRules
    "monomial_list",  // Operation::MonomialList
    "terms_list",  // Operation::TermsList
    "exponent",  // Operation::Exponent
    "degree",  // Operation::Degree
    "polynomial_quotient",  // Operation::PolynomialQuotient
    "polynomial_remainder",  // Operation::PolynomialRemainder
    "polynomial_gcd",  // Operation::PolynomialGcd
    "numerator",  // Operation::Numerator
    "denominator",  // Operation::Denominator
    "part",  // Operation::Part
    "first",  // Operation::First
    "last",  // Operation::Last
    "part_path",  // Operation::PartPath
    "length",  // Operation::Length
    "substitute",  // Operation::Substitute
    "trig_expand",  // Operation::TrigExpand
    "trig_factor",  // Operation::TrigFactor
    "trig_reduce",  // Operation::TrigReduce
    "trig_to_exp",  // Operation::TrigToExp
    "exp_to_trig",  // Operation::ExpToTrig
    "function_expand",  // Operation::FunctionExpand
    "complex_expand",  // Operation::ComplexExpand
    "power_expand",  // Operation::PowerExpand
    "match_q",  // Operation::MatchQ
    "replace_all",  // Operation::ReplaceAll
    "replace_part",  // Operation::ReplacePart
    "replace_at_levels",  // Operation::ReplaceAtLevels
    "expression_head",  // Operation::HeadOf
    "hold",  // Operation::Hold
    "is_held",  // Operation::IsHeld
    "map_at_levels",  // Operation::MapAtLevels
    "map_thread",  // Operation::MapThread
    "apply_to_args",  // Operation::ApplyToArgs
    "apply_at_levels",  // Operation::ApplyAtLevels
    "rebuild",  // Operation::RebuildNode
    "nest",  // Operation::Nest
    "nest_list",  // Operation::NestList
    "nest_while",  // Operation::NestWhile
    "fold_left",  // Operation::FoldLeft
    "select_subexpressions",  // Operation::SelectSubexpressions
    "map_terms",  // Operation::MapTerms
    "compose_functions",  // Operation::ComposeFunctions
    "derivative_operator",  // Operation::DerivativeOperator
    "is_derivative_operator",  // Operation::IsDerivative
    "derivative_orders",  // Operation::DerivativeOrders
    "total_order",  // Operation::TotalOrder
    "operator_form",  // Operation::OperatorForm
    "positive_infinity/indeterminate/...",  // Operation::ExtendedValue
    "custom_function",  // Operation::CustomFunction
    "inactive",  // Operation::InactiveTerm
    "piecewise",  // Operation::PiecewiseTerm
    "differentiate(mistas)",  // Operation::DifferentiateMixed
    "limit_nested",  // Operation::LimitNested
    "limit_multivariate",  // Operation::LimitMultivariate
    "integrate_iterated",  // Operation::IntegrateIterated
    "solve",  // Operation::Solve
    "solve_values",  // Operation::SolveValues
    "reduce_equations",  // Operation::ReduceEquations
    "find_instance",  // Operation::FindInstance
    "n_roots",  // Operation::NRoots
    "root_of",  // Operation::RootOf
    "n_integrate",  // Operation::NIntegrate
    "differentiate",  // Operation::Differentiate
    "integrate(options)",  // Operation::IntegrateWithOptions
    "integrate_over",  // Operation::IntegrateOverRegion
    "integrate",  // Operation::Integrate
    "integrate_definite",  // Operation::DefiniteIntegral
    "limit",  // Operation::Limit
    "taylor",  // Operation::TaylorSeries
    "normal_series",  // Operation::NormalSeries
    "compose_series",  // Operation::ComposeSeries
    "has_residual_term",  // Operation::HasResidualTerm
    "series",  // Operation::SeriesExpansion
    "n_evaluate",  // Operation::EvaluateNumeric
    "transform",  // Operation::Transform
  };
  static_assert(sizeof(kNames) / sizeof(kNames[0]) == 95, "operation_name: tabela fora de sincronia com Operation");
  const std::size_t index = static_cast<std::size_t>(operation);
  return index < sizeof(kNames) / sizeof(kNames[0]) ? kNames[index] : "?";
}
bool operation_is_stub(Operation operation) {
  // [META-LEGACY] Tabela MEDIDA por probe executavel por operacao (resolve ou nao?) na arvore
  // atual, substituindo a tabela da era esqueleto. Dupla origem independente: todo-audit /
  // META-LEGACY (95 ops com caso discriminante proprio) e lote fix-demo-apis (achado em
  // expand/factor/solve). Regra: stub=TRUE somente quando o probe NAO encontrou evidencia de
  // resolucao/transformacao real -- ausencia honesta (NotSupported estruturado) conta como
  // stub porque o motor ainda nao resolve; construtores/introspecao de no sao funcionais.
  switch (operation) {
    // [BATCH-engine-diag / SHC-206] DefiniteIntegral and IntegrateIterated LEFT this list: the table
    // claimed absence while representative integrals resolve exactly on the current tree (measured
    // witnesses probe evidence/probe_ed_m2.*: definite integral of x over [0,1] = 1/2 closed; iterated
    // integral of x*y over [0,1]x[0,1] = 1/4 closed — both sympy-exact per the cycle-41 auditor).
    // The stale entries dated from before the calculus layer landed; the diagnostic must match the
    // measured truth. Control leg verified separately: LimitMultivariate stays stub (genuinely
    // unsupported).
    // [A.4/L-DEC-STACK] IntegrateOverRegion LEFT this list: integrate_over_rectangle() now
    // integrates over a rectangle [a,b]x[c,d] by iterated integrate_definite stages (x then y),
    // measured x*y over [0,1]x[0,1] = 1/4 and x^2 over [0,1]x[0,2] = 2/3 closed, with named
    // per-stage refusals (pins in tests/noint_multidim_test.cpp).
    case Operation::LimitMultivariate:     // failure=NotSupported (control leg re-verified)
      return true;

    // Todas as demais foram medidas como resolvidas (probe por operação):
    // listadas explicitamente para que um novo Operation force decisão aqui.
    // Expansao
    case Operation::Expand:
    case Operation::ExpandAll:
    // Fatoracao
    case Operation::Factor:
    case Operation::FactorTerms:
    case Operation::FactorList:
    case Operation::FactorComplete:
    case Operation::FactorContentAndPrimitive:
    // Simplificacao
    case Operation::Simplify:
    case Operation::Refine:
    case Operation::CandidateForms:
    case Operation::BestCandidate:
    case Operation::FullSimplify:
    // Expressoes racionais
    case Operation::Together:
    case Operation::Apart:
    case Operation::Cancel:
    case Operation::DomainRestrictions:
    // Polinomios
    case Operation::Collect:
    case Operation::Coefficient:
    case Operation::CoefficientList:
    case Operation::CoefficientRules:
    case Operation::MonomialList:
    case Operation::TermsList:
    case Operation::Exponent:
    case Operation::Degree:
    case Operation::PolynomialQuotient:
    case Operation::PolynomialRemainder:
    case Operation::PolynomialGcd:
    // Estrutura
    case Operation::Numerator:
    case Operation::Denominator:
    case Operation::Part:
    case Operation::First:
    case Operation::Last:
    case Operation::PartPath:
    case Operation::Length:
    case Operation::Substitute:
    // Trigonometria, conversoes, especiais e complexos
    case Operation::TrigExpand:
    case Operation::TrigFactor:
    case Operation::TrigReduce:
    case Operation::TrigToExp:
    // [A.4/L-DEC-STACK] ExpToTrig saiu da lista de stubs: exp(I*a) -> cos(a)+I*sin(a),
    // exp(b+I*a) -> exp(b)*(cos(a)+I*sin(a)) e potencias inteiras exp(I*a)^n ->
    // cos(n*a)+I*sin(n*a) sao medidos em src/algebra/trigonometric.cpp.
    case Operation::ExpToTrig:
    // [A.4/L-DEC-STACK] FunctionExpand saiu da lista de stubs: gamma em argumento
    // racional literal expande (gamma(n) = (n-1)!, gamma(k+1/2) = (2k)!/(4^k*k!)*sqrt(pi),
    // medido em src/algebra/trigonometric.cpp); polos e racionais sem forma radical
    // (1/4, 3/4) ficam intactos por recusa honesta.
    case Operation::FunctionExpand:
    // [A.4/L-DEC-STACK] ComplexExpand saiu da lista de stubs (D-08 ordem 3): o overload
    // com Assumptions avalia hipóteses — sqrt(-x) -> I*sqrt(x) sob positive/nonnegative,
    // conj(a+I*b) -> a-I*b, exp(I*a) -> cos(a)+I*sin(a) e sin/cos(x+I*y) sob real;
    // sqrt(-1) -> I no ramo principal e sinal/realidade indecidíveis ficam identidade.
    // Medido em src/algebra/complex.cpp (probe discriminantes + pins em
    // tests/algebra_trig_structural_test.cpp).
    case Operation::ComplexExpand:
    case Operation::PowerExpand:
    // Padroes e reescrita
    case Operation::MatchQ:
    case Operation::ReplaceAll:
    case Operation::ReplacePart:
    case Operation::ReplaceAtLevels:
    // Avaliacao e motor de regras
    case Operation::HeadOf:
    case Operation::Hold:
    case Operation::IsHeld:
    case Operation::MapAtLevels:
    case Operation::MapThread:
    case Operation::ApplyToArgs:
    case Operation::ApplyAtLevels:
    case Operation::RebuildNode:
    case Operation::Nest:
    case Operation::NestList:
    case Operation::NestWhile:
    case Operation::FoldLeft:
    case Operation::SelectSubexpressions:
    case Operation::MapTerms:
    case Operation::ComposeFunctions:
    case Operation::DerivativeOperator:
    case Operation::IsDerivative:
    case Operation::DerivativeOrders:
    case Operation::TotalOrder:
    case Operation::OperatorForm:
    case Operation::ExtendedValue:
    case Operation::CustomFunction:
    case Operation::InactiveTerm:
    case Operation::PiecewiseTerm:
    case Operation::DifferentiateMixed:
    case Operation::LimitNested:
    case Operation::IntegrateIterated:
    case Operation::Solve:
    case Operation::SolveValues:
    case Operation::ReduceEquations:
    case Operation::FindInstance:
    case Operation::NRoots:
    case Operation::RootOf:
    case Operation::NIntegrate:
    case Operation::Differentiate:
    case Operation::IntegrateWithOptions:
    // [A.4/L-DEC-STACK] IntegrateOverRegion saiu da lista de stubs: integrate_over_rectangle
    // (retangulo [a,b]x[c,d] por estagios integrate_definite em x depois y) fecha
    // x*y em [0,1]x[0,1] = 1/4 e x^2 em [0,1]x[0,2] = 2/3 (pins em noint_multidim).
    case Operation::IntegrateOverRegion:
    case Operation::Integrate:
    case Operation::DefiniteIntegral:
    case Operation::Limit:
    case Operation::TaylorSeries:
    case Operation::NormalSeries:
    case Operation::ComposeSeries:
    case Operation::HasResidualTerm:
    case Operation::SeriesExpansion:
    case Operation::EvaluateNumeric:
    case Operation::Transform:
    
    default:
      return false;
  
  }
}

}  // namespace symmath
