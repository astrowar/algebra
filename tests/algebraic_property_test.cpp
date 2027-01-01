// algebraic_property_test — deterministic property-based field tests
// with an INDEPENDENT reference oracle in C++.
//
// No Python, no filesystem, no SymPy: everything is generated from a
// fixed-seed PRNG at test time. Irreducible moduli are produced by
// construction (Eisenstein criterion), so the engine's irreducibility
// prover is not consulted to build its own fixtures; reducible moduli
// are products of two Eisenstein factors, so they have no rational
// roots in general and only a real factorization proof rejects them.
//
// The reference oracle (namespace reference) is deliberately naive and
// shares no code with the engine: convolution, long division, linear
// system for inversion, multiplication-matrix trace/determinant and
// first linear dependence for the minimal polynomial. It shares only
// the Rational/Integer classes (the engine's arithmetic core).
//
// Configurable via compile definitions (defaults fit < 30 s):
//   ALG_TEST_MAX_DEGREE=6 ALG_TEST_FIELD_COUNT=24
//   ALG_TEST_ELEMENT_COUNT=10 ALG_TEST_SEED=123456789
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <array>
#include <initializer_list>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#ifndef ALG_TEST_MAX_DEGREE
#define ALG_TEST_MAX_DEGREE 8
#endif
#ifndef ALG_TEST_FIELD_COUNT
#define ALG_TEST_FIELD_COUNT 24
#endif
#ifndef ALG_TEST_ELEMENT_COUNT
#define ALG_TEST_ELEMENT_COUNT 12
#endif
#ifndef ALG_TEST_SEED
#define ALG_TEST_SEED 123456789ULL
#endif

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;
using alg::pow;  // avoid std::pow ambiguity in this TU

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }

// Rational has no arithmetic operators in the public API; local TU-only
// operators via numerator/denominator (the Rational constructor normalizes).
Rational operator+(const Rational& a, const Rational& b) {
  return Rational{a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator()};
}
Rational operator-(const Rational& a) { return Rational{-a.numerator(), a.denominator()}; }
Rational operator-(const Rational& a, const Rational& b) { return a + (-b); }
Rational operator*(const Rational& a, const Rational& b) {
  return Rational{a.numerator() * b.numerator(), a.denominator() * b.denominator()};
}
Rational operator/(const Rational& a, const Rational& b) {
  return Rational{a.numerator() * b.denominator(), a.denominator() * b.numerator()};
}

// ---------------------------------------------------------------- PRNG ----
struct Xoshiro {
  std::array<std::uint64_t, 4> s{};
  explicit Xoshiro(std::uint64_t seed) {
    // SplitMix64 expansion.
    std::uint64_t z = seed + 0x9e3779b97f4a7c15ULL;
    for (std::size_t i = 0; i < s.size(); ++i) {
      z += 0x9e3779b97f4a7c15ULL;
      std::uint64_t x = z;
      x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
      x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
      s[i] = x ^ (x >> 31);
    }
  }
  static std::uint64_t rotl(std::uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }
  std::uint64_t next() {
    const std::uint64_t r = rotl(s[0] + s[1], 17) + s[2];
    const std::uint64_t t = s[1] << 49;
    s[1] ^= s[0];
    s[2] ^= s[1];
    s[3] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 36);
    return r;
  }
  std::int64_t range(std::int64_t lo, std::int64_t hi) {  // inclusive
    return lo + static_cast<std::int64_t>(next() % static_cast<std::uint64_t>(hi - lo + 1));
  }
};

// ------------------------------------------------------- reference oracle ----
// Naive, independent implementations over QPoly. No engine calls.
namespace reference {

void trim(QPoly& p) { while (!p.empty() && p.back().is_zero()) p.pop_back(); }
QPoly add(const QPoly& a, const QPoly& b) {
  QPoly r(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < r.size(); ++i) {
    Rational av = i < a.size() ? a[i] : Rational{};
    Rational bv = i < b.size() ? b[i] : Rational{};
    r[i] = av + bv;
  }
  trim(r);
  return r;
}
QPoly sub(const QPoly& a, const QPoly& b) {
  QPoly nb = b;
  for (auto& c : nb) c = -c;
  return add(a, nb);
}
QPoly mul(const QPoly& a, const QPoly& b) {
  if (a.empty() || b.empty()) return {};
  QPoly r(a.size() + b.size() - 1);
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j) r[i + j] = r[i + j] + a[i] * b[j];
  trim(r);
  return r;
}
std::pair<QPoly, QPoly> divrem(const QPoly& a, const QPoly& b) {
  QPoly r = a;
  if (b.empty() || a.size() < b.size()) return {QPoly{}, r};
  QPoly q(a.size() - b.size() + 1);
  while (!r.empty() && r.size() >= b.size()) {
    const std::size_t k = r.size() - b.size();
    const auto coef = r.back() / b.back();
    q[k] = coef;
    for (std::size_t i = 0; i < b.size(); ++i) r[i + k] = r[i + k] - coef * b[i];
    trim(r);
  }
  trim(q);
  return {q, r};
}
QPoly rem(const QPoly& a, const QPoly& b) { return divrem(a, b).second; }
QPoly mulmod(const QPoly& a, const QPoly& b, const QPoly& m) { return rem(mul(a, b), m); }
QPoly powmod(const QPoly& a, std::uint64_t e, const QPoly& m) {
  QPoly r{R(1)};
  QPoly base = rem(a, m);
  while (e > 0) {
    if (e & 1) r = mulmod(r, base, m);
    e >>= 1;
    if (e) base = mulmod(base, base, m);
  }
  return r;
}
Rational coeff_at(const QPoly& p, std::size_t i) { return i < p.size() ? p[i] : Rational{}; }

// Solve A x = rhs over Q by Gauss-Jordan (exact). nullopt if singular.
std::optional<std::vector<Rational>> solve(std::vector<std::vector<Rational>> a,
                                           std::vector<Rational> rhs) {
  const std::size_t n = rhs.size();
  for (std::size_t col = 0, row = 0; col < n && row < n; ++col, ++row) {
    std::size_t piv = row;
    while (piv < n && a[piv][col].is_zero()) ++piv;
    if (piv == n) return std::nullopt;
    if (piv != row) { std::swap(a[piv], a[row]); std::swap(rhs[piv], rhs[row]); }
    const Rational d = a[row][col];
    for (std::size_t j = col; j < n; ++j) a[row][j] = a[row][j] / d;
    rhs[row] = rhs[row] / d;
    for (std::size_t i = 0; i < n; ++i) {
      if (i == row || a[i][col].is_zero()) continue;
      const Rational f = a[i][col];
      for (std::size_t j = col; j < n; ++j) a[i][j] = a[i][j] - f * a[row][j];
      rhs[i] = rhs[i] - f * rhs[row];
    }
  }
  return rhs;
}
std::optional<QPoly> inv(const QPoly& a, const QPoly& m) {
  const std::size_t n = m.size() - 1;
  if (n == 0 || a.empty()) return std::nullopt;
  std::vector<std::vector<Rational>> A(n, std::vector<Rational>(n));
  for (std::size_t j = 0; j < n; ++j) {
    QPoly t{R(0), R(1)};  // t^j
    QPoly tj = rem(powmod(t, j, m), m);
    const QPoly prod = mulmod(a, tj, m);
    for (std::size_t i = 0; i < n; ++i) A[i][j] = coeff_at(prod, i);
  }
  std::vector<Rational> rhs(n, Rational{});
  rhs[0] = R(1);
  const auto sol = solve(A, rhs);
  if (!sol) return std::nullopt;
  QPoly r = *sol;
  trim(r);
  return r;
}
std::vector<std::vector<Rational>> mult_matrix(const QPoly& x, const QPoly& m) {
  const std::size_t n = m.size() - 1;
  std::vector<std::vector<Rational>> M(n, std::vector<Rational>(n));
  for (std::size_t j = 0; j < n; ++j) {
    const QPoly prod = mulmod(x, powmod(QPoly{R(0), R(1)}, j, m), m);
    for (std::size_t i = 0; i < n; ++i) M[i][j] = coeff_at(prod, i);
  }
  return M;
}
Rational trace(const QPoly& x, const QPoly& m) {
  const auto M = mult_matrix(x, m);
  Rational t{};
  for (std::size_t i = 0; i < M.size(); ++i) t = t + M[i][i];
  return t;
}
Rational determinant(std::vector<std::vector<Rational>> a) {
  const std::size_t n = a.size();
  Rational det{R(1)};
  for (std::size_t col = 0, row = 0; col < n && row < n; ++col, ++row) {
    std::size_t piv = row;
    while (piv < n && a[piv][col].is_zero()) ++piv;
    if (piv == n) return R(0);
    if (piv != row) { std::swap(a[piv], a[row]); det = -det; }
    det = det * a[row][col];
    const Rational d = a[row][col];
    for (std::size_t i = row + 1; i < n; ++i) {
      if (a[i][col].is_zero()) continue;
      const Rational f = a[i][col] / d;
      for (std::size_t j = col; j < n; ++j) a[i][j] = a[i][j] - f * a[row][j];
    }
  }
  return det;
}
Rational norm(const QPoly& x, const QPoly& m) { return determinant(mult_matrix(x, m)); }
// First linear dependence among 1, x, x^2, ... (smallest d with dependence).
std::optional<QPoly> minpoly(const QPoly& x, const QPoly& m) {
  const std::size_t n = m.size() - 1;
  std::vector<QPoly> powers; powers.push_back(QPoly{R(1)});
  for (std::size_t k = 1; k <= n; ++k) powers.push_back(mulmod(powers.back(), x, m));
  for (std::size_t d = 1; d <= n; ++d) {
    // Find dependence among powers[0..d]: solve M c = 0, M is n x (d+1).
    // Via Gauss-Jordan on augmented [M | 0] and back-substitution: use
    // solve() on the first d+1 rows after selecting independent rows is
    // fragile; instead RREF the transpose-free system with a dummy RHS.
    std::vector<std::vector<Rational>> A(n, std::vector<Rational>(d + 1));
    for (std::size_t j = 0; j <= d; ++j)
      for (std::size_t i = 0; i < n; ++i) A[i][j] = coeff_at(powers[j], i);
    // RREF of A to find a free column.
    std::vector<std::size_t> pivots;
    std::size_t row = 0;
    for (std::size_t col = 0; col <= d && row < n; ++col) {
      std::size_t piv = row;
      while (piv < n && A[piv][col].is_zero()) ++piv;
      if (piv == n) continue;
      if (piv != row) std::swap(A[piv], A[row]);
      const Rational dd = A[row][col];
      for (std::size_t j = col; j <= d; ++j) A[row][j] = A[row][j] / dd;
      for (std::size_t i = 0; i < n; ++i)
        if (i != row && !A[i][col].is_zero()) {
          const Rational f = A[i][col];
          for (std::size_t j = col; j <= d; ++j) A[i][j] = A[i][j] - f * A[row][j];
        }
      pivots.push_back(col);
      ++row;
    }
    if (pivots.size() == d + 1) continue;  // independent
    const std::size_t free_col = d;         // the last column is free when dependent at d
    // Reconstruct: c[free] = 1, pivot cols from rows.
    std::vector<Rational> c(d + 1, Rational{});
    c[free_col] = R(1);
    for (std::size_t r = 0; r < pivots.size(); ++r) c[pivots[r]] = -A[r][free_col];
    if (c[d].is_zero()) return std::nullopt;  // dependence does not involve x^d
    for (auto& v : c) v = v / c[d];
    QPoly mp = c;
    trim(mp);
    return mp;
  }
  return std::nullopt;
}
// Shift polynomial: p(x - q).
QPoly shift(const QPoly& p, const Rational& q) {
  QPoly r;
  for (std::size_t i = 0; i < p.size(); ++i) {
    // (x - q)^i expanded.
    QPoly term{R(1)};
    for (std::size_t k = 0; k < i; ++k) term = reference::mul(term, QPoly{-q, R(1)});
    if (r.size() < term.size()) r.resize(term.size());
    for (std::size_t j = 0; j < term.size(); ++j) r[j] = r[j] + p[i] * term[j];
  }
  trim(r);
  return r;
}

}  // namespace reference

// ------------------------------------------------------------- helpers ----
template <typename T>
bool take(const alg::Result<T>& r, T& out, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) {
    std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
    return false;
  }
  out = std::move(r.value);
  return true;
}
std::optional<Element> take_opt_elem(const alg::Result<Element>& r, const std::string& what = "") {
  Element e;
  if (!take(r, e, what)) return std::nullopt;
  return e;
}
std::optional<QPoly> take_opt_qpoly(const alg::Result<QPoly>& r, const std::string& what = "") {
  QPoly v;
  if (!take(r, v, what)) return std::nullopt;
  return v;
}
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(R(n));
  return p;
}
bool expect_elem_eq(const Field& f, const Element& e, const QPoly& expected, const std::string& id) {
  QPoly exp = expected;
  reference::trim(exp);
  check(e.coefficients() == exp, id);
  if (e.coefficients() != exp) {
    std::cout << "  [" << id << "] field degree " << f.degree() << " expected [";
    for (std::size_t i = 0; i < exp.size(); ++i)
      std::cout << (i ? "," : "") << exp[i].numerator().to_decimal() << "/"
                << exp[i].denominator().to_decimal();
    std::cout << "] got [";
    for (std::size_t i = 0; i < e.coefficients().size(); ++i)
      std::cout << (i ? "," : "") << e.coefficients()[i].numerator().to_decimal() << "/"
                << e.coefficients()[i].denominator().to_decimal();
    std::cout << "]\n";
  }
  return e.coefficients() == exp;
}
bool expect_elem_ok(const Field& f, const alg::Result<Element>& r, const QPoly& expected,
                    const std::string& id) {
  Element e;
  if (!take(r, e, id)) return false;
  return expect_elem_eq(f, e, expected, id);
}
QPoly random_coeffs(Xoshiro& rng, std::uint32_t degree, bool allow_zero_lead = true) {
  QPoly p;
  for (std::uint32_t i = 0; i < degree; ++i) {
    const long long num = rng.range(-4, 4);
    const long long den = rng.range(1, 4);
    p.push_back(R(num, den));
  }
  if (!allow_zero_lead && p.empty()) p.push_back(R(1));
  reference::trim(p);
  return p;
}
// Eisenstein irreducible by construction: x^n + p*c_{n-1} x^{n-1} + ... + p*c_0,
// p prime, p | all non-leading coefficients, p^2 ∤ constant term.
QPoly eisenstein(Xoshiro& rng, unsigned degree) {
  static const long long primes[] = {2, 3, 5, 7};
  const long long p = primes[rng.range(0, 3)];
  QPoly m(degree + 1);
  for (unsigned i = 0; i < degree; ++i) m[i] = R(p * rng.range(-3, 3));
  long long c0;
  do { c0 = rng.range(-3, 3); } while (c0 == 0 || c0 % p == 0);
  m[0] = R(p * c0);
  m[degree] = R(1);
  return m;
}
bool elem_is_zero(const Element& e) { return e.is_zero(); }

// ---------------------------------------------------------------- suite ----
int suite_algebraic_property() {
  group("property: deterministic Eisenstein fields + reference oracle");
  Xoshiro rng(ALG_TEST_SEED);
  std::uint32_t fields_ok = 0, reducible_rejected = 0;

  for (std::uint32_t fi = 0; fi < ALG_TEST_FIELD_COUNT; ++fi) {
    const unsigned degree = static_cast<unsigned>(rng.range(2, ALG_TEST_MAX_DEGREE));
    const QPoly m = eisenstein(rng, degree);
    Field f;
    if (!take(make_field(m), f, "prop make_field(Eisenstein)")) continue;
    ++fields_ok;
    check(f.degree() == degree, "prop degree");
    check(f.modulus() == m, "prop modulus is already monic");
    const std::string tag = "prop f" + std::to_string(fi) + " d" + std::to_string(degree);

    for (std::uint32_t ei = 0; ei < ALG_TEST_ELEMENT_COUNT; ++ei) {
      // a, b nonzero (for inv/div properties); c, d arbitrary; q rational.
      QPoly qa, qb;
      do { qa = random_coeffs(rng, degree); } while (qa.empty());
      do { qb = random_coeffs(rng, degree); } while (qb.empty());
      QPoly qc = random_coeffs(rng, degree);
      QPoly qd = random_coeffs(rng, degree);
      const Rational q = R(rng.range(-3, 3), rng.range(1, 3));
      Element a, b, c, d, qe;
      if (!take(from_coefficients(f, qa), a, tag + " from a")) continue;
      if (!take(from_coefficients(f, qb), b, tag + " from b")) continue;
      if (!take(from_coefficients(f, qc), c, tag + " from c")) continue;
      if (!take(from_coefficients(f, qd), d, tag + " from d")) continue;
      if (!take(from_rational(f, q), qe, tag + " from q")) continue;
      const std::string t = tag + " e" + std::to_string(ei);

      // Unreduced input: from_coefficients must reduce degree >= field
      // degree (this exercises the p_rem path in element_from_coeffs,
      // which random_coeffs alone never reaches).
      {
        QPoly qraw;
        for (std::uint32_t i = 0; i <= static_cast<std::uint32_t>(degree) + static_cast<std::uint32_t>(rng.range(0, static_cast<std::int64_t>(degree))); ++i)
          qraw.push_back(R(rng.range(-3, 3), rng.range(1, 3)));
        Element raw;
        if (take(from_coefficients(f, qraw), raw, t + " from_coefficients unreduced"))
          expect_elem_eq(f, raw, reference::rem(qraw, m), t + " from_coefficients reduces");
      }
      Element v, w;
      // --- arithmetic identities (P01-P15) + oracle comparison ---
      expect_elem_ok(f, add(a, c), reference::add(qa, qc), t + " P01/P07 oracle add");
      expect_elem_ok(f, sub(a, b), reference::sub(qa, qb), t + " P04 oracle sub");
      expect_elem_ok(f, mul(a, b), reference::mulmod(qa, qb, m), t + " P08 oracle mul");
      expect_elem_ok(f, mul(a, c), reference::mulmod(qa, qc, m), t + " mul ac");
      expect_elem_ok(f, add(a, b), reference::add(qa, qb), t + " add ab");
      const auto zero = take_opt_elem(from_rational(f, R(0)), t + " zero");
      const auto one = take_opt_elem(from_rational(f, R(1)), t + " one");
      if (zero && one) {
        expect_elem_ok(f, add(a, *zero), qa, t + " P01 a+0");
        expect_elem_ok(f, mul(a, *one), qa, t + " P02 a*1");
        expect_elem_ok(f, mul(a, *zero), QPoly{}, t + " P03 a*0");
        expect_elem_ok(f, sub(a, a), QPoly{}, t + " P04 a-a");
        const auto na = take_opt_elem(neg(a), t + " neg a");
        if (na) {
          expect_elem_ok(f, add(a, *na), QPoly{}, t + " P05 a+(-a)");
          const auto nna = take_opt_elem(neg(*na), t + " neg neg a");
          if (nna) expect_elem_eq(f, *nna, qa, t + " P06 -(-a)");
        }
      }
      Element bc;
      if (take(add(b, c), bc, t + " b+c")) {
        expect_elem_ok(f, mul(a, bc), reference::mulmod(qa, reference::add(qb, qc), m),
                       t + " P11 distribute");
      }
      if (take(mul(a, b), v, t + " P09 ab") && take(mul(a, c), w, t + " P09 ac") &&
          take(add(v, w), v, t + " P09 ab+ac")) {
        Element bc2, lhs;
        if (take(add(b, c), bc2, t + " b+c (P11)") && take(mul(a, bc2), lhs, t + " P11 lhs"))
          expect_elem_eq(f, lhs, v.coefficients(), t + " P11");
      }
      // (a+b)^2, (a+b)^3 via pow vs oracle
      Element ab_sum;
      if (take(add(a, b), ab_sum, t + " a+b")) {
        expect_elem_ok(f, pow(ab_sum, 2), reference::powmod(reference::add(qa, qb), 2, m), t + " P14 (a+b)^2");
        expect_elem_ok(f, pow(ab_sum, 3), reference::powmod(reference::add(qa, qb), 3, m), t + " P15 (a+b)^3");
        // P13 (a+b)(a-b) == a^2 - b^2
        Element diff;
        if (take(sub(a, b), diff, t + " a-b") && take(mul(ab_sum, diff), v, t + " P13 lhs")) {
          Element a2, b2;
          if (take(pow(a, 2), a2, t + " a^2") && take(pow(b, 2), b2, t + " b^2") &&
              take(sub(a2, b2), w, t + " a^2-b^2"))
            expect_elem_eq(f, v, w.coefficients(), t + " P13");
        }
      }
      // --- inversion / division (P16-P25) ---
      Element inv_a;
      if (take(inv(a), inv_a, t + " inv a")) {
        expect_elem_ok(f, mul(a, inv_a), QPoly{R(1)}, t + " P16 a*inv(a)");
        const auto ref_inv_a = reference::inv(qa, m);
        check(ref_inv_a.has_value(), t + " oracle inv exists");
        if (ref_inv_a) expect_elem_eq(f, inv_a, *ref_inv_a, t + " oracle inv");
        const auto inv_inv = take_opt_elem(inv(inv_a), t + " inv inv a");
        if (inv_inv) expect_elem_eq(f, *inv_inv, qa, t + " P17 inv(inv(a))");
        Element neg_a;
        if (take(neg(a), neg_a, t + " neg a (inv)")) {
          const auto neg_inv = take_opt_elem(inv(neg_a), t + " inv -a");
          if (neg_inv) {
            const auto n_inv_a = take_opt_elem(neg(inv_a), t + " -inv a");
            if (n_inv_a) expect_elem_eq(f, *neg_inv, n_inv_a->coefficients(), t + " P22 inv(-a)");
          }
        }
      }
      if (take(div(a, b), v, t + " div")) {
        const auto ref_inv_b = reference::inv(qb, m);
        check(ref_inv_b.has_value(), t + " oracle inv(b) exists");
        if (ref_inv_b)
          expect_elem_eq(f, v, reference::mulmod(qa, *ref_inv_b, m), t + " oracle div");
        expect_elem_ok(f, mul(v, b), qa, t + " P20 (a/b)*b");
        const auto self_div = take_opt_elem(div(a, a), t + " a/a");
        if (self_div) expect_elem_eq(f, *self_div, QPoly{R(1)}, t + " P19 a/a");
      }
      Element ab_prod;
      if (take(mul(a, b), ab_prod, t + " a*b")) {
        Element inv_ab;
        if (take(inv(ab_prod), inv_ab, t + " inv(a*b)")) {
          Element ia, ib;
          if (take(inv(a), ia, t + " ia") && take(inv(b), ib, t + " ib") &&
              take(mul(ia, ib), v, t + " ia*ib"))
            expect_elem_eq(f, inv_ab, v.coefficients(), t + " P18 inv(a*b)");
        }
      }
      const auto ref_inv_a2 = reference::inv(qa, m);
      check(ref_inv_a2.has_value(), t + " oracle inv(a) for pow");
      if (ref_inv_a2)
        expect_elem_ok(f, pow(a, -2), reference::powmod(*ref_inv_a2, 2, m), t + " P23 pow(a,-2)");
      if (take(pow(a, 3), v, t + " P25 a^3") && take(pow(a, 2), w, t + " P25 a^2") &&
          take(mul(w, a), v, t + " P25 a^2*a")) {
        // pow(a, n+m) == pow(a,n) * pow(a,m) for n=2, m=1
        const auto p3 = take_opt_elem(pow(a, 3), t + " P25 pow3");
        if (p3) expect_elem_eq(f, *p3, v.coefficients(), t + " P25 pow(a,n+m)");
      }
      // --- trace / norm / minpoly (P26-P38) + oracle ---
      check(trace(a).ok && trace(a).value == reference::trace(qa, m), t + " P-oracle trace(a)");
      check(norm(a).ok && norm(a).value == reference::norm(qa, m), t + " P-oracle norm(a)");
      const auto mp_a = take_opt_qpoly(minpoly(a), t + " minpoly a");
      if (mp_a) {
        check(*mp_a == reference::minpoly(qa, m).value_or(QPoly{}), t + " P-oracle minpoly");
        check(mp_a->size() > 1 && (*mp_a).back() == R(1), t + " P36 minpoly monic");
        check((f.degree() % (mp_a->size() - 1)) == 0, t + " P35 deg minpoly | n");
        check(make_field(*mp_a).ok, t + " P37 minpoly irreducible");
        const auto ev = eval(*mp_a, a);
        check(ev.ok && ev.value.is_zero(), t + " P34 eval(minpoly,a) == 0");
        // P38: minpoly(a+q)(x) == minpoly(a)(x-q)
        Element aq;
        if (take(add(a, qe), aq, t + " a+q")) {
          const auto mp_aq = take_opt_qpoly(minpoly(aq), t + " minpoly a+q");
          if (mp_aq) check(*mp_aq == reference::shift(*mp_a, q), t + " P38 shift");
        }
      }
      check(trace(b).ok && trace(b).value == reference::trace(qb, m), t + " trace(b)");
      check(norm(b).ok && norm(b).value == reference::norm(qb, m), t + " norm(b)");
      if (take(mul(qe, a), v, t + " P27 q*a")) {
        check(trace(v).ok && trace(v).value == q * trace(a).value, t + " P27 trace(q*a)");
      }
      check(trace(qe).ok && trace(qe).value == R(static_cast<long long>(f.degree())) * q, t + " P28 trace(q)");
      Element ab_sum2;
      if (take(add(a, b), ab_sum2, t + " P26 sum")) {
        check(trace(ab_sum2).ok && trace(ab_sum2).value == trace(a).value + trace(b).value, t + " P26 trace(a+b)");
      }
      Element ab_prod2;
      if (take(mul(a, b), ab_prod2, t + " P29 prod")) {
        check(norm(ab_prod2).ok && norm(ab_prod2).value == norm(a).value * norm(b).value, t + " P29 norm(a*b)");
      }
      check(norm(qe).ok && norm(qe).value == reference::norm(QPoly{q}, m), t + " P31 oracle norm(q)");
      const auto pow_a = take_opt_elem(pow(a, 3), t + " pow a^3");
      if (pow_a)
        check(norm(*pow_a).ok && norm(*pow_a).value == reference::norm(qa, m) * reference::norm(qa, m) *
                                                          reference::norm(qa, m), t + " P33 norm(a^3)");
      (void)c; (void)d; (void)elem_is_zero;
    }
  }
  check(fields_ok == ALG_TEST_FIELD_COUNT, "prop all Eisenstein fields accepted");

  // Reducible by construction: product of two Eisenstein factors.
  for (const auto& degs : {std::pair<unsigned, unsigned>{1, 1}, {2, 2}, {2, 3}, {3, 3}, {2, 5}}) {
    const QPoly prod = reference::mul(eisenstein(rng, degs.first), eisenstein(rng, degs.second));
    const auto r = make_field(prod);
    check(!r.ok && r.error.code == ErrorCode::ReducibleModulus, "prop product of Eisenstein rejected");
    ++reducible_rejected;
  }
  check(reducible_rejected == 5, "prop reducible products rejected");

  // Metamorphic: generator change beta = u*alpha + v in Q(alpha^3=2).
  {
    const QPoly m_alpha = poly_i({-2, 0, 0, 1});
    Field fa;
    if (take(make_field(m_alpha), fa, "meta make_field alpha")) {
      for (const auto& uv : {std::pair<Rational, Rational>{R(1), R(0)},
                             {R(1), R(3)}, {R(2), R(1)}, {R(1), R(-2)}, {R(1, 2), R(1)}}) {
        const Rational u = uv.first, v = uv.second;
        // (t - v)^3 - 2u^3 = 0: already monic, no scaling.
        const QPoly m_beta{-v * v * v - R(2) * u * u * u, R(3) * v * v, -R(3) * v, R(1)};
        Field fb;
        if (!take(make_field(m_beta), fb, "meta make_field beta")) continue;
        const std::string tag = "meta u=" + u.numerator().to_decimal() + "/" + u.denominator().to_decimal() + " v=" + v.numerator().to_decimal() + "/" + v.denominator().to_decimal();
        // phi: alpha = (beta - v)/u substitution, expanded with reference mul.
        auto phi = [&](const QPoly& coeffs_alpha) -> std::optional<QPoly> {
          const QPoly step{-v / u, R(1) / u};  // (t - v)/u
          QPoly acc;
          for (std::size_t i = 0; i < coeffs_alpha.size(); ++i) {
            QPoly term{R(1)};
            for (std::size_t k = 0; k < i; ++k) term = reference::mul(term, step);
            if (acc.size() < term.size()) acc.resize(term.size());
            for (std::size_t j = 0; j < term.size(); ++j) acc[j] = acc[j] + coeffs_alpha[i] * term[j];
          }
          QPoly red = reference::rem(acc, m_beta);
          return red;
        };
        const QPoly qa{R(1), R(1), R(1)};  // 1 + alpha + alpha^2
        const QPoly qb{R(2), R(-1)};      // 2 - alpha
        const auto pa = phi(qa), pb = phi(qb);
        if (!pa || !pb) continue;
        Element ea, eb, fa_el, fb_el;
        if (!take(from_coefficients(fa, qa), ea, tag + " ea")) continue;
        if (!take(from_coefficients(fa, qb), eb, tag + " eb")) continue;
        if (!take(from_coefficients(fb, *pa), fa_el, tag + " phi a")) continue;
        if (!take(from_coefficients(fb, *pb), fb_el, tag + " phi b")) continue;
        Element s_a, s_b, p_a, p_b;
        if (take(add(ea, eb), s_a, tag + " add a") && take(add(fa_el, fb_el), s_b, tag + " add phi")) {
          const auto ps = phi(s_a.coefficients());
          if (ps) expect_elem_eq(fb, s_b, *ps, tag + " phi(add) == add(phi)");
        }
        if (take(mul(ea, eb), p_a, tag + " mul a") && take(mul(fa_el, fb_el), p_b, tag + " mul phi")) {
          const auto pp = phi(p_a.coefficients());
          if (pp) expect_elem_eq(fb, p_b, *pp, tag + " phi(mul) == mul(phi)");
        }
        Element ia, ib2;
        if (take(inv(ea), ia, tag + " inv a") && take(inv(fa_el), ib2, tag + " inv phi")) {
          const auto pi = phi(ia.coefficients());
          if (pi) expect_elem_eq(fb, ib2, *pi, tag + " phi(inv) == inv(phi)");
        }
        check(trace(ea).ok && trace(fa_el).ok && trace(ea).value == trace(fa_el).value,
              tag + " trace invariant");
        check(norm(ea).ok && norm(fa_el).ok && norm(ea).value == norm(fa_el).value,
              tag + " norm invariant");
        const auto mpa = take_opt_qpoly(minpoly(ea), tag + " minpoly a");
        const auto mpb = take_opt_qpoly(minpoly(fa_el), tag + " minpoly phi");
        if (mpa && mpb) check(*mpa == *mpb, tag + " minpoly invariant");
      }
    }
  }

  return 0;
}
SYM_MATH_REGISTER("algebraic_property", "algebraic", suite_algebraic_property);

}  // namespace
