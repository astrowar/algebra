// power_rules.cpp — ver power_rules.hpp.
#include "internal/power_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/special_values.hpp"   // extended_pow_value (tabela única de (±∞)^k)

#include "symmath/core/constants.hpp"

#include <vector>

namespace symmath {
namespace {

/**
 * @details Calcula i elevado a um expoente inteiro pelo ciclo de ordem 4.
 * @param exponent Expoente inteiro (sinal livre).
 * @return i^exponent reduzido a 1, i, -1 ou -i.
 */
Expression power_of_i(long long exponent) {
  long long cycle = exponent % 4;
  if (cycle < 0) cycle += 4;
  
  switch (cycle) {
    case 0: return number(1);
    case 1: return imaginary_unit();
    case 2: return number(-1);
    
    default: return make_mul({number(-1), imaginary_unit()});
  }
}

}  // namespace

/**
 * @details Devolve uma candidata para potências de 1, de i ou produtos com fatores i.
 * @param base Nó Pow ou Mul a avaliar.
 * @return Candidata dobrada, ou std::nullopt fora dessas formas.
 */
std::optional<Expression> power_candidate(const Expression& base) {
  // 1^r -> 1 para qualquer expoente (inclusive simbólico); i^n cíclico (i é unidade
  // imaginária por definição): Pow(i, inteiro) e produtos com fatores i.
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    // Base estendida: delega à tabela ÚNICA extended_pow_value (mesma de fold_pow).
    if (is_extended(ast_arg_at(base, 0)) && ast_arg_at(base, 1).try_rational())
      return extended_pow_value(extended_kind_of(ast_arg_at(base, 0)),
                                ast_arg_at(base, 1).rational_value());
    const auto base_rat = ast_arg_at(base, 0).try_rational();
    // 0^a = 0 para a finito real provavelmente positivo (mesma regra de fold_pow).
    if (base_rat && base_rat->is_zero() && !ast_arg_at(base, 1).try_rational()) {
      if (const auto sign = is_finite_real_term(ast_arg_at(base, 1))
                                ? finite_real_sign(ast_arg_at(base, 1))
                                : std::nullopt)
        if (*sign > 0) return number(0);
    }
    if (base_rat && base_rat->is_one()) return number(1);
    if (is_constant_named(ast_arg_at(base, 0), "I") && ast_arg_at(base, 1).try_rational()) {
      const Rational exponent = ast_arg_at(base, 1).rational_value();
      if (exponent.is_integer() && exponent.numerator().fits_long_long())
        return power_of_i(exponent.numerator().to_long_long());
    }
  }
  if (base.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
      const Expression f = ast_arg_at(base, i);
      if (f.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(f); ++j) factors.push_back(ast_arg_at(f, j));
      } else {
        factors.push_back(f);
      }
    }
    std::vector<Expression> others;
    long long i_count = 0;
    for (const Expression& factor : factors) {
      if (is_constant_named(factor, "I")) ++i_count;
      else others.push_back(factor);
    }
    // i_count == 1 sem mudança: só vale a pena reconstruir se i_count >= 2.
    if (i_count >= 2) {
      // cycle == 0 (i^4k = 1): nenhum fator — identidade some.
      if (i_count % 4 != 0) others.push_back(power_of_i(i_count));
      if (others.empty()) return number(1);
      return others.size() == 1 ? others.front() : make_mul(others);
    }
  }
  return std::nullopt;
}

}  // namespace symmath
