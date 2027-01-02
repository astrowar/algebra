// Phase A: exact arithmetic in Q[t]/m for certified-irreducible m.
//
// Irreducibility is PROVED, never assumed: degree 1, degree 2 (discriminant
// square test), degree 3 / rational-root shortcuts, Eisenstein (plain and
// translated), and a complete modular factorization proof (factor mod p,
// Hensel-lift every subset of mod-p factors, Mignotte bound, exact integer
// divisibility test). Exhausting all subsets without a divisor proves
// irreducibility; a divisor proves reducibility.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <variant>

namespace symmath::algebraic {
namespace detail {

// ------------------------------------------------------------- rationals --
Rational r_neg(const Rational& a) {
  return Rational(-a.numerator(), a.denominator());
}
Rational r_add(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}
Rational r_sub(const Rational& a, const Rational& b) { return r_add(a, r_neg(b)); }
Rational r_mul(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
}
std::optional<Rational> r_div(const Rational& a, const Rational& b) {
  if (b.is_zero()) return std::nullopt;
  return Rational(a.numerator() * b.denominator(), a.denominator() * b.numerator());
}
Rational r_abs(const Rational& a) {
  return a.is_negative() ? r_neg(a) : a;
}
int coeff_bit_length(const Rational& a) {
  return a.numerator().bit_length() + a.denominator().bit_length();
}

bool i_is_square(const Integer& a) {
  // Reuse the core's single exact_sqrt implementation (isqrt_floor-based)
  // instead of a local binary search from 1 to a.
  return symmath::exact_sqrt(a).has_value();
}
bool r_is_square(const Rational& a) {
  if (a.is_negative()) return false;
  return i_is_square(a.numerator().abs()) && i_is_square(a.denominator());
}

// ------------------------------------------------------------- QPoly ----
void trim(QPoly& p) {
  while (!p.empty() && p.back().is_zero()) p.pop_back();
}
bool is_zero_poly(const QPoly& p) { return p.empty(); }
int degree_of_poly(const QPoly& p) { return p.empty() ? -1 : static_cast<int>(p.size()) - 1; }
std::uint32_t max_coeff_bits(const QPoly& p) {
  std::uint32_t m = 0;
  for (const Rational& c : p) m = std::max(m, static_cast<std::uint32_t>(coeff_bit_length(c)));
  return m;
}
// Forward-declared: defined before p_divrem below.
static std::pair<ZPoly, Integer> qpoly_to_integer(const QPoly& p);
static QPoly integer_poly_to_qpoly(const ZPoly& ip, const Integer& den);
QPoly p_add(const QPoly& a, const QPoly& b) {
  // Common denominator: one gcd per output coefficient, not one per
  // coefficient pair (r_add used to run a BigInt gcd for every add).
  auto [A, da] = qpoly_to_integer(a);
  auto [B, db] = qpoly_to_integer(b);
  const Integer den = da / gcd(da, db) * db;  // lcm of the denominators
  ZPoly r(std::max(A.size(), B.size()), Integer{0});
  for (std::size_t i = 0; i < A.size(); ++i) r[i] = A[i] * (den / da);
  for (std::size_t i = 0; i < B.size(); ++i) r[i] = r[i] + B[i] * (den / db);
  return integer_poly_to_qpoly(r, den);
}
QPoly p_sub(const QPoly& a, const QPoly& b) { return p_add(a, p_neg(b)); }
QPoly p_neg(const QPoly& a) {
  QPoly r = a;
  for (Rational& c : r) c = r_neg(c);
  return r;
}
QPoly p_scale(const QPoly& a, const Rational& s) {
  if (s.is_zero()) return {};
  QPoly r = a;
  for (Rational& c : r) c = r_mul(c, s);
  trim(r);
  return r;
}
QPoly p_mul(const QPoly& a, const QPoly& b) {
  if (a.empty() || b.empty()) return {};
  // Common-denominator convolution via qpoly_to_integer: no BigInt gcd per
  // inner product; the Rational constructor reduces each output once.
  auto [an, da] = qpoly_to_integer(a);
  auto [bn, db] = qpoly_to_integer(b);
  std::vector<Integer> conv(an.size() + bn.size() - 1, Integer{0});
  for (std::size_t i = 0; i < an.size(); ++i)
    for (std::size_t j = 0; j < bn.size(); ++j)
      conv[i + j] = conv[i + j] + an[i] * bn[j];
  return integer_poly_to_qpoly(conv, da * db);
}
// Clear denominators of a rational poly: returns (integer poly, den) with
// a == integer_poly / den, den > 0 the lcm of the denominators.
static std::pair<ZPoly, Integer> qpoly_to_integer(const QPoly& p) {
  Integer den{1};
  for (const Rational& c : p) {
    const Integer d = c.denominator();
    if (d != Integer{1}) den = den / gcd(den, d) * d;  // ADL gcd of Integer
  }
  ZPoly ip(p.size());
  for (std::size_t i = 0; i < p.size(); ++i)
    ip[i] = p[i].numerator() * (den / p[i].denominator());
  while (!ip.empty() && ip.back().is_zero()) ip.pop_back();
  return {ip, den};
}
static QPoly integer_poly_to_qpoly(const ZPoly& ip, const Integer& den) {
  if (ip.empty() || den.is_zero()) return {};
  QPoly r(ip.size());
  for (std::size_t i = 0; i < ip.size(); ++i) r[i] = Rational{ip[i], den};
  while (!r.empty() && r.back().is_zero()) r.pop_back();
  return r;
}

// Fraction-free (pseudo-)division over Z: with A = da*a, B = db*b and
// lc = leading coefficient of B, iterate R := lc*R - lc(R)*x^k*B. After
// s iterations, lc^s * A = Q*B + R, hence
//   a = (db*Q / (da*lc^s)) * b + R / (da*lc^s).
// Integer arithmetic only: no Rational gcd inside the loop, unlike the
// previous rational long division (the dominant cost in mul/rem).
// Integer form of polynomial division: a = q*b + r with
// q = q_num/q_den, r = r_num/r_den (both reduced only on conversion).
// Callers in hot loops (bezout_s) use this directly instead of the
// QPoly round-trip (perf: p_divrem's integer_poly_to_qpoly was 17.8% of
// the harness, mostly Rational gcds).
DivRemInt p_divrem_int(const QPoly& a, const QPoly& b) {
  QPoly rem = a;
  trim(rem);
  if (rem.empty() || degree_of_poly(rem) < degree_of_poly(b)) {
    auto [ip, d] = qpoly_to_integer(rem);
    return DivRemInt{{}, Integer{1}, std::move(ip), d};
  }
  auto [A, da] = qpoly_to_integer(rem);
  auto [B, db] = qpoly_to_integer(b);
  const Integer lc = B.back();
  ZPoly R = A, Q;
  std::uint32_t s = 0;
  while (!R.empty() && static_cast<int>(R.size()) - 1 >= static_cast<int>(B.size()) - 1) {
    const std::size_t k = R.size() - B.size();
    const Integer coeff = R.back();
    // Invariant lc^s*A = Q*B + R requires scaling the accumulated Q by lc
    // before adding the new term coeff*x^k.
    for (Integer& c : Q) c = c * lc;
    if (Q.size() <= k) Q.resize(k + 1, Integer{0});
    Q[k] = Q[k] + coeff;
    for (Integer& c : R) c = c * lc;
    for (std::size_t j = 0; j < B.size(); ++j) R[k + j] = R[k + j] - coeff * B[j];
    while (!R.empty() && R.back().is_zero()) R.pop_back();
    ++s;
  }
  Integer lcs{1};
  for (std::uint32_t i = 0; i < s; ++i) lcs = lcs * lc;
  // a = (db*Q)/(da*lc^s) * b + R/(da*lc^s).
  for (Integer& c : Q) c = c * db;
  return DivRemInt{std::move(Q), da * lcs, std::move(R), da * lcs};
}
std::pair<QPoly, QPoly> p_divrem(const QPoly& a, const QPoly& b) {
  const auto d = p_divrem_int(a, b);
  return {integer_poly_to_qpoly(d.q_num, d.q_den), integer_poly_to_qpoly(d.r_num, d.r_den)};
}
QPoly p_rem(const QPoly& a, const QPoly& b) { return p_divrem(a, b).second; }

// Product modulo a monic rational modulus, entirely in integers: clear
// denominators, convolve integer numerators, then pseudo-reduce by the
// integer modulus M (lc^s*C = Q*M + R). One Rational gcd per output
// coefficient, no intermediate QPoly at all. Replaces mul's p_mul + p_rem
// (which converted to rationals twice and evaluated the product twice for
// the budget check). The remainder is R / (da*db*lc^s).
QPoly mul_mod(const QPoly& a, const QPoly& b, const QPoly& m) {
  if (a.empty() || b.empty() || m.empty()) return {};
  auto [A, da] = qpoly_to_integer(a);
  auto [B, db] = qpoly_to_integer(b);
  ZPoly C(A.size() + B.size() - 1, Integer{0});
  for (std::size_t i = 0; i < A.size(); ++i)
    for (std::size_t j = 0; j < B.size(); ++j) C[i + j] = C[i + j] + A[i] * B[j];
  auto [M, dm] = qpoly_to_integer(m);
  (void)dm;  // only affects the (discarded) quotient
  const Integer lc = M.back();
  std::uint32_t s = 0;
  while (!C.empty() && C.size() >= M.size()) {
    const std::size_t k = C.size() - M.size();
    const Integer coeff = C.back();
    for (Integer& c : C) c = c * lc;
    for (std::size_t j = 0; j < M.size(); ++j) C[k + j] = C[k + j] - coeff * M[j];
    while (!C.empty() && C.back().is_zero()) C.pop_back();
    ++s;
  }
  Integer lcs{1};
  for (std::uint32_t i = 0; i < s; ++i) lcs = lcs * lc;
  return integer_poly_to_qpoly(C, da * db * lcs);
}
QPoly p_deriv(const QPoly& a) {
  if (a.size() <= 1) return {};
  QPoly r(a.size() - 1);
  for (std::size_t i = 1; i < a.size(); ++i)
    r[i - 1] = r_mul(a[i], Rational{static_cast<long long>(i)});
  trim(r);
  return r;
}
Rational p_eval(const QPoly& a, const Rational& x) {
  Rational acc{};
  for (std::size_t i = a.size(); i-- > 0;) acc = r_add(r_mul(acc, x), a[i]);
  return acc;
}
QPoly p_gcd_monic(const QPoly& a, const QPoly& b) {
  QPoly x = a, y = b;
  trim(x);
  trim(y);
  if (x.empty()) return p_monic(y);
  if (y.empty()) return p_monic(x);
  while (!y.empty()) {
    QPoly r = p_rem(x, y);
    x = y;
    y = r;
  }
  return p_monic(x);
}
QPoly p_squarefree_part(const QPoly& a) {
  if (a.empty()) return {};
  const QPoly d = p_deriv(a);
  if (d.empty()) return p_monic(a);
  const QPoly g = p_gcd_monic(a, d);
  if (g.size() <= 1) return p_monic(a);
  return p_monic(p_divrem(a, g).first);
}
QPoly p_monic(const QPoly& a) {
  if (a.empty()) return {};
  const auto inv = r_div(Rational{1}, a.back());
  if (!inv) return {};
  return p_scale(a, *inv);
}
bool p_is_monic(const QPoly& a) { return !a.empty() && a.back() == Rational{1}; }
std::optional<QPoly> p_exact_quotient(const QPoly& a, const QPoly& b) {
  if (b.empty()) return std::nullopt;
  auto [q, r] = p_divrem(a, b);
  if (!r.empty()) return std::nullopt;
  return q;
}

// ------------------------------------------------------------- ZPoly ----
void trim(ZPoly& p) {
  while (!p.empty() && p.back().is_zero()) p.pop_back();
}
bool is_zero_z(const ZPoly& p) { return p.empty(); }
int degree_of_z(const ZPoly& p) { return p.empty() ? -1 : static_cast<int>(p.size()) - 1; }
Integer z_content(const ZPoly& p) {
  Integer g{0};
  for (const Integer& c : p) g = gcd(g, c.abs());
  return g;
}
bool z_is_primitive(const ZPoly& p) { return z_content(p) == Integer{1}; }

Integer ilcm(const Integer& a, const Integer& b) {
  if (a.is_zero() || b.is_zero()) return Integer{0};
  return (a.abs() * b.abs()) / gcd(a, b);
}

ZPoly z_from_rational(const QPoly& a) {
  if (a.empty()) return {};
  Integer l = Integer{1};
  for (const Rational& c : a) l = ilcm(l, c.denominator());
  ZPoly r(a.size());
  for (std::size_t i = 0; i < a.size(); ++i)
    r[i] = a[i].numerator() * (l / a[i].denominator());
  const Integer cont = z_content(r);
  if (!cont.is_zero() && cont != Integer{1})
    for (Integer& c : r) c = c / cont;
  if (!r.empty() && r.back().is_negative())
    for (Integer& c : r) c = -c;
  trim(r);
  return r;
}
QPoly qpoly_from_integer(const ZPoly& a) {
  if (a.empty()) return {};
  QPoly r(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) r[i] = Rational{a[i]};
  trim(r);
  return r;
}
std::optional<QPoly> z_exact_quotient_int(const ZPoly& a, const ZPoly& b) {
  if (b.empty() || b.back().is_zero()) return std::nullopt;
  // Exact division by a MONIC integer divisor is integer-exact.
  if (b.back() != Integer{1}) return std::nullopt;
  ZPoly rem = a;
  trim(rem);
  if (degree_of_z(rem) < degree_of_z(b)) { if (rem.empty()) return QPoly{}; return std::nullopt; }
  ZPoly quo(static_cast<std::size_t>(degree_of_z(rem) - degree_of_z(b)) + 1);
  while (!rem.empty() && degree_of_z(rem) >= degree_of_z(b)) {
    const std::size_t k = static_cast<std::size_t>(degree_of_z(rem) - degree_of_z(b));
    const Integer factor = rem.back();  // divisor monic
    quo[k] = factor;
    for (std::size_t j = 0; j < b.size(); ++j) rem[k + j] = rem[k + j] - factor * b[j];
    trim(rem);
  }
  if (!rem.empty()) return std::nullopt;
  trim(quo);
  QPoly out(quo.size());
  for (std::size_t i = 0; i < quo.size(); ++i) out[i] = Rational{quo[i]};
  trim(out);
  return out;
}

// Squarefree decomposition over Q (Yun's descent). One pass suffices:
// w = f/gcd(f,f') is the squarefree kernel; repeatedly taking
// y = gcd(w, g), z = w/y extracts the factors of multiplicity m, then
// descending w <- y, g <- g/y moves to the next multiplicity.  The
// descent ends with w = 1 and every factor recorded exactly once.
std::vector<std::pair<QPoly, std::uint32_t>> squarefree_decomp(const QPoly& p) {
  std::vector<std::pair<QPoly, std::uint32_t>> out;
  QPoly f = p;
  trim(f);
  if (f.empty() || degree_of_poly(f) < 1) return out;
  const QPoly d = p_deriv(f);
  const QPoly g0 = d.empty() ? QPoly{} : p_gcd_monic(f, d);
  QPoly w = g0.empty() ? f : p_divrem(f, g0).first;
  QPoly g = g0;
  std::uint32_t m = 1;
  while (!w.empty() && degree_of_poly(w) >= 1) {
    const QPoly y = g.empty() ? QPoly{} : p_gcd_monic(w, g);
    QPoly z = y.empty() ? w : p_divrem(w, y).first;
    if (!z.empty() && degree_of_poly(z) >= 1) out.emplace_back(p_monic(z), m);
    ++m;
    w = y;
    if (!g.empty()) {
      const auto qg = p_exact_quotient(g, y);
      g = qg ? *qg : QPoly{};
    }
  }
  return out;
}

// ---------------------------------------------------------- Eisenstein --
namespace {
bool is_prime_small(int v) {
  if (v < 2) return false;
  for (int d = 2; d * d <= v; ++d)
    if (v % d == 0) return false;
  return true;
}
ZPoly shift_zpoly(const ZPoly& f, long long s) {
  // f(t + s)
  ZPoly r(f.size());
  for (std::size_t i = 0; i < f.size(); ++i) {
    // expand c * (t+s)^i
    ZPoly term(1, Integer{1});
    for (int k = 0; k < static_cast<int>(i); ++k) {
      ZPoly next(term.size() + 1);
      for (std::size_t j = 0; j < term.size(); ++j) {
        next[j] = next[j] + term[j] * Integer{s};
        next[j + 1] = next[j + 1] + term[j];
      }
      term = next;
    }
    for (std::size_t j = 0; j < term.size() && j < r.size(); ++j)
      r[j] = r[j] + f[i] * term[j];
  }
  trim(r);
  return r;
}
bool eisenstein_on(const ZPoly& f) {
  if (f.size() < 2 || f.back().is_zero()) return false;
  for (int p = 2; p <= 50; ++p) {
    if (!is_prime_small(p)) continue;
    bool all_div = true;
    for (std::size_t i = 0; i + 1 < f.size(); ++i)
      if (!(f[i] % Integer{p}).is_zero()) all_div = false;
    if (!all_div) continue;
    if ((f[0] % Integer{static_cast<long long>(p) * p}).is_zero()) continue;
    return true;
  }
  return false;
}
}  // namespace

bool eisenstein_proves_irreducible(const ZPoly& primitive, const Limits& limits) {
  if (!limits.use_eisenstein) return false;
  if (eisenstein_on(primitive)) return true;
  if (limits.use_translation) {
    for (long long s : {-2LL, -1LL, 1LL, 2LL})
      if (eisenstein_on(shift_zpoly(primitive, s))) return true;
  }
  return false;
}

// -------------------------------------------------- finite field polys --
// Defined below, in detail scope; declared here so the ff_* helpers (in an
// anonymous namespace inside detail) use O(log p) extended Euclid instead
// of a linear scan up to p (~2^31 iterations per call).
std::uint32_t mod_inv_u32(std::uint64_t a, std::uint32_t p);
namespace {
using FPoly = std::vector<std::uint32_t>;  // ascending, mod p, trimmed

void ff_trim(FPoly& p) {
  while (!p.empty() && p.back() == 0) p.pop_back();
}
int ff_deg(const FPoly& p) { return p.empty() ? -1 : static_cast<int>(p.size()) - 1; }
std::uint32_t ff_mod(std::int64_t v, std::uint32_t p) {
  std::int64_t r = v % static_cast<std::int64_t>(p);
  return static_cast<std::uint32_t>(r < 0 ? r + p : r);
}
FPoly ff_add(const FPoly& a, const FPoly& b, std::uint32_t p) {
  FPoly r(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < r.size(); ++i)
    r[i] = ff_mod(static_cast<std::int64_t>(i < a.size() ? a[i] : 0) +
                      static_cast<std::int64_t>(i < b.size() ? b[i] : 0),
                  p);
  ff_trim(r);
  return r;
}
FPoly ff_sub(const FPoly& a, const FPoly& b, std::uint32_t p) {
  FPoly r(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < r.size(); ++i)
    r[i] = ff_mod(static_cast<std::int64_t>(i < a.size() ? a[i] : 0) -
                      static_cast<std::int64_t>(i < b.size() ? b[i] : 0),
                  p);
  ff_trim(r);
  return r;
}
FPoly ff_mul(const FPoly& a, const FPoly& b, std::uint32_t p) {
  if (a.empty() || b.empty()) return {};
  FPoly r(a.size() + b.size() - 1, 0);
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      r[i + j] = ff_mod(static_cast<std::int64_t>(r[i + j]) +
                            static_cast<std::int64_t>(a[i]) * b[j],
                        p);
  ff_trim(r);
  return r;
}
std::pair<FPoly, FPoly> ff_divrem(const FPoly& a, const FPoly& b, std::uint32_t p) {
  FPoly rem = a;
  ff_trim(rem);
  if (rem.empty() || ff_deg(rem) < ff_deg(b)) return {{}, rem};
  // inverse of leading coefficient mod p (prime): extended Euclid, O(log p).
  const std::uint32_t inv = mod_inv_u32(b.back(), p);
  FPoly quo(static_cast<std::size_t>(ff_deg(rem) - ff_deg(b)) + 1);
  while (!rem.empty() && ff_deg(rem) >= ff_deg(b)) {
    const std::size_t k = static_cast<std::size_t>(ff_deg(rem) - ff_deg(b));
    const std::uint32_t coef = ff_mod(static_cast<std::int64_t>(rem.back()) * inv, p);
    quo[k] = coef;
    for (std::size_t j = 0; j < b.size(); ++j)
      rem[k + j] = ff_mod(static_cast<std::int64_t>(rem[k + j]) -
                              static_cast<std::int64_t>(coef) * b[j],
                          p);
    ff_trim(rem);
  }
  ff_trim(quo);
  return {quo, rem};
}
FPoly ff_mod_poly(const FPoly& a, const FPoly& b, std::uint32_t p) {
  return ff_divrem(a, b, p).second;
}
FPoly ff_monic(const FPoly& a, std::uint32_t p) {
  if (a.empty()) return {};
  const std::uint32_t inv = mod_inv_u32(a.back(), p);
  FPoly r = a;
  for (auto& c : r) c = ff_mod(static_cast<std::int64_t>(c) * inv, p);
  return r;
}
FPoly ff_powmod(const FPoly& base, const Integer& exp, const FPoly& mod,
                std::uint32_t p) {
  FPoly result{1};
  FPoly b = ff_mod_poly(base, mod, p);
  Integer e = exp;
  while (!e.is_zero()) {
    if ((e % Integer{2}) != Integer{0}) result = ff_mod_poly(ff_mul(result, b, p), mod, p);
    e = e / Integer{2};
    if (!e.is_zero()) b = ff_mod_poly(ff_mul(b, b, p), mod, p);
  }
  return result;
}
FPoly ff_gcd(const FPoly& a, const FPoly& b, std::uint32_t p) {
  FPoly x = a, y = b;
  ff_trim(x);
  ff_trim(y);
  if (x.empty()) return ff_monic(y, p);
  if (y.empty()) return ff_monic(x, p);
  while (!y.empty()) {
    FPoly r = ff_divrem(x, y, p).second;
    x = y;
    y = r;
  }
  return ff_monic(x, p);
}
FPoly ff_deriv(const FPoly& a, std::uint32_t p) {
  if (a.size() <= 1) return {};
  FPoly r(a.size() - 1);
  for (std::size_t i = 1; i < a.size(); ++i)
    r[i - 1] = ff_mod(static_cast<std::int64_t>(a[i]) * static_cast<std::int64_t>(i), p);
  ff_trim(r);
  return r;
}
std::uint64_t splitmix64(std::uint64_t& state) {
  std::uint64_t z = (state += 0x9e3779b97f4a7c15ull);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}

FPoly ff_random(std::uint32_t p, int deg_hi, std::uint64_t& rng) {
  if (deg_hi <= 0) return {static_cast<std::uint32_t>(1 + splitmix64(rng) % p)};
  // deg_hi is the maximum allowed degree: coefficients 0..deg_hi.
  FPoly r(static_cast<std::size_t>(deg_hi) + 1);
  for (auto& c : r) c = static_cast<std::uint32_t>(splitmix64(rng) % p);
  ff_trim(r);
  if (r.empty()) r = {1};
  return r;
}

// Split a product of equal-degree-d irreducibles into irreducibles.
// Returns false when the random splitting budget is exhausted: the caller
// must treat the factorization as FAILED (not as irreducible). Returning
// the unsplit block as one factor made factor_with_prime claim a reducible
// polynomial irreducible over Q (found by the 500-case corpus, degrees
// 13-15).
/**
 * @details Divide um produto de irredutíveis de grau `d` em Fp por
 *        seleção aleatória determinística. Devolve `false` ao esgotar o
 *        orçamento de tentativas: o chamador deve tratar como falha da
 *        prova, nunca como irredutibilidade.
 */
bool ff_split_equal_degree(FPoly f, int d, std::uint32_t p, std::uint64_t& rng,
                           std::vector<FPoly>& out) {
  if (ff_deg(f) == d) {
    out.push_back(ff_monic(f, p));
    return true;
  }
  for (int attempt = 0; attempt < 200 && ff_deg(f) > d; ++attempt) {
    const FPoly a = ff_random(p, ff_deg(f) - 1, rng);
    FPoly g;
    if (p == 2) {
      // Trace: b = a + a^2 + a^4 + ... + a^{2^{d-1}} (mod f)
      FPoly b = a;
      FPoly cur = a;
      for (int i = 1; i < d; ++i) {
        cur = ff_mod_poly(ff_mul(cur, cur, p), f, p);
        b = ff_add(b, cur, p);
      }
      g = ff_gcd(f, b, p);
    } else {
      const Integer exp = (Integer{p}.pow(static_cast<unsigned>(d)) - Integer{1}) /
                          Integer{2};
      const FPoly pw = ff_powmod(a, exp, f, p);
      const FPoly minus_one = ff_sub(pw, FPoly{1}, p);
      g = ff_gcd(f, minus_one, p);
      if (ff_deg(g) == 0) {
        const FPoly plus_one = ff_add(pw, FPoly{1}, p);
        g = ff_gcd(f, plus_one, p);
      }
    }
    if (ff_deg(g) > 0 && ff_deg(g) < ff_deg(f)) {
      const FPoly other = ff_divrem(f, g, p).first;
      return ff_split_equal_degree(g, d, p, rng, out) &&
             ff_split_equal_degree(other, d, p, rng, out);
    }
  }
  return false;  // budget exhausted: caller must not claim irreducibility
}

/**
 * @details Fatoração completa em Fp por fatoração de graus distintos
 *        (DDF) + divisão de graus iguais. Devolve `{}` quando a divisão de
 *        graus iguais falha (fatoração incompleta).
 */
std::vector<FPoly> ff_factorize(const FPoly& f, std::uint32_t p) {
  // Distinct-degree factorization.
  std::vector<FPoly> out;
  FPoly rem = ff_monic(f, p);
  FPoly h{0, 1};  // x
  int d = 1;
  std::uint64_t rng = 0x1234567ull ^ (static_cast<std::uint64_t>(p) << 32) ^
                     static_cast<std::uint64_t>(rem.size() * 2654435761u) +
                     (rem.empty() ? 0 : rem.back());
  while (ff_deg(rem) > 0) {
    h = ff_powmod(h, Integer{static_cast<long long>(p)}, rem, p);
    const FPoly hm = ff_sub(h, FPoly{0, 1}, p);
    const FPoly g = ff_gcd(rem, hm, p);
    if (ff_deg(g) > 0) {
      if (ff_deg(g) == d) {
        out.push_back(ff_monic(g, p));
      } else if (!ff_split_equal_degree(g, d, p, rng, out)) {
        return {};  // splitting failed: factorization incomplete
      }
      rem = ff_divrem(rem, g, p).first;
    }
    ++d;
    if (d > ff_deg(rem) + 1) break;
  }
  return out;
}

FPoly reduce_z_mod_p(const ZPoly& f, std::uint32_t p) {
  FPoly r(f.size());
  for (std::size_t i = 0; i < f.size(); ++i) {
    // Integer mod p via repeated % on long long chunks is unsafe for big
    // ints; use Integer % p then sign adjust.
    Integer m = f[i] % Integer{static_cast<long long>(p)};
    if (m.is_negative()) m = m + Integer{static_cast<long long>(p)};
    r[i] = static_cast<std::uint32_t>(m.to_long_long());
  }
  ff_trim(r);
  return r;
}

// Solve k*a + h*b = R (mod p), deg a < deg h, deg b < deg k, by linear algebra.
/**
 * @details Resolve `k*a + h*b = R (mod p)` com `deg a < deg h` e
 *        `deg b <= deg k`, por Gauss-Jordan com variáveis livres valendo 0.
 *        Devolve `false` se o sistema for inconsistente.
 */
bool hensel_solve(const FPoly& h, const FPoly& k, const FPoly& rpoly,
                  std::uint32_t p, FPoly& a_out, FPoly& b_out) {
  const int dh = ff_deg(h), dk = ff_deg(k);
  const int n = dh + dk;  // equations are coefficients 0..n (n+1 rows)
  if (n <= 0) return false;
  // Columns: a_0..a_{dh-1} (deg a < dh: h stays monic) and
  // b_0..b_{dk} (deg b <= dk: k's leading coefficient may evolve so the
  // product's leading coefficient can match lead(f) at higher precision).
  std::vector<std::vector<std::uint32_t>> mat(
      static_cast<std::size_t>(n) + 1,
      std::vector<std::uint32_t>(static_cast<std::size_t>(n) + 2, 0));
  auto ff_add_scalar = [](std::uint32_t a, std::uint32_t b, std::uint32_t p) {
    return ff_add(FPoly{a}, FPoly{b}, p)[0];
  };
  for (int i = 0; i < dh; ++i)
    for (std::size_t j = 0; j < k.size(); ++j)
      mat[i + static_cast<int>(j)][i] =
          ff_add_scalar(mat[i + static_cast<int>(j)][i], k[j], p);
  for (int j = 0; j <= dk; ++j)
    for (std::size_t i2 = 0; i2 < h.size(); ++i2)
      mat[j + static_cast<int>(i2)][dh + j] =
          ff_add_scalar(mat[j + static_cast<int>(i2)][dh + j], h[i2], p);
  for (int i = 0; i <= n && i < static_cast<int>(rpoly.size()); ++i)
    mat[i][n + 1] = rpoly[i];
  // Gauss-Jordan mod p, with free variables (columns without a pivot)
  // set to 0. Newton systems are sometimes singular but consistent
  // (e.g. both factors even); any solution lifts correctly.
  std::vector<int> pivot_row(static_cast<std::size_t>(n) + 1, -1);
  int row = 0;
  for (int col = 0; col <= n && row <= n; ++col) {
    int piv = -1;
    for (int rr = row; rr <= n; ++rr)
      if (mat[rr][col] != 0) { piv = rr; break; }
    if (piv < 0) continue;  // free variable
    std::swap(mat[piv], mat[row]);
    const std::uint32_t inv = mod_inv_u32(mat[row][col], p);
    for (int j = col; j <= n + 1; ++j) mat[row][j] = ff_mod(static_cast<std::int64_t>(mat[row][j]) * inv, p);
    for (int rr = 0; rr <= n; ++rr) {
      if (rr == row || mat[rr][col] == 0) continue;
      const std::uint32_t factor = mat[rr][col];
      for (int j = col; j <= n + 1; ++j)
        mat[rr][j] = ff_mod(static_cast<std::int64_t>(mat[rr][j]) -
                                static_cast<std::int64_t>(factor) * mat[row][j],
                            p);
    }
    pivot_row[static_cast<std::size_t>(col)] = row;
    ++row;
  }
  // Consistency: a zero-coefficient row with nonzero RHS has no solution.
  for (int rr = 0; rr <= n; ++rr) {
    bool all_zero = true;
    for (int cc = 0; cc <= n; ++cc)
      if (mat[rr][cc] != 0) all_zero = false;
    if (all_zero && mat[rr][n + 1] != 0) return false;
  }
  std::vector<std::uint32_t> sol(static_cast<std::size_t>(n) + 1, 0);
  for (int cc = 0; cc <= n; ++cc)
    if (pivot_row[static_cast<std::size_t>(cc)] >= 0)
      sol[static_cast<std::size_t>(cc)] = mat[pivot_row[static_cast<std::size_t>(cc)]][n + 1];
  a_out.assign(sol.begin(), sol.begin() + dh);
  b_out.assign(sol.begin() + dh, sol.end());
  return true;
}

using ZIntPoly = std::vector<Integer>;

ZIntPoly ip_mul(const ZIntPoly& a, const ZIntPoly& b) {
  if (a.empty() || b.empty()) return {};
  ZIntPoly r(a.size() + b.size() - 1, Integer{0});
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j) r[i + j] = r[i + j] + a[i] * b[j];
  while (!r.empty() && r.back().is_zero()) r.pop_back();
  return r;
}

// Lift combined factor h (mod p) with cofactor k to an integer divisor of f.
// Returns the recovered integer factor (monic) if it divides f exactly.
/**
 * @details Levanta um fator de `f` módulo p (par `h0`, `k0`) para um
 *        divisor inteiro de `f` por Newton linear até `pe > 2*bound` de
 *        Mignotte, verificando a divisão exata no fim. Devolve `nullopt`
 *        quando o levantamento não produz divisor exato.
 */
std::optional<ZPoly> hensel_lift_factor(const ZPoly& f, const FPoly& h0,
                                        const FPoly& k0, std::uint32_t p) {
  const int d = ff_deg(h0);
  const int n = degree_of_z(f);
  if (d <= 0) return std::nullopt;
  // Mignotte bound for a degree-d factor: 2^d * (n+1) * max|coeff|.
  Integer maxabs{0};
  for (const Integer& c : f) maxabs = std::max(maxabs, c.abs());
  // Mignotte bound: |coeff of a degree-d factor| <= 2^d * (n+1) * max|f_i|.
  // (Was Integer{1}.pow(d) == 1: the lift stopped at pe <= 2*bound with an
  // under-estimated bound, centered wrongly, and every lift was rejected.)
  const Integer bound = Integer{2}.pow(static_cast<unsigned>(d)) * Integer{n + 1} * maxabs;
  const Integer need = Integer{2} * bound;
  // h, k as integer representatives modulo p^e.
  ZIntPoly h(h0.size()), k(k0.size());
  for (std::size_t i = 0; i < h0.size(); ++i) h[i] = Integer{static_cast<long long>(h0[i])};
  for (std::size_t i = 0; i < k0.size(); ++i) k[i] = Integer{static_cast<long long>(k0[i])};
  Integer pe{1};  // p^e, current precision
  // Linear lifting (pe *= p per iteration): reaching pe > 2*Mignotte bound
  // needs log_p(2*bound) iterations - up to ~200 for the huge coefficients
  // of monic transforms. The previous cap of 64 stopped far too early and
  // every lift was rejected (both true factors and non-factors).
  for (int iter = 0; iter < 512; ++iter) {
    if (pe > need) break;
    const Integer pe1 = pe * Integer{static_cast<long long>(p)};
    // f mod p^{e+1}, h*k mod p^{e+1}, residual / p^e mod p.
    auto mod_int = [](const Integer& v, const Integer& m) {
      Integer r = v % m;
      if (r.is_negative()) r = r + m;
      return r;
    };
    ZIntPoly fmod(f.size());
    for (std::size_t i = 0; i < f.size(); ++i) fmod[i] = mod_int(f[i], pe1);
    ZIntPoly hk = ip_mul(h, k);
    if (hk.size() < fmod.size()) hk.resize(fmod.size(), Integer{0});
    FPoly rpoly;
    for (std::size_t i = 0; i < fmod.size(); ++i) {
      const Integer diff = fmod[i] - mod_int(hk[i], pe1);
      const Integer quot = diff / pe;  // exact: congruence mod pe
      Integer qmod = quot % Integer{static_cast<long long>(p)};
      if (qmod.is_negative()) qmod = qmod + Integer{static_cast<long long>(p)};
      rpoly.push_back(static_cast<std::uint32_t>(qmod.to_long_long()));
    }
    ff_trim(rpoly);
    FPoly hmod(h.size()), kmod(k.size());
    for (std::size_t i = 0; i < h.size(); ++i)
      hmod[i] = static_cast<std::uint32_t>(mod_int(h[i], Integer{static_cast<long long>(p)}).to_long_long());
    for (std::size_t i = 0; i < k.size(); ++i)
      kmod[i] = static_cast<std::uint32_t>(mod_int(k[i], Integer{static_cast<long long>(p)}).to_long_long());
    ff_trim(hmod);
    ff_trim(kmod);
    FPoly a_out, b_out;
    if (!hensel_solve(hmod, kmod, rpoly, p, a_out, b_out)) return std::nullopt;
    if (h.size() < a_out.size()) h.resize(a_out.size(), Integer{0});
    if (k.size() < b_out.size()) k.resize(b_out.size(), Integer{0});
    for (std::size_t i = 0; i < a_out.size(); ++i)
      h[i] = mod_int(h[i] + pe * Integer{static_cast<long long>(a_out[i])}, pe1);
    for (std::size_t i = 0; i < b_out.size(); ++i)
      k[i] = mod_int(k[i] + pe * Integer{static_cast<long long>(b_out[i])}, pe1);
    pe = pe1;
  }
  // Center coefficients: representative in (-pe/2, pe/2].
  ZPoly recovered(h.size());
  for (std::size_t i = 0; i < h.size(); ++i) {
    Integer c = h[i];
    if (Integer{2} * c > pe) c = c - pe;
    recovered[i] = c;
  }
  trim(recovered);
  // Verify the lift actually divides f: the Mignotte bound argument says
  // it must when the iteration converged, but checking keeps the proof
  // honest (a wrong lift must fail, not be claimed as a factor).
  if (degree_of_z(recovered) != d) return std::nullopt;
  if (!z_exact_quotient_int(f, recovered)) return std::nullopt;
  return recovered;
}

/**
 * @details Fatoração recursiva sobre Q tentando os primos da lista
 *        (`factor_with_prime`) e recursando nos fatores levantados. Devolve
 *        `nullopt` quando nenhum primo produz prova dentro do orçamento.
 */
std::optional<std::vector<ZPoly>> factor_rec(const ZPoly& f, const Limits& limits,
                                             WorkGuard* guard, std::uint64_t& subsets_used);
/**
 * @details Prova de fatoração com um primo `p`: fatora mod p e tenta
 *        levantar cada subconjunto de fatores (grau <= n/2) para um divisor
 *        inteiro. `facs.size() == 1` (irredutível mod p) prova
 *        irredutibilidade sobre Q; esgotar os subconjuntos sem lift também
 *        prova irredutibilidade (busca exaustiva com lifts certificados).
 */
std::optional<std::vector<ZPoly>> factor_with_prime(const ZPoly& f, std::uint32_t p,
                                                    const Limits& limits,
                                                    WorkGuard* guard, std::uint64_t& subsets_used) {
  const FPoly fm = reduce_z_mod_p(f, p);
  if (fm.empty() || fm.back() == 0) return std::nullopt;
  if (ff_deg(fm) != degree_of_z(f)) return std::nullopt;  // p divides leading coeff
  const FPoly d = ff_deriv(fm, p);
  if (d.empty()) return std::nullopt;  // char-p power: repeated factors mod p
  if (ff_deg(ff_gcd(fm, d, p)) > 0) return std::nullopt;  // repeated mod p
  std::vector<FPoly> facs = ff_factorize(fm, p);
  if (facs.empty() || facs.size() > 12) return std::nullopt;
  if (facs.size() == 1) return std::vector<ZPoly>{f};
  const int n = degree_of_z(f);
  // Enumerate subsets by increasing degree <= n/2.
  std::vector<std::vector<int>> subsets;
  const int m = static_cast<int>(facs.size());
  for (int mask = 1; mask < (1 << m); ++mask) {
    int deg = 0;
    std::vector<int> idx;
    for (int i = 0; i < m; ++i)
      if (mask & (1 << i)) {
        deg += ff_deg(facs[i]);
        idx.push_back(i);
      }
    if (deg >= 1 && deg <= n / 2) subsets.push_back(std::move(idx));
  }
  std::sort(subsets.begin(), subsets.end(), [&](const std::vector<int>& a,
                                                const std::vector<int>& b) {
    int da = 0, db = 0;
    for (int i : a) da += ff_deg(facs[i]);
    for (int i : b) db += ff_deg(facs[i]);
    return da < db;
  });
  for (const std::vector<int>& idx : subsets) {
    if (++subsets_used > limits.max_factor_subsets) return std::nullopt;
    if (guard && !guard->spend(8)) return std::nullopt;
    FPoly h{1}, k{1};
    std::vector<bool> in(idx.size(), false);
    for (int i = 0; i < m; ++i) {
      const bool take = std::find(idx.begin(), idx.end(), i) != idx.end();
      if (take) {
        h = ff_mul(h, facs[i], p);
      } else {
        k = ff_mul(k, facs[i], p);
      }
    }
    // ff_factorize returns monic factors (they multiply to f/lead mod p).
    // Scale the cofactor by lead(fm) so that h*k == f (mod p) exactly;
    // Hensel then lifts an integer factor of f itself.
    FPoly k_scaled = k;
    for (auto& cc : k_scaled) cc = ff_mod(static_cast<std::int64_t>(cc) * fm.back(), p);
    const auto lifted = hensel_lift_factor(f, ff_monic(h, p), k_scaled, p);
    if (!lifted) continue;
    const auto quot = z_exact_quotient_int(f, *lifted);
    if (!quot) continue;
    const ZPoly quot_z = z_from_rational(*quot);
    auto left = factor_rec(*lifted, limits, guard, subsets_used);
    if (!left) return std::nullopt;  // divisor found but proof incomplete: not irreducible
    auto right = factor_rec(quot_z, limits, guard, subsets_used);
    if (!right) return std::nullopt;  // divisor found but proof incomplete: not irreducible
    std::vector<ZPoly> out = std::move(*left);
    out.insert(out.end(), right->begin(), right->end());
    return out;
  }
  // Exhaustive certified subset search with pe > 2*Mignotte bound and
  // exact-division verification: no integer factor exists, so f is
  // irreducible over Q (the only sound "irreducible" exits are this one
  // and facs.size()==1 above).
  return std::vector<ZPoly>{f};
}

std::optional<std::vector<ZPoly>> factor_rec(const ZPoly& f, const Limits& limits,
                                             WorkGuard* guard, std::uint64_t& subsets_used) {
  const int deg = degree_of_z(f);
  if (deg <= 1) return std::vector<ZPoly>{f};
  static constexpr std::uint32_t kPrimes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29,
                                              31, 37, 41, 43, 47};
  const int np = std::min<std::size_t>(limits.max_modular_primes, 15);
  for (int pi = 0; pi < np; ++pi) {
    const std::uint32_t p = kPrimes[pi];
    if (!(f.back() % Integer{static_cast<long long>(p)}).is_zero()) {
      auto r = factor_with_prime(f, p, limits, guard, subsets_used);
      if (r) return r;
    }
  }
  return std::nullopt;
}

}  // namespace

// Monic transform: F(t) = L^{n-1} * f(t/L) where L = lead(f). F is a monic
// integer polynomial, and f is irreducible over Q iff F is. Monic Hensel
// lifting is sound only for monic inputs (every factor is monic), so all
// subset-search proof work is done on F.
/**
 * @details Transformada mônica `F(t) = L^(n-1) * f(t/L)` (L = líder de
 *        `f`): `f` irredutível sobre Q se e somente se `F` é. O lifting de
 *        Hensel é correto apenas para entradas mônicas, por isso toda a
 *        prova de subconjuntos roda sobre `F`.
 */
ZPoly monic_transform(const ZPoly& f) {
  const int n = degree_of_z(f);
  if (n <= 0) return f;
  const Integer L = f.back();
  ZPoly F(f.size());
  // Coefficient of t^i is a_i * L^{n-1-i}; for i = n this is a_n / L = 1.
  for (int i = 0; i < n; ++i)
    F[static_cast<std::size_t>(i)] = f[static_cast<std::size_t>(i)] * L.pow(static_cast<unsigned>(n - 1 - i));
  F[static_cast<std::size_t>(n)] = Integer{1};
  return F;
}

// All divisors of n (including 1 and n), by trial division up to a budget.
std::vector<Integer> integer_divisors(const Integer& n) {
  std::vector<Integer> divisors{Integer{1}};
  if (n == Integer{1}) return divisors;
  divisors.push_back(n);
  const Integer limit = Integer{1}.pow(22);
  for (Integer d{2}; d * d <= n && d <= limit; d = d + Integer{1}) {
    if ((n % d).is_zero()) {
      divisors.push_back(d);
      const Integer other = n / d;
      if (other != d) divisors.push_back(other);
    }
  }
  return divisors;
}

// Given a monic factor G of the monic transform F of f (lead L, deg m),
// recover an integer factor g of f: g(t) = (b / L^m) * G(L t) for the
// leading coefficient b of g, which divides L. Returns the factor with
// minimal positive scaling that divides f exactly, if found within budget.
/**
 * @details Recupera um fator inteiro `g` de `f` a partir de um fator
 *        mônico `G` da transformada `F`: `g(t) = (b/L^m) * G(L*t)`, testando
 *        os escalares `b` que dividem o líder de `f` (com verificação de
 *        divisão exata).
 */
std::optional<ZPoly> back_transform(const ZPoly& f, const ZPoly& G) {
  const int m = degree_of_z(G);
  const Integer L = f.back();
  if (m <= 0 || G.back() != Integer{1}) return std::nullopt;
  // r(t) = G(L t) / L^m in Q[t]; g = b * r for b | L.
  const Integer Lm = L.pow(static_cast<unsigned>(m));
  QPoly rr(G.size());
  for (int j = 0; j <= m; ++j) {
    const Integer coeff = G[static_cast<std::size_t>(j)] * L.pow(static_cast<unsigned>(j));
    rr[static_cast<std::size_t>(j)] = Rational{coeff, Lm};
  }
  // Minimal positive integer s clearing all denominators of rr.
  Integer s{1};
  for (const Rational& c : rr) {
    const Integer den = c.denominator();
    if (den != Integer{1}) s = s * den / gcd(s, den);
  }
  const auto try_b = [&](const Integer& b) -> std::optional<ZPoly> {
    QPoly gq(rr.size());
    for (std::size_t j = 0; j < rr.size(); ++j) gq[j] = r_mul(rr[j], Rational{b});
    ZPoly g;
    for (const Rational& c : gq) {
      if (c.denominator() != Integer{1}) return std::nullopt;
      g.push_back(c.numerator());
    }
    trim(g);
    if (degree_of_z(g) != m || g.empty()) return std::nullopt;
    // Exact-division check over Q with integer quotient (g need not be monic).
    QPoly qa = qpoly_from_integer(f);
    QPoly qb = qpoly_from_integer(g);
    auto [q, r] = p_divrem(qa, qb);
    if (!r.empty()) return std::nullopt;
    for (const Rational& c : q)
      if (c.denominator() != Integer{1}) return std::nullopt;
    return g;
  };
  // Fast paths: minimal scaling and full lead.
  if (auto v = try_b(s)) return v;
  if (auto v = try_b(L.abs())) return v;
  if (auto v = try_b(-L.abs())) return v;
  // Enumerate divisors of |L|/s by trial division (budgeted).
  const Integer rem = L.abs() / s;
  if (rem == Integer{1}) return std::nullopt;
  const std::vector<Integer> divisors = integer_divisors(rem);
  for (const Integer& dv : divisors) {
    if (auto v = try_b(s * dv)) return v;
    if (auto v = try_b(-s * dv)) return v;
  }
  return std::nullopt;
}

/**
 * @details Fatoração completa de um primitivo square-free sobre Q:
 *        direto quando mônico; via transformada mônica caso contrário, com
 *        `back_transform` para os fatores. Devolve os fatores mônicos
 *        irredutíveis, ou `nullopt` se a prova falhar.
 */
std::optional<std::vector<ZPoly>> factor_squarefree_int(const ZPoly& primitive,
                                                        const Limits& limits,
                                                        WorkGuard* guard) {
  if (degree_of_z(primitive) <= 1) return std::vector<ZPoly>{primitive};
  if (!limits.use_modular_factorization) return std::nullopt;
  WorkGuard local;
  if (!guard) guard = &local;
  std::uint64_t subsets = 0;
  if (primitive.back() == Integer{1}) return factor_rec(primitive, limits, guard, subsets);
  const ZPoly F = monic_transform(primitive);
  const auto facsF = factor_rec(F, limits, guard, subsets);
  if (!facsF) return std::nullopt;
  if (facsF->size() == 1) return std::vector<ZPoly>{primitive};  // F irreducible => f irreducible
  std::vector<ZPoly> out;
  for (const ZPoly& G : *facsF) {
    auto g = back_transform(primitive, G);
    if (!g) return std::nullopt;
    out.push_back(std::move(*g));
  }
  return out;
}

// Multiplicative inverse of a (mod p) via extended Euclid; 0 if none.
std::uint32_t mod_inv_u32(std::uint64_t a, std::uint32_t p) {
  std::int64_t r0 = static_cast<std::int64_t>(p), r1 = static_cast<std::int64_t>(a % p);
  std::int64_t t0 = 0, t1 = 1;
  while (r1 != 0) {
    const std::int64_t q = r0 / r1;
    const std::int64_t r2 = r0 - q * r1;
    const std::int64_t t2 = t0 - q * t1;
    r0 = r1;
    r1 = r2;
    t0 = t1;
    t1 = t2;
  }
  if (r0 != 1) return 0;
  if (t0 < 0) t0 += static_cast<std::int64_t>(p);
  return static_cast<std::uint32_t>(t0);
}

// Reduce a rational poly mod p; nullopt if some denominator is 0 mod p.
/**
 * @details Reduz um polinômio racional módulo p (inversos de
 *        denominadores por Euclides). Devolve `nullopt` se algum
 *        denominador for `0 mod p`.
 */
std::optional<FPoly> reduce_q_mod_p(const QPoly& a, std::uint32_t p) {
  FPoly r(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    const Integer num = a[i].numerator();
    const Integer den = a[i].denominator();
    Integer dm_int = den % Integer{static_cast<long long>(p)};
    if (dm_int.is_negative()) dm_int = dm_int + Integer{static_cast<long long>(p)};
    const std::int64_t dm = dm_int.to_long_long();
    if (dm == 0) return std::nullopt;
    const std::uint32_t invd = mod_inv_u32(static_cast<std::uint64_t>(dm), p);
    Integer nm_int = num % Integer{static_cast<long long>(p)};
    if (nm_int.is_negative()) nm_int = nm_int + Integer{static_cast<long long>(p)};
    r[i] = ff_mod(nm_int.to_long_long() * static_cast<std::int64_t>(invd), p);
  }
  ff_trim(r);
  return r;
}

// (The former CRT/modular-inverse fast path for inv() was removed: with
// fraction-free p_divrem, extended-gcd inversion is faster than 31-bit
// CRT + rational reconstruction for the degrees/coefficient sizes here,
// and the CRT path repeatedly failed its Hadamard bound. inv() below uses
// poly_xgcd exclusively.)

}  // namespace detail

// ------------------------------------------------------------------ field --
namespace {

bool same_modulus(const Field& a, const Field& b) { return a.modulus() == b.modulus(); }

/**
 * @details Núcleo de `make_field`: valida, normaliza para mônico e
 *        prova irredutibilidade (grau 1; discriminante em grau 2; Eisenstein
 *        simples/transladado; fatoração modular completa). Nenhuma via
 *        aceita por hipótese.
 */
Result<Field> make_field_result(const QPoly& modulus, const Limits& limits) {
  QPoly p = modulus;
  detail::trim(p);
  if (p.empty() || p.size() < 2)
    return Result<Field>::make_err(ErrorCode::InvalidPolynomial,
                                   "modulus must have degree >= 1");
  if (static_cast<std::uint32_t>(p.size() - 1) > limits.max_degree)
    return Result<Field>::make_err(ErrorCode::BudgetExceeded, "degree over limit");
  if (detail::max_coeff_bits(p) > limits.max_coeff_bits)
    return Result<Field>::make_err(ErrorCode::BudgetExceeded, "coefficient bits over limit");
  const QPoly monic = detail::p_monic(p);
  const ZPoly primitive = detail::z_from_rational(p);
  const int deg = detail::degree_of_poly(monic);
  if (deg == 1) {
    Field f;
    f.modulus_ = monic;
    f.limits_ = limits;
    return Result<Field>::make_ok(f);
  }
  // Repeated factor => reducible.
  if (!detail::p_deriv(monic).empty() &&
      detail::degree_of_poly(detail::p_gcd_monic(monic, detail::p_deriv(monic))) > 0)
    return Result<Field>::make_err(ErrorCode::ReducibleModulus, "repeated factor");
  if (deg == 2) {
    // Discriminant square test (complete for quadratics).
    const Rational disc = detail::r_sub(detail::r_mul(monic[1], monic[1]),
                                        detail::r_mul(Rational{4}, monic[0]));
    if (detail::r_is_square(disc))
      return Result<Field>::make_err(ErrorCode::ReducibleModulus, "quadratic with rational root");
    Field f;
    f.modulus_ = monic;
    f.limits_ = limits;
    return Result<Field>::make_ok(f);
  }
  if (detail::eisenstein_proves_irreducible(primitive, limits)) {
    Field f;
    f.modulus_ = monic;
    f.limits_ = limits;
    return Result<Field>::make_ok(f);
  }
  if (!limits.use_modular_factorization)
    return Result<Field>::make_err(ErrorCode::UnknownIrreducibility,
                                   "proofs disabled and no certificate");
  detail::WorkGuard guard{limits};
  const auto facs = detail::factor_squarefree_int(primitive, limits, &guard);
  if (!facs)
    return Result<Field>::make_err(ErrorCode::UnknownIrreducibility,
                                   "factorization proof budget exhausted");
  if (facs->size() != 1 || detail::degree_of_z((*facs)[0]) != deg)
    return Result<Field>::make_err(ErrorCode::ReducibleModulus, "factorization found a factor");
  Field f;
  f.modulus_ = monic;
  f.limits_ = limits;
  return Result<Field>::make_ok(f);
}

Result<Element> element_from_coeffs(const Field& f, QPoly coeffs) {
  detail::trim(coeffs);
  if (!coeffs.empty() && detail::degree_of_poly(coeffs) >= detail::degree_of_poly(f.modulus()))
    coeffs = detail::p_rem(coeffs, f.modulus());
  detail::trim(coeffs);
  if (detail::max_coeff_bits(coeffs) > f.limits().max_coeff_bits)
    return Result<Element>::make_err(ErrorCode::BudgetExceeded, "coefficient bits over limit");
  Element e;
  e.field_ = f;
  e.coeffs_ = std::move(coeffs);
  return Result<Element>::make_ok(std::move(e));
}

// Uniform early-return guards for the public API (previously repeated
// verbatim in every function): invalid field handle / domain mismatch.
template <typename T>
Result<T> invalid_field_result() {
  return detail::field_error_result<T>(ErrorCode::InvalidPolynomial, "invalid field");
}
template <typename T>
Result<T> domain_mismatch_result() {
  return detail::field_error_result<T>(ErrorCode::DomainMismatch, "different moduli");
}
// Extended gcd tracking ONLY the coefficient s of a (the inverse needs
// s*a == 1 mod b; tracking t as well doubled the final Rational cost -
// perf showed integer_poly_to_qpoly(s,t) at 24.8% of the harness).
// Fraction-free: s is kept as (integer poly, common denominator); the
// monic-gcd scaling is applied in the integer domain, then one Rational
// construction per output coefficient. Returns (s, degree of the monic gcd
// g) with s*a == g; inv() checks the degree instead of running a second
// Euclidean algorithm just to test invertibility.
/**
 * @details Coeficiente de Bézout `s` de `a` (fraction-free: `s` como
 *        fração de polinômio inteiro, sem `Rational` no laço euclidiano).
 *        Devolve `(s, grau do gcd mônico)` com `s*a == gcd`; o escalonamento
 *        para gcd mônico é aplicado no domínio inteiro.
 */
std::pair<QPoly, int> bezout_s(const QPoly& a, const QPoly& b) {
  struct Frac { ZPoly num; Integer den{1}; };
  auto frac_sub = [](const Frac& u, const Frac& v) {
    const Integer den = u.den / gcd(u.den, v.den) * v.den;  // lcm
    ZPoly r(std::max(u.num.size(), v.num.size()), Integer{0});
    for (std::size_t i = 0; i < u.num.size(); ++i) r[i] = u.num[i] * (den / u.den);
    for (std::size_t i = 0; i < v.num.size(); ++i) r[i] = r[i] - v.num[i] * (den / v.den);
    while (!r.empty() && r.back().is_zero()) r.pop_back();
    return Frac{std::move(r), den};
  };
  auto frac_mul_int = [](const Frac& f, const ZPoly& qn, const Integer& qd) {
    ZPoly prod;
    if (!f.num.empty() && !qn.empty()) {
      prod.assign(f.num.size() + qn.size() - 1, Integer{0});
      for (std::size_t i = 0; i < f.num.size(); ++i)
        for (std::size_t j = 0; j < qn.size(); ++j) prod[i + j] = prod[i + j] + f.num[i] * qn[j];
      while (!prod.empty() && prod.back().is_zero()) prod.pop_back();
    }
    return Frac{std::move(prod), f.den * qd};
  };
  QPoly r0 = a, r1 = b;
  detail::trim(r0);
  detail::trim(r1);
  Frac s0{{Integer{1}}, Integer{1}}, s1{};
  while (!r1.empty()) {
    const auto dr = detail::p_divrem_int(r0, r1);
    Frac s_next = frac_sub(s0, frac_mul_int(s1, dr.q_num, dr.q_den));
    r0 = r1;
    s0 = s1;
    r1 = detail::integer_poly_to_qpoly(dr.r_num, dr.r_den);
    s1 = std::move(s_next);
  }
  // s0*a == r0 (raw remainder); rescale in the integer domain by
  // 1/r0.back(): s := s * den(lead) / num(lead), then convert once.
  if (!r0.empty() && !r0.back().is_zero()) {
    for (Integer& c : s0.num) c = c * r0.back().denominator();
    s0.den = s0.den * r0.back().numerator();
  }
  return {detail::integer_poly_to_qpoly(s0.num, s0.den),
          r0.empty() ? -1 : static_cast<int>(r0.size()) - 1};
}
}  // namespace

Result<Field> make_field(const QPoly& modulus, const Limits& limits) {
  return make_field_result(modulus, limits);
}
Result<QPoly> modulus_of(const Field& f) {
  if (!f.valid()) return invalid_field_result<QPoly>();
  return Result<QPoly>::make_ok(f.modulus());
}
Result<std::uint32_t> degree_of(const Field& f) {
  if (!f.valid()) return invalid_field_result<std::uint32_t>();
  return Result<std::uint32_t>::make_ok(f.degree());
}
Result<Element> zero(const Field& f) {
  if (!f.valid()) return invalid_field_result<Element>();
  return element_from_coeffs(f, {});
}
Result<Element> one(const Field& f) {
  if (!f.valid()) return invalid_field_result<Element>();
  return element_from_coeffs(f, {Rational{1}});
}
Result<Element> generator(const Field& f) {
  if (!f.valid()) return invalid_field_result<Element>();
  if (f.degree() < 1)
    return Result<Element>::make_err(ErrorCode::InvalidPolynomial, "degree < 1");
  QPoly c(2);
  if (c.size() > 1) c[1] = Rational{1};
  return element_from_coeffs(f, std::move(c));
}
Result<Element> from_rational(const Field& f, const Rational& r) {
  if (!f.valid()) return invalid_field_result<Element>();
  QPoly c;
  if (!r.is_zero()) c = {r};
  return element_from_coeffs(f, c);
}
Result<Element> from_coefficients(const Field& f, const QPoly& coeffs, const Limits&) {
  if (!f.valid()) return invalid_field_result<Element>();
  return element_from_coeffs(f, coeffs);
}
Result<Element> add(const Element& a, const Element& b) {
  if (!same_modulus(a.field(), b.field())) return domain_mismatch_result<Element>();
  return element_from_coeffs(a.field(), detail::p_add(a.coefficients(), b.coefficients()));
}
Result<Element> sub(const Element& a, const Element& b) {
  if (!same_modulus(a.field(), b.field())) return domain_mismatch_result<Element>();
  return element_from_coeffs(a.field(), detail::p_sub(a.coefficients(), b.coefficients()));
}
Result<Element> neg(const Element& a) { return element_from_coeffs(a.field(), detail::p_neg(a.coefficients())); }
Result<Element> mul(const Element& a, const Element& b) {
  if (!same_modulus(a.field(), b.field())) return domain_mismatch_result<Element>();
  QPoly prod = detail::mul_mod(a.coefficients(), b.coefficients(), a.field().modulus());
  if (detail::max_coeff_bits(prod) > a.field().limits().max_coeff_bits)
    return Result<Element>::make_err(ErrorCode::BudgetExceeded, "coefficient bits over limit");
  return element_from_coeffs(a.field(), std::move(prod));
}

Result<Element> inv(const Element& a) {
  if (a.is_zero()) return Result<Element>::make_err(ErrorCode::DivisionByZero, "inverse of zero");
  const Field& f = a.field();
  auto [s, gcd_deg] = bezout_s(a.coefficients(), f.modulus());
  if (gcd_deg != 0)
    return Result<Element>::make_err(ErrorCode::NonInvertible, "gcd degree > 0");
  // s*a == 1 (mod modulus) since the modulus is monic.
  return element_from_coeffs(f, detail::p_rem(s, f.modulus()));
}
Result<Element> div(const Element& a, const Element& b) {
  if (!same_modulus(a.field(), b.field())) return domain_mismatch_result<Element>();
  if (b.is_zero()) return Result<Element>::make_err(ErrorCode::DivisionByZero, "division by zero");
  const auto inv_b = inv(b);
  if (!inv_b.ok) return inv_b;
  return mul(a, inv_b.value);
}
/**
 * @details Potência por quadrados sucessivos com magnitude sem sinal
 *        (segura para `INT64_MIN`); expoentes negativos usam `inv`.
 */
Result<Element> pow(const Element& a, std::int64_t exponent) {
  if (exponent < 0 && a.is_zero())
    return Result<Element>::make_err(ErrorCode::DivisionByZero, "zero to negative power");
  const std::uint64_t mag = detail::exponent_magnitude(exponent);
  Element base = a;
  if (exponent < 0) {
    const auto inv_a = inv(a);
    if (!inv_a.ok) return inv_a;
    base = inv_a.value;
  }
  const auto one_r = one(a.field());
  if (!one_r.ok) return one_r;
  Element result = one_r.value;
  std::uint64_t e = mag;
  while (e > 0) {
    if (e & 1ull) {
      const auto m = mul(result, base);
      if (!m.ok) return m;
      result = m.value;
    }
    e >>= 1;
    if (e > 0) {
      const auto sq = mul(base, base);
      if (!sq.ok) return sq;
      base = sq.value;
    }
  }
  return Result<Element>::make_ok(std::move(result));
}
Result<bool> is_zero(const Element& a) { return Result<bool>::make_ok(a.is_zero()); }
Result<bool> equal_same_field(const Element& a, const Element& b) {
  if (!same_modulus(a.field(), b.field()))
    return Result<bool>::make_err(ErrorCode::DomainMismatch, "different moduli");
  return Result<bool>::make_ok(a.coefficients() == b.coefficients());
}
Result<Element> eval(const QPoly& p, const Element& a) {
  if (!a.field().valid())
    return Result<Element>::make_err(ErrorCode::InvalidPolynomial, "invalid field");
  // Horner over the field: result = ((p[n-1] * a + p[n-2]) * a + ...).
  // (The previous version reduced p modulo the field modulus and ignored
  // `a`, which is only correct when `a` is the generator.)
  const auto zero_r = zero(a.field());
  if (!zero_r.ok) return zero_r;
  Element result = zero_r.value;
  for (std::size_t i = p.size(); i-- > 0;) {
    const auto scaled = mul(result, a);
    if (!scaled.ok) return scaled;
    result = scaled.value;
    if (!p[i].is_zero()) {
      const auto term = from_rational(a.field(), p[i]);
      if (!term.ok) return term;
      const auto summed = add(result, term.value);
      if (!summed.ok) return summed;
      result = summed.value;
    }
  }
  return Result<Element>::make_ok(std::move(result));
}
Result<std::optional<Rational>> as_rational(const Element& a) {
  if (a.coefficients().empty()) return Result<std::optional<Rational>>::make_ok(std::optional<Rational>{Rational{}});
  if (a.coefficients().size() == 1) return Result<std::optional<Rational>>::make_ok(std::optional<Rational>{a.coefficients()[0]});
  return Result<std::optional<Rational>>::make_ok(std::nullopt);
}

// ------------------------------------------------------- norm / trace ----
namespace {
// Bareiss determinant of an integer matrix (square, row-major, n x n).
Integer bareiss_det(std::vector<std::vector<Integer>> m) {
  const std::size_t n = m.size();
  if (n == 0) return Integer{1};
  if (n == 1) return m[0][0];
  int sign = 1;
  Integer prev{1};
  for (std::size_t k = 0; k + 1 < n; ++k) {
    if (m[k][k].is_zero()) {
      std::size_t swap_row = n;
      for (std::size_t r = k + 1; r < n; ++r)
        if (!m[r][k].is_zero()) { swap_row = r; break; }
      if (swap_row == n) return Integer{0};
      std::swap(m[k], m[swap_row]);
      sign = -sign;
    }
    for (std::size_t i = k + 1; i < n; ++i)
      for (std::size_t j = k + 1; j < n; ++j)
        m[i][j] = (m[i][j] * m[k][k] - m[i][k] * m[k][j]) / prev;
    prev = m[k][k];
    if (prev.is_zero()) return Integer{0};
  }
  return Integer{sign} * m[n - 1][n - 1];
}
}  // namespace

// Columns of the multiplication-by-a matrix: a * alpha^j reduced, j=0..n-1.
/**
 * @details Colunas da matriz de multiplicação por `a`: `a*alpha^j`
 *        reduzido, `j = 0..n-1`. Base comum de `norm` (determinante) e
 *        `trace` (diagonal).
 */
std::vector<QPoly> multiplication_columns(const Element& a) {
  const std::size_t n = a.field().degree();
  std::vector<QPoly> cols;
  const Element alpha = generator(a.field()).value;
  Element cur = one(a.field()).value;
  for (std::size_t j = 0; j < n; ++j) {
    cols.push_back(mul(a, cur).value.coefficients());
    cur = mul(cur, alpha).value;
  }
  return cols;
}
/**
 * @details Norma de `a` relativa ao corpo base: determinante da matriz
 *        de multiplicação (Bareiss fraction-free sobre inteiros, com
 *        denominadores comuns por coluna).
 */
Result<Rational> norm(const Element& a) {
  const std::size_t n = a.field().degree();
  if (n == 0) return Result<Rational>::make_err(ErrorCode::InvalidPolynomial, "invalid field");
  const std::vector<QPoly> cols = multiplication_columns(a);
  // Scale each column by lcm of denominators.
  std::vector<std::vector<Integer>> mat(n, std::vector<Integer>(n));
  Integer det_scale{1};
  for (std::size_t j = 0; j < n; ++j) {
    Integer l{1};
    for (std::size_t i = 0; i < n; ++i) {
      const Rational c = i < cols[j].size() ? cols[j][i] : Rational{};
      l = detail::ilcm(l, c.denominator());
    }
    det_scale = det_scale * l;
    for (std::size_t i = 0; i < n; ++i) {
      const Rational c = i < cols[j].size() ? cols[j][i] : Rational{};
      mat[i][j] = c.numerator() * (l / c.denominator());
    }
  }
  const Integer det = bareiss_det(std::move(mat));
  return Result<Rational>::make_ok(Rational{det, det_scale});
}
/**
 * @details Traço de `a` relativo ao corpo base: soma dos elementos
 *        diagonais da matriz de multiplicação.
 */
Result<Rational> trace(const Element& a) {
  const std::size_t n = a.field().degree();
  if (n == 0) return Result<Rational>::make_err(ErrorCode::InvalidPolynomial, "invalid field");
  const std::vector<QPoly> cols = multiplication_columns(a);
  Rational total{};
  for (std::size_t j = 0; j < n; ++j)
    if (j < cols[j].size()) total = detail::r_add(total, cols[j][j]);
  return Result<Rational>::make_ok(total);
}

// -------------------------------------------------------------- minpoly --
namespace {
// Solve A x = b over Q (A: rows x cols, augmented). Returns one solution
// (free variables set to 0) or nullopt when inconsistent.
std::optional<std::vector<Rational>> solve_linear(std::vector<std::vector<Rational>> a,
                                                  std::vector<Rational> b) {
  const std::size_t rows = a.size();
  const std::size_t cols = rows ? a[0].size() : 0;
  std::vector<std::size_t> pivots(cols, static_cast<std::size_t>(-1));
  std::size_t r = 0;
  for (std::size_t c = 0; c < cols && r < rows; ++c) {
    std::size_t piv = rows;
    for (std::size_t i = r; i < rows; ++i)
      if (!a[i][c].is_zero()) { piv = i; break; }
    if (piv == rows) continue;
    std::swap(a[piv], a[r]);
    std::swap(b[piv], b[r]);
    const Rational pv = a[r][c];
    const auto inv = detail::r_div(Rational{1}, pv);
    if (!inv) return std::nullopt;
    for (std::size_t j = c; j < cols; ++j) a[r][j] = detail::r_mul(a[r][j], *inv);
    b[r] = detail::r_mul(b[r], *inv);
    for (std::size_t i = 0; i < rows; ++i) {
      if (i == r || a[i][c].is_zero()) continue;
      const Rational factor = a[i][c];
      for (std::size_t j = c; j < cols; ++j)
        a[i][j] = detail::r_sub(a[i][j], detail::r_mul(factor, a[r][j]));
      b[i] = detail::r_sub(b[i], detail::r_mul(factor, b[r]));
    }
    pivots[c] = r;
    ++r;
  }
  for (std::size_t i = 0; i < rows; ++i) {
    bool all_zero = true;
    for (std::size_t j = 0; j < cols; ++j)
      if (!a[i][j].is_zero()) all_zero = false;
    if (all_zero && !b[i].is_zero()) return std::nullopt;
  }
  std::vector<Rational> x(cols);
  for (std::size_t c = 0; c < cols; ++c)
    if (pivots[c] != static_cast<std::size_t>(-1)) x[c] = b[pivots[c]];
  return x;
}
}  // namespace

/**
 * @details Polinômio mínimo mônico de `a` sobre Q pela primeira
 *        dependência linear exata de `1, a, ..., a^n` (resolve o sistema
 *        sobre Q e devolve `t^d + sum(c_i t^i)`).
 */
Result<QPoly> minpoly(const Element& a) {
  const std::size_t n = a.field().degree();
  if (n == 0) return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "invalid field");
  // Powers 1, a, a^2, ... as coefficient vectors (length n, zero-padded).
  std::vector<std::vector<Rational>> powers;
  powers.push_back(std::vector<Rational>(n, Rational{}));
  powers[0][0] = Rational{1};
  Element cur = one(a.field()).value;
  for (std::size_t d = 1; d <= n; ++d) {
    cur = mul(cur, a).value;
    std::vector<Rational> v(n, Rational{});
    for (std::size_t i = 0; i < cur.coefficients().size() && i < n; ++i) v[i] = cur.coefficients()[i];
    powers.push_back(std::move(v));
    // Is powers[0..d] dependent? Solve sum_{i<d} c_i p_i = -p_d.
    std::vector<std::vector<Rational>> mat(n, std::vector<Rational>(d));
    std::vector<Rational> rhs(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < d; ++j) mat[i][j] = powers[j][i];
      rhs[i] = detail::r_neg(powers[d][i]);
    }
    if (const auto sol = solve_linear(mat, rhs)) {
      QPoly mp = *sol;
      mp.push_back(Rational{1});
      detail::trim(mp);
      return Result<QPoly>::make_ok(std::move(mp));
    }
  }
  return Result<QPoly>::make_err(ErrorCode::InternalInvariant, "no dependence by degree n");
}

}  // namespace symmath::algebraic
