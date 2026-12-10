// Expression tests — matcher status honesty (MS series): the external spec's
// §2.1 contract ("a limit is never a mathematically established NO_MATCH")
// mapped onto this tree's MatchOutcome/AcSearchResult (TODO M1). Every verdict
// line here pins WHICH kind of answer came back, not just matched/not-matched.
#include "expression_framework.hpp"

#include <algebra/matching/matching_ac.hpp>
#include <algebra/parser/parser.hpp>

#include <iostream>
#include <string>

namespace expr_tests {

auto run_match_status() -> void {
    using namespace algebra;
    std::cout << "\n== Matcher status honesty (MS) ==\n";

    // MS-01: a structural MATCH carries outcome=Matched alongside the witness.
    {
        auto r = match(*parse("x+y"), *parse("u+v"), {"u", "v"});
        test::check("MS-01 structural match reports Matched + bindings",
                    r.matched && r.outcome == MatchOutcome::Matched
                    && r.bindings.size() == 2 && r.reason.empty());
    }

    // MS-02: a structural NEGATIVE is exhaustive — NoMatch, never LimitExceeded
    // (the structural matcher carries no budget).
    {
        auto r = match(*parse("x+y"), *parse("x*y"), {});
        test::check("MS-02 structural negative is decisive NoMatch",
                    !r.matched && r.outcome == MatchOutcome::NoMatch
                    && r.reason.empty());
    }

    // Shared fixture: a product whose Expand form outgrows a tiny node budget.
    auto big = [] { return parse("(x+y+z+w)*(a+b+c+d)"); };

    // MS-03: match_ac with an exceeded expansion budget reports LimitExceeded
    // WITH a reason — inconclusive by contract, never folded into NoMatch.
    {
        AcMatchOptions opts;
        opts.normalize = MatchNormalize::Expand;
        opts.max_nodes = 8;
        auto r = match_ac(*big(), *parse("u+v"), {"u", "v"}, opts);
        test::check("MS-03 exceeded expansion budget -> LimitExceeded + reason",
                    !r.matched && r.outcome == MatchOutcome::LimitExceeded
                    && !r.reason.empty(), r.reason);
    }

    // MS-04: the SAME query under a sufficient budget is decisive — either a
    // Matched witness or an exhaustive NoMatch, never a limit.
    {
        AcMatchOptions opts;
        opts.normalize = MatchNormalize::Expand;   // max_nodes stays generous
        auto r = match_ac(*big(), *parse("u*v"), {"u", "v"}, opts);
        test::check("MS-04 same query within budget -> decisive verdict",
                    r.outcome != MatchOutcome::LimitExceeded);
    }

    // MS-05: find_matches_ac_checked keeps budget-exceeded apart from the empty
    // definitive negative; MS-06 pins the legacy entry's documented behavior.
    {
        AcMatchOptions opts;
        opts.normalize = MatchNormalize::Expand;
        opts.max_nodes = 8;
        auto over = find_matches_ac_checked(*big(), *parse("u+v"), {"u", "v"}, opts);
        bool ok_over = over.hits.empty()
                    && over.outcome == MatchOutcome::LimitExceeded
                    && !over.reason.empty();

        AcMatchOptions roomy;
        roomy.normalize = MatchNormalize::Expand;
        auto none = find_matches_ac_checked(*big(), *parse("sin(u)+sin(v)"),
                                            {"u", "v"}, roomy);
        bool ok_none = none.hits.empty()
                    && none.outcome == MatchOutcome::NoMatch;

        auto hit = find_matches_ac_checked(*big(), *parse("u+w"), {"u", "w"}, roomy);
        // Root-position verdict rides in outcome (here the bag DOES match at
        // the root); witnesses list every position including the root.
        bool ok_hit = !hit.hits.empty() && hit.outcome == MatchOutcome::Matched;
        test::check("MS-05a checked search: exceeded budget reports LimitExceeded",
                    ok_over, over.reason);
        test::check("MS-05b checked search: exhaustive negative stays NoMatch", ok_none);
        test::check("MS-05c checked search: witnesses + root outcome", ok_hit);

        auto legacy_over = find_matches_ac(*big(), *parse("u+v"), {"u", "v"}, opts);
        auto legacy_ok   = find_matches_ac(*big(), *parse("u*w"), {"u", "w"}, roomy);
        test::check("MS-06 legacy entry unchanged (compat): empty on limit, hits otherwise",
                    legacy_over.empty() && !legacy_ok.empty());
    }
}

} // namespace expr_tests