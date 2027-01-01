// algebraic_function_field_test — Priority 5 (first increment):
// quadratic function fields y^2 = f(x) over Q(x).
// Standalone `main` via the shared harness (like algebraic_kpoly_test),
// so the file also compiles on its own against libsymmath plus
// src/algebra/algebraic_function_field.cpp (the supervisor wires the
// CMake target). Oracles are EXACT coefficient vectors, computed by
// hand; production code contains no case tables.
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
void expect_err(const alg::ErrorCode expected, const std::string& id, bool got_is_err,
                ErrorCode got_code) {
  check(got_is_err && got_code == expected,
        id + " [expected error " + std::to_string(static_cast<int>(expected)) + "]");
}

RationalFunction rf_poly(const QPoly& p) {
  return unwrap(make_rational_function(p, QPoly{Rational{1}}), "rf_poly");
}
RationalFunction rf_num_den(const QPoly& n, const QPoly& d) {
  return unwrap(make_rational_function(n, d), "rf_num_den");
}
RationalFunction rf_const(long long n, long long d = 1) {
  return unwrap(rational_function_from_rational(R(n, d)), "rf_const");
}
RationalFunction rf_zero() { return rf_const(0); }
RationalFunction rf_one() { return rf_const(1); }
bool rf_eq_parts(const RationalFunction& rf, const QPoly& num, const QPoly& den) {
  return rf.num == num && rf.den == den;
}
void expect_rf(const RationalFunction& got, const QPoly& num, const QPoly& den,
               const std::string& id) {
  check(rf_eq_parts(got, num, den), id + ": rational function parts match");
  if (!rf_eq_parts(got, num, den))
    std::cout << "  got num size " << got.num.size() << " den size " << got.den.size()
              << " expected num size " << num.size() << " den size " << den.size() << "\n";
}
void expect_rf_value(const alg::Result<RationalFunction>& r, const QPoly& num, const QPoly& den,
                     const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) expect_rf(r.value, num, den, id);
}

FunctionField field_ok(const QPoly& f, const std::string& id) {
  const auto r = make_function_field(f);
  check(r.ok, id + ": make_function_field succeeds");
  return r.value;
}
FFElement ff_poly(const FunctionField& F, const QPoly& p) {
  return unwrap(from_polynomial(F, p), "from_polynomial");
}
FFElement ff_const(const FunctionField& F, long long n, long long d = 1) {
  return unwrap(from_rational(F, R(n, d)), "from_rational");
}
FFElement ff_ab(const FunctionField& F, const RationalFunction& a, const RationalFunction& b) {
  return unwrap(from_ab(F, a, b), "from_ab");
}
FFElement ff_y(const FunctionField& F) { return unwrap(generator(F), "generator y"); }
FFElement ff_one(const FunctionField& F) { return unwrap(one(F), "one"); }
FFElement ff_zero(const FunctionField& F) { return unwrap(zero(F), "zero"); }
bool ff_eq(const FFElement& a, const FFElement& b) {
  const auto r = equal_same_field(a, b);
  return r.ok && r.value;
}
void expect_ff(const FFElement& got, const QPoly& a_num, const QPoly& b_num,
               const std::string& id) {
  // Expected a and b as polynomials over Q (denominator 1).
  const bool ok = got.a().den == QPoly{Rational{1}} && got.b().den == QPoly{Rational{1}} &&
                  got.a().num == a_num && got.b().num == b_num;
  check(ok, id + ": parts a(x), b(x) match (denominators 1)");
  if (!ok)
    std::cout << "  got a num size " << got.a().num.size() << " den size " << got.a().den.size()
              << ", b num size " << got.b().num.size() << " den size " << got.b().den.size()
              << "\n";
}
void expect_ff_rf(const FFElement& got, const RationalFunction& a, const RationalFunction& b,
                  const std::string& id) {
  const bool ok = got.a().num == a.num && got.a().den == a.den && got.b().num == b.num &&
                  got.b().den == b.den;
  check(ok, id + ": rational-function parts match");
  if (!ok) std::cout << "  got a/b parts differ from expected\n";
}

int suite_algebraic_function_field() {
  const QPoly f = poly_i({1, 1, 0, 1});      // x^3 + x + 1
  const QPoly f_prime = poly_i({1, 0, 3});   // 3x^2 + 1
  const QPoly f_sq = poly_i({1, 2, 1, 2, 2, 0, 1});  // (x^3 + x + 1)^2

  group("Q(x) rational functions");
  {
    // Reduction by gcd, monic denominator.
    expect_rf_value(make_rational_function(poly_i({2, 2}), poly_i({4, 4})), poly({1, 2}),
                    poly_i({1}), "(2x+2)/(4x+4) == 1/2");
    expect_rf_value(make_rational_function(poly_i({-1, 0, 1}), poly_i({-1, 1})), poly_i({1, 1}),
                    poly_i({1}), "(x^2-1)/(x-1) == x+1");
    expect_rf_value(make_rational_function(poly_i({0, 2}), poly_i({4})), poly({0, 1, 1, 2}),
                    poly_i({1}), "2x/4 == x/2");
    expect_rf_value(make_rational_function(poly_i({1}), poly_i({-2, -2})), poly({-1, 2}),
                    poly_i({1, 1}), "1/(-2x-2) == (-1/2)/(x+1)");
    const auto bad_den = make_rational_function(poly_i({1}), QPoly{});
    expect_err(ErrorCode::DivisionByZero, "make_rational_function(_, 0)", !bad_den.ok,
               bad_den.error.code);
    expect_rf_value(make_rational_function(QPoly{}, poly_i({-1, 1})), QPoly{}, poly_i({1}),
                    "0/(x-1) == 0");
    // Arithmetic in Q(x).
    const RationalFunction one_x = rf_num_den(poly_i({1}), poly_i({0, 1}));
    const RationalFunction one_xp1 = rf_num_den(poly_i({1}), poly_i({1, 1}));
    expect_rf_value(add(one_x, one_xp1), poly_i({1, 2}), poly_i({0, 1, 1}),
                    "1/x + 1/(x+1) == (2x+1)/(x^2+x)");
    expect_rf_value(mul(rf_num_den(poly_i({1, 1}), poly_i({-1, 1})),
                        rf_num_den(poly_i({-1, 1}), poly_i({1, 1}))),
                    poly_i({1}), poly_i({1}), "(x+1)/(x-1) * (x-1)/(x+1) == 1");
    expect_rf_value(inv(rf_num_den(poly_i({0, 2}), poly_i({1, 1}))), poly({1, 2, 1, 2}),
                    poly_i({0, 1}), "inv(2x/(x+1)) == (x+1)/(2x)");
    expect_rf_value(pow(rf_num_den(poly_i({1, 1}), poly_i({2})), 2), poly({1, 4, 1, 2, 1, 4}),
                    poly_i({1}), "((x+1)/2)^2 == (x^2+2x+1)/4");
    expect_rf_value(div(rf_num_den(poly_i({1, 1}), poly_i({0, 1})), one_x), poly_i({1, 1}),
                    poly_i({1}), "((x+1)/x)/(1/x) == x+1");
    const auto inv_zero = inv(rf_zero());
    expect_err(ErrorCode::DivisionByZero, "inv(0) in Q(x)", !inv_zero.ok, inv_zero.error.code);
    const auto pow_zero_neg = pow(rf_zero(), -1);
    expect_err(ErrorCode::DivisionByZero, "0^(-1) in Q(x)", !pow_zero_neg.ok,
               pow_zero_neg.error.code);
    // Formal derivative in Q(x): ((x^2+1)/x)' = (x^2-1)/x^2; (x^3+x+1)' = 3x^2+1.
    expect_rf_value(derivative(rf_num_den(poly_i({1, 0, 1}), poly_i({0, 1}))), poly_i({-1, 0, 1}),
                    poly_i({0, 0, 1}), "((x^2+1)/x)' == (x^2-1)/x^2");
    expect_rf_value(derivative(rf_poly(f)), f_prime, poly_i({1}), "(x^3+x+1)' == 3x^2+1");
    Limits tight;
    tight.max_degree = 1;
    const auto over = make_rational_function(poly_i({0, 0, 1}), poly_i({1}), tight);
    expect_err(ErrorCode::BudgetExceeded, "make_rational_function degree over limit", !over.ok,
               over.error.code);
  }

  group("is_square_in_qx");
  {
    const auto sq = [&](const QPoly& p, bool expected, const std::string& id) {
      const auto r = is_square_in_qx(p);
      check(r.ok && r.value == expected, id);
    };
    sq(f, false, "x^3+x+1 is not a square in Q(x)");
    sq(poly_i({0, 0, 1}), true, "x^2 is a square in Q(x)");
    sq(poly_i({0, 0, 4}), true, "4x^2 is a square in Q(x)");
    sq(poly_i({0, 0, 2}), false, "2x^2 is not a square in Q(x) (leading coefficient)");
    sq(poly_i({1, 2, 1}), true, "(x+1)^2 is a square in Q(x)");
    sq(poly_i({1, 0, 1}), false, "x^2+1 is not a square in Q(x)");
    sq(poly_i({1, 0, 2, 0, 1}), true, "(x^2+1)^2 is a square in Q(x)");
    sq(poly_i({0, 0, 1, 2, 1}), true, "(x(x+1))^2 is a square in Q(x)");
    sq(poly_i({0, 0, 0, 0, 1}), true, "x^4 is a square in Q(x)");
    sq(poly_i({0, 0, 0, 1}), false, "x^3 is not a square in Q(x)");
    sq(f_sq, true, "(x^3+x+1)^2 is a square in Q(x)");
    sq(poly_i({4}), true, "4 is a square in Q");
    sq(poly_i({2}), false, "2 is not a square in Q");
    sq(poly_i({-1}), false, "-1 is not a square in Q");
    sq(poly({1, 4}), true, "1/4 is a square in Q");
    sq(QPoly{}, true, "0 is a square in Q(x)");
  }

  group("make_function_field: irreducibility");
  {
    const FunctionField F = field_ok(f, "y^2 = x^3+x+1");
    check(F.f() == f, "stored f(x) == input");
    const auto sq_x2 = make_function_field(poly_i({0, 0, 1}));
    expect_err(ErrorCode::ReducibleModulus, "y^2 = x^2 rejected (square)", !sq_x2.ok,
               sq_x2.error.code);
    const auto sq_f = make_function_field(f_sq);
    expect_err(ErrorCode::ReducibleModulus, "y^2 = (x^3+x+1)^2 rejected", !sq_f.ok,
               sq_f.error.code);
    const auto sq_const = make_function_field(poly_i({4}));
    expect_err(ErrorCode::ReducibleModulus, "y^2 = 4 rejected", !sq_const.ok, sq_const.error.code);
    const auto zero_f = make_function_field(QPoly{});
    expect_err(ErrorCode::InvalidPolynomial, "y^2 = 0 rejected", !zero_f.ok, zero_f.error.code);
    field_ok(poly_i({2}), "y^2 = 2 accepted");
    field_ok(poly_i({1, 0, 1}), "y^2 = x^2+1 accepted");
    field_ok(poly_i({0, 0, 2}), "y^2 = 2x^2 accepted (leading coefficient not a square)");
    Limits tight;
    tight.max_degree = 2;
    const auto over = make_function_field(f, tight);
    expect_err(ErrorCode::BudgetExceeded, "y^2 = x^3+x+1 with max_degree=2", !over.ok,
               over.error.code);
    check(!FunctionField{}.valid(), "default FunctionField is invalid");
  }

  group("function-field arithmetic: y^2 = x^3+x+1");
  const FunctionField F = field_ok(f, "y^2 = x^3+x+1 (arithmetic)");
  const FFElement one = ff_one(F);
  const FFElement zero = ff_zero(F);
  const FFElement y = ff_y(F);
  const FFElement x_elem = ff_poly(F, poly_i({0, 1}));  // x
  {
    expect_ff(y, QPoly{}, poly_i({1}), "generator y == 0 + 1*y");
    expect_ff(one, poly_i({1}), QPoly{}, "one == 1");
    check(unwrap(is_zero(zero), "is_zero(zero)"), "is_zero(zero) is true");
    check(!unwrap(is_zero(y), "is_zero(y)"), "is_zero(y) is false");
    expect_ff(unwrap(mul(y, y), "y*y"), f, QPoly{}, "y*y == f(x)");
    expect_ff(unwrap(pow(y, 4), "y^4"), f_sq, QPoly{}, "y^4 == (x^3+x+1)^2 (pow)");
    FFElement y2 = unwrap(mul(y, y), "y*y (y^4)");
    y2 = unwrap(mul(unwrap(mul(y2, y), "y^3"), y), "y^4 (repeated mul)");
    expect_ff(y2, f_sq, QPoly{}, "y*y*y*y == (x^3+x+1)^2");
    expect_ff(unwrap(pow(y, 0), "y^0"), poly_i({1}), QPoly{}, "y^0 == 1");
    // (1+y)(1-y) == 1 - (x^3+x+1) == -x^3 - x.
    const FFElement one_plus_y = unwrap(add(one, y), "1+y");
    const FFElement one_minus_y = unwrap(sub(one, y), "1-y");
    expect_ff(unwrap(mul(one_plus_y, one_minus_y), "(1+y)(1-y)"), poly_i({0, -1, 0, -1}), QPoly{},
              "(1+y)(1-y) == -x^3 - x");
    // (1+y)^2 == f + 1 + 2y.
    expect_ff(unwrap(pow(one_plus_y, 2), "(1+y)^2"), poly_i({2, 1, 0, 1}), poly_i({2}),
              "(1+y)^2 == (x^3+x+2) + 2y");
    // add/sub/neg.
    const FFElement u = ff_ab(F, rf_poly(poly_i({2, 1})), rf_one());    // 2 + x + y
    const FFElement v = ff_ab(F, rf_poly(poly_i({1, -1})), rf_const(2));  // 1 - x + 2y
    expect_ff(unwrap(add(u, v), "u+v"), poly_i({3}), poly_i({3}), "u+v == 3 + 3y");
    expect_ff(unwrap(sub(u, v), "u-v"), poly_i({1, 2}), poly_i({-1}), "u-v == 1+2x - y");
    expect_ff(unwrap(neg(u), "-u"), poly_i({-2, -1}), poly_i({-1}), "-u == -2-x-y");
    // u*v: a = (x+2)(1-x) + 2f, b = 2(x+2) + (1-x).
    expect_ff(unwrap(mul(u, v), "u*v"), poly_i({4, 1, -1, 2}), poly_i({5, 1}),
              "u*v == (2x^3 - x^2 + x + 4) + (x+5)y");
    // Conjugates and norm.
    expect_ff(unwrap(conjugate(y), "conj(y)"), QPoly{}, poly_i({-1}), "conj(y) == -y");
    expect_ff(unwrap(conjugate(one_plus_y), "conj(1+y)"), poly_i({1}), poly_i({-1}),
              "conj(1+y) == 1 - y");
    expect_rf_value(norm(y), poly_i({-1, -1, 0, -1}), poly_i({1}), "N(y) == -f");
    expect_rf_value(norm(one_plus_y), poly_i({0, -1, 0, -1}), poly_i({1}), "N(1+y) == 1-f");
    expect_rf_value(norm(ff_ab(F, rf_const(2), rf_const(3))), poly_i({-5, -9, 0, -9}),
                    poly_i({1}), "N(2+3y) == 4 - 9f");
    check(ff_eq(unwrap(mul(u, unwrap(conjugate(u), "conj(u)")), "u*conj(u)"),
                ff_ab(F, unwrap(norm(u), "norm(u)"), rf_zero())),
          "u * conj(u) == N(u) (as an element of Q(x))");
  }
  group("function-field inversion and division");
  {
    // inv(y) == y / (x^3+x+1).
    const FFElement inv_y = unwrap(inv(y), "inv(y)");
    expect_ff_rf(inv_y, rf_zero(), rf_num_den(poly_i({1}), f), "inv(y) == y/(x^3+x+1)");
    check(ff_eq(inv_y, unwrap(div(one, y), "1/y")), "1/y == inv(y)");
    check(ff_eq(unwrap(mul(y, inv_y), "y*inv(y)"), one), "y * inv(y) == 1");
    check(ff_eq(unwrap(pow(y, -1), "y^(-1)"), inv_y), "y^(-1) == inv(y)");
    // inv(1+y) == (1 - y)/(1 - f), via the norm.
    const FFElement one_plus_y = unwrap(add(one, y), "1+y");
    expect_ff_rf(unwrap(inv(one_plus_y), "inv(1+y)"), rf_num_den(poly_i({1}), poly_i({0, -1, 0, -1})),
                 rf_num_den(poly_i({-1}), poly_i({0, -1, 0, -1})), "inv(1+y) == (1-y)/(1-f)");
    check(ff_eq(unwrap(mul(one_plus_y, unwrap(inv(one_plus_y), "inv(1+y) (check)")),
                        "(1+y)*inv(1+y)"),
                one),
          "(1+y) * inv(1+y) == 1");
    // Non-zero element round-trips: div(mul(u, v), v) == u and div(u, v) * v == u.
    const FFElement u = ff_ab(F, rf_poly(poly_i({2, 1})), rf_one());
    const FFElement v = ff_ab(F, rf_poly(poly_i({1, -1})), rf_const(2));
    check(ff_eq(unwrap(div(unwrap(mul(u, v), "u*v (round trip)"), v), "(u*v)/v"), u),
          "div(mul(u,v), v) == u");
    check(ff_eq(unwrap(mul(unwrap(div(u, v), "u/v"), v), "(u/v)*v"), u), "mul(div(u,v), v) == u");
    check(ff_eq(unwrap(mul(u, unwrap(inv(u), "inv(u)")), "u*inv(u)"), one),
          "u * inv(u) == 1");
    check(ff_eq(unwrap(pow(ff_const(F, 2), 3), "2^3"), ff_const(F, 8)), "2^3 == 8");
    const auto div_by_zero = div(one, zero);
    expect_err(ErrorCode::DivisionByZero, "div(one, zero)", !div_by_zero.ok, div_by_zero.error.code);
    const auto inv_zero = inv(zero);
    expect_err(ErrorCode::DivisionByZero, "inv(zero)", !inv_zero.ok, inv_zero.error.code);
    const auto pow_zero_neg = pow(zero, -1);
    expect_err(ErrorCode::DivisionByZero, "zero^(-1)", !pow_zero_neg.ok, pow_zero_neg.error.code);
    // Elements of different function fields are rejected, never coerced.
    const FunctionField G = field_ok(poly_i({1, 0, 1}), "y^2 = x^2+1");
    const auto cross = add(y, ff_y(G));
    expect_err(ErrorCode::DomainMismatch, "add across different f", !cross.ok, cross.error.code);
    const auto cross_eq = equal_same_field(y, ff_y(G));
    expect_err(ErrorCode::DomainMismatch, "equal_same_field across different f", !cross_eq.ok,
               cross_eq.error.code);
  }
  group("function-field elements with Q(x) coefficients");
  {
    // 1/(x+1) + (1/x) y, multiplied by (x+1): == 1 + ((x+1)/x) y.
    const FFElement e = ff_ab(F, rf_num_den(poly_i({1}), poly_i({1, 1})),
                              rf_num_den(poly_i({1}), poly_i({0, 1})));
    expect_ff_rf(unwrap(mul(e, ff_poly(F, poly_i({1, 1}))), "(1/(x+1)+(1/x)y)*(x+1)"), rf_one(),
                 rf_num_den(poly_i({1, 1}), poly_i({0, 1})), "((x+1)/x) y coefficient");
    // A Q(x)-only element inverts like a rational function: inv(1/x) == x.
    expect_ff(unwrap(inv(ff_ab(F, rf_num_den(poly_i({1}), poly_i({0, 1})), rf_zero())),
                    "inv(1/x)"), poly_i({0, 1}), QPoly{}, "inv(1/x) == x");
    // from_ab normalizes unreduced parts: (2x+2)/(4x+4) becomes 1/2.
    const FFElement unreduced =
        ff_ab(F, rf_num_den(poly_i({2, 2}), poly_i({4, 4})), rf_one());
    expect_ff(unreduced, poly({1, 2}), poly_i({1}), "from_ab reduces (2x+2)/(4x+4) to 1/2");
  }
  group("differentiation: dy/dx = f'(x)/(2y)");
  {
    const FFElement dy = unwrap(dy_dx(F), "dy_dx(F)");
    check(dy.a().is_zero(), "dy/dx has a-part 0");
    // dy/dx == (3x^2+1)/(2y) == ((3x^2+1)/(2f)) * y; stored reduced.
    expect_rf_value(make_rational_function(poly_i({1, 0, 3}), poly_i({2, 2, 0, 2})),
                    poly({1, 2, 0, 1, 3, 2}), f,
                    "((3x^2+1)/(2f)) reduces to (1/2 + (3/2)x^2)/f");
    expect_ff_rf(dy, rf_zero(), rf_num_den(poly_i({1, 0, 3}), poly_i({2, 2, 0, 2})),
                 "dy/dx == ((3x^2+1)/(2f)) * y");
    // Cross-multiplication: 2*y*(dy/dx) == f'(x).
    const FFElement two_y = unwrap(mul(ff_const(F, 2), y), "2y");
    expect_ff(unwrap(mul(two_y, dy), "2y*(dy/dx)"), f_prime, QPoly{},
              "2*y*(dy/dx) == 3x^2+1");
    // derivative(y) is dy/dx; derivative(x) is 1; derivative of a
    // Q(x)-only element is the formal derivative.
    check(ff_eq(unwrap(derivative(y), "derivative(y)"), dy), "derivative(y) == dy/dx");
    expect_ff(unwrap(derivative(x_elem), "derivative(x)"), poly_i({1}), QPoly{},
              "derivative(x) == 1");
    expect_ff(unwrap(derivative(ff_poly(F, f)), "derivative(f(x))"), f_prime, QPoly{},
              "derivative(f(x)) == f'(x)");
    check(ff_eq(unwrap(derivative(unwrap(add(one, y), "1+y (deriv)")), "derivative(1+y)"), dy),
          "derivative(1+y) == dy/dx");
    // Product rule, checked independently: (x*y)' == y + x*(dy/dx).
    const FFElement xy = ff_ab(F, rf_zero(), rf_poly(poly_i({0, 1})));  // x*y
    const FFElement expected =
        unwrap(add(y, unwrap(mul(x_elem, dy), "x*(dy/dx)")), "y + x*(dy/dx)");
    check(ff_eq(unwrap(derivative(xy), "derivative(x*y)"), expected),
          "derivative(x*y) == y + x*(dy/dx) (product rule)");
    // Constant field: y^2 = 2 has dy/dx == 0.
    const FunctionField F2 = field_ok(poly_i({2}), "y^2 = 2");
    expect_ff(unwrap(dy_dx(F2), "dy/dx for y^2=2"), QPoly{}, QPoly{},
              "dy/dx == 0 for y^2 = 2");
    expect_ff(unwrap(derivative(ff_y(F2)), "derivative(y) for y^2=2"), QPoly{}, QPoly{},
              "derivative(y) == 0 for y^2 = 2");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_function_field", "algebraic", suite_algebraic_function_field);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
