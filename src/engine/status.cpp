// Diagnostico do build: relacao das operacoes publicas e seu estado.
#include "symmath/engine/status.hpp"

#include <array>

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
// Versão 0.5.0 por ordem direta do dono (28/dez/2026). Linha 0.4.x foi
// revertida em 622b7596 (0.4.3); bumps 0.5.0/0.6.0 anteriores foram prematuros.
const char* symmath_version() { return "0.5.0"; }

// [META-LEGACY] Semantica honesta: NAO ha mais esqueleto fiel algum no catalogo apos os
// lotes reais; o estado TRUE por operacao vive em declared_operations()/operation_is_stub().
// A funcao PERMANECE para diagnosticos de builds futuros parcialmente-stub. Assinatura
// intocada (compatibilidade aditiva); arbitragem do orquestrador registrada no relatorio.
bool is_debug_stub_build() { return false; }

// T-08: fonte única do catálogo. `declared_operations()`, `operation_name()` e
// `operation_is_stub()` são VISTAS desta tabela — antes três representações
// hand-synced (lista + kNames + switch), com `default: return false` que
// reportava qualquer enumerador novo como implementado. O tamanho é derivado
// da sentinela `Operation::OperationCount` (append-only, status.hpp) e um
// `static_assert` em tempo de compilação fixa cada entrada ao seu ordinal:
// enumerador novo sem linha quebra o build; linha fora de ordem também.
// Stub medido: somente `LimitMultivariate` (failure=NotSupported); os demais
// saíram da lista de stubs por medida executável (ver histórico em git log
// deste arquivo — ExpToTrig/FunctionExpand/ComplexExpand/IntegrateOverRegion).
namespace {
struct OperationEntry {
  Operation operation;
  const char* name;
  bool stub;
};

constexpr std::array<OperationEntry, static_cast<std::size_t>(Operation::OperationCount)>
    kOperationRegistry{{
    {Operation::Expand, "expand", false},
    {Operation::ExpandAll, "expand_all", false},
    {Operation::Factor, "factor", false},
    {Operation::FactorTerms, "factor_terms", false},
    {Operation::FactorList, "factor_list", false},
    {Operation::FactorComplete, "factor_complete", false},
    {Operation::FactorContentAndPrimitive, "factor_content_and_primitive", false},
    {Operation::Simplify, "simplify", false},
    {Operation::Refine, "refine", false},
    {Operation::CandidateForms, "candidate_forms", false},
    {Operation::BestCandidate, "best_candidate", false},
    {Operation::FullSimplify, "full_simplify", false},
    {Operation::Together, "together", false},
    {Operation::Apart, "apart", false},
    {Operation::Cancel, "cancel", false},
    {Operation::DomainRestrictions, "domain_restrictions", false},
    {Operation::Collect, "collect", false},
    {Operation::Coefficient, "coefficient", false},
    {Operation::CoefficientList, "coefficient_list", false},
    {Operation::CoefficientRules, "coefficient_rules", false},
    {Operation::MonomialList, "monomial_list", false},
    {Operation::TermsList, "terms_list", false},
    {Operation::Exponent, "exponent", false},
    {Operation::Degree, "degree", false},
    {Operation::PolynomialQuotient, "polynomial_quotient", false},
    {Operation::PolynomialRemainder, "polynomial_remainder", false},
    {Operation::PolynomialGcd, "polynomial_gcd", false},
    {Operation::Numerator, "numerator", false},
    {Operation::Denominator, "denominator", false},
    {Operation::Part, "part", false},
    {Operation::First, "first", false},
    {Operation::Last, "last", false},
    {Operation::PartPath, "part_path", false},
    {Operation::Length, "length", false},
    {Operation::Substitute, "substitute", false},
    {Operation::TrigExpand, "trig_expand", false},
    {Operation::TrigFactor, "trig_factor", false},
    {Operation::TrigReduce, "trig_reduce", false},
    {Operation::TrigToExp, "trig_to_exp", false},
    {Operation::ExpToTrig, "exp_to_trig", false},
    {Operation::FunctionExpand, "function_expand", false},
    {Operation::ComplexExpand, "complex_expand", false},
    {Operation::PowerExpand, "power_expand", false},
    {Operation::MatchQ, "match_q", false},
    {Operation::ReplaceAll, "replace_all", false},
    {Operation::ReplacePart, "replace_part", false},
    {Operation::ReplaceAtLevels, "replace_at_levels", false},
    {Operation::HeadOf, "expression_head", false},
    {Operation::Hold, "hold", false},
    {Operation::IsHeld, "is_held", false},
    {Operation::MapAtLevels, "map_at_levels", false},
    {Operation::MapThread, "map_thread", false},
    {Operation::ApplyToArgs, "apply_to_args", false},
    {Operation::ApplyAtLevels, "apply_at_levels", false},
    {Operation::RebuildNode, "rebuild", false},
    {Operation::Nest, "nest", false},
    {Operation::NestList, "nest_list", false},
    {Operation::NestWhile, "nest_while", false},
    {Operation::FoldLeft, "fold_left", false},
    {Operation::SelectSubexpressions, "select_subexpressions", false},
    {Operation::MapTerms, "map_terms", false},
    {Operation::ComposeFunctions, "compose_functions", false},
    {Operation::DerivativeOperator, "derivative_operator", false},
    {Operation::IsDerivative, "is_derivative_operator", false},
    {Operation::DerivativeOrders, "derivative_orders", false},
    {Operation::TotalOrder, "total_order", false},
    {Operation::OperatorForm, "operator_form", false},
    {Operation::ExtendedValue, "positive_infinity/indeterminate/...", false},
    {Operation::CustomFunction, "custom_function", false},
    {Operation::InactiveTerm, "inactive", false},
    {Operation::PiecewiseTerm, "piecewise", false},
    {Operation::DifferentiateMixed, "differentiate(mistas)", false},
    {Operation::LimitNested, "limit_nested", false},
    {Operation::LimitMultivariate, "limit_multivariate", true},
    {Operation::IntegrateIterated, "integrate_iterated", false},
    {Operation::Solve, "solve", false},
    {Operation::SolveValues, "solve_values", false},
    {Operation::ReduceEquations, "reduce_equations", false},
    {Operation::FindInstance, "find_instance", false},
    {Operation::NRoots, "n_roots", false},
    {Operation::RootOf, "root_of", false},
    {Operation::NIntegrate, "n_integrate", false},
    {Operation::Differentiate, "differentiate", false},
    {Operation::IntegrateWithOptions, "integrate(options)", false},
    {Operation::IntegrateOverRegion, "integrate_over", false},
    {Operation::Integrate, "integrate", false},
    {Operation::DefiniteIntegral, "integrate_definite", false},
    {Operation::Limit, "limit", false},
    {Operation::TaylorSeries, "taylor", false},
    {Operation::NormalSeries, "normal_series", false},
    {Operation::ComposeSeries, "compose_series", false},
    {Operation::HasResidualTerm, "has_residual_term", false},
    {Operation::SeriesExpansion, "series", false},
    {Operation::EvaluateNumeric, "n_evaluate", false},
    {Operation::Transform, "transform", false},
}};

constexpr bool operation_registry_matches_enum() {
  for (std::size_t index = 0; index < kOperationRegistry.size(); ++index)
    if (kOperationRegistry[index].operation != static_cast<Operation>(index)) return false;
  return true;
}
static_assert(operation_registry_matches_enum(),
              "Operation registry: cada entrada deve ser o enumerador do seu ordinal");

const OperationEntry* find_operation(Operation operation) {
  const std::size_t index = static_cast<std::size_t>(operation);
  if (index >= kOperationRegistry.size()) return nullptr;
  return kOperationRegistry[index].operation == operation ? &kOperationRegistry[index] : nullptr;
}
}  // namespace

std::vector<Operation> declared_operations() {
  std::vector<Operation> out;
  out.reserve(kOperationRegistry.size());
  for (const OperationEntry& entry : kOperationRegistry) out.push_back(entry.operation);
  return out;
}

const char* operation_name(Operation operation) {
  const OperationEntry* entry = find_operation(operation);
  return entry != nullptr ? entry->name : "?";
}

bool operation_is_stub(Operation operation) {
  const OperationEntry* entry = find_operation(operation);
  // Falha fechado: valor fora do registro (sentinela ou ordinal inválido)
  // nunca é reportado como implementado.
  return entry == nullptr ? true : entry->stub;
}

}  // namespace symmath
