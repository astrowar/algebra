// power_rules.cpp — ver power_rules.hpp.
#include "internal/power_rules.hpp"

#include "internal/ast_args.hpp"

#include "symmath/core/constants.hpp"

#include <vector>

namespace symmath {
namespace {

// i^n por ciclo de ordem 4 (única fonte): 0->1, 1->i, 2->-1, 3->-i.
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

std::optional<Expression> power_candidate(const Expression& base) {
  // 1^r -> 1 para qualquer expoente (inclusive simbólico); i^n cíclico (i é unidade
  // imaginária por definição): Pow(i, inteiro) e produtos com fatores i.
  if (base.type() == NodeType::Pow && ast_arg_count(base) == 2) {
    // Base estendida: (±∞)^k com k racional — k<0 -> 0; k>0 inteiro decide por paridade
    // em -∞; k>0 fracionário em -∞ fica intacto (complexo); (+∞)^k, k>0 -> +∞.
    if (is_extended(ast_arg_at(base, 0)) && ast_arg_at(base, 1).try_rational()) {
      const Rational exponent = ast_arg_at(base, 1).rational_value();
      if (exponent.is_negative()) return number(0);
      if (exponent.is_integer() && exponent.numerator().fits_long_long()) {
        if (extended_kind_of(ast_arg_at(base, 0)) == ExtendedKind::PosInfinity)
          return positive_infinity();
        return exponent.numerator().to_long_long() % 2 == 0 ? positive_infinity()
                                                            : negative_infinity();
      }
      if (exponent.sign() > 0 && extended_kind_of(ast_arg_at(base, 0)) == ExtendedKind::PosInfinity)
        return positive_infinity();
      return std::nullopt;
    }
    const auto base_rat = ast_arg_at(base, 0).try_rational();
    if (base_rat && base_rat->is_one()) return number(1);
    if (is_constant_named(ast_arg_at(base, 0), "I") && ast_arg_at(base, 1).try_rational()) {
      const Rational exponent = ast_arg_at(base, 1).rational_value();
      if (exponent.is_integer() && exponent.numerator().fits_long_long())
        return power_of_i(exponent.numerator().to_long_long());
    }
  }
  if (base.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(base); ++i) {
      const Expression f = ast_arg_at(base, i);
      if (f.type() == NodeType::Mul) {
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
