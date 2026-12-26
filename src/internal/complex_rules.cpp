// complex_rules.cpp — ver complex_rules.hpp.
#include "internal/complex_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/gauss_rat.hpp"  // aritmética em Q(i): dona única (ac−bd, ad+bc)
#include "internal/poly_canon.hpp"

#include <vector>

namespace symmath {
namespace {

/**
 * @details Achata uma expressão pelo head indicado em um vetor de fatores ou termos.
 * @param expr Expressão a achatar.
 * @param kind Head (Mul ou Add) a achatar.
 * @return Fatores ou termos achatados de `expr`.
 */
std::vector<Expression> flat_factors(const Expression& expr, NodeIdentity kind) {
  std::vector<Expression> out;
  canon_flatten(expr, kind, out);
  return out;
}

}  // namespace

/**
 * @details Devolve uma candidata dobrada para um nó Complex, quando a forma permite.
 * @param base Nó Complex, Mul ou Add a avaliar.
 * @return Candidata dobrada componente a componente, ou std::nullopt fora das formas com um ou dois Complex e demais fatores racionais.
 */
std::optional<Expression> complex_candidate(const Expression& base) {
  if (base.type() == identity_of(AlgebraicNodeType::Mul)) {
    const std::vector<Expression> factors = flat_factors(base, identity_of(AlgebraicNodeType::Mul));
    std::vector<const Expression*> complex_factors;
    Rational scalar(1);
    bool scalar_only = true;
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(NumericNodeType::Complex)) {
        complex_factors.push_back(&factor);
      } else if (const auto rat = factor.try_rational()) {
        scalar = canon_rat_mul(scalar, *rat);
      } else {
        scalar_only = false;
      }
    }
    // Dois Complex com partes RACIONAIS: (a+bi)(c+di) = (ac−bd) + (ad+bc)i.
    // Antes só um fator complexo dobrava; i·i ficava intacto em simplify/equivalent.
    // Partes não-racionais: ausência (o fixpoint reaplica o caso de um fator).
    if (scalar_only && complex_factors.size() == 2u) {
      const auto lhs = gauss_of(*complex_factors[0]);
      const auto rhs = gauss_of(*complex_factors[1]);
      if (!lhs || !rhs) return std::nullopt;  // partes não-racionais: ausência
      if (scalar.is_zero()) return number(0);
      return gauss_to_expression(gauss_scale(gauss_mul(*lhs, *rhs), scalar));
    }
    if (scalar_only && complex_factors.size() == 1u) {
      const Expression* complex_factor = complex_factors.front();
      if (complex_factor->args().size() != 2u) return std::nullopt;
      if (scalar.is_zero()) return number(0);
      if (scalar.is_one() && factors.size() == 2u) return *complex_factor;
      const std::vector<Expression> parts = complex_factor->args();
      // Dobrar o escalar JÁ dentro de partes Racionais/Mul: senão o candidato sai mais
      // caro que a entrada (Mul(-1,1/2) em vez de -1/2) e apply_choice o rejeita.
      auto scaled = [&](const Expression& part) {
        if (const auto rat = part.try_rational())
          return canon_rat_expr(canon_rat_mul(scalar, *rat));
        if (part.type() == identity_of(AlgebraicNodeType::Mul)) {
          Rational combined(1);
          std::vector<Expression> others;
          for (const Expression& f : flat_factors(part, identity_of(AlgebraicNodeType::Mul))) {
            if (const auto r = f.try_rational())
              combined = canon_rat_mul(combined, *r);
            else
              others.push_back(f);
          }
          combined = canon_rat_mul(scalar, combined);
          if (others.empty()) return canon_rat_expr(combined);
          if (!combined.is_one()) others.insert(others.begin(), canon_rat_expr(combined));
          return others.size() == 1 ? others.front() : make_mul(others);
        }
        return scalar.is_one() ? part : make_mul({canon_rat_expr(scalar), part});
      };
      return complex_number(scaled(parts[0]), scaled(parts[1]));
    }
  }
  // Add com Complex + Racionais: funde componente a componente (Complex(1/2, √3/2) - 1
  // -> Complex(-1/2, √3/2)). Sem isto, -(Complex - 1) não distribui.
  if (base.type() == identity_of(AlgebraicNodeType::Add)) {
    const std::vector<Expression> terms = flat_factors(base, identity_of(AlgebraicNodeType::Add));
    bool has_complex = false;
    bool all_complex_or_rat = true;
    for (const Expression& term : terms) {
      if (term.type() == identity_of(NumericNodeType::Complex)) {
        has_complex = true;
        if (ast_arg_count(term) != 2u) all_complex_or_rat = false;
      } else if (!term.try_rational()) {
        all_complex_or_rat = false;
      }
    }
    if (has_complex && all_complex_or_rat) {
      std::vector<Expression> re_parts, im_parts;
      for (const Expression& term : terms) {
        if (term.type() == identity_of(NumericNodeType::Complex)) {
          // Aridade 2 ja garantida pelo loop acima (all_complex_or_rat).
          re_parts.push_back(ast_arg_at(term, 0));
          im_parts.push_back(ast_arg_at(term, 1));
        } else {
          re_parts.push_back(term);
        }
      }
      // Soma componente a componente; somas puramente Racionais dobram já aqui
      // (senão o candidato empata em custo com a entrada e apply_choice o rejeita).
      auto summed = [](const std::vector<Expression>& parts) {
        std::optional<Rational> total;
        for (const Expression& part : parts) {
          if (!part.try_rational()) {
            total.reset();
            break;
          }
          if (!total) total = *part.try_rational();
          else *total = canon_rat_add(*total, *part.try_rational());
        }
        if (total) return canon_rat_expr(*total);
        Expression acc = parts.front();
        for (std::size_t k = 1; k < parts.size(); ++k) acc = make_add({acc, parts[k]});
        return acc;
      };
      const Expression re = summed(re_parts);
      const Expression im = summed(im_parts);
      if (const auto im_rat = im.try_rational(); im_rat && im_rat->is_zero()) return re;
      return complex_number(re, im);
    }
  }
  return std::nullopt;
}

}  // namespace symmath
