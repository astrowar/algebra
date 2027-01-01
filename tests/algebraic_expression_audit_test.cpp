// algebraic_expression_audit_test — adversarial audit of the
// expression <-> algebraic conversion (src/algebra/algebraic_expression.cpp)
// on branch v2, baseline 014ade84.
//
// Every case prints a per-case PASS / GAP / CONVENTION line with the
// actual result, so the audit table is visible in stdout, not only in
// harness failures. PASS cases are hard `check`s. GAP cases assert an
// honest Unsupported refusal (never a guessed value). CONVENTION cases
// assert the engine's documented real-root convention for odd
// denominators (DEC-02) and that it differs from the principal complex
// value — reported as a convention mismatch, not forced to principal.
//
// Standalone main like algebraic_kpoly_test.cpp:
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_expression_audit_test.cpp \
//     src/algebra/algebraic_expression.cpp -Lbuild-v2 -lsymmath -o /tmp/expr_audit
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>
#include <symmath/core/constants.hpp>

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;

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
std::string truth_name(Truth t) {
  switch (t) {
    case Truth::True: return "Algebraic";
    case Truth::False: return "Transcendental";
    case Truth::Unknown: return "Unknown";
  }
  return "?";
}
void note(const std::string& id, const std::string& actual) {
  std::cout << "  " << id << "  actual=" << actual << "\n";
}
bool check_equal_expr(const Expression& a, const Expression& b, const std::string& id) {
  const auto r = algebraic_equal(a, b);
  const bool ok = r.ok && r.value == Truth::True;
  std::cout << "  " << (ok ? "PASS" : "FAIL") << "  " << id << "  algebraic_equal="
            << (r.ok ? truth_name(r.value) : "error") << "\n";
  check(ok, id + ": algebraic_equal == True");
  return ok;
}
bool check_minpoly(const Expression& e, const QPoly& expected, const std::string& id) {
  const auto r = to_algebraic(e);
  const bool ok = r.ok && r.value.minpoly() == expected;
  std::cout << "  " << (ok ? "PASS" : "FAIL") << "  " << id << "  to_algebraic="
            << (r.ok ? "ok" : "FAIL " + r.error.message) << "  deg="
            << (r.ok ? static_cast<int>(r.value.minpoly().size() - 1) : -1) << "\n";
  if (r.ok && !ok) {
    std::cout << "    got minpoly:";
    for (const auto& c : r.value.minpoly()) std::cout << " " << c.numerator().to_decimal();
    std::cout << "\n    expected:";
    for (const auto& c : expected) std::cout << " " << c.numerator().to_decimal();
    std::cout << "\n";
  }
  check(ok, id + ": minpoly matches");
  return ok;
}
bool check_degree(const Expression& e, std::size_t expected_deg, const std::string& id) {
  const auto r = to_algebraic(e);
  const bool ok = r.ok && r.value.minpoly().size() - 1 == expected_deg;
  std::cout << "  " << (ok ? "PASS" : "FAIL") << "  " << id << "  degree="
            << (r.ok ? static_cast<int>(r.value.minpoly().size() - 1) : -1) << " expected="
            << expected_deg << "\n";
  check(ok, id + ": degree == " + std::to_string(expected_deg));
  return ok;
}
bool check_is_algebraic(const Expression& e, Truth expected, const std::string& id) {
  const auto r = is_algebraic(e);
  const bool ok = r.ok && r.value == expected;
  std::cout << "  " << (ok ? "PASS" : "FAIL") << "  is_algebraic(" << id << ")  actual="
            << (r.ok ? truth_name(r.value) : "error") << "  expected=" << truth_name(expected)
            << "\n";
  check(ok, "is_algebraic(" + id + ") == " + truth_name(expected));
  return ok;
}
// Honest-gap check: refusal with Unsupported, never a guessed value.
bool check_gap_refusal(const Expression& e, const std::string& id) {
  const auto r = to_algebraic(e);
  const bool ok = !r.ok && r.error.code == ErrorCode::Unsupported;
  std::cout << "  GAP  " << id << "  to_algebraic=" << (r.ok ? "ok (unexpected)" : "Unsupported")
            << " (" << r.error.message << ")\n";
  check(ok, id + ": honest Unsupported refusal (gap)");
  return ok;
}
// Convention check: real-root value under DEC-02, and it is NOT the
// principal complex value.
bool check_convention(const Expression& e, const Expression& real_value,
                      const Expression& principal_value, const std::string& id) {
  const auto real_ok = algebraic_equal(e, real_value);
  const auto princ_ok = algebraic_equal(e, principal_value);
  const bool ok = real_ok.ok && real_ok.value == Truth::True && princ_ok.ok &&
                  princ_ok.value == Truth::False;
  std::cout << "  CONVENTION  " << id << "  real-root value=" << truth_name(real_ok.value)
            << "  principal value=" << truth_name(princ_ok.value)
            << " (engine real-root convention, not principal)\n";
  check(ok, id + ": real-root convention value, principal value rejected");
  return ok;
}

int suite_algebraic_expression_audit() {
  group("audit: nested radicals");
  check_equal_expr(sq(number(3) + number(2) * sq(number(2))), number(1) + sq(number(2)),
                   "sqrt(3+2sqrt2) == 1+sqrt2");
  check_minpoly(sq(number(3) + number(2) * sq(number(2))), poly_i({-1, -2, 1}),
                "sqrt(3+2sqrt2): minpoly t^2-2t-1");
  check_equal_expr(sq(number(3) - number(2) * sq(number(2))), sq(number(2)) - number(1),
                   "sqrt(3-2sqrt2) == sqrt2-1");
  check_minpoly(sq(number(3) - number(2) * sq(number(2))), poly_i({-1, 2, 1}),
                "sqrt(3-2sqrt2): minpoly t^2+2t-1");
  check_equal_expr(sq(number(5) + number(2) * sq(number(6))), sq(number(2)) + sq(number(3)),
                   "sqrt(5+2sqrt6) == sqrt2+sqrt3");
  check_minpoly(sq(number(5) + number(2) * sq(number(6))), poly_i({1, 0, -10, 0, 1}),
                "sqrt(5+2sqrt6): minpoly t^4-10t^2+1");
  check_equal_expr(sq(number(5) - number(2) * sq(number(6))), sq(number(3)) - sq(number(2)),
                   "sqrt(5-2sqrt6) == sqrt3-sqrt2");
  check_minpoly(sq(number(5) - number(2) * sq(number(6))), poly_i({1, 0, -10, 0, 1}),
                "sqrt(5-2sqrt6): minpoly t^4-10t^2+1");
  check_minpoly(sq(number(2) + sq(number(2))), poly_i({2, 0, -4, 0, 1}),
                "sqrt(2+sqrt2): minpoly t^4-4t^2+2 (degree 4)");
  {
    const auto z = to_algebraic(sq(number(2) + sq(number(2))));
    check(z.ok, "sqrt(2+sqrt2): to_algebraic succeeds");
    if (z.ok) {
      const auto z2 = pow(z.value, 2);
      const auto base = to_algebraic(number(2) + sq(number(2)));
      const auto eq = z2.ok && base.ok ? equal(z2.value, base.value) : alg::Result<Truth>{};
      check(z2.ok && base.ok && eq.ok && eq.value == Truth::True,
            "sqrt(2+sqrt2)^2 == 2+sqrt2 (Number pow)");
    }
  }
  check_minpoly(sq(number(2) + sq(number(2) + sq(number(2)))),
                poly_i({2, 0, -16, 0, 20, 0, -8, 0, 1}),
                "sqrt(2+sqrt(2+sqrt2)): minpoly degree 8");
  check_degree(sq(number(2) + sq(number(2) + sq(number(2)))), 8,
               "sqrt(2+sqrt(2+sqrt2)) degree 8");
  check_equal_expr(sq(::symmath::make_pow(number(1) - sq(number(2)), number(2))),
                   sq(number(2)) - number(1), "sqrt((1-sqrt2)^2) == sqrt2-1");
  {
    const auto red = algebraic_reduce(sq(number(3) + number(2) * sq(number(2))));
    check(red.ok, "algebraic_reduce(sqrt(3+2sqrt2)) succeeds");
    if (red.ok) check_equal_expr(red.value, number(1) + sq(number(2)),
                                 "algebraic_reduce(sqrt(3+2sqrt2)) == 1+sqrt2");
  }

  group("audit: complex principal branches");
  check_equal_expr(sq(number(-1)), imaginary_unit(), "sqrt(-1) == i");
  check_equal_expr(sq(number(-4)), number(2) * imaginary_unit(), "sqrt(-4) == 2*i");
  check_minpoly(sq(number(-1)), poly_i({1, 0, 1}), "sqrt(-1): minpoly t^2+1");
  check_equal_expr(sq(number(-1)) * sq(number(-1)), number(-1),
                   "sqrt(-1)*sqrt(-1) == -1 (product of principal roots)");
  check_equal_expr(sq(number(-1) * number(-1)), number(1),
                   "sqrt((-1)*(-1)) == 1 (not sqrt(-1)*sqrt(-1))");
  check_minpoly(sq(number(2)) * sq(number(-1)), poly_i({2, 0, 1}),
                "sqrt(2)*sqrt(-1): minpoly t^2+2");
  check_equal_expr(pow_r(number(-1), 3, 2), number(-1) * imaginary_unit(),
                   "(-1)^(3/2) == -i (principal, q=2)");
  // Principal powers needing a root of unity beyond I (now resolved
  // via Number-level nth_root with PrincipalComplex policy).
  check_minpoly(sq(imaginary_unit()), poly_i({1, 0, 0, 0, 1}),
                "sqrt(i): minpoly t^4+1");
  check_minpoly(sq(number(-1) * imaginary_unit()), poly_i({1, 0, 0, 0, 1}),
                "sqrt(-i): minpoly t^4+1");
  check_minpoly(pow_r(number(-1), 1, 4), poly_i({1, 0, 0, 0, 1}),
                "(-1)^(1/4): minpoly t^4+1");
  // Convention mismatches vs principal: odd denominators use the
  // engine real-root convention (DEC-02), documented in
  // gaussian_foundation_test. Recorded, not forced to principal.
  check_convention(pow_r(number(-8), 1, 3), number(-2),
                   number(1) + imaginary_unit() * sq(number(3)),
                   "(-8)^(1/3): real -2 vs principal 1+i*sqrt3");
  check_convention(pow_r(number(-1), 2, 3), number(1),
                   rational(-1, 2) + imaginary_unit() * sq(number(3)) / number(2),
                   "(-1)^(2/3): real 1 vs principal -1/2+i*sqrt3/2");
  check_convention(pow_r(number(-8), 2, 3), number(4),
                   number(-2) + number(2) * imaginary_unit() * sq(number(3)),
                   "(-8)^(2/3): real 4 vs principal -2+2i*sqrt3");

  group("audit: non-radical algebraic numbers (RootOf, no radicals)");
  const Expression x = ::symmath::symbol("x");
  const Expression poly_expr = ::symmath::make_pow(x, number(5)) - x - number(1);
  const Expression a_expr = root_of(poly_expr, 0);  // t^5-t-1, one real root
  check_minpoly(a_expr, poly_i({-1, -1, 0, 0, 0, 1}), "rootof(t^5-t-1, 0): minpoly t^5-t-1");
  {
    const auto red = algebraic_reduce(::symmath::make_pow(a_expr, number(5)) - a_expr - number(1));
    check(red.ok, "algebraic_reduce(a^5-a-1) succeeds");
    if (red.ok) check_equal_expr(red.value, number(0), "algebraic_reduce(a^5-a-1) == 0");
  }
  check_minpoly(a_expr + number(1), poly_i({-1, 4, -10, 10, -5, 1}), "minpoly(a+1)");
  check_minpoly(a_expr * a_expr, poly_i({-1, 1, 0, -2, 0, 1}), "minpoly(a*a)");
  check_minpoly(number(1) / a_expr, poly_i({-1, 0, 0, 0, 1, 1}), "minpoly(1/a)");
  check_equal_expr(::symmath::make_pow(a_expr, number(5)), a_expr + number(1),
                   "algebraic_equal(a^5, a+1) == True");
  {
    const auto red = algebraic_reduce((a_expr + number(1)) / ::symmath::make_pow(a_expr, number(5)));
    check(red.ok, "algebraic_reduce((a+1)/(a^5)) succeeds");
    if (red.ok) check_equal_expr(red.value, number(1), "algebraic_reduce((a+1)/(a^5)) == 1");
  }
  {
    // Number-level cross-check: mul(a, a) on the Number gives the same
    // minpoly as the expression-level a*a above.
    const auto a_num = rootof(poly_i({-1, -1, 0, 0, 0, 1}), 0);
    check(a_num.ok, "rootof(p5, 0) Number succeeds");
    if (a_num.ok) {
      const auto aa = mul(a_num.value, a_num.value);
      check(aa.ok && aa.value.minpoly() == poly_i({-1, 1, 0, -2, 0, 1}),
            "Number mul(a,a): minpoly t^5-2t^3+t-1");
    }
  }

  group("audit: is_algebraic tri-state");
  check_is_algebraic(sq(number(2)), Truth::True, "sqrt(2)");
  check_is_algebraic(a_expr, Truth::True, "rootof(t^5-t-1, 0)");
  check_is_algebraic(pi(), Truth::False, "pi");
  check_is_algebraic(euler(), Truth::False, "e");
  check_is_algebraic(::symmath::sin(number(1)), Truth::False, "sin(1)");
  check_is_algebraic(::symmath::cos(number(1)), Truth::False, "cos(1)");
  check_is_algebraic(::symmath::exp(sq(number(2))), Truth::False, "exp(sqrt(2))");
  check_is_algebraic(::symmath::sin(pi() / number(7)), Truth::True, "sin(pi/7)");
  check_is_algebraic(::symmath::cos(pi() / number(3)), Truth::True, "cos(pi/3)");
  check_is_algebraic(::symmath::exp(imaginary_unit() * pi()), Truth::True, "exp(i*pi)");
  check_is_algebraic(::symmath::exp(number(2) * imaginary_unit() * pi()), Truth::True,
                     "exp(2*i*pi)");
  check_is_algebraic(::symmath::make_pow(sq(number(2)), sq(number(2))), Truth::False,
                     "sqrt(2)^sqrt(2)");
  check_is_algebraic(pi() + euler(), Truth::Unknown, "pi+e");
  check_is_algebraic(pi() * euler(), Truth::Unknown, "pi*e");
  check_is_algebraic(::symmath::make_pow(euler(), euler()), Truth::Unknown, "e^e");
  check_is_algebraic(symbol("x"), Truth::Unknown, "symbol x");
  check_is_algebraic(::symmath::sin(number(0)), Truth::True, "sin(0)");
  check_is_algebraic(::symmath::sin(pi()), Truth::True, "sin(pi)");

  group("audit: remaining honest gaps");
  {
    const auto r = to_algebraic(sq(number(2)) + sq(number(3)));
    check(r.ok && r.value.minpoly() == poly_i({1, 0, -10, 0, 1}),
          "control: sqrt(2)+sqrt(3) minpoly t^4-10t^2+1 (tensor)");
  }
  check_minpoly(sq(number(2) + sq(number(2))) + sq(number(3)),
                poly_i({1, 0, -76, 0, 98, 0, -20, 0, 1}),
                "sqrt(2+sqrt2)+sqrt(3): minpoly t^8-20t^6+98t^4-76t^2+1");
  {
    const auto r = algebraic_equal(::symmath::sin(number(1)), number(1));
    check(r.ok && r.value == Truth::Unknown, "algebraic_equal(sin(1), 1) == Unknown (gap)");
    note("algebraic_equal(sin(1), 1)", r.ok ? truth_name(r.value) : "error");
    const auto v = to_algebraic(imaginary_unit() + pow_r(number(2), 1, 3));
    check(v.ok && v.value.minpoly().size() - 1 == 6, "I+cubert(2): minpoly degree 6");
    if (v.ok) {
      const auto back = from_algebraic(v.value);
      check(!back.ok && back.error.code == ErrorCode::Unsupported,
            "GAP: from_algebraic(complex degree >= 3) Unsupported");
      note("from_algebraic(I+cubert(2))", back.ok ? "ok" : "Unsupported (gap)");
    }
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_expression_audit", "algebraic", suite_algebraic_expression_audit);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
