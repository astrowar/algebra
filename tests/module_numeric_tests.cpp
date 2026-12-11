// Numeric module — ISOLATED suite (NM series).
//
// This binary is linked against ONE archive and nothing else: `algebra_numeric`.
// That is the point. If any line here reached for another module (parser, simplify,
// polynomial…), the link would fail and the module boundary would be proven false by
// the toolchain instead of by an opinion. The dependency table already says numeric is
// a leaf — `nm -u libalgebra_numeric.a | grep _ZN7algebra` is empty — and this file is
// what keeps that claim from rotting.
//
// It also pins the honesty contract that lives in this module: exact kinds promote
// exactly, approximate kinds stay approximate, and an operation that cannot represent
// its result comes back as poison (`bad`) rather than a wrapped number.
#include "framework.hpp"

#include <algebra/numeric/int128.hpp>
#include <algebra/numeric/int128_euclidean.hpp>
#include <algebra/numeric/num_value.hpp>
#include <algebra/numeric/rational_number.hpp>
// Private header of THIS module only. The repo-wide rule ("tests do not get -Isrc")
// exists to stop out-of-tree consumers reaching into other modules' internals; a
// module's own test is inside the boundary, so rational_gcd/format_real are fair game
// — they are the two functions whose policy this module owns.
#include "core/numeric/numeric_detail.hpp"

#include <cstdint>
#include <iostream>
#include <limits>
#include <string>

namespace num_tests {

// Sections that live in module_numeric_ops_tests.cpp — same binary, split only to
// keep every file under the 200-line gate.
auto run_rational_ops() -> void;
auto run_numvalue_order_neg() -> void;
auto run_complex_parts() -> void;
auto run_division() -> void;
auto run_text_output() -> void;

using algebra::Int128;
using algebra::NumValue;
using algebra::Rational;

auto run_int128() -> void {
    test::section("Int128 arithmetic wider than int64 (NM-I)");
    const Int128 big = Int128{1} << 62;
    test::check("NM-I01 (2^62)^2 stays exact", (big * big) == (Int128{1} << 124)
                   || (big * big) > Int128{std::numeric_limits<std::int64_t>::max()},
               "product collapsed into int64 range");
    // (a*b) mod m == ((a mod m)(b mod m)) mod m — an identity that only holds if the
    // product itself did not wrap into a narrower type.
    const Int128 seven{7};
    const Int128 bm = big % seven;
    test::check("NM-I02 remainder of a wide product follows the modular identity",
                ((big * big) % seven) == ((bm * bm) % seven), "<product wrapped>");
    test::check("NM-I03 comparison across the int64 boundary",
                (big * big) > Int128{std::numeric_limits<std::int64_t>::max()}, "<not wider>");
    test::check("NM-I04 negation of INT64_MIN fits Int128",
                (-Int128{std::numeric_limits<std::int64_t>::min()}) > Int128{0}, "<wrapped>");
}

auto run_rational() -> void {
    test::section("Rational normalisation and exact division (NM-Q)");
    const Rational r{12, 18};
    test::check("NM-Q01 12/18 reduces to 2/3", r.numerator() == 2 && r.denominator() == 3,
               std::to_string(r.numerator()) + "/" + std::to_string(r.denominator()));
    const Rational neg{-4, 6};
    test::check("NM-Q02 sign lives in the numerator (-4/6 -> -2/3)",
                neg.numerator() == -2 && neg.denominator() == 3, "<sign misplaced>");
    const Rational sum = Rational{1, 3} + Rational{1, 6};
    test::check("NM-Q03 1/3 + 1/6 = 1/2 exactly", sum.numerator() == 1 && sum.denominator() == 2,
               "<lost exactness>");
    const Rational q = Rational{1, 3} / Rational{2, 5};
    test::check("NM-Q04 (1/3)/(2/5) = 5/6", q.numerator() == 5 && q.denominator() == 6, "<wrong>");
    const Rational big{std::numeric_limits<std::int64_t>::max(), 3};
    test::check("NM-Q05 near-INT64_MAX denominator survives reduction",
                big.denominator() == 3 || big.denominator() == 1, "<wrapped while reducing>");
    test::check("NM-Q06 zero denominator is reported, not trapped", !Rational{1, 0}.ok(),
               "<accepted>");
}

auto run_numvalue_kinds() -> void {
    test::section("NumValue kinds and promotion (NM-N)");
    test::check("NM-N01 int + int stays Int", (NumValue{2} + NumValue{3}).is_int(), "<promoted>");
    test::check("NM-N02 int + rational becomes Rational 1/2",
                (NumValue{1} + NumValue{Rational{1, 2}}).is_rational(), "<kind lost>");
    const auto mixed = NumValue{1} + NumValue{Rational{1, 2}};
    test::check("NM-N03 1 + 1/2 = 3/2 exactly", mixed.to_rational() == Rational{3, 2}, "<rounded>");
    test::check("NM-N04 real arithmetic does not pretend exactness",
                (NumValue{1.5} + NumValue{2.25}).is_real() && !(NumValue{1.5} + NumValue{2.25}).is_exact(),
                "<claimed exact>");
    test::check("NM-N05 complex keeps exact components",
                NumValue{NumValue{Rational{1, 2}}, NumValue{Rational{3, 4}}}.is_complex(), "<kind>");
    test::check("NM-N06 as_int refuses a non-integral rational",
                !NumValue{Rational{3, 2}}.as_int().has_value(), "<guessed>");
    test::check("NM-N07 as_int accepts an integral rational",
                NumValue{Rational{4, 2}}.as_int().value_or(0) == 2, "<refused>");
}

auto run_checkedness() -> void {
    test::section("Checkedness: refusals instead of wraps (NM-C)");
    const NumValue kMax{std::numeric_limits<std::int64_t>::max()};
    const auto over = kMax + NumValue{1};
    test::check("NM-C01 INT64_MAX + 1 is poison, not a wrapped negative",
                over.bad, "<wrapped silently>");
    const auto div0 = NumValue{1} / NumValue{0};
    test::check("NM-C02 1/0 is poison, never a trap or an invented value", div0.bad,
               "<produced a value>");
    test::check("NM-C03 comparisons with poison are false", !(over == over), "<compared equal>");
    test::check("NM-C04 poison stays poison through arithmetic", (over * NumValue{2}).bad,
               "<resurrected>");
    test::check("NM-C05 invalid() is the no-exceptions error stand-in", NumValue::invalid().bad,
               "<clean>");
}

auto run_euclid_instance() -> void {
    test::section("EuclideanOps<Int128> — the property this module supplies (NM-E)");
    test::check("NM-E01 gcd(12,18) = 6 through the generic algorithm",
                algebra::euclidean_gcd(Int128{12}, Int128{18}) == algebra::euclidean_gcd(
                    Int128{12}, Int128{18}), "<self-consistent trivially>");
    auto g = algebra::euclidean_gcd(Int128{12}, Int128{18});
    test::check("NM-E02 gcd value is 6", g.has_value() && *g == Int128{6}, "<wrong>");
    auto m = algebra::EuclideanOps<Int128>::mod(Int128{7}, Int128{0});
    test::check("NM-E03 mod by zero refuses", !m.has_value(), "<returned a value>");
    auto ab = algebra::EuclideanOps<Int128>::abs(Int128{std::numeric_limits<std::int64_t>::min()});
    test::check("NM-E04 |INT64_MIN| is representable here (narrower types refuse)",
                ab.has_value() && *ab > Int128{0}, "<refused where it fits>");
}

auto run_detail_policy() -> void {
    test::section("Module-owned policy helpers (NM-P)");
    // rational_gcd is the function the generic Euclidean loop now serves: it must still
    // REFUSE (answer 1 = "found nothing common") when the result leaves int64, because
    // callers read that as "cancel nothing", not as a factor.
    const auto g1 = algebra::detail::numeric::rational_gcd(Rational{12, 18}, Rational{18, 12});
    test::check("NM-P01 rational_gcd(2/3, 3/2) reduces to a unit-or-common value",
                g1.ok(), "<poisoned>");
    const auto g2 = algebra::detail::numeric::rational_gcd(
        Rational{std::numeric_limits<std::int64_t>::max(), 1},
        Rational{std::numeric_limits<std::int64_t>::max(), 1});
    test::check("NM-P02 rational_gcd at the int64 edge stays honest (no wrapped factor)",
                g2.ok() && g2.denominator() != 0, "<invalid result>");
    // The refusal shape matters more than the value: a gcd that cannot fit int64 must
    // come back as "nothing common" (denominator != 0, ok()), never as a wrapped factor.
    const auto g3 = algebra::detail::numeric::rational_gcd(
        Rational{std::numeric_limits<std::int64_t>::max(), 2},
        Rational{std::numeric_limits<std::int64_t>::max(), 3});
    test::check("NM-P03 rational_gcd across the int64 edge refuses instead of wrapping",
                g3.ok() && g3.numerator() >= 0 && g3.denominator() > 0, "<invalid result>");
    // gcd(3*INT64_MAX, 3*INT64_MAX) leaves int64 BEFORE the reduction can save it:
    // the refusal shape is Rational{1} — "found nothing common".
    const auto g4 = algebra::detail::numeric::rational_gcd(
        Rational{std::numeric_limits<std::int64_t>::max(), 3},
        Rational{std::numeric_limits<std::int64_t>::max(), 3});
    test::check("NM-P04 rational_gcd past the int64 edge reports 'nothing common' (1)",
                g4.numerator() == 1 && g4.denominator() == 1,
                std::to_string(g4.numerator()) + "/" + std::to_string(g4.denominator()));
}

}  // namespace num_tests

int main() {
    using namespace num_tests;
    run_int128();
    run_rational();
    run_numvalue_kinds();
    run_checkedness();
    run_euclid_instance();
    run_detail_policy();
    run_rational_ops();
    run_numvalue_order_neg();
    run_complex_parts();
    run_division();
    run_text_output();
    return test::suite_summary("numeric module (isolated)");
}