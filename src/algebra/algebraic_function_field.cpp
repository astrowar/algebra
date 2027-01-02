// General function fields K = Q(x)[y] / (m(x, y)), with m monic of
// arbitrary degree n >= 1 in y and coefficients in Q(x) (rational
// functions). The legacy make_function_field(f) builds the special
// case m = y^2 - f(x).
//
// Q(x) reuses the existing rational-polynomial kernel in
// algebraic_internal.hpp (detail::p_gcd_monic, p_exact_quotient,
// p_divrem, p_mul, p_deriv, squarefree_decomp, factor_squarefree_q,
// ...); no second polynomial/gcd/factorization implementation is
// introduced. A RationalFunction is stored reduced (num, den with
// gcd 1, den monic).
//
// Elements are a_0(x) + ... + a_{n-1}(x) y^{n-1}, reduced modulo m
// by y^n = -sum_{i<n} c_i(x) y^i. Products are convolutions reduced
// the same way. Inverses solve the multiplication matrix over Q(x)
// (columns: a*y^j reduced); norm(a) is its determinant.
//
// Irreducibility over Q(x) is accepted only on a proof:
//   * degree 1: trivial;
//   * degree 2: discriminant not a square in Q(x);
//   * pure-power y^n - f: Capelli criterion (f not a p-th power in
//     Q(x) for any prime p | n, and f not in -4*Q(x)^4 when 4 | n);
//   * Eisenstein at a prime p(x) of Q[x], via p-adic valuation of
//     the rational-function coefficients (v_p(c_i) >= 1 for i < n and
//     v_p(c_0) == 1);
//   * integer Eisenstein after clearing denominators of the
//     coefficients (prime l <= 50 dividing every non-leading
//     coefficient polynomial, l^2 not dividing the constant term,
//     l not dividing the leading coefficient);
//   * rational specialization: m(a, y) irreducible over Q (proved by
//     the existing Q[y] engine, make_field) for one rational a with
//     all coefficient denominators nonzero at a. This implies m is
//     irreducible over Q(x): a factorization over Q(x) would, by
//     Gauss's lemma for the UFD Q[x], give a factorization over
//     Q[x] into factors monic in y, and specialization at a would
//     factor m(a, y) with the same y-degrees.
// A repeated factor (gcd(m, dm/dy) of y-degree >= 1) and the
// discriminant / pure-power cases give proved ReducibleModulus.
// Otherwise UnknownIrreducibility: an unproven m is never accepted.
//
// Differentiation is generic implicit differentiation:
//   dy/dx = -(dm/dx) / (dm/dy), computed exactly in the field, and
//   D(sum a_i y^i) = sum a_i' y^i + (sum i a_i y^{i-1}) * dy/dx.
// Hence dm/dx + (dm/dy) * dy/dx == 0 in the field.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {

using RFVec = std::vector<RationalFunction>;

RationalFunction rf_zero_value() {
  RationalFunction r;
  r.num = {};
  r.den = {Rational{1}};
  return r;
}
RationalFunction rf_one_value() {
  RationalFunction r;
  r.num = {Rational{1}};
  r.den = {Rational{1}};
  return r;
}
bool rf_equal(const RationalFunction& a, const RationalFunction& b) {
  return a.num == b.num && a.den == b.den;
}
bool same_field(const FunctionField& a, const FunctionField& b) {
  if (a.degree() != b.degree() || a.coeffs().size() != b.coeffs().size()) return false;
  for (std::size_t i = 0; i < a.coeffs().size(); ++i)
    if (!rf_equal(a.coeffs()[i], b.coeffs()[i])) return false;
  return true;
}

template <typename T>
Result<T> invalid_field_result() {
  return detail::field_error_result<T>(ErrorCode::InvalidPolynomial, "invalid function field");
}
template <typename T>
Result<T> domain_mismatch_result() {
  return detail::field_error_result<T>(ErrorCode::DomainMismatch, "different function fields");
}

Result<RationalFunction> normalize_rf(const RationalFunction& r, const Limits& limits) {
  return make_rational_function(r.num, r.den, limits);
}

Result<RFVec> normalize_rf_vec(const RFVec& in, const Limits& limits) {
  RFVec out;
  out.reserve(in.size());
  for (const RationalFunction& r : in) {
    auto n = normalize_rf(r, limits);
    if (!n.ok) return Result<RFVec>::make_err(n.error.code, n.error.message);
    out.push_back(std::move(n.value));
  }
  return Result<RFVec>::make_ok(std::move(out));
}

Result<FFElement> make_element_from_normalized(const FunctionField& field, RFVec coeffs) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  if (coeffs.size() != field.degree())
    return Result<FFElement>::make_err(ErrorCode::InternalInvariant,
                                       "element coefficient count != field degree");
  FFElement e;
  e.field_ = field;
  e.coeffs_ = std::move(coeffs);
  return Result<FFElement>::make_ok(std::move(e));
}

// Reduce a (possibly high-degree) polynomial in y, coefficients in
// Q(x), modulo the field modulus. Descending in degree: for k >= n,
// y^k = -sum_{i<n} c_i y^{k-n+i}, whose exponents are all < k.
Result<RFVec> reduce_y_poly(const FunctionField& field, const RFVec& in) {
  if (!field.valid()) return Result<RFVec>::make_err(ErrorCode::InvalidPolynomial,
                                                     "invalid function field");
  auto normed = normalize_rf_vec(in, field.limits());
  if (!normed.ok) return normed;
  RFVec v = std::move(normed.value);
  const std::uint32_t n = field.degree();
  if (v.size() > n) {
    for (std::int64_t k = static_cast<std::int64_t>(v.size()) - 1;
         k >= static_cast<std::int64_t>(n); --k) {
      if (v[static_cast<std::size_t>(k)].is_zero()) continue;
      auto neg_k = neg(v[static_cast<std::size_t>(k)], field.limits());
      if (!neg_k.ok) return Result<RFVec>::make_err(neg_k.error.code, neg_k.error.message);
      for (std::uint32_t i = 0; i < n; ++i) {
        auto term = mul(neg_k.value, field.coeff(i), field.limits());
        if (!term.ok) return Result<RFVec>::make_err(term.error.code, term.error.message);
        auto sum = add(v[static_cast<std::size_t>(k - static_cast<std::int64_t>(n) +
                                                  static_cast<std::int64_t>(i))],
                       term.value, field.limits());
        if (!sum.ok) return Result<RFVec>::make_err(sum.error.code, sum.error.message);
        v[static_cast<std::size_t>(k - static_cast<std::int64_t>(n) +
                                   static_cast<std::int64_t>(i))] = std::move(sum.value);
      }
      v[static_cast<std::size_t>(k)] = rf_zero_value();
    }
  }
  v.resize(n, rf_zero_value());
  return Result<RFVec>::make_ok(std::move(v));
}

Result<FFElement> make_element_reduced(const FunctionField& field, const RFVec& in) {
  auto reduced = reduce_y_poly(field, in);
  if (!reduced.ok) return Result<FFElement>::make_err(reduced.error.code, reduced.error.message);
  return make_element_from_normalized(field, std::move(reduced.value));
}

Result<RationalFunction> rf_const_rational(const Rational& r, const Limits& limits) {
  return rational_function_from_rational(r, limits);
}

// --------------------------------------------------- p-th powers in Q(x) --
// Exact integer p-th root by binary search on the bit length.
std::optional<Integer> integer_pth_root_abs(const Integer& a, std::uint32_t p) {
  if (a.is_zero()) return Integer{0};
  if (a == Integer{1}) return Integer{1};
  const int exp_hi = (a.bit_length() + static_cast<int>(p) - 1) / static_cast<int>(p) + 1;
  Integer lo{1};
  Integer hi = Integer{2}.pow(static_cast<unsigned>(exp_hi));
  while (lo <= hi) {
    const Integer mid = (lo + hi) / Integer{2};
    const Integer pw = mid.pow(p);
    if (pw == a) return mid;
    if (pw < a)
      lo = mid + Integer{1};
    else
      hi = mid - Integer{1};
  }
  return std::nullopt;
}

std::optional<Rational> rational_pth_root(const Rational& r, std::uint32_t p) {
  if (r.is_zero()) return Rational{0};
  if ((p % 2u) == 0u && r.is_negative()) return std::nullopt;
  const auto num_root = integer_pth_root_abs(r.numerator().abs(), p);
  if (!num_root) return std::nullopt;
  const auto den_root = integer_pth_root_abs(r.denominator(), p);
  if (!den_root) return std::nullopt;
  Integer num = *num_root;
  if ((p % 2u) == 1u && r.is_negative()) num = -num;
  return Rational{num, *den_root};
}

QPoly poly_pth_power(const QPoly& base, std::uint32_t p) {
  QPoly result{Rational{1}};
  for (std::uint32_t k = 0; k < p; ++k) result = detail::p_mul(result, base);
  return result;
}

// Is `poly` a p-th power in Q[x]? Squarefree decomposition: every
// multiplicity must be divisible by p and the leading coefficient a
// rational p-th power; the candidate root is verified exactly.
Result<bool> is_pth_power_qpoly_impl(const QPoly& p_in, std::uint32_t p,
                                     const Limits& limits) {
  QPoly poly = p_in;
  detail::trim(poly);
  if (poly.empty()) return Result<bool>::make_ok(true);  // 0 = 0^p
  if (static_cast<std::uint32_t>(detail::degree_of_poly(poly)) > limits.max_degree)
    return Result<bool>::make_err(ErrorCode::BudgetExceeded, "degree over limit");
  if (detail::max_coeff_bits(poly) > limits.max_coeff_bits)
    return Result<bool>::make_err(ErrorCode::BudgetExceeded, "coefficient bits over limit");
  QPoly h{Rational{1}};
  for (const auto& [sf, mult] : detail::squarefree_decomp(poly)) {
    if (mult % p != 0) return Result<bool>::make_ok(false);
    for (std::uint32_t k = 0; k < mult / p; ++k) h = detail::p_mul(h, sf);
  }
  const auto lc_root = rational_pth_root(poly.back(), p);
  if (!lc_root) return Result<bool>::make_ok(false);
  const QPoly check =
      detail::p_scale(poly_pth_power(h, p), poly_pth_power({*lc_root}, p).back());
  if (check != poly)
    return Result<bool>::make_err(ErrorCode::InternalInvariant,
                                  "squarefree decomposition did not reconstruct p-th power");
  return Result<bool>::make_ok(true);
}

Result<bool> rf_pth_power(const RationalFunction& rf, std::uint32_t p, const Limits& limits) {
  if (rf.is_zero()) return Result<bool>::make_ok(true);
  auto num_ok = is_pth_power_qpoly_impl(rf.num, p, limits);
  if (!num_ok.ok) return num_ok;
  if (!num_ok.value) return Result<bool>::make_ok(false);
  auto den_ok = is_pth_power_qpoly_impl(rf.den, p, limits);
  if (!den_ok.ok) return den_ok;
  return Result<bool>::make_ok(den_ok.value);
}

// -------------------------------------------------------- square in Q(x) --
// Kept from the quadratic increment: squarefree-decomposition test,
// with exact reconstruction in the positive case.
Result<bool> is_square_in_qx_impl(const QPoly& f_in, const Limits& limits) {
  QPoly f = f_in;
  detail::trim(f);
  if (f.empty()) return Result<bool>::make_ok(true);  // 0 = 0^2
  if (static_cast<std::uint32_t>(detail::degree_of_poly(f)) > limits.max_degree)
    return Result<bool>::make_err(ErrorCode::BudgetExceeded, "degree over limit");
  if (detail::max_coeff_bits(f) > limits.max_coeff_bits)
    return Result<bool>::make_err(ErrorCode::BudgetExceeded, "coefficient bits over limit");

  const auto decomp = detail::squarefree_decomp(f);
  for (const auto& [sf, mult] : decomp)
    if (mult % 2 != 0) return Result<bool>::make_ok(false);

  QPoly h{Rational{1}};
  for (const auto& [sf, mult] : decomp)
    for (std::uint32_t k = 0; k < mult / 2; ++k) h = detail::p_mul(h, sf);
  const auto lc_sqrt = exact_sqrt(f.back());
  if (!lc_sqrt) return Result<bool>::make_ok(false);
  const QPoly check =
      detail::p_scale(detail::p_mul(h, h), detail::r_mul(*lc_sqrt, *lc_sqrt));
  if (check != f)
    return Result<bool>::make_err(ErrorCode::InternalInvariant,
                                  "squarefree decomposition did not reconstruct f");
  return Result<bool>::make_ok(true);
}

// ------------------------------------------------------ irreducibility --

enum class Irreducibility { Proven, Reducible, Unknown };

std::vector<std::uint32_t> distinct_prime_divisors(std::uint32_t n) {
  std::vector<std::uint32_t> out;
  std::uint32_t m = n;
  for (std::uint32_t d = 2; static_cast<std::uint64_t>(d) * d <= m; ++d) {
    if (m % d == 0) {
      out.push_back(d);
      while (m % d == 0) m /= d;
    }
  }
  if (m > 1) out.push_back(m);
  return out;
}

// Distinct monic irreducible factors of a Q[x] polynomial, reusing
// squarefree_decomp + factor_squarefree_q. nullopt = proof failed.
std::optional<std::vector<QPoly>> distinct_irreducible_factors(const QPoly& p_in,
                                                               const Limits& limits) {
  QPoly p = p_in;
  detail::trim(p);
  if (p.empty() || detail::degree_of_poly(p) < 1) return std::vector<QPoly>{};
  std::vector<QPoly> out;
  for (const auto& [sf, mult] : detail::squarefree_decomp(p)) {
    (void)mult;
    if (detail::degree_of_poly(sf) <= 1) {
      const QPoly monic = detail::p_monic(sf);
      if (std::find(out.begin(), out.end(), monic) == out.end()) out.push_back(monic);
      continue;
    }
    const auto facs = detail::factor_squarefree_q(sf, limits);
    if (!facs) return std::nullopt;
    for (const QPoly& f : *facs)
      if (std::find(out.begin(), out.end(), f) == out.end()) out.push_back(f);
  }
  return out;
}

int exponent_of_p(const QPoly& poly_in, const QPoly& p) {
  QPoly cur = poly_in;
  detail::trim(cur);
  int exp = 0;
  while (!cur.empty()) {
    const auto q = detail::p_exact_quotient(cur, p);
    if (!q) return exp;
    cur = *q;
    detail::trim(cur);
    ++exp;
  }
  return exp;
}

int valuation_rf(const RationalFunction& rf, const QPoly& p) {
  if (rf.is_zero()) return std::numeric_limits<int>::max();
  return exponent_of_p(rf.num, p) - exponent_of_p(rf.den, p);
}

// Eisenstein at a prime p(x) of Q[x]: v_p(c_i) >= 1 for all i < n
// and v_p(c_0) == 1. Candidates come from the irreducible factors of
// the numerator of one non-zero non-leading coefficient.
bool try_eisenstein_qx(const RFVec& coeffs, const Limits& limits) {
  if (!limits.use_eisenstein) return false;
  const std::size_t n = coeffs.size() - 1;
  std::size_t ref = coeffs.size();
  for (std::size_t i = 0; i < n; ++i)
    if (!coeffs[i].is_zero()) {
      ref = i;
      break;
    }
  if (ref == coeffs.size()) return false;  // m = y^n (caught earlier)
  const auto facs = distinct_irreducible_factors(coeffs[ref].num, limits);
  if (!facs) return false;
  for (const QPoly& p : *facs) {
    bool all = true;
    for (std::size_t j = 0; j < n; ++j)
      if (valuation_rf(coeffs[j], p) < 1) {
        all = false;
        break;
      }
    if (all && valuation_rf(coeffs[0], p) == 1) return true;
  }
  return false;
}

bool is_prime_small_int(int v) {
  if (v < 2) return false;
  for (int d = 2; d * d <= v; ++d)
    if (v % d == 0) return false;
  return true;
}

// Integer Eisenstein: clear denominators of D*c_i (D = product of the
// coefficient denominators) and make the resulting bivariate integer
// polynomial primitive; then search small primes l.
bool try_integer_eisenstein(const RFVec& coeffs, const Limits& limits) {
  if (!limits.use_eisenstein) return false;
  const std::size_t n = coeffs.size() - 1;
  QPoly common_den{Rational{1}};
  for (std::size_t i = 0; i < n; ++i) common_den = detail::p_mul(common_den, coeffs[i].den);
  std::vector<QPoly> polys;
  polys.reserve(n + 1);
  for (std::size_t i = 0; i < n; ++i) {
    const auto factor = detail::p_exact_quotient(common_den, coeffs[i].den);
    if (!factor) return false;
    polys.push_back(detail::p_mul(coeffs[i].num, *factor));
  }
  polys.push_back(common_den);  // leading coefficient (c_n = 1)
  // Global denominator lcm, then integer coefficients.
  Integer lcm_den{1};
  for (const QPoly& poly : polys)
    for (const Rational& c : poly)
      lcm_den = (lcm_den / gcd(lcm_den, c.denominator())) * c.denominator();
  std::vector<ZPoly> ints;
  ints.reserve(polys.size());
  for (const QPoly& poly : polys) {
    ZPoly zp;
    zp.reserve(poly.size());
    for (const Rational& c : poly) zp.push_back(c.numerator() * (lcm_den / c.denominator()));
    detail::trim(zp);
    ints.push_back(std::move(zp));
  }
  Integer content{0};
  for (const ZPoly& zp : ints)
    for (const Integer& c : zp) content = gcd(content, c.abs());
  if (!content.is_zero() && content != Integer{1})
    for (ZPoly& zp : ints)
      for (Integer& c : zp) c = c / content;
  for (int l = 2; l <= 50; ++l) {
    if (!is_prime_small_int(l)) continue;
    bool all_div = true;
    for (std::size_t i = 0; i < n; ++i)
      for (const Integer& c : ints[i])
        if (!(c % Integer{l}).is_zero()) all_div = false;
    if (!all_div) continue;
    bool const_not_div_by_l2 = false;
    for (const Integer& c : ints[0])
      if ((c % Integer{static_cast<long long>(l) * l}).is_zero() == false)
        const_not_div_by_l2 = true;
    if (!const_not_div_by_l2) continue;
    bool lead_not_div = false;
    for (const Integer& c : ints[n])
      if (!(c % Integer{l}).is_zero()) lead_not_div = true;
    if (lead_not_div) return true;
  }
  return false;
}

// Polynomials in y over Q(x): gcd(m, dm/dy) of degree >= 1 => repeated
// factor => reducible. nullopt = the computation failed (not a proof).
void trim_rf_poly(RFVec& p) {
  while (!p.empty() && p.back().is_zero()) p.pop_back();
}
int rf_poly_degree(const RFVec& p) { return p.empty() ? -1 : static_cast<int>(p.size()) - 1; }
Result<RFVec> rf_poly_sub(const RFVec& a, const RFVec& b, const Limits& limits) {
  RFVec out(std::max(a.size(), b.size()), rf_zero_value());
  for (std::size_t i = 0; i < out.size(); ++i) {
    auto s = sub(i < a.size() ? a[i] : rf_zero_value(), i < b.size() ? b[i] : rf_zero_value(),
                 limits);
    if (!s.ok) return Result<RFVec>::make_err(s.error.code, s.error.message);
    out[i] = std::move(s.value);
  }
  trim_rf_poly(out);
  return Result<RFVec>::make_ok(std::move(out));
}
std::optional<bool> has_repeated_factor(const RFVec& coeffs, const Limits& limits) {
  const std::size_t n = coeffs.size() - 1;
  RFVec a = coeffs;
  RFVec b;
  for (std::size_t i = 1; i <= n; ++i) {
    auto factor_rf = rational_function_from_rational(
        Rational{Integer{static_cast<long long>(i)}}, limits);
    if (!factor_rf.ok) return std::nullopt;
    auto scaled = mul(coeffs[i], factor_rf.value, limits);
    if (!scaled.ok) return std::nullopt;
    b.push_back(std::move(scaled.value));
  }
  trim_rf_poly(a);
  trim_rf_poly(b);
  if (b.empty()) return std::optional<bool>(false);
  while (!b.empty()) {
    // remainder of a modulo b (quotient discarded)
    RFVec rem = a;
    while (rf_poly_degree(rem) >= rf_poly_degree(b) && !rem.empty()) {
      auto factor = div(rem.back(), b.back(), limits);
      if (!factor.ok) return std::nullopt;
      const std::size_t shift = static_cast<std::size_t>(rf_poly_degree(rem) - rf_poly_degree(b));
      RFVec subtrahend(static_cast<std::size_t>(rf_poly_degree(rem)) + 1, rf_zero_value());
      for (std::size_t j = 0; j < b.size(); ++j) {
        auto term = mul(factor.value, b[j], limits);
        if (!term.ok) return std::nullopt;
        subtrahend[shift + j] = std::move(term.value);
      }
      auto next = rf_poly_sub(rem, subtrahend, limits);
      if (!next.ok) return std::nullopt;
      rem = std::move(next.value);
    }
    a = std::move(b);
    b = std::move(rem);
  }
  return std::optional<bool>(rf_poly_degree(a) >= 1);
}

// Rational specialization: if m(a, y) is irreducible over Q for one
// rational a where every coefficient denominator is nonzero, then m
// is irreducible over Q(x) (Gauss lemma, see file header).
bool specialization_proves(const RFVec& coeffs, const Limits& limits) {
  const std::size_t n = coeffs.size() - 1;
  std::vector<Rational> values;
  for (long long v = -5; v <= 5; ++v) values.push_back(Rational{v});
  values.push_back(Rational{1, 2});
  values.push_back(Rational{-1, 2});
  values.push_back(Rational{3, 2});
  values.push_back(Rational{-3, 2});
  values.push_back(Rational{2, 3});
  values.push_back(Rational{-2, 3});
  values.push_back(Rational{1, 3});
  values.push_back(Rational{-1, 3});
  for (const Rational& a : values) {
    QPoly m_a;
    m_a.reserve(n + 1);
    bool ok = true;
    for (std::size_t i = 0; i < n; ++i) {
      const Rational num_eval = detail::p_eval(coeffs[i].num, a);
      const Rational den_eval = detail::p_eval(coeffs[i].den, a);
      if (den_eval.is_zero()) {
        ok = false;
        break;
      }
      const auto v = detail::r_div(num_eval, den_eval);
      if (!v) {
        ok = false;
        break;
      }
      m_a.push_back(*v);
    }
    if (!ok) continue;
    m_a.push_back(Rational{1});
    detail::trim(m_a);
    if (detail::degree_of_poly(m_a) != static_cast<int>(n)) continue;
    if (make_field(m_a, limits).ok) return true;
  }
  return false;
}

Result<Irreducibility> prove_irreducible(const RFVec& coeffs, const Limits& limits) {
  const std::uint32_t n = static_cast<std::uint32_t>(coeffs.size() - 1);
  if (n == 1) return Result<Irreducibility>::make_ok(Irreducibility::Proven);
  // Degree 2: reducible iff the discriminant is a square in Q(x).
  if (n == 2) {
    auto c1_sq = mul(coeffs[1], coeffs[1], limits);
    if (!c1_sq.ok) return Result<Irreducibility>::make_err(c1_sq.error.code, c1_sq.error.message);
    auto four = rf_const_rational(Rational{4}, limits);
    if (!four.ok) return Result<Irreducibility>::make_err(four.error.code, four.error.message);
    auto four_c0 = mul(four.value, coeffs[0], limits);
    if (!four_c0.ok)
      return Result<Irreducibility>::make_err(four_c0.error.code, four_c0.error.message);
    auto disc = sub(c1_sq.value, four_c0.value, limits);
    if (!disc.ok) return Result<Irreducibility>::make_err(disc.error.code, disc.error.message);
    auto is_sq = rf_pth_power(disc.value, 2, limits);
    if (!is_sq.ok) return Result<Irreducibility>::make_err(is_sq.error.code, is_sq.error.message);
    if (is_sq.value) return Result<Irreducibility>::make_ok(Irreducibility::Reducible);
  }
  // Pure-power form y^n - f(x): all intermediate coefficients zero.
  bool pure = true;
  for (std::uint32_t i = 1; i < n; ++i)
    if (!coeffs[i].is_zero()) pure = false;
  if (pure) {
    auto f = neg(coeffs[0], limits);  // f = -c_0, so m = y^n - f
    if (!f.ok) return Result<Irreducibility>::make_err(f.error.code, f.error.message);
    for (const std::uint32_t p : distinct_prime_divisors(n)) {
      auto is_pow = rf_pth_power(f.value, p, limits);
      if (!is_pow.ok)
        return Result<Irreducibility>::make_err(is_pow.error.code, is_pow.error.message);
      if (is_pow.value) return Result<Irreducibility>::make_ok(Irreducibility::Reducible);
    }
    if (n % 4u == 0u) {
      // f in -4*Q(x)^4 iff c_0/4 = -f/4 is a 4th power in Q(x).
      auto four = rf_const_rational(Rational{4}, limits);
      if (!four.ok)
        return Result<Irreducibility>::make_err(four.error.code, four.error.message);
      auto quarter = div(coeffs[0], four.value, limits);
      if (!quarter.ok)
        return Result<Irreducibility>::make_err(quarter.error.code, quarter.error.message);
      auto is_pow4 = rf_pth_power(quarter.value, 4, limits);
      if (!is_pow4.ok)
        return Result<Irreducibility>::make_err(is_pow4.error.code, is_pow4.error.message);
      if (is_pow4.value) return Result<Irreducibility>::make_ok(Irreducibility::Reducible);
    }
    return Result<Irreducibility>::make_ok(Irreducibility::Proven);
  }
  if (const auto repeated = has_repeated_factor(coeffs, limits);
      repeated && *repeated)
    return Result<Irreducibility>::make_ok(Irreducibility::Reducible);
  if (try_eisenstein_qx(coeffs, limits)) return Result<Irreducibility>::make_ok(Irreducibility::Proven);
  if (try_integer_eisenstein(coeffs, limits))
    return Result<Irreducibility>::make_ok(Irreducibility::Proven);
  if (specialization_proves(coeffs, limits))
    return Result<Irreducibility>::make_ok(Irreducibility::Proven);
  return Result<Irreducibility>::make_ok(Irreducibility::Unknown);
}

// --------------------------------------------------- multiplication matrix --
Result<std::vector<std::vector<RationalFunction>>> multiplication_matrix(
    const FFElement& a) {
  const std::uint32_t n = a.field().degree();
  std::vector<std::vector<RationalFunction>> matrix(
      n, std::vector<RationalFunction>(n, rf_zero_value()));
  for (std::uint32_t col = 0; col < n; ++col) {
    RFVec basis(n, rf_zero_value());
    basis[col] = rf_one_value();
    auto basis_elem = make_element_from_normalized(a.field(), std::move(basis));
    if (!basis_elem.ok)
      return Result<std::vector<std::vector<RationalFunction>>>::make_err(
          basis_elem.error.code, basis_elem.error.message);
    auto prod = mul(a, basis_elem.value);
    if (!prod.ok)
      return Result<std::vector<std::vector<RationalFunction>>>::make_err(prod.error.code,
                                                                           prod.error.message);
    for (std::uint32_t row = 0; row < n; ++row) matrix[row][col] = prod.value.coeff(row);
  }
  return Result<std::vector<std::vector<RationalFunction>>>::make_ok(std::move(matrix));
}

Result<RationalFunction> rf_matrix_determinant(
    std::vector<std::vector<RationalFunction>> m, const Limits& limits) {
  const std::size_t n = m.size();
  if (n == 0) return Result<RationalFunction>::make_ok(rf_one_value());
  RationalFunction det = rf_one_value();
  bool negative = false;
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t pivot = n;
    for (std::size_t row = col; row < n; ++row)
      if (!m[row][col].is_zero()) {
        pivot = row;
        break;
      }
    if (pivot == n) return Result<RationalFunction>::make_ok(rf_zero_value());
    if (pivot != col) {
      std::swap(m[pivot], m[col]);
      negative = !negative;
    }
    auto det_new = mul(det, m[col][col], limits);
    if (!det_new.ok) return det_new;
    det = std::move(det_new.value);
    for (std::size_t row = col + 1; row < n; ++row) {
      if (m[row][col].is_zero()) continue;
      auto factor = div(m[row][col], m[col][col], limits);
      if (!factor.ok) return factor;
      for (std::size_t k = col; k < n; ++k) {
        auto term = mul(factor.value, m[col][k], limits);
        if (!term.ok) return term;
        auto updated = sub(m[row][k], term.value, limits);
        if (!updated.ok) return updated;
        m[row][k] = std::move(updated.value);
      }
    }
  }
  if (negative) {
    auto neg_det = neg(det, limits);
    if (!neg_det.ok) return neg_det;
    det = std::move(neg_det.value);
  }
  return Result<RationalFunction>::make_ok(std::move(det));
}

Result<RFVec> rf_solve_linear(std::vector<std::vector<RationalFunction>> m, RFVec rhs,
                              const Limits& limits) {
  const std::size_t n = m.size();
  if (rhs.size() != n)
    return Result<RFVec>::make_err(ErrorCode::InternalInvariant, "rhs size mismatch");
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t pivot = n;
    for (std::size_t row = col; row < n; ++row)
      if (!m[row][col].is_zero()) {
        pivot = row;
        break;
      }
    if (pivot == n)
      return Result<RFVec>::make_err(ErrorCode::NonInvertible,
                                     "multiplication matrix is singular");
    if (pivot != col) {
      std::swap(m[pivot], m[col]);
      std::swap(rhs[pivot], rhs[col]);
    }
    for (std::size_t row = col + 1; row < n; ++row) {
      if (m[row][col].is_zero()) continue;
      auto factor = div(m[row][col], m[col][col], limits);
      if (!factor.ok) return Result<RFVec>::make_err(factor.error.code, factor.error.message);
      for (std::size_t k = col; k < n; ++k) {
        auto term = mul(factor.value, m[col][k], limits);
        if (!term.ok) return Result<RFVec>::make_err(term.error.code, term.error.message);
        auto updated = sub(m[row][k], term.value, limits);
        if (!updated.ok)
          return Result<RFVec>::make_err(updated.error.code, updated.error.message);
        m[row][k] = std::move(updated.value);
      }
      auto rhs_term = mul(factor.value, rhs[col], limits);
      if (!rhs_term.ok) return Result<RFVec>::make_err(rhs_term.error.code, rhs_term.error.message);
      auto rhs_new = sub(rhs[row], rhs_term.value, limits);
      if (!rhs_new.ok) return Result<RFVec>::make_err(rhs_new.error.code, rhs_new.error.message);
      rhs[row] = std::move(rhs_new.value);
    }
  }
  RFVec x(n, rf_zero_value());
  for (std::int64_t i = static_cast<std::int64_t>(n) - 1; i >= 0; --i) {
    RationalFunction sum = rhs[static_cast<std::size_t>(i)];
    for (std::size_t k = static_cast<std::size_t>(i) + 1; k < n; ++k) {
      auto term = mul(m[static_cast<std::size_t>(i)][k], x[k], limits);
      if (!term.ok) return Result<RFVec>::make_err(term.error.code, term.error.message);
      auto next = sub(sum, term.value, limits);
      if (!next.ok) return Result<RFVec>::make_err(next.error.code, next.error.message);
      sum = std::move(next.value);
    }
    auto solved = div(sum, m[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)], limits);
    if (!solved.ok) return Result<RFVec>::make_err(solved.error.code, solved.error.message);
    x[static_cast<std::size_t>(i)] = std::move(solved.value);
  }
  return Result<RFVec>::make_ok(std::move(x));
}

}  // namespace

// ------------------------------------------------------- RationalFunction --

Result<RationalFunction> make_rational_function(const QPoly& num_in, const QPoly& den_in,
                                                const Limits& limits) {
  QPoly num = num_in;
  QPoly den = den_in;
  detail::trim(num);
  detail::trim(den);
  if (den.empty())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "rational function with zero denominator");
  if (num.empty()) return Result<RationalFunction>::make_ok(rf_zero_value());
  const QPoly g = detail::p_gcd_monic(num, den);
  const auto qn_opt = detail::p_exact_quotient(num, g);
  const auto qd_opt = detail::p_exact_quotient(den, g);
  if (!qn_opt || !qd_opt)
    return Result<RationalFunction>::make_err(ErrorCode::InternalInvariant,
                                              "gcd did not divide numerator/denominator");
  QPoly qn = *qn_opt;
  QPoly qd = *qd_opt;
  detail::trim(qn);
  detail::trim(qd);
  if (qn.empty()) return Result<RationalFunction>::make_ok(rf_zero_value());
  if (qd.empty())
    return Result<RationalFunction>::make_err(ErrorCode::InternalInvariant,
                                              "reduced denominator is zero");
  const auto inv_lc = detail::r_div(Rational{1}, qd.back());
  if (!inv_lc)
    return Result<RationalFunction>::make_err(ErrorCode::InternalInvariant,
                                              "denominator leading coefficient is zero");
  qn = detail::p_scale(qn, *inv_lc);
  qd = detail::p_scale(qd, *inv_lc);
  detail::trim(qn);
  detail::trim(qd);
  if (static_cast<std::uint32_t>(detail::degree_of_poly(qn)) > limits.max_degree ||
      static_cast<std::uint32_t>(detail::degree_of_poly(qd)) > limits.max_degree)
    return Result<RationalFunction>::make_err(ErrorCode::BudgetExceeded,
                                              "reduced degree over limit");
  if (detail::max_coeff_bits(qn) > limits.max_coeff_bits ||
      detail::max_coeff_bits(qd) > limits.max_coeff_bits)
    return Result<RationalFunction>::make_err(ErrorCode::BudgetExceeded,
                                              "reduced coefficient bits over limit");
  RationalFunction rf;
  rf.num = std::move(qn);
  rf.den = std::move(qd);
  return Result<RationalFunction>::make_ok(std::move(rf));
}

Result<RationalFunction> rational_function_from_poly(const QPoly& p, const Limits& limits) {
  return make_rational_function(p, QPoly{Rational{1}}, limits);
}

Result<RationalFunction> rational_function_from_rational(const Rational& r,
                                                         const Limits& limits) {
  QPoly num;
  if (!r.is_zero()) num = {r};
  return make_rational_function(std::move(num), QPoly{Rational{1}}, limits);
}

Result<RationalFunction> add(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  return make_rational_function(
      detail::p_add(detail::p_mul(a.num, b.den), detail::p_mul(b.num, a.den)),
      detail::p_mul(a.den, b.den), limits);
}
Result<RationalFunction> sub(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  return make_rational_function(
      detail::p_sub(detail::p_mul(a.num, b.den), detail::p_mul(b.num, a.den)),
      detail::p_mul(a.den, b.den), limits);
}
Result<RationalFunction> neg(const RationalFunction& a, const Limits& limits) {
  return make_rational_function(detail::p_neg(a.num), a.den, limits);
}
Result<RationalFunction> mul(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  return make_rational_function(detail::p_mul(a.num, b.num), detail::p_mul(a.den, b.den),
                                limits);
}
Result<RationalFunction> inv(const RationalFunction& a, const Limits& limits) {
  if (a.is_zero())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "inverse of the zero rational function");
  return make_rational_function(a.den, a.num, limits);
}
Result<RationalFunction> div(const RationalFunction& a, const RationalFunction& b,
                             const Limits& limits) {
  if (b.is_zero())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "division by the zero rational function");
  auto inv_b = inv(b, limits);
  if (!inv_b.ok) return inv_b;
  return mul(a, inv_b.value, limits);
}
Result<RationalFunction> pow(const RationalFunction& a, std::int64_t exponent,
                             const Limits& limits) {
  if (exponent < 0 && a.is_zero())
    return Result<RationalFunction>::make_err(ErrorCode::DivisionByZero,
                                              "zero to a negative power");
  RationalFunction base = a;
  if (exponent < 0) {
    auto inv_a = inv(a, limits);
    if (!inv_a.ok) return inv_a;
    base = inv_a.value;
  }
  RationalFunction result = rf_one_value();
  std::uint64_t e = detail::exponent_magnitude(exponent);
  while (e > 0) {
    if (e & 1ull) {
      auto m = mul(result, base, limits);
      if (!m.ok) return m;
      result = m.value;
    }
    e >>= 1;
    if (e > 0) {
      auto sq = mul(base, base, limits);
      if (!sq.ok) return sq;
      base = sq.value;
    }
  }
  return Result<RationalFunction>::make_ok(std::move(result));
}
Result<bool> is_zero(const RationalFunction& a) { return Result<bool>::make_ok(a.is_zero()); }

Result<RationalFunction> derivative(const RationalFunction& a, const Limits& limits) {
  const QPoly num_d = detail::p_deriv(a.num);
  const QPoly den_d = detail::p_deriv(a.den);
  return make_rational_function(
      detail::p_sub(detail::p_mul(num_d, a.den), detail::p_mul(a.num, den_d)),
      detail::p_mul(a.den, a.den), limits);
}

Result<bool> is_square_in_qx(const QPoly& f, const Limits& limits) {
  return is_square_in_qx_impl(f, limits);
}

// --------------------------------------------------------- FunctionField --

Result<RFVec> normalize_modulus(const RFVec& input, const Limits& limits) {
  if (input.empty())
    return Result<RFVec>::make_err(ErrorCode::InvalidPolynomial, "empty modulus");
  auto normed = normalize_rf_vec(input, limits);
  if (!normed.ok) return normed;
  RFVec coeffs = std::move(normed.value);
  while (!coeffs.empty() && coeffs.back().is_zero()) coeffs.pop_back();
  if (coeffs.size() < 2)
    return Result<RFVec>::make_err(ErrorCode::InvalidPolynomial,
                                   "modulus must have degree >= 1 in y");
  if (static_cast<std::uint32_t>(coeffs.size() - 1) > limits.max_degree)
    return Result<RFVec>::make_err(ErrorCode::BudgetExceeded, "degree in y over limit");
  if (!coeffs.back().is_one()) {
    const RationalFunction leading = coeffs.back();
    for (std::size_t i = 0; i + 1 < coeffs.size(); ++i) {
      auto scaled = div(coeffs[i], leading, limits);
      if (!scaled.ok) return Result<RFVec>::make_err(scaled.error.code, scaled.error.message);
      coeffs[i] = std::move(scaled.value);
    }
    coeffs.back() = rf_one_value();
  }
  return Result<RFVec>::make_ok(std::move(coeffs));
}

Result<FunctionField> make_function_field_from_modulus(const RFVec& input,
                                                       const Limits& limits) {
  auto normed = normalize_modulus(input, limits);
  if (!normed.ok) return Result<FunctionField>::make_err(normed.error.code, normed.error.message);
  const RFVec& coeffs = normed.value;
  auto proof = prove_irreducible(coeffs, limits);
  if (!proof.ok) return Result<FunctionField>::make_err(proof.error.code, proof.error.message);
  if (proof.value == Irreducibility::Reducible)
    return Result<FunctionField>::make_err(ErrorCode::ReducibleModulus,
                                           "modulus is reducible over Q(x)");
  if (proof.value == Irreducibility::Unknown)
    return Result<FunctionField>::make_err(ErrorCode::UnknownIrreducibility,
                                           "no irreducibility proof succeeded for the modulus");
  FunctionField field;
  field.coeffs_ = coeffs;
  field.degree_ = static_cast<std::uint32_t>(coeffs.size() - 1);
  field.limits_ = limits;
  // Legacy view, only when m = y^2 - f(x) with f a polynomial in x.
  if (field.degree_ == 2 && coeffs[1].is_zero() && coeffs[0].den == QPoly{Rational{1}})
    field.f_ = detail::p_neg(coeffs[0].num);
  return Result<FunctionField>::make_ok(std::move(field));
}

Result<FunctionField> make_function_field_from_poly_coeffs(const std::vector<QPoly>& coeffs,
                                                           const Limits& limits) {
  RFVec rf_coeffs;
  rf_coeffs.reserve(coeffs.size());
  for (const QPoly& p : coeffs) {
    auto rf = rational_function_from_poly(p, limits);
    if (!rf.ok) return Result<FunctionField>::make_err(rf.error.code, rf.error.message);
    rf_coeffs.push_back(std::move(rf.value));
  }
  return make_function_field_from_modulus(rf_coeffs, limits);
}

Result<FunctionField> make_function_field(const QPoly& f_in, const Limits& limits) {
  QPoly f = f_in;
  detail::trim(f);
  if (f.empty())
    return Result<FunctionField>::make_err(ErrorCode::InvalidPolynomial,
                                           "defining polynomial f(x) must be non-zero");
  if (static_cast<std::uint32_t>(detail::degree_of_poly(f)) > limits.max_degree)
    return Result<FunctionField>::make_err(ErrorCode::BudgetExceeded, "degree of f over limit");
  if (detail::max_coeff_bits(f) > limits.max_coeff_bits)
    return Result<FunctionField>::make_err(ErrorCode::BudgetExceeded,
                                           "coefficient bits of f over limit");
  auto neg_f = rational_function_from_poly(detail::p_neg(f), limits);
  if (!neg_f.ok) return Result<FunctionField>::make_err(neg_f.error.code, neg_f.error.message);
  auto zero_rf = rf_const_rational(Rational{0}, limits);
  if (!zero_rf.ok) return Result<FunctionField>::make_err(zero_rf.error.code, zero_rf.error.message);
  return make_function_field_from_modulus({neg_f.value, zero_rf.value, rf_one_value()}, limits);
}

// ------------------------------------------------------------ FFElement --

Result<FFElement> zero(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_element_reduced(field, {});
}
Result<FFElement> one(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_element_reduced(field, {rf_one_value()});
}
Result<FFElement> generator(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_element_reduced(field, {rf_zero_value(), rf_one_value()});
}
Result<FFElement> from_rational(const FunctionField& field, const Rational& r) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  auto a = rational_function_from_rational(r, field.limits());
  if (!a.ok) return Result<FFElement>::make_err(a.error.code, a.error.message);
  return make_element_reduced(field, {a.value});
}
Result<FFElement> from_polynomial(const FunctionField& field, const QPoly& p) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  auto a = rational_function_from_poly(p, field.limits());
  if (!a.ok) return Result<FFElement>::make_err(a.error.code, a.error.message);
  return make_element_reduced(field, {a.value});
}
Result<FFElement> from_rational_function(const FunctionField& field,
                                         const RationalFunction& r) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_element_reduced(field, {r});
}
Result<FFElement> from_ab(const FunctionField& field, const RationalFunction& a,
                          const RationalFunction& b) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_element_reduced(field, {a, b});
}
Result<FFElement> from_coefficients(const FunctionField& field, const RFVec& coeffs) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  return make_element_reduced(field, coeffs);
}

Result<FFElement> add(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_field(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  const Limits& limits = a.field().limits();
  RFVec out;
  out.reserve(a.field().degree());
  for (std::uint32_t i = 0; i < a.field().degree(); ++i) {
    auto sum = add(a.coeff(i), b.coeff(i), limits);
    if (!sum.ok) return Result<FFElement>::make_err(sum.error.code, sum.error.message);
    out.push_back(std::move(sum.value));
  }
  return make_element_from_normalized(a.field(), std::move(out));
}
Result<FFElement> sub(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_field(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  const Limits& limits = a.field().limits();
  RFVec out;
  out.reserve(a.field().degree());
  for (std::uint32_t i = 0; i < a.field().degree(); ++i) {
    auto diff = sub(a.coeff(i), b.coeff(i), limits);
    if (!diff.ok) return Result<FFElement>::make_err(diff.error.code, diff.error.message);
    out.push_back(std::move(diff.value));
  }
  return make_element_from_normalized(a.field(), std::move(out));
}
Result<FFElement> neg(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  const Limits& limits = a.field().limits();
  RFVec out;
  out.reserve(a.field().degree());
  for (std::uint32_t i = 0; i < a.field().degree(); ++i) {
    auto n = neg(a.coeff(i), limits);
    if (!n.ok) return Result<FFElement>::make_err(n.error.code, n.error.message);
    out.push_back(std::move(n.value));
  }
  return make_element_from_normalized(a.field(), std::move(out));
}
Result<FFElement> mul(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_field(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  const Limits& limits = a.field().limits();
  const std::uint32_t n = a.field().degree();
  RFVec conv(2 * n - 1, rf_zero_value());
  for (std::uint32_t i = 0; i < n; ++i)
    for (std::uint32_t j = 0; j < n; ++j) {
      auto term = mul(a.coeff(i), b.coeff(j), limits);
      if (!term.ok) return Result<FFElement>::make_err(term.error.code, term.error.message);
      auto sum = add(conv[i + j], term.value, limits);
      if (!sum.ok) return Result<FFElement>::make_err(sum.error.code, sum.error.message);
      conv[i + j] = std::move(sum.value);
    }
  return make_element_reduced(a.field(), conv);
}
Result<FFElement> conjugate(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  if (!a.field().is_pure_quadratic())
    return Result<FFElement>::make_err(ErrorCode::Unsupported,
                                       "conjugate is only defined for pure quadratics y^2 = f(x)");
  auto neg_b = neg(a.b(), a.field().limits());
  if (!neg_b.ok) return Result<FFElement>::make_err(neg_b.error.code, neg_b.error.message);
  return make_element_reduced(a.field(), {a.a(), neg_b.value});
}
Result<RationalFunction> norm(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<RationalFunction>();
  auto matrix = multiplication_matrix(a);
  if (!matrix.ok)
    return Result<RationalFunction>::make_err(matrix.error.code, matrix.error.message);
  return rf_matrix_determinant(std::move(matrix.value), a.field().limits());
}
Result<FFElement> inv(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  if (a.is_zero())
    return Result<FFElement>::make_err(ErrorCode::DivisionByZero,
                                       "inverse of the zero function-field element");
  auto matrix = multiplication_matrix(a);
  if (!matrix.ok) return Result<FFElement>::make_err(matrix.error.code, matrix.error.message);
  RFVec rhs(a.field().degree(), rf_zero_value());
  if (!rhs.empty()) rhs[0] = rf_one_value();
  auto solved = rf_solve_linear(std::move(matrix.value), std::move(rhs), a.field().limits());
  if (!solved.ok) return Result<FFElement>::make_err(solved.error.code, solved.error.message);
  return make_element_from_normalized(a.field(), std::move(solved.value));
}
Result<FFElement> div(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid()) return invalid_field_result<FFElement>();
  if (!same_field(a.field(), b.field())) return domain_mismatch_result<FFElement>();
  if (b.is_zero())
    return Result<FFElement>::make_err(ErrorCode::DivisionByZero,
                                       "division by the zero function-field element");
  auto inv_b = inv(b);
  if (!inv_b.ok) return inv_b;
  return mul(a, inv_b.value);
}
Result<FFElement> pow(const FFElement& a, std::int64_t exponent) {
  if (exponent < 0 && a.is_zero())
    return Result<FFElement>::make_err(ErrorCode::DivisionByZero,
                                       "zero to a negative power");
  FFElement base = a;
  if (exponent < 0) {
    auto inv_a = inv(a);
    if (!inv_a.ok) return inv_a;
    base = inv_a.value;
  }
  auto one_r = one(a.field());
  if (!one_r.ok) return one_r;
  FFElement result = one_r.value;
  std::uint64_t e = detail::exponent_magnitude(exponent);
  while (e > 0) {
    if (e & 1ull) {
      auto m = mul(result, base);
      if (!m.ok) return m;
      result = m.value;
    }
    e >>= 1;
    if (e > 0) {
      auto sq = mul(base, base);
      if (!sq.ok) return sq;
      base = sq.value;
    }
  }
  return Result<FFElement>::make_ok(std::move(result));
}
Result<bool> is_zero(const FFElement& a) { return Result<bool>::make_ok(a.is_zero()); }

Result<bool> equal_same_field(const FFElement& a, const FFElement& b) {
  if (!a.field().valid() || !b.field().valid())
    return Result<bool>::make_err(ErrorCode::InvalidPolynomial, "invalid function field");
  if (!same_field(a.field(), b.field())) return domain_mismatch_result<bool>();
  if (a.coeffs().size() != b.coeffs().size()) return Result<bool>::make_ok(false);
  for (std::size_t i = 0; i < a.coeffs().size(); ++i)
    if (!rf_equal(a.coeffs()[i], b.coeffs()[i])) return Result<bool>::make_ok(false);
  return Result<bool>::make_ok(true);
}

Result<FFElement> dy_dx(const FunctionField& field) {
  if (!field.valid()) return invalid_field_result<FFElement>();
  const Limits& limits = field.limits();
  const std::uint32_t n = field.degree();
  // dm/dx: coefficients derivative(coeffs[i]) for i < n (coeffs[n] = 1).
  RFVec mx;
  mx.reserve(n);
  for (std::uint32_t i = 0; i < n; ++i) {
    auto d = derivative(field.coeff(i), limits);
    if (!d.ok) return Result<FFElement>::make_err(d.error.code, d.error.message);
    mx.push_back(std::move(d.value));
  }
  auto mx_elem = make_element_from_normalized(field, std::move(mx));
  if (!mx_elem.ok) return mx_elem;
  // dm/dy: coefficient of y^j is (j+1) * coeffs[j+1], j = 0..n-1.
  RFVec my;
  my.reserve(n);
  for (std::uint32_t j = 0; j < n; ++j) {
    auto factor = rational_function_from_rational(Rational{Integer{static_cast<long long>(j + 1)}},
                                                  limits);
    if (!factor.ok) return Result<FFElement>::make_err(factor.error.code, factor.error.message);
    auto scaled = mul(field.coeff(j + 1), factor.value, limits);
    if (!scaled.ok) return Result<FFElement>::make_err(scaled.error.code, scaled.error.message);
    my.push_back(std::move(scaled.value));
  }
  auto my_elem = make_element_from_normalized(field, std::move(my));
  if (!my_elem.ok) return my_elem;
  auto quotient = div(mx_elem.value, my_elem.value);
  if (!quotient.ok) return quotient;
  return neg(quotient.value);
}

Result<FFElement> derivative(const FFElement& a) {
  if (!a.field().valid()) return invalid_field_result<FFElement>();
  const Limits& limits = a.field().limits();
  const std::uint32_t n = a.field().degree();
  RFVec first;
  first.reserve(n);
  for (std::uint32_t i = 0; i < n; ++i) {
    auto d = derivative(a.coeff(i), limits);
    if (!d.ok) return Result<FFElement>::make_err(d.error.code, d.error.message);
    first.push_back(std::move(d.value));
  }
  auto first_elem = make_element_from_normalized(a.field(), std::move(first));
  if (!first_elem.ok) return first_elem;
  // sum_{i>=1} i * a_i * y^{i-1}
  RFVec second(n, rf_zero_value());
  for (std::uint32_t i = 1; i < n; ++i) {
    auto factor = rational_function_from_rational(Rational{Integer{static_cast<long long>(i)}},
                                                  limits);
    if (!factor.ok) return Result<FFElement>::make_err(factor.error.code, factor.error.message);
    auto scaled = mul(a.coeff(i), factor.value, limits);
    if (!scaled.ok) return Result<FFElement>::make_err(scaled.error.code, scaled.error.message);
    second[i - 1] = std::move(scaled.value);
  }
  auto second_elem = make_element_from_normalized(a.field(), std::move(second));
  if (!second_elem.ok) return second_elem;
  auto dy = dy_dx(a.field());
  if (!dy.ok) return dy;
  auto product = mul(second_elem.value, dy.value);
  if (!product.ok) return product;
  return add(first_elem.value, product.value);
}

}  // namespace symmath::algebraic
