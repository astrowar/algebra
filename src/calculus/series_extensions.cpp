// Extensões de série aditivas: expansão no infinito e multivariável polinomial.
// Reuso: asymptotic_series delega a series() (derivadas públicas) após x = 1/u;
// multivariate_series delega a canon_polynomial e filtra por grau total.
#include "internal/ast_args.hpp"
#include "internal/atom_intern.hpp"
#include "internal/input_guards.hpp"
#include "internal/poly_canon.hpp"
#include "symmath/calculus/series.hpp"

#include "calc_detail.hpp"
#include "symmath/algebra/rational.hpp"   // together(): forma racional do candidato
#include "symmath/algebra/simplify.hpp"   // [SER-RAD] simplifica a razão a_{k+1}/a_k
#include "symmath/algebra/structural.hpp"  // [SER-RAD] substitute(k → k+1)
#include "symmath/calculus/limit.hpp"      // [SER-RAD] lim da razão em k → ∞
#include "symmath/core/identifier_generator.hpp"
#include "symmath/core/trap.hpp"
#include "symmath/calculus/sum_product.hpp"  // [L-SER-CONV] convergence_analysis p/ séries sem about_var

#include <functional>

namespace symmath {

Result<Expression> order_term(const Expression& term, long long order) { return big_o(term, order); }

SeriesData asymptotic_series(const Expression& expression, const Expression& variable, long long order) {
  SeriesData data;
  data.variable = variable;
  data.expansion_point = positive_infinity();
  data.order = order;
  if (order < 0) { data.failure = FailureKind::InvalidArgument; return data; }
  if (order > 64) { data.failure = FailureKind::ResourceLimit; return data; }
  if (expression.is_null() || variable.type() != identity_of(AtomicNodeType::Symbol)) {
    data.failure = FailureKind::InvalidArgument; return data;
  }
  if (order == 0) return data;
  // Símbolo fresco para u (nunca colide com símbolo do usuário).
  const Identifier fresh_id = IdentifierGenerator{Identifier{"u"}}.generate();
  const Expression u = symbol(fresh_id);
  const Expression substituted = calc_detail::subst_var(expression, variable, make_pow(u, number(-1)));
  // Achata torres (u^{-1})^{-1} → u, que series() não simplifica; e tenta a forma racional
  // de together() (ex.: 1/(1+1/u) → u/(1+u)) quando a forma direta não expande.
  std::function<Expression(const Expression&)> flatten_towers = [&](const Expression& e) -> Expression {
    // Add/Mul/Pow via rebuild(); Fn de catálogo via make_fn (rebuild perde FnKind);
    // funções customizadas e demais tipos ficam intactos.
    if (e.type() != identity_of(AlgebraicNodeType::Add) && e.type() != identity_of(AlgebraicNodeType::Mul) && e.type() != identity_of(AlgebraicNodeType::Pow) &&
        !(e.type() == identity_of(FunctionalNodeType::Fn) && !is_custom_function(e)))
      return e;
    std::vector<Expression> rebuilt;
    const std::size_t n = ast_arg_count(e);
    for (std::size_t i = 0; i < n; ++i) rebuilt.push_back(flatten_towers(ast_arg_at(e, i)));
    if (e.type() == identity_of(AlgebraicNodeType::Pow) && n == 2) {
      if (const auto outer = rebuilt.back().try_rational()) {
        // Leitura via rebuild(), NAO make_pow(): make_pow agora dobra torres
        // (b^m)^n na construcao, logo o candidato lido ja viria achatado e
        // canon_tower_read nao veria torre (regressao medido em
        // asymptotic_series(exp(1/x)): (u^-1)^-1 nao virava u).
        const Expression candidate = rebuild(e.type(), rebuilt);
        if (const auto tower = canon_tower_read(candidate, *outer))
          return make_pow(tower->first, canon_rat_expr(tower->second));
      }
    }
    return e.type() == identity_of(FunctionalNodeType::Fn) ? make_fn(e.fn_kind(), rebuilt) : rebuild(e.type(), rebuilt);
  };
  const Expression flat = flatten_towers(substituted);
  SeriesData inner = series(flat, u, order, number(0));
  if (!inner.resolved()) {
    const Expression rational_form = together(flat);
    if (!rational_form.is_null() && !expr_equal(rational_form, flat))
      inner = series(rational_form, u, order, number(0));
  }
  if (!inner.resolved()) {
    data.failure = inner.failure;
    return data;
  }
  // Traduz de volta: u^k → x^{-k}; resíduo O(u^order) → O((1/x)^order).
  const Expression mapped = flatten_towers(calc_detail::subst_var(inner.expression, u,
                                                                  make_pow(variable, number(-1))));
  data.expression = mapped;
  data.failure = FailureKind::None;
  return data;
}

SeriesData multivariate_series(const Expression& expression,
                               const std::vector<Expression>& variables, long long order) {
  SeriesData data;
  if (variables.empty() || order <= 0) {
    data.failure = FailureKind::InvalidArgument;
    return data;
  }
  data.variable = variables.front();
  data.expansion_point = number(0);
  data.order = order;
  // REVIEW(defect)[LIKELY]: multivariate_series with a null entry in variables aborts on var.type() (same null-node trap confirmed for series_sum).
  // Guard var.is_null() before .type(), and likewise validate expression/index before use in radius_of_convergence.
  for (const Expression& var : variables)
    if (var.type() != identity_of(AtomicNodeType::Symbol)) {
      data.failure = FailureKind::InvalidArgument;
      return data;
    }
  CanonBudget budget{4096};
  CanonAtoms registry;
  const auto poly = canon_polynomial(expression, Assumptions{}, budget, &registry);
  if (!poly) {
    data.failure = FailureKind::NotSupported;
    return data;
  }
  CanonPoly filtered;
  for (const auto& entry : *poly) {
    std::size_t total_degree = 0;
    for (const auto& monomial_entry : entry.first) total_degree += monomial_entry.second;
    if (static_cast<long long>(total_degree) < order) filtered.insert(entry);
  }
  if (filtered.empty()) {
    data.expression = number(0);
    return data;
  }
  // Átomos transcendentes (Fn: sin, exp…) não são polinômio: rejeita em vez de tratar
  // sin(x) como monômio de grau 0 e publicar a entrada como "série".
  for (const auto& atom_entry : registry)
    if (atom_entry.second.type() == identity_of(FunctionalNodeType::Fn)) {
      data.failure = FailureKind::NotSupported;
      return data;
    }
  const auto rendered = canon_render(filtered, registry, CanonRenderOrder::AtomKey);
  if (!rendered) {
    data.failure = FailureKind::NotSupported;
    return data;
  }
  data.expression = *rendered;
  return data;
}

// --- Raio de convergência (SER-RAD) -------------------------------------------
namespace {

/**
 * @details Polinômio em `index` puro: canon_polynomial aceita, e nenhum átomo Fn (gamma etc.) — espelha o gate de multivariate_series.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool is_polynomial_fn_in(const Expression& e) {
  CanonBudget budget{4096};
  CanonAtoms registry;
  const auto poly = canon_polynomial(e, Assumptions{}, budget, &registry);
  if (!poly) return false;
  for (const auto& atom_entry : registry)
    if (atom_entry.second.type() == identity_of(FunctionalNodeType::Fn)) return false;
  return true;
}

/**
 * @details Indica se a expressão é Gamma(index) ou Gamma(index+1), para detectar fatoriais em termos de série.
 * @param e expressão examinada.
 * @param index símbolo do somatório.
 * @param shift 0 para Gamma(index), 1 para Gamma(index+1).
 * @return True somente para essas duas formas.
 */
bool is_gamma_of_index(const Expression& e, const Expression& index, long long shift) {
  if (e.type() != identity_of(FunctionalNodeType::Fn) || e.fn_kind() != FnKind::Gamma || ast_arg_count(e) != 1) return false;
  const Expression arg = ast_arg_at(e, 0);
  if (shift == 0) return expr_equal(arg, index);
  // index + 1 — fold_exact pode publicar add(1, index) ou add(index, 1).
  if (arg.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(arg) != 2) return false;
  const auto is_one = [](const Expression& e) {
    const auto v = int_literal(e);
    return v && *v == 1;
  };
  return (expr_equal(ast_arg_at(arg, 0), index) && is_one(ast_arg_at(arg, 1))) ||
         (expr_equal(ast_arg_at(arg, 1), index) && is_one(ast_arg_at(arg, 0)));
}

/**
 * @details Monta um resultado de raio de convergência indeterminado, com falha nomeada em vez de palpite.
 * @return RadiusOfConvergenceResult sem raio e com failure NotProven (E-01: o teste da razão/limite
 *         foi tentado e não fechou — não é fora-de-família).
 */
RadiusOfConvergenceResult radius_unknown() {
  RadiusOfConvergenceResult result;
  result.failure = FailureKind::NotProven;
  return result;
}

/**
 * @details Monta um resultado de raio de convergência decidido, com raio e critério registrados.
 * @param radius raio decidido.
 * @param decision critério que decidiu o raio.
 * @return RadiusOfConvergenceResult sem falha.
 */
RadiusOfConvergenceResult radius_decided(Expression radius, RadiusDecision decision) {
  RadiusOfConvergenceResult result;
  result.radius = std::move(radius);
  result.decided_by = decision;
  result.failure = FailureKind::None;
  return result;
}

/**
 * @details 1/|L| como Expression; nulo se L == 0 (chamador decide ∞) ou divisão indisponível.
 * @return Expression produzido pela operação.
 */
Expression inv_abs_rational(const Rational& value) {
  const Rational mag = value.is_negative() ? canon_rat_neg(value) : value;
  const auto inv = canon_rat_div(Rational{1}, mag);
  return inv ? canon_rat_expr(*inv) : Expression{};
}

}  // namespace

RadiusOfConvergenceResult radius_of_convergence(const Expression& coefficient, const Expression& index,
                                                const Assumptions& hypotheses) {
  (void)hypotheses;  // c simbólico hoje ⇒ unknown (ver header)
  if (coefficient.is_null() || index.type() != identity_of(AtomicNodeType::Symbol)) {
    RadiusOfConvergenceResult refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  const Expression folded = calc_detail::fold_exact(coefficient);
  if (folded.is_null()) return radius_unknown();
  if (const auto r = folded.try_rational(); r && r->is_zero())
    return radius_decided(positive_infinity(), RadiusDecision::None);  // série identicamente nula
  if (!mentions(folded, index))
    return radius_decided(number(1), RadiusDecision::RatioTest);  // a_k constante ≠ 0: razão → 1

  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);

  // Fatorial: gamma(k) = (k−1)!, gamma(k+1) = k! ⇒ razão → ∞ (R = 0); inverso ⇒ R = ∞.
  bool has_factorial = false, has_inv_factorial = false;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto expo = int_literal(ast_arg_at(factor, 1));
      if (expo && *expo == -1 &&
          (is_gamma_of_index(ast_arg_at(factor, 0), index, 0) ||
           is_gamma_of_index(ast_arg_at(factor, 0), index, 1)))
        has_inv_factorial = true;
    } else if (is_gamma_of_index(factor, index, 0) || is_gamma_of_index(factor, index, 1)) {
      has_factorial = true;
    }
  }
  if (has_factorial != has_inv_factorial)
    return radius_decided(has_factorial ? number(0) : positive_infinity(), RadiusDecision::RatioTest);

  // c^k · polinômio(k), c racional literal ⇒ R = 1/|c|.
  for (const Expression& factor : factors) {
    if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2 ||
        !expr_equal(ast_arg_at(factor, 1), index))
      continue;
    const auto c = ast_arg_at(factor, 0).try_rational();
    if (!c) continue;
    std::vector<Expression> rest;
    for (const Expression& other : factors)
      if (!expr_equal(other, factor)) rest.push_back(other);
    const Expression remainder = rest.empty() ? number(1) : calc_detail::fold_exact(make_mul(rest));
    if (remainder.is_null() || !is_polynomial_fn_in(remainder)) continue;
    if (c->is_zero())  // 0^k: série finita (só k = 0)
      return radius_decided(positive_infinity(), RadiusDecision::RatioTest);
    const Expression inv = inv_abs_rational(*c);
    return inv.is_null() ? radius_unknown() : radius_decided(inv, RadiusDecision::RatioTest);
  }

  // Teste da razão genérico: L = lim_{k→∞} |a_{k+1}/a_k|.
  const Expression shifted =
      substitute(folded, {Replacement{index, make_add({index, number(1)})}});
  if (shifted.is_null()) return radius_unknown();
  Expression ratio = calc_detail::fold_exact(make_mul({shifted, make_pow(folded, number(-1))}));
  if (ratio.is_null()) return radius_unknown();
  const Expression simplified = simplify(ratio);
  if (!simplified.is_null()) ratio = simplified;
  const LimitResult lr = limit(ratio, limit_point(index, positive_infinity()));
  if (!lr.resolved()) return radius_unknown();
  if (is_extended(lr.value) && extended_kind_of(lr.value) == ExtendedKind::PosInfinity)
    return radius_decided(number(0), RadiusDecision::RatioTest);
  if (const auto L = lr.value.try_rational()) {
    if (L->is_zero()) return radius_decided(positive_infinity(), RadiusDecision::RatioTest);
    const Expression inv = inv_abs_rational(*L);
    return inv.is_null() ? radius_unknown() : radius_decided(inv, RadiusDecision::RatioTest);
  }
  return radius_unknown();
}

// [L-SER-CONV] series_convergence: decomposição a_k·(about_var−a)^k.
// Retorna o coeficiente a_k quando o termo é exatamente um fator de potência
// (about_var ou about_var + constante) elevado a `index` vezes um resto livre
// de about_var; nullopt caso contrário.
std::optional<Expression> power_series_coefficient(const Expression& term,
                                                   const Expression& index,
                                                   const Expression& about_var) {
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  for (std::size_t i = 0; i < factors.size(); ++i) {
    const Expression& factor = factors[i];
    if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2 ||
        !expr_equal(ast_arg_at(factor, 1), index))
      continue;
    const Expression base = ast_arg_at(factor, 0);
    if (!mentions(base, about_var)) continue;
    if (!expr_equal(base, about_var)) {
      // Base deslocada: Add com exatamente um termo == about_var (coeficiente 1)
      // e demais termos livres dela (make_add não dobra x + (-x); leitura estrutural).
      std::vector<Expression> base_terms;
      canon_flatten(base, identity_of(AlgebraicNodeType::Add), base_terms);
      int occurrences = 0;
      bool shifted = base_terms.size() >= 2;
      for (const Expression& term : base_terms) {
        if (expr_equal(term, about_var)) ++occurrences;
        else if (mentions(term, about_var)) shifted = false;
      }
      if (!shifted || occurrences != 1) continue;
    }
    std::vector<Expression> rest;
    for (std::size_t j = 0; j < factors.size(); ++j)
      if (j != i) rest.push_back(factors[j]);
    const Expression coefficient = rest.empty() ? number(1) : make_mul(rest);
    if (mentions(coefficient, about_var)) continue;
    return coefficient;
  }
  return std::nullopt;
}

ConvergenceReport series_convergence(const Expression& term, const Expression& index,
                                     const Expression& about_var) {
  ConvergenceReport report;
  if (term.is_null() || index.is_null() || about_var.is_null() ||
      index.type() != identity_of(AtomicNodeType::Symbol)) {
    report.failure = FailureKind::InvalidArgument;  // entrada fora do domínio (não é NotProven)
    return report;
  }
  if (const auto coefficient = power_series_coefficient(term, index, about_var)) {
    const RadiusOfConvergenceResult radius = radius_of_convergence(*coefficient, index);
    if (!radius.resolved()) return report;
    report.verdict = SeriesConvergenceVerdict::ConvergesAbsolutely;   // interior |x−a| < R
    report.radius = radius.radius;
    report.decided_by_name =
        radius.decided_by == RadiusDecision::RatioTest ? "ratio_test" : "none";
    report.conditions = radius.conditions;
    report.failure = FailureKind::None;
    return report;
  }
  if (!mentions(term, about_var)) {
    const ConvergenceOutcome outcome = convergence_analysis(term, index);
    if (outcome.verdict == ConvergenceVerdict::ConvergesAbsolutely ||
        outcome.verdict == ConvergenceVerdict::Converges) {
      report.verdict = SeriesConvergenceVerdict::ConvergesAbsolutely;
      report.decided_by_name = convergence_test_name(outcome.test);
      report.conditions = outcome.conditions;
      report.failure = FailureKind::None;
      return report;
    }
    if (outcome.verdict == ConvergenceVerdict::Diverges &&
        outcome.test == ConvergenceTest::TermTest) {
      report.verdict = SeriesConvergenceVerdict::DivergesByTermTest;
      report.decided_by_name = convergence_test_name(outcome.test);
      report.failure = FailureKind::None;
      return report;
    }
    if (outcome.verdict == ConvergenceVerdict::Diverges &&
        outcome.test == ConvergenceTest::IntegralTest) {
      report.verdict = SeriesConvergenceVerdict::DivergesByComparison;   // p-série (benchmark)
      report.decided_by_name = convergence_test_name(outcome.test);
      report.failure = FailureKind::None;
      return report;
    }
    if (outcome.failure == FailureKind::None) report.decided_by_name = convergence_test_name(outcome.test);
    return report;   // demais divergências provadas: NotDecided nomeado p/ esta face
  }
  return report;   // about_var presente sem forma de potência: ausência honesta
}

}  // namespace symmath
