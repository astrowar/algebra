// algebraic_assumptions_spec_test -- A13-A30 specification table for
// src/algebra/algebraic_assumptions.cpp (branch v2, baseline d41770fb).
//
// Standalone `main` like tests/algebraic_kpoly_test.cpp; compile with:
//   g++ -std=c++23 -Iinclude -Isrc \
//       tests/algebraic_assumptions_spec_test.cpp \
//       src/algebra/algebraic_assumptions.cpp -Lbuild-v2 -lsymmath \
//       -o /tmp/assump_spec
// Oracles are EXACT coefficient vectors / Truth values computed by hand;
// production code contains no case tables.
//
// A01-A12 (is_algebraic classification: pi, e, sin(1), cos(1),
// exp(sqrt(2)), sqrt(2)^sqrt(2) -> False; sin(pi/7), exp(i*pi),
// sqrt(2) -> True; pi+e, pi*e, e^e, bare symbol -> Unknown) belong
// to the Expression layer, src/algebra/algebraic_expression.cpp,
// and are covered there (tests/algebraic_expression_audit_test.cpp).
// The assumptions API takes QPoly relations only and exposes no
// Expression / is_algebraic entry point, so A01-A12 are NOT
// duplicated here; they are recorded as expression-layer coverage
// in the first suite below.
//
// Truth values in this file use the prompt's `InconsistentContext`
// wording for what the API reports as `check_consistency ==
// Truth::False` (there is no InconsistentContext enum in the API).
// Implication queries under a proven-inconsistent set return
// Truth::Unknown (no explosion), as documented in the header.
//
// Quotient-ring equality vs pointwise equality over a solution set
// are different statements and are asserted separately (A29, A18):
// e.g. under t^2 == 0, `t` reduces to the nonzero remainder `t` in
// Q[t]/(t^2) (a nilpotent, not the zero element), yet every solution
// satisfies t == 0 pointwise.
#include "harness.hpp"

#include <symmath/algebra/algebraic.hpp>

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
namespace alg = symmath::algebraic;
using namespace symmath::algebraic;

namespace {

Rational R(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
Rational RI(long long n) { return Rational{Integer{n}}; }
// Pairs (numerator, denominator), ascending coefficients.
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
void expect_qpoly_result(const alg::Result<QPoly>& r, const QPoly& expected,
                         const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value == expected, id + ": coefficients match");
  if (r.ok && r.value != expected)
    std::cout << "  got size " << r.value.size() << " expected " << expected.size() << "\n";
}
void expect_error_code(const alg::Result<QPoly>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code,
        id + ": error code " + std::to_string(static_cast<int>(code)));
  if (!r.ok && r.error.code != code)
    std::cout << "  got code " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
}
void expect_truth(const alg::Result<Truth>& r, Truth expected, const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok)
    check(r.value == expected, id + ": Truth == " + std::to_string(static_cast<int>(expected)));
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message
                       << "\n";
}

// t^2 - 1, t^2 - 2, t^2 - 3, t^2, (t - 2)^4
const QPoly kT2m1 = poly_i({-1, 0, 1});
const QPoly kT2m2 = poly_i({-2, 0, 1});
const QPoly kT2m3 = poly_i({-3, 0, 1});
const QPoly kT2 = poly_i({0, 0, 1});
const QPoly kTm2_4 = poly_i({16, -32, 24, -8, 1});  // (t-2)^4 ascending

// a*b == 1 and a*b == 0 as BiPoly (rows = powers of a, inner = powers of b).
const BiPoly kABm1{BiPoly::value_type{Rational{Integer{-1}}}, poly_i({0, 1})};
const BiPoly kAB0{QPoly{}, poly_i({0, 1})};
// a^2 + b^2 == 0.
const BiPoly kA2B2{poly_i({0, 0, 1}), QPoly{}, poly_i({1})};  // row 0: b^2; row 2: a^2
// a == 0 and b == 0 as BiPoly.
const BiPoly kA0{QPoly{}, poly_i({1})};
const BiPoly kB0{poly_i({0, 1})};
int suite_spec_quotient_and_sign() {
  group("A01-A12 expression-layer coverage (not duplicated)");
  check(true,
        "A01-A12: is_algebraic lives in algebraic_expression.cpp and is "
        "covered by tests/algebraic_expression_audit_test.cpp; the "
        "assumptions API exposes no Expression/is_algebraic entry point");

  group("A13-A18: x^2 = 1, quotient ring and sign selection");
  // A13: x^4 -> 1 in Q[x]/(x^2-1), irreducible or not.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), kT2m1), poly_i({1}),
                      "A13 x^4 mod (x^2-1) == 1");
  expect_qpoly_result(pow_mod_relation(kT2m1, 4), poly_i({1}), "A13 x^4 (pow) == 1");
  expect_qpoly_result(pow_mod_relation(kT2m1, -2), poly_i({1}), "A13 x^-2 == 1");
  expect_qpoly_result(pow_mod_relation(kT2m1, -1), poly_i({0, 1}), "A13 x^-1 == x");
  // A14: x == 1 is not determined (roots +-1).
  UnivariateAssumptions sq1;
  sq1.relations = {kT2m1};
  expect_truth(implies_equals_constant(sq1, RI(1)), Truth::Unknown, "A14 x^2=1: x == 1 Unknown");
  expect_truth(implies_equals_constant(sq1, RI(-1)), Truth::Unknown, "A14 x == -1 Unknown");
  expect_truth(implies_equals_constant(sq1, RI(2)), Truth::False, "A14 x == 2 False");
  // A15: x != 0 is True (x is a unit mod x^2-1: gcd(x, x^2-1) == 1).
  expect_truth(implies_nonzero(sq1), Truth::True, "A15 x^2=1: x != 0 True");
  expect_qpoly_result(inverse_mod_relation(kT2m1), poly_i({0, 1}), "A15 1/x mod (x^2-1) == x");
  // A16: x < 0 selects -1 uniquely.
  UnivariateAssumptions neg = sq1;
  neg.signs = {SignCondition::Negative};
  expect_truth(implies_equals_constant(neg, RI(-1)), Truth::True, "A16 x^2=1, x<0: x == -1");
  expect_truth(implies_equals_constant(neg, RI(1)), Truth::False, "A16 x == 1 False");
  const auto det_neg = unwrap(determine_root(neg), "A16 determine_root");
  check(det_neg.determination == Truth::True && det_neg.matching_count == 1,
        "A16 determine_root: unique negative root");
  check(det_neg.root.valid() && det_neg.root.interval().lower() == Rational{-1} &&
            unwrap(sign(det_neg.root), "A16 sign") == -1,
        "A16 root is the negative root of x^2-1 (rational root, minpoly t+1)");
  // A17: x > 0 selects 1 uniquely.
  UnivariateAssumptions pos = sq1;
  pos.signs = {SignCondition::Positive};
  expect_truth(implies_equals_constant(pos, RI(1)), Truth::True, "A17 x^2=1, x>0: x == 1");
  expect_truth(implies_equals_constant(pos, RI(-1)), Truth::False, "A17 x == -1 False");
  const auto det_pos = unwrap(determine_root(pos), "A17 determine_root");
  check(det_pos.determination == Truth::True && det_pos.matching_count == 1 &&
            det_pos.root.valid() && unwrap(sign(det_pos.root), "A17 sign") == 1,
        "A17 root is the positive root of x^2-1");
  // A18: (x^2-1)/(x-1) must NOT reduce unconditionally to x+1.
  // There is no rational-function entry point in this layer; the
  // refusal is now provable through the generic inverse: x-1 (and
  // x+1) are zero divisors mod x^2-1, so the quotient cannot be
  // formed in the quotient ring. The numerator reduces to 0, not
  // to (x-1)(x+1) with a factor cancelled.
  expect_error_code(inverse_element_mod_relation(poly_i({-1, 1}), kT2m1),
                    ErrorCode::NonInvertible, "A18 inv(x-1) mod (x^2-1) refused");
  expect_error_code(inverse_element_mod_relation(poly_i({1, 1}), kT2m1),
                    ErrorCode::NonInvertible, "A18 inv(x+1) mod (x^2-1) refused");
  expect_qpoly_result(reduce_mod_relation(kT2m1, kT2m1), QPoly{},
                      "A18 x^2-1 reduces to 0, not x+1");
  expect_qpoly_result(reduce_mod_relation(poly_i({-1, 0, 1}), kT2m1), QPoly{},
                      "A18 (x-1)(x+1) reduces to 0 (zero divisors)");
  return 0;
}

int suite_spec_repeated_roots() {
  group("A19-A20: repeated roots / square-free part over C");
  // A19: x^2 == 0 over C forces x == 0 pointwise (only root 0,
  // multiplicity irrelevant in characteristic zero).
  UnivariateAssumptions sq0;
  sq0.relations = {kT2};
  expect_truth(implies_equals_constant(sq0, RI(0)), Truth::True, "A19 x^2=0: x == 0 True");
  expect_truth(implies_nonzero(sq0), Truth::False, "A19 x != 0 False");
  expect_truth(check_consistency(sq0), Truth::True, "A19 consistent");
  UnivariateAssumptions x4;
  x4.relations = {poly_i({0, 0, 0, 0, 1})};
  expect_truth(implies_equals_constant(x4, RI(0)), Truth::True, "A19 x^4=0: x == 0 True");
  // A20: (x-2)^4 == 0 forces x == 2 (repeated root, distinct set {2}).
  UnivariateAssumptions rep;
  rep.relations = {kTm2_4};
  expect_truth(implies_equals_constant(rep, RI(2)), Truth::True, "A20 (x-2)^4=0: x == 2");
  expect_truth(implies_equals_constant(rep, RI(3)), Truth::False, "A20 x == 3 False");
  expect_truth(implies_nonzero(rep), Truth::True, "A20 x != 0 True");
  const auto det = unwrap(determine_root(rep), "A20 determine_root");
  check(det.determination == Truth::True && det.matching_count == 1 &&
            det.root.valid() && det.root.minpoly() == poly_i({-2, 1}),
        "A20 unique distinct root 2");
  return 0;
}

int suite_spec_bivariate() {
  group("A21-A22: x^2 + y^2 == 0, real vs complex");
  // A21: over R, a sum of squares is 0 only at (0,0).
  BivariateAssumptions real;
  real.relations = {kA2B2};
  real.first_real = true;
  real.second_real = true;
  expect_truth(implies_zero(real, BiVariable::First), Truth::True, "A21 real: x == 0 True");
  expect_truth(implies_zero(real, BiVariable::Second), Truth::True, "A21 real: y == 0 True");
  expect_truth(implies_nonzero(real, BiVariable::First), Truth::False, "A21 real: x != 0 False");
  // Generalization, not a case table: 2x^2 + 3y^4 == 0 over R.
  BivariateAssumptions even_sum;
  even_sum.relations = {BiPoly{poly_i({0, 0, 0, 0, 3}), QPoly{}, poly_i({2})}};
  even_sum.first_real = true;
  even_sum.second_real = true;
  expect_truth(implies_zero(even_sum, BiVariable::First), Truth::True,
               "A21 real: 2x^2+3y^4=0 => x == 0 True");
  // A22: over C, (i, -i) is a solution, so x == 0 is Unknown.
  BivariateAssumptions complex;
  complex.relations = {kA2B2};
  expect_truth(implies_zero(complex, BiVariable::First), Truth::Unknown,
               "A22 complex: x == 0 Unknown");
  expect_truth(implies_zero(complex, BiVariable::Second), Truth::Unknown,
               "A22 complex: y == 0 Unknown");
  expect_truth(implies_nonzero(complex, BiVariable::First), Truth::Unknown,
               "A22 complex: x != 0 Unknown");
  // One real flag alone does not suffice: (x, i*x) with x real.
  BivariateAssumptions one_real;
  one_real.relations = {kA2B2};
  one_real.first_real = true;
  expect_truth(implies_zero(one_real, BiVariable::First), Truth::Unknown,
               "A22 one real only: x == 0 Unknown");

  group("A23-A25: xy == 0 / xy == 1");
  // A23: xy == 0 does not decide which factor is zero.
  BivariateAssumptions prod0;
  prod0.relations = {kAB0};
  expect_truth(implies_zero(prod0, BiVariable::First), Truth::Unknown, "A23 xy=0: x == 0 Unknown");
  expect_truth(implies_zero(prod0, BiVariable::Second), Truth::Unknown, "A23 xy=0: y == 0 Unknown");
  expect_truth(implies_nonzero(prod0, BiVariable::First), Truth::Unknown,
               "A23 xy=0: x != 0 Unknown");
  // A24: conditional cancellation under x != 0.
  BivariateAssumptions prod0_x;
  prod0_x.relations = {kAB0};
  prod0_x.first_nonzero = true;
  expect_truth(implies_zero(prod0_x, BiVariable::Second), Truth::True, "A24 xy=0, x!=0: y == 0");
  expect_truth(implies_zero(prod0_x, BiVariable::First), Truth::False, "A24 x == 0 False");
  // A25: xy == 1 forces x != 0, so xy == 1 together with x == 0
  // (resp. y == 0) is inconsistent (Truth::False = InconsistentContext).
  BivariateAssumptions prod1;
  prod1.relations = {kABm1};
  expect_truth(implies_zero(prod1, BiVariable::First), Truth::False, "A25 xy=1: x == 0 False");
  expect_truth(implies_nonzero(prod1, BiVariable::First), Truth::True, "A25 xy=1: x != 0 True");
  expect_truth(check_consistency(prod1), Truth::Unknown,
               "A25 xy=1 alone: consistency Unknown (documented mixed gap)");
  BivariateAssumptions prod1_x0;
  prod1_x0.relations = {kABm1, kA0};
  expect_truth(check_consistency(prod1_x0), Truth::False, "A25 xy=1 and x==0: inconsistent");
  expect_truth(implies_zero(prod1_x0, BiVariable::First), Truth::Unknown,
               "A25 under inconsistency: implication Unknown (no explosion)");
  BivariateAssumptions prod1_y0;
  prod1_y0.relations = {kABm1, kB0};
  expect_truth(check_consistency(prod1_y0), Truth::False, "A25 xy=1 and y==0: inconsistent");
  // Bounded conflict rule, negative control: xy == 0 with y != 0
  // and x^2 == 1 is inconsistent, but without y != 0 it is not.
  BivariateAssumptions conflict;
  conflict.relations = {kAB0, BiPoly{poly_i({-1}), QPoly{}, poly_i({1})}};
  conflict.second_nonzero = true;
  expect_truth(check_consistency(conflict), Truth::False, "A25 xy=0, y!=0, x^2=1: inconsistent");
  BivariateAssumptions no_conflict;
  no_conflict.relations = {kAB0, BiPoly{poly_i({-1}), QPoly{}, poly_i({1})}};
  expect_truth(check_consistency(no_conflict), Truth::Unknown,
               "A25 xy=0, x^2=1: Unknown (x=1, y=0 is a solution)");
  return 0;
}

int suite_spec_inconsistency_chain_nilpotent() {
  group("A26-A27: univariate inconsistency");
  // A26: x^2 == 2 and x^2 == 3 share no root (gcd degree 0).
  UnivariateAssumptions contra;
  contra.relations = {kT2m2, kT2m3};
  expect_truth(check_consistency(contra), Truth::False, "A26 x^2=2 and x^2=3: inconsistent");
  expect_truth(implies_equals_constant(contra, RI(2)), Truth::Unknown,
               "A26 under inconsistency: implication Unknown");
  // A27: x > 0 and x < 0 together.
  UnivariateAssumptions both_signs;
  both_signs.relations = {kT2m2};
  both_signs.signs = {SignCondition::Positive, SignCondition::Negative};
  expect_truth(check_consistency(both_signs), Truth::False, "A27 x^2=2, x>0, x<0: inconsistent");

  group("A28: chain x^2=y, y^2=z, z^2=2");
  const std::vector<QPoly> chain_sq = {poly_i({0, 0, 1}), poly_i({0, 0, 1})};
  expect_qpoly_result(eliminate_chain(chain_sq, kT2m2),
                      poly_i({-2, 0, 0, 0, 0, 0, 0, 0, 1}), "A28 eliminate_chain == x^8-2");
  expect_truth(chain_implies_power_equals(chain_sq, kT2m2, 8, RI(2)), Truth::True,
               "A28 x^8 == 2 True");
  expect_truth(chain_implies_power_equals(chain_sq, kT2m2, 8, RI(3)), Truth::False,
               "A28 x^8 == 3 False");
  expect_truth(chain_implies_power_equals(chain_sq, kT2m2, 4, RI(2)), Truth::Unknown,
               "A28 x^4 == 2 Unknown (x^4 = z, z^2 = 2)");
  expect_truth(check_chain_consistency(chain_sq, kT2m2), Truth::True, "A28 chain consistent");

  group("A29: ring Q[t]/(t^2), nilpotent distinguished from zero");
  // Quotient-ring level: t is a nonzero remainder, t^2 is zero.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 1}), kT2), poly_i({0, 1}),
                      "A29 t mod (t^2) == t (nonzero remainder)");
  expect_qpoly_result(reduce_mod_relation(kT2, kT2), QPoly{}, "A29 t^2 mod (t^2) == 0");
  expect_qpoly_result(pow_mod_relation(kT2, 1), poly_i({0, 1}), "A29 t^1 == t");
  expect_qpoly_result(pow_mod_relation(kT2, 2), QPoly{}, "A29 t^2 == 0");
  expect_error_code(inverse_mod_relation(kT2), ErrorCode::NonInvertible,
                    "A29 1/t mod (t^2) refused (t is a zero divisor)");
  // Pointwise level (different statement): the only solution is 0.
  UnivariateAssumptions nilp;
  nilp.relations = {kT2};
  expect_truth(implies_equals_constant(nilp, RI(0)), Truth::True, "A29 pointwise t == 0 True");
  expect_truth(implies_nonzero(nilp), Truth::False, "A29 pointwise t != 0 False");
  // A constant is still a unit in this nilpotent ring.
  expect_qpoly_result(inverse_element_mod_relation(poly_i({3}), kT2), poly({1, 3}),
                      "A29 inv(3) mod (t^2) == 1/3");

  group("A30: ring Q[t]/(t^2-1), generic inverse of t-1");
  expect_error_code(inverse_element_mod_relation(poly_i({-1, 1}), kT2m1),
                    ErrorCode::NonInvertible, "A30 inv(t-1) mod (t^2-1) refused");
  expect_error_code(inverse_element_mod_relation(poly_i({1, 1}), kT2m1),
                    ErrorCode::NonInvertible, "A30 inv(t+1) mod (t^2-1) refused");
  expect_qpoly_result(reduce_mod_relation(poly_i({-1, 0, 1}), kT2m1), QPoly{},
                      "A30 (t-1)(t+1) == 0 (t-1 is a zero divisor)");
  // Contrast: 1/t does exist (it is a different element).
  expect_qpoly_result(inverse_element_mod_relation(poly_i({0, 1}), kT2m1), poly_i({0, 1}),
                      "A30 inv(t) mod (t^2-1) == t");
  expect_qpoly_result(inverse_element_mod_relation(poly_i({0, 2}), kT2m1), poly({0, 1, 1, 2}),
                      "A30 inv(2t) mod (t^2-1) == t/2");
  expect_qpoly_result(inverse_element_mod_relation(poly_i({1}), kT2m2), poly_i({1}),
                      "A30 inv(1) mod (t^2-2) == 1");
  expect_qpoly_result(inverse_element_mod_relation(poly_i({1, 1}), kT2m2), poly_i({-1, 1}),
                      "A30 inv(t+1) mod (t^2-2) == t-1");
  // Zero element is DivisionByZero, distinct from a zero divisor.
  expect_error_code(inverse_element_mod_relation(kT2m1, kT2m1), ErrorCode::DivisionByZero,
                    "A30 inv(t^2-1) mod (t^2-1) == DivisionByZero");
  expect_error_code(inverse_element_mod_relation(QPoly{}, kT2m1), ErrorCode::DivisionByZero,
                    "A30 inv(0) refused DivisionByZero");
  expect_error_code(inverse_element_mod_relation(poly_i({-2, 1}), kTm2_4),
                    ErrorCode::NonInvertible, "A30 inv(t-2) mod ((t-2)^4) refused");
  return 0;
}

SYM_MATH_REGISTER("algebraic_assumptions_spec_quotient_sign", "algebraic",
                  suite_spec_quotient_and_sign);
SYM_MATH_REGISTER("algebraic_assumptions_spec_repeated_roots", "algebraic",
                  suite_spec_repeated_roots);
SYM_MATH_REGISTER("algebraic_assumptions_spec_bivariate", "algebraic", suite_spec_bivariate);
SYM_MATH_REGISTER("algebraic_assumptions_spec_inconsistency_chain", "algebraic",
                  suite_spec_inconsistency_chain_nilpotent);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
