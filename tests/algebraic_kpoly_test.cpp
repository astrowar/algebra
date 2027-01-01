// algebraic_kpoly_test — Phase D of
// docs/symmath_v2_extensoes_algebricas_exatas.md (spec 11.1 D01–D20
// subset over K=Q(sqrt(2)), and 11.2 D29–D34 / D45 cyclotomics).
// Oracles are EXACT coefficient vectors / statuses, computed by hand;
// production code contains no case tables. Standalone `main` so the
// file also compiles on its own (the supervisor wires the CMake target).
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;
using alg::pow;  // avoid std::pow ambiguity

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
Rational RI(long long n) { return Rational{Integer{n}}; }
QPoly poly(std::initializer_list<long long> cs) {
  QPoly p;
  auto it = cs.begin();
  for (; it != cs.end() && it + 1 != cs.end(); it += 2) p.push_back(R(*it, *(it + 1)));
  return p;
}
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(RI(n));
  return p;
}
template <typename T>
T unwrap(const alg::Result<T>& r, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message
                       << "\n";
  return r.value;
}
Field field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds");
  return r.value;
}
Element elem(const Field& f, const QPoly& coeffs) {
  return unwrap(from_coefficients(f, coeffs), "from_coefficients");
}
Element gen(const Field& f) { return unwrap(generator(f), "generator"); }
Element rat(const Field& f, const Rational& r) { return unwrap(from_rational(f, r), "from_rational"); }

// Build a KPoly whose coefficients are given by their theta-coefficient
// vectors (ascending QPolys).
KPoly KP(const Field& f, std::initializer_list<QPoly> cs) {
  KPoly p;
  for (const QPoly& c : cs) p.push_back(elem(f, c));
  while (!p.empty() && p.back().is_zero()) p.pop_back();
  return p;
}
bool elem_eq(const Element& a, const Element& b) {
  return a.field().modulus() == b.field().modulus() && a.coefficients() == b.coefficients();
}
bool kpoly_eq(const KPoly& a, const KPoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!elem_eq(a[i], b[i])) return false;
  return true;
}
void expect_kpoly(const KPoly& got, const KPoly& expected, const std::string& id) {
  check(kpoly_eq(got, expected), id + ": polynomial matches");
  if (!kpoly_eq(got, expected))
    std::cout << "  sizes got " << got.size() << " expected " << expected.size() << "\n";
}
void expect_kpoly_result(const alg::Result<KPoly>& r, const KPoly& expected, const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) expect_kpoly(r.value, expected, id);
}

// ---- test-local KPoly arithmetic (verification only, via public API) ----
KPoly t_add(const KPoly& a, const KPoly& b) {
  KPoly out(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (i < a.size() && i < b.size())
      out[i] = unwrap(add(a[i], b[i]), "t_add");
    else if (i < a.size())
      out[i] = a[i];
    else
      out[i] = b[i];
  }
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
KPoly t_mul(const KPoly& a, const KPoly& b) {
  if (a.empty() || b.empty()) return {};
  const Field& f = a[0].field();
  KPoly out(a.size() + b.size() - 1, unwrap(zero(f), "t_mul zero"));
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = unwrap(add(out[i + j], unwrap(mul(a[i], b[j]), "t_mul mul")), "t_mul add");
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
KPoly t_pow(KPoly base, std::uint32_t e) {
  if (base.empty()) return {};
  KPoly result{unwrap(one(base[0].field()), "t_pow one")};
  for (std::uint32_t i = 0; i < e; ++i) result = t_mul(result, base);
  return result;
}
bool is_one_elem(const Element& e) { return e.coefficients() == QPoly{Rational{1}}; }
bool is_monic(const KPoly& p) { return !p.empty() && is_one_elem(p.back()); }
bool has_factor(const Factorization& fac, const KPoly& expected_poly, std::uint32_t mult,
                bool proven) {
  for (const Factor& f : fac.factors)
    if (f.multiplicity == mult && f.proven_irreducible == proven && kpoly_eq(f.poly, expected_poly))
      return true;
  return false;
}
void expect_reconstruction(const Factorization& fac, const KPoly& input, const std::string& id) {
  KPoly recon{KPoly{fac.unit}.front()};
  // Build recon as the unit as a constant polynomial.
  recon = KPoly{fac.unit};
  for (const Factor& f : fac.factors) recon = t_mul(recon, t_pow(f.poly, f.multiplicity));
  check(kpoly_eq(recon, input), id + ": reconstruction unit * prod(factor^mult) == input");
}

int suite_algebraic_kpoly() {
  const Field K = field_ok(poly_i({-2, 0, 1}), "K=Q(sqrt(2))");
  const Element a = gen(K);  // sqrt(2)
  const KPoly X_a = KP(K, {poly_i({0, -1}), poly_i({1})});        // x - a
  const KPoly X_pa = KP(K, {poly_i({0, 1}), poly_i({1})});        // x + a
  const KPoly X1 = KP(K, {poly_i({-1}), poly_i({1})});            // x - 1
  const KPoly Xp1 = KP(K, {poly_i({1}), poly_i({1})});            // x + 1
  const KPoly X2 = KP(K, {poly_i({2}), poly_i({1})});             // x + 2
  const KPoly x2m2 = KP(K, {poly_i({-2}), poly_i({0}), poly_i({1})});  // x^2 - 2

  group("kpoly divrem D13-D15");
  {  // D13: divrem(x^3 - 2x + 1, x - a) = (x^2 + a x, 1)
    const KPoly dividend = KP(K, {poly_i({1}), poly_i({-2}), poly_i({0}), poly_i({1})});
    const auto dr = unwrap(divrem(dividend, X_a), "D13 divrem");
    expect_kpoly(dr.quotient, KP(K, {poly_i({0}), poly_i({0, 1}), poly_i({1})}), "D13 quotient x^2+a*x");
    expect_kpoly(dr.remainder, KP(K, {poly_i({1})}), "D13 remainder 1");
    check(kpoly_eq(t_add(t_mul(dr.quotient, X_a), dr.remainder), dividend), "D13 q*b+r == a");
  }
  {  // D14: divrem(x^2+1, a x + 1) = ((a/2) x - 1/2, 3/2)
    const KPoly dividend = KP(K, {poly_i({1}), poly_i({0}), poly_i({1})});
    const KPoly divisor = KP(K, {poly_i({1}), poly_i({0, 1})});
    const auto dr = unwrap(divrem(dividend, divisor), "D14 divrem");
    expect_kpoly(dr.quotient, KP(K, {poly({-1, 2}), poly({0, 1, 1, 2})}), "D14 quotient (a/2)x-1/2");
    expect_kpoly(dr.remainder, KP(K, {poly({3, 2})}), "D14 remainder 3/2");
    check(kpoly_eq(t_add(t_mul(dr.quotient, divisor), dr.remainder), dividend), "D14 q*b+r == a");
  }
  {  // D15: division by the zero polynomial
    const auto bad = divrem(x2m2, KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::DivisionByZero, "D15 divrem(p,0) DivisionByZero");
    const auto bad2 = divrem(KPoly{}, KPoly{});
    check(!bad2.ok && bad2.error.code == ErrorCode::DivisionByZero, "D15 divrem(0,0) DivisionByZero");
    const auto zero_num = unwrap(divrem(KPoly{}, X_a), "divrem(0, x-a)");
    check(zero_num.quotient.empty() && zero_num.remainder.empty(), "divrem(0,b) == (0,0)");
    const auto exact = unwrap(divrem(x2m2, X_a), "divrem(x^2-2, x-a)");
    expect_kpoly(exact.quotient, X_pa, "divrem(x^2-2,x-a) quotient x+a");
    check(exact.remainder.empty(), "divrem(x^2-2,x-a) remainder 0");
    {  // deg(a) < deg(b): quotient 0, remainder a (regression: size underflow)
      const auto low = unwrap(divrem(X_a, x2m2), "divrem(x-a, x^2-2)");
      check(low.quotient.empty() && kpoly_eq(low.remainder, X_a),
            "divrem with deg(a)<deg(b) == (0, a)");
      expect_kpoly_result(gcd(X_a, x2m2), X_a, "gcd(x-a, x^2-2) == x-a (deg a < deg b)");
    }
    const auto by_const = unwrap(divrem(KP(K, {poly_i({2}), poly_i({2})}), KP(K, {poly_i({2})})),
                                 "divrem by constant");
    expect_kpoly(by_const.quotient, Xp1, "divrem(2x+2, 2) == x+1");
    check(by_const.remainder.empty(), "divrem by constant remainder 0");
  }
  {  // Mixed fields are rejected, never coerced silently.
    const Field K3 = field_ok(poly_i({-3, 0, 1}), "K3=Q(sqrt(3))");
    const auto bad = divrem(X_a, KP(K3, {poly_i({0, -1}), poly_i({1})}));
    check(!bad.ok && bad.error.code == ErrorCode::DomainMismatch, "divrem DomainMismatch across fields");
    const auto bad_gcd = gcd(X_a, KP(K3, {poly_i({0, -1}), poly_i({1})}));
    check(!bad_gcd.ok && bad_gcd.error.code == ErrorCode::DomainMismatch, "gcd DomainMismatch across fields");
  }

  group("kpoly gcd D09-D12");
  expect_kpoly_result(gcd(x2m2, X_a), X_a, "D09 gcd(x^2-2, x-a) == x-a");
  {  // D10: gcd((x-a)^3 (x+1), (x-a)^2 (x+2)) == (x-a)^2
    const KPoly lhs = t_mul(t_pow(X_a, 3), Xp1);
    const KPoly rhs = t_mul(t_pow(X_a, 2), X2);
    expect_kpoly_result(gcd(lhs, rhs), t_pow(X_a, 2), "D10 gcd multiplicities (x-a)^2");
  }
  {  // D11: gcd(0, 2x - 2a) == x - a (monic normalization)
    expect_kpoly_result(gcd(KPoly{}, KP(K, {poly_i({0, -2}), poly_i({2})})), X_a,
                        "D11 gcd(0, 2x-2a) == x-a");
    expect_kpoly_result(gcd(KP(K, {poly_i({2}), poly_i({2})}), KP(K, {poly_i({4}), poly_i({4})})), Xp1,
                        "gcd(2x+2, 4x+4) == x-1 (monic)");
  }
  {  // D12: conjugates are coprime
    expect_kpoly_result(gcd(X_a, X_pa), KP(K, {poly_i({1})}), "D12 gcd(x-a, x+a) == 1");
    const auto bad = gcd(KPoly{}, KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "gcd(0,0) InvalidPolynomial");
    expect_kpoly_result(gcd(KP(K, {poly_i({-3}), poly_i({0}), poly_i({1})}), x2m2), KP(K, {poly_i({1})}),
                        "gcd(x^2-3, x^2-2) == 1");
  }

  group("kpoly xgcd D16-D17");
  const auto check_xgcd = [&](const KPoly& p, const KPoly& q, const KPoly& expected_gcd,
                              const std::string& id) {
    const auto xr = unwrap(xgcd(p, q), id + " xgcd");
    expect_kpoly(xr.gcd, expected_gcd, id + " gcd");
    check(is_monic(xr.gcd), id + " gcd is monic");
    check(kpoly_eq(t_add(t_mul(xr.s, p), t_mul(xr.t, q)), xr.gcd), id + " Bezout s*a + t*b == gcd");
  };
  check_xgcd(x2m2, X_a, X_a, "D16 xgcd(x^2-2, x-a)");
  check_xgcd(X_a, X_pa, KP(K, {poly_i({1})}), "D17 xgcd(x-a, x+a) gcd 1");
  {  // xgcd(0, 2x-2a): gcd x-a, s == 0, t == 1/2
    const auto xr = unwrap(xgcd(KPoly{}, KP(K, {poly_i({0, -2}), poly_i({2})})), "xgcd(0, 2x-2a)");
    expect_kpoly(xr.gcd, X_a, "xgcd(0, 2x-2a) gcd");
    check(xr.s.empty(), "xgcd(0, b) s == 0");
    expect_kpoly(xr.t, KP(K, {poly({1, 2})}), "xgcd(0, 2x-2a) t == 1/2");
  }
  {  // Coprime pair with a quadratic and a linear factor
    const auto xr = unwrap(xgcd(KP(K, {poly_i({1}), poly_i({0}), poly_i({1})}), X_a), "xgcd(x^2+1, x-a)");
    expect_kpoly(xr.gcd, KP(K, {poly_i({1})}), "xgcd(x^2+1, x-a) gcd 1");
    check(kpoly_eq(t_add(t_mul(xr.s, KP(K, {poly_i({1}), poly_i({0}), poly_i({1})})), t_mul(xr.t, X_a)),
                   xr.gcd),
          "xgcd(x^2+1, x-a) Bezout certificate");
  }
  { const auto bad = xgcd(KPoly{}, KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "xgcd(0,0) InvalidPolynomial"); }

  group("kpoly factor D01-D08 subset");
  {  // D02: factor(x^2 - 2) over Q(sqrt(2)) splits completely
    const auto fac = unwrap(factor(x2m2), "D02 factor(x^2-2)");
    check(fac.status == FactorStatus::Complete, "D02 status Complete");
    check(elem_eq(fac.unit, rat(K, R(1))), "D02 unit 1");
    check(fac.factors.size() == 2 && has_factor(fac, X_a, 1, true) && has_factor(fac, X_pa, 1, true),
          "D02 factors (x-a)(x+a), both proven linear");
    expect_reconstruction(fac, x2m2, "D02");
  }
  {  // D06: unit 3 and multiplicities 3 and 2
    const KPoly input = t_mul(KP(K, {poly_i({3})}), t_mul(t_pow(X_a, 3), t_pow(X_pa, 2)));
    const auto fac = unwrap(factor(input), "D06 factor");
    check(fac.status == FactorStatus::Complete, "D06 status Complete");
    check(elem_eq(fac.unit, rat(K, R(3))), "D06 unit 3");
    check(fac.factors.size() == 2 && has_factor(fac, X_a, 3, true) && has_factor(fac, X_pa, 2, true),
          "D06 multiplicities 3 and 2");
    expect_reconstruction(fac, input, "D06");
  }
  {  // D01 over Q (degree-1 field): no root in Q -> honest Partial, never Complete
    const Field Q = field_ok(poly_i({-1, 1}), "Q as t-1 field");
    const KPoly over_q = KP(Q, {poly_i({-2}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor(over_q), "D01 factor(x^2-2) over Q");
    check(fac.status == FactorStatus::Partial, "D01 status Partial (no root in Q)");
    check(fac.factors.size() == 1 && !fac.factors[0].proven_irreducible &&
              kpoly_eq(fac.factors[0].poly, over_q),
          "D01 residual x^2-2 unproved");
    expect_reconstruction(fac, over_q, "D01");
  }
  {  // D03: x^4 - 2 has no root in Q(sqrt(2)) -> Partial residual
    const KPoly input = KP(K, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor(input), "D03 factor(x^4-2)");
    check(fac.status == FactorStatus::Partial, "D03 status Partial");
    check(fac.factors.size() == 1 && !fac.factors[0].proven_irreducible && fac.factors[0].multiplicity == 1 &&
              kpoly_eq(fac.factors[0].poly, input),
          "D03 residual x^4-2 (not claimed irreducible)");
    expect_reconstruction(fac, input, "D03");
  }
  {  // D04: x^4 + 1 over Q(sqrt(2)) has no linear factor -> Partial
    const KPoly input = KP(K, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor(input), "D04 factor(x^4+1)");
    check(fac.status == FactorStatus::Partial, "D04 status Partial");
    check(fac.factors.size() == 1 && !fac.factors[0].proven_irreducible,
          "D04 residual x^4+1 unproved");
    expect_reconstruction(fac, input, "D04");
  }
  {  // D07: x^2 - 3 irreducible-looking over Q(sqrt(2)) but unproved -> Partial
    const KPoly input = KP(K, {poly_i({-3}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor(input), "D07 factor(x^2-3)");
    check(fac.status == FactorStatus::Partial, "D07 status Partial (no promotion to Q(sqrt(3)))");
    expect_reconstruction(fac, input, "D07");
  }
  {  // Linear factors with rational roots in K
    const auto fac = unwrap(factor(KP(K, {poly_i({-1}), poly_i({0}), poly_i({1})})), "factor(x^2-1)");
    check(fac.status == FactorStatus::Complete && fac.factors.size() == 2 &&
              has_factor(fac, X1, 1, true) && has_factor(fac, Xp1, 1, true),
          "factor(x^2-1) == (x-1)(x+1) Complete");
    const auto lin = unwrap(factor(KP(K, {poly_i({0, -2}), poly_i({2})})), "factor(2x-2a)");
    check(lin.status == FactorStatus::Complete && elem_eq(lin.unit, rat(K, R(2))) &&
              lin.factors.size() == 1 && kpoly_eq(lin.factors[0].poly, X_a),
          "factor(2x-2a) == 2 * (x-a)");
    const auto constant = unwrap(factor(KP(K, {poly_i({5})})), "factor(5)");
    check(constant.status == FactorStatus::Complete && constant.factors.empty() &&
              elem_eq(constant.unit, rat(K, R(5))),
          "factor(constant) Complete, unit only");
    const auto bad = factor(KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "factor(0) InvalidPolynomial");
    const auto multi = unwrap(factor(t_mul(t_pow(X1, 2), X2)), "factor((x-1)^2 (x+2))");
    check(multi.status == FactorStatus::Complete && has_factor(multi, X1, 2, true) &&
              has_factor(multi, X2, 1, true),
          "factor((x-1)^2 (x+2)) multiplicities");
    expect_reconstruction(multi, t_mul(t_pow(X1, 2), X2), "factor multiplicities");
  }
  {  // Three distinct linear factors, including 2a
    const KPoly input = t_mul(t_mul(X_a, Xp1), KP(K, {poly_i({0, -2}), poly_i({1})}));  // (x-a)(x+1)(x-2a)
    const auto fac = unwrap(factor(input), "factor three linear");
    check(fac.status == FactorStatus::Complete && fac.factors.size() == 3,
          "factor((x-a)(x+1)(x-2a)) Complete with 3 factors");
    check(has_factor(fac, KP(K, {poly_i({0, -2}), poly_i({1})}), 1, true),
          "factor includes (x-2a)");
    expect_reconstruction(fac, input, "factor three linear");
  }
  {  // Pure power: Yun descent must terminate with one factor, multiplicity 5
    const KPoly p5 = t_pow(X_a, 5);
    const auto fac = unwrap(factor(p5), "factor((x-a)^5)");
    check(fac.status == FactorStatus::Complete && fac.factors.size() == 1 &&
              has_factor(fac, X_a, 5, true),
          "factor((x-a)^5) Complete, multiplicity 5");
    expect_reconstruction(fac, p5, "factor((x-a)^5)");
  }
  {  // Degree-3 field: x^3 - 2 over Q(cuberoot(2)) has one linear factor, one residual
    const Field K3 = field_ok(poly_i({-2, 0, 0, 1}), "K=Q(cuberoot(2))");
    const KPoly input = KP(K3, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor(input), "factor(x^3-2) over Q(cuberoot(2))");
    check(fac.status == FactorStatus::Partial, "factor(x^3-2) over K3 Partial (one residual)");
    std::size_t proven_count = 0;
    for (const Factor& f : fac.factors)
      if (f.proven_irreducible) ++proven_count;
    check(fac.factors.size() == 2 && proven_count == 1,
          "factor(x^3-2) one proven linear + one unproved residual");
    const KPoly linear = KP(K3, {poly_i({0, -1}), poly_i({1})});
    check(has_factor(fac, linear, 1, true), "factor(x^3-2) includes (x-a)");
    expect_reconstruction(fac, input, "factor(x^3-2) over K3");
  }
  return 0;
}

void expect_qpoly(const alg::Result<QPoly>& r, const QPoly& expected, const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value == expected, id + ": coefficients match");
  if (r.ok && r.value != expected) {
    std::cout << "  got size " << r.value.size() << " expected " << expected.size() << "\n";
  }
}

int suite_algebraic_cyclotomic() {
  group("cyclotomic D29-D34 D45");
  expect_qpoly(cyclotomic(1), poly_i({-1, 1}), "D29 cyclotomic(1) == t-1");
  expect_qpoly(cyclotomic(2), poly_i({1, 1}), "D30 cyclotomic(2) == t+1");
  expect_qpoly(cyclotomic(8), poly_i({1, 0, 0, 0, 1}), "D31 cyclotomic(8) == t^4+1");
  expect_qpoly(cyclotomic(12), poly_i({1, 0, -1, 0, 1}), "D32 cyclotomic(12) == t^4-t^2+1");
  expect_qpoly(cyclotomic(15), poly_i({1, -1, 0, 1, -1, 1, 0, -1, 1}),
               "D33 cyclotomic(15)");
  expect_qpoly(cyclotomic(3), poly_i({1, 1, 1}), "cyclotomic(3) == t^2+t+1");
  expect_qpoly(cyclotomic(4), poly_i({1, 0, 1}), "cyclotomic(4) == t^2+1");
  expect_qpoly(cyclotomic(6), poly_i({1, -1, 1}), "cyclotomic(6) == t^2-t+1");
  expect_qpoly(cyclotomic(7), poly_i({1, 1, 1, 1, 1, 1, 1}), "cyclotomic(7) == sum t^j");
  {  // D34: Phi_105 degree 48, coeff of t^7 is -2
    const auto r = unwrap(cyclotomic(105), "D34 cyclotomic(105)");
    check(r.size() == 49 && r.back() == RI(1) && r[0] == RI(1), "D34 Phi_105 monic, degree 48, constant 1");
    check(r.size() == 49 && r[7] == RI(-2), "D34 Phi_105 coefficient of t^7 == -2");
    bool all_integers = true;
    for (const Rational& c : r) all_integers = all_integers && c.denominator() == Integer{1};
    check(all_integers, "D34 Phi_105 has integer coefficients");
    // Independent identity: product over d | 105 of Phi_d == t^105 - 1.
    std::vector<Integer> product{Integer{1}};
    for (std::uint32_t d : {1u, 3u, 5u, 7u, 15u, 21u, 35u, 105u}) {
      const QPoly pd = unwrap(cyclotomic(d), "D34 divisor Phi");
      std::vector<Integer> next(product.size() + pd.size() - 1, Integer{0});
      for (std::size_t i = 0; i < product.size(); ++i)
        for (std::size_t j = 0; j < pd.size(); ++j)
          next[i + j] = next[i + j] + product[i] * pd[j].numerator();
      product = std::move(next);
    }
    check(product.size() == 106 && product[0] == Integer{-1} && product[105] == Integer{1} &&
              std::all_of(product.begin() + 1, product.begin() + 105,
                          [](const Integer& c) { return c.is_zero(); }),
          "D34 product_{d|105} Phi_d == t^105 - 1");
  }
  {  // D45: minpoly of exp(2 pi I / 17) is Phi_17 = sum_{j=0}^{16} t^j
    const auto r = unwrap(cyclotomic(17), "D45 cyclotomic(17)");
    check(r.size() == 17 && std::all_of(r.begin(), r.end(), [](const Rational& c) { return c == RI(1); }),
          "D45 Phi_17 == sum_{j=0}^{16} t^j");
  }
  {  // Error handling and degree limits
    const auto bad = cyclotomic(0);
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "cyclotomic(0) InvalidPolynomial");
    Limits tight;
    tight.max_degree = 4;
    const auto over = cyclotomic(105, tight);
    check(!over.ok && over.error.code == ErrorCode::BudgetExceeded,
          "cyclotomic(105) with max_degree=4 BudgetExceeded");
    check(cyclotomic(6, tight).ok, "cyclotomic(6) within max_degree=4");
  }
  group("root_of_unity unsupported (Phase C)");
  for (const auto& [n, k] : {std::pair<std::uint32_t, std::int64_t>{12, 4},
                             {7, 0}, {7, -1}, {0, 1}}) {
    const auto r = root_of_unity(n, k);
    check(!r.ok && r.error.code == ErrorCode::Unsupported,
          "root_of_unity(" + std::to_string(n) + "," + std::to_string(k) + ") Unsupported (Phase C)");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_kpoly", "algebraic", suite_algebraic_kpoly);
SYM_MATH_REGISTER("algebraic_cyclotomic", "algebraic", suite_algebraic_cyclotomic);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
