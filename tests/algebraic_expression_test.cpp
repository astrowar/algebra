// algebraic_expression_test — Priority 2: expression <-> algebraic
// number conversion (src/algebra/algebraic_expression.cpp).
// Oracles are exact minpolys / Truth values computed by hand; the
// production code contains no case tables. Standalone `main` (suite
// registry), like algebraic_kpoly_test.cpp.
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>
#include <symmath/core/constants.hpp>

#include <cstdint>
#include <initializer_list>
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
template <typename T>
T unwrap(const alg::Result<T>& r, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
  return r.value;
}
Expression sq(Expression x) { return ::symmath::sqrt(x); }
Expression pow_r(Expression base, long long p, long long q) {
  return ::symmath::make_pow(base, ::symmath::rational(p, q));
}
Number alg_of(const Expression& e, const std::string& id) {
  return unwrap(to_algebraic(e), id + ": to_algebraic");
}
bool numbers_equal(const Number& a, const Number& b) {
  const auto eq = equal(a, b);
  return eq.ok && eq.value == Truth::True;
}
void check_equal_expr(const Expression& a, const Expression& b, const std::string& id) {
  const auto r = algebraic_equal(a, b);
  check(r.ok && r.value == Truth::True, id + ": algebraic_equal == True");
  if (r.ok && r.value != Truth::True)
    std::cout << "  got Truth " << static_cast<int>(r.value) << "\n";
}
void check_not_equal_expr(const Expression& a, const Expression& b, const std::string& id) {
  const auto r = algebraic_equal(a, b);
  check(r.ok && r.value == Truth::False, id + ": algebraic_equal == False");
  if (r.ok && r.value != Truth::False)
    std::cout << "  got Truth " << static_cast<int>(r.value) << "\n";
}
void check_round_trip(const Expression& e, const std::string& id) {
  const Number n = alg_of(e, id);
  const auto back = from_algebraic(n);
  check(back.ok, id + ": from_algebraic succeeds");
  if (!back.ok) return;
  const auto n2 = to_algebraic(back.value);
  check(n2.ok, id + ": to_algebraic(from_algebraic(n)) succeeds");
  if (n2.ok) check(numbers_equal(n, n2.value), id + ": round-trip preserves the value (S06)");
}

int suite_algebraic_expression() {
  group("to_algebraic: sums and products of radicals");
  {
    const Number s = alg_of(sq(number(2)) + sq(number(3)), "sqrt2+sqrt3");
    check(s.minpoly().size() == 5, "sqrt2+sqrt3: minpoly degree 4");
    check(s.minpoly() == poly_i({1, 0, -10, 0, 1}), "sqrt2+sqrt3: minpoly t^4-10t^2+1");
    check(!s.has_complex_box(), "sqrt2+sqrt3: real");
  }
  {
    const Number p = alg_of(sq(number(2)) * sq(number(3)), "sqrt2*sqrt3");
    check(p.minpoly() == poly_i({-6, 0, 1}), "sqrt2*sqrt3: minpoly t^2-6");
    check_equal_expr(sq(number(2)) * sq(number(3)), sq(number(6)), "sqrt2*sqrt3 == sqrt6");
  }
  {
    check_equal_expr(number(1) / (sq(number(2)) + sq(number(3))),
                     sq(number(3)) - sq(number(2)), "1/(sqrt2+sqrt3) == sqrt3-sqrt2");
    const Number v = alg_of(number(1) / (sq(number(2)) + sq(number(3))), "1/(sqrt2+sqrt3)");
    check(v.minpoly().size() == 5, "1/(sqrt2+sqrt3): minpoly degree 4");
  }
  {
    check_equal_expr(sq(number(2)) + sq(number(8)), number(3) * sq(number(2)),
                     "sqrt2+sqrt8 == 3*sqrt2");
    check_equal_expr(sq(number(2)) * sq(number(8)), number(4), "sqrt2*sqrt8 == 4");
  }
  {
    // Integer exponents and rationals stay exact.
    const Number v = alg_of(pow_r(number(2), 3, 1) + rational(1, 4), "2^3+1/4");
    check(v.point_exact() && v.interval().lower() == R(33, 4), "2^3+1/4 == 33/4");
    check_equal_expr(pow_r(number(2), 1, 3), pow_r(number(2), 1, 3), "cubert(2) == cubert(2)");
    check(alg_of(pow_r(number(2), 1, 3), "cubert(2)").minpoly() == poly_i({-2, 0, 0, 1}),
          "cubert(2): minpoly t^3-2");
    check(alg_of(pow_r(number(2), 1, 4), "2^(1/4)").minpoly() == poly_i({-2, 0, 0, 0, 1}),
          "2^(1/4): minpoly t^4-2");
    // Odd root of a negative rational is the negative real root.
    check_equal_expr(pow_r(number(-8), 1, 3), number(-2), "(-8)^(1/3) == -2");
    // sqrt of a negative rational is I times sqrt of its absolute value.
    check_equal_expr(sq(number(-4)), number(2) * imaginary_unit(), "sqrt(-4) == 2I");
    // Rational power of a rational base: (1/4)^(1/2) == 1/2.
    check_equal_expr(pow_r(rational(1, 4), 1, 2), rational(1, 2), "(1/4)^(1/2) == 1/2");
  }
  check_equal_expr(sq(number(12)), number(2) * sq(number(3)), "sqrt(12) == 2*sqrt(3)");
  check_equal_expr(pow_r(number(2), 3, 2), number(2) * sq(number(2)), "2^(3/2) == 2*sqrt(2)");
  check(alg_of(sq(number(2)) + sq(number(3)) + sq(number(5)), "sqrt2+sqrt3+sqrt5").minpoly()
            .size() == 9,
        "sqrt2+sqrt3+sqrt5: minpoly degree 8");
  check(alg_of(pow_r(number(2), 1, 3) + sq(number(3)), "cubert(2)+sqrt(3)").minpoly().size() == 7,
        "cubert(2)+sqrt(3): minpoly degree 6");
  group("to_algebraic: I and complex values");
  {
    const Number i = alg_of(imaginary_unit(), "I");
    check(i.minpoly() == poly_i({1, 0, 1}), "I: minpoly t^2+1");
    check(i.has_complex_box(), "I: has a complex box");
    check(unwrap(is_real(i), "is_real(I)") == false, "I: not real");
    check_equal_expr(imaginary_unit() * imaginary_unit(), number(-1), "I*I == -1");
    check_equal_expr(number(1) + imaginary_unit() * number(1), number(1) + imaginary_unit(),
                     "1+I == 1+I");
    check_round_trip(number(1) + imaginary_unit(), "1+I");
    check_round_trip(imaginary_unit(), "I");
  }
  {
    // Complex degree >= 3: from_algebraic must refuse honestly.
    const Number v = alg_of(imaginary_unit() + pow_r(number(2), 1, 3), "I+cubert(2)");
    check(v.minpoly().size() == 7, "I+cubert(2): minpoly degree 6");
    const auto back = from_algebraic(v);
    check(!back.ok && back.error.code == ErrorCode::Unsupported,
          "from_algebraic(I+cubert(2)): Unsupported (complex degree >= 3)");
  }
  group("algebraic_equal / is_algebraic");
  check_equal_expr(sq(number(2)) * sq(number(2)), number(2), "sqrt2*sqrt2 == 2");
  check_not_equal_expr(sq(number(2)), sq(number(3)), "sqrt2 != sqrt3");
  {
    const auto t = is_algebraic(::symmath::sin(number(1)));
    check(t.ok && t.value != Truth::True, "is_algebraic(sin(1)) is not True");
    check(t.ok && t.value == Truth::False, "is_algebraic(sin(1)) == False (Lindemann-Weierstrass)");
    check(is_algebraic(pi()).ok && is_algebraic(pi()).value == Truth::False,
          "is_algebraic(pi) == False");
    check(is_algebraic(euler()).ok && is_algebraic(euler()).value == Truth::False,
          "is_algebraic(e) == False");
    check(is_algebraic(::symmath::exp(number(1))).ok &&
              is_algebraic(::symmath::exp(number(1))).value == Truth::False,
          "is_algebraic(exp(1)) == False");
    check(is_algebraic(sq(number(2))).ok && is_algebraic(sq(number(2))).value == Truth::True,
          "is_algebraic(sqrt2) == True");
    check(is_algebraic(symbol("x")).ok && is_algebraic(symbol("x")).value == Truth::Unknown,
          "is_algebraic(x) == Unknown");
    check(is_algebraic(::symmath::sin(pi())).ok &&
              is_algebraic(::symmath::sin(pi())).value == Truth::True,
          "is_algebraic(sin(pi)) == True (rational multiple of pi, sin(pi) == 0)");
  }
  {
    const auto r = algebraic_equal(::symmath::sin(number(1)), number(1));
    check(r.ok && r.value == Truth::Unknown, "algebraic_equal(sin(1), 1) == Unknown");
  }
  group("from_algebraic round-trip (S06) and algebraic_reduce");
  check_round_trip(sq(number(2)), "sqrt2");
  check_round_trip(sq(number(2)) + sq(number(3)), "sqrt2+sqrt3");
  check_round_trip(number(1) / (sq(number(2)) + sq(number(3))), "1/(sqrt2+sqrt3)");
  check_round_trip(sq(number(2)) * sq(number(3)), "sqrt2*sqrt3");
  check_round_trip(pow_r(number(2), 1, 3), "cubert(2)");
  check_round_trip(pow_r(number(2), 1, 4), "2^(1/4)");
  check_round_trip(sq(number(3)) - sq(number(2)), "sqrt3-sqrt2");
  check_round_trip(rational(3, 4), "3/4");
  check_round_trip(::symmath::make_mul({number(-1), sq(number(2))}), "-sqrt2");
  {
    const auto red = algebraic_reduce(sq(number(2)) * sq(number(3)));
    check(red.ok, "algebraic_reduce(sqrt2*sqrt3) succeeds");
    if (red.ok) {
      check_equal_expr(red.value, sq(number(6)), "algebraic_reduce(sqrt2*sqrt3) == sqrt6");
      check(is_kind(red.value.type(), AlgebraicNodeType::Pow),
            "algebraic_reduce(sqrt2*sqrt3) is a Pow (sqrt form)");
    }
    const auto red2 = algebraic_reduce(number(1) / (sq(number(2)) + sq(number(3))));
    check(red2.ok, "algebraic_reduce(1/(sqrt2+sqrt3)) succeeds");
    if (red2.ok) check_equal_expr(red2.value, sq(number(3)) - sq(number(2)),
                                  "algebraic_reduce(1/(sqrt2+sqrt3)) == sqrt3-sqrt2");
    const auto red3 = algebraic_reduce(imaginary_unit());
    check(red3.ok && is_constant_named(red3.value, "I"),
          "algebraic_reduce(I) is the constant I");
  }
  {
    // RootOf input: rootof(x^2-2, 1) is the positive root.
    const Expression poly = make_add({::symmath::make_pow(X(), number(2)), number(-2)});
    check_equal_expr(root_of(poly, 1), sq(number(2)), "RootOf(x^2-2, 1) == sqrt2");
  }
  group("refusals (no guessing)");
  check(!to_algebraic(symbol("x")).ok, "to_algebraic(x) refuses");
  check(!to_algebraic(::symmath::sin(number(1))).ok, "to_algebraic(sin(1)) refuses");
  check(!to_algebraic(approximate(1.414)).ok, "to_algebraic(approximate) refuses");
  check(!to_algebraic(number(1) / number(0)).ok, "to_algebraic(1/0) refuses");
  if (const auto bad = to_algebraic(number(1) / number(0)); !bad.ok)
    check(bad.error.code == ErrorCode::DivisionByZero, "to_algebraic(1/0): DivisionByZero");
  // (sqrt(2))^(1/2) flattens to 2^(1/4): accepted, degree 4.
  check_equal_expr(pow_r(sq(number(2)), 1, 2), pow_r(number(2), 1, 4),
                   "(sqrt2)^(1/2) == 2^(1/4)");
  return 0;
}

SYM_MATH_REGISTER("algebraic_expression", "algebraic", suite_algebraic_expression);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
