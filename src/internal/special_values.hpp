#pragma once
// special_values.hpp — valores especiais exatos de Fn (sin(0), exp(0), π, inversas,
// ±infinito): candidatas REDUTORAS de simplify e de trig_id_node_rule.
// Extraído de trig_identities.cpp (não são identidades trigonométricas em geral).
#include <optional>

#include "symmath/core/constants.hpp"   // pi()
#include "symmath/core/expression.hpp"

namespace symmath {

// (num/den)·π na forma canônica da casa (zero vira numeral; num==den vira pi() nu).
// Antes vivia como cópia idêntica em special_values.cpp e calculus/calc_detail.cpp.
inline Expression pi_scaled(long long num, long long den) {
  if (num == 0) return number(0);
  if (num == den) return pi();
  const Expression coeff = den == 1 ? number(num) : rational(num, den);
  return make_mul({coeff, pi()});
}

std::optional<Expression> special_value_rule(const Expression& node);
std::optional<Expression> pi_special_value_rule(const Expression& node);
std::optional<Expression> inverse_value_rule(const Expression& node);
// Valor de FnKind(kind) em ±∞ (reais estendidos): ÚNICA tabela — fold_fn (fold_exact) e
// extended_value_rule (simplify) delegam a ela. nullopt = fora da tabela (log(-∞),
// sqrt(-∞), sin(±∞)... ficam intactos). Dona única: antes fold_fn omitia Abs/Sinh/Cosh.
std::optional<Expression> extended_fn_value(FnKind kind, ExtendedKind infinity);

// (±∞)^k com k RACIONAL: ÚNICA tabela — fold_pow (fold_exact) e power_candidate
// (simplify) delegam a ela. nullopt = fora da tabela (k>=0 fracionário em -∞: complexo).
std::optional<Expression> extended_pow_value(ExtendedKind base, const Rational& exponent);

std::optional<Expression> extended_value_rule(const Expression& node);
std::optional<Expression> inverse_rule(const Expression& node);

}  // namespace symmath
