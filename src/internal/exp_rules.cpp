// exp_rules.cpp — ver exp_rules.hpp.
#include "internal/exp_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/rat_z.hpp"
#include "internal/small_sort.hpp"

#include "symmath/core/equivalence.hpp"

namespace symmath {
namespace {

std::vector<Expression> flatten_mul(const Expression& expr) {
  std::vector<Expression> factors;
  canon_flatten(expr, NodeType::Mul, factors);
  return factors;
}

std::vector<Expression> flatten_add(const Expression& expr) {
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  return terms;
}

bool is_number(const Expression& expr, long long value) {
  return expr_equal(expr, number(value));
}

}  // namespace

// Soma canônica de expoentes e fusão de exponenciais: e^u·e^v = e^(u+v) vale em todo C,
// logo é incondicional. Combina termos estruturalmente iguais (com sinal e coeficiente
// racional) e acumula os literais; sem inferência além disto (ausência honesta no resto).
struct ExpTerm {
  Rational coefficient;
  std::vector<Expression> factors;   // ordenados por structural_less; vazio => termo numérico
};

void collect_exp_term(const Expression& part, std::vector<ExpTerm>& terms, CanonBudget& budget) {
  if (!canon_budget_spend(budget, 1)) return;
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
  if (!term.coefficient.is_zero()) terms.push_back(term);
}

Expression exp_arg_add(const Expression& left, const Expression& right, CanonBudget& budget) {
  std::vector<ExpTerm> terms;
  for (const Expression& part : flatten_add(left)) collect_exp_term(part, terms, budget);
  for (const Expression& part : flatten_add(right)) collect_exp_term(part, terms, budget);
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

// Multiplicação de exponenciais dentro de um Mul: funde TODOS os fatores exp de uma vez
// (e^0 vira o neutro 1 e sai do produto). Um único fator exp: forma preservada.
std::optional<Expression> exp_product_rule(const Expression& node, CanonBudget& budget) {
  if (node.type() != NodeType::Mul) return std::nullopt;
  std::vector<Expression> others;
  std::vector<Expression> exponents;
  for (const Expression& factor : flatten_mul(node)) {
    if (factor.type() == NodeType::Fn && factor.fn_kind() == FnKind::Exp &&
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

// (e^t)^r = e^(r*t). Expoente INTEIRO é ungated: (e^z)^2 ≡ e^{2z} vale em ℂ e o fold depende
// desta regra. r NÃO-inteiro exige real(t) DECLARADO: sem isso Log(e^t)=t−2πik pode trocar o
// sinal do valor publicado (z=3πi: (−1)^{1/2}=i correto vs e^{3πi/2}=−i; SHC-037/DEC-40).
// Sem hypothesis a regra NÃO dispara — ausência honesta (refiners não têm canal FailureKind:
// guardar e recusar são o mesmo evento). A condição afiada é modular (k·r∈ℤ) e vive como
// candidato GAP-R — aqui não há predicado de faixa-de-Im, e inventá-la seria superfície nova.
std::optional<Expression> exp_power_rule(const Expression& node, const Assumptions& assumptions,
                                         CanonBudget& budget) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != NodeType::Fn ||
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
