// algebraic_assumptions_audit_test -- review-table audit for
// src/algebra/algebraic_assumptions.cpp (branch v2, baseline 014ade84).
//
// Standalone `main` like tests/algebraic_kpoly_test.cpp; compile with:
//   g++ -std=c++23 -Iinclude -Isrc tests/algebraic_assumptions_audit_test.cpp \
//       src/algebra/algebraic_assumptions.cpp -Lbuild-v2 -lsymmath \
//       -o /tmp/assump_audit
// Oracles are EXACT coefficient vectors / Truth values computed by hand.
// Scope is QPoly-level only: no Expression wrapper, no full logic system.
// Cases the QPoly API cannot express are asserted as Unknown / error
// where the task requires it, and documented as gaps in the header.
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
  if (r.ok) check(r.value == expected, id + ": Truth == " + std::to_string(static_cast<int>(expected)));
  if (!r.ok) std::cout << "  error " << static_cast<int>(r.error.code) << ": " << r.error.message
                       << "\n";
}
void expect_bipoly_result(const alg::Result<BiPoly>& r, const BiPoly& expected,
                          const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value == expected, id + ": bivariate coefficients match");
  if (r.ok && r.value != expected)
    std::cout << "  got rows " << r.value.size() << " expected " << expected.size() << "\n";
}

// t^2 - 1, t^2 - 2, t^2 - 3, t - 2
const QPoly kT2m1 = poly_i({-1, 0, 1});
const QPoly kT2m2 = poly_i({-2, 0, 1});
const QPoly kT2m3 = poly_i({-3, 0, 1});
const QPoly kT2m4 = poly_i({-4, 0, 1});
const QPoly kTm2 = poly_i({-2, 1});

int suite_audit_reducible_quotient_ring() {
  group("audit reducible relation: quotient ring Q[t]/(x^2-1)");
  // assume(a^2 == 1): polynomial remainder needs no irreducibility.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), kT2m1), poly_i({1}),
                      "a^4 mod (a^2-1) == 1");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 0, 0, 1}), kT2m1), poly_i({1}),
                      "a^6 mod (a^2-1) == 1");
  expect_qpoly_result(reduce_mod_relation(poly_i({-1, 0, 1}), kT2m1), QPoly{},
                      "(a-1)(a+1) = a^2-1 mod (a^2-1) == 0");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 1}), kT2m1), poly_i({1}),
                      "a^2 mod (a^2-1) == 1");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 1}), kT2m1), poly_i({0, 1}),
                      "a^3 mod (a^2-1) == a");
  // 1/a is a unit mod (x^2-1) because gcd(t, x^2-1) == 1: 1/a == a.
  expect_qpoly_result(inverse_mod_relation(kT2m1), poly_i({0, 1}), "1/a mod (a^2-1) == a");
  expect_qpoly_result(pow_mod_relation(kT2m1, -1), poly_i({0, 1}), "a^-1 mod (a^2-1) == a");
  expect_qpoly_result(pow_mod_relation(kT2m1, -2), poly_i({1}), "a^-2 mod (a^2-1) == 1");
  expect_qpoly_result(pow_mod_relation(kT2m1, 4), poly_i({1}), "a^4 (pow) mod (a^2-1) == 1");
  // (a^2-1)/(a-1) must NOT reduce unconditionally to a+1: reduction of a
  // rational function / division by (a-1) is not a polynomial remainder.
  // The QPoly API has no rational-function entry point, so this is a
  // documented gap: dividing the BiPoly/QPoly remainder by (a-1) is the
  // caller's job and is only valid when a != 1. Guard the polynomial
  // remainder itself: a^2-1 reduced mod (a^2-1) is 0, not (a-1)(a+1)
  // with a factor cancelled.
  expect_qpoly_result(reduce_mod_relation(poly_i({-1, 0, 1}), kT2m1), QPoly{},
                      "no factor cancellation: a^2-1 reduces to 0, not (a-1)(a+1)");
  // Irreducible relations keep working exactly as before.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), kT2m2), poly_i({4}),
                      "a^4 mod (a^2-2) == 4");
  expect_qpoly_result(inverse_mod_relation(kT2m2), poly({0, 1, 1, 2}),
                      "1/a mod (a^2-2) == a/2");
  // Zero divisors: 1/a under a^2 == 0 must be refused (gcd(t, t^2) == t).
  expect_error_code(inverse_mod_relation(poly_i({0, 0, 1})), ErrorCode::NonInvertible,
                    "1/a mod (a^2) refused NonInvertible");
  expect_error_code(pow_mod_relation(poly_i({0, 0, 1}), -1), ErrorCode::NonInvertible,
                    "a^-1 mod (a^2) refused NonInvertible");
  // Generator is the zero element mod (t): still DivisionByZero.
  expect_error_code(inverse_mod_relation(poly_i({0, 1})), ErrorCode::DivisionByZero,
                    "1/a mod (a) refused DivisionByZero");
  expect_error_code(pow_mod_relation(poly_i({0, 1}), -1), ErrorCode::DivisionByZero,
                    "a^-1 mod (a) refused DivisionByZero");
  // Positive powers under a^2 == 0 are quotient-ring valid (no inverse needed).
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 1}), poly_i({0, 0, 1})), QPoly{},
                      "a^2 mod (a^2) == 0");
  // Zero / constant relations are still invalid.
  expect_error_code(reduce_mod_relation(poly_i({1}), QPoly{}), ErrorCode::InvalidPolynomial,
                    "zero relation refused");
  expect_error_code(reduce_mod_relation(poly_i({1}), poly_i({5})), ErrorCode::InvalidPolynomial,
                    "constant relation refused");
  // Reducible chain elimination: b = a^2, b - 1 = 0  =>  a^2 - 1.
  expect_qpoly_result(eliminate_second(poly_i({-1, 1}), poly_i({0, 0, 1})), kT2m1,
                      "eliminate_second(b-1, b=a^2) == a^2-1 (reducible, allowed)");
  expect_qpoly_result(reduce_with_chain(poly_i({-1, 1}), poly_i({0, 0, 1}),
                                        poly_i({0, 0, 0, 0, 1})),
                      poly_i({1}), "a^4 under b=a^2, b=1 == 1");
  // Bivariate reduction mod a reducible relation_first.
  const BiPoly sum_sq{poly_i({0, 0, 1}), poly_i({0, 2}), poly_i({1})};
  expect_bipoly_result(reduce_bivariate(sum_sq, kT2m1, kT2m3),
                       BiPoly{poly_i({4}), poly_i({0, 2})},
                       "(a+b)^2 mod (a^2-1, b^2-3) == 4+2ab");
  return 0;
}

int suite_audit_sign_and_value() {
  group("audit sign-determined values");
  // a^2 = 1: a == 1 is NOT determined (roots +-1); a != 0 is True.
  UnivariateAssumptions sq1;
  sq1.relations = {kT2m1};
  expect_truth(implies_equals_constant(sq1, RI(1)), Truth::Unknown, "a^2=1: a == 1 Unknown");
  expect_truth(implies_equals_constant(sq1, RI(-1)), Truth::Unknown, "a^2=1: a == -1 Unknown");
  expect_truth(implies_equals_constant(sq1, RI(2)), Truth::False, "a^2=1: a == 2 False");
  expect_truth(implies_nonzero(sq1), Truth::True, "a^2=1: a != 0 True");
  const auto det1 = unwrap(determine_root(sq1), "a^2=1 determine_root");
  check(det1.determination == Truth::Unknown && det1.matching_count == 2,
        "a^2=1: determine_root Unknown, 2 matching");
  expect_truth(check_consistency(sq1), Truth::True, "a^2=1: consistent");

  // a^2 = 2, a > 0 -> a == sqrt(2); a < 0 -> -sqrt(2); no sign -> Unknown.
  UnivariateAssumptions sq2_pos;
  sq2_pos.relations = {kT2m2};
  sq2_pos.signs = {SignCondition::Positive};
  const auto pos = unwrap(determine_root(sq2_pos), "a^2=2, a>0 determine_root");
  check(pos.determination == Truth::True && pos.matching_count == 1, "a^2=2, a>0: unique root");
  check(pos.root.valid() && unwrap(sign(pos.root), "sign(a>0)") == 1, "a^2=2, a>0: sign +1");
  check(pos.root.minpoly() == kT2m2, "a^2=2, a>0: minpoly a^2-2 (sqrt(2))");
  expect_truth(implies_nonzero(sq2_pos), Truth::True, "a^2=2, a>0: a != 0 True");
  expect_truth(check_consistency(sq2_pos), Truth::True, "a^2=2, a>0: consistent");

  UnivariateAssumptions sq2_neg;
  sq2_neg.relations = {kT2m2};
  sq2_neg.signs = {SignCondition::Negative};
  const auto neg = unwrap(determine_root(sq2_neg), "a^2=2, a<0 determine_root");
  check(neg.determination == Truth::True && neg.matching_count == 1, "a^2=2, a<0: unique root");
  check(neg.root.valid() && unwrap(sign(neg.root), "sign(a<0)") == -1, "a^2=2, a<0: sign -1");
  check(neg.root.minpoly() == kT2m2, "a^2=2, a<0: minpoly a^2-2 (-sqrt(2))");
  check(unwrap(equal(pos.root, neg.root), "pos vs neg root") == Truth::False,
        "a^2=2: +sqrt(2) != -sqrt(2)");

  UnivariateAssumptions sq2_none;
  sq2_none.relations = {kT2m2};
  expect_truth(implies_nonzero(sq2_none), Truth::True, "a^2=2: a != 0 True (0 not a root)");
  expect_truth(implies_equals_constant(sq2_none, RI(2)), Truth::False, "a^2=2: a == 2 False");
  const auto none = unwrap(determine_root(sq2_none), "a^2=2, no sign determine_root");
  check(none.determination == Truth::Unknown && none.matching_count == 2,
        "a^2=2, no sign: Unknown, 2 roots");
  // select_root_by_sign (pre-existing API) agrees.
  const auto sel_pos = unwrap(select_root_by_sign(kT2m2, SignCondition::Positive), "select a>0");
  check(sel_pos.determination == Truth::True && sel_pos.root.minpoly() == kT2m2,
        "select_root_by_sign(a^2-2, Positive) == sqrt(2)");
  const auto sel_none = unwrap(select_root_by_sign(kT2m2, SignCondition::None), "select none");
  check(sel_none.determination == Truth::Unknown && sel_none.matching_count == 2,
        "select_root_by_sign(a^2-2, None): Unknown, 2 roots");
  // a^2 = 4 with sign pins the rational value.
  UnivariateAssumptions sq4_pos;
  sq4_pos.relations = {kT2m4};
  sq4_pos.signs = {SignCondition::Positive};
  expect_truth(implies_equals_constant(sq4_pos, RI(2)), Truth::True, "a^2=4, a>0: a == 2 True");
  expect_truth(implies_equals_constant(sq4_pos, RI(-2)), Truth::False,
               "a^2=4, a>0: a == -2 False");
  UnivariateAssumptions sq4_none;
  sq4_none.relations = {kT2m4};
  expect_truth(implies_equals_constant(sq4_none, RI(2)), Truth::Unknown,
               "a^2=4, no sign: a == 2 Unknown");
  return 0;
}

int suite_audit_consistency() {
  group("audit consistency: univariate / sign / chain");
  // Contradictory polynomial relations in one variable: gcd is constant.
  UnivariateAssumptions contra;
  contra.relations = {kT2m2, kT2m3};
  expect_truth(check_consistency(contra), Truth::False, "a^2=2 and a^2=3: inconsistent");
  // Consistent pair: a^2-2 and (a^2-2)(a-1) share the gcd a^2-2.
  UnivariateAssumptions compat;
  compat.relations = {kT2m2, poly_i({2, -2, -1, 1})};
  expect_truth(check_consistency(compat), Truth::True, "a^2=2, a^2-4a-2: consistent (gcd a^2-2)");
  // a^2 = 2 with a > 0 and a < 0: contradictory sign conditions.
  UnivariateAssumptions both_signs;
  both_signs.relations = {kT2m2};
  both_signs.signs = {SignCondition::Positive, SignCondition::Negative};
  expect_truth(check_consistency(both_signs), Truth::False,
               "a^2=2, a>0, a<0: inconsistent");
  // Sign with no root of that sign: a^2+1 has no real root at all.
  UnivariateAssumptions no_real;
  no_real.relations = {poly_i({1, 0, 1})};
  no_real.signs = {SignCondition::Positive};
  expect_truth(check_consistency(no_real), Truth::False, "a^2+1, a>0: inconsistent (no real root)");
  // ... but a^2+1 alone is consistent over C.
  UnivariateAssumptions no_real_none;
  no_real_none.relations = {poly_i({1, 0, 1})};
  expect_truth(check_consistency(no_real_none), Truth::True, "a^2+1, no sign: consistent over C");
  // Nonzero assumption contradicting a forced zero.
  UnivariateAssumptions forced_zero;
  forced_zero.relations = {poly_i({0, 0, 1})};  // a^2 = 0
  forced_zero.assume_nonzero = true;
  expect_truth(check_consistency(forced_zero), Truth::False, "a^2=0 and a!=0: inconsistent");
  UnivariateAssumptions forced_zero_only;
  forced_zero_only.relations = {poly_i({0, 0, 1})};
  expect_truth(check_consistency(forced_zero_only), Truth::True, "a^2=0: consistent");
  expect_truth(implies_nonzero(forced_zero_only), Truth::False, "a^2=0: a != 0 False");
  expect_truth(implies_equals_constant(forced_zero_only, RI(0)), Truth::True,
               "a^2=0: a == 0 True");
  // Nonzero constant relation is inconsistent.
  UnivariateAssumptions const_rel;
  const_rel.relations = {poly_i({5})};
  expect_truth(check_consistency(const_rel), Truth::False, "constant relation 5: inconsistent");
  // Empty assumptions are vacuously consistent.
  UnivariateAssumptions empty;
  expect_truth(check_consistency(empty), Truth::True, "no assumptions: consistent");
  expect_truth(implies_nonzero(empty), Truth::Unknown, "no assumptions: a != 0 Unknown");
  expect_truth(implies_equals_constant(empty, RI(1)), Truth::Unknown,
               "no assumptions: a == 1 Unknown");
  // Chain relations.
  // a = b, b = c, c = 2  =>  a == 2.
  const std::vector<QPoly> chain_id = {poly_i({0, 1}), poly_i({0, 1})};
  expect_qpoly_result(eliminate_chain(chain_id, kTm2), poly_i({-2, 1}),
                      "eliminate_chain(a=b, b=c, c=2) == a-2");
  expect_truth(chain_implies_equals_constant(chain_id, kTm2, RI(2)), Truth::True,
              "a=b, b=c, c=2: a == 2 True");
  expect_truth(chain_implies_equals_constant(chain_id, kTm2, RI(3)), Truth::False,
              "a=b, b=c, c=2: a == 3 False");
  expect_truth(check_chain_consistency(chain_id, kTm2), Truth::True, "chain a=b,b=c,c=2 consistent");
  // a^2 = b, b^2 = c, c^2 = 2  =>  a^8 == 2.
  const std::vector<QPoly> chain_sq = {poly_i({0, 0, 1}), poly_i({0, 0, 1})};
  expect_qpoly_result(eliminate_chain(chain_sq, kT2m2), poly_i({-2, 0, 0, 0, 0, 0, 0, 0, 1}),
                      "eliminate_chain(a^2=b, b^2=c, c^2=2) == a^8-2");
  expect_truth(chain_implies_power_equals(chain_sq, kT2m2, 8, RI(2)), Truth::True,
              "a^2=b, b^2=c, c^2=2: a^8 == 2 True");
  expect_truth(chain_implies_power_equals(chain_sq, kT2m2, 4, RI(2)), Truth::Unknown,
              "a^2=b, b^2=c, c^2=2: a^4 == 2 Unknown (a^4 = c, c^2 = 2)");
  expect_truth(chain_implies_power_equals(chain_sq, kT2m2, 8, RI(3)), Truth::False,
              "a^2=b, b^2=c, c^2=2: a^8 == 3 False");
  expect_truth(check_chain_consistency(chain_sq, kT2m2), Truth::True,
               "chain a^2=b, b^2=c, c^2=2 consistent");
  // Inconsistent chain: b = a, c = 2 (step a), final c-3 -- use steps
  // b=a (identity) then final relation on the last variable c-3 with
  // step c = 2: composition is the nonzero constant 2-3 = -1.
  const std::vector<QPoly> chain_bad = {poly_i({2})};  // last variable = 2
  expect_truth(check_chain_consistency(chain_bad, poly_i({-3, 1})), Truth::False,
               "chain last=2, last-3: inconsistent");
  // Single-step chain agrees with eliminate_second.
  expect_qpoly_result(eliminate_chain({poly_i({0, 0, 1})}, kT2m2), poly_i({-2, 0, 0, 0, 1}),
                      "eliminate_chain single step b=a^2, b^2-2 == a^4-2");
  return 0;
}

int suite_audit_bivariate_deductions() {
  group("audit bivariate deductions (a*b, a^2)");
  // a*b = 1  =>  a != 0 and b != 0.
  BivariateAssumptions prod1;
  prod1.relations = {BiPoly{QPoly{Rational{Integer{-1}}}, poly_i({0, 1})}};  // -1 + a*b
  expect_truth(implies_nonzero(prod1, BiVariable::First), Truth::True, "a*b=1: a != 0 True");
  expect_truth(implies_nonzero(prod1, BiVariable::Second), Truth::True, "a*b=1: b != 0 True");
  expect_truth(implies_zero(prod1, BiVariable::First), Truth::False, "a*b=1: a == 0 False");
  expect_truth(implies_zero(prod1, BiVariable::Second), Truth::False, "a*b=1: b == 0 False");
  // a*b = 0  =>  a == 0 is Unknown (either factor may be zero).
  BivariateAssumptions prod0;
  prod0.relations = {BiPoly{QPoly{}, poly_i({0, 1})}};  // a*b
  expect_truth(implies_zero(prod0, BiVariable::First), Truth::Unknown, "a*b=0: a == 0 Unknown");
  expect_truth(implies_zero(prod0, BiVariable::Second), Truth::Unknown, "a*b=0: b == 0 Unknown");
  expect_truth(implies_nonzero(prod0, BiVariable::First), Truth::Unknown, "a*b=0: a != 0 Unknown");
  // a*b = 0 and a != 0  =>  b == 0.
  BivariateAssumptions prod0_an;
  prod0_an.relations = prod0.relations;
  prod0_an.first_nonzero = true;
  expect_truth(implies_zero(prod0_an, BiVariable::Second), Truth::True,
               "a*b=0, a!=0: b == 0 True");
  expect_truth(implies_zero(prod0_an, BiVariable::First), Truth::False,
               "a*b=0, a!=0: a == 0 False");
  expect_truth(implies_nonzero(prod0_an, BiVariable::First), Truth::True,
               "a*b=0, a!=0: a != 0 True");
  // a^2 = 0  =>  a == 0.
  BivariateAssumptions a_sq0;
  a_sq0.relations = {BiPoly{QPoly{}, QPoly{}, poly_i({1})}};  // a^2
  expect_truth(implies_zero(a_sq0, BiVariable::First), Truth::True, "a^2=0: a == 0 True");
  expect_truth(implies_nonzero(a_sq0, BiVariable::First), Truth::False, "a^2=0: a != 0 False");
  expect_truth(implies_zero(a_sq0, BiVariable::Second), Truth::Unknown, "a^2=0: b == 0 Unknown");
  // Bivariate consistency: one-variable contradiction, constant, and the
  // documented Unknown gap for genuinely mixed systems.
  BivariateAssumptions a_contra;
  a_contra.relations = {BiPoly{poly_i({-2}), QPoly{}, poly_i({1})},  // a^2 - 2
                        BiPoly{poly_i({-3}), QPoly{}, poly_i({1})}};  // a^2 - 3
  expect_truth(check_consistency(a_contra), Truth::False, "a^2=2 and a^2=3 (bivariate): inconsistent");
  BivariateAssumptions a_const;
  a_const.relations = {BiPoly{poly_i({5})}};
  expect_truth(check_consistency(a_const), Truth::False, "bivariate constant 5: inconsistent");
  expect_truth(check_consistency(prod1), Truth::Unknown,
               "a*b=1 bivariate consistency: Unknown (documented gap, mixed system)");
  return 0;
}

SYM_MATH_REGISTER("algebraic_assumptions_audit_quotient_ring", "algebraic",
                  suite_audit_reducible_quotient_ring);
SYM_MATH_REGISTER("algebraic_assumptions_audit_sign", "algebraic", suite_audit_sign_and_value);
SYM_MATH_REGISTER("algebraic_assumptions_audit_consistency", "algebraic", suite_audit_consistency);
SYM_MATH_REGISTER("algebraic_assumptions_audit_bivariate", "algebraic",
                  suite_audit_bivariate_deductions);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
