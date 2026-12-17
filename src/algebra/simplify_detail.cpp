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
  for (const Expression& arg : expr.args()) walk_atoms(arg, atoms, budget);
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
  const auto args = expr.args();
  if (args.size() != 2 || args[1].type() != NodeType::Rational) return std::nullopt;
  const Rational exponent = args[1].rational_value();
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

bool mono_mentions(const MonoKey& mono, const std::string& atom) {
  for (const auto& entry : mono)
    // [ALLOC-R1] borda string <-> id: compara o texto inverso do interner (mesma semantica).
    if (atom_key_text(entry.first) == atom) return true;
  return false;
}

long long degree_in(const MonoKey& mono, const std::string& atom) {
  for (const auto& entry : mono)
    if (atom_key_text(entry.first) == atom) return entry.second;   // [ALLOC-R1] id->texto na borda
  return -1;
}

std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null()) return std::nullopt;
  AtomMap atoms;
  walk_atoms(expr, atoms, budget);
  if (atoms.empty()) return std::nullopt;
  return atoms;
}


bool poly_univariate_in(const CanonPoly& poly, const std::string& atom) {
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono)
      if (atom_key_text(key) != atom) return false;   // [ALLOC-R1] borda string <-> id
  return true;
}

bool poly_mentions(const CanonPoly& poly, const std::string& atom) {
  for (const auto& [mono, coeff] : poly)
    if (mono_mentions(mono, atom)) return true;
  return false;
}

long long poly_degree_in(const CanonPoly& poly, const std::string& atom) {
  long long best = -1;
  for (const auto& [mono, coeff] : poly)
    best = std::max(best, degree_in(mono, atom));
  return best;
}

std::optional<Rational> poly_eval_at(const CanonPoly& poly, const std::string& atom,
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

std::vector<std::string> atom_keys_of(const CanonPoly& poly) {
  std::vector<std::string> keys;
  for (const auto& [mono, coeff] : poly)
    // [ALLOC-R1] borda publica do modulo continua lista de strings-chave ordenadas lexica.
    for (const auto& [key, exp] : mono) keys.push_back(atom_key_text(key));
  internal::small_sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

std::vector<std::string> shared_atoms(const RatFn& fn) {
  const std::vector<std::string> den_keys = atom_keys_of(fn.den);
  std::vector<std::string> result;
  for (const std::string& key : atom_keys_of(fn.num))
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
  const auto shared = shared_atoms(fn);
  if (shared.size() != 1) return fn;
  const std::string& atom = shared.front();
  if (!poly_univariate_in(fn.num, atom) || !poly_univariate_in(fn.den, atom)) return fn;
  const auto gcd = poly_gcd(fn.num, fn.den, budget);
  if (!gcd || poly_degree_in(*gcd, atom) <= 0) return fn;
  const auto num_step = canon_poly_div(fn.num, *gcd, budget);
  const auto den_step = canon_poly_div(fn.den, *gcd, budget);
  if (!num_step || !den_step) return fn;
  if (!num_step->second.empty() || !den_step->second.empty()) return fn;   // divisão não exata
  return RatFn{num_step->first, den_step->first};
}

std::optional<Expression> rf_to_expr(const RatFn& fn, const AtomMap& atoms) {
  if (canon_is_zero(fn.num)) return number(0);
  const auto numerator = render_poly(fn.num, atoms);
  const auto denominator = render_poly(fn.den, atoms);
  if (!numerator || !denominator) return std::nullopt;
  if (rf_den_is_one(fn)) return numerator;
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
  for (const Expression& arg : expr.args()) walk_denominators(arg, out);
}

}  // namespace

void collect_denominators(const Expression& expr, std::vector<Expression>& out) {
  walk_denominators(expr, out);
}

std::optional<LinearForm> as_linear(const CanonPoly& poly, const std::string& atom_key,
                                    const Expression& variable) {
  Rational slope;
  Rational intercept;
  bool has_slope = false;
  for (const auto& [mono, coeff] : poly) {
    if (mono.empty()) {
      intercept = coeff;
      continue;
    }
    if (mono.size() != 1 || atom_key_text(mono[0].first) != atom_key ||
        mono[0].second != 1u) return std::nullopt;   // [ALLOC-R1] borda string <-> id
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