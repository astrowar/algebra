/* adapter_groebner.cpp - sistemas polinomiais NAO-LINEARES no REPL via bases de
 * Groebner (docs/GROEBNER_BASIS_IMPLEMENTATION.md, secao 8: "Para Solve,
 * triangularizacao e fatoracao de univariados sao passos uteis").
 *
 * O motor historico (solve/solve_linear_system) recusa sistemas nao-lineares com
 * NonlinearSystemOutsideSlice. Esta rota e um FALLBACK acionado somente nessa
 * recusa: calcula a base LEX e resolve por substituicao retroativa.
 *
 *   * base [1]  => ideal unitario => conjunto vazio PROVADO;
 *   * base triangular de dimensao zero: o ultimo polinomio (na ordem dada, a menor
 *     variavel) reduz a um univariado cujo gcd com os demais univariados em essa
 *     variavel e resolvido por solve_one (radicais ate grau 4, root_of acima);
 *     cada raiz volta a ser substituida no nivel anterior;
 *   * ideal de dimensao positiva (ex.: xy-1 sozinho) nao e triangular: recusa
 *     nomeada groebner_not_zero_dimensional, nunca palpite parametrico.
 *
 * Soundness: cada nivel resolve o gcd de TODOS os polinomios que restam univariados
 * apos as substituicoes ja fixadas, logo toda raiz publicada zera a base inteira
 * (e, portanto, as equacoes originais). Sem float, sem epsilon. */
#include "adapter_common.h"

#include "symmath/algebra/groebner.hpp"

namespace {

bool mentions_var(const Expression& expr, const Expression& var) {
  if (expr.is_null()) return false;
  if (expr.type() == NodeType::Symbol) return expr.symbol_identity() == var.symbol_identity();
  for (const Expression& child : expr.args())
    if (mentions_var(child, var)) return true;
  return false;
}

int var_position(const std::vector<Expression>& unknowns, const Expression& expr) {
  if (expr.type() != NodeType::Symbol) return -1;
  for (std::size_t i = 0; i < unknowns.size(); ++i)
    if (expr.symbol_identity() == unknowns[i].symbol_identity()) return static_cast<int>(i);
  return -1;
}

/* Maior/menor posicao de variavel em expr; -1 se expr nao menciona variavel alguma. */
int max_var_position(const Expression& expr, const std::vector<Expression>& unknowns) {
  int best = -1;
  if (expr.type() == NodeType::Symbol) return var_position(unknowns, expr);
  for (const Expression& child : expr.args()) best = std::max(best, max_var_position(child, unknowns));
  return best;
}
int min_var_position(const Expression& expr, const std::vector<Expression>& unknowns) {
  int best = -1;
  if (expr.type() == NodeType::Symbol) return var_position(unknowns, expr);
  for (const Expression& child : expr.args()) {
    const int child_min = min_var_position(child, unknowns);
    if (child_min >= 0 && (best < 0 || child_min < best)) best = child_min;
  }
  return best;
}

/* Extrai solucoes descendo de idx = n-1 (menor variavel) para 0. Devolve false
 * somente com recusa estrutural nomeada; ramos mortos (constante nao nula apos
 * substituicao) sao sucesso sem solucao. */
bool extract_level(int idx, const std::vector<Replacement>& partial,
                   const std::vector<Expression>& basis,
                   const std::vector<Expression>& unknowns,
                   std::vector<std::vector<Replacement>>* out, const char** refusal) {
  if (idx < 0) {
    std::vector<Replacement> ordered;
    for (const Expression& var : unknowns)
      for (const Replacement& rep : partial)
        if (rep.from.symbol_identity() == var.symbol_identity()) ordered.push_back(rep);
    if (ordered.size() == unknowns.size()) out->push_back(ordered);
    return true;
  }
  const Expression var = unknowns[static_cast<std::size_t>(idx)];
  std::vector<Expression> univariates;
  for (const Expression& poly : basis) {
    Expression substituted;
    try {
      substituted = expand(substitute(poly, partial));
    } catch (...) {
      *refusal = "groebner_substitution_failed";
      return false;
    }
    if (min_var_position(substituted, unknowns) < 0) {
      /* constante apos substituicao: nao nula mata o ramo; nula e trivial. */
      if (const auto rat = substituted.try_rational(); rat.has_value() && !rat->is_zero()) return true;
      continue;
    }
    if (min_var_position(substituted, unknowns) < idx) continue;  /* menciona variavel anterior */
    if (max_var_position(substituted, unknowns) > idx) {
      *refusal = "groebner_not_zero_dimensional";
      return false;
    }
    if (!mentions_var(substituted, var)) {
      *refusal = "groebner_not_zero_dimensional";
      return false;
    }
    univariates.push_back(substituted);
  }
  if (univariates.empty()) {
    *refusal = "groebner_not_zero_dimensional";
    return false;
  }
  Expression gcd_poly = univariates.front();
  for (std::size_t k = 1; k < univariates.size(); ++k) {
    try {
      gcd_poly = polynomial_gcd(gcd_poly, univariates[k]);
    } catch (...) {
      gcd_poly = Expression();
    }
    if (gcd_poly.is_null()) {
      *refusal = "groebner_univariate_unsolved";
      return false;
    }
  }
  if (const auto rat = expand(gcd_poly).try_rational(); rat.has_value()) {
    /* gcd constante: nao ha raiz comum — ramo morto (ou polinomio constante nao nulo). */
    return true;
  }
  SolutionSet roots;
  try {
    roots = solve_one({cond_equal(gcd_poly, number(0))}, var, Assumptions(), SolveOptions());
  } catch (...) {
    *refusal = "groebner_univariate_unsolved";
    return false;
  }
  if (roots.failure != FailureKind::None || (roots.solutions.empty() && !roots.proven_empty())) {
    *refusal = "groebner_univariate_unsolved";
    return false;
  }
  for (const auto& assignment : roots.solutions) {
    if (assignment.size() != 1u ||
        assignment.front().from.symbol_identity() != var.symbol_identity()) {
      *refusal = "groebner_univariate_unsolved";
      return false;
    }
    std::vector<Replacement> next = partial;
    next.push_back(assignment.front());
    if (!extract_level(idx - 1, next, basis, unknowns, out, refusal)) return false;
  }
  return true;
}

}  // namespace

/* Devolve true com *out_set preenchido (status Complete; vazio sse provado vazio).
 * Devolve false sem tocar *out_set: *refusal != nullptr nomeia a causa quando a rota
 * Groebner foi tentada e falhou; nullptr preserva a recusa original do motor. */
bool groebner_solve_system(const std::vector<Expression>& equations,
                           const std::vector<Expression>& unknowns, SolutionSet* out_set,
                           const char** refusal) {
  *refusal = nullptr;
  if (unknowns.empty()) return false;
  for (const Expression& var : unknowns)
    if (var.is_null() || var.type() != NodeType::Symbol) return false;
  std::vector<Expression> generators;
  for (const Expression& eq : equations) {
    if (eq.is_null() || eq.type() != NodeType::Fn || eq.fn_kind() != FnKind::EvEqual ||
        eq.args().size() != 2u)
      return false;
    const auto sides = eq.args();
    generators.push_back(sides[0] - sides[1]);
  }
  GroebnerLimits limits;
  limits.max_pairs_processed = 4096;
  limits.max_reduction_steps = 100000;
  const GroebnerResult result = groebner(generators, unknowns, GroebnerOrder::Lex,
                                         groebner_qq(), limits);
  if (!result.ok()) {
    if (result.status == GroebnerStatus::ResourceLimit) *refusal = "groebner_resource_limit";
    if (result.status == GroebnerStatus::Overflow) *refusal = "groebner_overflow";
    return false;
  }
  if (result.basis.size() == 1u) {
    if (const auto rat = expand(result.basis.front()).try_rational(); rat.has_value() && rat->is_one()) {
      out_set->solutions.clear();
      out_set->status = SolveStatus::Complete;
      out_set->failure = FailureKind::None;
      out_set->refusal = SolveRefusal::None;
      return true;
    }
  }
  std::vector<std::vector<Replacement>> solutions;
  const char* extract_refusal = nullptr;
  if (!extract_level(static_cast<int>(unknowns.size()) - 1, {}, result.basis, unknowns, &solutions,
                     &extract_refusal)) {
    *refusal = extract_refusal != nullptr ? extract_refusal : "groebner_not_zero_dimensional";
    return false;
  }
  if (solutions.empty()) {
    *refusal = "groebner_not_zero_dimensional";
    return false;
  }
  // Publicação limpa: os valores crus de solve_one (ex.: mul(-1, add(...))) passam por
  // simplify antes de sair — medido: solve([x*y==1,x+y==1],[x,y]) publicava formas
  // aninhadas em vez de (1 ± i√3)/2.
  for (auto& solution : solutions)
    for (auto& binding : solution)
      if (const Expression cleaned = simplify(binding.to); !cleaned.is_null())
        binding.to = cleaned;
  out_set->solutions = std::move(solutions);
  out_set->status = SolveStatus::Complete;
  out_set->failure = FailureKind::None;
  out_set->refusal = SolveRefusal::None;
  return true;
}
