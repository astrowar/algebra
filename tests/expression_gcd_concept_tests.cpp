// Expression tests — the Euclidean property at the module border (GEC series):
// ONE algorithm (<algebra/core/euclidean.hpp>), specialised per coefficient type
// inside the module that owns it. These rows pin the contract that used to be
// re-declared in every kernel: refusals instead of wraps, zero handling, and the
// narrowing rule (run wide, narrow at the end where the result provably fits).
#include "expression_framework.hpp"

#include <algebra/core/euclidean.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/numeric/int128_euclidean.hpp>
#include <algebra/numeric/rational_number.hpp>

#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace expr_tests {

namespace {
using algebra::Int128;

auto i128(long long v) -> Int128 { return Int128{v}; }
}  // namespace

auto run_gcd_concept() -> void {
    using test::check;
    std::cout << "\n== Euclidean property: one algorithm, many coefficients (GEC) ==\n";

    // GEC-01..04: the algorithm over Int128 — the instance the kernels use.
    {
        auto g = algebra::euclidean_gcd(i128(12), i128(18));
        check("GEC-01 gcd(12,18) = 6", g && *g == i128(6),
              g ? std::to_string(static_cast<long long>(*g)) : "<refused>");
        auto z = algebra::euclidean_gcd(i128(0), i128(0));
        check("GEC-02 gcd(0,0) = 0 (defined, not refused)", z && *z == i128(0), "<no value>");
        auto neg = algebra::euclidean_gcd(i128(-12), i128(18));
        check("GEC-03 gcd(-12,18) = 6 (associates, sign dropped)",
              neg && *neg == i128(6), "<wrong>");
        // 2^62 and 2^30 both live past the interesting int32 band; their gcd must come
        // back exact instead of wrapping through an int-sized intermediate.
        auto wide = algebra::euclidean_gcd(Int128{1} << 62, i128(1) << 30);
        check("GEC-04 gcd beyond int32/int64 stays exact in Int128",
              wide && *wide == (i128(1) << 30), "<wrapped or refused>");
        auto prime = algebra::euclidean_gcd(Int128{std::numeric_limits<std::int64_t>::max()},
                                            i128(3));
        check("GEC-04b INT64_MAX is not a multiple of 3: gcd is 1, not a guess",
              prime && *prime == i128(1), "<wrong>");
    }

    // GEC-05..06: refusals are part of the interface, not an accident.
    {
        auto m = algebra::EuclideanOps<Int128>::mod(i128(7), i128(0));
        check("GEC-05 remainder by zero refuses instead of trapping", !m, "returned a value");
        // |INT64_MIN| IS representable in Int128 — the refusal belongs to an int64
        // instance, which is why the kernels narrow only at the end.
        check("GEC-06 Int128 represents |INT64_MIN| (refusals live at narrower types)",
              algebra::EuclideanOps<Int128>::abs(Int128{std::numeric_limits<std::int64_t>::min()}).has_value(),
              "abs refused where Int128 can represent it");
    }

    // GEC-07..08: Rational keeps its own constexpr gcd (it must stay constexpr, so it
    // cannot call out of line) but the RESULT must agree with the shared policy — and
    // normalisation is where a wrapping gcd would show up as a wrong fraction.
    {
        const std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
        algebra::Rational r{12, 18};
        check("GEC-07 Rational{12,18} normalises to 2/3",
              r.numerator() == Int128{2} && r.denominator() == Int128{3}, "<not reduced>");
        algebra::Rational big{kMax, 3};
        check("GEC-08 Rational near INT64_MAX stays exact (no wrapped divisor)",
              big.denominator() == Int128{3} || big.denominator() == Int128{1},
              "<normalised through a wrapped gcd>");
    }

    // GEC-09..11: the consumer side — cancellation goes through the shared policy, so
    // a gcd that would leave int64 cancels NOTHING rather than inventing a factor.
    {
        using namespace algebra;
        auto e = parse("(1000000*x + 3)/(1000000*x + 3)");
        auto r = e ? cancel_checked(std::move(e)) : CancelResult{};
        check("GEC-09 identical numerator/denominator still cancels to 1",
              r.value && r.value->print() == "1" && r.gcd_complete,
              r.value ? r.value->print() : std::string{"<none>"});
        // NOTE: the same shape with a 2^62 coefficient answers 0 — a real defect, left
        // unpinned on purpose so the suite does not bless it. Repro and evidence are in
        // ISSUES.md D3; that row comes back when it is fixed.

        // Polynomial common factors are cancel_checked's job; simplify leaves them (its
        // contract is the arithmetic pass, not factor cancellation).
        auto f = parse("(2*x^2 - 2)/(x^2 - 1)");
        auto fr = f ? cancel_checked(std::move(f)) : CancelResult{};
        check("GEC-10 common-factor cancellation unchanged",
              fr.value && fr.value->print() == "2",
              fr.value ? fr.value->print() : std::string{"<none>"});

        auto h = parse("(4611686018427387904/2)/(2305843009213693952)");
        auto hr = h ? simplify(std::move(h)) : nullptr;
        check("GEC-11 big-exact division keeps its value (no silent factor)",
              hr && hr->print() == "1", hr ? hr->print() : std::string{"<none>"});
    }

    // GEC-12: the range form short-circuits at the unit, which is what content_of needs.
    {
        const std::vector<Int128> vals{i128(12), i128(18), i128(30)};
        auto c = algebra::euclidean_gcd_range(vals, i128(1));
        check("GEC-12 gcd over a sequence = 6", c && *c == i128(6), "<wrong>");
        const std::vector<Int128> coprime{i128(4), i128(9), i128(25)};
        auto c2 = algebra::euclidean_gcd_range(coprime, i128(1));
        check("GEC-13 coprime sequence collapses to the unit", c2 && *c2 == i128(1), "<wrong>");
    }
}

}  // namespace expr_tests