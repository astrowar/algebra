// algebraic_embedding_compositum_test — embedding-aware compositum.
// Standalone `main` via the shared harness (like algebraic_kpoly_test):
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_embedding_compositum_test.cpp
//       src/algebra/algebraic_compositum.cpp -Lbuild-v2 -lsymmath -o /tmp/emb_test
// Oracles are exact degrees, coefficients and Number equalities; every
// composite checked here distinguishes conjugate embeddings (+sqrt(2)
// vs -sqrt(2), i vs -i, real vs complex cube root of 2) that
// compose_fields(Field, Field) cannot tell apart.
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
QPoly poly_i(std::initializer_list<long long> cs) {
  QPoly p;
  for (long long n : cs) p.push_back(RI(n));
  return p;
}
template <typename T>
T unwrap(const alg::Result<T>& r, const std::string& what = "") {
  check(r.ok, what + " [ok]");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
  return r.value;
}
Field field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds");
  return r.value;
}
Number rootof_idx(const QPoly& m, std::uint32_t idx, const std::string& id) {
  return unwrap(rootof(m, idx), id + ": rootof");
}
Number box_root(const QPoly& m, const Rational& rlo, const Rational& rhi, const Rational& ilo,
                const Rational& ihi, const std::string& id) {
  const auto re = RationalInterval::build(rlo, rhi);
  const auto im = RationalInterval::build(ilo, ihi);
  check(re.has_value() && im.has_value(), id + ": isolating box builds");
  return unwrap(root_in_box(m, *re, *im), id + ": root_in_box");
}
EmbeddedField ef_of(const QPoly& m, const Number& root, const std::string& id) {
  check(root.minpoly() == m, id + ": root minpoly == field modulus");
  EmbeddedField e;
  e.field = field_ok(m, id);
  e.root = root;
  return e;
}
EmbeddedField ef_from_comp_target(const EmbeddedCompositum& comp) {
  EmbeddedField e;
  e.field = comp.target.field;
  e.root = comp.target.root;
  return e;
}
bool elem_eq(const Element& a, const Element& b) {
  return a.field().modulus() == b.field().modulus() && a.coefficients() == b.coefficients();
}
Element do_add(const Element& a, const Element& b, const std::string& id) {
  return unwrap(add(a, b), id + " add");
}
Element do_sub(const Element& a, const Element& b, const std::string& id) {
  return unwrap(sub(a, b), id + " sub");
}
Element do_mul(const Element& a, const Element& b, const std::string& id) {
  return unwrap(mul(a, b), id + " mul");
}
Element do_div(const Element& a, const Element& b, const std::string& id) {
  return unwrap(div(a, b), id + " div");
}
Element do_pow(const Element& a, std::int64_t e, const std::string& id) {
  return unwrap(pow(a, e), id + " pow");
}
Element do_eval(const QPoly& p, const Element& a, const std::string& id) {
  return unwrap(eval(p, a), id + " eval");
}
Element rat_elem(const Field& f, const Rational& r, const std::string& id) {
  return unwrap(from_rational(f, r), id + " from_rational");
}
void expect_zero(const Element& e, const std::string& id) { check(e.is_zero(), id + ": is zero"); }
void expect_const(const Element& e, const Rational& v, const std::string& id) {
  if (v.is_zero()) {
    expect_zero(e, id);
    return;
  }
  check(e.coefficients() == QPoly{v}, id + ": equals rational constant");
}
void expect_truth(const alg::Result<Truth>& r, Truth expected, const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value == expected, id + ": Truth matches");
}

// Generic embedded-compositum verification: degree, target root
// isolates the target modulus, images annihilated by source moduli,
// and embed() of each input root round-trips to that root.
void check_embedded(const EmbeddedCompositum& comp, const EmbeddedField& a,
                    const EmbeddedField& b, std::uint32_t expected_degree,
                    const std::string& id, bool check_embed = true) {
  check(comp.target.field.valid(), id + ": target field valid");
  check(comp.target.field.degree() == expected_degree, id + ": degree");
  check(comp.target.root.valid() && comp.target.root.minpoly() == comp.target.field.modulus(),
        id + ": target root minpoly == target modulus");
  check(comp.image_first.field().modulus() == comp.target.field.modulus(),
        id + ": image_first in target field");
  check(comp.image_second.field().modulus() == comp.target.field.modulus(),
        id + ": image_second in target field");
  expect_zero(do_eval(a.field.modulus(), comp.image_first, id), id + " m1(image_first) == 0");
  expect_zero(do_eval(b.field.modulus(), comp.image_second, id), id + " m2(image_second) == 0");
  if (check_embed) {
    const auto ea = unwrap(embed(a.root, comp, InputSide::First), id + " embed(first root)");
    expect_truth(equal(ea, a.root), Truth::True, id + " embed(first root) == first root");
    const auto eb = unwrap(embed(b.root, comp, InputSide::Second), id + " embed(second root)");
    expect_truth(equal(eb, b.root), Truth::True, id + " embed(second root) == second root");
  }
}

int suite_algebraic_embedding_compositum() {
  // Shared roots.
  const Number sqrt2_plus = rootof_idx(poly_i({-2, 0, 1}), 1, "sqrt(2)+");
  const Number sqrt2_minus = rootof_idx(poly_i({-2, 0, 1}), 0, "sqrt(2)-");
  const Number sqrt3_plus = rootof_idx(poly_i({-3, 0, 1}), 1, "sqrt(3)+");
  const Number sqrt5_plus = rootof_idx(poly_i({-5, 0, 1}), 1, "sqrt(5)+");
  const Number sqrt6_plus = rootof_idx(poly_i({-6, 0, 1}), 1, "sqrt(6)+");
  const Number sqrt18_plus = rootof_idx(poly_i({-18, 0, 1}), 1, "sqrt(18)+");
  const Number cbrt2_real = rootof_idx(poly_i({-2, 0, 0, 1}), 0, "cbrt(2) real");
  const Number cbrt4_real = rootof_idx(poly_i({-4, 0, 0, 1}), 0, "cbrt(4)");
  const Number fourth2 = rootof_idx(poly_i({-2, 0, 0, 0, 1}), 1, "2^(1/4)");
  const Number sixth2 = rootof_idx(poly_i({-2, 0, 0, 0, 0, 0, 1}), 1, "2^(1/6)");
  const Number im_pos = box_root(poly_i({1, 0, 1}), R(-1, 4), R(1, 4), R(3, 4), R(5, 4), "i");
  const Number im_neg = box_root(poly_i({1, 0, 1}), R(-1, 4), R(1, 4), R(-5, 4), R(-3, 4), "-i");

  group("E01-E05 conjugate embeddings");
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E01 +sqrt2"),
                                              ef_of(poly_i({-2, 0, 1}), sqrt2_minus, "E01 -sqrt2")),
                             "E01 compose(+sqrt2, -sqrt2)");
    check_embedded(comp, ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E01 a"),
                   ef_of(poly_i({-2, 0, 1}), sqrt2_minus, "E01 b"), 2, "E01");
    check(!elem_eq(comp.image_first, comp.image_second), "E01 images are distinct");
    expect_zero(do_add(comp.image_first, comp.image_second, "E01"), "E01 sqrt(2)+(-sqrt(2)) == 0");
    expect_const(do_mul(comp.image_first, comp.image_second, "E02"), RI(-2),
                 "E02 sqrt(2)*(-sqrt(2)) == -2");
    expect_const(do_div(comp.image_first, comp.image_second, "E03"), RI(-1),
                 "E03 sqrt(2)/(-sqrt(2)) == -1");
    // Same field + same embedding: identity shortcut, equal images.
    const auto same = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "same +"),
                                              ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "same +")),
                             "identity compose(+sqrt2, +sqrt2)");
    check(same.target.field.degree() == 2 && elem_eq(same.image_first, same.image_second),
          "identity shortcut: equal images, degree 2");
  }
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({1, 0, 1}), im_pos, "E04 i"),
                                              ef_of(poly_i({1, 0, 1}), im_neg, "E04 -i")),
                             "E04 compose(i, -i)");
    check_embedded(comp, ef_of(poly_i({1, 0, 1}), im_pos, "E04 a"), ef_of(poly_i({1, 0, 1}), im_neg, "E04 b"),
                   2, "E04");
    expect_zero(do_add(comp.image_first, comp.image_second, "E04"), "E04 i + (-i) == 0");
    expect_const(do_mul(comp.image_first, comp.image_second, "E05"), RI(1), "E05 i * (-i) == 1");
  }

  group("E08, E10, E11 inclusions");
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E08 a"),
                                              ef_of(poly_i({-18, 0, 1}), sqrt18_plus, "E08 b")),
                             "E08 compose(sqrt2, sqrt18)");
    check_embedded(comp, ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E08 a"),
                   ef_of(poly_i({-18, 0, 1}), sqrt18_plus, "E08 b"), 2, "E08");
    expect_const(do_pow(comp.image_first, 2, "E08"), RI(2), "E08 first^2 == 2");
    expect_const(do_pow(comp.image_second, 2, "E08"), RI(18), "E08 second^2 == 18");
    check(elem_eq(comp.image_second, do_mul(comp.image_first, rat_elem(comp.target.field, RI(3), "E08 3"),
                                            "E08 3*first")),
          "E08 second image == 3 * first image");
  }
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 0, 0, 1}), fourth2, "E10 a"),
                                              ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E10 b")),
                             "E10 compose(2^(1/4), sqrt2)");
    check_embedded(comp, ef_of(poly_i({-2, 0, 0, 0, 1}), fourth2, "E10 a"),
                   ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E10 b"), 4, "E10");
    expect_const(do_pow(comp.image_first, 4, "E10"), RI(2), "E10 first^4 == 2");
    check(elem_eq(comp.image_second, do_pow(comp.image_first, 2, "E10")), "E10 second == first^2");
  }
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 0, 1}), cbrt2_real, "E11 a"),
                                              ef_of(poly_i({-4, 0, 0, 1}), cbrt4_real, "E11 b")),
                             "E11 compose(cbrt2, cbrt4)");
    check_embedded(comp, ef_of(poly_i({-2, 0, 0, 1}), cbrt2_real, "E11 a"),
                   ef_of(poly_i({-4, 0, 0, 1}), cbrt4_real, "E11 b"), 3, "E11");
    check(elem_eq(comp.image_second, do_pow(comp.image_first, 2, "E11")), "E11 second == first^2");
  }

  group("E13 sqrt(2)+i, sqrt(2)-i");
  {
    const Number sp = box_root(poly_i({9, 0, -2, 0, 1}), R(1), R(3, 2), R(1, 2), R(3, 2), "sqrt2+i");
    const Number sm = box_root(poly_i({9, 0, -2, 0, 1}), R(1), R(3, 2), R(-3, 2), R(-1, 2), "sqrt2-i");
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({9, 0, -2, 0, 1}), sp, "E13 a"),
                                              ef_of(poly_i({9, 0, -2, 0, 1}), sm, "E13 b")),
                             "E13 compose(sqrt2+i, sqrt2-i)");
    check_embedded(comp, ef_of(poly_i({9, 0, -2, 0, 1}), sp, "E13 a"),
                   ef_of(poly_i({9, 0, -2, 0, 1}), sm, "E13 b"), 4, "E13");
    const Element sum = do_add(comp.image_first, comp.image_second, "E13 sum");
    expect_const(do_pow(sum, 2, "E13"), RI(8), "E13 sum^2 == (2*sqrt2)^2 == 8");
    expect_const(do_mul(comp.image_first, comp.image_second, "E13"), RI(3), "E13 product == 3");
    expect_const(do_pow(do_sub(comp.image_first, comp.image_second, "E13 diff"), 2, "E13"),
                 RI(-4), "E13 (first-second)^2 == (2i)^2 == -4");
  }

  group("E14-E16 three roots of t^3-2");
  EmbeddedCompositum comp_cbrt;
  {
    const Number complex1 = box_root(poly_i({-2, 0, 0, 1}), R(-1), R(0), R(1, 2), R(3, 2), "cbrt complex +");
    comp_cbrt = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 0, 1}), cbrt2_real, "E14 a"),
                                        ef_of(poly_i({-2, 0, 0, 1}), complex1, "E14 b")),
                       "E14 compose(real, complex)");
    check_embedded(comp_cbrt, ef_of(poly_i({-2, 0, 0, 1}), cbrt2_real, "E14 a"),
                   ef_of(poly_i({-2, 0, 0, 1}), complex1, "E14 b"), 6, "E14");
    expect_const(do_pow(comp_cbrt.image_first, 3, "E14"), RI(2), "E14 first^3 == 2");
    expect_const(do_pow(comp_cbrt.image_second, 3, "E14"), RI(2), "E14 second^3 == 2");
    check(!elem_eq(comp_cbrt.image_first, comp_cbrt.image_second), "E14 images are distinct roots");
    // Sequential composition with the third (conjugate) root.
    const Number complex2 = box_root(poly_i({-2, 0, 0, 1}), R(-1), R(0), R(-3, 2), R(-1, 2),
                                     "cbrt complex -");
    const auto comp2 = unwrap(
        compose_embedded(ef_from_comp_target(comp_cbrt), ef_of(poly_i({-2, 0, 0, 1}), complex2, "E15 c")),
        "E15 compose(comp1, third root)");
    check(comp2.target.field.degree() == 6, "E15/E16 sequential degree stays 6");
    expect_zero(do_eval(poly_i({-2, 0, 0, 1}), comp2.image_second, "E15"), "E15 third root satisfies t^3-2");
    // Lift the two comp1 images into comp2 by composing their
    // theta1-coefficients with comp2.image_first (theta1 in comp2).
    const Element a2 = unwrap(eval(comp_cbrt.image_first.coefficients(), comp2.image_first), "E15 a2");
    const Element b2 = unwrap(eval(comp_cbrt.image_second.coefficients(), comp2.image_first), "E15 b2");
    const Element d2 = comp2.image_second;
    expect_zero(do_add(do_add(a2, b2, "E15 sum ab"), d2, "E15"), "E15 sum of all three roots == 0");
    expect_const(do_mul(do_mul(a2, b2, "E16"), d2, "E16"), RI(2), "E16 product of all three roots == 2");
    expect_const(do_pow(a2, 3, "E15"), RI(2), "E15 a2^3 == 2");
    expect_const(do_pow(b2, 3, "E15"), RI(2), "E15 b2^3 == 2");
    expect_const(do_pow(d2, 3, "E15"), RI(2), "E15 d2^3 == 2");
  }

  group("E17 zeta8, zeta12");
  {
    const Number z8 = box_root(poly_i({1, 0, 0, 0, 1}), R(1, 2), R(3, 4), R(1, 2), R(3, 4), "zeta8");
    const Number z12 = box_root(poly_i({1, 0, -1, 0, 1}), R(3, 4), R(1), R(1, 4), R(3, 4), "zeta12");
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({1, 0, 0, 0, 1}), z8, "E17 a"),
                                              ef_of(poly_i({1, 0, -1, 0, 1}), z12, "E17 b")),
                             "E17 compose(zeta8, zeta12)");
    check_embedded(comp, ef_of(poly_i({1, 0, 0, 0, 1}), z8, "E17 a"),
                   ef_of(poly_i({1, 0, -1, 0, 1}), z12, "E17 b"), 8, "E17", /*check_embed=*/false);
    expect_zero(do_add(do_pow(comp.image_first, 4, "E17"), rat_elem(comp.target.field, RI(1), "E17 1"),
                       "E17"),
                "E17 zeta8^4 + 1 == 0");
    expect_zero(do_eval(poly_i({1, 0, -1, 0, 1}), comp.image_second, "E17"),
                "E17 zeta12 satisfies Phi12");
    const auto mp_first2 = unwrap(minpoly(do_pow(comp.image_first, 2, "E17")), "E17 minpoly(zeta8^2)");
    check(mp_first2 == poly_i({1, 0, 1}), "E17 minpoly(zeta8^2) == t^2+1");
    const auto mp_prod = unwrap(minpoly(do_mul(comp.image_first, comp.image_second, "E17")),
                                "E17 minpoly(product)");
    check(mp_prod.size() == 9, "E17 product has degree 8");
  }

  group("E18-E20 sequential and degree 12");
  {
    const auto first = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E18 a"),
                                               ef_of(poly_i({-3, 0, 1}), sqrt3_plus, "E18 b")),
                              "E18 compose(sqrt2, sqrt3)");
    check(first.target.field.degree() == 4, "E18 first degree 4");
    const auto second = unwrap(compose_embedded(ef_from_comp_target(first),
                                                ef_of(poly_i({-6, 0, 1}), sqrt6_plus, "E18 c")),
                               "E18 compose(first, sqrt6)");
    check(second.target.field.degree() == 4, "E18 sequential degree 4");
    expect_const(do_pow(second.image_second, 2, "E18"), RI(6), "E18 sqrt(6)^2 == 6");
  }
  {
    const auto first = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E19 a"),
                                               ef_of(poly_i({-3, 0, 1}), sqrt3_plus, "E19 b")),
                              "E19 compose(sqrt2, sqrt3)");
    const auto second = unwrap(compose_embedded(ef_from_comp_target(first),
                                                ef_of(poly_i({-5, 0, 1}), sqrt5_plus, "E19 c")),
                               "E19 compose(first, sqrt5)");
    check(second.target.field.degree() == 8, "E19 (sqrt2,sqrt3,sqrt5) degree 8");
    expect_const(do_pow(second.image_second, 2, "E19"), RI(5), "E19 sqrt(5)^2 == 5");
  }
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 0, 0, 0, 0, 1}), sixth2, "E20 a"),
                                              ef_of(poly_i({-2, 0, 0, 0, 1}), fourth2, "E20 b")),
                             "E20 compose(2^(1/6), 2^(1/4))");
    check_embedded(comp, ef_of(poly_i({-2, 0, 0, 0, 0, 0, 1}), sixth2, "E20 a"),
                   ef_of(poly_i({-2, 0, 0, 0, 1}), fourth2, "E20 b"), 12, "E20");
    expect_const(do_pow(comp.image_first, 6, "E20"), RI(2), "E20 first^6 == 2");
    expect_const(do_pow(comp.image_second, 4, "E20"), RI(2), "E20 second^4 == 2");
  }

  group("E21-E27, E30 Number-level checks");
  {
    expect_truth(equal(sqrt2_plus, sqrt2_minus), Truth::False,
                 "E21 equal(+sqrt2, -sqrt2) == False");
    const auto cr = compare_real(sqrt2_minus, from_rational_number(Rational{0}));
    check(cr.ok && cr.value == Ordering::Less, "E23 compare_real(-sqrt2, 0) == Less");
    const auto bad = compare_real(im_pos, from_rational_number(Rational{0}));
    check(!bad.ok && bad.error.code == ErrorCode::NotReal, "E24 compare_real(i, 0) domain error NotReal");
    const std::string ser = serialize_number(sqrt2_minus);
    const auto de = unwrap(deserialize_number(ser), "E25 deserialize(-sqrt2)");
    expect_truth(equal(de, sqrt2_minus), Truth::True, "E25 round-trip == -sqrt2");
    expect_truth(equal(de, sqrt2_plus), Truth::False, "E25 round-trip != +sqrt2");
    // E26: sqrt2 + sqrt3 - sqrt(12)/2 == sqrt2, via Elements in a compositum.
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "E26 a"),
                                              ef_of(poly_i({-3, 0, 1}), sqrt3_plus, "E26 b")),
                             "E26 compose(sqrt2, sqrt3)");
    // In this field sqrt(12) = a^2 * b (a = sqrt(2), b = sqrt(3)),
    // so sqrt(12)/2 = b and the identity is a + b - b == a.
    const Element half_prod = do_div(do_mul(do_pow(comp.image_first, 2, "E26 a^2"),
                                            comp.image_second, "E26 sqrt12"),
                                    rat_elem(comp.target.field, RI(2), "E26 2"), "E26");
    check(elem_eq(do_sub(do_add(comp.image_first, comp.image_second, "E26"), half_prod, "E26"),
                  comp.image_first),
          "E26 sqrt2 + sqrt3 - sqrt(12)/2 == sqrt2");
    // E27: a^5 = a + 1 for the real root of t^5 - t - 1.
    const Number a = rootof_idx(poly_i({-1, -1, 0, 0, 0, 1}), 0, "E27 root");
    const auto a_plus1 = unwrap(add(a, from_rational_number(Rational{1})), "E27 a+1");
    const auto a5 = unwrap(pow(a, 5), "E27 a^5");
    const auto quotient = unwrap(div(a_plus1, a5), "E27 (a+1)/a^5");
    check(quotient.point_exact() && quotient.interval().lower() == Rational{1},
          "E27 (a+1)/a^5 == 1");
    expect_truth(equal(quotient, from_rational_number(Rational{1})), Truth::True, "E27 quotient == 1");
    // E30: sign is preserved at 2^-256 scale (no rounding).
    const Number scale = from_rational_number(Rational{Integer{1}, Integer{2}.pow(256)});
    const auto pos = unwrap(div(sqrt2_plus, scale), "E30 +sqrt2/2^256");
    const auto neg = unwrap(div(sqrt2_minus, scale), "E30 -sqrt2/2^256");
    expect_truth(equal(pos, neg), Truth::False, "E30 equal(+sqrt2/2^256, -sqrt2/2^256) == False");
  }

  group("embed(Number) properties");
  {
    const auto comp = unwrap(compose_embedded(ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "prop +"),
                                              ef_of(poly_i({-2, 0, 1}), sqrt2_minus, "prop -")),
                             "prop compose(+sqrt2, -sqrt2)");
    const auto ea = unwrap(embed(sqrt2_plus, comp, InputSide::First), "prop embed(+sqrt2)");
    expect_truth(equal(ea, sqrt2_plus), Truth::True, "prop embed(+sqrt2) == +sqrt2");
    check(ea.interval().lower() == sqrt2_plus.interval().lower() &&
              ea.interval().upper() == sqrt2_plus.interval().upper(),
          "prop embed(+sqrt2) lies in the original isolating interval");
    const auto eb = unwrap(embed(sqrt2_minus, comp, InputSide::Second), "prop embed(-sqrt2)");
    expect_truth(equal(eb, sqrt2_minus), Truth::True, "prop embed(-sqrt2) == -sqrt2");
    check(!embed(sqrt2_minus, comp, InputSide::First).ok,
          "prop embed(-sqrt2) via First is rejected");
    // Homomorphism properties on the first source.
    const auto a2 = unwrap(add(sqrt2_plus, sqrt2_plus), "prop plus+plus");
    const auto embed_a2 = unwrap(embed(a2, comp, InputSide::First), "prop embed(2sqrt2)");
    const auto sum_emb = unwrap(add(ea, unwrap(embed(sqrt2_plus, comp, InputSide::First), "prop embed again")),
                                "prop embed(a)+embed(a)");
    expect_truth(equal(embed_a2, sum_emb), Truth::True, "prop embed(a+b) == embed(a)+embed(b)");
    const auto embed_sq = unwrap(embed(unwrap(pow(sqrt2_plus, 2), "prop plus^2"), comp, InputSide::First),
                                 "prop embed(plus^2)");
    expect_truth(equal(embed_sq, unwrap(mul(ea, ea), "prop embed(a)*embed(a)")), Truth::True,
                 "prop embed(a*b) == embed(a)*embed(b)");
    const auto embed_inv = unwrap(embed(unwrap(inv(sqrt2_plus), "prop inv(plus)"), comp, InputSide::First),
                                  "prop embed(inv(a))");
    expect_truth(equal(embed_inv, unwrap(inv(ea), "prop inv(embed(a))")), Truth::True,
                 "prop embed(inv(a)) == inv(embed(a))");
    const auto one_plus = unwrap(add(sqrt2_plus, from_rational_number(Rational{1})), "prop 1+plus");
    expect_truth(equal(unwrap(embed(one_plus, comp, InputSide::First), "prop embed(1+sqrt2)"), one_plus),
                 Truth::True, "prop embed(1+sqrt2) == 1+sqrt2");
    // Invalid selector: root minpoly does not match the field.
    EmbeddedField bad;
    bad.field = field_ok(poly_i({-3, 0, 1}), "bad field");
    bad.root = sqrt2_plus;
    check(!compose_embedded(bad, ef_of(poly_i({-2, 0, 1}), sqrt2_plus, "bad other")).ok,
          "prop compose_embedded rejects mismatched root/field");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_embedding_compositum", "algebraic", suite_algebraic_embedding_compositum);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
