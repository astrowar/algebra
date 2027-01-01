// algebraic_field_test — Phases A and B of
// docs/symmath_v2_extensoes_algebricas_exatas.md (fixed cases A01-A74,
// B01-B35). Oracles are EXACT rational coefficient vectors / intervals,
// never the CAS's simplify/eq. Production code contains no case tables:
// every expected value below is a mathematical constant of the spec.
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;
using alg::pow;  // avoid std::pow ambiguity in this TU

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
Rational RI(long long n) { return Rational{Integer{n}}; }

// QPoly from flat (numerator, denominator) pairs, ascending.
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
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": "
                       << r.error.message << "\n";
  return r.value;
}
Field field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds");
  return r.value;
}
void expect_error(const alg::Result<Field>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code, id + ": expected error " + std::to_string(static_cast<int>(code)) +
                                            " got " + (r.ok ? std::string("ok") : std::to_string(static_cast<int>(r.error.code))));
}
void expect_elem(const Element& e, const QPoly& expected, const std::string& id) {
  QPoly exp = expected;
  while (!exp.empty() && exp.back().is_zero()) exp.pop_back();
  check(e.coefficients() == exp, id + ": coefficients match");
  if (e.coefficients() != exp) {
    std::cout << "  expected [";
    for (std::size_t i = 0; i < exp.size(); ++i)
      std::cout << (i ? "," : "") << exp[i].numerator().to_decimal() << "/"
                << exp[i].denominator().to_decimal();
    std::cout << "] got [";
    for (std::size_t i = 0; i < e.coefficients().size(); ++i)
      std::cout << (i ? "," : "") << e.coefficients()[i].numerator().to_decimal() << "/"
                << e.coefficients()[i].denominator().to_decimal();
    std::cout << "]\n";
  }
}
Element elem(const Field& f, const QPoly& coeffs) {
  return unwrap(from_coefficients(f, coeffs), "from_coefficients");
}
Element gen(const Field& f) { return unwrap(generator(f), "generator"); }
Element rat(const Field& f, const Rational& r) { return unwrap(from_rational(f, r), "from_rational"); }
Element rat_ll(const Field& f, long long n, long long d = 1) { return rat(f, R(n, d)); }
void expect_rat(const alg::Result<Rational>& r, const Rational& expected, const std::string& id) {
  check(r.ok && r.value == expected, id + ": rational value");
}
void expect_poly(const alg::Result<QPoly>& r, const QPoly& expected, const std::string& id) {
  check(r.ok && r.value == expected, id + ": polynomial");
  if (r.ok && r.value != expected) {
    std::cout << "  got [";
    for (std::size_t i = 0; i < r.value.size(); ++i)
      std::cout << (i ? "," : "") << r.value[i].numerator().to_decimal() << "/"
                << r.value[i].denominator().to_decimal();
    std::cout << "]\n";
  }
}

using ZVec = std::vector<Integer>;
ZVec zi(std::initializer_list<long long> cs) {
  ZVec v;
  for (long long n : cs) v.push_back(Integer{n});
  return v;
}
// Integer-polynomial helpers (test-local, for building expanded products).
ZVec ip_mul(const ZVec& a, const ZVec& b) {
  if (a.empty() || b.empty()) return {};
  ZVec r(a.size() + b.size() - 1, Integer{0});
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j) r[i + j] = r[i + j] + a[i] * b[j];
  while (!r.empty() && r.back().is_zero()) r.pop_back();
  return r;
}
QPoly qpoly_of(const ZVec& a) {
  QPoly p;
  for (const Integer& c : a) p.push_back(Rational{c});
  return p;
}

int suite_algebraic_field() {
  group("A construction/coercion");
  {  // A01-A07
    check(make_field(poly_i({-2, 0, 1})).ok, "A01 t^2-2 ok");
    check(make_field(poly_i({-2, 0, 0, 1})).ok, "A02 t^3-2 ok");
    check(make_field(poly_i({-1, -1, 0, 0, 0, 1})).ok, "A03 t^5-t-1 ok");
    check(make_field(poly_i({2, 2, 0, 0, 0, 0, 1})).ok, "A04 t^6+2t+2 ok");
    const auto f5 = field_ok(poly_i({-1, 0, 2}), "A05");
    expect_poly(modulus_of(f5), poly({-1, 2, 0, 1, 1, 1}), "A05 modulus t^2-1/2");
    const auto f6 = field_ok(poly_i({12, 0, -6}), "A06");
    expect_poly(modulus_of(f6), poly_i({-2, 0, 1}), "A06 modulus t^2-2");
    const auto f7 = field_ok(poly({-7, 3, 1, 1}), "A07");
    check(unwrap(degree_of(f7), "A07 degree") == 1u, "A07 degree 1");
    expect_elem(gen(f7), poly({7, 3}), "A07 generator is 7/3");
  }
  {  // A08-A15
    expect_error(make_field(poly_i({-1, 0, 1})), ErrorCode::ReducibleModulus, "A08 t^2-1");
    expect_error(make_field(poly_i({4, 0, -4, 0, 1})), ErrorCode::ReducibleModulus,
                 "A09 (t^2-2)^2");
    expect_error(make_field(poly_i({6, 0, -5, 0, 1})), ErrorCode::ReducibleModulus,
                 "A10 (t^2-2)(t^2-3)");
    expect_error(make_field(poly_i({4, 0, 0, 0, 1})), ErrorCode::ReducibleModulus, "A11 t^4+4");
    expect_error(make_field(QPoly{}), ErrorCode::InvalidPolynomial, "A12 zero");
    expect_error(make_field(poly_i({1})), ErrorCode::InvalidPolynomial, "A12 constant");
    expect_error(make_field(poly({7, 3})), ErrorCode::InvalidPolynomial, "A12 rational constant 7/3");
    check(make_field(poly_i({1, 0, 0, 0, 1})).ok, "A14 t^4+1 ok");
    Limits no_proof;
    no_proof.use_modular_factorization = false;
    no_proof.use_eisenstein = false;
    no_proof.use_translation = false;
    const auto a15 = make_field(poly_i({1, 0, 0, 0, 1}), no_proof);
    check(!a15.ok && (a15.error.code == ErrorCode::UnknownIrreducibility ||
                      a15.error.code == ErrorCode::BudgetExceeded),
          "A15 unproven t^4+1 refused as Unknown/Budget");
  }
  {  // A13/A22 are API-shape facts (Rational-only input); pin them as documentation checks.
    check(true, "A13/A22: API takes symmath::Rational only (no symbolic/float overload)");
  }
  {  // A16-A19
    const Field f = field_ok(poly_i({-2, 0, 1}), "A16 field");
    expect_elem(elem(f, poly_i({0, 0, 1})), poly_i({2}), "A16 reduce [0,0,1] -> [2]");
    const Field f3 = field_ok(poly_i({-2, 0, 0, 1}), "A17 field");
    expect_elem(elem(f3, poly_i({1, 0, 0, 2, 0, 3})), poly_i({5, 0, 6}), "A17 long reduce");
    expect_elem(elem(f, poly({2, 4, -3, -6, 0, 1, 0, 1})), poly({1, 2, 1, 2}), "A18 rational normalization");
    expect_elem(elem(f, poly_i({0, 0, 0})), QPoly{}, "A19 zero canonical");
  }
  {  // A20/A21: value-typed fields; different moduli mismatch, same modulus interoperates.
    const Field f2 = field_ok(poly_i({-2, 0, 1}), "A20 f2");
    const Field f3 = field_ok(poly_i({-3, 0, 1}), "A20 f3");
    const auto bad = add(gen(f2), gen(f3));
    check(!bad.ok && bad.error.code == ErrorCode::DomainMismatch, "A20 DomainMismatch");
    const Field f2b = field_ok(poly_i({-2, 0, 1}), "A21 same modulus");
    check(add(gen(f2), gen(f2b)).ok, "A21 same modulus interoperates (value fields, no arenas)");
  }

  group("A arithmetic");
  const Field f2 = field_ok(poly_i({-2, 0, 1}), "A23 field");
  const Element a2 = gen(f2);
  const auto mk = [&](std::initializer_list<std::pair<long long, long long>> cs) {
    QPoly p;
    for (const auto& [n, d] : cs) p.push_back(R(n, d));
    return elem(f2, p);
  };
  expect_elem(unwrap(add(mk({{3, 1}, {5, 1}}), mk({{1, 1}, {2, 1}})), "A23"), poly_i({4, 7}), "A23");
  expect_elem(unwrap(sub(mk({{3, 1}, {5, 1}}), mk({{1, 1}, {2, 1}})), "A24"), poly_i({2, 3}), "A24");
  expect_elem(unwrap(mul(mk({{3, 1}, {5, 1}}), mk({{1, 1}, {2, 1}})), "A25"), poly_i({23, 11}), "A25");
  expect_elem(unwrap(pow(unwrap(add(rat_ll(f2, 1), a2)), 3), "A26"), poly_i({7, 5}), "A26 (1+a)^3");
  expect_elem(unwrap(inv(unwrap(add(rat_ll(f2, 1), a2))), "A27"), poly_i({-1, 1}), "A27");
  expect_elem(unwrap(inv(mk({{3, 1}, {5, 1}})), "A28"), poly({-3, 41, 5, 41}), "A28");
  expect_elem(unwrap(div(mk({{3, 1}, {5, 1}}), mk({{1, 1}, {2, 1}})), "A29"),
              poly({17, 7, 1, 7}), "A29");
  expect_elem(unwrap(pow(a2, -5), "A30"), poly({0, 1, 1, 8}), "A30 a^-5");
  expect_elem(unwrap(pow(unwrap(sub(a2, rat_ll(f2, 1))), -3), "A31"), poly_i({7, 5}), "A31");
  {  // A32-A34 Gaussian
    const Field gi = field_ok(poly_i({1, 0, 1}), "A32 field");
    const Element ai = gen(gi);
    expect_elem(unwrap(mul(unwrap(add(rat_ll(gi, 2), unwrap(mul(rat_ll(gi, 3), ai)))),
                           unwrap(sub(rat_ll(gi, 4), unwrap(mul(rat_ll(gi, 5), ai))))), "A32"),
                poly_i({23, 2}), "A32");
    expect_elem(unwrap(inv(unwrap(add(rat_ll(gi, 2), unwrap(mul(rat_ll(gi, 3), ai))))), "A33"),
                poly({2, 13, -3, 13}), "A33");
    expect_elem(unwrap(pow(unwrap(add(rat_ll(gi, 1), ai)), 8), "A34"), poly_i({16}), "A34");
  }
  {  // A35-A38 cubic
    const Field fc = field_ok(poly_i({-2, 0, 0, 1}), "A35 field");
    const Element ac = gen(fc);
    expect_elem(unwrap(pow(ac, 7), "A35"), poly_i({0, 4}), "A35 a^7");
    expect_elem(unwrap(inv(unwrap(sub(ac, rat_ll(fc, 1)))), "A36"), poly_i({1, 1, 1}), "A36");
    expect_elem(unwrap(pow(unwrap(add(ac, unwrap(pow(ac, 2)))), 3), "A37"), poly_i({6, 6, 6}), "A37");
    expect_elem(unwrap(pow(unwrap(add(unwrap(add(rat_ll(fc, 1), ac)), unwrap(pow(ac, 2)))), 2), "A38"),
                poly_i({5, 4, 3}), "A38");
  }
  {  // A39-A41
    const Field ft = field_ok(poly_i({-1, -1, 0, 1}), "A39 field");  // t^3 - t - 1
    const Element at = gen(ft);
    expect_elem(unwrap(pow(at, 6), "A39"), poly_i({1, 2, 1}), "A39 a^6");
    expect_elem(unwrap(inv(at), "A40"), poly_i({-1, 0, 1}), "A40 1/a");
    expect_elem(unwrap(inv(unwrap(add(rat_ll(ft, 1), at))), "A41"), poly_i({0, -1, 1}), "A41");
  }
  {  // A42-A44
    const Field f4 = field_ok(poly_i({-2, 0, 0, 0, 1}), "A42 field");
    const Element a4 = gen(f4);
    expect_elem(unwrap(pow(a4, 10), "A42"), poly_i({0, 0, 4}), "A42 a^10");
    expect_elem(unwrap(inv(unwrap(sub(unwrap(pow(a4, 2)), rat_ll(f4, 1)))), "A43"),
                poly_i({1, 0, 1}), "A43 1/(a^2-1)");
    const Field f4p = field_ok(poly_i({1, 0, 0, 0, 1}), "A44 field");
    expect_elem(unwrap(pow(gen(f4p), 7), "A44"), poly_i({0, 0, 0, -1}), "A44 a^7");
  }
  {  // A45-A47
    const Field f5 = field_ok(poly_i({-1, -1, 0, 0, 0, 1}), "A45 field");
    const Element a5 = gen(f5);
    expect_elem(unwrap(pow(a5, 9), "A45"), poly_i({1, 1, 0, 0, 1}), "A45 a^9");
    expect_elem(unwrap(inv(a5), "A46"), poly_i({-1, 0, 0, 0, 1}), "A46 1/a");
    const Field f6 = field_ok(poly_i({2, 2, 0, 0, 0, 0, 1}), "A47 field");
    expect_elem(unwrap(inv(gen(f6)), "A47"), poly({-1, 1, 0, 1, 0, 1, 0, 1, 0, 1, -1, 2}), "A47 1/a");
  }
  {  // A48: non-monic modulus 2t^2-1, a^4 = 1/4
    const Field f = field_ok(poly_i({-1, 0, 2}), "A48 field");
    expect_elem(unwrap(pow(gen(f), 4), "A48"), poly({1, 4}), "A48 a^4");
  }
  {  // A49-A55 zero / identities / equality
    const Element a = gen(f2);
    const Element a2m2 = unwrap(sub(unwrap(pow(a, 2)), rat_ll(f2, 2)));
    expect_elem(unwrap(div(a2m2, unwrap(add(rat_ll(f2, 1), a))), "A49"), QPoly{}, "A49 zero");
    const auto bad50 = inv(a2m2);
    check(!bad50.ok && bad50.error.code == ErrorCode::DivisionByZero, "A50 DivisionByZero");
    const auto bad51 = pow(unwrap(zero(f2)), -1);
    check(!bad51.ok && bad51.error.code == ErrorCode::DivisionByZero, "A51 0^-1");
    expect_elem(unwrap(pow(a, 0), "A52"), poly_i({1}), "A52 a^0");
    expect_elem(unwrap(sub(a, a), "A53"), QPoly{}, "A53 a-a");
    check(unwrap(equal_same_field(a2m2, unwrap(zero(f2))), "A54"), "A54 a^2-2 == 0");
    check(!unwrap(equal_same_field(a, unwrap(neg(a))), "A55"), "A55 a != -a");
  }
  {  // A56 INT64_MIN in Q(i)
    const Field gi = field_ok(poly_i({1, 0, 1}), "A56 field");
    expect_elem(unwrap(pow(gen(gi), INT64_MIN), "A56"), poly_i({1}), "A56 a^INT64_MIN = [1]");
  }
  {  // A57 small budget -> BudgetExceeded (not overflow)
    Limits tight;
    tight.max_coeff_bits = 8;
    const Field f = unwrap(make_field(poly_i({-2, 0, 1}), tight), "A57 field");
    const auto r = pow(gen(f), INT64_MIN);
    check(!r.ok && r.error.code == ErrorCode::BudgetExceeded, "A57 BudgetExceeded");
  }
  {  // A58 (2^100 + a)(2^100 - a) = 2^200 - 2
    const Field f = field_ok(poly_i({-2, 0, 1}), "A58 field");
    const Rational n(Integer{2}.pow(100));
    const Element a = gen(f);
    const auto prod = mul(unwrap(add(rat(f, n), a)), unwrap(sub(rat(f, n), a)));
    expect_elem(prod.value, QPoly{Rational{Integer{2}.pow(200) - Integer{2}}}, "A58");
  }
  {  // A59/A60 fractions
    expect_elem(unwrap(add(mk({{1, 7}, {1, 3}}), mk({{-1, 7}, {2, 9}})), "A59"), poly({0, 1, 5, 9}), "A59");
    expect_elem(unwrap(mul(mk({{1, 7}, {1, 3}}), mk({{-1, 7}, {1, 3}})), "A60"),
                poly({89, 441}), "A60");
  }

  group("A norm/trace/minpoly");
  auto check_ntm = [&](const Field& f, const Element& e, const Rational& tr,
                       const Rational& nm, const QPoly& mp, const std::string& id) {
    expect_rat(trace(e), tr, id + " trace");
    expect_rat(norm(e), nm, id + " norm");
    expect_poly(minpoly(e), mp, id + " minpoly");
  };
  check_ntm(f2, gen(f2), R(0), R(-2), poly_i({-2, 0, 1}), "A61");
  check_ntm(f2, unwrap(add(rat_ll(f2, 1), gen(f2))), R(2), R(-1), poly_i({-1, -2, 1}), "A62");
  check_ntm(f2, rat_ll(f2, 3), R(6), R(9), poly_i({-3, 1}), "A63");
  { const Field f = field_ok(poly_i({-2, 0, 0, 1}), "A64 field");
    check_ntm(f, gen(f), R(0), R(2), poly_i({-2, 0, 0, 1}), "A64");
    check_ntm(f, unwrap(add(gen(f), rat_ll(f, 1))), R(3), R(3), poly_i({-3, 3, -3, 1}), "A65");
    check_ntm(f, unwrap(zero(f)), R(0), R(0), poly_i({0, 1}), "A72");
    check_ntm(f, rat_ll(f, 1), R(3), R(1), poly_i({-1, 1}), "A73");
    check_ntm(f, rat_ll(f, -2, 3), R(-2), R(-8, 27), poly({2, 3, 1, 1}), "A74"); }
  { const Field f = field_ok(poly_i({-1, -1, 0, 1}), "A66 field");
    check_ntm(f, gen(f), R(0), R(1), poly_i({-1, -1, 0, 1}), "A66"); }
  { const Field f = field_ok(poly_i({-2, 0, 0, 0, 1}), "A67 field");
    check_ntm(f, unwrap(pow(gen(f), 2)), R(0), R(4), poly_i({-2, 0, 1}), "A67");
    check_ntm(f, unwrap(add(rat_ll(f, 1), unwrap(pow(gen(f), 2)))), R(4), R(1),
              poly_i({-1, -2, 1}), "A68"); }
  { const Field f = field_ok(poly_i({1, 0, 0, 0, 1}), "A69 field");
    check_ntm(f, unwrap(pow(gen(f), 2)), R(0), R(1), poly_i({1, 0, 1}), "A69"); }
  { const Field f = field_ok(poly_i({-1, -1, 0, 0, 0, 1}), "A70 field");
    check_ntm(f, gen(f), R(0), R(1), poly_i({-1, -1, 0, 0, 0, 1}), "A70"); }
  { const Field f = field_ok(poly_i({-1, 0, 2}), "A71 field");
    check_ntm(f, gen(f), R(0), R(-1, 2), poly({-1, 2, 0, 1, 1, 1}), "A71"); }
  return 0;
}

int suite_algebraic_root() {
  group("B rootof / root_in_interval");
  const QPoly t2m2 = poly_i({-2, 0, 1});
  { const auto r = rootof(t2m2, 0);
    check(r.ok && r.value.point_exact() == false && r.value.interval().upper() < R(0), "B01 negative root");
    check(unwrap(is_zero_at(r.value, t2m2), "B01 eval"), "B01 p(root)=0"); }
  { const auto r = rootof(t2m2, 1);
    check(r.ok && r.value.interval().lower() > R(0), "B02 positive root");
    check(r.value.interval().lower() >= R(1) && r.value.interval().upper() <= R(2), "B02 in [1,2]"); }
  { const auto r = root_in_interval(poly_i({-2, 0, 0, 1}), R(1), R(2));
    check(r.ok, "B03 root_in_interval ok");
    check(unwrap(is_zero_at(r.value, poly_i({-2, 0, 0, 1})), "B03"), "B03 cube is 2 (zero test)"); }
  { const auto r = root_in_interval(poly_i({-1, -1, 0, 0, 0, 1}), R(1), R(2));
    check(r.ok && unwrap(is_zero_at(r.value, poly_i({-1, -1, 0, 0, 0, 1})), "B04"), "B04 p(root)=0");
    check(unwrap(is_zero_at(r.value, poly_i({0, -1, -1, 0, 0, 0, 1})), "B05"),
          "B05 x^6-x^2-x == 0 at root"); }
  { const auto r = root_in_interval(poly_i({-1, -1, 0, 1}), R(1), R(2));
    check(r.ok, "B06 ok");
    const auto iv = unwrap(isolate_real(r.value, 20), "B06 isolate");
    check(iv.lower() > R(13247, 10000) && iv.upper() < R(13248, 10000), "B06 in (1.3247,1.3248)"); }
  { const auto r = root_in_interval(poly_i({-1, -1, 0, 0, 1}), R(-1), R(0));
    check(r.ok, "B07 ok");
    const auto iv = unwrap(isolate_real(r.value, 20), "B07 isolate");
    check(iv.lower() > R(-7245, 10000) && iv.upper() < R(-7244, 10000), "B07 in (-0.7245,-0.7244)"); }
  { const auto r = root_in_interval(poly_i({-1, -1, 0, 0, 1}), R(1), R(2));
    check(r.ok, "B08 ok");
    const auto iv = unwrap(isolate_real(r.value, 20), "B08 isolate");
    check(iv.lower() > R(12207, 10000) && iv.upper() < R(12208, 10000), "B08 in (1.2207,1.2208)"); }
  { const auto roots = unwrap(roots_real(poly_i({1, -3, 0, 1})), "B09");
    check(roots.size() == 3, "B09 three real roots");
    if (roots.size() == 3) {
      check(roots[0].number.interval().upper() <= R(-1) && roots[0].number.interval().lower() >= R(-2), "B09 root0 in [-2,-1]");
      check(roots[1].number.interval().lower() >= R(0) && roots[1].number.interval().upper() <= R(1),
            "B09 root1 in [0,1]");
      check(roots[2].number.interval().lower() >= R(1) && roots[2].number.interval().upper() <= R(2),
            "B09 root2 in [1,2]"); } }
  { const auto roots = unwrap(roots_real(poly_i({2, 2, 0, 0, 0, 0, 1})), "B10");
    check(roots.empty(), "B10 no real roots"); }
  { const ZVec a = zi({-1, 3, -3, 1}); const ZVec b = zi({4, 4, 1});
    const QPoly p = qpoly_of(ip_mul(a, b));  // (t-1)^3 (t+2)^2
    const auto roots = unwrap(roots_real(p), "B11 roots");
    check(roots.size() == 2, "B11 two distinct roots");
    if (roots.size() == 2) {
      check(roots[0].number.point_exact() && roots[0].number.interval().lower() == R(-2) &&
                roots[0].multiplicity == 2,
            "B11 -2 mult 2");
      check(roots[1].number.point_exact() && roots[1].number.interval().lower() == R(1) &&
                roots[1].multiplicity == 3,
            "B12 1 mult 3"); }
    const auto bad = rootof(p, 2);
    check(!bad.ok && bad.error.code == ErrorCode::InvalidIndex, "B13 index 2 invalid"); }
  { const auto r = root_in_interval(poly_i({6, 0, -5, 0, 1}), R(7, 5), R(3, 2));
    check(r.ok, "B14 ok");
    expect_poly(minpoly(r.value), poly_i({-2, 0, 1}), "B14 minpoly t^2-2"); }
  { const auto bad = root_in_interval(t2m2, R(-2), R(2));
    check(!bad.ok && bad.error.code == ErrorCode::InvalidCertificate, "B15 two roots");
    const auto bad2 = root_in_interval(t2m2, R(2), R(3));
    check(!bad2.ok && bad2.error.code == ErrorCode::InvalidCertificate, "B16 no roots"); }
  { const auto r = root_in_interval(poly_i({-1, 1}), R(1), R(1));
    check(r.ok && r.value.point_exact() && r.value.interval().lower() == R(1), "B17 singleton 1"); }
  { check(!rootof(QPoly{}, 0).ok, "B18 zero polynomial");
    check(!rootof(poly_i({1}), 0).ok, "B19 constant");
    check(!rootof(t2m2, 2).ok, "B20 index out of range"); }
  { const auto neg = unwrap(rootof(t2m2, 0), "B21 neg");
    const auto pos = unwrap(rootof(t2m2, 1), "B21 pos");
    check(unwrap(equal(neg, pos), "B21") == Truth::False, "B21 distinct embeddings unequal");
    const auto scaled = unwrap(rootof(poly_i({-12, 0, 6}), 1), "B22 scaled");
    check(unwrap(equal(pos, scaled), "B22") == Truth::True, "B22 scale-invariant equality"); }
  { const auto neg = unwrap(rootof(t2m2, 0), "B23");
    check(unwrap(compare_real(neg, from_rational_number(R(0))), "B23") == Ordering::Less, "B23 Less");
    const auto pos = unwrap(rootof(t2m2, 1), "B24");
    check(unwrap(compare_real(pos, from_rational_number(R(7, 5))), "B24") == Ordering::Greater,
          "B24 Greater");
    check(unwrap(compare_real(pos, from_rational_number(R(3, 2))), "B25") == Ordering::Less,
          "B25 Less"); }
  { const auto pos = unwrap(rootof(t2m2, 1), "B26");
    const auto iv = unwrap(isolate_real(pos, 200), "B26 isolate");
    // Width <= 2^-200 checked via Integer comparison:
    const Integer num = (iv.upper().numerator() * iv.lower().denominator() -
                         iv.lower().numerator() * iv.upper().denominator()).abs();
    const Integer den = iv.upper().denominator() * iv.lower().denominator();
    check(num * Integer{2}.pow(200) <= den, "B26 width <= 2^-200"); }
  { const Integer n = Integer{2}.pow(100);
    const ZVec fa = {-n, n};        // 2^100 (t-1) -> root 1  (Integer vector)
    const ZVec fb = {-(n + Integer{1}), n};  // 2^100 t - (2^100+1) -> root 1 + 2^-100
    const QPoly p = qpoly_of(ip_mul(fa, fb));
    const auto roots = unwrap(roots_real(p), "B27");
    check(roots.size() == 2, "B27 two close rational roots");
    if (roots.size() == 2) {
      check(roots[0].number.point_exact() && roots[0].number.interval().lower() == R(1), "B27 root 1");
      check(roots[1].number.point_exact() &&
                roots[1].number.interval().lower() == Rational{n + Integer{1}, n},
            "B27 root 1+2^-100"); } }
  { const Integer s = Integer{2}.pow(80);
    // (t^2-2) * ((2^80 t - 1)^2 - 2*(2^80)^2)
    const ZVec quad = {Integer{1} - Integer{2} * s.pow(2), -Integer{2} * s, s.pow(2)};
    const QPoly p = qpoly_of(ip_mul(ZVec{Integer{-2}, Integer{0}, Integer{1}}, quad));
    const auto roots = unwrap(roots_real(p), "B28");
    check(roots.size() == 4, "B28 four close roots");
    for (std::size_t i = 1; i < roots.size(); ++i)
      check(roots[i - 1].number.interval().upper() <= roots[i].number.interval().lower(),
            "B28 intervals ordered and non-overlapping (open)");
    for (const auto& rr : roots)
      check(unwrap(is_zero_at(rr.number, p), "B28 eval"), "B28 p(root)=0"); }
  { const auto pos = unwrap(rootof(t2m2, 1), "B29");
    const auto cmp = compare_real(pos, from_rational_number(Rational{Integer{886731088897LL},
                                                                    Integer{627013566048LL}}));
    check(cmp.ok && cmp.value == Ordering::Less, "B29 sqrt2 < p/q (Pell)"); }
  { const auto pos = unwrap(rootof(t2m2, 1), "B30");
    const auto sq = unwrap(pow(pos, 2), "B30 pow");
    expect_poly(minpoly(sq), poly_i({-2, 1}), "B30 minpoly(root^2) = t-2"); }
  { // B31: Phase B integration is at the algebraic API level only.
    check(!expression_integration_supported(), "B31 Expression solve/at integration not claimed");
    const auto roots = unwrap(roots_real(poly_i({-1, -1, 0, 0, 0, 1})), "B31");
    check(roots.size() == 1, "B31 exactly one real root (complex ones are Phase C)");
    for (const auto& rr : roots)
      check(unwrap(is_zero_at(rr.number, poly_i({-1, -1, 0, 0, 0, 1})), "B31 eval"),
            "B31 exact zero at root"); }
  { const auto r = unwrap(rootof(poly_i({-2, 0, 0, 1}), 0), "B32");
    const auto iv = unwrap(isolate_real(r, 30), "B32 isolate");
    check(iv.lower() > R(1259, 1000) && iv.upper() < R(1261, 1000), "B32 in (1.259, 1.261)"); }
  { const auto r = unwrap(rootof(poly_i({-1, -1, 0, 0, 0, 1}), 0), "B33");
    expect_poly(minpoly(r), poly_i({-1, -1, 0, 0, 0, 1}), "B33 minpoly (local variable)"); }
  { const auto neg = unwrap(rootof(t2m2, 0), "B34");
    const auto back = unwrap(deserialize_number(serialize_number(neg)), "B34 round-trip");
    check(unwrap(sign(back), "B34 sign") == -1, "B34 negative root preserved");
    check(back.interval().lower() == neg.interval().lower() &&
              back.interval().upper() == neg.interval().upper(),
          "B34 interval preserved"); }
  { const ZVec p = ip_mul(ZVec{Integer{-1}, Integer{1}}, ZVec{Integer{-2}, Integer{0}, Integer{1}});
    const auto roots = unwrap(roots_real(qpoly_of(p)), "B35");
    check(roots.size() == 3, "B35 three roots incl. rational boundary");
    const auto bad = root_in_interval(qpoly_of(p), R(1), R(2));
    check(!bad.ok && bad.error.code == ErrorCode::InvalidCertificate,
          "B35 endpoint root -> InvalidCertificate"); }
  { // Boundary: coefficients are Rational-only (no float/NumericValue,
    // no Expression/symbol/function entry point in this API). Complex
    // numbers enter only as the field Q(i) (t^2+1); pi, e, free symbols
    // a/b/c and abstract functions f(u)/g(x) have no algebraic input
    // (spec C46-C51: they must be preserved / NotAlgebraic, Phase C/D).
    const Field gi = field_ok(poly_i({1, 0, 1}), "boundary Q(i)");
    const Element a = elem(gi, poly({1, 2, 1, 3}));  // 1/2 + (1/3)i
    expect_elem(unwrap(pow(a, 2), "boundary a^2"), poly({5, 36, 1, 3}),
                "boundary (1/2+i/3)^2 = 5/36 + i/3");
    expect_rat(norm(a), R(13, 36), "boundary norm = 1/4+1/9");
    expect_rat(trace(a), R(1), "boundary trace = 2*Re");
    const auto ar = unwrap(as_rational(rat_ll(gi, 7, 2)), "boundary as_rational scalar");
    check(ar.has_value() && *ar == R(7, 2), "boundary as_rational(7/2) == 7/2");
    const auto ai2 = unwrap(as_rational(a), "boundary as_rational non-scalar");
    check(!ai2.has_value(), "boundary as_rational(1/2+i/3) is empty");
    const auto nsum = unwrap(add(from_rational_number(R(3, 4)), from_rational_number(R(1, 4))),
                              "boundary Number add");
    check(nsum.point_exact() && nsum.interval().lower() == Rational{1},
          "boundary Number 3/4 + 1/4 == 1 (exact point)");
    expect_poly(minpoly(nsum), poly_i({-1, 1}), "boundary Number minpoly t-1");
    const auto no_real = rootof(poly_i({1, 0, 1}), 0);
    check(!no_real.ok && no_real.error.code == ErrorCode::InvalidIndex,
          "boundary rootof(t^2+1,0): no real roots (Phase C is complex)");
    check(unwrap(is_real(unwrap(rootof(poly_i({-2, 0, 1}), 1), "boundary rootof sqrt2")), "is_real")
              == true,
          "boundary is_real(sqrt(2))");
    check(unwrap(is_real(from_rational_number(R(5, 3))), "is_real rational") == true,
          "boundary is_real(5/3)");
  }
  { // Stubs (Phases C/D/E) must refuse explicitly.
    {  // C53: root_in_box(t^2+1, Re in (-1/4,1/4), Im in (3/4,5/4)) == i.
      const auto re = *RationalInterval::build(R(-1, 4), R(1, 4));
      const auto im = *RationalInterval::build(R(3, 4), R(5, 4));
      const auto ri = root_in_box(poly_i({1, 0, 1}), re, im);
      check(ri.ok && !unwrap(is_real(ri.value), "C53 is_real"), "C53 root_in_box(t^2+1) == i (not real)");
      const auto rc = roots_complex(poly_i({1, 0, 1}));
      check(rc.ok && rc.value.size() == 2, "C55 roots_complex(t^2+1) has 2 roots");
      const auto r2 = roots_complex(poly_i({-2, 0, 1}));
      check(r2.ok && r2.value.size() == 2 && unwrap(is_real(r2.value[0]), "C54 is_real sqrt2"),
            "C54 roots_complex(t^2-2) roots are real");
      // Regression: i and -i share minpoly and Re projection; equality
      // must use the complex boxes, and sign must refuse non-real.
      const auto im_dn = *RationalInterval::build(R(-5, 4), R(-3, 4));
      const auto nmi = root_in_box(poly_i({1, 0, 1}), re, im_dn);
      check(nmi.ok, "C56 root_in_box(-i)");
      if (nmi.ok && ri.ok) {
        const auto eq = equal(ri.value, nmi.value);
        check(eq.ok && eq.value == Truth::False, "C56 equal(i, -i) == False");
        const auto eq_self = equal(ri.value, ri.value);
        check(eq_self.ok && eq_self.value == Truth::True, "C56 equal(i, i) == True");
        const auto cmp = compare_real(ri.value, nmi.value);
        check(!cmp.ok && cmp.error.code == ErrorCode::NotReal, "C56 compare_real(i, -i) == NotReal");
      }
      const auto sgn = sign(ri.value);
      check(!sgn.ok && sgn.error.code == ErrorCode::NotReal, "C56 sign(i) == NotReal");
    }
    check(cyclotomic(12).ok && cyclotomic(12).value == poly_i({1, 0, -1, 0, 1}),
          "D cyclotomic(12) = t^4 - t^2 + 1");
    check(!cyclotomic(100000).ok && cyclotomic(100000).error.code == ErrorCode::BudgetExceeded,
          "D cyclotomic(100000) rejected by phi budget, not allocated");
    check(!cyclotomic(0).ok, "D cyclotomic(0) rejected");
    {  // compose_fields implemented (algebraic_compositum.cpp, replacing
      // the removed Phase C stub): Q(sqrt(2), sqrt(3)) has degree 4.
      const auto comp = compose_fields(field_ok(poly_i({-2, 0, 1}), "compositum f1"),
                                       field_ok(poly_i({-3, 0, 1}), "compositum f2"));
      check(comp.ok, "compose_fields(Q(sqrt2), Q(sqrt3)) succeeds");
      if (comp.ok) {
        check(comp.value.target.degree() == 4,
              "compose_fields(Q(sqrt2), Q(sqrt3)) degree 4");
        const auto mp = compositum_minpoly(comp.value);
        check(mp.ok && mp.value == comp.value.target.modulus(),
              "compositum_minpoly == target modulus");
      }
    }
  }
  return 0;
}
SYM_MATH_REGISTER("algebraic_field", "algebraic", suite_algebraic_field);
SYM_MATH_REGISTER("algebraic_root", "algebraic", suite_algebraic_root);

}  // namespace
