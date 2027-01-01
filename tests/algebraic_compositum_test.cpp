// algebraic_compositum_test — compositum and primitive elements.
// Standalone `main` via the shared harness (like algebraic_kpoly_test),
// so the file also compiles on its own against libsymmath plus
// src/algebra/algebraic_compositum.cpp (the supervisor wires the CMake
// target). Oracles are exact degrees, minpolys and coefficient vectors;
// production code contains no case tables.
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

Rational RI(long long n) { return Rational{Integer{n}}; }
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
Element gen(const Field& f) { return unwrap(generator(f), "generator"); }
bool elem_eq(const Element& a, const Element& b) {
  return a.field().modulus() == b.field().modulus() && a.coefficients() == b.coefficients();
}
void expect_elem(const Element& got, const QPoly& expected, const std::string& id) {
  QPoly exp = expected;
  while (!exp.empty() && exp.back().is_zero()) exp.pop_back();
  check(got.coefficients() == exp, id + ": coefficients match");
  if (got.coefficients() != exp) {
    std::cout << "  got size " << got.coefficients().size() << " expected " << exp.size() << "\n";
  }
}
// The embedding polynomial for `source` must be of degree < target
// degree, and emb(theta) must be annihilated by the source modulus.
void check_embedding(const Compositum& comp, const Field& source, const QPoly& emb,
                     const std::string& id) {
  check(emb.size() <= comp.target.degree(), id + ": embedding degree < target degree");
  const Element theta = unwrap(primitive_element(comp), id + " primitive_element");
  const Element e = unwrap(eval(emb, theta), id + " eval(emb, theta)");
  const Element annihilated = unwrap(eval(source.modulus(), e), id + " eval(source modulus, emb)");
  check(annihilated.is_zero(), id + ": source modulus annihilates embedded generator");
}
void check_compositum(const Compositum& comp, const Field& a, const Field& b,
                      std::uint32_t expected_degree, const std::string& id) {
  check(comp.target.valid(), id + ": target valid");
  check(comp.target.degree() == expected_degree, id + ": degree");
  check(comp.target.degree() % a.degree() == 0 && comp.target.degree() % b.degree() == 0,
        id + ": degree is a multiple of both operand degrees");
  check(comp.target.degree() <= a.degree() * b.degree(), id + ": degree <= d1*d2");
  check(comp.source1.modulus() == a.modulus() && comp.source2.modulus() == b.modulus(),
        id + ": sources recorded");
  check_embedding(comp, a, comp.emb1, id + " emb1");
  check_embedding(comp, b, comp.emb2, id + " emb2");
  const auto mp = unwrap(compositum_minpoly(comp), id + " compositum_minpoly");
  check(mp == comp.target.modulus(), id + ": compositum_minpoly == target modulus");
  check(mp.size() == static_cast<std::size_t>(expected_degree) + 1 && mp.back() == RI(1),
        id + ": minpoly monic of expected degree");
}

int suite_algebraic_compositum() {
  const Field F2 = field_ok(poly_i({-2, 0, 1}), "F=Q(sqrt(2))");
  const Field F3 = field_ok(poly_i({-3, 0, 1}), "F=Q(sqrt(3))");
  const Field F5 = field_ok(poly_i({-5, 0, 1}), "F=Q(sqrt(5))");
  const Field F8 = field_ok(poly_i({-8, 0, 1}), "F=Q(sqrt(8))");
  const Field Fc = field_ok(poly_i({-2, 0, 0, 1}), "F=Q(cbrt(2))");
  const Field F4 = field_ok(poly_i({-4, 0, 0, 1}), "F=Q(cbrt(4))");

  group("S01 compositum degrees (shared subfields)");
  {
    const auto comp = unwrap(compose_fields(F2, F8), "S01 compose(sqrt(2), sqrt(8))");
    check_compositum(comp, F2, F8, 2, "S01 sqrt(2),sqrt(8)");
    // The embedded sqrt(8) element has its own minpoly t^2 - 8.
    const Element e8 = unwrap(embed_second(comp, gen(F8)), "S01 embed sqrt(8)");
    check(unwrap(minpoly(e8), "S01 minpoly(sqrt(8))") == poly_i({-8, 0, 1}),
          "S01 minpoly of embedded sqrt(8) == t^2-8");
  }
  {
    const auto comp = unwrap(compose_fields(F2, F3), "S01 compose(sqrt(2), sqrt(3))");
    check_compositum(comp, F2, F3, 4, "S01 sqrt(2),sqrt(3)");
  }
  {
    const auto comp = unwrap(compose_fields(Fc, F2), "S01 compose(cbrt(2), sqrt(2))");
    check_compositum(comp, Fc, F2, 6, "S01 cbrt(2),sqrt(2)");
  }
  {
    const auto comp23 = unwrap(compose_fields(F2, F3), "S01 compose(sqrt(2), sqrt(3))");
    const auto comp235 = unwrap(compose_fields(comp23.target, F5),
                                "S01 compose(Q(sqrt(2),sqrt(3)), sqrt(5))");
    check(comp235.target.degree() == 8, "S01 sqrt(2),sqrt(3),sqrt(5) degree 8");
    check(comp235.target.degree() % 4 == 0 && comp235.target.degree() % 2 == 0,
          "S01 triple degree multiple of 4 and 2");
    check_embedding(comp235, comp23.target, comp235.emb1, "S01 triple emb1");
    check_embedding(comp235, F5, comp235.emb2, "S01 triple emb2");
  }

  group("S02 order independence");
  {
    const auto ab = unwrap(compose_fields(F2, F3), "S02 compose(F2, F3)");
    const auto ba = unwrap(compose_fields(F3, F2), "S02 compose(F3, F2)");
    check(ab.target.degree() == ba.target.degree() && ab.target.degree() == 4,
          "S02 both orders degree 4");
    check(ab.target.modulus() == ba.target.modulus(), "S02 both orders same minpoly");
    check_embedding(ab, F3, ab.emb2, "S02 ab emb2");
    check_embedding(ba, F2, ba.emb2, "S02 ba emb2");
    // The embedded sum sqrt(2)+sqrt(3) has degree 4 in either order.
    const Element sum_ab = unwrap(add(unwrap(embed_first(ab, gen(F2)), "S02 ab sqrt(2)"),
                                      unwrap(embed_second(ab, gen(F3)), "S02 ab sqrt(3)")),
                                  "S02 ab sum");
    const Element sum_ba = unwrap(add(unwrap(embed_first(ba, gen(F3)), "S02 ba sqrt(3)"),
                                      unwrap(embed_second(ba, gen(F2)), "S02 ba sqrt(2)")),
                                  "S02 ba sum");
    check(unwrap(minpoly(sum_ab), "S02 minpoly sum ab").size() == 5, "S02 sum degree 4 (ab)");
    check(unwrap(minpoly(sum_ba), "S02 minpoly sum ba").size() == 5, "S02 sum degree 4 (ba)");
    // Dispatching embed agrees with embed_first/embed_second.
    check(elem_eq(unwrap(embed(ab, gen(F2)), "S02 dispatch F2"),
                  unwrap(embed_first(ab, gen(F2)), "S02 embed_first F2")),
          "S02 embed dispatch == embed_first");
    check(elem_eq(unwrap(embed(ab, gen(F3)), "S02 dispatch F3"),
                  unwrap(embed_second(ab, gen(F3)), "S02 embed_second F3")),
          "S02 embed dispatch == embed_second");
  }
  {
    const auto ab = unwrap(compose_fields(F2, F8), "S02 compose(F2, F8)");
    const auto ba = unwrap(compose_fields(F8, F2), "S02 compose(F8, F2)");
    check(ab.target.degree() == 2 && ba.target.degree() == 2, "S02 sqrt(2)/sqrt(8) both degree 2");
  }

  group("S07 generator change invariance");
  {
    // beta' = 2*beta + 1 for beta = sqrt(3): (t-1)^2 - 12 = t^2-2t-11.
    const Field F3s = field_ok(poly_i({-11, -2, 1}), "F beta'=2*sqrt(3)+1");
    const auto orig = unwrap(compose_fields(F2, F3), "S07 compose(sqrt(2), sqrt(3))");
    const auto shifted = unwrap(compose_fields(F2, F3s), "S07 compose(sqrt(2), 2*sqrt(3)+1)");
    check(orig.target.degree() == 4 && shifted.target.degree() == 4,
          "S07 scaled/shifted generator keeps degree 4");
    check_embedding(shifted, F3s, shifted.emb2, "S07 emb2 shifted");
  }
  {
    // beta' = beta + 3 for beta = sqrt(3): (t-3)^2 - 3 = t^2-6t+6.
    const Field F3t = field_ok(poly_i({6, -6, 1}), "F beta'=sqrt(3)+3");
    const auto shifted = unwrap(compose_fields(F2, F3t), "S07 compose(sqrt(2), sqrt(3)+3)");
    check(shifted.target.degree() == 4, "S07 translated generator keeps degree 4");
    check_embedding(shifted, F3t, shifted.emb2, "S07 emb2 translated");
  }
  {
    // Same field presented with beta' = alpha + 1 (alpha = cbrt(2)):
    // (t-1)^3 - 2 = t^3-3t^2+3t-3.
    const Field Fcs = field_ok(poly_i({-3, 3, -3, 1}), "F beta'=cbrt(2)+1");
    const auto orig = unwrap(compose_fields(Fc, F2), "S07 compose(cbrt(2), sqrt(2))");
    const auto shifted = unwrap(compose_fields(Fcs, F2), "S07 compose(cbrt(2)+1, sqrt(2))");
    check(orig.target.degree() == 6 && shifted.target.degree() == 6,
          "S07 cbrt generator change keeps degree 6");
  }
  {
    // Strongest form: composing a field with an affine re-presentation
    // of itself (beta = 2*alpha + 1, (t-1)^2-2 = t^2-2t-1) has the
    // same degree as the field alone.
    const Field F2s = field_ok(poly_i({-1, -2, 1}), "F beta'=2*sqrt(2)+1");
    const auto comp = unwrap(compose_fields(F2, F2s), "S07 compose(sqrt(2), 2*sqrt(2)+1)");
    check(comp.target.degree() == 2, "S07 affine re-presentation degree 2");
    check_embedding(comp, F2s, comp.emb2, "S07 emb2 affine");
  }

  group("review examples");
  {
    const auto comp = unwrap(compose_fields(F2, F3), "review compose(sqrt(2), sqrt(3))");
    const Element a = unwrap(embed_first(comp, gen(F2)), "review embed sqrt(2)");
    const Element b = unwrap(embed_second(comp, gen(F3)), "review embed sqrt(3)");
    const Element sum = unwrap(add(a, b), "review sqrt(2)+sqrt(3)");
    check(unwrap(minpoly(sum), "review minpoly(sqrt(2)+sqrt(3))") == poly_i({1, 0, -10, 0, 1}),
          "review minpoly(sqrt(2)+sqrt(3)) == t^4-10t^2+1 (degree 4)");
    // 1/(sqrt(2)+sqrt(3)) = sqrt(3) - sqrt(2), checked by embed + div
    // and comparison of coefficients in the compositum.
    const Element inv_sum = unwrap(div(unwrap(one(comp.target), "review one"), sum),
                                  "review 1/(sqrt(2)+sqrt(3))");
    const Element diff = unwrap(sub(b, a), "review sqrt(3)-sqrt(2)");
    check(elem_eq(inv_sum, diff), "review 1/(sqrt(2)+sqrt(3)) == sqrt(3)-sqrt(2)");
    const Element inv2 = unwrap(inv(sum), "review inv(sqrt(2)+sqrt(3))");
    check(elem_eq(inv2, diff), "review inv(sqrt(2)+sqrt(3)) == sqrt(3)-sqrt(2)");
  }
  {
    const auto comp = unwrap(compose_fields(F2, F8), "review compose(sqrt(2), sqrt(8))");
    const Element prod = unwrap(mul(unwrap(embed_first(comp, gen(F2)), "review embed sqrt(2)"),
                                    unwrap(embed_second(comp, gen(F8)), "review embed sqrt(8)")),
                                "review sqrt(2)*sqrt(8)");
    expect_elem(prod, poly_i({4}), "review sqrt(2)*sqrt(8) == 4");
    check(unwrap(minpoly(prod), "review minpoly(sqrt(2)*sqrt(8))") == poly_i({-4, 1}),
          "review sqrt(2)*sqrt(8) has degree 1");
  }
  {
    // cbrt(2) + cbrt(4), via the compositum of Q(cbrt(2)) and Q(cbrt(4)).
    const auto comp = unwrap(compose_fields(Fc, F4), "review compose(cbrt(2), cbrt(4))");
    check_compositum(comp, Fc, F4, 3, "review cbrt(2),cbrt(4)");
    const Element sum = unwrap(add(unwrap(embed_first(comp, gen(Fc)), "review embed cbrt(2)"),
                                   unwrap(embed_second(comp, gen(F4)), "review embed cbrt(4)")),
                               "review cbrt(2)+cbrt(4)");
    check(unwrap(minpoly(sum), "review minpoly(cbrt(2)+cbrt(4))").size() == 4,
          "review cbrt(2)+cbrt(4) has degree 3");
    // The same element inside Q(cbrt(2)) alone is alpha + alpha^2.
    const Element alpha = gen(Fc);
    const Element sum_in = unwrap(add(alpha, unwrap(mul(alpha, alpha), "review alpha^2")),
                                  "review alpha+alpha^2");
    check(unwrap(minpoly(sum_in), "review minpoly(alpha+alpha^2)").size() == 4,
          "review alpha+alpha^2 has degree 3 in Q(cbrt(2))");
  }

  group("errors and budgets");
  {
    const auto bad1 = compose_fields(Field{}, F2);
    check(!bad1.ok && bad1.error.code == ErrorCode::InvalidPolynomial,
          "errors compose_fields(invalid, F2) InvalidPolynomial");
    const auto bad2 = compose_fields(F2, Field{});
    check(!bad2.ok && bad2.error.code == ErrorCode::InvalidPolynomial,
          "errors compose_fields(F2, invalid) InvalidPolynomial");
    Limits tight;
    tight.max_degree = 2;
    const auto over = compose_fields(F2, F3, tight);
    check(!over.ok && over.error.code == ErrorCode::BudgetExceeded,
          "errors compose(sqrt(2), sqrt(3)) with max_degree=2 BudgetExceeded");
    const auto comp = unwrap(compose_fields(F2, F3), "errors compose for embed checks");
    const auto mismatch = embed_first(comp, gen(F5));
    check(!mismatch.ok && mismatch.error.code == ErrorCode::DomainMismatch,
          "errors embed_first with wrong field DomainMismatch");
    const auto mismatch2 = embed_second(comp, gen(F2));
    check(!mismatch2.ok && mismatch2.error.code == ErrorCode::DomainMismatch,
          "errors embed_second with wrong field DomainMismatch");
    const Compositum empty;
    check(!primitive_element(empty).ok &&
              primitive_element(empty).error.code == ErrorCode::InvalidPolynomial,
          "errors primitive_element(empty) InvalidPolynomial");
    check(!compositum_minpoly(empty).ok &&
              compositum_minpoly(empty).error.code == ErrorCode::InvalidPolynomial,
          "errors compositum_minpoly(empty) InvalidPolynomial");
  }
  {
    // Two identical moduli: embeddings are ambiguous for the
    // dispatching embed, but embed_first/embed_second stay usable and
    // the compositum has degree 2.
    const auto comp = unwrap(compose_fields(F2, F2), "errors compose(F2, F2)");
    check(comp.target.degree() == 2, "errors compose(F2, F2) degree 2");
    check(!embed(comp, gen(F2)).ok && embed(comp, gen(F2)).error.code == ErrorCode::DomainMismatch,
          "errors embed ambiguous for identical moduli DomainMismatch");
    check(embed_first(comp, gen(F2)).ok && embed_second(comp, gen(F2)).ok,
          "errors embed_first/embed_second work for identical moduli");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_compositum", "algebraic", suite_algebraic_compositum);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
