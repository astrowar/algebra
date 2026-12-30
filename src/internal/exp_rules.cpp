// exp_rules.cpp — ver exp_rules.hpp.
#include "internal/exp_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/rat_z.hpp"
#include "internal/small_sort.hpp"

#include "symmath/core/equivalence.hpp"

namespace symmath {
// flatten_add/flatten_mul/is_number: versões únicas em poly_canon.hpp/ast_args.hpp.

// Soma canônica de expoentes e fusão de exponenciais: e^u·e^v = e^(u+v) vale em todo C,
// logo é incondicional. Combina termos estruturalmente iguais (com sinal e coeficiente
// racional) e acumula os literais; sem inferência além disto (ausência honesta no resto).
struct ExpTerm {
  Rational coefficient;
  std::vector<Expression> factors;   // ordenados por structural_less; vazio => termo numérico
};

/**
 * @details Coleta um termo de um produto exponencial, separando coeficiente racional de fatores.
 * @param part Parte do expoente a coletar.
 * @param budget Orçamento consumido pela coleta.
 * @return Termo coletado, ou std::nullopt quando o orçamento se esgota ou o coeficiente é nulo.
 */
std::optional<ExpTerm> collect_exp_term(const Expression& part, CanonBudget& budget) {
  if (!canon_budget_spend(budget, 1)) return std::nullopt;
  ExpTerm term{Rational(1), {}};
  for (const Expression& factor : flatten_mul(part)) {
    const auto literal = factor.try_rational();
    if (literal) term.coefficient = canon_rat_mul(term.coefficient, *literal);
    else term.factors.push_back(factor);
  }
  internal::small_sort(term.factors.begin(), term.factors.end(),
            [](const Expression& left, const Expression& right) {
              return structural_less(left, right);
            });
  if (term.coefficient.is_zero()) return std::nullopt;
  return term;
}

/**
 * @details Soma dois expoentes de exponenciais, fundindo termos fatoriais idênticos.
 * @param left Primeiro expoente.
 * @param right Segundo expoente.
 * @param budget Orçamento consumido pela coleta dos termos.
 * @return Soma canônica dos dois expoentes.
 */
Expression exp_arg_add(const Expression& left, const Expression& right, CanonBudget& budget) {
  std::vector<ExpTerm> terms;
  for (const Expression& part : flatten_add(left))
    if (auto term = collect_exp_term(part, budget)) terms.push_back(*term);
  for (const Expression& part : flatten_add(right))
    if (auto term = collect_exp_term(part, budget)) terms.push_back(*term);
  // Fusão de termos com a MESMA base fatorial: coeficientes somam, duplicatas desaparecem.
  for (std::size_t i = 0; i < terms.size(); ++i)
    for (std::size_t j = i + 1; j < terms.size();) {
      bool same = terms[i].factors.size() == terms[j].factors.size();
      for (std::size_t k = 0; same && k < terms[i].factors.size(); ++k)
        if (!expr_equal(terms[i].factors[k], terms[j].factors[k])) same = false;
      // Bases fatoriais DISTINTAS não fundem: sem o ++j o laço interno giraria para sempre
      // (busy-loop SHC-087/DEC-58; gatilho: Mul com >=2 fatores Exp de bases estruturalmente distintas).
      if (!same) { ++j; continue; }
      terms[i].coefficient = canon_rat_add(terms[i].coefficient, terms[j].coefficient);
      terms.erase(terms.begin() + static_cast<long>(j));
    }
  // REVIEW(defect)[likely]: exp_arg_add(x, -x) funde para coeficiente 0 mas nao poda o termo: valores recebe Mul(0, x); expected 0 (make_mul nao dobra zero, e is_number(merged, 0) em exp_product_rule nao dispara).
  std::vector<Expression> values;
  for (ExpTerm& term : terms) {
    std::vector<Expression> factors;
    if (!term.coefficient.is_one()) factors.push_back(canon_rat_expr(term.coefficient));
    for (const Expression& factor : term.factors) factors.push_back(factor);
    if (factors.empty()) values.push_back(number(0));
    else if (factors.size() == 1) values.push_back(factors[0]);
    else values.push_back(make_mul(factors));
  }
  if (values.empty()) return number(0);
  if (values.size() == 1) return values[0];
  return make_add(values);
}

/**
 * @details Funde todos os fatores exponenciais de um produto em uma única exponencial.
 * @param node Nó Mul a avaliar.
 * @param budget Orçamento consumido pela fusão.
 * @return Produto com os expoentes somados, ou std::nullopt quando há menos de dois fatores exp ou o orçamento se esgota.
 */
std::optional<Expression> exp_product_rule(const Expression& node, CanonBudget& budget) {
  if (node.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> others;
  std::vector<Expression> exponents;
  for (const Expression& factor : flatten_mul(node)) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1) {
      exponents.push_back(ast_arg_at(factor, 0));
      continue;
    }
    others.push_back(factor);
  }
  if (exponents.size() < 2 || !canon_budget_spend(budget, 2)) return std::nullopt;
  Expression merged = exponents[0];
  for (std::size_t index = 1; index < exponents.size(); ++index)
    merged = exp_arg_add(merged, exponents[index], budget);
  if (is_number(merged, 0)) return others.empty() ? number(1) : make_mul(others);
  others.push_back(make_fn(FnKind::Exp, {merged}));
  return others.size() == 1 ? others[0] : make_mul(others);
}

/**
 * @details Reescreve (e^t)^r como e^(r·t) quando a forma e as hipóteses permitem.
 * @param node Nó Pow a avaliar.
 * @param assumptions Hipóteses de realidade de t, exigidas para expoente não inteiro.
 * @param budget Orçamento consumido pela reescrita.
 * @return Exponencial reescrita, ou std::nullopt fora da forma ou sem a hipótese necessária.
 */
std::optional<Expression> exp_power_rule(const Expression& node, const Assumptions& assumptions,
                                         CanonBudget& budget) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_at(node, 0).fn_kind() != FnKind::Exp || ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!exponent) return std::nullopt;
  if (!exponent->is_integer() && !assumptions.has_real(ast_arg_at(ast_arg_at(node, 0), 0)))
    return std::nullopt;
  if (!canon_budget_spend(budget, 2)) return std::nullopt;
  return make_fn(FnKind::Exp, {mul({ast_arg_at(node, 1), ast_arg_at(ast_arg_at(node, 0), 0)})});
}

}  // namespace symmath
