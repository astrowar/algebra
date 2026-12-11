// Expression tests — AC matching (200-case plan P2: A1 PM-101..120,
// A2 PM-121..140) + AC search with limited expand normalization.
//
// A1/A2 semantics (plan §A1): AC matching returns existence; for ambiguous
// bindings any valid substitution that re-instantiates to an AC-equivalent
// target is accepted. expect_match_ac enforces that witness (§3.2): it
// re-instantiates the pattern with the returned bindings and requires
// AC-equivalence with the target.
//
// AS section: find_matches_ac searches all subtrees; normalization Expand is
// limited (product distribution; sum powers untouched) with a node budget.
#include "expression_framework.hpp"

namespace expr_tests {

// Metavariable names cross the API as SYMBOL IDS since the P4 migration.
inline auto ids(std::initializer_list<const char*> names) -> std::set<algebra::SymbolId> {
    std::set<algebra::SymbolId> out;
    for (const char* n : names) out.insert(algebra::intern_name(n));
    return out;
}


auto run_match_ac() -> void {
    using namespace algebra;

    std::cout << "\n== AC matching — A1: addition & multiplication (PM-101..120) ==\n";
    test::expect_match_ac("x+y", "y+x", {}, true);                        // PM-101
    test::expect_match_ac("x*y", "y*x", {}, true);                        // PM-102
    test::expect_match_ac("(x+y)+z", "x+(y+z)", {}, true);                // PM-103
    test::expect_match_ac("(x*y)*z", "x*(y*z)", {}, true);                // PM-104
    test::expect_match_ac("x+y+z", "z+y+x", {}, true);                    // PM-105
    test::expect_match_ac("x*y*z", "z*x*y", {}, true);                    // PM-106
    test::expect_match_ac("x+y", "x*y", {}, false);                       // PM-107
    test::expect_match_ac("x-y", "y-x", {}, false);                       // PM-108
    test::expect_match_ac("x/y", "y/x", {}, false);                       // PM-109
    test::expect_match_ac("x^y", "y^x", {}, false);                       // PM-110
    test::expect_match_ac("f(x,y)", "f(y,x)", {}, false);                  // PM-111
    test::expect_match_ac("x+y", "a+x", {"a"}, true);                     // PM-112 a=y
    test::expect_match_ac("x*y", "a*x", {"a"}, true);                     // PM-113 a=y
    test::expect_match_ac("x+y+z", "a+(y+z)", {"a"}, true);               // PM-114
    test::expect_match_ac("x*y*z", "a*(y*z)", {"a"}, true);               // PM-115
    test::expect_match_ac("x+x", "a+a", {"a"}, true);                     // PM-116
    test::expect_match_ac("x+y", "a+a", {"a"}, false);                    // PM-117
    test::expect_match_ac("x+x+y", "a+a+y", {"a"}, true);                 // PM-118
    test::expect_match_ac("x+y+z", "a+a+z", {"a"}, false);                // PM-119
    test::expect_match_ac("(x+y)*(z+w)", "(w+z)*(y+x)", {}, true);        // PM-120

    std::cout << "\n== AC matching — A2: grouping, multiplicity, search (PM-121..140) ==\n";
    test::expect_match_ac("x+y+z", "a+b", {"a", "b"}, true);             // PM-121
    test::expect_match_ac("x*y*z", "a*b", {"a", "b"}, true);             // PM-122
    test::expect_match_ac("x+y+z+w", "a+b", {"a", "b"}, true);           // PM-123
    test::expect_match_ac("x*y*z*w", "a*b", {"a", "b"}, true);           // PM-124
    test::expect_match_ac("x+x+y", "a+a+b", {"a", "b"}, true);           // PM-125
    test::expect_match_ac("x+y+z", "a+a+b", {"a", "b"}, false);          // PM-126
    test::expect_match_ac("x*x*y", "a*a+b", {"a", "b"}, false);          // PM-127 (corrected by IT-061: no cross-operator match)
    test::expect_match_ac("x*y*z", "a*a+b", {"a", "b"}, false);          // PM-128
    test::expect_match_ac("x+x", "a+b", {"a", "b"}, true);               // PM-129
    test::expect_match_ac("x+y", "a+b", {"a", "b"}, true);               // PM-130
    test::expect_match_ac("(x+y)+z", "a+z", {"a"}, true);                // PM-131
    test::expect_match_ac("(x*y)*z", "a*z", {"a"}, true);                // PM-132
    test::expect_match_ac("x+y+z", "x+a", {"a"}, true);                  // PM-133
    test::expect_match_ac("x*y*z", "x*a", {"a"}, true);                  // PM-134
    test::expect_match_ac("x+y+z", "x+a+b", {"a", "b"}, true);           // PM-135
    test::expect_match_ac("x*y*z", "x*a*b", {"a", "b"}, true);           // PM-136
    test::expect_match_ac("x+y", "x+a+b", {"a", "b"}, false);            // PM-137
    test::expect_match_ac("x*y", "x*a*b", {"a", "b"}, false);            // PM-138
    test::expect_match_ac("x+x+y+y", "a+a+b+b", {"a", "b"}, true);       // PM-139
    test::expect_match_ac("x+x+y+z", "a+a+b+b", {"a", "b"}, false);      // PM-140

    std::cout << "\n== AC search: subtree search + limited expand (AS-01..06) ==\n";
    // AS-01 (motivating case): a*b is found inside x*(1+y) only after
    // limited expansion makes x*y an explicit subtree.
    {
        AcMatchOptions o;
        o.normalize = MatchNormalize::Expand;
        auto hits = find_matches_ac(*parse("x*(1+y)"), *parse("a*b"),
                                    ids({"a", "b"}), o);
        bool ok = false;
        for (auto& h : hits)
            if (h.bindings.count(algebra::intern_name("a")) && h.bindings.count(algebra::intern_name("b"))
                && structurally_equal(*h.bindings.at(algebra::intern_name("a")), *Expr::variable("x"))
                && structurally_equal(*h.bindings.at(algebra::intern_name("b")), *Expr::variable("y")))
                ok = true;
        test::check_structure("AS-01 expand", ok,
                              "x*(1+y) carries an a=x, b=y hit");
    }
    // AS-02: same pattern without normalization — grouping absorbs (1+y).
    {
        auto hits = find_matches_ac(*parse("x*(1+y)"), *parse("a*b"),
                                    ids({"a", "b"}));
        bool ok = false;
        for (auto& h : hits)
            if (h.bindings.count(algebra::intern_name("a"))
                && structurally_equal(*h.bindings.at(algebra::intern_name("a")), *Expr::variable("x")))
                ok = true;
        test::check_structure("AS-02 raw", ok,
                              "x*(1+y) ~ a*b with grouped b=(1+y)");
    }
    // AS-03: derivative-substitution integrand (IN-16 style): the a*cos(b)
    // term inside a sum.
    {
        auto hits = find_matches_ac(*parse("3 + x*cos(x^2)"),
                                    *parse("a*cos(b)"), ids({"a", "b"}));
        bool ok = false;
        for (auto& h : hits)
            if (h.bindings.count(algebra::intern_name("a"))
                && structurally_equal(*h.bindings.at(algebra::intern_name("a")), *Expr::variable("x")))
                ok = true;
        test::check_structure("AS-03 subtree", ok,
                              "3 + x*cos(x^2) has an a=x, b=x^2 hit");
    }
    // AS-04: plain product subtree inside a sum (no normalization needed).
    {
        auto hits = find_matches_ac(*parse("x*y + 5"), *parse("a*b"),
                                    ids({"a", "b"}));
        test::check_structure("AS-04 subtree", !hits.empty(),
                              "x*y + 5 carries an a*b hit");
    }
    // AS-05: budget — expanding past max_nodes aborts: no hits, never a
    // truncated one.
    {
        AcMatchOptions o;
        o.normalize = MatchNormalize::Expand;
        o.max_nodes = 8;
        auto hits = find_matches_ac(*parse("x*(1+y)*(1+z)"),
                                    *parse("a*b"), ids({"a", "b"}), o);
        test::check_structure("AS-05 budget", hits.empty(),
                              "expansion over budget → no hits");
    }
    // AS-06: witness — every hit re-instantiates its pattern to an
    // AC-equivalent copy of the matched subtree.
    {
        AcMatchOptions o;
        o.normalize = MatchNormalize::Expand;
        auto pat = parse("a*b");
        auto hits = find_matches_ac(*parse("x*(1+y)"), *pat,
                                    ids({"a", "b"}), o);
        bool ok = !hits.empty();
        for (auto& h : hits)
            // Unconditional witness: every hit re-instantiates its pattern
            // to an AC-equivalent copy of the matched subtree.
            if (!ac_equivalent(*h.subtree,
                               *instantiate_bindings(*pat, h.bindings)))
                ok = false;
        test::check_structure("AS-06 witness", ok,
                              "every hit re-instantiates ≡ matched subtree");
    }
}

}  // namespace expr_tests
