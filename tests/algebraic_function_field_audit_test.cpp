// algebraic_function_field_audit_test — general function fields
// K = Q(x)[y]/(m), m monic of arbitrary degree in y.
// Standalone main via the shared harness (like algebraic_kpoly_test),
// so the file also compiles on its own against libsymmath plus
// src/algebra/algebraic_function_field.cpp. Oracles are EXACT
// coefficient vectors computed by hand; production code contains no
// case tables.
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

FunctionField legacy_field(const QPoly& f, const std::string& id) {
  const auto r = make_function_field(f);
  check(r.ok, id + ": make_function_field succeeds");
  return r.value;
}
FunctionField poly_field(const std::vector<QPoly>& coeffs, const std::string& id) {
  const auto r = make_function_field_from_poly_coeffs(coeffs);
  check(r.ok, id + ": make_function_field_from_poly_coeffs succeeds");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message
                       << "\n";
  return r.value;
}
FunctionField rf_field(const std::vector<RationalFunction>& coeffs, const std::string& id) {
  const auto r = make_function_field_from_modulus(coeffs);
  check(r.ok, id + ": make_function_field_from_modulus succeeds");
  return r.value;
}

FFElement elem_rf_coeffs(const FunctionField& F, const std::vector<RationalFunction>& cs) {
  return unwrap(from_coefficients(F, cs), "from_coefficients(RF)");
}
FFElement elem_poly_coeffs(const FunctionField& F, const std::vector<QPoly>& cs) {
  std::vector<RationalFunction> rf;
  for (const QPoly& p : cs) rf.push_back(rf_poly(p));
  return unwrap(from_coefficients(F, rf), "from_coefficients(poly)");
}
FFElement ff_y(const FunctionField& F) { return unwrap(generator(F), "generator y"); }
FFElement ff_one(const FunctionField& F) { return unwrap(one(F), "one"); }
FFElement ff_zero(const FunctionField& F) { return unwrap(zero(F), "zero"); }
FFElement ff_const(const FunctionField& F, long long n, long long d = 1) {
  return unwrap(from_rational(F, R(n, d)), "from_rational");
}
FFElement ff_poly(const FunctionField& F, const QPoly& p) {
  return unwrap(from_polynomial(F, p), "from_polynomial");
}
bool ff_eq(const FFElement& a, const FFElement& b) {
  const auto r = equal_same_field(a, b);
  return r.ok && r.value;
}
// Expected coefficients as polynomials (denominator 1), one per y^i.
void expect_elem_poly(const FFElement& got, const std::vector<QPoly>& expected,
                      const std::string& id) {
  bool ok = got.coeffs().size() == expected.size();
  if (ok)
    for (std::size_t i = 0; i < expected.size(); ++i)
      if (got.coeffs()[i].num != expected[i] || got.coeffs()[i].den != QPoly{Rational{1}})
        ok = false;
  check(ok, id + ": polynomial coefficients match");
  if (!ok) std::cout << "  got coeffs size " << got.coeffs().size() << ", expected "
                     << expected.size() << "\n";
}
// Expected coefficients as (num, den) rational functions.
void expect_elem_rf(const FFElement& got,
                    const std::vector<std::pair<QPoly, QPoly>>& expected,
                    const std::string& id) {
  bool ok = got.coeffs().size() == expected.size();
  if (ok)
    for (std::size_t i = 0; i < expected.size(); ++i)
      if (got.coeffs()[i].num != expected[i].first || got.coeffs()[i].den != expected[i].second)
        ok = false;
  check(ok, id + ": rational-function coefficients match");
  if (!ok) std::cout << "  got coeffs size " << got.coeffs().size() << ", expected "
                     << expected.size() << "\n";
}

// D(m) == 0 as dm/dx + (dm/dy)*(dy/dx) == 0, plus the full modulus
// reducing to the zero element. `coeffs` are the Q[x] coefficients of
// m (ascending, last one {1}); Mx/My are built from them in the test.
void check_dm_zero(const FunctionField& F, const std::vector<QPoly>& coeffs,
                   const std::string& id) {
  const std::size_t n = coeffs.size() - 1;
  std::vector<RationalFunction> mx_rf;
  for (std::size_t i = 0; i < n; ++i) mx_rf.push_back(unwrap(derivative(rf_poly(coeffs[i])),
                                                             "d coeff/dx"));
  std::vector<RationalFunction> my_rf;
  for (std::size_t j = 0; j < n; ++j)
    my_rf.push_back(unwrap(mul(rf_poly(coeffs[j + 1]), rf_const(static_cast<long long>(j + 1))),
                            "My coefficient"));
  const FFElement Mx = elem_rf_coeffs(F, mx_rf);
  const FFElement My = elem_rf_coeffs(F, my_rf);
  const FFElement dy = unwrap(dy_dx(F), "dy_dx (D(m))");
  const FFElement sum = unwrap(add(Mx, unwrap(mul(My, dy), "My*dy")), "Mx + My*dy");
  check(ff_eq(sum, ff_zero(F)), id + ": dm/dx + (dm/dy)*(dy/dx) == 0");
  std::vector<RationalFunction> full;
  for (const QPoly& p : coeffs) full.push_back(rf_poly(p));
  const FFElement full_elem = elem_rf_coeffs(F, full);
  check(full_elem.is_zero(), id + ": m(x,y) itself reduces to 0 in the field");
  check(unwrap(derivative(full_elem), "derivative(m)").is_zero(),
        id + ": derivative of the reduced modulus (0) is 0");
}

int suite_algebraic_function_field_audit() {
  group("legacy quadratic y^2 = x^3+x+1 still works");
  {
    const QPoly f = poly_i({1, 1, 0, 1});      // x^3 + x + 1
    const QPoly f_prime = poly_i({1, 0, 3});   // 3x^2 + 1
    const FunctionField F = legacy_field(f, "y^2 = x^3+x+1");
    check(F.degree() == 2 && F.f() == f, "legacy degree 2 and f() preserved");
    const FFElement y = ff_y(F);
    expect_elem_poly(unwrap(mul(y, y), "y*y"), {f, QPoly{}}, "y*y == x^3+x+1");
    const FFElement dy = unwrap(dy_dx(F), "dy_dx");
    check(dy.a().is_zero(), "dy/dx has a-part 0");
    expect_elem_rf(dy, {{QPoly{}, poly_i({1})}, {poly({1, 2, 0, 1, 3, 2}), f}},
                   "dy/dx == ((3x^2+1)/(2f)) * y");
    const FFElement two_y = unwrap(mul(ff_const(F, 2), y), "2y");
    expect_elem_poly(unwrap(mul(two_y, dy), "2y*dy"), {f_prime, QPoly{}},
                     "2*y*(dy/dx) == 3x^2+1");
    check(ff_eq(unwrap(derivative(y), "derivative(y)"), dy), "derivative(y) == dy/dx");
  }

  group("y^2 = x: dy/dx = 1/(2y)");
  {
    const FunctionField F = legacy_field(poly_i({0, 1}), "y^2 = x");
    expect_elem_poly(unwrap(pow(ff_y(F), 2), "y^2"), {poly_i({0, 1}), QPoly{}}, "y^2 == x");
    const FFElement dy = unwrap(dy_dx(F), "dy_dx y^2=x");
    expect_elem_rf(dy, {{QPoly{}, poly_i({1})}, {poly({1, 2}), poly_i({0, 1})}},
                   "dy/dx == (1/(2x)) * y  (= 1/(2y))");
    check(ff_eq(unwrap(derivative(ff_y(F)), "derivative(y)"), dy), "derivative(y) == dy/dx");
    const FFElement two_y = unwrap(mul(ff_const(F, 2), ff_y(F)), "2y");
    expect_elem_poly(unwrap(mul(two_y, dy), "2y*dy"), {poly_i({1}), QPoly{}}, "2y*(dy/dx) == 1");
  }

  group("y^3 = x: dy/dx = 1/(3y^2)");
  {
    const FunctionField F =
        poly_field({poly_i({0, -1}), QPoly{}, QPoly{}, poly_i({1})}, "y^3 = x");
    expect_elem_poly(unwrap(pow(ff_y(F), 3), "y^3"), {poly_i({0, 1}), QPoly{}, QPoly{}},
                     "y^3 == x");
    const FFElement dy = unwrap(dy_dx(F), "dy_dx y^3=x");
    expect_elem_rf(dy,
                   {{QPoly{}, poly_i({1})}, {poly({1, 3}), poly_i({0, 1})},
                    {QPoly{}, poly_i({1})}},
                   "dy/dx == (1/(3x)) * y  (= 1/(3y^2))");
    const FFElement three_y2 = unwrap(mul(ff_const(F, 3), unwrap(pow(ff_y(F), 2), "y^2")),
                                      "3y^2");
    expect_elem_poly(unwrap(mul(three_y2, dy), "3y^2*dy"), {poly_i({1}), QPoly{}, QPoly{}},
                     "3y^2*(dy/dx) == 1");
  }

  group("y^5 = x+1: dy/dx = 1/(5y^4)");
  {
    const FunctionField F = poly_field({poly_i({-1, -1}), QPoly{}, QPoly{}, QPoly{}, QPoly{},
                                        poly_i({1})},
                                       "y^5 = x+1");
    expect_elem_poly(unwrap(pow(ff_y(F), 5), "y^5"),
                     {poly_i({1, 1}), QPoly{}, QPoly{}, QPoly{}, QPoly{}}, "y^5 == x+1");
    const FFElement dy = unwrap(dy_dx(F), "dy_dx y^5=x+1");
    expect_elem_rf(dy,
                   {{QPoly{}, poly_i({1})}, {poly({1, 5}), poly_i({1, 1})}, {QPoly{}, poly_i({1})},
                    {QPoly{}, poly_i({1})}, {QPoly{}, poly_i({1})}},
                   "dy/dx == (1/(5(x+1))) * y  (= 1/(5y^4))");
    const FFElement five_y4 = unwrap(mul(ff_const(F, 5), unwrap(pow(ff_y(F), 4), "y^4")),
                                     "5y^4");
    expect_elem_poly(unwrap(mul(five_y4, dy), "5y^4*dy"),
                     {poly_i({1}), QPoly{}, QPoly{}, QPoly{}, QPoly{}}, "5y^4*(dy/dx) == 1");
  }

  group("y^3 + x*y + 1 = 0: dy/dx = -y/(3y^2+x)");
  {
    const std::vector<QPoly> coeffs = {poly_i({1}), poly_i({0, 1}), QPoly{}, poly_i({1})};
    const FunctionField F = poly_field(coeffs, "y^3+xy+1");
    const FFElement dy = unwrap(dy_dx(F), "dy_dx y^3+xy+1");
    check(ff_eq(unwrap(derivative(ff_y(F)), "derivative(y)"), dy), "derivative(y) == dy/dx");
    // My = x + 3y^2; My * dy/dx == -y.
    const FFElement My = elem_poly_coeffs(F, {poly_i({0, 1}), QPoly{}, poly_i({3})});
    expect_elem_poly(unwrap(mul(My, dy), "My*dy"), {QPoly{}, poly_i({-1}), QPoly{}},
                     "(x+3y^2)*(dy/dx) == -y");
    // Norm of y is the product of the roots: -c_0 = -1.
    const auto norm_y = unwrap(norm(ff_y(F)), "norm(y)");
    check(norm_y.num == QPoly{RI(-1)} && norm_y.den == QPoly{Rational{1}}, "norm(y) == -1");
    check_dm_zero(F, coeffs, "y^3+xy+1");
  }

  group("y^4 + x*y^2 + x^2 + 1 = 0: dy/dx = -(y^2+2x)/(4y^3+2xy)");
  {
    const std::vector<QPoly> coeffs = {poly_i({1, 0, 1}), QPoly{}, poly_i({0, 1}), QPoly{},
                                       poly_i({1})};
    const FunctionField F = poly_field(coeffs, "y^4+xy^2+x^2+1");
    const FFElement dy = unwrap(dy_dx(F), "dy_dx y^4+xy^2+x^2+1");
    check(ff_eq(unwrap(derivative(ff_y(F)), "derivative(y)"), dy), "derivative(y) == dy/dx");
    // My = 2x*y + 4y^3; My * dy/dx == -(2x + y^2).
    const FFElement My = elem_poly_coeffs(F, {QPoly{}, poly_i({0, 2}), QPoly{}, poly_i({4})});
    expect_elem_poly(unwrap(mul(My, dy), "My*dy"),
                     {poly_i({0, -2}), QPoly{}, poly_i({-1}), QPoly{}},
                     "(2xy+4y^3)*(dy/dx) == -(2x+y^2)");
    check_dm_zero(F, coeffs, "y^4+xy^2+x^2+1");
  }

  group("derivation rules in y^3+xy+1=0");
  {
    const FunctionField F =
        poly_field({poly_i({1}), poly_i({0, 1}), QPoly{}, poly_i({1})}, "rules field");
    const FFElement a = elem_poly_coeffs(F, {poly_i({1, 2}), poly_i({1}), poly_i({3})});
    const FFElement b = elem_poly_coeffs(F, {poly_i({0, 1}), poly_i({-1}), poly_i({2})});
    const FFElement Da = unwrap(derivative(a), "D(a)");
    const FFElement Db = unwrap(derivative(b), "D(b)");
    check(ff_eq(unwrap(derivative(unwrap(add(a, b), "a+b")), "D(a+b)"),
                unwrap(add(Da, Db), "D(a)+D(b)")),
          "D(a+b) == D(a)+D(b)");
    check(ff_eq(unwrap(derivative(unwrap(mul(a, b), "a*b")), "D(a*b)"),
                unwrap(add(unwrap(mul(Da, b), "D(a)*b"), unwrap(mul(a, Db), "a*D(b)")), "rhs")),
          "D(a*b) == D(a)*b + a*D(b)");
    check(ff_eq(unwrap(derivative(unwrap(inv(a), "1/a")), "D(1/a)"),
                unwrap(neg(unwrap(div(Da, unwrap(pow(a, 2), "a^2")), "D(a)/a^2")), "neg")),
          "D(1/a) == -D(a)/a^2");
    const FFElement quot_num = unwrap(sub(unwrap(mul(Da, b), "D(a)*b"),
                                          unwrap(mul(a, Db), "a*D(b)")), "D(a)*b - a*D(b)");
    check(ff_eq(unwrap(derivative(unwrap(div(a, b), "a/b")), "D(a/b)"),
                unwrap(div(quot_num, unwrap(pow(b, 2), "b^2")), "rhs")),
          "D(a/b) == (D(a)*b - a*D(b))/b^2");
    const FFElement rhs3 = unwrap(
        mul(unwrap(mul(unwrap(pow(a, 2), "a^2"), Da), "a^2*D(a)"), ff_const(F, 3)), "rhs3");
    check(ff_eq(unwrap(derivative(unwrap(pow(a, 3), "a^3")), "D(a^3)"), rhs3),
          "D(a^3) == 3*a^2*D(a)");
    const FFElement rhs2 = unwrap(mul(unwrap(mul(a, Da), "a*D(a)"), ff_const(F, 2)),
                                  "rhs2");
    check(ff_eq(unwrap(derivative(unwrap(pow(a, 2), "a^2")), "D(a^2)"), rhs2),
          "D(a^2) == 2*a*D(a)");
  }

  group("multiplication/division round-trip in y^3+xy+1=0");
  {
    const FunctionField F =
        poly_field({poly_i({1}), poly_i({0, 1}), QPoly{}, poly_i({1})}, "round-trip field");
    const FFElement a = elem_poly_coeffs(F, {poly_i({2, 1}), poly_i({1}), poly_i({1})});
    const FFElement b = elem_poly_coeffs(F, {poly_i({0, 1}), poly_i({-1}), poly_i({2})});
    const FFElement y = ff_y(F);
    check(ff_eq(unwrap(mul(unwrap(inv(a), "inv(a)"), a), "inv(a)*a"), ff_one(F)),
          "inv(a)*a == 1");
    check(ff_eq(unwrap(mul(a, unwrap(inv(a), "inv(a)")), "a*inv(a)"), ff_one(F)),
          "a*inv(a) == 1");
    check(ff_eq(unwrap(div(unwrap(mul(a, b), "a*b"), b), "(a*b)/b"), a), "div(mul(a,b),b) == a");
    check(ff_eq(unwrap(mul(unwrap(div(a, b), "a/b"), b), "(a/b)*b"), a), "mul(div(a,b),b) == a");
    check(ff_eq(unwrap(pow(ff_zero(F), 0), "0^0"), ff_one(F)), "0^0 == 1 (pow convention)");
    expect_elem_poly(unwrap(pow(y, 3), "y^3"), {poly_i({-1}), poly_i({0, -1}), QPoly{}},
                     "y^3 == -xy - 1");
    expect_elem_poly(unwrap(pow(y, 4), "y^4"), {QPoly{}, poly_i({-1}), poly_i({0, -1})},
                     "y^4 == -y - x*y^2");
    const auto div_zero = div(ff_one(F), ff_zero(F));
    expect_err(ErrorCode::DivisionByZero, "div(one, zero)", !div_zero.ok, div_zero.error.code);
    const auto inv_zero = inv(ff_zero(F));
    expect_err(ErrorCode::DivisionByZero, "inv(zero)", !inv_zero.ok, inv_zero.error.code);
  }

  group("reducible moduli rejected");
  {
    const auto sq_x2 = make_function_field(poly_i({0, 0, 1}));
    expect_err(ErrorCode::ReducibleModulus, "y^2 = x^2 rejected", !sq_x2.ok, sq_x2.error.code);
    const auto sq_f = make_function_field(poly_i({1, 2, 1, 2, 2, 0, 1}));
    expect_err(ErrorCode::ReducibleModulus, "y^2 = (x^3+x+1)^2 rejected", !sq_f.ok,
               sq_f.error.code);
    const auto double_root = make_function_field_from_poly_coeffs(
        {poly_i({1}), poly_i({-2}), poly_i({1})});
    expect_err(ErrorCode::ReducibleModulus, "y^2-2y+1 = (y-1)^2 rejected", !double_root.ok,
               double_root.error.code);
    const auto cube = make_function_field_from_poly_coeffs(
        {poly_i({0, 0, 0, -1}), QPoly{}, QPoly{}, poly_i({1})});
    expect_err(ErrorCode::ReducibleModulus, "y^3 = x^3 rejected (cube)", !cube.ok,
               cube.error.code);
    const auto y4_16 = make_function_field_from_poly_coeffs(
        {poly_i({-16}), QPoly{}, QPoly{}, QPoly{}, poly_i({1})});
    expect_err(ErrorCode::ReducibleModulus, "y^4 = 16 rejected (square)", !y4_16.ok,
               y4_16.error.code);
    const auto y4_4 = make_function_field_from_poly_coeffs(
        {poly_i({4}), QPoly{}, QPoly{}, QPoly{}, poly_i({1})});
    expect_err(ErrorCode::ReducibleModulus, "y^4+4 rejected (-4*Q(x)^4)", !y4_4.ok,
               y4_4.error.code);
  }

  group("unproven modulus refused when proofs are disabled");
  {
    Limits tight;
    tight.use_modular_factorization = false;
    tight.use_eisenstein = false;
    tight.use_translation = false;
    // y^3+xy+1 needs specialization (with its Q[y] proof engine) here:
    // with modular factorization and Eisenstein disabled, no proof
    // succeeds, so the field must be refused, not accepted.
    const auto refused = make_function_field_from_poly_coeffs(
        {poly_i({1}), poly_i({0, 1}), QPoly{}, poly_i({1})}, tight);
    expect_err(ErrorCode::UnknownIrreducibility, "y^3+xy+1 with proofs disabled",
               !refused.ok, refused.error.code);
  }

  group("degree 1 and rational-function coefficients");
  {
    const FunctionField F = poly_field({poly_i({-2}), poly_i({1})}, "y - 2");
    expect_elem_poly(ff_y(F), {poly_i({2})}, "generator y == 2 for y-2");
    expect_elem_poly(unwrap(dy_dx(F), "dy_dx y-2"), {QPoly{}}, "dy/dx == 0 for y-2");
    // General modulus built from rational functions: y^2 - x/2.
    const FunctionField G = rf_field({rf_num_den(poly_i({0, -1}), poly_i({2})), rf_zero(),
                                      rf_one()},
                                     "y^2 = x/2");
    // The identity y^2 == x/2 as a field element: build x/2 via from_rational_function.
    const FFElement half_x = unwrap(
        from_rational_function(G, rf_num_den(poly_i({0, 1}), poly_i({2}))), "x/2");
    check(ff_eq(unwrap(pow(ff_y(G), 2), "y^2"), half_x), "y^2 == x/2");
    check(ff_eq(unwrap(derivative(ff_y(G)), "derivative(y)"), unwrap(dy_dx(G), "dy_dx")),
          "derivative(y) == dy/dx for y^2=x/2");
  }

  return 0;
}

SYM_MATH_REGISTER("algebraic_function_field_audit", "algebraic",
                  suite_algebraic_function_field_audit);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
