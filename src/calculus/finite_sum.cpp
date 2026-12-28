// finite_sum — somas finitas exatas com certificado (N3). Ver header para a fatia.
// Machinery: expand/equivalent/substitute sobre poly_canon; nenhuma segunda verdade
// aritmética — coeficientes polinomiais são lidos como Rational exatos.
#include "symmath/calculus/finite_sum.hpp"

#include <array>
#include <optional>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/core/equivalence.hpp"
#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {

namespace {

/// Outcome de recusa fora da família: status RefusedOutOfFamily com o FailureKind dado.
FiniteSumOutcome refused(FailureKind failure) {
  FiniteSumOutcome outcome;
  outcome.status = FiniteSumStatus::RefusedOutOfFamily;
  outcome.failure = failure;
  return outcome;
}

/// Outcome fechado exato: valor publicado com status ClosedExact e sem falha.
FiniteSumOutcome closed(Expression value) {
  FiniteSumOutcome outcome;
  outcome.value = std::move(value);
  outcome.status = FiniteSumStatus::ClosedExact;
  outcome.failure = FailureKind::None;
  return outcome;
}

/// Lê e como inteiro que cabe em long long; em sucesso escreve o valor em out.
bool int_literal(const Expression& e, long long& out) {
  const auto r = e.try_rational();
  return r && r->is_integer() && r->numerator().fits_long_long() &&
         (out = r->numerator().to_long_long(), true);
}

/// True quando e é exatamente o símbolo de índice (comparação estrutural).
bool is_index(const Expression& e, const Expression& index) { return expr_equal(e, index); }

// Coeficientes de grau 0..3 do termo como polinômio em `index` (racionais exatos).
std::optional<std::array<Rational, 4>> polynomial_coeffs(const Expression& term,
                                                         const Expression& index) {
  std::array<Rational, 4> coeff{Rational{}, Rational{}, Rational{}, Rational{}};
  auto add_scaled = [&](const std::array<Rational, 4>& other, const Rational& scale) {
    for (std::size_t d = 0; d < 4; ++d)
      coeff[d] = canon_rat_add(coeff[d], canon_rat_mul(other[d], scale));
  };
  std::function<bool(const Expression&, const Rational&)> walk =
      [&](const Expression& e, const Rational& scale) -> bool {
    if (const auto r = e.try_rational()) {
      add_scaled({*r, Rational{}, Rational{}, Rational{}}, scale);
      return true;
    }
    if (is_index(e, index)) {
      std::array<Rational, 4> unit{Rational{}, Rational{1}, Rational{}, Rational{}};
      add_scaled(unit, scale);
      return true;
    }
    if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2 &&
        is_index(ast_arg_at(e, 0), index)) {
      long long d;
      if (!int_literal(ast_arg_at(e, 1), d) || d < 0 || d > 3) return false;
      std::array<Rational, 4> unit{Rational{}, Rational{}, Rational{}, Rational{}};
      unit[static_cast<std::size_t>(d)] = Rational{1};
      add_scaled(unit, scale);
      return true;
    }
    if (e.type() == identity_of(AlgebraicNodeType::Add)) {
      for (std::size_t i = 0; i < ast_arg_count(e); ++i)
        if (!walk(ast_arg_at(e, i), scale)) return false;
      return true;
    }
    if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
      // Só escala racional vezes polinômio (constante × polinômio), sem produto de dois
      // polinômios em k — a forma canônica já funde esses em Add/Pow antes daqui.
      std::vector<Expression> factors;
      canon_flatten(e, identity_of(AlgebraicNodeType::Mul), factors);
      Rational factor_scale{1};
      const Expression* poly_factor = nullptr;
      for (const Expression& f : factors) {
        if (const auto r = f.try_rational()) {
          factor_scale = canon_rat_mul(factor_scale, *r);
        } else if (poly_factor == nullptr) {
          poly_factor = &f;
        } else {
          return false;
        }
      }
      if (poly_factor == nullptr) return false;
      return walk(*poly_factor, canon_rat_mul(scale, factor_scale));
    }
    return false;
  };
  return walk(term, Rational{1}) ? std::optional<std::array<Rational, 4>>{coeff} : std::nullopt;
}

// F_d(m): Σ_{k=1}^{m} k^d, como árvore em `m` (símbolo ou literal).
Expression power_sum_form(long long d, const Expression& m) {
  const Expression next = make_add({m, number(1)});
  switch (d) {
    case 0: return m;
    case 1: return expand(make_mul({make_mul({m, next}), rational(1, 2)}));
    case 2: return expand(make_mul({make_mul({m, next}), make_add({make_mul({number(2), m}), number(1)}), rational(1, 6)}));
    default: break;
  }
  // d == 3: (m(m+1)/2)² — expand do produto fecha a forma; construído via expand do quadrado.
  const Expression base = expand(make_mul({make_mul({m, next}), rational(1, 2)}));
  return expand(make_pow(base, number(2)));
}

/// Valor fechado de Σ c_d·k^d sobre [lower, upper] via somas de potências de Faulhaber.
std::optional<Expression> polynomial_value(const std::array<Rational, 4>& coeff,
                                           const Expression& index, const Expression& lower,
                                           const Expression& upper) {
  (void)index;
  const Expression lower_minus_one = make_add({lower, number(-1)});
  Expression total;
  bool any = false;
  for (long long d = 0; d < 4; ++d) {
    if (coeff[static_cast<std::size_t>(d)].is_zero()) continue;
    Expression diff = make_add({power_sum_form(d, upper), make_mul({number(-1), power_sum_form(d, lower_minus_one)})});
    diff = expand(diff);
    Expression term = expand(make_mul({canon_rat_expr(coeff[static_cast<std::size_t>(d)]), diff}));
    total = any ? expand(make_add({total, term})) : term;
    any = true;
  }
  return any ? std::optional<Expression>{total} : std::nullopt;
}

struct GeometricMatch { Rational a; Rational r; };

/// Reconhece termo geométrico a·r^index (a, r racionais); nullopt fora da forma.
std::optional<GeometricMatch> geometric_match(const Expression& term, const Expression& index) {
  auto read_pow = [&](const Expression& e) -> std::optional<Rational> {
    if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return std::nullopt;
    if (!is_index(ast_arg_at(e, 1), index)) return std::nullopt;
    const auto base = ast_arg_at(e, 0).try_rational();
    return base ? std::optional<Rational>{*base} : std::nullopt;
  };
  if (const auto r = read_pow(term)) return GeometricMatch{Rational{1}, *r};
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.size() != 2) return std::nullopt;
    for (std::size_t i = 0; i < factors.size(); ++i) {
      const Expression& other = factors[1 - i];
      if (const auto a = other.try_rational())
        if (const auto r = read_pow(factors[i])) return GeometricMatch{*a, *r};
    }
  }
  return std::nullopt;
}

/// True quando e é index+1 (soma com coeficiente 1, em qualquer ordem).
bool is_shifted_add_index(const Expression& e, const Expression& index) {
  // k+1 (soma de índice e 1, em qualquer ordem, coeficiente 1).
  if (e.type() != identity_of(AlgebraicNodeType::Add)) return false;
  bool saw_index = false, saw_one = false;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i) {
    if (is_index(ast_arg_at(e, i), index)) saw_index = true;
    else if (const auto r = ast_arg_at(e, i).try_rational()) {
      if (!r->is_one()) return false;
      saw_one = true;
    } else {
      return false;
    }
  }
  return saw_index && saw_one;
}

/// True quando o termo é 1/(index·(index+1)) — telescópico de ordem 1.
bool telescope_match(const Expression& term, const Expression& index) {
  if (term.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(term) != 2) return false;
  const auto exponent = ast_arg_at(term, 1).try_rational();
  if (!exponent || !exponent->is_integer() || !exponent->is_negative() ||
      exponent->numerator().to_long_long() != -1)
    return false;
  const Expression& base = ast_arg_at(term, 0);
  if (base.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  canon_flatten(base, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return false;
  return (is_index(factors[0], index) && is_shifted_add_index(factors[1], index)) ||
         (is_index(factors[1], index) && is_shifted_add_index(factors[0], index));
}

}  // namespace

const char* finite_sum_status_name(FiniteSumStatus status) {
  switch (status) {
    case FiniteSumStatus::ClosedExact: return "closed_exact";
    case FiniteSumStatus::RefusedOutOfFamily: return "refused_out_of_family";
  }
  return "?";
}

FiniteSumOutcome finite_sum(const Expression& term, const Expression& index,
                            const Expression& lower, const Expression& upper) {
  if (index.is_null() || index.type() != identity_of(AtomicNodeType::Symbol)) return refused(FailureKind::InvalidArgument);
  long long lo;
  if (!int_literal(lower, lo)) return refused(FailureKind::InvalidArgument);
  long long hi_literal;
  const bool hi_is_literal = int_literal(upper, hi_literal);
  const bool hi_is_symbol = upper.type() == identity_of(AtomicNodeType::Symbol);
  if (!hi_is_literal && !hi_is_symbol) return refused(FailureKind::InvalidArgument);
  // Telescópio 1/(k(k+1)): valor 1/lo − 1/(hi+1), com certificado g(k) = −1/k.
  if (telescope_match(term, index)) {
    if (lo == 0) return refused(FailureKind::InvalidArgument);   // 1/0 no primeiro termo
    FiniteSumOutcome outcome = closed(expand(make_add(
        {make_pow(canon_rat_expr(Rational{lo}), number(-1)),
         make_mul({number(-1), make_pow(make_add({upper, number(1)}), number(-1))})})));
    const Expression g = make_mul({number(-1), make_pow(index, number(-1))});
    const Expression shifted = substitute(g, {Replacement{index, make_add({index, number(1)})}});
    const Expression residual = expand(make_add({make_add({shifted, make_mul({number(-1), g})}),
                                                  make_mul({number(-1), term})}));
    FiniteSumCertificate cert;
    cert.g = g;
    // expand sozinho não funde pow(k²+k,-1) com pow(k,-1): a prova é simplify≡0
    // (mesmo canal de residuo_zero_estrutural da campanha de integração).
    cert.verified = equivalent(simplify(residual), number(0));
    outcome.certificate = cert;
    return outcome;
  }
  if (const auto geo = geometric_match(term, index)) {
    if (geo->r.is_one()) {
      const Expression count = make_add({make_add({upper, number(1)}), make_mul({number(-1), lower})});
      return closed(expand(make_mul({canon_rat_expr(geo->a), count})));
    }
    // Σ a·r^k = (a/(r−1))·(r^(hi+1) − r^lo), com coeficiente racional único.
    const auto coeff = canon_rat_div(geo->a, canon_rat_add(geo->r, Rational{-1}));
    if (!coeff) return refused(FailureKind::NotSupported);
    const Expression numerator = make_add(
        {make_pow(canon_rat_expr(geo->r), make_add({upper, number(1)})),
         make_mul({number(-1), make_pow(canon_rat_expr(geo->r), lower)})});
    // simplify (não só expand) remove o coeficiente 1 de mul(1, pow(...)).
    return closed(simplify(make_mul({canon_rat_expr(*coeff), numerator})));
  }
  if (const auto coeff = polynomial_coeffs(term, index)) {
    if (const auto value = polynomial_value(*coeff, index, lower, upper)) {
      if (hi_is_literal) {
        // Avaliação numérica exata: substitui upper e dobra por expand.
        const Expression evaluated = expand(substitute(*value, {Replacement{upper, number(hi_literal)}}));
        if (const auto r = evaluated.try_rational()) return closed(canon_rat_expr(*r));
        return closed(evaluated);
      }
      return closed(*value);
    }
  }
  return refused(FailureKind::NotSupported);
}

}  // namespace symmath
