// algebraic_assumptions_test -- Priority 3 (assumptions integration,
// algebraic part), implemented at QPoly level in
// src/algebra/algebraic_assumptions.cpp.
//
// Oracles are EXACT coefficient vectors / Truth values computed by hand;
// production code contains no case tables. Standalone `main` so the
// file also compiles on its own (the supervisor wires the CMake target).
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
void expect_error(const alg::Result<QPoly>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code, id + ": error code " + std::to_string(static_cast<int>(code)));
  if (!r.ok && r.error.code != code)
    std::cout << "  got code " << static_cast<int>(r.error.code) << ": " << r.error.message << "\n";
}
void expect_bipoly_result(const alg::Result<BiPoly>& r, const BiPoly& expected,
                          const std::string& id) {
  check(r.ok, id + " [ok]");
  if (r.ok) check(r.value == expected, id + ": bivariate coefficients match");
  if (r.ok && r.value != expected)
    std::cout << "  got rows " << r.value.size() << " expected " << expected.size() << "\n";
}
void expect_bipoly_error(const alg::Result<BiPoly>& r, ErrorCode code, const std::string& id) {
  check(!r.ok && r.error.code == code, id + ": error code " + std::to_string(static_cast<int>(code)));
}

// t^2 - 2, t^3 - 2, t - 3, b^2 - 3
const QPoly kT2m2 = poly_i({-2, 0, 1});
const QPoly kT3m2 = poly_i({-2, 0, 0, 1});

Limits no_proof_limits() {
  Limits l;
  l.use_eisenstein = false;
  l.use_translation = false;
  l.use_modular_factorization = false;
  return l;
}

int suite_algebraic_assumptions_reduce() {
  group("assumptions reduce_mod_relation / pow / inverse");
  // a^2 = 2: a^4 -> 4, a^6 -> 8, a^3 -> 2a, a^5 -> 4a, a^2 -> 2.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), kT2m2), poly_i({4}),
                      "a^4 mod (a^2-2) == 4");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 0, 0, 1}), kT2m2), poly_i({8}),
                      "a^6 mod (a^2-2) == 8");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 1}), kT2m2), poly_i({0, 2}),
                      "a^3 mod (a^2-2) == 2a");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 0, 1}), kT2m2), poly_i({0, 4}),
                      "a^5 mod (a^2-2) == 4a");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 1}), kT2m2), poly_i({2}),
                      "a^2 mod (a^2-2) == 2");
  expect_qpoly_result(reduce_mod_relation(QPoly{}, kT2m2), QPoly{}, "0 mod (a^2-2) == 0");
  expect_qpoly_result(reduce_mod_relation(poly_i({7}), kT2m2), poly_i({7}),
                      "constant mod (a^2-2) unchanged");
  // Non-monic input is the same relation after normalization.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), poly_i({-4, 0, 2})),
                      poly_i({4}), "a^4 mod (2a^2-4) == 4 (non-monic)");
  // Degree 3 and degree 1.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 1}), kT3m2), poly_i({2}),
                      "a^3 mod (a^3-2) == 2");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), kT3m2), poly_i({0, 2}),
                      "a^4 mod (a^3-2) == 2a");
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 1}), poly_i({-3, 1})), poly_i({9}),
                      "a^2 mod (a-3) == 9");
  // Reducible relations reduce in the quotient ring Q[t]/(x^2-1);
  // no irreducibility proof is needed for a remainder.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 0, 1}), poly_i({-1, 0, 1})),
                      poly_i({1}), "a^4 mod (a^2-1) == 1 (reducible, quotient ring)");
  expect_qpoly_result(reduce_mod_relation(poly_i({-1, 0, 1}), poly_i({-1, 0, 1})), QPoly{},
                      "(a-1)(a+1) mod (a^2-1) == 0");
  // Proof controls no longer gate reduction: a remainder needs no
  // irreducibility certificate.
  expect_qpoly_result(reduce_mod_relation(poly_i({0, 0, 0, 1}), kT3m2, no_proof_limits()),
                      poly_i({2}), "a^3 mod (a^3-2) == 2 with proofs off");
  expect_error(reduce_mod_relation(poly_i({1}), QPoly{}), ErrorCode::InvalidPolynomial,
               "zero relation refused");
  expect_error(reduce_mod_relation(poly_i({1}), poly_i({5})), ErrorCode::InvalidPolynomial,
               "constant relation refused");

  // Inverse: 1/a = a/2 for a^2 = 2; also via pow(-1).
  expect_qpoly_result(inverse_mod_relation(kT2m2), poly({0, 1, 1, 2}),
                      "1/a mod (a^2-2) == a/2");
  expect_qpoly_result(pow_mod_relation(kT2m2, -1), poly({0, 1, 1, 2}), "a^-1 == a/2");
  expect_qpoly_result(pow_mod_relation(kT2m2, 4), poly_i({4}), "a^4 (pow) == 4");
  expect_qpoly_result(pow_mod_relation(kT2m2, 6), poly_i({8}), "a^6 (pow) == 8");
  expect_qpoly_result(pow_mod_relation(kT2m2, -2), poly({1, 2}), "a^-2 == 1/2");
  expect_qpoly_result(pow_mod_relation(kT2m2, 0), poly_i({1}), "a^0 == 1");
  expect_qpoly_result(pow_mod_relation(kT2m2, 1), poly_i({0, 1}), "a^1 == a");
  expect_qpoly_result(inverse_mod_relation(poly_i({-3, 1})), poly({1, 3}), "1/a mod (a-3) == 1/3");
  expect_error(pow_mod_relation(poly_i({0, 1}), -1), ErrorCode::DivisionByZero,
               "inverse of generator of (t) is DivisionByZero");
  // 1/a is a unit mod (a^2-1) (gcd(t, a^2-1) == 1), but not mod (a^2).
  expect_qpoly_result(inverse_mod_relation(poly_i({-1, 0, 1})), poly_i({0, 1}),
                      "1/a mod (a^2-1) == a");
  expect_error(inverse_mod_relation(poly_i({0, 0, 1})), ErrorCode::NonInvertible,
               "1/a mod (a^2) refused NonInvertible");
  expect_qpoly_result(pow_mod_relation(kT3m2, 3, no_proof_limits()), poly_i({2}),
                      "a^3 (pow) == 2 with proofs off");
  return 0;
}

int suite_algebraic_assumptions_sign() {
  group("assumptions select_root_by_sign");
  const auto pos = unwrap(select_root_by_sign(kT2m2, SignCondition::Positive), "a^2=2, a>0");
  check(pos.determination == Truth::True && pos.matching_count == 1, "a>0: unique root");
  check(pos.root.valid() && unwrap(sign(pos.root), "sign(a>0)") == 1, "a>0: sign == +1");
  check(pos.root.minpoly() == kT2m2, "a>0: minpoly == a^2-2 (sqrt(2))");
  check(pos.root.interval().lower() > Rational{}, "a>0: isolating interval > 0");
  check(unwrap(is_zero_at(pos.root, kT2m2), "is_zero_at(a>0)"), "a>0: root satisfies a^2-2");
  const auto neg = unwrap(select_root_by_sign(kT2m2, SignCondition::Negative), "a^2=2, a<0");
  check(neg.determination == Truth::True && neg.matching_count == 1, "a<0: unique root");
  check(neg.root.valid() && unwrap(sign(neg.root), "sign(a<0)") == -1, "a<0: sign == -1");
  check(neg.root.minpoly() == kT2m2, "a<0: minpoly == a^2-2 (-sqrt(2))");
  check(neg.root.interval().upper() < Rational{}, "a<0: isolating interval < 0");
  const auto eq = unwrap(equal(pos.root, neg.root), "positive vs negative root");
  check(eq == Truth::False, "a>0 root != a<0 root");
  // Without a sign, a^2 = 2 does NOT determine a.
  const auto none = unwrap(select_root_by_sign(kT2m2, SignCondition::None), "a^2=2, no sign");
  check(none.determination == Truth::Unknown && none.matching_count == 2,
        "no sign: Unknown, 2 matching roots");
  check(!none.root.valid(), "no sign: no guessed root returned");
  // No real root of the requested sign: proved, still Unknown (count 0).
  const auto none_pos = unwrap(select_root_by_sign(poly_i({1, 0, 1}), SignCondition::Positive),
                               "a^2=-1, a>0");
  check(none_pos.determination == Truth::Unknown && none_pos.matching_count == 0,
        "a^2=-1, a>0: Unknown, 0 matching roots");
  // Unique real root overall: determined even without a sign.
  const auto cube_pos = unwrap(select_root_by_sign(kT3m2, SignCondition::Positive), "a^3=2, a>0");
  check(cube_pos.determination == Truth::True && cube_pos.matching_count == 1 &&
            cube_pos.root.minpoly() == kT3m2,
        "a^3=2, a>0: unique cube root of 2");
  const auto cube_none = unwrap(select_root_by_sign(kT3m2, SignCondition::None), "a^3=2, no sign");
  check(cube_none.determination == Truth::True && cube_none.matching_count == 1,
        "a^3=2, no sign: unique real root");
  const auto cube_neg = unwrap(select_root_by_sign(kT3m2, SignCondition::Negative), "a^3=2, a<0");
  check(cube_neg.determination == Truth::Unknown && cube_neg.matching_count == 0,
        "a^3=2, a<0: Unknown, 0 matching roots");
  // Rational roots: a^2 = 4.
  const auto four_pos = unwrap(select_root_by_sign(poly_i({-4, 0, 1}), SignCondition::Positive),
                               "a^2=4, a>0");
  check(four_pos.determination == Truth::True && four_pos.root.point_exact() &&
            four_pos.root.interval().lower() == Rational{2},
        "a^2=4, a>0: root == 2");
  const auto four_neg = unwrap(select_root_by_sign(poly_i({-4, 0, 1}), SignCondition::Negative),
                               "a^2=4, a<0");
  check(four_neg.determination == Truth::True && four_neg.root.interval().lower() == Rational{-2},
        "a^2=4, a<0: root == -2");
  // Sign alone does not always determine: roots -1, 1, 2 (t^3-2t^2-t+2).
  const QPoly three_roots = poly_i({2, -1, -2, 1});
  const auto two_pos = unwrap(select_root_by_sign(three_roots, SignCondition::Positive),
                              "roots -1,1,2: a>0");
  check(two_pos.determination == Truth::Unknown && two_pos.matching_count == 2,
        "a>0 with roots 1 and 2: Unknown, 2 matching");
  const auto one_neg = unwrap(select_root_by_sign(three_roots, SignCondition::Negative),
                              "roots -1,1,2: a<0");
  check(one_neg.determination == Truth::True && one_neg.matching_count == 1 &&
            one_neg.root.interval().lower() == Rational{-1},
        "a<0 with roots -1,1,2: unique root -1");
  // Invalid relations.
  const auto bad = select_root_by_sign(QPoly{}, SignCondition::Positive);
  check(!bad.ok && bad.error.code == ErrorCode::InvalidPolynomial, "zero relation refused");
  const auto bad_const = select_root_by_sign(poly_i({5}), SignCondition::Positive);
  check(!bad_const.ok && bad_const.error.code == ErrorCode::InvalidPolynomial,
        "constant relation refused");
  return 0;
}

int suite_algebraic_assumptions_two_var() {
  group("assumptions two-variable composition");
  // a^2 = b, b^2 = 2  =>  a^4 - 2 = 0.
  const QPoly b_sq2 = poly_i({-2, 0, 1});
  const QPoly b_as_a_sq = poly_i({0, 0, 1});  // b = a^2
  expect_qpoly_result(eliminate_second(b_sq2, b_as_a_sq), poly_i({-2, 0, 0, 0, 1}),
                      "eliminate_second(b^2-2, b=a^2) == a^4-2");
  expect_qpoly_result(reduce_with_chain(b_sq2, b_as_a_sq, poly_i({0, 0, 0, 0, 1})), poly_i({2}),
                      "a^4 under a^2=b, b^2=2 == 2");
  expect_qpoly_result(reduce_with_chain(b_sq2, b_as_a_sq, poly_i({0, 0, 0, 0, 0, 0, 1})),
                      poly_i({0, 0, 2}), "a^6 under a^2=b, b^2=2 == 2a^2");
  expect_qpoly_result(reduce_with_chain(b_sq2, b_as_a_sq, b_as_a_sq), b_as_a_sq,
                      "a^2 reduced under a^4-2 is a^2 (representation of b)");
  // Reducible compositions/sources are now valid polynomial identities:
  // b-1 with b=a^2 gives a^2-1, and b^2-1 with b=a gives a^2-1.
  expect_qpoly_result(eliminate_second(poly_i({-1, 1}), b_as_a_sq), poly_i({-1, 0, 1}),
                      "eliminate_second(b-1, b=a^2) == a^2-1");
  expect_qpoly_result(eliminate_second(poly_i({-1, 0, 1}), poly_i({0, 1})), poly_i({-1, 0, 1}),
                      "eliminate_second(b^2-1, b=a) == a^2-1");
  expect_qpoly_result(reduce_with_chain(poly_i({-1, 0, 1}), poly_i({0, 1}), poly_i({0, 0, 0, 0, 1})),
                      poly_i({1}), "a^4 under b=a, b^2=1 == 1");

  // a^2 = 2, b^2 = 3: (a+b)^2 = 5 + 2ab, no sign assumptions.
  const QPoly rel_a = poly_i({-2, 0, 1});
  const QPoly rel_b = poly_i({-3, 0, 1});
  const BiPoly sum_sq{poly_i({0, 0, 1}), poly_i({0, 2}), poly_i({1})};  // rows a^0,a^1,a^2 in b
  const BiPoly expected_sum{poly_i({5}), poly_i({0, 2})};
  expect_bipoly_result(reduce_bivariate(sum_sq, rel_a, rel_b), expected_sum,
                       "(a+b)^2 mod (a^2-2, b^2-3) == 5+2ab");
  // (a+b)^4 = 49 + 20ab.
  BiPoly sum_four(5);
  sum_four[0] = poly_i({0, 0, 0, 0, 1});
  sum_four[1] = poly_i({0, 0, 0, 4});
  sum_four[2] = poly_i({0, 0, 6});
  sum_four[3] = poly_i({0, 4});
  sum_four[4] = poly_i({1});
  expect_bipoly_result(reduce_bivariate(sum_four, rel_a, rel_b),
                       BiPoly{poly_i({49}), poly_i({0, 20})}, "(a+b)^4 == 49+20ab");
  // Single-variable consequences through the bivariate reduction.
  BiPoly a4(5);
  a4[4] = poly_i({1});
  expect_bipoly_result(reduce_bivariate(a4, rel_a, rel_b), BiPoly{poly_i({4})}, "a^4 == 4");
  expect_bipoly_result(reduce_bivariate(BiPoly{poly_i({0, 0, 0, 1})}, rel_a, rel_b),
                       BiPoly{poly_i({0, 3})}, "b^3 == 3b");
  BiPoly a2b2(3);
  a2b2[2] = poly_i({0, 0, 1});
  expect_bipoly_result(reduce_bivariate(a2b2, rel_a, rel_b), BiPoly{poly_i({6})},
                       "a^2 b^2 == 6");
  expect_bipoly_result(reduce_bivariate(BiPoly{}, rel_a, rel_b), BiPoly{}, "0 == 0");
  // Reducible separable relations reduce per-variable as well.
  expect_bipoly_result(reduce_bivariate(sum_sq, poly_i({-1, 0, 1}), rel_b),
                       BiPoly{poly_i({4}), poly_i({0, 2})},
                       "(a+b)^2 mod (a^2-1, b^2-3) == 4+2ab");
  expect_bipoly_result(reduce_bivariate(sum_sq, rel_a, poly_i({-4, 0, 1})),
                       BiPoly{poly_i({6}), poly_i({0, 2})},
                       "(a+b)^2 mod (a^2-2, b^2-4) == 6+2ab");
  return 0;
}

SYM_MATH_REGISTER("algebraic_assumptions", "algebraic", suite_algebraic_assumptions_reduce);
SYM_MATH_REGISTER("algebraic_assumptions_sign", "algebraic", suite_algebraic_assumptions_sign);
SYM_MATH_REGISTER("algebraic_assumptions_two_var", "algebraic", suite_algebraic_assumptions_two_var);
}  // namespace

int main(int argc, char** argv) { return symmath::testing::suite_main(argc, argv); }
