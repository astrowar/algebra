// Expression tests — declarative axiom registry (AXM): validation, shadowing
// veto, and the same-LHS contradiction scan through the equality engine.
#include "expression_framework.hpp"

#include <algebra/equality/equality_check.hpp>
#include <algebra/rules/axioms.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

auto run_axioms() -> void {
    using namespace algebra;
    std::cout << "\n== Axiom registry (AXM) ==\n";

    // AXM-01: a well-formed axiom round-trips: relation + quantifier domain.
    {
        std::string err;
        auto a = make_axiom_from_text("A1", "f(x)", "x*f(x - 1)", "x > 0", &err);
        bool ok = a && a->id == "A1" && a->lhs->print() == "f(x)"
                && a->domain && a->domain->op != Condition::Op::False;
        test::check("AXM-01 recurrence axiom with domain builds", ok,
                    a ? a->lhs->print() + " == " + a->rhs->print() : err);
    }

    // AXM-02: no domain ⇒ refused (consistency verdicts are domain-relative).
    {
        std::string err;
        auto no_dom = make_axiom_from_text("A2", "f(x)", "x*f(x - 1)", "", &err);
        auto false_dom = make_axiom("A3", parse("f(x)"), parse("x"),
                                    Condition::false_c());
        auto null_side = make_axiom("A4", nullptr, parse("x"), Condition::true_c());
        test::check("AXM-02 missing/false/null parts are refused",
                    !no_dom && !false_dom && !null_side && !err.empty(), err);
    }

    // AXM-03: built-in names are vetoed — funclib owns that knowledge.
    {
        // Each declare call gets its OWN freshly built bundle (move-only data).
        auto mkset = [] {
            std::vector<Axiom> v;
            if (auto a = make_axiom_from_text("B1", "sin(x)", "x", "x > 0"))
                v.push_back(std::move(*a));
            return v;
        };
        bool ok = axiom_name_vetoed("sin") && axiom_name_vetoed("log")
                && !axiom_name_vetoed("f")
                && !declare_axioms("sin", mkset())
                && !declare_axioms("", mkset())
                && !declare_axioms("f", {});   // empty set refuses too
        test::check("AXM-03 shadowing/empty bundles are refused", ok);
    }

    // AXM-04: contradictory knots — f(0)=0 vs f(0)=1 is a decisive conflict.
    {
        std::vector<Axiom> set;
        for (const char* src : {"A1|f(0)|0", "A2|f(0)|1"}) {
            std::string s(src);
            auto bar1 = s.find('|');
            auto bar2 = s.rfind('|');
            auto a = make_axiom_from_text(s.substr(0, bar1), s.substr(bar1 + 1, bar2 - bar1 - 1),
                                          s.substr(bar2 + 1), "x > 0");
            if (a) set.push_back(std::move(*a));
        }
        auto rep = find_axiom_conflicts(set);
        bool ok = rep.complete && rep.pairs.size() == 1
                && rep.pairs[0].first == "A1" && rep.pairs[0].second == "A2";
        test::check("AXM-04 f(0)=0 vs f(0)=1 reported as one conflict", ok);
    }

    // AXM-05: redundancy is NOT a conflict — Equal right-hand sides report nothing.
    {
        std::vector<Axiom> set;
        auto a1 = make_axiom_from_text("A1", "f(0)", "0", "x > 0");
        auto a2 = make_axiom_from_text("A2", "f(0)", "0 + 0", "x > 0");
        if (a1) set.push_back(std::move(*a1));
        if (a2) set.push_back(std::move(*a2));
        auto rep = find_axiom_conflicts(set);
        test::check("AXM-05 redundant axioms report no conflict",
                    rep.complete && rep.pairs.empty());
    }

    // AXM-06: inconclusive is NOT a conflict — Unknown reports nothing, and the
    // underlying identity (tan·cos vs sin) is pinned Unknown per the domain
    // contract (DC series).
    {
        std::vector<Axiom> set;
        auto a1 = make_axiom_from_text("A1", "f(x)", "tan(x)*cos(x)", "x > 0");
        auto a2 = make_axiom_from_text("A2", "f(x)", "sin(x)", "x > 0");
        if (a1) set.push_back(std::move(*a1));
        if (a2) set.push_back(std::move(*a2));
        auto rep = find_axiom_conflicts(set);
        auto res = equals(*parse("tan(x)*cos(x)"), *parse("sin(x)"));
        test::check("AXM-06 Unknown identities report no conflict (pinned Unknown)",
                    rep.complete && rep.pairs.empty()
                    && res.status == EqualityStatus::Unknown);
    }

    // AXM-07: different LHS never conflicts directly (instantiation inference
    // is Batch C/D territory — the scan compares what is asserted as-is).
    {
        std::vector<Axiom> set;
        auto a1 = make_axiom_from_text("A1", "f(x)", "x", "x > 0");
        auto a2 = make_axiom_from_text("A2", "f(y)", "y*y", "y > 0");
        if (a1) set.push_back(std::move(*a1));
        if (a2) set.push_back(std::move(*a2));
        auto rep = find_axiom_conflicts(set);
        test::check("AXM-07 distinct patterns are not directly comparable",
                    rep.complete && rep.pairs.empty());
    }
}

} // namespace expr_tests