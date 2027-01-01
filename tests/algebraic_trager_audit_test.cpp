// algebraic_trager_audit_test — adversarial audit of the Trager
// implementation in src/algebra/algebraic_trager.cpp (branch v2,
// baseline 014ade84). Standalone `main` like algebraic_kpoly_test.cpp.
//
// What is being audited (not re-implemented):
//   * trager_norm: Bareiss Sylvester norm over Q.
//   * factor_trager: square-free decomposition, Q-factor extraction
//     of the norm via gcd, a shift x -> x + theta when the unshifted
//     norm does not split, root search for degree 2/3, and `Complete`
//     only with proven irreducibles + exact reconstruction.
//
// KEY FINDING this file pins down: a shift by theta does NOT in
// general make the norm squarefree (e.g. N(x^2+2*theta*x) =
// x^2*(x^2-8), gcd(N,N') = x; same phenomenon for x^4-4 and
// x^2-4*x+2). The implementation survives because
// distinct_irreducible_factors_q takes the square-free part of the
// norm before gcd extraction, and the degree 2/3 root search is a
// fallback. The shift DOES achieve a proper gcd split where the
// unshifted norm is Q-irreducible (x^4+1: shifted norm squarefree
// and splits; x^2-3: shifted norm squarefree but still Q-irreducible,
// so the degree-2 proof does the work). Shift-back (x -> x - theta
// on the extracted factors) is exercised end-to-end by the exact
// factor expectations for x^4+1 / x^2-4*x+2.
//
// All oracles are exact coefficient vectors computed by hand / by an
// independent conjugate-product (SymPy) norm, never by the code
// under test. No CMakeLists.txt change: compile manually, e.g.
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_trager_audit_test.cpp \
//       src/algebra/algebraic_trager.cpp -Lbuild-v2 -lsymmath -o /tmp/trager_audit
//   timeout 30 /tmp/trager_audit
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
Element gen(const Field& f) { return unwrap(generator(f), "generator"); }

// KPoly from per-coefficient theta-coefficient vectors (ascending).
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
bool is_one_elem(const Element& e) { return e.coefficients() == QPoly{Rational{1}}; }
bool is_monic(const KPoly& p) { return !p.empty() && is_one_elem(p.back()); }

// ---- test-local KPoly arithmetic (verification only, public API) ----
KPoly t_add(const KPoly& a, const KPoly& b) {
  KPoly out(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (i < a.size() && i < b.size())
      out[i] = unwrap(add(a[i], b[i]), "t_add");
    else if (i < a.size())
      out[i] = a[i];
    else
      out[i] = b[i];
  }
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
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
KPoly t_scale(const KPoly& a, const Element& scalar) {
  KPoly out = a;
  for (Element& c : out) c = unwrap(mul(c, scalar), "t_scale");
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
// f(x + c) by power expansion sum coeff_i * (x+c)^i (test-local only).
KPoly t_shift(const KPoly& f, const Element& c) {
  if (f.empty()) return {};
  const Element one_elem = unwrap(one(c.field()), "t_shift one");
  const KPoly lin{c, one_elem};
  KPoly result;
  KPoly power{one_elem};
  for (const Element& coeff : f) {
    result = t_add(result, t_scale(power, coeff));
    power = t_mul(power, lin);
  }
  return result;
}

// ---- QPoly helpers (norms are Q-polynomials; lift over the Q field) ----
KPoly q_to_kpoly_Q(const Field& Q, const QPoly& q) {
  KPoly p;
  for (const Rational& c : q) p.push_back(rat(Q, c));
  while (!p.empty() && p.back().is_zero()) p.pop_back();
  return p;
}
QPoly q_deriv(const QPoly& q) {
  if (q.size() <= 1) return {};
  QPoly out(q.size() - 1);
  for (std::size_t i = 1; i < q.size(); ++i)
    out[i - 1] = Rational(q[i].numerator() * Integer{static_cast<long long>(i)}, q[i].denominator());
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
void expect_norm(const KPoly& input, const QPoly& expected, const std::string& id) {
  const auto r = trager_norm(input);
  check(r.ok, id + ": trager_norm [ok]");
  if (r.ok) check(r.value == expected, id + ": norm coefficients match");
  if (r.ok && r.value != expected)
    std::cout << "  norm size got " << r.value.size() << " expected " << expected.size() << "\n";
}
// gcd(N, N') over the Q field: degree 0 (== 1) iff N is squarefree.
void expect_norm_gcd(const Field& Q, const QPoly& norm, const QPoly& expected_gcd,
                     const std::string& id) {
  const auto g = gcd(q_to_kpoly_Q(Q, norm), q_to_kpoly_Q(Q, q_deriv(norm)));
  check(g.ok, id + ": gcd(N,N') [ok]");
  if (g.ok) check(kpoly_eq(g.value, q_to_kpoly_Q(Q, expected_gcd)), id + ": gcd(N,N') matches");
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
// Certification for a Complete result: status, proven flags, monic
// factors, positive multiplicities, degree accounting, unit == the
// input's leading coefficient, and exact reconstruction.
void expect_complete_cert(const Factorization& fac, const KPoly& input, const std::string& id) {
  check(!input.empty(), id + ": certification input non-empty");
  check(fac.status == FactorStatus::Complete, id + ": status Complete");
  if (!input.empty()) check(elem_eq(fac.unit, input.back()), id + ": unit == leading coefficient");
  bool all_proven = true, all_monic = true, all_mult_positive = true;
  std::uint32_t degree_sum = 0;
  for (const Factor& f : fac.factors) {
    all_proven = all_proven && f.proven_irreducible;
    all_monic = all_monic && is_monic(f.poly);
    all_mult_positive = all_mult_positive && f.multiplicity >= 1;
    degree_sum += static_cast<std::uint32_t>(f.poly.empty() ? 0 : f.poly.size() - 1) * f.multiplicity;
  }
  check(all_proven, id + ": every factor proven_irreducible");
  check(all_monic, id + ": every factor monic");
  check(all_mult_positive, id + ": every multiplicity >= 1");
  if (!input.empty())
    check(degree_sum == static_cast<std::uint32_t>(input.size() - 1),
          id + ": sum(deg(f)*mult) == deg(input)");
  expect_reconstruction(fac, input, id);
}
void expect_complete_with(const KPoly& input,
                          const std::vector<std::pair<KPoly, std::uint32_t>>& expected,
                          const std::string& id) {
  const auto fac = unwrap(factor_trager(input), id + ": factor_trager");
  check(fac.factors.size() == expected.size(), id + ": factor count");
  for (const auto& [poly, mult] : expected)
    check(has_factor(fac, poly, mult, true), id + ": has proven factor (mult " + std::to_string(mult) + ")");
  expect_complete_cert(fac, input, id);
}

int suite_algebraic_trager_audit() {
  const Field K2 = field_ok(poly_i({-2, 0, 1}), "K=Q(sqrt(2))");
  const Field Q = field_ok(poly_i({-1, 1}), "Q as t-1 field");
  const Element a = gen(K2);  // alpha = sqrt(2)
  const Element neg_a = unwrap(neg(a), "neg(alpha)");

  const KPoly X_a = KP(K2, {poly_i({0, -1}), poly_i({1})});   // x - alpha
  const KPoly X_pa = KP(K2, {poly_i({0, 1}), poly_i({1})});    // x + alpha
  const KPoly x2m2 = KP(K2, {poly_i({-2}), poly_i({0}), poly_i({1})});  // x^2 - 2

  group("audit 0: shift round-trip (test-local shift-back)");
  // Explicit shifted forms pin the direction of the shift: f(x+alpha).
  check(kpoly_eq(t_shift(KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})}), a),
                 KP(K2, {poly_i({-1}), poly_i({0, 2}), poly_i({1})})),  // x^2+2a x-1
        "shift(x^2-3, +alpha) == x^2+2a x-1");
  check(kpoly_eq(t_shift(KP(K2, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})}), a),
                 KP(K2, {poly_i({5}), poly_i({0, 8}), poly_i({12}), poly_i({0, 4}), poly_i({1})})),  // (x+a)^4+1 (x-term 4a^3=8a)
        "shift(x^4+1, +alpha) == (x+a)^4+1");
  // Shift-back is the exact inverse: shifting by -alpha restores f.
  for (const KPoly& f :
       {KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})}),
        KP(K2, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})}),
        KP(K2, {poly_i({2}), poly_i({-4}), poly_i({1})})}) {
    check(kpoly_eq(t_shift(t_shift(f, a), neg_a), f), "shift(+alpha) then shift(-alpha) == identity");
  }

  group("audit 1: x^2-3 irreducible (unshifted norm not squarefree)");
  {
    const KPoly input = KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})});
    // N = (x^2-3)^2, gcd(N,N') = x^2-3: the unshifted norm is NOT
    // squarefree, so Trager's classical precondition fails here.
    expect_norm(input, poly_i({9, 0, -6, 0, 1}), "N(x^2-3) == (x^2-3)^2");
    expect_norm_gcd(Q, poly_i({9, 0, -6, 0, 1}), poly_i({-3, 0, 1}), "N(x^2-3) gcd(N,N')");
    // The theta-shifted norm IS squarefree in this instance, but it
    // is still Q-irreducible (x^4-10x^2+1), so the split must come
    // from the degree-2 proof, not from norm gcd extraction.
    expect_norm(t_shift(input, a), poly_i({1, 0, -10, 0, 1}), "N(shift(x^2-3)) == x^4-10x^2+1");
    expect_norm_gcd(Q, poly_i({1, 0, -10, 0, 1}), poly_i({1}), "N(shift(x^2-3)) squarefree");
    expect_complete_with(input, {{input, 1}}, "x^2-3");
  }

  group("audit 2: x^2-2 == (x-alpha)(x+alpha)");
  {
    expect_norm(x2m2, poly_i({4, 0, -4, 0, 1}), "N(x^2-2) == (x^2-2)^2");
    // Shift by theta does NOT make this norm squarefree either:
    // N(x^2+2a x) = x^2(x^2-8), gcd(N,N') = x. The square-free part
    // (x and x^2-8) is what splits it.
    expect_norm(t_shift(x2m2, a), poly_i({0, 0, -8, 0, 1}), "N(shift(x^2-2)) == x^2(x^2-8)");
    expect_norm_gcd(Q, poly_i({0, 0, -8, 0, 1}), poly_i({0, 1}), "N(shift(x^2-2)) gcd(N,N') == x");
    expect_complete_with(x2m2, {{X_a, 1}, {X_pa, 1}}, "x^2-2");
  }

  group("audit 3: x^4-4 == (x-alpha)(x+alpha)(x^2+2)");
  {
    const KPoly input = KP(K2, {poly_i({-4}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly quad = KP(K2, {poly_i({2}), poly_i({0}), poly_i({1})});  // x^2+2
    expect_norm(input, poly_i({16, 0, 0, 0, -8, 0, 0, 0, 1}), "N(x^4-4) == (x^4-4)^2");
    expect_norm(t_shift(input, a), poly_i({0, 0, -128, 0, 16, 0, -8, 0, 1}),
                "N(shift(x^4-4)) == x^8-8x^6+16x^4-128x^2");
    expect_norm_gcd(Q, poly_i({0, 0, -128, 0, 16, 0, -8, 0, 1}), poly_i({0, 1}),
                    "N(shift(x^4-4)) gcd(N,N') == x (not squarefree)");
    // The quadratic must be proven irreducible, not merely returned.
    expect_complete_with(input, {{X_a, 1}, {X_pa, 1}, {quad, 1}}, "x^4-4");
  }

  group("audit 4: (x-alpha)^5, single linear factor multiplicity 5");
  {
    const KPoly input = t_pow(X_a, 5);
    expect_complete_with(input, {{X_a, 5}}, "(x-alpha)^5");
  }

  group("audit 5: (x^2-3)^4, single quadratic factor multiplicity 4");
  {
    const KPoly input = t_pow(KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})}), 4);
    expect_complete_with(input, {{KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})}), 4}},
                         "(x^2-3)^4");
  }

  group("audit 6: (x-alpha)^3 (x+alpha)^2, multiplicities 3 and 2");
  {
    const KPoly input = t_mul(t_pow(X_a, 3), t_pow(X_pa, 2));
    expect_complete_with(input, {{X_a, 3}, {X_pa, 2}}, "(x-alpha)^3 (x+alpha)^2");
  }

  group("audit 7: leading coefficient preserved in unit");
  {
    const KPoly input = t_mul(KP(K2, {poly_i({3})}), x2m2);  // 3*(x^2-2)
    const auto fac = unwrap(factor_trager(input), "3*(x-alpha)(x+alpha)");
    check(elem_eq(fac.unit, rat(K2, R(3))), "3*(x^2-2) unit == 3");
    check(fac.factors.size() == 2 && has_factor(fac, X_a, 1, true) && has_factor(fac, X_pa, 1, true),
          "3*(x^2-2) factors (x-alpha),(x+alpha) proven");
    expect_complete_cert(fac, input, "3*(x-alpha)(x+alpha)");
    // Non-rational unit: alpha*(x-alpha) = -2 + alpha*x.
    const KPoly input_a = KP(K2, {poly_i({-2}), poly_i({0, 1})});
    expect_complete_with(input_a, {{X_a, 1}}, "alpha*(x-alpha)");
    const auto fac_a = unwrap(factor_trager(input_a), "alpha*(x-alpha) unit");
    check(elem_eq(fac_a.unit, a), "alpha*(x-alpha) unit == alpha");
    // Non-monic quadratic: 2*(x^2-3).
    const KPoly input_2 = KP(K2, {poly_i({-6}), poly_i({0}), poly_i({2})});
    expect_complete_with(input_2, {{KP(K2, {poly_i({-3}), poly_i({0}), poly_i({1})}), 1}}, "2*(x^2-3)");
  }

  group("audit 8: x^2-4x+2 == (x-2-alpha)(x-2+alpha)");
  {
    const KPoly input = KP(K2, {poly_i({2}), poly_i({-4}), poly_i({1})});
    const KPoly xm = KP(K2, {poly_i({-2, -1}), poly_i({1})});  // x-2-alpha
    const KPoly xp = KP(K2, {poly_i({-2, 1}), poly_i({1})});    // x-2+alpha
    // Shifted norm is again non-squarefree: (x-2)^2*(x^2-4x-4).
    expect_norm(t_shift(input, a), poly_i({-16, 0, 16, -8, 1}), "N(shift(x^2-4x+2))");
    expect_norm_gcd(Q, poly_i({-16, 0, 16, -8, 1}), poly_i({-2, 1}),
                    "N(shift(x^2-4x+2)) gcd(N,N') == x-2");
    expect_complete_with(input, {{xm, 1}, {xp, 1}}, "x^2-4x+2");
  }

  group("audit 9: x^4+1 == (x^2+alpha*x+1)(x^2-alpha*x+1)");
  {
    const KPoly input = KP(K2, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly qp = KP(K2, {poly_i({1}), poly_i({0, 1}), poly_i({1})});    // x^2+alpha x+1
    const KPoly qm = KP(K2, {poly_i({1}), poly_i({0, -1}), poly_i({1})});   // x^2-alpha x+1
    // Unshifted norm is (x^4+1)^2 with irreducible square-free part,
    // so no unshifted gcd split exists; the shifted norm is
    // squarefree (x^8-8x^6+26x^4-8x^2+25 = (x^4+1)(x^4-8x^2+25)) and splits, and the
    // shift-back must be exact for the expectations below to hold.
    expect_norm(input, poly_i({1, 0, 0, 0, 2, 0, 0, 0, 1}), "N(x^4+1) == (x^4+1)^2");
    expect_norm(t_shift(input, a), poly_i({25, 0, -8, 0, 26, 0, -8, 0, 1}), "N(shift(x^4+1))");
    expect_norm_gcd(Q, poly_i({25, 0, -8, 0, 26, 0, -8, 0, 1}), poly_i({1}),
                    "N(shift(x^4+1)) squarefree");
    expect_complete_with(input, {{qp, 1}, {qm, 1}}, "x^4+1");
  }

  group("audit 10: zero polynomial is an honest error; 7/3 is a unit");
  {
    const auto bad = factor_trager(KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "factor_trager(0) InvalidPolynomial");
    const auto bad_norm = trager_norm(KPoly{});
    check(!bad_norm.ok && bad_norm.error.code == ErrorCode::InvalidPolynomial,
          "trager_norm(0) InvalidPolynomial");
    const auto bad_zero_elem = factor_trager(KPoly{unwrap(zero(K2), "zero(K2)")});
    check(!bad_zero_elem.ok && bad_zero_elem.error.code == ErrorCode::InvalidPolynomial,
          "factor_trager(zero element) InvalidPolynomial");
    // Mixed-field coefficients are refused, never coerced.
    const Field K3 = field_ok(poly_i({-3, 0, 1}), "Q(sqrt(3))");
    KPoly mixed{a, elem(K3, poly_i({1}))};
    const auto bad_mixed = factor_trager(mixed);
    check(!bad_mixed.ok && bad_mixed.error.code == ErrorCode::DomainMismatch,
          "factor_trager(mixed fields) DomainMismatch");
    const KPoly constant{rat(K2, R(7, 3))};
    const auto fac = unwrap(factor_trager(constant), "factor_trager(7/3)");
    check(fac.status == FactorStatus::Complete && fac.factors.empty() &&
              elem_eq(fac.unit, rat(K2, R(7, 3))),
          "7/3 Complete, unit only, no non-constant factors");
    expect_norm(constant, QPoly{R(49, 9)}, "N(7/3) == 49/9");
  }

  group("audit 11: Partial honesty (negative certification)");
  {
    // x^4+2 over Q(sqrt(2)): no norm split, no root, degree 4, so
    // irreducibility cannot be proved by the algorithm's means.
    // It must be Partial with an unproven residual, never Complete.
    const KPoly x4p2 = KP(K2, {poly_i({2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor_trager(x4p2), "factor_trager(x^4+2)");
    check(fac.status == FactorStatus::Partial, "x^4+2 over Q(sqrt(2)) Partial, not Complete");
    check(fac.factors.size() == 1 && !fac.factors[0].proven_irreducible &&
              fac.factors[0].multiplicity == 1 && kpoly_eq(fac.factors[0].poly, x4p2),
          "x^4+2 single unproven residual");
    check(elem_eq(fac.unit, rat(K2, R(1))), "x^4+2 unit 1");
    expect_reconstruction(fac, x4p2, "x^4+2 (Partial reconstruction still exact)");
    // Same shape over the degree-1 field Q (no shift branch at all).
    const KPoly x4m2_q = KP(Q, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto qfac = unwrap(factor_trager(x4m2_q), "factor_trager(x^4-2 over Q)");
    check(qfac.status == FactorStatus::Partial && qfac.factors.size() == 1 &&
              !qfac.factors[0].proven_irreducible && kpoly_eq(qfac.factors[0].poly, x4m2_q),
          "x^4-2 over Q Partial, single unproven residual");
    expect_reconstruction(qfac, x4m2_q, "x^4-2 over Q");
    // Degree 5, same honesty requirement: no proof, Partial only.
    const KPoly x5m2 = KP(K2, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto x5fac = unwrap(factor_trager(x5m2), "factor_trager(x^5-2)");
    check(x5fac.status == FactorStatus::Partial && x5fac.factors.size() == 1 &&
              !x5fac.factors[0].proven_irreducible && kpoly_eq(x5fac.factors[0].poly, x5m2),
          "x^5-2 Partial, single unproven residual");
    expect_reconstruction(x5fac, x5m2, "x^5-2");
    // A Partial may contain a proven LINEAR factor (degree 1 is
    // irreducible by definition), but the unproved residual must
    // carry proven_irreducible == false and the status must stay
    // Partial. No factor may claim proof it does not have.
    const KPoly mixed_input = t_mul(X_a, x4p2);
    const auto mfac = unwrap(factor_trager(mixed_input), "factor_trager((x-alpha)(x^4+2))");
    check(mfac.status == FactorStatus::Partial, "(x-alpha)(x^4+2) Partial");
    check(mfac.factors.size() == 2 && has_factor(mfac, X_a, 1, true) &&
              has_factor(mfac, x4p2, 1, false),
          "(x-alpha)(x^4+2): proven linear + unproven quartic residual");
    bool any_unproven = false;
    for (const Factor& f : mfac.factors) any_unproven = any_unproven || !f.proven_irreducible;
    check(any_unproven, "Partial contains an unproven factor (Complete would be a lie)");
    expect_reconstruction(mfac, mixed_input, "(x-alpha)(x^4+2)");
  }

  group("audit 12: extra degree-3 proof path");
  {
    // x^3-2 over Q(sqrt(2)): no root in K; degree 3, so absence of
    // a root proves irreducibility. Must be Complete, proven.
    const KPoly input = KP(K2, {poly_i({-2}), poly_i({0}), poly_i({0}), poly_i({1})});
    expect_complete_with(input, {{input, 1}}, "x^3-2 over Q(sqrt(2))");
    // Degree-3 component that DOES split: (x-alpha)(x^2+2).
    const KPoly split = t_mul(X_a, KP(K2, {poly_i({2}), poly_i({0}), poly_i({1})})) ;
    expect_complete_with(split, {{X_a, 1}, {KP(K2, {poly_i({2}), poly_i({0}), poly_i({1})}), 1}},
                         "(x-alpha)(x^2+2)");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_trager_audit", "algebraic", suite_algebraic_trager_audit);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
