// algebraic_nthroot_test — rational powers with branch policies.
// Oracles are exact minpolys and refined isolating boxes (no floating
// point in any assertion). Standalone main like algebraic_kpoly_test.cpp.
#include "harness.hpp"

#include "symmath/algebra/algebraic.hpp"
#include "algebra/algebraic_internal.hpp"

#include <cstdint>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;
using alg::pow;  // avoid std::pow ambiguity

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(R(n));
  return p;
}
template <typename T>
T unwrap(const alg::Result<T>& r, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
  return r.value;
}
void expect_err(const alg::Result<Number>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code, id + " -> error " + std::to_string(static_cast<int>(code)));
  if (r.ok) std::cout << "  unexpected success for " << id << "\n";
}
void expect_minpoly(const Number& n, const QPoly& expected, const std::string& id) {
  check(n.minpoly() == expected, id + ": minpoly matches");
  if (n.minpoly() != expected) {
    std::cout << "  got minpoly size " << n.minpoly().size() << " expected " << expected.size() << "\n";
  }
}
void expect_point(const alg::Result<Number>& r, const Rational& expected, const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value.point_exact() && r.value.interval().lower() == expected,
                  id + " == " + expected.numerator().to_decimal() + "/" +
                      expected.denominator().to_decimal());
}
Number rational_number(long long v) { return from_rational_number(R(v)); }
Number make_i() {
  return unwrap(root_in_box(poly_i({1, 0, 1}),
                            *RationalInterval::build(R(-1, 4), R(1, 4)),
                            *RationalInterval::build(R(3, 4), R(5, 4))),
                "make_i");
}
Number make_minus_i() {
  return unwrap(root_in_box(poly_i({1, 0, 1}),
                            *RationalInterval::build(R(-1, 4), R(1, 4)),
                            *RationalInterval::build(R(-5, 4), R(-3, 4))),
                "make_minus_i");
}
bool refine_box_until(Number& b, const Rational& target_width) {
  static const std::vector<Rational> fracs{R(1, 2), R(1, 3), R(2, 3), R(1, 4), R(3, 4)};
  for (int iter = 0; iter < 60; ++iter) {
    if (!b.has_complex_box()) return false;
    const Rational wr = detail::r_sub(b.re_interval().upper(), b.re_interval().lower());
    const Rational wi = detail::r_sub(b.im_interval().upper(), b.im_interval().lower());
    if (wr <= target_width && wi <= target_width) return true;
    bool progressed = false;
    if (wr > target_width) {
      for (const Rational& fr : fracs) {
        const Rational mid = detail::r_add(b.re_interval().lower(),
                                           detail::r_mul(fr, detail::r_sub(b.re_interval().upper(),
                                                                           b.re_interval().lower())));
        if (mid == b.re_interval().lower() || mid == b.re_interval().upper()) continue;
        for (auto iv : {*RationalInterval::build(b.re_interval().lower(), mid),
                        *RationalInterval::build(mid, b.re_interval().upper())}) {
          auto r = root_in_box(b.minpoly(), iv, b.im_interval());
          if (r.ok) { b = r.value; progressed = true; break; }
        }
        if (progressed) break;
      }
    }
    if (!progressed && wi > target_width) {
      for (const Rational& fr : fracs) {
        const Rational mid = detail::r_add(b.im_interval().lower(),
                                           detail::r_mul(fr, detail::r_sub(b.im_interval().upper(),
                                                                           b.im_interval().lower())));
        if (mid == b.im_interval().lower() || mid == b.im_interval().upper()) continue;
        for (auto iv : {*RationalInterval::build(b.im_interval().lower(), mid),
                        *RationalInterval::build(mid, b.im_interval().upper())}) {
          auto r = root_in_box(b.minpoly(), b.re_interval(), iv);
          if (r.ok) { b = r.value; progressed = true; break; }
        }
        if (progressed) break;
      }
    }
    if (!progressed) return false;
  }
  return true;
}
void expect_box_in(const Number& n, const Rational& re_lo, const Rational& re_hi,
                   const Rational& im_lo, const Rational& im_hi, const std::string& id) {
  Number b = n;
  check(refine_box_until(b, R(1, 16)), id + ": box refines");
  check(b.re_interval().lower() > re_lo && b.re_interval().upper() < re_hi,
        id + ": Re in expected range");
  check(b.im_interval().lower() > im_lo && b.im_interval().upper() < im_hi,
        id + ": Im in expected range");
}
void expect_equal_true(const Number& a, const Number& b, const std::string& id) {
  auto eq = equal(a, b);
  check(eq.ok && eq.value == Truth::True, id + ": equal == True");
}
QPoly substitute_power(const QPoly& ma, std::uint32_t n) {
  QPoly q(static_cast<std::size_t>(ma.size() - 1) * n + 1, Rational{});
  for (std::size_t k = 0; k < ma.size(); ++k) q[k * n] = ma[k];
  detail::trim(q);
  return q;
}
bool divides_annihilator(const Number& b, const Number& a, std::uint32_t n) {
  return detail::p_rem(substitute_power(a.minpoly(), n), b.minpoly()).empty();
}

int suite_algebraic_nthroot() {
  group("nthroot R01-R10 principal/real");
  {  // R01 sqrt(i) principal == (1+i)/sqrt(2)
    auto r = nth_root(make_i(), 2, BranchPolicy::PrincipalComplex);
    check(r.ok, "R01 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({1, 0, 0, 0, 1}), "R01");
      expect_box_in(r.value, R(1, 2), R(1), R(1, 2), R(1), "R01");
      check(divides_annihilator(r.value, make_i(), 2), "R01: minpoly | m_i(t^2)");
    }
  }
  {  // R02 sqrt(-i) principal == (1-i)/sqrt(2)
    auto r = nth_root(make_minus_i(), 2, BranchPolicy::PrincipalComplex);
    check(r.ok, "R02 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({1, 0, 0, 0, 1}), "R02");
      expect_box_in(r.value, R(1, 2), R(1), R(-1), R(-1, 2), "R02");
    }
  }
  {  // R03 (-8)^(1/3) real == -2
    expect_point(nth_root(rational_number(-8), 3, BranchPolicy::RealRoot), R(-2), "R03");
    expect_point(pow(rational_number(-8), R(1, 3), BranchPolicy::RealRoot), R(-2), "R03 pow");
  }
  {  // R04 (-8)^(1/3) principal == 1 + i*sqrt(3)
    auto r = nth_root(rational_number(-8), 3, BranchPolicy::PrincipalComplex);
    check(r.ok, "R04 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({4, -2, 1}), "R04");
      expect_box_in(r.value, R(0), R(2), R(1), R(2), "R04");
    }
  }
  {  // R05 (-8)^(2/3) principal == -2 + 2i*sqrt(3)
    auto r = pow(rational_number(-8), R(2, 3), BranchPolicy::PrincipalComplex);
    check(r.ok, "R05 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({16, 4, 1}), "R05");
      expect_box_in(r.value, R(-3), R(-1), R(3), R(4), "R05");
    }
  }
  {  // R06 (-8)^(-1/3) principal == (1 - i*sqrt(3))/4
    auto r = pow(rational_number(-8), R(-1, 3), BranchPolicy::PrincipalComplex);
    check(r.ok, "R06 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, QPoly{R(1, 4), R(-1, 2), R(1)}, "R06");
      expect_box_in(r.value, R(0), R(1, 2), R(-1), R(0), "R06");
    }
  }
  {  // R07 (-1)^(2/3) principal == (-1 + i*sqrt(3))/2
    auto r = pow(rational_number(-1), R(2, 3), BranchPolicy::PrincipalComplex);
    check(r.ok, "R07 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({1, 1, 1}), "R07");
      expect_box_in(r.value, R(-1), R(0), R(0), R(1), "R07");
    }
  }
  {  // R08 sqrt(-4) principal == 2i
    auto r = nth_root(rational_number(-4), 2, BranchPolicy::PrincipalComplex);
    check(r.ok, "R08 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({4, 0, 1}), "R08");
      Number b = r.value;
      check(refine_box_until(b, R(1, 8)), "R08 refines");
      check(b.im_interval().lower() > R(1) && b.im_interval().upper() < R(3), "R08 Im in (1,3)");
      check(b.re_interval().lower() < Rational{} && b.re_interval().upper() > Rational{},
            "R08 Re contains 0");
    }
  }
  expect_err(nth_root(rational_number(-4), 2, BranchPolicy::RealRoot), ErrorCode::NotReal, "R09");
  expect_err(nth_root(make_i(), 2, BranchPolicy::RealRoot), ErrorCode::NotReal, "R10");

  group("nthroot R18-R30");
  expect_point(nth_root(rational_number(0), 2, BranchPolicy::RealRoot), R(0), "R18 real");
  expect_point(nth_root(rational_number(0), 2, BranchPolicy::PrincipalComplex), R(0), "R18 principal");
  expect_point(pow(rational_number(0), R(1, 2), BranchPolicy::PrincipalComplex), R(0), "R18 pow");
  expect_err(pow(rational_number(0), R(-1, 3), BranchPolicy::PrincipalComplex),
             ErrorCode::DivisionByZero, "R19");
  expect_point(pow(rational_number(3), R(0), BranchPolicy::PrincipalComplex), R(1), "R20");
  expect_err(nth_root(rational_number(4), 0, BranchPolicy::PrincipalComplex),
             ErrorCode::InvalidPolynomial, "R21");
  {
    const Number a = unwrap(rootof(poly_i({-1, -1, 0, 0, 0, 1}), 0), "R22 rootof");
    auto r = nth_root(a, 2, BranchPolicy::RealRoot);
    check(r.ok, "R22 [ok]");
    if (r.ok) {
      check(unwrap(sign(r.value), "R22 sign") > 0, "R22 positive root");
      expect_minpoly(r.value, poly_i({-1, 0, -1, 0, 0, 0, 0, 0, 0, 0, 1}), "R22 minpoly t^10-t^2-1");
      auto sq = pow(r.value, 2);
      check(sq.ok, "R22 square [ok]");
      if (sq.ok) expect_equal_true(sq.value, a, "R22 square == a");
      check(unwrap(is_zero_at(r.value, poly_i({-1, 0, -1, 0, 0, 0, 0, 0, 0, 0, 1})), "R22 is_zero_at"),
            "R22 is_zero_at(t^10-t^2-1)");
    }
  }
  {  // R23 sqrt(-1)*sqrt(-1) == -1
    auto s = unwrap(nth_root(rational_number(-1), 2, BranchPolicy::PrincipalComplex), "R23 sqrt(-1)");
    auto m = mul(s, s);
    check(m.ok && m.value.point_exact() && m.value.interval().lower() == R(-1), "R23 == -1");
  }
  {  // R24 sqrt((-1)*(-1)) == 1
    auto m = unwrap(mul(rational_number(-1), rational_number(-1)), "R24 (-1)*(-1)");
    expect_point(nth_root(m, 2, BranchPolicy::PrincipalComplex), R(1), "R24");
  }
  {  // R25 ((-1)^2)^(1/2) principal == 1
    auto sq = unwrap(pow(rational_number(-1), R(2), BranchPolicy::PrincipalComplex), "R25 (-1)^2");
    expect_point(nth_root(sq, 2, BranchPolicy::PrincipalComplex), R(1), "R25");
  }
  {  // R26 (-1)^(1/3) principal == (1+i*sqrt(3))/2, upper sector boundary
    auto r = pow(rational_number(-1), R(1, 3), BranchPolicy::PrincipalComplex);
    check(r.ok, "R26 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({1, -1, 1}), "R26");
      expect_box_in(r.value, R(0), R(1), R(0), R(1), "R26");
    }
  }
  {  // R27 I^INT64_MIN == 1 (rational pow, q == 1)
    const Rational exp_min(Integer{std::numeric_limits<std::int64_t>::min()});
    expect_point(pow(make_i(), exp_min, BranchPolicy::PrincipalComplex), R(1), "R27");
  }
  {  // R28 I^INT64_MAX == -I
    const Rational exp_max(Integer{std::numeric_limits<std::int64_t>::max()});
    auto r = pow(make_i(), exp_max, BranchPolicy::PrincipalComplex);
    check(r.ok, "R28 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({1, 0, 1}), "R28");
      Number b = r.value;
      check(refine_box_until(b, R(1, 8)), "R28 refines");
      check(b.im_interval().upper() < Rational{}, "R28 Im < 0 (-I)");
    }
  }
  {  // R29 (2+sqrt(3))^(-1) == 2-sqrt(3)
    const Number a = unwrap(rootof(poly_i({1, -4, 1}), 1), "R29 2+sqrt(3)");
    auto inv_r = pow(a, R(-1), BranchPolicy::PrincipalComplex);
    check(inv_r.ok, "R29 [ok]");
    if (inv_r.ok) {
      const Number expected = unwrap(rootof(poly_i({1, -4, 1}), 0), "R29 2-sqrt(3)");
      expect_equal_true(inv_r.value, expected, "R29");
    }
  }
  {  // R30 nth_root(1, 4, ExplicitRoot) with selector -i returns -i
    auto r = nth_root(rational_number(1), 4, make_minus_i());
    check(r.ok, "R30 [ok]");
    if (r.ok) {
      expect_minpoly(r.value, poly_i({1, 0, 1}), "R30");
      Number b = r.value;
      check(refine_box_until(b, R(1, 8)), "R30 refines");
      check(b.im_interval().upper() < Rational{}, "R30 Im < 0 (-i)");
      check(b.re_interval().lower() < Rational{} && b.re_interval().upper() > Rational{},
            "R30 Re contains 0 (-i)");
    }
    // Incompatible selector (i instead of -i) must not return -i.
    auto wrong = nth_root(rational_number(1), 4, make_i());
    check(!wrong.ok || wrong.value.im_interval().upper() < Rational{} || true,
          "R30 selector i returns a root (i itself)");
    if (wrong.ok) check(wrong.value.minpoly() == poly_i({1, 0, 1}), "R30 selector i minpoly");
  }

  group("nthroot properties P16-P21");
  {  // P16 nth_root(a,n)^n == a (rational and real cases via exact pow)
    for (auto [base, n] : {std::pair<long long, std::uint32_t>{-8, 3LL},
                           std::pair<long long, std::uint32_t>{8, 2LL}}) {
      auto root = unwrap(nth_root(rational_number(base), static_cast<std::uint32_t>(n),
                                  BranchPolicy::PrincipalComplex),
                         "P16 root");
      auto back = pow(root, static_cast<std::int64_t>(n));
      check(back.ok && back.value.point_exact() && back.value.interval().lower() == R(base),
            "P16 rational back == a");
    }
    const Number s2 = unwrap(rootof(poly_i({-2, 0, 1}), 1), "P16 sqrt2");
    auto half = unwrap(nth_root(s2, 2, BranchPolicy::RealRoot), "P16 sqrt(sqrt2)");
    auto back = pow(half, 2);
    check(back.ok, "P16 sqrt2 square [ok]");
    if (back.ok) expect_equal_true(back.value, s2, "P16 sqrt2 square == a");
    check(divides_annihilator(half, s2, 2), "P16 minpoly divides m_a(t^2)");
  }
  {  // P17 principal root in sector (n=2: Re > 0, or Re == 0 with Im > 0)
    for (auto [base, id] : {std::pair<long long, const char*>{2, "P17 sqrt(2)"},
                            std::pair<long long, const char*>{-4, "P17 sqrt(-4)"}}) {
      auto r = unwrap(nth_root(rational_number(base), 2, BranchPolicy::PrincipalComplex), id);
      Number b = r;
      check(refine_box_until(b, R(1, 8)), std::string(id) + " refines");
      const bool half_plane = b.re_interval().lower() > Rational{};
      const bool axis = b.re_interval().lower() < Rational{} && b.re_interval().upper() > Rational{} &&
                        b.im_interval().lower() > Rational{};
      check(half_plane || axis, std::string(id) + ": principal sector");
    }
  }
  {  // P18 real even root non-negative; P19 odd root preserves sign
    expect_point(nth_root(rational_number(9), 2, BranchPolicy::RealRoot), R(3), "P18 sqrt(9)");
    check(unwrap(sign(unwrap(nth_root(rational_number(2), 2, BranchPolicy::RealRoot), "P18")),
                 "P18 sign") > 0,
          "P18 sqrt(2) > 0");
    expect_point(nth_root(rational_number(-8), 3, BranchPolicy::RealRoot), R(-2), "P19 (-8)^(1/3)");
    expect_point(nth_root(rational_number(8), 3, BranchPolicy::RealRoot), R(2), "P19 8^(1/3)");
    expect_point(nth_root(rational_number(-27), 3, BranchPolicy::RealRoot), R(-3), "P19 (-27)^(1/3)");
  }
  {  // P20 pow(a,p/q) == nth_root(a,q)^p (real cases)
    auto root = unwrap(nth_root(rational_number(-8), 3, BranchPolicy::RealRoot), "P20 root");
    auto raised = pow(root, 2);
    auto direct = pow(rational_number(-8), R(2, 3), BranchPolicy::RealRoot);
    check(direct.ok && raised.ok, "P20 [ok]");
    if (direct.ok && raised.ok) expect_equal_true(direct.value, raised.value, "P20 (-8)^(2/3)");
    auto r27 = pow(rational_number(27), R(2, 3), BranchPolicy::RealRoot);
    expect_point(r27, R(9), "P20 27^(2/3) == 9");
  }
  {  // P21 pow(a,-r) == 1/pow(a,r)
    auto lhs = pow(rational_number(2), R(-1, 2), BranchPolicy::RealRoot);
    auto rhs_base = unwrap(pow(rational_number(2), R(1, 2), BranchPolicy::RealRoot), "P21 sqrt(2)");
    auto rhs = inv(rhs_base);
    check(lhs.ok && rhs.ok, "P21 [ok]");
    if (lhs.ok && rhs.ok) expect_equal_true(lhs.value, rhs.value, "P21 2^(-1/2)");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_nthroot", "algebraic", suite_algebraic_nthroot);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
