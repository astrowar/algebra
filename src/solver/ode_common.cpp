// ode_common.cpp — definições extraídas do header correspondente
// (corpos inline movidos para .cpp; o header guarda só declarações).
#include "solver/ode_common.hpp"
#include <algorithm>
#include <utility>
#include <vector>
#include "internal/ast_args.hpp"
#include "internal/free_symbols.hpp"  // free_symbols_of: binder-aware (dono único)
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/rational.hpp"  // cancel: dobrar h·h⁻¹ e razões racionais
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"  // substitute (valor de a_k num ponto)
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/identifier_generator.hpp"

namespace symmath {

// REVIEW(defect)[likely]: order < 0 -> loop runs zero times and returns the input unchanged; expected refusal or precondition check.
Expression nth_derivative(const Expression& expression, const Expression& variable,
                                 long long order) {
  Expression current = expression;
  for (long long k = 0; k < order; ++k) current = differentiate(current, variable);
  return current;
}

bool integrable_step(const IntegrationResult& step) {
  return step.resolved() &&
         (step.status == IntegrationStatus::Closed || step.status == IntegrationStatus::Conditional);
}

ZeroProof prove_zero(const Expression& candidate, const Assumptions& domain) {
  ZeroProof proof;
  if (candidate.is_null()) {
    // Entrada ausente: não é "não provado" — é argumento inválido. Sem gates tentadas.
    proof.failure = FailureKind::InvalidArgument;
    return proof;
  }
  // Estratégias na mesma ordem da face legada; o domínio (quando dado) é
  // passado às duas, e o domínio vazio usa as sobrecargas legadas sem
  // Assumptions para reproduzir residual_zero_basic exatamente.
  const auto attempt = [&](ZeroGate gate, const Expression& form) {
    const Expression simplified =
        domain.empty() ? full_simplify(form) : full_simplify(form, domain);
    ZeroGateResult result;
    result.gate = gate;
    result.proven = !simplified.is_null() && expr_equal(simplified, number(0));
    result.failure = result.proven ? FailureKind::None : FailureKind::NotProven;
    return result;
  };
  proof.gates.push_back(attempt(ZeroGate::PlainSimplify, candidate));
  if (proof.gates.back().proven) {
    proof.failure = FailureKind::None;
    return proof;
  }
  const Expression expanded = domain.empty() ? expand(candidate) : expand(candidate, domain);
  if (!expanded.is_null())
    proof.gates.push_back(attempt(ZeroGate::ExpandedSimplify, expanded));
  else {
    ZeroGateResult result;
    result.gate = ZeroGate::ExpandedSimplify;
    result.proven = false;
    result.failure = FailureKind::NotProven;
    proof.gates.push_back(result);
  }
  if (proof.gates.back().proven) {
    proof.failure = FailureKind::None;
    return proof;
  }
  if (!domain.empty()) {
    // Gate de domínio (C-05): refine aplica regras condicionais sob as
    // hipóteses (abs(x)->x sob positive, sqrt(x^2)->x, exp(log(x))->x);
    // a forma refinada ainda passa por full_simplify sob o domínio.
    const Expression refined = refine(candidate, domain);
    ZeroGateResult result;
    result.gate = ZeroGate::DomainSimplify;
    if (!refined.is_null()) {
      const Expression simplified = full_simplify(refined, domain);
      result.proven = !simplified.is_null() && expr_equal(simplified, number(0));
    }
    result.failure = result.proven ? FailureKind::None : FailureKind::NotProven;
    proof.gates.push_back(result);
  }
  proof.failure =
      proof.gates.back().proven ? FailureKind::None : FailureKind::NotProven;
  return proof;
}

bool residual_zero_basic(const Expression& candidate) {
  return prove_zero(candidate).proven();
}

void collect_ids(const Expression& expression, std::vector<Identifier>& out) {
  // Binder-aware (NI-23/24): só símbolos LIVRES contam — parâmetros de Lambda,
  // ligantes de cálculo e a dummy de RootOf não são nomes ocupados.
  for (const Identifier& id : internal::free_symbols_of(expression))
    if (std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id);
}

EulerCoeffNormalization try_normalize_euler_coeffs(
    const std::vector<Expression>& coeff_by_order, long long max_order,
    const Expression& base, const Expression& variable) {
  EulerCoeffNormalization out;
  if (max_order < 1 || base.is_null() || variable.is_null() ||
      coeff_by_order.size() < static_cast<std::size_t>(max_order) + 1u)
    return out;
  const Expression lead =
      coeff_by_order[static_cast<std::size_t>(max_order)].is_null()
          ? Expression()
          : full_simplify(coeff_by_order[static_cast<std::size_t>(max_order)]);
  if (lead.is_null()) return out;
  if (const auto lead_rat = lead.try_rational(); lead_rat && lead_rat->is_zero()) return out;
  std::vector<Expression> coeffs;
  for (long long k = 0; k <= max_order; ++k) {
    const Expression coeff =
        coeff_by_order[static_cast<std::size_t>(k)].is_null()
            ? number(0)
            : coeff_by_order[static_cast<std::size_t>(k)];
    std::vector<Expression> factors{coeff, make_pow(lead, number(-1))};
    if (max_order - k > 0) factors.push_back(make_pow(base, number(max_order - k)));
    const Expression scaled = expand(make_mul(factors));
    if (scaled.is_null()) return out;
    /* Prova primária: canonicalização fecha a razão em racional (medido:
     * h·h⁻¹ cancela para h=x^10/x^8, x^-2/x^-4, exp, sin, x²±1 e bases
     * deslocadas u=x-2, mesmo quando a derivada crua não simplifica). */
    const Expression cancelled = cancel(full_simplify(scaled));
    if (!cancelled.is_null()) {
      if (const auto rat = cancelled.try_rational(); rat) {
        coeffs.push_back(rational(rat->numerator(), rat->denominator()));
        continue;
      }
    }
    /* Fallback estrutural (precedente do detector original): d/dx a_k ≡ 0
     * (constância por derivação) + valor num ponto onde a base não zera.
     * Vários pontos porque o ponto neutro x=2 pode ser singular para bases
     * deslocadas (ex.: u=x-2 zera em x=2). */
    const Expression deriv = full_simplify(differentiate(scaled, variable));
    const auto dz = deriv.try_rational();
    if (!dz || !dz->is_zero()) return out;
    bool found = false;
    for (long long point : {2LL, 3LL, 4LL, 5LL, -1LL, -2LL, -3LL}) {
      const Expression at_point =
          full_simplify(substitute(scaled, {{variable, number(point)}}));
      if (const auto rat = at_point.try_rational(); rat) {
        coeffs.push_back(rational(rat->numerator(), rat->denominator()));
        found = true;
        break;
      }
    }
    if (!found) return out;
  }
  out.coeffs = std::move(coeffs);
  out.ok = true;
  return out;
}

std::vector<std::pair<Identifier, Expression>> fresh_constants(
    const std::vector<Expression>& scope, unsigned long long count) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  std::vector<std::pair<Identifier, Expression>> constants;
  for (unsigned long long i = 0; i < count; ++i) {
    Identifier candidate = generator.generate();
    while (std::find(taken.begin(), taken.end(), candidate) != taken.end()) {
      generator = generator.advance();
      candidate = generator.generate();
    }
    taken.push_back(candidate);
    constants.emplace_back(candidate, symbol(candidate));
  }
  return constants;
}



}  // namespace symmath
