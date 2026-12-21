// simplify_detail.cpp — ver simplify_detail.hpp. Constrói SEMPRE sobre internal/poly_canon:
// nenhuma segunda verdade canônica vive aqui (requisito do revisor da fase 3).
#include "internal/ast_args.hpp"
#include "algebra/simplify_detail.hpp"

#include "internal/small_sort.hpp"  // [ROM-05]
#include <algorithm>

namespace symmath {
namespace algebra_detail {

namespace {

CanonPoly poly_one() {
  CanonPoly poly;
  poly.emplace(MonoKey{}, Rational(1));
  return poly;
}

void walk_atoms(const Expression& expr, AtomMap& atoms, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return;
  if (expr.type() == NodeType::Symbol || expr.type() == NodeType::Constant ||
      expr.type() == NodeType::Fn) {
    const auto key = canon_atom_key(expr, budget);
    if (key) atoms.emplace(*key, expr);
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) walk_atoms(ast_arg_at(expr, i), atoms, budget);
}

std::optional<Rational> pow_rational(const Rational& value, long long exponent,
                                     CanonBudget& budget) {
  Rational acc(1);
  for (long long i = 0; i < exponent; ++i) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    acc = canon_rat_mul(acc, value);
  }
  return acc;
}

std::optional<RatFn> add_terms(const std::vector<Expression>& terms,
                               const Assumptions& assumptions, CanonBudget& budget) {
  std::optional<RatFn> acc;
  for (const Expression& term : terms) {
    const auto part = rf_from_expr(term, assumptions, budget);
    if (!part) return std::nullopt;
    acc = acc ? rf_add(*acc, *part, budget) : part;
    if (!acc) return std::nullopt;
  }
  return acc;
}

std::optional<RatFn> mul_factors(const std::vector<Expression>& factors,
                                 const Assumptions& assumptions, CanonBudget& budget) {
  std::optional<RatFn> acc;
  for (const Expression& factor : factors) {
    const auto part = rf_from_expr(factor, assumptions, budget);
    if (!part) return std::nullopt;
    acc = acc ? rf_mul(*acc, *part, budget) : part;
    if (!acc) return std::nullopt;
  }
  return acc;
}

// Achatamento associativo (Add/Mul) vive UMA vez em poly_canon::canon_flatten — ver .hpp.

std::optional<long long> negative_integer_exponent(const Expression& expr) {
  if (ast_arg_count(expr) != 2 || ast_arg_at(expr, 1).type() != NodeType::Rational)
    return std::nullopt;
  const Rational exponent = ast_arg_at(expr, 1).rational_value();
  if (!exponent.is_integer() || exponent.sign() >= 0) return std::nullopt;
  // Expoente gigante fora de long long não é suportado: ausência honesta, nunca trap.
  if (!exponent.numerator().fits_long_long()) return std::nullopt;
  return -exponent.numerator().to_long_long();
}

bool is_negative_integer_power(const Expression& expr) {
  return expr.type() == NodeType::Pow && negative_integer_exponent(expr).has_value();
}

}  // namespace

std::optional<Expression> render_poly(const CanonPoly& poly, const AtomMap& atoms) {
  // Renderização única e determinística: poly_canon::canon_render com ordem por grau.
  return canon_render(poly, atoms, CanonRenderOrder::DegreeDesc);
}

bool mono_mentions(const MonoKey& mono, AtomId atom) {
  for (const auto& entry : mono)
    // [POLÍTICA-STRINGS docs/politica_strings.md] comparação por ID internado — sem texto transitório.
    if (entry.first == atom) return true;
  return false;
}

long long degree_in(const MonoKey& mono, AtomId atom) {
  for (const auto& entry : mono)
    if (entry.first == atom) return entry.second;   // id direto (forma canônica R1)
  return -1;
}

std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null()) return std::nullopt;
  AtomMap atoms;
  walk_atoms(expr, atoms, budget);
  if (atoms.empty()) return std::nullopt;
  return atoms;
}


bool poly_univariate_in(const CanonPoly& poly, AtomId atom) {
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono)
      if (key != atom) return false;   // [POLÍTICA-STRINGS] id direto
  return true;
}

bool poly_mentions(const CanonPoly& poly, AtomId atom) {
  for (const auto& [mono, coeff] : poly)
    if (mono_mentions(mono, atom)) return true;
  return false;
}

long long poly_degree_in(const CanonPoly& poly, AtomId atom) {
  long long best = -1;
  for (const auto& [mono, coeff] : poly)
    best = std::max(best, degree_in(mono, atom));
  return best;
}

std::optional<Rational> poly_eval_at(const CanonPoly& poly, AtomId atom,
                                     const Rational& value, CanonBudget& budget) {
  if (!poly_univariate_in(poly, atom)) return std::nullopt;
  Rational acc;
  for (const auto& [mono, coeff] : poly) {
    const auto powered = pow_rational(value, degree_in(mono, atom), budget);
    if (!powered) return std::nullopt;
    acc = canon_rat_add(acc, canon_rat_mul(coeff, *powered));
  }
  return acc;
}

// --- Razão de polinômios -------------------------------------------------------

namespace {

// Termo líder léxico local (espelha a ordem de canon_poly_div sem expor detalhe interno).
const MonoKey* lead_mono_local(const CanonPoly& poly) {
  if (poly.empty()) return nullptr;
  const MonoKey* best = &poly.begin()->first;
  for (const auto& [mono, coeff] : poly)
    if (*best < mono) best = &mono;
  return best;
}

// Reduz o líder a unidade: gcd mônico (coeficiente líder == 1).
CanonPoly monic_scale(const CanonPoly& poly) {
  const MonoKey* lead = lead_mono_local(poly);
  if (lead == nullptr) return poly;
  const auto inverse = canon_rat_div(Rational(1), poly.at(*lead));
  if (!inverse) return poly;
  CanonPoly scaled;
  for (const auto& [mono, coeff] : poly) scaled.emplace(mono, canon_rat_mul(coeff, *inverse));
  return scaled;
}

// [POLÍTICA-STRINGS] átomos por ID em ORDEM LÉXICA histórica (atom_key_less ≡ < das strings:
// mesma escolha determinística de antes, sem materializar texto).
std::vector<AtomId> atom_keys_of(const CanonPoly& poly) {
  std::vector<AtomId> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  internal::small_sort(keys.begin(), keys.end(),
                       [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

std::vector<AtomId> shared_atoms(const RatFn& fn) {
  const std::vector<AtomId> den_keys = atom_keys_of(fn.den);
  std::vector<AtomId> result;
  for (const AtomId key : atom_keys_of(fn.num))
    if (std::find(den_keys.begin(), den_keys.end(), key) != den_keys.end()) result.push_back(key);
  return result;
}

}  // namespace

std::optional<RatFn> rf_from_expr(const Expression& expr, const Assumptions& assumptions,
                                  CanonBudget& budget) {
  if (expr.is_null()) return std::nullopt;
  const auto canonical = canon_polynomial(expr, assumptions, budget);
  if (canonical) return RatFn{*canonical, poly_one()};
  switch (expr.type()) {
    case NodeType::Add: {
      std::vector<Expression> terms;
      canon_flatten(expr, NodeType::Add, terms);
      return add_terms(terms, assumptions, budget);
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      canon_flatten(expr, NodeType::Mul, factors);
      return mul_factors(factors, assumptions, budget);
    }
    case NodeType::Pow: {
      const auto negative = negative_integer_exponent(expr);
      if (!negative) return std::nullopt;
      const auto base = rf_from_expr(ast_arg_at(expr, 0), assumptions, budget);
      if (!base) return std::nullopt;
      const auto flipped = rf_reciprocal(*base, budget);
      return flipped ? rf_pow(*flipped, *negative, budget) : std::nullopt;
    }
    default:
      return std::nullopt;   // forma fora do domínio racional: ausência honesta
  }
}

std::optional<RatFn> rf_add(const RatFn& left, const RatFn& right, CanonBudget& budget) {
  const auto nd = canon_poly_mul(left.num, right.den, budget);
  const auto md = canon_poly_mul(right.num, left.den, budget);
  const auto dd = canon_poly_mul(left.den, right.den, budget);
  if (!nd || !md || !dd) return std::nullopt;
  return RatFn{canon_poly_add(*nd, *md), *dd};
}

std::optional<RatFn> rf_mul(const RatFn& left, const RatFn& right, CanonBudget& budget) {
  const auto nn = canon_poly_mul(left.num, right.num, budget);
  const auto dd = canon_poly_mul(left.den, right.den, budget);
  if (!nn || !dd) return std::nullopt;
  return RatFn{*nn, *dd};
}

std::optional<RatFn> rf_reciprocal(const RatFn& fn, CanonBudget& budget) {
  if (canon_is_zero(fn.num) || !canon_budget_spend(budget, 1)) return std::nullopt;
  return RatFn{fn.den, fn.num};
}

std::optional<RatFn> rf_pow(const RatFn& fn, long long exponent, CanonBudget& budget) {
  RatFn acc{poly_one(), poly_one()};
  RatFn base = fn;
  unsigned long long rem = static_cast<unsigned long long>(exponent);
  while (rem > 0) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    if ((rem & 1ULL) != 0) {
      const auto next = rf_mul(acc, base, budget);
      if (!next) return std::nullopt;
      acc = *next;
    }
    rem >>= 1;
    if (rem == 0) break;
    const auto squared = rf_mul(base, base, budget);
    if (!squared) return std::nullopt;
    base = *squared;
  }
  return acc;
}

bool rf_den_is_one(const RatFn& fn) {
  return fn.den.size() == 1 && fn.den.begin()->first.empty() && fn.den.begin()->second.is_one();
}

std::optional<CanonPoly> poly_gcd(const CanonPoly& a, const CanonPoly& b, CanonBudget& budget) {
  if (canon_is_zero(a) && canon_is_zero(b)) return std::nullopt;
  if (canon_is_zero(a)) return monic_scale(b);
  if (canon_is_zero(b)) return monic_scale(a);
  CanonPoly x = a;
  CanonPoly y = b;
  long long guard = static_cast<long long>(budget.limit) + 1;
  while (!canon_is_zero(y) && guard-- > 0) {
    const auto step = canon_poly_div(x, y, budget);
    if (!step) return std::nullopt;
    x = y;
    y = step->second;
  }
  return monic_scale(x);
}

std::optional<RatFn> rf_reduce(const RatFn& fn, CanonBudget& budget) {
  // Cancelamento monominal comum (qualquer número de átomos): pi*e/(pi*e) -> 1, x*y+x / x -> y+1.
  // Antes só o caso univariado de UM átomo compartilhado reduzia (medido: (pi/e)*(e/pi)
  // publicava e*pi*(e*pi)^(-1) em vez de 1).
  const MonoKey common = mono_common_factor(poly_monomial_content(fn.num), poly_monomial_content(fn.den));
  RatFn reduced = fn;
  if (!common.empty()) {
    reduced.num = poly_div_by_monomial(fn.num, common);
    reduced.den = poly_div_by_monomial(fn.den, common);
  }
  // Conteúdo constante comum: 6/(6*e) -> 1/e (sem isto, a forma ficava 6*(6*e)^(-1)).
  const Rational const_common = rational_gcd(poly_constant_content(reduced.num),
                                             poly_constant_content(reduced.den));
  if (!const_common.is_zero() && !const_common.is_one()) {
    reduced.num = poly_div_by_constant(reduced.num, const_common);
    reduced.den = poly_div_by_constant(reduced.den, const_common);
  }
  const auto shared = shared_atoms(reduced);
  if (shared.size() != 1) return reduced;
  const AtomId atom = shared.front();
  if (!poly_univariate_in(reduced.num, atom) || !poly_univariate_in(reduced.den, atom))
    return reduced;
  const auto gcd = poly_gcd(reduced.num, reduced.den, budget);
  if (!gcd || poly_degree_in(*gcd, atom) <= 0) return reduced;
  const auto num_step = canon_poly_div(reduced.num, *gcd, budget);
  const auto den_step = canon_poly_div(reduced.den, *gcd, budget);
  if (!num_step || !den_step) return reduced;
  if (!num_step->second.empty() || !den_step->second.empty()) return reduced;   // divisão não exata
  return RatFn{num_step->first, den_step->first};
}

std::optional<Expression> rf_to_expr(const RatFn& fn, const AtomMap& atoms) {
  if (canon_is_zero(fn.num)) return number(0);
  const auto numerator = render_poly(fn.num, atoms);
  const auto denominator = render_poly(fn.den, atoms);
  if (!numerator || !denominator) return std::nullopt;
  if (rf_den_is_one(fn)) return numerator;
  if (const auto den_rat = denominator->try_rational(); den_rat && !den_rat->is_zero())
    return make_mul({*numerator, canon_rat_expr(Rational(den_rat->denominator(), den_rat->numerator()))});
  return make_mul({*numerator, make_pow(*denominator, number(-1))});
}

// --- Domínio ------------------------------------------------------------------------

namespace {

void walk_denominators(const Expression& expr, std::vector<Expression>& out) {
  if (expr.is_null()) return;
  if (is_negative_integer_power(expr)) {
    const Expression base = ast_arg_at(expr, 0);
    if (std::find(out.begin(), out.end(), base) == out.end()) out.push_back(base);
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) walk_denominators(ast_arg_at(expr, i), out);
}

}  // namespace

void collect_denominators(const Expression& expr, std::vector<Expression>& out) {
  walk_denominators(expr, out);
}

std::optional<LinearForm> as_linear(const CanonPoly& poly, AtomId atom,
                                    const Expression& variable) {
  Rational slope;
  Rational intercept;
  bool has_slope = false;
  for (const auto& [mono, coeff] : poly) {
    if (mono.empty()) {
      intercept = coeff;
      continue;
    }
    if (mono.size() != 1 || mono[0].first != atom ||
        mono[0].second != 1u) return std::nullopt;   // [POLÍTICA-STRINGS] id direto
    slope = coeff;
    has_slope = true;
  }
  if (!has_slope || slope.is_zero()) return std::nullopt;
  return LinearForm{variable, slope, intercept};
}

Rational linear_root(const LinearForm& form) {
  // as_linear garante slope != 0; a ausência defensiva vira zero (nunca trap).
  return canon_rat_div(canon_rat_neg(form.intercept), form.slope).value_or(Rational());
}

}  // namespace algebra_detail
}  // namespace symmath