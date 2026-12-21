// complex_rules.cpp — ver complex_rules.hpp.
#include "internal/complex_rules.hpp"

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"

#include <vector>

namespace symmath {
namespace {

std::vector<Expression> flat_factors(const Expression& expr, NodeType kind) {
  std::vector<Expression> out;
  canon_flatten(expr, kind, out);
  return out;
}

}  // namespace

std::optional<Expression> complex_candidate(const Expression& base) {
  if (base.type() == NodeType::Mul) {
    const std::vector<Expression> factors = flat_factors(base, NodeType::Mul);
    const Expression* complex_factor = nullptr;
    Rational scalar(1);
    bool scalar_only = true;
    for (const Expression& factor : factors) {
      if (factor.type() == NodeType::Complex) {
        if (complex_factor != nullptr) scalar_only = false;
        complex_factor = &factor;
      } else if (const auto rat = factor.try_rational()) {
        scalar = canon_rat_mul(scalar, *rat);
      } else {
        scalar_only = false;
      }
    }
    if (scalar_only && complex_factor != nullptr &&
        complex_factor->args().size() == 2u) {
      if (scalar.is_zero()) return number(0);
      if (scalar.is_one() && factors.size() == 2u) return *complex_factor;
      const std::vector<Expression> parts = complex_factor->args();
      // Dobrar o escalar JÁ dentro de partes Racionais/Mul: senão o candidato sai mais
      // caro que a entrada (Mul(-1,1/2) em vez de -1/2) e apply_choice o rejeita.
      auto scaled = [&](const Expression& part) {
        if (const auto rat = part.try_rational())
          return canon_rat_expr(canon_rat_mul(scalar, *rat));
        if (part.type() == NodeType::Mul) {
          Rational combined(1);
          std::vector<Expression> others;
          for (const Expression& f : flat_factors(part, NodeType::Mul)) {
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
  if (base.type() == NodeType::Add) {
    const std::vector<Expression> terms = flat_factors(base, NodeType::Add);
    bool has_complex = false;
    bool all_complex_or_rat = true;
    for (const Expression& term : terms) {
      if (term.type() == NodeType::Complex) {
        has_complex = true;
        if (ast_arg_count(term) != 2u) all_complex_or_rat = false;
      } else if (!term.try_rational()) {
        all_complex_or_rat = false;
      }
    }
    if (has_complex && all_complex_or_rat) {
      std::vector<Expression> re_parts, im_parts;
      for (const Expression& term : terms) {
        if (term.type() == NodeType::Complex) {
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
