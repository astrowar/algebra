// Expression tests — M3 of TODO_PATTERN_MATCHING_AVANCADO: guarded AC matching
// (S11 of the external spec). The guard runs on COMPLETE candidates and its
// rejection re-enters the backtracking — PM-295 is the critical row: an UNKNOWN
// branch must never hide a proven match found later. Verdict mapping (§2.1):
// matched ⇔ a fully valid candidate exists; saw_undecided carries the honest
// "some branch stayed Unknown"; limit stays a limit (never folded here).
#include "expression_framework.hpp"

#include <algebra/matching/matching_ac.hpp>
#include <algebra/parser/parser.hpp>

#include <functional>
#include <iostream>
#include <optional>
#include <set>
#include <string>

namespace expr_tests {

namespace {
using namespace algebra;

auto vars_of(const Expr& e, std::set<std::string>& out) -> void {
    if (e.op == Expr::Op::Variable) { out.insert(std::string(e.name())); return; }
    if (e.lhs) vars_of(*e.lhs, out);
    if (e.rhs) vars_of(*e.rhs, out);
    for (const auto& a : e.args()) vars_of(*a, out);
}

// free_of(candidate_name, literal): structural absence of the literal in the
// bound tree (the spec's definition — not a semantic-independence claim).
auto free_of(std::string cand, std::string lit) -> MatchGuard {
    return [cand, lit](const Bindings& b) -> GuardVerdict {
        auto it = b.find(algebra::intern_name(cand));
        if (it == b.end() || !it->second) return GuardVerdict::Unknown;
        std::set<std::string> vs;
        vars_of(*it->second, vs);
        return vs.count(lit) ? GuardVerdict::False : GuardVerdict::True;
    };
}

auto contains(std::string cand, std::string lit) -> MatchGuard {
    auto fo = free_of(std::move(cand), std::move(lit));
    return [fo](const Bindings& b) -> GuardVerdict {
        const auto v = fo(b);
        if (v == GuardVerdict::True) return GuardVerdict::False;
        if (v == GuardVerdict::False) return GuardVerdict::True;
        return GuardVerdict::Unknown;
    };
}

auto is_integer_n(std::string cand) -> MatchGuard {
    return [cand](const Bindings& b) -> GuardVerdict {
        auto it = b.find(algebra::intern_name(cand));
        if (it == b.end() || !it->second) return GuardVerdict::Unknown;
        const auto v = N(*it->second);
        if (!v.ok()) return GuardVerdict::Unknown;
        return v.as_int() ? GuardVerdict::True : GuardVerdict::False;
    };
}

auto not_neg_one_n() -> MatchGuard {
    return [](const Bindings& b) -> GuardVerdict {
        auto it = b.find(algebra::intern_name("n"));
        if (it == b.end() || !it->second) return GuardVerdict::Unknown;
        const auto v = N(*it->second);
        if (!v.ok()) return GuardVerdict::Unknown;
        return v == NumValue{std::int64_t{-1}} ? GuardVerdict::False
                                               : GuardVerdict::True;
    };
}

auto positive_n(std::string cand, std::set<std::string> assumed_positive_nums) -> MatchGuard {
    return [cand, assumed_positive_nums](const Bindings& b) -> GuardVerdict {
        auto it = b.find(algebra::intern_name(cand));
        if (it == b.end() || !it->second) return GuardVerdict::Unknown;
        const auto v = N(*it->second);
        if (v.ok() && v.as_int()) return v > NumValue{std::int64_t{0}}
            ? GuardVerdict::True : GuardVerdict::False;
        // Symbolic side: decidable only under the recorded assumption set.
        std::set<std::string> vs;
        vars_of(*it->second, vs);
        if (vs.size() == 1 && assumed_positive_nums.count(*vs.begin()))
            return GuardVerdict::True;
        return GuardVerdict::Unknown;
    };
}

auto negative_pair() -> MatchGuard {   // x<0 && y<0 assumed: positives refuted
    return [](const Bindings&) -> GuardVerdict { return GuardVerdict::False; };
}

auto distinct_ab() -> MatchGuard {
    return [](const Bindings& b) -> GuardVerdict {
        auto ia = b.find(algebra::intern_name("a")),
             ib = b.find(algebra::intern_name("b"));
        if (ia == b.end() || ib == b.end() || !ia->second || !ib->second)
            return GuardVerdict::Unknown;
        return structurally_equal(*ia->second, *ib->second) ? GuardVerdict::False
                                              : GuardVerdict::True;
    };
}

auto gm(const char* id, const char* subject, const char* pattern,
        std::set<std::string> vars, MatchGuard guard, bool expect_matched,
        bool expect_undecided = false) -> void {
    auto e = parse(subject);
    auto p = parse(pattern);
    if (!e || !p) { test::fail(id, "parse failure"); return; }
    std::set<algebra::SymbolId> var_ids;
    for (const auto& v : vars) var_ids.insert(algebra::intern_name(v));
    auto r = match_ac_guarded(*e, *p, std::move(var_ids), std::move(guard));
    bool ok = r.matched == expect_matched && r.saw_undecided == expect_undecided;
    if (ok && r.matched) {
        auto rebuilt = instantiate_bindings(*p, r.bindings);
        ok = rebuilt && ac_equivalent(*rebuilt, *e);
    }
    if (!ok)
        test::fail(id, std::string(subject) + " ~ " + std::string(pattern)
                       + " — matched=" + std::to_string(r.matched)
                       + " undecided=" + std::to_string(r.saw_undecided)
                       + " (stop=" + std::to_string(static_cast<int>(r.stop)) + ")");
    else
        test::check(id, true);
}
} // namespace

auto run_match_guard() -> void {
    using namespace algebra;
    std::cout << "\n== Guarded AC matching (MG, S11/M3) ==\n";

    // PM-281..285: free_of on coefficients/exponents.
    gm("PM-281", "3*x^2",      "a*x^n", {"a", "n"}, free_of("a", "x"), true);
    gm("PM-282", "sin(y)*x^2", "a*x^n", {"a", "n"}, free_of("a", "x"), true);
    gm("PM-283", "sin(x)*x^2", "a*x^n", {"a", "n"}, free_of("a", "x"), false);
    gm("PM-284", "3*x^y",      "a*x^n", {"a", "n"}, free_of("n", "x"), true);
    gm("PM-285", "3*x^sin(x)", "a*x^n", {"a", "n"}, free_of("n", "x"), false);

    // PM-286..292: numeric predicates with and without assumptions.
    gm("PM-286", "3*x^(-1)", "a*x^n", {"a", "n"}, not_neg_one_n(), false);
    gm("PM-287", "3*x^2",    "a*x^n", {"a", "n"}, is_integer_n("n"), true);
    gm("PM-288", "3*x^(1/2)", "a*x^n", {"a", "n"}, is_integer_n("n"), false);
    gm("PM-289", "3*x^y",    "a*x^n", {"a", "n"}, is_integer_n("n"), false, true);
    gm("PM-290", "3*x^(-2)", "a*x^n", {"a", "n"},
       positive_n("n", {}), false);
    gm("PM-291", "3*x^y",    "a*x^n", {"a", "n"},
       positive_n("n", {"y"}), true);   // assume y integer-positive context
    gm("PM-292", "3*x^y",    "a*x^n", {"a", "n"},
       [](const Bindings& b) -> GuardVerdict {   // assume y = 1/2
           auto it = b.find(algebra::intern_name("n"));
           if (it == b.end() || !it->second) return GuardVerdict::Unknown;
           std::set<std::string> vs;
           vars_of(*it->second, vs);
           const auto v = N(*it->second);
           if (v.ok())   // literal exponent decides on its own
               return v.as_int() ? GuardVerdict::True : GuardVerdict::False;
           // Symbolic: decidable ONLY through the recorded assumption y = 1/2.
           if (vs.size() == 1 && vs.count("y"))
               return GuardVerdict::False;       // 1/2 is not an integer
           return GuardVerdict::Unknown;
       }, false);

    // PM-293/294: contains/free_of across an AC bag (needs the trail machinery).
    gm("PM-293", "x*y*z", "a*b", {"a", "b"},
       [](const Bindings& b) -> GuardVerdict {
           const auto fa = free_of("a", "x")(b);
           const auto fb = free_of("b", "z")(b);
           if (fa == GuardVerdict::Unknown || fb == GuardVerdict::Unknown)
               return GuardVerdict::Unknown;
           const bool a_has_x = !(fa == GuardVerdict::True);
           const bool b_has_z = !(fb == GuardVerdict::True);
           return (a_has_x && b_has_z) ? GuardVerdict::True : GuardVerdict::False;
       }, true);
    gm("PM-294", "x*y*z", "a*b", {"a", "b"},
       [](const Bindings& b) -> GuardVerdict {
           const auto cx = contains("a", "x")(b);
           const auto cb = contains("b", "x")(b);
           if (cx == GuardVerdict::False || cb == GuardVerdict::False)
               return GuardVerdict::False;
           if (cx == GuardVerdict::Unknown || cb == GuardVerdict::Unknown)
               return GuardVerdict::Unknown;
           return GuardVerdict::False;   // both contain x: disjoint groups forbid it
       }, false);

    // PM-295 — THE critical row: an Unknown first candidate must not hide the
    // proven match that comes later in the search order. The undecided flag
    // MAY coexist with the match — §2.1 lets MATCH win; Unknown never infects
    // a proven result (it only reports what stayed open elsewhere).
    gm("PM-295", "x+2", "a+b", {"a", "b"}, positive_n("a", {}), true, true);
    // PM-296/297: same query with no assumptions → Unknown verdict; with x<0
    // and y<0 assumed → decisive refutation.
    gm("PM-296", "x+y", "a+b", {"a", "b"}, positive_n("a", {}), false, true);
    gm("PM-297", "x+y", "a+b", {"a", "b"}, negative_pair(), false);
    // PM-298: f(x,x) ~ f(?a,?b) with a != b — every candidate binds both to x.
    gm("PM-298", "f(x,x)", "f(a,b)", {"a", "b"}, distinct_ab(), false);
}

} // namespace expr_tests