// algebraic_expression_spec_test — integration of the Number-level
// nth_root/pow branch policies into the expression layer
// (src/algebra/algebraic_expression.cpp, branch v2).
//
// Build (prescribed line; algebraic_nthroot.cpp is linked
// explicitly because it is not in CMakeLists.txt):
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_expression_spec_test.cpp \
//     src/algebra/algebraic_expression.cpp src/algebra/algebraic_nthroot.cpp \
//     -Lbuild-v2 -lsymmath -o /tmp/expr_spec
//
// Per-case PASS/FAIL is printed for every case (like the audit
// test) in addition to the harness check() accounting.
//
// Branch-policy convention asserted here (documented in
// algebraic_expression.cpp):
//   * to_algebraic Pow with provably real base and odd denominator
//     uses RealRoot (DEC-02): (-8)^(1/3) == -2, (-1)^(2/3) == 1.
//   * Otherwise (complex base, or even denominator) to_algebraic
//     uses PrincipalComplex: sqrt(i), sqrt(-i), (-1)^(1/4),
//     sqrt(-4) == 2*I.
//   * The principal values of negative real bases with odd q
//     (R04-R07, R26 below) are asserted at the Number level with
//     pow(Number, Rational, PrincipalComplex) directly, where the
//     policy is explicit. R09/R10 assert RealRoot domain errors at
//     the Number level.
// Oracles are exact minpolys and refined isolating boxes (no
// floating point in any assertion).
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>
#include <symmath/core/constants.hpp>
#include "algebra/algebraic_internal.hpp"

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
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
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(R(n));
  return p;
}
Expression sq(Expression x) { return ::symmath::sqrt(x); }
Expression pow_r(Expression base, long long p, long long q) {
  return ::symmath::make_pow(base, ::symmath::rational(p, q));
}
template <typename T>
T unwrap(const alg::Result<T>& r, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
  return r.value;
}
void report(bool ok, const std::string& id, const std::string& detail) {
  std::cout << "  " << (ok ? "PASS" : "FAIL") << "  " << id << "  " << detail << "\n";
}
bool check_minpoly_expr(const Expression& e, const QPoly& expected, const std::string& id) {
  const auto r = to_algebraic(e);
  const bool ok = r.ok && r.value.minpoly() == expected;
  report(ok, id, "to_algebraic minpoly" + (r.ok ? " deg " + std::to_string(r.value.minpoly().size() - 1)
                                              : " [error " + std::to_string(static_cast<int>(r.error.code)) + "]"));
  if (r.ok && !ok) {
    std::cout << "    got:";
    for (const auto& c : r.value.minpoly()) std::cout << " " << c.numerator().to_decimal() << "/"
                                                      << c.denominator().to_decimal();
    std::cout << "\n    expected:";
    for (const auto& c : expected) std::cout << " " << c.numerator().to_decimal() << "/"
                                             << c.denominator().to_decimal();
    std::cout << "\n";
  }
  check(ok, id + ": minpoly matches");
  return ok;
}
bool check_equal_expr(const Expression& a, const Expression& b, const std::string& id) {
  const auto r = algebraic_equal(a, b);
  const bool ok = r.ok && r.value == Truth::True;
  report(ok, id, "algebraic_equal=" + (r.ok ? std::to_string(static_cast<int>(r.value)) : "error"));
  check(ok, id + ": algebraic_equal == True");
  return ok;
}
bool check_point_expr(const Expression& e, const Rational& expected, const std::string& id) {
  const auto r = to_algebraic(e);
  const bool ok = r.ok && r.value.point_exact() && r.value.interval().lower() == expected;
  report(ok, id, "point == " + expected.numerator().to_decimal() + "/" + expected.denominator().to_decimal());
  check(ok, id + ": point value matches");
  return ok;
}
bool check_is_algebraic(const Expression& e, Truth expected, const std::string& id) {
  const auto r = is_algebraic(e);
  const bool ok = r.ok && r.value == expected;
  report(ok, id, "is_algebraic=" + (r.ok ? std::to_string(static_cast<int>(r.value)) : "error") +
                     " expected " + std::to_string(static_cast<int>(expected)));
  check(ok, id + ": is_algebraic matches");
  return ok;
}
void expect_err(const alg::Result<Number>& r, ErrorCode code, const std::string& id) {
  const bool ok = !r.ok && r.error.code == code;
  report(ok, id, "error=" + (r.ok ? std::string("none (unexpected success)")
                                  : std::to_string(static_cast<int>(r.error.code))) +
                     " expected " + std::to_string(static_cast<int>(code)));
  check(ok, id + " -> error " + std::to_string(static_cast<int>(code)));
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
  return false;
}
bool check_box_in(const Number& n, const Rational& re_lo, const Rational& re_hi,
                  const Rational& im_lo, const Rational& im_hi, const std::string& id) {
  Number b = n;
  const bool refined = refine_box_until(b, R(1, 16));
  const bool ok = refined && b.re_interval().lower() > re_lo && b.re_interval().upper() < re_hi &&
                  b.im_interval().lower() > im_lo && b.im_interval().upper() < im_hi;
  report(ok, id, "refined box Re in expected range, Im in expected range");
  check(ok, id + ": refined box in expected ranges");
  return ok;
}
// Number-level principal power of a rational base: minpoly + box.
void check_principal_pow(const Rational& base, const Rational& exp, const QPoly& expected,
                         const Rational& re_lo, const Rational& re_hi, const Rational& im_lo,
                         const Rational& im_hi, const std::string& id) {
  const auto r = pow(from_rational_number(base), exp, BranchPolicy::PrincipalComplex);
  check(r.ok, id + " [ok]");
  report(r.ok, id, "pow(Number, Rational, PrincipalComplex) succeeds");
  if (!r.ok) return;
  const bool mp_ok = r.value.minpoly() == expected;
  report(mp_ok, id, "minpoly matches");
  check(mp_ok, id + ": minpoly matches");
  check_box_in(r.value, re_lo, re_hi, im_lo, im_hi, id);
}

int suite_algebraic_expression_spec() {
  group("spec: principal Pow via expression layer (R01, R02, R08, (-1)^(1/4))");
  check_minpoly_expr(sq(imaginary_unit()), poly_i({1, 0, 0, 0, 1}), "R01 sqrt(i) minpoly t^4+1");
  {
    const Number v = unwrap(to_algebraic(sq(imaginary_unit())), "R01 sqrt(i)");
    check_box_in(v, R(1, 2), R(1), R(1, 2), R(1), "R01 sqrt(i) == (1+i)/sqrt(2) box");
  }
  check_minpoly_expr(sq(::symmath::make_mul({number(-1), imaginary_unit()})),
                     poly_i({1, 0, 0, 0, 1}), "R02 sqrt(-i) minpoly t^4+1");
  {
    const Number v = unwrap(to_algebraic(sq(::symmath::make_mul({number(-1), imaginary_unit()}))),
                            "R02 sqrt(-i)");
    check_box_in(v, R(1, 2), R(1), R(-1), R(-1, 2), "R02 sqrt(-i) == (1-i)/sqrt(2) box");
  }
  check_minpoly_expr(pow_r(number(-1), 1, 4), poly_i({1, 0, 0, 0, 1}), "(-1)^(1/4) minpoly t^4+1");
  {
    const Number v = unwrap(to_algebraic(pow_r(number(-1), 1, 4)), "(-1)^(1/4)");
    check_box_in(v, R(1, 2), R(1), R(1, 2), R(1), "(-1)^(1/4) == (1+i)/sqrt(2) box");
  }
  check_minpoly_expr(sq(number(-4)), poly_i({4, 0, 1}), "R08 sqrt(-4) principal minpoly t^2+4");
  check_equal_expr(sq(number(-4)), number(2) * imaginary_unit(), "R08 sqrt(-4) == 2*i");
  check_equal_expr(pow_r(number(-1), 3, 2), ::symmath::make_mul({number(-1), imaginary_unit()}),
                   "(-1)^(3/2) == -i (principal, q=2)");

  group("spec: Number-level principal powers (R04-R07, R26) and real convention (R03)");
  check_principal_pow(R(-8), R(1, 3), poly_i({4, -2, 1}), R(0), R(2), R(1), R(2),
                      "R04 (-8)^(1/3) principal == 1+i*sqrt(3)");
  check_principal_pow(R(-8), R(2, 3), poly_i({16, 4, 1}), R(-3), R(-1), R(3), R(4),
                      "R05 (-8)^(2/3) principal == -2+2i*sqrt(3)");
  check_principal_pow(R(-8), R(-1, 3), QPoly{R(1, 4), R(-1, 2), R(1)}, R(0), R(1, 2), R(-1), R(0),
                      "R06 (-8)^(-1/3) principal == (1-i*sqrt(3))/4");
  check_principal_pow(R(-1), R(2, 3), poly_i({1, 1, 1}), R(-1), R(0), R(0), R(1),
                      "R07 (-1)^(2/3) principal == (-1+i*sqrt(3))/2");
  {
    const auto r = nth_root(from_rational_number(R(-4)), 2, BranchPolicy::PrincipalComplex);
    check(r.ok, "R08 Number sqrt(-4) principal [ok]");
    if (r.ok) {
      check(r.value.minpoly() == poly_i({4, 0, 1}), "R08 Number minpoly t^2+4");
      Number b = r.value;
      const bool refined = refine_box_until(b, R(1, 8));
      const bool ok = refined && b.im_interval().lower() > R(1) && b.im_interval().upper() < R(3) &&
                      b.re_interval().lower() < Rational{} && b.re_interval().upper() > Rational{};
      report(ok, "R08 Number sqrt(-4) == 2i box", "Im in (1,3), Re contains 0");
      check(ok, "R08 Number: Im in (1,3), Re contains 0");
    }
  }
  check_principal_pow(R(-1), R(1, 3), poly_i({1, -1, 1}), R(0), R(1), R(0), R(1),
                      "R26 (-1)^(1/3) principal == (1+i*sqrt(3))/2");
  // Real convention (DEC-02) at both levels: expression and Number.
  check_point_expr(pow_r(number(-8), 1, 3), R(-2), "R03-expr (-8)^(1/3) real == -2 (DEC-02)");
  check_point_expr(pow_r(number(-8), 2, 3), R(4), "(-8)^(2/3) real == 4 (DEC-02)");
  check_point_expr(pow_r(number(-1), 2, 3), R(1), "(-1)^(2/3) real == 1 (DEC-02)");
  {
    const auto r = nth_root(from_rational_number(R(-8)), 3, BranchPolicy::RealRoot);
    check(r.ok && r.value.point_exact() && r.value.interval().lower() == R(-2),
          "R03 Number nth_root(-8,3,RealRoot) == -2");
    report(r.ok, "R03 Number (-8)^(1/3) real", "== -2");
    const auto p = pow(from_rational_number(R(-8)), R(1, 3), BranchPolicy::RealRoot);
    check(p.ok && p.value.point_exact() && p.value.interval().lower() == R(-2),
          "R03 Number pow(-8,1/3,RealRoot) == -2");
  }
  expect_err(nth_root(from_rational_number(R(-4)), 2, BranchPolicy::RealRoot), ErrorCode::NotReal,
             "R09 sqrt(-4) real -> NotReal");
  {
    const Number i = unwrap(to_algebraic(imaginary_unit()), "R10 I");
    expect_err(nth_root(i, 2, BranchPolicy::RealRoot), ErrorCode::NotReal,
               "R10 sqrt(i) real -> NotReal");
  }

  group("spec: nested radicals (R11-R16)");
  check_equal_expr(sq(number(3) + number(2) * sq(number(2))), number(1) + sq(number(2)),
                   "R11 sqrt(3+2sqrt2) == 1+sqrt2");
  check_minpoly_expr(sq(number(3) + number(2) * sq(number(2))), poly_i({-1, -2, 1}),
                     "R11 minpoly t^2-2t-1");
  check_equal_expr(sq(number(3) - number(2) * sq(number(2))), sq(number(2)) - number(1),
                   "R12 sqrt(3-2sqrt2) == sqrt2-1");
  check_minpoly_expr(sq(number(3) - number(2) * sq(number(2))), poly_i({-1, 2, 1}),
                     "R12 minpoly t^2+2t-1");
  check_equal_expr(sq(number(5) + number(2) * sq(number(6))), sq(number(2)) + sq(number(3)),
                   "R13 sqrt(5+2sqrt6) == sqrt2+sqrt3");
  check_minpoly_expr(sq(number(5) + number(2) * sq(number(6))), poly_i({1, 0, -10, 0, 1}),
                     "R13 minpoly t^4-10t^2+1");
  check_equal_expr(sq(number(5) - number(2) * sq(number(6))), sq(number(3)) - sq(number(2)),
                   "R14 sqrt(5-2sqrt6) == sqrt3-sqrt2");
  check_minpoly_expr(sq(number(5) - number(2) * sq(number(6))), poly_i({1, 0, -10, 0, 1}),
                     "R14 minpoly t^4-10t^2+1");
  check_minpoly_expr(sq(number(2) + sq(number(2) + sq(number(2)))),
                     poly_i({2, 0, -16, 0, 20, 0, -8, 0, 1}),
                     "R15 sqrt(2+sqrt(2+sqrt2)) minpoly degree 8");
  check_minpoly_expr(sq(number(2) + sq(number(2))), poly_i({2, 0, -4, 0, 1}),
                     "R16 sqrt(2+sqrt2) minpoly t^4-4t^2+2");

  group("spec: nested radical + separate radical (R17)");
  // NOTE: the task statement quoted t^8-20t^6+108t^4-152t^2+1 for
  // this value; that polynomial is wrong (its largest root is
  // 3.482..., not 3.579...). The correct minimal polynomial is
  // t^8-20t^6+98t^4-76t^2+1 (verified by sympy minimal_polynomial
  // and by the two-field/compositum computation below).
  check_minpoly_expr(sq(number(2) + sq(number(2))) + sq(number(3)),
                     poly_i({1, 0, -76, 0, 98, 0, -20, 0, 1}),
                     "R17 sqrt(2+sqrt2)+sqrt3 minpoly degree 8");
  {
    const Number v = unwrap(to_algebraic(sq(number(2) + sq(number(2))) + sq(number(3))), "R17");
    const bool in34 = v.interval().lower() > R(3) && v.interval().upper() < R(4);
    report(in34, "R17 root in (3,4)", "interval inside (3,4)");
    check(in34, "R17: root in (3,4)");
    check(v.minpoly().size() == 9, "R17: degree 8");
  }

  group("spec: branch-sensitive products and inverses (R23-R25, R29)");
  check_equal_expr(sq(number(-1)) * sq(number(-1)), number(-1), "R23 sqrt(-1)*sqrt(-1) == -1");
  check_equal_expr(sq(number(-1) * number(-1)), number(1), "R24 sqrt((-1)*(-1)) == 1");
  check_equal_expr(pow_r(pow_r(number(-1), 2, 1), 1, 2), number(1), "R25 ((-1)^2)^(1/2) == 1");
  check_equal_expr(pow_r(number(2) + sq(number(3)), -1, 1), number(2) - sq(number(3)),
                   "R29 (2+sqrt3)^(-1) == 2-sqrt3");
  check_minpoly_expr(pow_r(number(2) + sq(number(3)), -1, 1), poly_i({1, -4, 1}),
                     "R29 minpoly t^2-4t+1");

  group("spec: I to extreme integer powers (R27, R28)");
  {
    const Rational exp_min(Integer{std::numeric_limits<std::int64_t>::min()});
    const auto r = pow(unwrap(to_algebraic(imaginary_unit()), "R27 I"), exp_min,
                       BranchPolicy::PrincipalComplex);
    check(r.ok && r.value.point_exact() && r.value.interval().lower() == R(1),
          "R27 Number I^INT64_MIN == 1");
    report(r.ok, "R27 Number I^INT64_MIN", "== 1");
    const auto e = to_algebraic(
        ::symmath::make_pow(imaginary_unit(), number(Integer{std::numeric_limits<std::int64_t>::min()})));
    check(e.ok && e.value.point_exact() && e.value.interval().lower() == R(1),
          "R27 expression I^INT64_MIN == 1");
    report(e.ok, "R27 expression I^INT64_MIN", "== 1");
  }
  {
    const Rational exp_max(Integer{std::numeric_limits<std::int64_t>::max()});
    const auto r = pow(unwrap(to_algebraic(imaginary_unit()), "R28 I"), exp_max,
                       BranchPolicy::PrincipalComplex);
    check(r.ok, "R28 Number I^INT64_MAX [ok]");
    if (r.ok) {
      Number b = r.value;
      const bool ok = b.minpoly() == poly_i({1, 0, 1}) && refine_box_until(b, R(1, 8)) &&
                      b.im_interval().upper() < Rational{};
      report(ok, "R28 Number I^INT64_MAX == -I", "minpoly t^2+1, Im < 0");
      check(ok, "R28 Number: -I");
    }
    const auto e = to_algebraic(
        ::symmath::make_pow(imaginary_unit(), number(Integer{std::numeric_limits<std::int64_t>::max()})));
    check(e.ok && e.value.minpoly() == poly_i({1, 0, 1}), "R28 expression I^INT64_MAX minpoly t^2+1");
    if (e.ok) {
      Number b = e.value;
      const bool ok = refine_box_until(b, R(1, 8)) && b.im_interval().upper() < Rational{};
      report(ok, "R28 expression I^INT64_MAX == -I", "Im < 0");
      check(ok, "R28 expression: -I");
    }
  }

  group("spec: is_algebraic A01-A12");
  check_is_algebraic(pi(), Truth::False, "A01 pi -> Transcendental");
  check_is_algebraic(euler(), Truth::False, "A02 e -> Transcendental");
  check_is_algebraic(::symmath::sin(number(1)), Truth::False, "A03 sin(1) -> Transcendental");
  check_is_algebraic(::symmath::cos(number(1)), Truth::False, "A04 cos(1) -> Transcendental");
  check_is_algebraic(::symmath::exp(sq(number(2))), Truth::False, "A05 exp(sqrt2) -> Transcendental");
  check_is_algebraic(::symmath::make_pow(sq(number(2)), sq(number(2))), Truth::False,
                     "A06 sqrt2^sqrt2 -> Transcendental");
  check_is_algebraic(::symmath::sin(pi() / number(7)), Truth::True, "A07 sin(pi/7) -> Algebraic");
  check_is_algebraic(::symmath::exp(imaginary_unit() * pi()), Truth::True,
                     "A08 exp(i*pi) -> Algebraic");
  check_is_algebraic(pi() + euler(), Truth::Unknown, "A09 pi+e -> Unknown");
  check_is_algebraic(pi() * euler(), Truth::Unknown, "A10 pi*e -> Unknown");
  check_is_algebraic(::symmath::make_pow(euler(), euler()), Truth::Unknown, "A11 e^e -> Unknown");
  check_is_algebraic(symbol("x"), Truth::Unknown, "A12 bare symbol -> Unknown");
  return 0;
}

SYM_MATH_REGISTER("algebraic_expression_spec", "algebraic", suite_algebraic_expression_spec);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
