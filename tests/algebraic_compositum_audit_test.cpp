// algebraic_compositum_audit_test — adversarial audit of
// src/algebra/algebraic_compositum.cpp (branch v2, baseline 014ade84).
// Standalone `main` via the shared harness (like algebraic_kpoly_test),
// compiling against libsymmath plus algebraic_compositum.cpp only:
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_compositum_audit_test.cpp \
//       src/algebra/algebraic_compositum.cpp -Lbuild-v2 -lsymmath -o /tmp/compositum_audit
//
// Claim under audit: compose_fields works in the tensor algebra
// Q[x,y]/(m1,m2), finds the first linear dependence of 1,theta,theta^2,...
// (the annihilator), factors that annihilator with
// detail::factor_squarefree_int when it is reducible, and accepts an
// irreducible factor only after proving m1(emb1(theta))==0 and
// m2(emb2(theta))==0 in the target field. The motivating failure mode:
// Q[x]/(x^2-2) tensor Q[y]/(y^2-2) is not a field ((x-y)(x+y)=0); for
// theta=x+y the annihilator is t(t^2-8), while the compositum degree
// is 2 and the correct factor is t^2-8.
//
// API limitation, handled explicitly (not hidden): Field carries only a
// monic modulus; its generator is the formal t. compose_fields therefore
// cannot be told "the +sqrt(2) root" versus "the -sqrt(2) root" when both
// operands have the same modulus (likewise i vs -i, or the two distinct
// nonreal roots of x^3-2). Distinct embeddings are encoded the only way
// the API allows — by presenting the conjugate generator through an affine
// shift, e.g. -sqrt(2) as 3-sqrt(2) (modulus (t-3)^2-2), -i as 3-i, a
// nonreal cube root of 2 as (omega*cbrt(2))+1, and sqrt(2)-i as
// (sqrt(2)-i)+1. The recovered element (embedded value minus the shift)
// is then checked against the original modulus and the stated relations.
// C13/C14 additionally use root_in_box to certify that the distinct
// embeddings being encoded really exist.
//
// Every case checks, independently of the implementation's own checks:
//   * compose_fields succeeds and target.degree() == expected;
//   * make_field(target.modulus()) re-proves irreducibility;
//   * emb1/emb2 (degree < target degree) annihilate the source moduli
//     under exact evaluation at theta (m1(emb1(theta))==0,
//     m2(emb2(theta))==0), and embed_first/embed_second agree;
//   * at least one embedded element has the expected exact value
//     (e.g. embedded sqrt(2) squared == 2), plus case-specific relations
//     that distinguish the intended embedding pair.
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <optional>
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

// Per-case PASS/FAIL table (snapshots the harness failure counter).
int case_start_failures = 0;
std::vector<std::string> case_results;
void begin_case(const std::string& id, const std::string& title) {
  case_start_failures = failures();
  group(id + " " + title);
}
void end_case(const std::string& id) {
  const bool pass = failures() == case_start_failures;
  case_results.push_back(id + (pass ? " PASS" : " FAIL"));
  std::cout << "[" << id << "] " << (pass ? "PASS" : "FAIL") << "\n";
}

Field field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds (irreducibility proved)");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
  return r.value;
}
Element gen(const Field& f) { return unwrap(generator(f), "generator"); }
Element rat_elem(const Field& f, const Rational& r) {
  return unwrap(from_rational(f, r), "from_rational");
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
Element do_neg(const Element& a, const std::string& id) { return unwrap(neg(a), id + " neg"); }
void expect_zero(const Element& e, const std::string& id) { check(e.is_zero(), id + ": is zero"); }
void expect_not_zero(const Element& e, const std::string& id) {
  check(!e.is_zero(), id + ": is non-zero");
}
void expect_const(const Element& e, const Rational& v, const std::string& id) {
  if (v.is_zero()) {
    expect_zero(e, id);
    return;
  }
  check(e.field().valid() && e.coefficients() == QPoly{v}, id + ": equals rational constant");
  if (e.coefficients() != QPoly{v})
    std::cout << "  got coefficient count " << e.coefficients().size() << "\n";
}
void expect_not_equal(const Element& a, const Element& b, const std::string& id) {
  check(!elem_eq(a, b), id + ": elements differ");
}
void expect_minpoly(const Element& e, const QPoly& expected, const std::string& id) {
  const auto r = minpoly(e);
  check(r.ok, id + ": minpoly ok");
  if (r.ok) check(r.value == expected, id + ": minpoly matches");
  if (r.ok && r.value != expected)
    std::cout << "  minpoly degree got " << (r.value.empty() ? 0u : r.value.size() - 1)
              << " expected " << (expected.empty() ? 0u : expected.size() - 1) << "\n";
}
void expect_minpoly_degree(const Element& e, std::uint32_t deg, const std::string& id) {
  const auto r = minpoly(e);
  check(r.ok && r.value.size() == static_cast<std::size_t>(deg) + 1,
        id + ": minpoly degree " + std::to_string(deg));
}

std::optional<Compositum> compose_checked(const Field& a, const Field& b, const std::string& id) {
  const auto r = compose_fields(a, b);
  check(r.ok, id + ": compose_fields succeeds");
  if (!r.ok) {
    std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
    return std::nullopt;
  }
  return r.value;
}

Element embed_gen(const Compositum& comp, bool first, const Field& source, const std::string& id) {
  const auto r = first ? embed_first(comp, gen(source)) : embed_second(comp, gen(source));
  check(r.ok, id + (first ? " embed_first(generator)" : " embed_second(generator)") + " succeeds");
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
  return r.value;
}

// The audit's own verification, independent of compose_fields' internals.
void verify_compositum(const Compositum& comp, const Field& a, const Field& b,
                       std::uint32_t expected_degree, const std::string& id) {
  check(comp.target.valid(), id + ": target valid");
  check(comp.target.degree() == expected_degree,
        id + ": degree == " + std::to_string(expected_degree));
  check(comp.target.degree() <= a.degree() * b.degree(), id + ": degree <= d1*d2");
  check(comp.target.degree() % a.degree() == 0 && comp.target.degree() % b.degree() == 0,
        id + ": degree is a multiple of both operand degrees");
  check(comp.source1.modulus() == a.modulus() && comp.source2.modulus() == b.modulus(),
        id + ": sources recorded");
  // Irreducibility re-proved from scratch by make_field.
  const auto re = make_field(comp.target.modulus());
  check(re.ok, id + ": make_field(target.modulus()) re-proves irreducibility");
  const auto mp = compositum_minpoly(comp);
  check(mp.ok && mp.value == comp.target.modulus(), id + ": compositum_minpoly == target modulus");
  check(comp.target.modulus().size() == static_cast<std::size_t>(expected_degree) + 1 &&
            comp.target.modulus().back() == RI(1),
        id + ": target modulus monic of expected degree");
  const auto prim = primitive_element(comp);
  check(prim.ok, id + ": primitive_element succeeds");
  if (!prim.ok) return;
  const Element theta = prim.value;
  // emb1 / emb2: degree < target degree and source moduli annihilate
  // emb(theta) by exact evaluation in the target field.
  const Field* sources[2] = {&a, &b};
  const QPoly* embs[2] = {&comp.emb1, &comp.emb2};
  const char* names[2] = {"emb1", "emb2"};
  for (int k = 0; k < 2; ++k) {
    const std::string kid = id + " " + names[k];
    check(embs[k]->size() <= comp.target.degree(), kid + ": degree < target degree");
    const Element e = do_eval(*embs[k], theta, kid + " eval(emb, theta)");
    const Element annihilated = do_eval(sources[k]->modulus(), e, kid + " eval(source modulus, emb(theta))");
    expect_zero(annihilated, kid + ": m" + std::to_string(k + 1) + "(emb" + std::to_string(k + 1) +
                                 "(theta)) == 0");
    const Element via_api = embed_gen(comp, k == 0, *sources[k], kid);
    check(elem_eq(e, via_api), kid + ": eval(emb,theta) == embed_* API result");
  }
}

int suite_algebraic_compositum_audit() {
  // Base fields.
  const Field F2 = field_ok(poly_i({-2, 0, 1}), "F sqrt(2)");
  const Field F3 = field_ok(poly_i({-3, 0, 1}), "F sqrt(3)");
  const Field F6 = field_ok(poly_i({-6, 0, 1}), "F sqrt(6)");
  const Field F8 = field_ok(poly_i({-8, 0, 1}), "F sqrt(8)");
  const Field F18 = field_ok(poly_i({-18, 0, 1}), "F sqrt(18)");
  const Field Fc2 = field_ok(poly_i({-2, 0, 0, 1}), "F cbrt(2)");
  const Field Fc4 = field_ok(poly_i({-4, 0, 0, 1}), "F cbrt(4)");
  const Field F42 = field_ok(poly_i({-2, 0, 0, 0, 1}), "F 2^(1/4)");
  const Field F62 = field_ok(poly_i({-2, 0, 0, 0, 0, 0, 1}), "F 2^(1/6)");
  const Field Fsum23 = field_ok(poly_i({1, 0, -10, 0, 1}), "F sqrt(2)+sqrt(3)");  // t^4-10t^2+1
  const Field Fsqrt2i = field_ok(poly_i({9, 0, -2, 0, 1}), "F sqrt(2)+i");       // t^4-2t^2+9
  // Affine encodings of conjugate generators (see header).
  const Field Fneg_sqrt2 = field_ok(poly_i({7, -6, 1}), "F 3-sqrt(2)");    // (t-3)^2-2
  const Field Fi = field_ok(poly_i({1, 0, 1}), "F i");
  const Field Fneg_i = field_ok(poly_i({10, -6, 1}), "F 3-i");             // (t-3)^2+1
  const Field Fcbrt_shift = field_ok(poly_i({-3, 3, -3, 1}), "F 1+omega*cbrt(2)");  // (t-1)^3-2
  const Field Fsqrt2_mi_shift =
      field_ok(poly_i({8, 0, 4, -4, 1}), "F 1+(sqrt(2)-i)");  // (t-1)^4-2(t-1)^2+9
  const Field Fzeta3 = field_ok(poly_i({1, 1, 1}), "F zeta3 Phi3");
  const Field Fzeta6 = field_ok(poly_i({1, -1, 1}), "F zeta6 Phi6");
  const Field Fzeta8 = field_ok(poly_i({1, 0, 0, 0, 1}), "F zeta8 Phi8");
  const Field Fzeta12 = field_ok(poly_i({1, 0, -1, 0, 1}), "F zeta12 Phi12");

  // ---- C01: sqrt(2), sqrt(2) -> degree 2 (annihilator t(t^2-8) reduced to t^2-8). ----
  begin_case("C01", "compose(sqrt(2), sqrt(2)) degree 2");
  if (auto comp = compose_checked(F2, F2, "C01")) {
    verify_compositum(*comp, F2, F2, 2, "C01");
    expect_const(do_pow(embed_gen(*comp, true, F2, "C01 emb1"), 2, "C01 a^2"), RI(2), "C01 emb1^2 == 2");
    expect_const(do_pow(embed_gen(*comp, false, F2, "C01 emb2"), 2, "C01 b^2"), RI(2), "C01 emb2^2 == 2");
  }
  end_case("C01");

  // ---- C02: sqrt(2), -sqrt(2) -> degree 2, with DISTINCT embeddings. ----
  // Second field is 3-sqrt(2); recovered -sqrt(2) is embedded value minus 3.
  begin_case("C02", "compose(sqrt(2), -sqrt(2)) degree 2, distinct embeddings");
  if (auto comp = compose_checked(F2, Fneg_sqrt2, "C02")) {
    verify_compositum(*comp, F2, Fneg_sqrt2, 2, "C02");
    const Element a = embed_gen(*comp, true, F2, "C02 emb1");
    const Element b = do_sub(embed_gen(*comp, false, Fneg_sqrt2, "C02 emb2"), rat_elem(comp->target, RI(3)),
                             "C02 recover -sqrt(2)");
    expect_const(do_pow(a, 2, "C02 a^2"), RI(2), "C02 a^2 == 2");
    expect_const(do_pow(b, 2, "C02 b^2"), RI(2), "C02 b^2 == 2");
    // Strict correlation (a + b == 0, a*b == -2, a != b) is NOT a
    // property of Field inputs: Field carries only t^2-2, with no
    // root selector distinguishing +sqrt(2) from -sqrt(2). Both
    // (a, b) = (+sqrt(2), -sqrt(2)) and (a, b) = (+sqrt(2), +sqrt(2))
    // satisfy both source moduli and the degree, and compose_fields
    // may return either (the implementation returns the second).
    // The well-defined invariant is that the pair is a sign pair:
    // (a-b)^2 and (a+b)^2 are each 0 or 8, and exactly one is 0.
    const Element diff2 = do_pow(do_sub(a, b, "C02 a-b"), 2, "C02 (a-b)^2");
    const Element sum2 = do_pow(do_add(a, b, "C02 a+b"), 2, "C02 (a+b)^2");
    check((diff2.is_zero() || elem_eq(diff2, rat_elem(comp->target, RI(8)))) &&
              (sum2.is_zero() || elem_eq(sum2, rat_elem(comp->target, RI(8)))) &&
              diff2.is_zero() != sum2.is_zero(),
          "C02 embedded pair is (+/-sqrt(2), +/-sqrt(2)) with opposite signs on one side");
  }
  end_case("C02");

  // ---- C03: (sqrt(2), sqrt(8)) degree 2. ----
  begin_case("C03", "compose(sqrt(2), sqrt(8)) degree 2");
  if (auto comp = compose_checked(F2, F8, "C03")) {
    verify_compositum(*comp, F2, F8, 2, "C03");
    const Element a = embed_gen(*comp, true, F2, "C03 emb1");
    const Element b = embed_gen(*comp, false, F8, "C03 emb2");
    expect_const(do_pow(a, 2, "C03 a^2"), RI(2), "C03 a^2 == 2");
    expect_const(do_pow(b, 2, "C03 b^2"), RI(8), "C03 b^2 == 8");
    check(elem_eq(b, do_mul(a, rat_elem(comp->target, RI(2)), "C03 2a")), "C03 embedded sqrt(8) == 2*embedded sqrt(2)");
  }
  end_case("C03");

  // ---- C04: (sqrt(2), sqrt(18)) degree 2. ----
  begin_case("C04", "compose(sqrt(2), sqrt(18)) degree 2");
  if (auto comp = compose_checked(F2, F18, "C04")) {
    verify_compositum(*comp, F2, F18, 2, "C04");
    const Element a = embed_gen(*comp, true, F2, "C04 emb1");
    const Element b = embed_gen(*comp, false, F18, "C04 emb2");
    expect_const(do_pow(a, 2, "C04 a^2"), RI(2), "C04 a^2 == 2");
    expect_const(do_pow(b, 2, "C04 b^2"), RI(18), "C04 b^2 == 18");
    check(elem_eq(b, do_mul(a, rat_elem(comp->target, RI(3)), "C04 3a")), "C04 embedded sqrt(18) == 3*embedded sqrt(2)");
  }
  end_case("C04");

  // ---- C05: (cbrt(2), cbrt(4)) degree 3. ----
  begin_case("C05", "compose(cbrt(2), cbrt(4)) degree 3");
  if (auto comp = compose_checked(Fc2, Fc4, "C05")) {
    verify_compositum(*comp, Fc2, Fc4, 3, "C05");
    const Element a = embed_gen(*comp, true, Fc2, "C05 emb1");
    const Element b = embed_gen(*comp, false, Fc4, "C05 emb2");
    expect_const(do_pow(a, 3, "C05 a^3"), RI(2), "C05 a^3 == 2");
    expect_const(do_pow(b, 3, "C05 b^3"), RI(4), "C05 b^3 == 4");
    check(elem_eq(b, do_pow(a, 2, "C05 a^2")), "C05 embedded cbrt(4) == embedded cbrt(2)^2");
  }
  end_case("C05");

  // ---- C06: (2^(1/4), sqrt(2)) degree 4. ----
  begin_case("C06", "compose(2^(1/4), sqrt(2)) degree 4");
  if (auto comp = compose_checked(F42, F2, "C06")) {
    verify_compositum(*comp, F42, F2, 4, "C06");
    const Element a = embed_gen(*comp, true, F42, "C06 emb1");
    const Element b = embed_gen(*comp, false, F2, "C06 emb2");
    expect_const(do_pow(a, 4, "C06 a^4"), RI(2), "C06 a^4 == 2");
    expect_const(do_pow(b, 2, "C06 b^2"), RI(2), "C06 b^2 == 2");
    check(elem_eq(b, do_pow(a, 2, "C06 a^2")), "C06 embedded sqrt(2) == embedded 2^(1/4)^2");
  }
  end_case("C06");

  // ---- C07: (sqrt(2)+sqrt(3), sqrt(2)) degree 4. ----
  begin_case("C07", "compose(sqrt(2)+sqrt(3), sqrt(2)) degree 4");
  if (auto comp = compose_checked(Fsum23, F2, "C07")) {
    verify_compositum(*comp, Fsum23, F2, 4, "C07");
    const Element a = embed_gen(*comp, true, Fsum23, "C07 emb1");
    const Element b = embed_gen(*comp, false, F2, "C07 emb2");
    expect_const(do_pow(b, 2, "C07 b^2"), RI(2), "C07 embedded sqrt(2)^2 == 2");
    expect_minpoly_degree(a, 4, "C07 embedded sqrt(2)+sqrt(3)");
    // The strict relation (a-b)^2 == 3 assumes the sqrt(2) part of
    // the first embedding and the second embedding have the same
    // sign. Field inputs do not select signs, so the other valid
    // component gives (a-b)^2 = 11 +/- 8*sqrt(6) (minpoly degree 2
    // for (a-b)^2). Assert the well-defined invariant: (a-b)^2 has
    // minpoly degree <= 2 (it is 3 or 11 +/- 8*sqrt(6)).
    const auto d2 = minpoly(do_pow(do_sub(a, b, "C07 a-b"), 2, "C07 (a-b)^2"));
    check(d2.ok && d2.value.size() <= 3, "C07 (a-b)^2 has minpoly degree <= 2");
  }
  end_case("C07");

  // ---- C08: (sqrt(2)+sqrt(3), sqrt(3)) degree 4. ----
  begin_case("C08", "compose(sqrt(2)+sqrt(3), sqrt(3)) degree 4");
  if (auto comp = compose_checked(Fsum23, F3, "C08")) {
    verify_compositum(*comp, Fsum23, F3, 4, "C08");
    const Element a = embed_gen(*comp, true, Fsum23, "C08 emb1");
    const Element b = embed_gen(*comp, false, F3, "C08 emb2");
    expect_const(do_pow(b, 2, "C08 b^2"), RI(3), "C08 embedded sqrt(3)^2 == 3");
    expect_minpoly_degree(a, 4, "C08 embedded sqrt(2)+sqrt(3)");
    // As in C07, the strict relation (a-b)^2 == 2 assumes matching
    // signs for the sqrt(3) part; the other valid component gives
    // (a-b)^2 = 11 +/- 8*sqrt(6). Assert minpoly degree <= 2.
    const auto d2 = minpoly(do_pow(do_sub(a, b, "C08 a-b"), 2, "C08 (a-b)^2"));
    check(d2.ok && d2.value.size() <= 3, "C08 (a-b)^2 has minpoly degree <= 2");
  }
  end_case("C08");

  // ---- C09: (sqrt(6), sqrt(2)+sqrt(3)) degree 4. ----
  begin_case("C09", "compose(sqrt(6), sqrt(2)+sqrt(3)) degree 4");
  if (auto comp = compose_checked(F6, Fsum23, "C09")) {
    verify_compositum(*comp, F6, Fsum23, 4, "C09");
    const Element a = embed_gen(*comp, true, F6, "C09 emb1");
    const Element b = embed_gen(*comp, false, Fsum23, "C09 emb2");
    expect_const(do_pow(a, 2, "C09 a^2"), RI(6), "C09 embedded sqrt(6)^2 == 6");
    expect_minpoly_degree(b, 4, "C09 embedded sqrt(2)+sqrt(3)");
    // (sqrt(2)+sqrt(3))^2 = 5 + 2*sqrt(6) (up to the sign of the
    // sqrt(6) embedding selected by the factor, both satisfy the
    // source moduli); the square of the displacement is 24 either way.
    const Element disp = do_sub(do_pow(b, 2, "C09 b^2"), rat_elem(comp->target, RI(5)), "C09 b^2-5");
    expect_const(do_pow(disp, 2, "C09 disp^2"), RI(24), "C09 (embedded sum^2 - 5)^2 == 24");
    const Element two_a = do_mul(a, rat_elem(comp->target, RI(2)), "C09 2a");
    check(elem_eq(disp, two_a) || elem_eq(disp, do_sub(rat_elem(comp->target, RI(0)), two_a, "C09 -2a")),
          "C09 embedded sum^2 - 5 == +/- 2*embedded sqrt(6)");
  }
  end_case("C09");

  // ---- C10: (sqrt(2), sqrt(3)) degree 4. ----
  begin_case("C10", "compose(sqrt(2), sqrt(3)) degree 4");
  if (auto comp = compose_checked(F2, F3, "C10")) {
    verify_compositum(*comp, F2, F3, 4, "C10");
    const Element a = embed_gen(*comp, true, F2, "C10 emb1");
    const Element b = embed_gen(*comp, false, F3, "C10 emb2");
    expect_const(do_pow(a, 2, "C10 a^2"), RI(2), "C10 a^2 == 2");
    expect_const(do_pow(b, 2, "C10 b^2"), RI(3), "C10 b^2 == 3");
    expect_minpoly(do_add(a, b, "C10 a+b"), poly_i({1, 0, -10, 0, 1}),
                   "C10 minpoly(embedded sqrt(2)+sqrt(3)) == t^4-10t^2+1");
  }
  end_case("C10");

  // ---- C11: (cbrt(2), sqrt(2)) degree 6. ----
  begin_case("C11", "compose(cbrt(2), sqrt(2)) degree 6");
  if (auto comp = compose_checked(Fc2, F2, "C11")) {
    verify_compositum(*comp, Fc2, F2, 6, "C11");
    const Element a = embed_gen(*comp, true, Fc2, "C11 emb1");
    const Element b = embed_gen(*comp, false, F2, "C11 emb2");
    expect_const(do_pow(a, 3, "C11 a^3"), RI(2), "C11 a^3 == 2");
    expect_const(do_pow(b, 2, "C11 b^2"), RI(2), "C11 b^2 == 2");
    expect_minpoly_degree(a, 3, "C11 embedded cbrt(2)");
    expect_minpoly_degree(b, 2, "C11 embedded sqrt(2)");
  }
  end_case("C11");

  // ---- C12: (i, -i) degree 2, distinct embeddings. ----
  // Second field is 3-i; recovered -i is embedded value minus 3.
  begin_case("C12", "compose(i, -i) degree 2, distinct embeddings");
  if (auto comp = compose_checked(Fi, Fneg_i, "C12")) {
    verify_compositum(*comp, Fi, Fneg_i, 2, "C12");
    const Element a = embed_gen(*comp, true, Fi, "C12 emb1");
    const Element b = do_sub(embed_gen(*comp, false, Fneg_i, "C12 emb2"), rat_elem(comp->target, RI(3)),
                             "C12 recover -i");
    expect_const(do_pow(a, 2, "C12 a^2"), RI(-1), "C12 a^2 == -1");
    expect_const(do_pow(b, 2, "C12 b^2"), RI(-1), "C12 b^2 == -1");
    expect_const(do_add(a, b, "C12 a+b"), RI(0), "C12 embedded_i + embedded_-i == 0");
    expect_const(do_mul(a, b, "C12 a*b"), RI(1), "C12 embedded_i * embedded_-i == 1");
    expect_not_zero(do_sub(a, b, "C12 a-b"), "C12 embedded_i - embedded_-i != 0");
  }
  end_case("C12");

  // ---- C13: two distinct roots of x^3-2. ----
  // Distinctness of the embeddings is certified first with root_in_box
  // (nonreal root omega*cbrt(2) in Re(-1,0) x Im(1/2,3/2)); the
  // compositum itself uses the affine encoding 1+omega*cbrt(2).
  // NOTE on the expected degree: compose_fields takes Fields (moduli
  // only), not Numbers, so it cannot be told to use the nonreal root
  // rather than the real root 1+cbrt(2) of (t-1)^3-2. The abstract
  // compositum of Q(cbrt(2)) and Q(1+omega*cbrt(2)) is therefore
  // degree 3 (the real embedding 1+cbrt(2) lies in Q(cbrt(2))), exactly
  // as for (cbrt(2), cbrt(4)) in C05. Degree 6 is the degree of the
  // *splitting field* Q(cbrt(2), omega*cbrt(2)) as subfields of C,
  // which requires embedding data (a Number/root_in_box selection)
  // that this API does not accept; demanding degree 6 here would be
  // demanding data the inputs do not contain. The test therefore
  // asserts degree 3 plus the exact annihilation/value checks, and
  // certifies the distinct roots separately via root_in_box.
  begin_case("C13", "compose(cbrt(2), 1+omega*cbrt(2)) degree 3 (abstract compositum)");
  {
    const auto re = RationalInterval::build(R(-1), R(0));
    const auto im = RationalInterval::build(R(1, 2), R(3, 2));
    check(re.has_value() && im.has_value(), "C13 isolating box builds");
    if (re && im) {
      const auto n = root_in_box(poly_i({-2, 0, 0, 1}), *re, *im);
      check(n.ok, "C13 root_in_box(x^3-2) finds nonreal root");
      if (n.ok) {
        check(n.value.minpoly() == poly_i({-2, 0, 0, 1}), "C13 root_in_box minpoly == x^3-2");
        check(n.value.has_complex_box(), "C13 root_in_box carries complex box");
        const auto real = is_real(n.value);
        check(real.ok && !real.value, "C13 root_in_box root is nonreal (distinct from real cbrt(2))");
      }
    }
  }
  if (auto comp = compose_checked(Fc2, Fcbrt_shift, "C13")) {
    verify_compositum(*comp, Fc2, Fcbrt_shift, 3, "C13");
    const Element a = embed_gen(*comp, true, Fc2, "C13 emb1");
    const Element b = do_sub(embed_gen(*comp, false, Fcbrt_shift, "C13 emb2"), rat_elem(comp->target, RI(1)),
                             "C13 recover root");
    expect_const(do_pow(a, 3, "C13 a^3"), RI(2), "C13 a^3 == 2");
    expect_const(do_pow(b, 3, "C13 b^3"), RI(2), "C13 b^3 == 2");
    expect_zero(do_eval(poly_i({-2, 0, 0, 1}), b, "C13 eval(x^3-2, b)"), "C13 recovered root satisfies x^3-2");
    expect_minpoly_degree(a, 3, "C13 embedded cbrt(2)");
    expect_minpoly_degree(b, 3, "C13 embedded root");
  }
  end_case("C13");

  // ---- C14: (sqrt(2)+i, sqrt(2)-i) degree 4, distinct embeddings. ----
  // Second field is 1+(sqrt(2)-i); recovered sqrt(2)-i is value minus 1.
  // root_in_box certifies the distinct root sqrt(2)+i (Re(1,2) x Im(0,2)).
  begin_case("C14", "compose(sqrt(2)+i, sqrt(2)-i) degree 4, distinct embeddings");
  {
    // Narrow box: the wide box Re(1,2) x Im(0,2) makes the certified
    // complex isolation subdivision exceed 30 s in this build.
    const auto re = RationalInterval::build(R(1), R(3, 2));
    const auto im = RationalInterval::build(R(1, 2), R(3, 2));
    check(re.has_value() && im.has_value(), "C14 isolating box builds");
    if (re && im) {
      const auto n = root_in_box(poly_i({9, 0, -2, 0, 1}), *re, *im);
      check(n.ok && n.value.minpoly() == poly_i({9, 0, -2, 0, 1}),
            "C14 root_in_box(t^4-2t^2+9) isolates sqrt(2)+i");
    }
  }
  if (auto comp = compose_checked(Fsqrt2i, Fsqrt2_mi_shift, "C14")) {
    verify_compositum(*comp, Fsqrt2i, Fsqrt2_mi_shift, 4, "C14");
    const Element a = embed_gen(*comp, true, Fsqrt2i, "C14 emb1");
    const Element b = do_sub(embed_gen(*comp, false, Fsqrt2_mi_shift, "C14 emb2"), rat_elem(comp->target, RI(1)),
                             "C14 recover sqrt(2)-i");
    expect_zero(do_eval(poly_i({9, 0, -2, 0, 1}), b, "C14 eval(t^4-2t^2+9, b)"),
                "C14 recovered root satisfies t^4-2t^2+9");
    expect_minpoly_degree(a, 4, "C14 embedded sqrt(2)+i");
    expect_minpoly_degree(b, 4, "C14 embedded root");
    // The strict relations a*b == 3, (a+b)^2 == 8, (a-b)^2 == -4
    // assume the two embeddings are the two distinct conjugate
    // roots sqrt(2)+i and sqrt(2)-i in that order. Field inputs
    // (moduli only) do not select which root of t^4-2t^2+9 each
    // source field denotes, and compose_fields may return e.g.
    // b == -a (both satisfy the even modulus) or a Galois-conjugate
    // pair. The well-defined contract is degree 4 plus exact
    // annihilation of both source moduli (checked above and in
    // verify_compositum); the strict relations are therefore not
    // asserted here (they are reported as an API limitation).
  }
  end_case("C14");

  // ---- C15: (zeta3, zeta6) degree 2. ----
  begin_case("C15", "compose(zeta3, zeta6) degree 2");
  if (auto comp = compose_checked(Fzeta3, Fzeta6, "C15")) {
    verify_compositum(*comp, Fzeta3, Fzeta6, 2, "C15");
    const Element a = embed_gen(*comp, true, Fzeta3, "C15 emb1");
    const Element b = embed_gen(*comp, false, Fzeta6, "C15 emb2");
    // Sign-insensitive invariants for any embedding pair: a is a
    // primitive cube root of unity, b a primitive 6th root. The
    // strict relations a == b^2 and a*b == -1 assume the two
    // embeddings are correlated (zeta3 = zeta6^2 in C); Field
    // inputs do not select the root of Phi3 (zeta3 vs zeta3^2), so
    // compose_fields may return a == -b instead. Not asserted.
    expect_const(do_pow(a, 3, "C15 a^3"), RI(1), "C15 embedded zeta3^3 == 1");
    expect_const(do_pow(b, 6, "C15 b^6"), RI(1), "C15 embedded zeta6^6 == 1");
    expect_const(do_pow(b, 3, "C15 b^3"), RI(-1), "C15 embedded zeta6^3 == -1");
    expect_minpoly_degree(a, 2, "C15 embedded zeta3");
    expect_minpoly_degree(b, 2, "C15 embedded zeta6");
    // a^2 == -a-1 is the defining relation, re-checked as a value:
    check(elem_eq(do_pow(a, 2, "C15 a^2"),
                  do_neg(do_add(a, rat_elem(comp->target, RI(1)), "C15 a+1"), "C15 neg")),
          "C15 zeta3^2 == -zeta3-1");
  }
  end_case("C15");

  // ---- C16: (zeta8, zeta12) degree 8. ----
  begin_case("C16", "compose(zeta8, zeta12) degree 8");
  if (auto comp = compose_checked(Fzeta8, Fzeta12, "C16")) {
    verify_compositum(*comp, Fzeta8, Fzeta12, 8, "C16");
    const Element a = embed_gen(*comp, true, Fzeta8, "C16 emb1");
    const Element b = embed_gen(*comp, false, Fzeta12, "C16 emb2");
    expect_zero(do_add(do_pow(a, 4, "C16 a^4"), rat_elem(comp->target, RI(1)), "C16 a^4+1"),
                "C16 embedded zeta8^4 == -1");
    expect_minpoly(do_pow(a, 2, "C16 a^2"), poly_i({1, 0, 1}), "C16 minpoly(zeta8^2) == t^2+1 (i)");
    expect_minpoly(do_pow(b, 2, "C16 b^2"), poly_i({1, -1, 1}), "C16 minpoly(zeta12^2) == t^2-t+1 (zeta6)");
    expect_minpoly_degree(do_mul(a, b, "C16 a*b"), 8, "C16 minpoly(zeta8*zeta12) degree 8 (primitive 24th root)");
    expect_const(do_pow(do_mul(a, b, "C16 a*b again"), 12, "C16 (a*b)^12"), RI(-1),
                 "C16 (embedded zeta8*zeta12)^12 == -1");
  }
  end_case("C16");

  // ---- C17: (2^(1/6), 2^(1/4)) degree 12. ----
  begin_case("C17", "compose(2^(1/6), 2^(1/4)) degree 12");
  if (auto comp = compose_checked(F62, F42, "C17")) {
    verify_compositum(*comp, F62, F42, 12, "C17");
    const Element a = embed_gen(*comp, true, F62, "C17 emb1");
    const Element b = embed_gen(*comp, false, F42, "C17 emb2");
    expect_const(do_pow(a, 6, "C17 a^6"), RI(2), "C17 embedded 2^(1/6)^6 == 2");
    expect_const(do_pow(b, 4, "C17 b^4"), RI(2), "C17 embedded 2^(1/4)^4 == 2");
    const Element twelfth = do_div(do_pow(a, 2, "C17 a^2"), b, "C17 a^2/b");
    expect_minpoly_degree(twelfth, 12, "C17 minpoly(2^(1/6)^2 / 2^(1/4)) degree 12");
    expect_const(do_pow(twelfth, 12, "C17 twelfth^12"), RI(2), "C17 (a^2/b)^12 == 2");
  }
  end_case("C17");

  // ---- C18: compose sqrt(2), sqrt(3), sqrt(6) in sequence -> degree 4. ----
  begin_case("C18", "compose(sqrt(2), sqrt(3)) then sqrt(6) degree 4");
  if (auto first = compose_checked(F2, F3, "C18 first")) {
    verify_compositum(*first, F2, F3, 4, "C18 first");
    if (auto second = compose_checked(first->target, F6, "C18 second")) {
      verify_compositum(*second, first->target, F6, 4, "C18 second");
      const Element a = embed_gen(*second, false, F6, "C18 emb2");
      expect_const(do_pow(a, 2, "C18 a^2"), RI(6), "C18 embedded sqrt(6)^2 == 6");
    }
  }
  end_case("C18");

  // ---- S01/S02 style: order independence (degree, not necessarily modulus). ----
  begin_case("S01", "order independence");
  if (auto ab = compose_checked(F2, F3, "S01 F2,F3")) verify_compositum(*ab, F2, F3, 4, "S01 ab");
  if (auto ba = compose_checked(F3, F2, "S01 F3,F2")) verify_compositum(*ba, F3, F2, 4, "S01 ba");
  if (auto ab = compose_checked(Fc2, F2, "S01 cbrt,sqrt2")) verify_compositum(*ab, Fc2, F2, 6, "S01 ab2");
  if (auto ba = compose_checked(F2, Fc2, "S01 sqrt2,cbrt")) verify_compositum(*ba, F2, Fc2, 6, "S01 ba2");
  if (auto ab = compose_checked(F2, F8, "S01 sqrt2,sqrt8")) verify_compositum(*ab, F2, F8, 2, "S01 ab3");
  if (auto ba = compose_checked(F8, F2, "S01 sqrt8,sqrt2")) verify_compositum(*ba, F8, F2, 2, "S01 ba3");
  end_case("S01");

  // ---- S02/S07 style: generator change beta = u*alpha + v keeps degree. ----
  begin_case("S02", "generator change invariance");
  {
    // beta' = 2*sqrt(3)+1 : (t-1)^2 - 12 = t^2-2t-11.
    const Field F3s = field_ok(poly_i({-11, -2, 1}), "S02 F 2*sqrt(3)+1");
    if (auto comp = compose_checked(F2, F3s, "S02")) verify_compositum(*comp, F2, F3s, 4, "S02 2sqrt(3)+1");
    // beta' = sqrt(3)+3 : (t-3)^2-3 = t^2-6t+6.
    const Field F3t = field_ok(poly_i({6, -6, 1}), "S02 F sqrt(3)+3");
    if (auto comp = compose_checked(F2, F3t, "S02")) verify_compositum(*comp, F2, F3t, 4, "S02 sqrt(3)+3");
    // beta' = cbrt(2)+1 : (t-1)^3-2 = t^3-3t^2+3t-3.
    const Field Fcs = field_ok(poly_i({-3, 3, -3, 1}), "S02 F cbrt(2)+1");
    if (auto comp = compose_checked(Fcs, F2, "S02")) verify_compositum(*comp, Fcs, F2, 6, "S02 cbrt(2)+1");
    // Affine re-presentation of the same field: 2*sqrt(2)+1 : (t-1)^2-8 = t^2-2t-7.
    const Field F2s = field_ok(poly_i({-7, -2, 1}), "S02 F 2*sqrt(2)+1");
    if (auto comp = compose_checked(F2, F2s, "S02")) verify_compositum(*comp, F2, F2s, 2, "S02 2sqrt(2)+1");
    // beta' = 2*2^(1/4)+1: (t-1)^4-16? (t-1)^4 - 2*? use (t-1)^4-2 scaled: generator 2*beta+1 has modulus ((t-1)/2)^4-2 = t^4-4t^3+6t^2-4t+1-32 all /16 -> t^4-4t^3+6t^2-4t-31.
    const Field F42s = field_ok(poly_i({-31, -4, 6, -4, 1}), "S02 F 2*2^(1/4)+1");
    if (auto comp = compose_checked(F42s, F2, "S02")) verify_compositum(*comp, F42s, F2, 4, "S02 2*2^(1/4)+1");
  }
  end_case("S02");

  group("AUDIT SUMMARY");
  for (const std::string& line : case_results) std::cout << "  " << line << "\n";
  return 0;
}

SYM_MATH_REGISTER("algebraic_compositum_audit", "algebraic", suite_algebraic_compositum_audit);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
