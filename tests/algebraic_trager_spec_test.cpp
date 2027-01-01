// algebraic_trager_spec_test — F01–F12 specification table (correction
// spec §2.7) for Trager factorisation over K = Q(sqrt(2)), a = sqrt(2),
// in src/algebra/algebraic_trager.cpp (branch v2, baseline d41770fb).
// Standalone `main` like algebraic_kpoly_test.cpp; no CMakeLists change.
// Compile / run, e.g.:
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_trager_spec_test.cpp \
//       src/algebra/algebraic_trager.cpp -Lbuild-v2 -lsymmath \
//       -o /tmp/trager_spec
//   timeout 30 /tmp/trager_spec
//
// SPEC (§2.7): separate multiplicities first; find a translation
// g(x) = f(x - s*alpha) whose ORIGINAL norm is squarefree; factor the
// norm over Q; extract by gcd in K[x]; undo the translation and restore
// multiplicities and unit. If another strategy is used, an equivalent
// irreducibility certificate is required before Complete.
//
// STRATEGY AUDITED HERE (not the classical squarefree-norm translation
// as literally stated): the implementation takes the square-free PART
// of the norm before Q-factorisation (distinct_irreducible_factors_q
// applies p_squarefree_part), extracts by gcd in K[x], uses a single
// shift x -> x + theta only when the unshifted norm does not split, and
// shifts back by -theta exactly. Irreducibility is certified by one of
//   (i) a gcd split into subfactors that are themselves certified
//       recursively (bottoming out at degree 1, or degree 2/3 below),
//   (ii) a degree-2 discriminant shown to be a non-square in K by a
//       modular prime-ideal (Legendre symbol) argument, or
//   (iii) an exhaustive exact root search in K finding no root for a
//       degree-2 or degree-3 component (any factorisation of a cubic
//       has a linear factor).
// Degree >= 4 with no split / no root stays an unproven residual and
// the status stays Partial. This is an equivalent certificate to the
// squarefree-norm precondition: the square-free part removes the
// repeated norm factors that a non-squarefree norm would otherwise
// produce, and (ii)/(iii) supply the irreducibility proof that the
// classical route would get from the norm splitting completely. F01
// pins the non-squarefree original norm; F03/F09 pin the quadratic
// proofs; the x^4+2 negative case pins that reconstruction alone is
// never promoted to Complete.
//
// CERTIFICATION (every Complete): status == Complete, every factor
// proven_irreducible, monic, multiplicity >= 1, sum(deg*factor * mult)
// == deg(input), unit == input leading coefficient, and exact
// reconstruction unit * prod(factor^mult) == input checked with the
// INDEPENDENT test-local arithmetic below (Rational arithmetic built
// from Integer numerator/denominator, a^2 = 2 reduction by hand — the
// engine's add/mul are never used for verification). In this API there
// is no separate residual field: a "residual" is an unproven factor.
// For Partial results the same independent reconstruction over ALL
// returned factors (proven and residual) must hold, and at least one
// factor must be unproven. A single unproven factor that merely
// reconstructs the input is shown to FAIL the Complete certification
// (negative assertion, x^4+2).
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <array>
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

// KPoly from per-coefficient theta-coefficient vectors (ascending QPolys).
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

// ------------------------------------------------- independent arithmetic ---
// Verification only. Elements of Q(sqrt(2)) are pairs (c0, c1) =
// c0 + c1*a with a^2 = 2, reduced by hand. Rational arithmetic is
// built directly from Integer numerator()/denominator() — no call to
// symmath::algebraic::add/mul (or to any KPoly operation) anywhere in
// this section.
using IndepElem = std::array<Rational, 2>;  // (constant, coefficient of a)
using IndepPoly = std::vector<IndepElem>;   // ascending in x

Rational ir_add(const Rational& x, const Rational& y) {
  return Rational{x.numerator() * y.denominator() + y.numerator() * x.denominator(),
                  x.denominator() * y.denominator()};
}
Rational ir_mul(const Rational& x, const Rational& y) {
  return Rational{x.numerator() * y.numerator(), x.denominator() * y.denominator()};
}
Rational ir_neg(const Rational& x) { return Rational{-x.numerator(), x.denominator()}; }
Rational ir_sub(const Rational& x, const Rational& y) { return ir_add(x, ir_neg(y)); }
bool ir_is_zero(const Rational& x) { return x.is_zero(); }

IndepElem ie_zero() { return IndepElem{Rational{}, Rational{}}; }
IndepElem ie_one() { return IndepElem{Rational{1}, Rational{}}; }
IndepElem ie_add(const IndepElem& x, const IndepElem& y) {
  return IndepElem{ir_add(x[0], y[0]), ir_add(x[1], y[1])};
}
IndepElem ie_mul(const IndepElem& x, const IndepElem& y) {
  // (x0 + x1*a)(y0 + y1*a) = (x0*y0 + 2*x1*y1) + (x0*y1 + x1*y0)*a.
  return IndepElem{ir_add(ir_mul(x[0], y[0]), ir_mul(Rational{2}, ir_mul(x[1], y[1]))),
                   ir_add(ir_mul(x[0], y[1]), ir_mul(x[1], y[0]))};
}
bool ie_is_zero(const IndepElem& x) { return ir_is_zero(x[0]) && ir_is_zero(x[1]); }
bool ie_eq(const IndepElem& x, const IndepElem& y) { return x[0] == y[0] && x[1] == y[1]; }
IndepElem ie_from_qpoly(const QPoly& c) {
  IndepElem out{Rational{}, Rational{}};
  if (!c.empty()) out[0] = c[0];
  if (c.size() > 1) out[1] = c[1];
  return out;
}
IndepPoly ip_trim(IndepPoly p) {
  while (!p.empty() && ie_is_zero(p.back())) p.pop_back();
  return p;
}
IndepPoly ip_mul(const IndepPoly& a, const IndepPoly& b) {
  if (a.empty() || b.empty()) return {};
  IndepPoly out(a.size() + b.size() - 1, ie_zero());
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = ie_add(out[i + j], ie_mul(a[i], b[j]));
  return ip_trim(std::move(out));
}
IndepPoly ip_pow(IndepPoly base, std::uint32_t e) {
  if (base.empty()) return {};
  IndepPoly result{ie_one()};
  for (std::uint32_t i = 0; i < e; ++i) result = ip_mul(result, base);
  return result;
}
IndepPoly ip_const(const IndepElem& c) { return ie_is_zero(c) ? IndepPoly{} : IndepPoly{c}; }
// f(x + s) by power expansion sum_i coeff_i * (x + s)^i (independent).
IndepPoly ip_shift(const IndepPoly& f, const IndepElem& s) {
  IndepPoly result;
  IndepPoly power{ie_one()};
  const IndepPoly lin{s, ie_one()};
  for (const IndepElem& coeff : f) {
    IndepPoly term = ip_const(coeff);
    // term = power * coeff
    if (!term.empty() && !power.empty()) {
      IndepPoly scaled(power.size(), ie_zero());
      for (std::size_t i = 0; i < power.size(); ++i) scaled[i] = ie_mul(power[i], coeff);
      term = ip_trim(scaled);
    }
    IndepPoly next(std::max(result.size(), term.size()), ie_zero());
    for (std::size_t i = 0; i < result.size(); ++i) next[i] = ie_add(next[i], result[i]);
    for (std::size_t i = 0; i < term.size(); ++i) next[i] = ie_add(next[i], term[i]);
    result = ip_trim(std::move(next));
    power = ip_mul(power, lin);
  }
  return result;
}
IndepPoly ip_from_kpoly(const KPoly& p) {
  IndepPoly out;
  for (const Element& c : p) out.push_back(ie_from_qpoly(c.coefficients()));
  return ip_trim(std::move(out));
}
bool ip_eq(const IndepPoly& a, const IndepPoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!ie_eq(a[i], b[i])) return false;
  return true;
}
bool indep_reconstructions_equal(const Factorization& fac, const KPoly& input) {
  IndepPoly recon = ip_const(ie_from_qpoly(fac.unit.coefficients()));
  for (const Factor& f : fac.factors) recon = ip_mul(recon, ip_pow(ip_from_kpoly(f.poly), f.multiplicity));
  return ip_eq(recon, ip_from_kpoly(input));
}
KPoly kpoly_from_indep(const Field& f, const IndepPoly& p) {
  KPoly out;
  for (const IndepElem& c : p) {
    QPoly coeffs;
    if (!ir_is_zero(c[0])) coeffs.push_back(c[0]);
    if (!ir_is_zero(c[1])) {
      if (coeffs.empty()) coeffs.push_back(Rational{});
      coeffs.push_back(c[1]);
    }
    out.push_back(coeffs.empty() ? elem(f, QPoly{}) : elem(f, coeffs));
  }
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}
// Test-local QPoly multiplication (for the F01 norm-is-a-square check).
QPoly q_mul(const QPoly& a, const QPoly& b) {
  if (a.empty() || b.empty()) return {};
  QPoly out(a.size() + b.size() - 1, Rational{});
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j) out[i + j] = ir_add(out[i + j], ir_mul(a[i], b[j]));
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}

// ------------------------------------------------------------- certification ---
bool has_factor(const Factorization& fac, const KPoly& expected_poly, std::uint32_t mult,
                bool proven) {
  for (const Factor& f : fac.factors)
    if (f.multiplicity == mult && f.proven_irreducible == proven && kpoly_eq(f.poly, expected_poly))
      return true;
  return false;
}
// Complete certification, as a boolean for the negative assertion:
// every condition the spec requires, including independent
// reconstruction. Returns false with a reason in `why` on failure.
bool complete_cert_ok(const Factorization& fac, const KPoly& input, std::string& why) {
  if (input.empty()) { why = "input empty"; return false; }
  if (fac.status != FactorStatus::Complete) { why = "status is not Complete"; return false; }
  if (!elem_eq(fac.unit, input.back())) { why = "unit != leading coefficient"; return false; }
  std::uint32_t degree_sum = 0;
  for (const Factor& f : fac.factors) {
    if (!f.proven_irreducible) { why = "unproven (residual) factor present"; return false; }
    if (!is_monic(f.poly) || f.poly.empty()) { why = "factor not monic / empty"; return false; }
    if (f.multiplicity < 1) { why = "multiplicity < 1"; return false; }
    degree_sum += static_cast<std::uint32_t>(f.poly.size() - 1) * f.multiplicity;
  }
  if (degree_sum != static_cast<std::uint32_t>(input.size() - 1)) {
    why = "sum(deg(factor)*multiplicity) != deg(input)";
    return false;
  }
  if (!indep_reconstructions_equal(fac, input)) {
    why = "independent reconstruction unit*prod(factor^mult) != input";
    return false;
  }
  return true;
}
void expect_complete_cert(const Factorization& fac, const KPoly& input, const std::string& id) {
  std::string why;
  const bool ok = complete_cert_ok(fac, input, why);
  check(ok, id + ": Complete certification (all proven, monic, mult>=1, unit==lc, "
                  "degree sum, independent reconstruction)");
  if (!ok) std::cout << "  certification failed: " << why << "\n";
}
void expect_partial_recon(const Factorization& fac, const KPoly& input, const std::string& id) {
  check(fac.status == FactorStatus::Partial, id + ": status Partial (not promoted to Complete)");
  check(!fac.factors.empty(), id + ": Partial returns obtained factors/residual");
  bool any_unproven = false;
  for (const Factor& f : fac.factors) any_unproven = any_unproven || !f.proven_irreducible;
  check(any_unproven, id + ": Partial contains an unproven residual factor");
  check(!input.empty() && elem_eq(fac.unit, input.back()), id + ": Partial unit == leading coefficient");
  std::uint32_t degree_sum = 0;
  for (const Factor& f : fac.factors)
    degree_sum += static_cast<std::uint32_t>(f.poly.size() - 1) * f.multiplicity;
  check(!input.empty() && degree_sum == static_cast<std::uint32_t>(input.size() - 1),
        id + ": Partial sum(deg(factor)*multiplicity) == deg(input)");
  // Residual is an unproven factor in this API, so this is the full
  // spec formula unit * prod(proven^mult) * residual^mult == input.
  check(indep_reconstructions_equal(fac, input),
        id + ": Partial independent reconstruction unit*prod(factor^mult) == input");
}
// Unwrap factor_trager, pin exact proven factors, run the full
// Complete certification (which includes independent reconstruction).
void expect_factorization(const KPoly& input,
                          const std::vector<std::pair<KPoly, std::uint32_t>>& expected,
                          const std::string& id) {
  const auto fac = unwrap(factor_trager(input), id + ": factor_trager");
  check(fac.factors.size() == expected.size(), id + ": factor count");
  for (const auto& [poly, mult] : expected)
    check(has_factor(fac, poly, mult, true), id + ": has proven factor (mult " + std::to_string(mult) + ")");
  expect_complete_cert(fac, input, id);
}

int suite_algebraic_trager_spec() {
  const Field K = field_ok(poly_i({-2, 0, 1}), "K=Q(sqrt(2))");
  const Element a = gen(K);  // sqrt(2)
  const IndepElem ia{Rational{}, Rational{1}};   // a
  const IndepElem ia_neg{Rational{}, Rational{-1}};  // -a

  const KPoly X_a = KP(K, {poly_i({0, -1}), poly_i({1})});   // x - a
  const KPoly X_pa = KP(K, {poly_i({0, 1}), poly_i({1})});   // x + a
  const IndepPoly ip_X_a{IndepElem{Rational{}, Rational{-1}}, ie_one()};
  const IndepPoly ip_X_pa{IndepElem{Rational{}, Rational{1}}, ie_one()};

  group("F01 x^2-3 irreducible, original norm not squarefree");
  {
    const KPoly input = KP(K, {poly_i({-3}), poly_i({0}), poly_i({1})});
    const QPoly norm = unwrap(trager_norm(input), "F01 trager_norm(x^2-3)");
    check(norm == poly_i({9, 0, -6, 0, 1}), "F01 N(x^2-3) == (x^2-3)^2 == 9-6x^2+x^4");
    // Test-local square: the norm is a perfect square of a degree-1+
    // polynomial, hence NOT squarefree — the classical precondition
    // fails for the unshifted norm. Complete below must therefore
    // come from the equivalent certificate (square-free part +
    // degree-2 proof), not from a squarefree-norm split.
    check(norm == q_mul(poly_i({-3, 0, 1}), poly_i({-3, 0, 1})),
          "F01 norm == (x^2-3)*(x^2-3) test-locally (not squarefree)");
    expect_factorization(input, {{input, 1}}, "F01");
  }

  group("F02 x^2-2 == (x-a)(x+a)");
  {
    const KPoly input = KP(K, {poly_i({-2}), poly_i({0}), poly_i({1})});
    expect_factorization(input, {{X_a, 1}, {X_pa, 1}}, "F02");
  }

  group("F03 x^4-4 == (x-a)(x+a)(x^2+2)");
  {
    const KPoly input = KP(K, {poly_i({-4}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly quad = KP(K, {poly_i({2}), poly_i({0}), poly_i({1})});  // x^2+2
    expect_factorization(input, {{X_a, 1}, {X_pa, 1}, {quad, 1}}, "F03");
    // The quadratic factor must be proven irreducible over K (not
    // merely returned): has_factor(..., proven=true) above pins it.
    const auto fac = unwrap(factor_trager(input), "F03 quadratic proof check");
    bool quad_proven = false;
    for (const Factor& f : fac.factors)
      quad_proven = quad_proven || (f.poly.size() == 3 && f.proven_irreducible && kpoly_eq(f.poly, quad));
    check(quad_proven, "F03 quadratic x^2+2 is proven irreducible");
  }

  group("F04 (x-a)^5 single linear factor, multiplicity 5");
  {
    const KPoly input = kpoly_from_indep(K, ip_pow(ip_X_a, 5));
    check(input.size() == 6, "F04 input degree 5");
    expect_factorization(input, {{X_a, 5}}, "F04");
  }

  group("F05 (x^2-3)^4 single quadratic factor, multiplicity 4");
  {
    const IndepPoly ip_quad{IndepElem{Rational{-3}, Rational{}}, ie_zero(), ie_one()};
    const KPoly input = kpoly_from_indep(K, ip_pow(ip_quad, 4));
    const KPoly quad = KP(K, {poly_i({-3}), poly_i({0}), poly_i({1})});
    check(input.size() == 9, "F05 input degree 8");
    expect_factorization(input, {{quad, 4}}, "F05");
  }

  group("F06 (x-a)^3 (x+a)^2 multiplicities 3 and 2");
  {
    const KPoly input = kpoly_from_indep(K, ip_mul(ip_pow(ip_X_a, 3), ip_pow(ip_X_pa, 2)));
    expect_factorization(input, {{X_a, 3}, {X_pa, 2}}, "F06");
  }

  group("F07 (7/3)(x-a)(x+a) unit 7/3 preserved");
  {
    const IndepPoly input_ip =
        ip_mul(ip_const(IndepElem{Rational{Integer{7}, Integer{3}}, Rational{}}),
               ip_mul(ip_X_a, ip_X_pa));
    const KPoly input = kpoly_from_indep(K, input_ip);
    expect_factorization(input, {{X_a, 1}, {X_pa, 1}}, "F07");
    const auto fac = unwrap(factor_trager(input), "F07 unit check");
    check(elem_eq(fac.unit, rat(K, R(7, 3))), "F07 unit == 7/3");
  }

  group("F08 x^2-4x+2 == (x-2-a)(x-2+a), inverse translation exact");
  {
    const KPoly input = KP(K, {poly_i({2}), poly_i({-4}), poly_i({1})});
    const KPoly xm = KP(K, {poly_i({-2, -1}), poly_i({1})});  // x-2-a
    const KPoly xp = KP(K, {poly_i({-2, 1}), poly_i({1})});   // x-2+a
    // Test-local shift: (x+a)^2 - 4(x+a) + 2 = x^2 + (-4+2a)x + (4-4a).
    const IndepPoly shifted{IndepElem{Rational{4}, Rational{-4}},
                            IndepElem{Rational{-4}, Rational{2}}, ie_one()};
    check(ip_eq(ip_shift(ip_from_kpoly(input), ia), shifted),
          "F08 test-local shift(x^2-4x+2, +a) == x^2+(-4+2a)x+(4-4a)");
    check(ip_eq(ip_shift(ip_shift(ip_from_kpoly(input), ia), ia_neg), ip_from_kpoly(input)),
          "F08 shift(+a) then shift(-a) == identity (inverse translation)");
    expect_factorization(input, {{xm, 1}, {xp, 1}}, "F08");
  }

  group("F09 x^4+1 == (x^2+a*x+1)(x^2-a*x+1)");
  {
    const KPoly input = KP(K, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const KPoly qp = KP(K, {poly_i({1}), poly_i({0, 1}), poly_i({1})});   // x^2 + a x + 1
    const KPoly qm = KP(K, {poly_i({1}), poly_i({0, -1}), poly_i({1})});  // x^2 - a x + 1
    expect_factorization(input, {{qp, 1}, {qm, 1}}, "F09");
  }

  group("F10 7/3 unit only, Complete, no non-constant factors");
  {
    const KPoly input{rat(K, R(7, 3))};
    expect_factorization(input, {}, "F10");
    const auto fac = unwrap(factor_trager(input), "F10 unit-only check");
    check(fac.factors.empty() && elem_eq(fac.unit, rat(K, R(7, 3))),
          "F10 unit == 7/3 and factors empty");
  }

  group("F11 zero polynomial: documented honest error");
  {
    // Documented special result: factor_trager(0) is not a
    // factorisation at all — it returns an error Result, never a
    // fabricated Factorization (no unit, no factors). Same for a
    // constant-zero coefficient list and for trager_norm(0).
    const auto bad = factor_trager(KPoly{});
    check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial,
          "F11 factor_trager(0) == InvalidPolynomial error, not a factorization");
    const auto bad_zero = factor_trager(KPoly{unwrap(zero(K), "zero(K)")});
    check(!bad_zero.ok && bad_zero.error.code == ErrorCode::InvalidPolynomial,
          "F11 factor_trager(zero element) == InvalidPolynomial");
    const auto bad_norm = trager_norm(KPoly{});
    check(!bad_norm.ok && bad_norm.error.code == ErrorCode::InvalidPolynomial,
          "F11 trager_norm(0) == InvalidPolynomial");
  }

  group("F12 insufficient budget -> Partial or resource limit, never Complete");
  {
    const KPoly x41 = KP(K, {poly_i({1}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    // (a) Degree ceiling: algebraic API expresses resource limits as
    //     Result errors with ErrorCode::BudgetExceeded (FactorStatus
    //     has no ResourceLimit variant; this is its analogue).
    Limits tiny_degree;
    tiny_degree.max_degree = 2;
    const auto over_deg = factor_trager(x41, tiny_degree);
    check(!over_deg.ok && over_deg.error.code == ErrorCode::BudgetExceeded,
          "F12 max_degree=2 on x^4+1 -> BudgetExceeded (resource limit)");
    Limits tiny_degree2;
    tiny_degree2.max_degree = 1;
    const auto over_deg2 = factor_trager(KP(K, {poly_i({-3}), poly_i({0}), poly_i({1})}), tiny_degree2);
    check(!over_deg2.ok && over_deg2.error.code == ErrorCode::BudgetExceeded,
          "F12 max_degree=1 on x^2-3 -> BudgetExceeded (resource limit)");
    // (b) Tiny work budget: must be Partial with exact reconstruction
    //     (or a BudgetExceeded error) — never Complete.
    Limits tiny_work;
    tiny_work.max_work = 0;
    const auto starved = factor_trager(x41, tiny_work);
    if (!starved.ok) {
      check(starved.error.code == ErrorCode::BudgetExceeded,
            "F12 max_work=0 on x^4+1 -> BudgetExceeded (resource limit)");
    } else {
      check(starved.value.status != FactorStatus::Complete,
            "F12 max_work=0 on x^4+1 -> not Complete");
      expect_partial_recon(starved.value, x41, "F12 max_work=0");
    }
    Limits tiny_work1;
    tiny_work1.max_work = 1;
    const auto starved1 = factor_trager(x41, tiny_work1);
    if (!starved1.ok) {
      check(starved1.error.code == ErrorCode::BudgetExceeded,
            "F12 max_work=1 on x^4+1 -> BudgetExceeded (resource limit)");
    } else {
      check(starved1.value.status != FactorStatus::Complete,
            "F12 max_work=1 on x^4+1 -> not Complete");
      expect_partial_recon(starved1.value, x41, "F12 max_work=1");
    }
  }

  group("certification negative: reconstruction alone is not Complete");
  {
    // x^4+2 over Q(sqrt(2)): must NOT be Complete with a single
    // factor. It is a Partial with a single unproven residual that
    // DOES reconstruct exactly — proving reconstruction alone would
    // pass, so the proven-irreducible requirement is what blocks it.
    const KPoly x4p2 = KP(K, {poly_i({2}), poly_i({0}), poly_i({0}), poly_i({0}), poly_i({1})});
    const auto fac = unwrap(factor_trager(x4p2), "x^4+2 factor_trager");
    check(!(fac.status == FactorStatus::Complete && fac.factors.size() == 1),
          "x^4+2 must NOT be Complete with a single factor");
    check(fac.status == FactorStatus::Partial, "x^4+2 is Partial");
    check(fac.factors.size() == 1 && !fac.factors[0].proven_irreducible &&
              fac.factors[0].multiplicity == 1 && kpoly_eq(fac.factors[0].poly, x4p2),
          "x^4+2 single unproven residual");
    check(indep_reconstructions_equal(fac, x4p2),
          "x^4+2 residual DOES reconstruct exactly (reconstruction alone is insufficient)");
    // The same single-unproven-factor result, even relabelled
    // Complete, must fail the Complete certification.
    Factorization fake{rat(K, R(1)), {{x4p2, 1, false}}, FactorStatus::Complete};
    check(indep_reconstructions_equal(fake, x4p2),
          "fake Complete single-unproven factor reconstructs (so the proof check matters)");
    std::string why;
    check(!complete_cert_ok(fake, x4p2, why),
          "fake Complete single-unproven factor FAILS certification: " + why);
    // And a genuine Complete result passes the same certification.
    std::string why2;
    check(complete_cert_ok(unwrap(factor_trager(KP(K, {poly_i({-2}), poly_i({0}), poly_i({1})})), "F02 again"),
                           KP(K, {poly_i({-2}), poly_i({0}), poly_i({1})}), why2),
          "real x^2-2 Complete result passes certification");
  }
  return 0;
}

SYM_MATH_REGISTER("algebraic_trager_spec", "algebraic", suite_algebraic_trager_spec);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
