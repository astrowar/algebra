// ── Product-pair decomposition (PP): acceptance ───────────────────────────────
// The decomposition must surface the pairs the tree itself suggests: structural
// splits of products, quotients read as products with a reciprocal (division by
// d IS multiplication by 1/d), integer powers split across their base, and — via
// the factor() pass — polynomial factorisations the raw shape hides. Every pair
// listed here carries verified == true (simplify(g*h) matches simplify(f)).
#include "framework.hpp"

#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/parser/parser.hpp>

#include <string>
#include <vector>

namespace expr_tests {

using namespace algebra;

namespace {

auto squash(std::string s) -> std::string {
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
    return s;
}

// Finds (g, h) in either order; returns nullptr when absent or unverified.
const ProductPair* find_pair(const std::vector<ProductPair>& pairs, const std::string& g,
                             const std::string& h) {
    const auto gs = squash(g), hs = squash(h);
    for (const auto& p : pairs) {
        if (!p.verified)
            continue;
        const auto pg = squash(p.g->print()), ph = squash(p.h->print());
        if ((pg == gs && ph == hs) || (pg == hs && ph == gs))
            return &p;
    }
    return nullptr;
}

auto pairs_of(const char* src) -> std::vector<ProductPair> {
    auto e = parse(src);
    if (!e)
        return {};
    return collect_product_pairs(*e);
}

} // namespace

auto run_product_pairs() -> void {
    test::section("Product-pair decomposition (PP)");

    // PP-01: structural split of an explicit product, constant * power.
    {
        const auto pairs = pairs_of("6*x^2");
        test::check("PP-01 6*x^2 splits as 6 * x^2", find_pair(pairs, "6", "x^2") != nullptr,
                    std::to_string(pairs.size()) + " pairs found");
    }

    // PP-02: fractions decompose with the denominator kept under the bar —
    // the side is rebuilt as x/(x^2+1), never the redundant reciprocal wrap
    // x*(1/(x^2+1)). An irreducible fraction with nothing splittable yields an
    // empty list, not (N)*(1/D).
    {
        const auto frac = pairs_of("2*x/(x^2+1)");
        const auto irreducible = pairs_of("(x+1)/(x^2+1)");
        bool no_reciprocal_wrap = !frac.empty();
        for (const auto& p : frac) {
            const auto pg = squash(p.g->print()), ph = squash(p.h->print());
            const auto bare_recip = [](const std::string& s) { return s.rfind("1/", 0) == 0; };
            no_reciprocal_wrap = no_reciprocal_wrap && !bare_recip(pg) && !bare_recip(ph);
        }
        test::check("PP-02 2x/(x^2+1) splits with fraction sides; no reciprocal wraps",
                    find_pair(frac, "2", "x/(x^2+1)") != nullptr && no_reciprocal_wrap
                        && irreducible.empty(),
                    std::to_string(frac.size()) + " pairs, " + std::to_string(irreducible.size())
                        + " for the irreducible one");
    }

    // PP-03: integer powers split across the base (x^3 -> x * x^2).
    {
        const auto pairs = pairs_of("x^3");
        test::check("PP-03 x^3 splits as x * x^2", find_pair(pairs, "x", "x^2") != nullptr, "");
    }

    // PP-04: the factor() pass exposes what the raw additive shape hides.
    {
        const auto pairs = pairs_of("x^3+x");
        test::check("PP-04 x^3+x splits as x * (x^2+1) via factoring",
                    find_pair(pairs, "x", "x^2+1") != nullptr, "");
    }

    // PP-05: every reported pair re-multiplies to f (all flags honest).
    {
        const auto pairs = pairs_of("x*exp(x)");
        bool all_verified = !pairs.empty();
        for (const auto& p : pairs)
            all_verified = all_verified && p.verified;
        test::check("PP-05 every pair of x*exp(x) verifies against f",
                    all_verified && find_pair(pairs, "x", "exp(x)") != nullptr, "");
    }

    // PP-06: no trivial pairs — 1*f asserts nothing about the shape of f, and
    // an atomic factor has no non-trivial split at all (empty list, not (1,f)).
    {
        const auto sin_cos = pairs_of("sin(x)*cos(x)");
        bool no_unit_sides = !sin_cos.empty();
        for (const auto& p : sin_cos) {
            const auto pg = squash(p.g->print()), ph = squash(p.h->print());
            no_unit_sides = no_unit_sides && pg != "1" && ph != "1";
        }
        const auto atomic = pairs_of("sin(x)");
        test::check("PP-06 no unit-side pairs; atomic f yields an empty list",
                    no_unit_sides && atomic.empty(),
                    std::to_string(atomic.size()) + " pairs for sin(x)");
    }

    // PP-07: exactly one possibility IS the answer — returned directly, not
    // buried in a one-element list for the caller to unwrap.
    {
        auto e1 = parse("(x-1)*(x+1)");
        auto single = algebra::only_product_pair(*e1);
        auto e2 = parse("x*exp(x)");
        auto single2 = algebra::only_product_pair(*e2);
        // Ambiguity and emptiness are facts, not errors: both nullopt.
        auto e3 = parse("6*x^2"); // two splits: 6*x^2 and x*6x
        auto ambiguous = algebra::only_product_pair(*e3);
        auto e4 = parse("sin(x)"); // atomic: nothing to decompose
        auto none = algebra::only_product_pair(*e4);
        test::check("PP-07 unique decomposition returns the pair; 0/N cases are nullopt",
                    single && squash(single->g->print()) == "x-1"
                        && squash(single->h->print()) == "x+1" && single2 && !ambiguous && !none,
                    "");
    }
}

} // namespace expr_tests