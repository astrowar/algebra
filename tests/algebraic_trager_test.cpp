// algebraic_trager_test — Priority 4 (Trager-style complete
// factorisation over algebraic extensions). Oracles are EXACT
// coefficient vectors / statuses, computed by hand; production code
// contains no case tables. Standalone `main` so the file also compiles
// on its own (the supervisor wires the CMake target).
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <algorithm>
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
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message
                       << "\n";
  return r.value;
}
Field field_ok(const QPoly& m, const std::string& id) {
  const auto r = make_field(m);
  check(r.ok, id + ": make_field succeeds");
  return r.value;
}
Element elem(const Field& f, const QPoly& coeffs) {
  return unwrap(from_coefficients(f, coeffs), "from_coefficients");
}
Element rat(const Field& f, const Rational& r) { return unwrap(from_rational(f, r), "from_rational"); }

// Build a KPoly whose coefficients are given by their theta-coefficient
// vectors (ascending QPolys).
KPoly KP(const Field& f, std::initializer_list<QPoly> cs) {
  KPoly p;
  for (const QPoly& c : cs) p.push_back(elem(f, c));
  while (!p.empty() && p.back().is_zero()) p.pop_back();
  return p;
}
bool elem_eq(const Element& a, const Element& b) {
  return a.field().modulus() == b.field().modulus() && a.coefficients() == b.coefficients();
}
bool kpoly_eq(const KPoly& a, const KPoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!elem_eq(a[i], b[i])) return false;
  return true;
}
void expect_qpoly(const alg::Result<QPoly>& r, const QPoly& expected, const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value == expected, id + ": coefficients match");
  if (r.ok && r.value != expected)
    std::cout << "  got size " << r.value.size() << " expected " << expected.size() << "\n";
}

// ---- test-local KPoly arithmetic (verification only, via public API) ----
KPoly t_mul(const KPoly& a, const KPoly& b) {
  if (a.empty() || b.empty()) return {};
  const Field& f = a[0].field();
  KPoly out(a.size() + b.size() - 1, unwrap(zero(f), "t_mul zero"));
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = unwrap(add(out[i + j], unwrap(mul(a[i], b[j]), "t_mul mul")), "t_mul add");
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
KPoly t_pow(KPoly base, std::uint32_t e) {
  if (base.empty()) return {};
  KPoly result{unwrap(one(base[0].field()), "t_pow one")};
  for (std::uint32_t i = 0; i < e; ++i) result = t_mul(result, base);
  return result;
}
bool has_factor(const Factorization& fac, const KPoly& expected_poly, std::uint32_t mult,
                bool proven) {
  for (const Factor& f : fac.factors)
    if (f.multiplicity == mult && f.proven_irreducible == proven && kpoly_eq(f.poly, expected_poly))
      return true;
  return false;
}
void expect_reconstruction(const Factorization& fac, const KPoly& input, const std::string& id) {
  KPoly recon{fac.unit};
  for (const Factor& f : fac.factors) recon = t_mul(recon, t_pow(f.poly, f.multiplicity));
  check(kpoly_eq(recon, input), id + ": reconstruction unit * prod(factor^mult) == input");
}
int suite_algebraic_trager() {
  const Field K2 = field_ok(poly_i({-2, 0, 1}), "K=Q(sqrt(2))");
  const Field K4 = field_ok(poly_i({-2, 0, 0, 0, 1}), "K=Q(2^(1/4))");
  const Field KI = field_ok(poly_i({1, 0, 1}), "K=Q(i)");
  const Field K3 = field_ok(poly_i({-2, 0, 0, 1}), "K=Q(cbrt(2))");
  const Field Q = field_ok(poly_i({-1, 1}), "Q as t-1 field");

  group("trager_norm");
  {  // N(x^2-2) over Q(sqrt(2)): coefficients are in Q, so N = (x^2-2)^2.
    expect_qpoly(trager_norm(KP(K2, {poly_i({-2}), poly_i({0}), poly_i({1})})),
                 poly_i({4, 0, -4, 0, 1}), "norm(x^2-2 over Q(sqrt2)) == (x^2-2)^2");
  }
  {  // N(x+theta) = (x+sqrt2)(x-sqrt2) = x^2-2.
    expect_qpoly(trager_norm(KP(K2, {poly_i({0, 1}), poly_i({1})})),
                 poly_i({-2, 0, 1}), "norm(x+theta over Q(sqrt2)) == x^2-2");
  }
  {  // N(x^2+theta) = (x^2+sqrt2)(x^2-sqrt2) = x^4-2.
    expect_qpoly(trager_norm(KP(K2, {poly_i({0, 1}), poly_i({0}), poly_i({1})})),
                 poly_i({-2, 0, 0, 0, 1}), "norm(x^2+theta over Q(sqrt2)) == x^4-2");
  }
  {  // N(x^4-2) over Q(2^(1/4)) = (x^4-2)^4 (degree 16).
    expect_qpoly(trager_norm(KP(K4, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})})),
                 poly_i({16, 0, 0, 0, -32, 0, 0, 0, 24, 0, 0, 0, -8, 0, 0, 0, 1}),
                 "norm(x^4-2 over Q(2^(1/4))) == (x^4-2)^4");
  }
  {  // N(x+theta) over Q(i) = x^2+1.
    expect_qpoly(trager_norm(KP(KI, {poly_i({0, 1}), poly_i({1})})),
                 poly_i({1, 0, 1}), "norm(x+i over Q(i)) == x^2+1");
  }
  {  // Constant element 3 over a degree-2 field: N(3) = 3^2 = 9.
    expect_qpoly(trager_norm(KP(K2, {poly_i({3})})), poly_i({9}), "norm(3 over Q(sqrt2)) == 9");
  }
  {  // Zero is rejected, not silently normed.
    const auto bad = trager_norm(KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "trager_norm(0) InvalidPolynomial");
    const auto bad_field = trager_norm(KP(Q, {poly_i({-2}), poly_i({0}), poly_i({1})}));
    check(bad_field.ok && bad_field.value == poly_i({-2, 0, 1}),
          "trager_norm over Q field (degree 1) == input");
  }

  group("factor_trager linear / multiplicities");
  {
    const KPoly x2m2 = KP(K2, {poly_i({-2}), poly_i({0}), poly_i({1})});
    const KPoly X_a = KP(K2, {poly_i({0, -1}), poly_i({1})});  // x - sqrt2
    const KPoly X_pa = KP(K2, {poly_i({0, 1}), poly_i({1})});  // x + sqrt2
    const auto fac = unwrap(factor_trager(x2m2), "factor_trager(x^2-2)");
    check(fac.status == FactorStatus::Complete, "x^2-2 over Q(sqrt2) Complete");
    check(elem_eq(fac.unit, rat(K2, R(1))), "x^2-2 unit 1");
    check(fac.factors.size() == 2 && has_factor(fac, X_a, 1, true) && has_factor(fac, X_pa, 1, true),
          "x^2-2 == (x-sqrt2)(x+sqrt2), both proven");
    expect_reconstruction(fac, x2m2, "x^2-2");
    // Same input through the old partial factor() is Complete too (linears),
    // but the Trager path must not depend on it; the norm checks above pin
    // the independent computation.
    const auto sq = factor_trager(t_pow(x2m2, 2));
    check(sq.ok && sq.value.status == FactorStatus::Complete && sq.value.factors.size() == 2 &&
              has_factor(sq.value, X_a, 2, true) && has_factor(sq.value, X_pa, 2, true),
          "(x^2-2)^2 == (x-sqrt2)^2 (x+sqrt2)^2, multiplicities 2");
    if (sq.ok) expect_reconstruction(sq.value, t_pow(x2m2, 2), "(x^2-2)^2");
    const auto constant = unwrap(factor_trager(KP(K2, {poly_i({5})})), "factor_trager(5)");
    check(constant.status == FactorStatus::Complete && constant.factors.empty() &&
              elem_eq(constant.unit, rat(K2, R(5))),
          "factor_trager(constant) Complete, unit only");
    const auto bad = factor_trager(KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "factor_trager(0) InvalidPolynomial");
  }

  group("factor_trager quadratics proven irreducible");
  {  // x^2-3 has no root in Q(sqrt(2)): degree 2, exhaustive root search
     // proves irreducibility (the old factor() returned Partial here).
    const KPoly input = KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^2-3 over Q(sqrt2))");
    check(fac.status == FactorStatus::Complete, "x^2-3 over Q(sqrt2) Complete (proven irreducible)");
    check(fac.factors.size() == 1 && fac.factors[0].proven_irreducible &&
              kpoly_eq(fac.factors[0].poly, input),
          "x^2-3 single proven irreducible factor");
    expect_reconstruction(fac, input, "x^2-3");
  }

  group("factor_trager x^4-2 over Q(sqrt(2))");
  {  // (x^2-sqrt2)(x^2+sqrt2); quadratics proven by absence of a root.
    const KPoly input = KP(K2, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly qm = KP(K2, {poly_i({0, -1}), poly_i({0}), poly_i({1})});  // x^2 - sqrt2
    const KPoly qp = KP(K2, {poly_i({0, 1}), poly_i({0}), poly_i({1})});   // x^2 + sqrt2
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^4-2 over Q(sqrt2))");
    check(fac.status == FactorStatus::Complete, "x^4-2 over Q(sqrt2) Complete");
    check(fac.factors.size() == 2 && has_factor(fac, qm, 1, true) && has_factor(fac, qp, 1, true),
          "x^4-2 == (x^2-sqrt2)(x^2+sqrt2), both proven");
    expect_reconstruction(fac, input, "x^4-2 over Q(sqrt2)");
  }

  group("factor_trager x^4-2 over Q(2^(1/4))");
  {  // (x-theta)(x+theta)(x^2+theta^2), theta = 2^(1/4).
    const KPoly input = KP(K4, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly Xm = KP(K4, {poly_i({0, -1}), poly_i({1})});  // x - theta
    const KPoly Xp = KP(K4, {poly_i({0, 1}), poly_i({1})});   // x + theta
    const KPoly quad = KP(K4, {poly_i({0, 0, 1}), poly_i({0}), poly_i({1})});  // x^2 + theta^2
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^4-2 over Q(2^(1/4)))");
    check(fac.status == FactorStatus::Complete, "x^4-2 over Q(2^(1/4)) Complete");
    check(fac.factors.size() == 3 && has_factor(fac, Xm, 1, true) && has_factor(fac, Xp, 1, true) &&
              has_factor(fac, quad, 1, true),
          "x^4-2 == (x-theta)(x+theta)(x^2+theta^2), all proven");
    expect_reconstruction(fac, input, "x^4-2 over Q(2^(1/4))");
  }

  group("factor_trager x^4+1 over Q(i)");
  {  // (x^2+i)(x^2-i)
    const KPoly input = KP(KI, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly qp = KP(KI, {poly_i({0, 1}), poly_i({0}), poly_i({1})});   // x^2 + i
    const KPoly qm = KP(KI, {poly_i({0, -1}), poly_i({0}), poly_i({1})});  // x^2 - i
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^4+1 over Q(i))");
    check(fac.status == FactorStatus::Complete, "x^4+1 over Q(i) Complete");
    check(fac.factors.size() == 2 && has_factor(fac, qp, 1, true) && has_factor(fac, qm, 1, true),
          "x^4+1 == (x^2+i)(x^2-i), both proven");
    expect_reconstruction(fac, input, "x^4+1 over Q(i)");
  }

  group("factor_trager x^3-2 over Q(cbrt(2))");
  {  // (x-theta)(x^2+theta*x+theta^2)   [theta^3 = 2]
    const KPoly input = KP(K3, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly lin = KP(K3, {poly_i({0, -1}), poly_i({1})});                 // x - theta
    const KPoly quad = KP(K3, {poly_i({0, 0, 1}), poly_i({0, 1}), poly_i({1})});  // x^2 + theta x + theta^2
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^3-2 over Q(cbrt2))");
    check(fac.status == FactorStatus::Complete, "x^3-2 over Q(cbrt2) Complete");
    check(fac.factors.size() == 2 && has_factor(fac, lin, 1, true) && has_factor(fac, quad, 1, true),
          "x^3-2 == (x-theta)(x^2+theta x+theta^2), both proven");
    expect_reconstruction(fac, input, "x^3-2 over Q(cbrt2)");
  }

  group("factor_trager x^4+1 over Q(sqrt(2)) (extra, quadratics)");
  {  // (x^2+sqrt2 x+1)(x^2-sqrt2 x+1)
    const KPoly input = KP(K2, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly qp = KP(K2, {poly_i({1}), poly_i({0, 1}), poly_i({1})});
    const KPoly qm = KP(K2, {poly_i({1}), poly_i({0, -1}), poly_i({1})});
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^4+1 over Q(sqrt2))");
    check(fac.status == FactorStatus::Complete, "x^4+1 over Q(sqrt2) Complete");
    check(fac.factors.size() == 2 && has_factor(fac, qp, 1, true) && has_factor(fac, qm, 1, true),
          "x^4+1 == (x^2+sqrt2 x+1)(x^2-sqrt2 x+1), both proven");
    expect_reconstruction(fac, input, "x^4+1 over Q(sqrt2)");
  }

  group("factor_trager Partial honesty");
  {  // x^4-2 over Q (degree-1 field): irreducible over Q, but a degree-4
     // component with no split must stay an unproven residual, never
     // claimed Complete. Reconstruction must still hold exactly.
    const KPoly input = KP(Q, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor_trager(input), "factor_trager(x^4-2 over Q)");
    check(fac.status == FactorStatus::Partial, "x^4-2 over Q is Partial, not Complete");
    check(fac.factors.size() == 1 && !fac.factors[0].proven_irreducible &&
              fac.factors[0].multiplicity == 1 && kpoly_eq(fac.factors[0].poly, input),
          "x^4-2 over Q: single unproven residual");
    expect_reconstruction(fac, input, "x^4-2 over Q");
    // x^2-2 over Q: no root in Q, degree 2 root search proves it, so this
    // one IS Complete with a proven irreducible quadratic factor.
    const KPoly quad_input = KP(Q, {poly_i({-2}), poly_i({0}), poly_i({1})});
    const auto qfac = unwrap(factor_trager(quad_input), "factor_trager(x^2-2 over Q)");
    check(qfac.status == FactorStatus::Complete && qfac.factors.size() == 1 &&
              qfac.factors[0].proven_irreducible && kpoly_eq(qfac.factors[0].poly, quad_input),
          "x^2-2 over Q Complete with proven irreducible quadratic");
    expect_reconstruction(qfac, quad_input, "x^2-2 over Q");
  }

  group("factor_trager splitting field x^3-2 over Q(cbrt(2), zeta_3)");
  {  // Compositum of Q(cbrt(2)) with Q(zeta_3) = Q[t]/(t^2+t+1), built
     // with the compositum API (algebraic_compositum.cpp, wired by the
     // supervisor into the library; this test links it manually when
     // run standalone). The three roots are theta, theta*zeta and
     // theta*zeta^2, obtained here through embed_first/embed_second and
     // exact Element arithmetic -- no hardcoded coefficient vectors.
    const Field Kz = field_ok(poly_i({1, 1, 1}), "K=Q(zeta_3)");
    const auto comp = compose_fields(K3, Kz);
    check(comp.ok, "compose_fields(Q(cbrt2), Q(zeta_3)) succeeds");
    if (!comp.ok) {
      std::cout << "  error " << static_cast<int>(comp.error.code) << ": " << comp.error.message
                << "\n";
    } else {
      check(comp.value.target.degree() == 6, "splitting field has degree 6");
      const Field& T = comp.value.target;
      const KPoly input = KP(T, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({1})});
      const auto fac = unwrap(factor_trager(input), "factor_trager(x^3-2 over splitting field)");
      check(fac.status == FactorStatus::Complete, "x^3-2 over splitting field Complete");
      check(fac.factors.size() == 3, "x^3-2 over splitting field has three factors");
      bool all_linear_proven = fac.factors.size() == 3;
      for (const Factor& f : fac.factors)
        all_linear_proven = all_linear_proven && f.proven_irreducible && f.poly.size() == 2;
      check(all_linear_proven, "all three factors are proven linear");
      expect_reconstruction(fac, input, "x^3-2 over splitting field");
      const Element theta = unwrap(generator(K3), "generator(Q(cbrt2))");
      const Element zeta = unwrap(generator(Kz), "generator(Q(zeta_3))");
      const Element emb_theta = unwrap(embed_first(comp.value, theta), "embed_first(cbrt2)");
      const Element emb_zeta = unwrap(embed_second(comp.value, zeta), "embed_second(zeta_3)");
      const Element one_T = unwrap(one(T), "one(splitting field)");
      const auto mk_linear = [&](const Element& root) {
        return KPoly{unwrap(neg(root), "neg(root)"), one_T};
      };
      check(has_factor(fac, mk_linear(emb_theta), 1, true), "factor (x - theta)");
      check(has_factor(fac, mk_linear(unwrap(mul(emb_theta, emb_zeta), "theta*zeta")), 1, true),
            "factor (x - theta*zeta)");
      const Element zeta2 = unwrap(pow(emb_zeta, 2), "zeta^2");
      check(has_factor(fac, mk_linear(unwrap(mul(emb_theta, zeta2), "theta*zeta^2")), 1, true),
            "factor (x - theta*zeta^2)");
    }
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_trager", "algebraic", suite_algebraic_trager);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
