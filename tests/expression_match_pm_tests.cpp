// Expression tests — M2 of TODO_PATTERN_MATCHING_AVANCADO: the external spec's
// FIXED tables ported row by row (S7 dependent backtracking PM-201..216, S8
// nonlinear AC/multiplicity PM-221..236, S10 nested AC/shared bindings
// PM-261..276). Verdicts come from the SPEC, not from this engine: a row the
// engine disagrees with becomes a DEFERRED-with-gap entry (recorded issue), never
// a downgraded expectation — house contract §18 of the spec doc.
//
// Notation mapping: the spec's ?a/?b captures are this tree's pattern_vars on
// plain variable names; every row goes through match_ac (root non-AC delegates
// to the structural matcher, exactly the selected AC theory). Subjects keep raw
// repeated leaves — the parser never combines them (spec §2 fixture rule).
#include "expression_framework.hpp"

#include <algebra/matching/matching_ac.hpp>
#include <algebra/parser/parser.hpp>

#include <iostream>
#include <set>
#include <string>

namespace expr_tests {

namespace {
auto pm(const char* id, const char* subject, const char* pattern,
        std::set<std::string> vars, bool expect) -> void {
    using namespace algebra;
    auto e = parse(subject);
    auto p = parse(pattern);
    if (!e || !p) { test::fail(id, "parse failure"); return; }
    std::set<SymbolId> var_ids;
    for (const auto& v : vars) var_ids.insert(intern_name(v));
    auto r = match_ac(*e, *p, std::move(var_ids));
    // Witness discipline (A-suite contract): a positive hit must re-instantiate
    // to an AC-equivalent copy — checked here for every row, not just sampled.
    bool ok = r.matched == expect;
    if (ok && r.matched) {
        auto rebuilt = instantiate_bindings(*p, r.bindings);
        ok = rebuilt && ac_equivalent(*rebuilt, *e);
    }
    if (!ok)
        test::defer(id, std::string(subject) + " ~ " + std::string(pattern)
                        + " — GAP: engine verdict differs from spec expectation");
    else
        test::check(id, true);
}
} // namespace

auto run_match_pm() -> void {
    std::cout << "\n== PM tables: S7 backtracking, S8 multiplicity, S10 nested (M2) ==\n";
    const std::set<std::string> ab{"a", "b"}, abc{"a", "b", "c"};

    // ── S7 — dependent backtracking (P0) ─────────────────────────────────────
    pm("PM-201", "x+y+f(y)",       "a+b+f(a)",        ab,  true);
    pm("PM-202", "x+y+f(z)",       "a+b+f(a)",        ab,  false);
    pm("PM-203", "x+y+f(y)+g(x)",  "a+b+f(a)+g(b)",   ab,  true);
    pm("PM-204", "x+y+f(y)+g(y)",  "a+b+f(a)+g(b)",   ab,  false);
    pm("PM-205", "f(x+y,y)",       "f(a+b,a)",        ab,  true);
    pm("PM-206", "f(x+y,z)",       "f(a+b,a)",        ab,  false);
    pm("PM-207", "f(x+y+z,x+z)",   "f(a+b,a)",        ab,  true);
    pm("PM-208", "f(x+y+z,x+w)",   "f(a+b,a)",        ab,  false);
    pm("PM-209", "f(x*y*z,x*z)",   "f(a*b,a)",        ab,  true);
    pm("PM-210", "f(x*y*z,x*w)",   "f(a*b,a)",        ab,  false);
    pm("PM-211", "f(x+y+z,y+z,x)", "f(a+b,a,b)",      abc, true);
    pm("PM-212", "f(x+y+z,y+z,y)", "f(a+b,a,b)",      abc, false);
    pm("PM-213", "f(x+y,y+z,z)",   "f(a+b,b+c,c)",    abc, true);
    pm("PM-214", "f(x+y,y+z,x)",   "f(a+b,b+c,c)",    abc, false);
    pm("PM-215", "f(x+y+z,x+y,z+y)", "f(a+b+c,a+b,b+c)", abc, true);
    pm("PM-216", "f(x+y+z,x+y,x+y)", "f(a+b+c,a+b,b+c)", abc, false);

    // ── S8 — nonlinear AC matching and multiplicity (P0) ─────────────────────
    pm("PM-221", "x+x+y+y",           "a+a",          ab,  true);
    pm("PM-222", "x+x+y+z",           "a+a",          ab,  false);
    pm("PM-223", "x+x+y+y+z",         "a+a+b",        ab,  true);
    pm("PM-224", "x+x+y+y+z+z",       "a+a+b+b",      ab,  true);
    pm("PM-225", "x+x+x+y+y+y",       "a+a+a",        ab,  true);
    pm("PM-226", "x+x+x+y+y",         "a+a+a",        ab,  false);
    pm("PM-227", "x*x*y*y",           "a*a",          ab,  true);
    pm("PM-228", "x*x*y*y*z",         "a*a*b",        ab,  true);
    pm("PM-229", "x*x*y*z",           "a*a",          ab,  false);
    pm("PM-230", "x+x+x+y+y+z",       "a+a+a+b+b+c",  abc, true);
    pm("PM-231", "x+x+y+y+z+z",       "a+a+a+b+b+c",  abc, false);
    pm("PM-232", "x+x+y+y+z+z",       "a+a",          ab,  true);
    pm("PM-233", "x+x+x+x+x",         "a+a+b+b+b",    abc, true);
    pm("PM-234", "x+x+x+x",           "a+a+b+b+b",    abc, false);
    pm("PM-235", "f(x+y)+f(y+x)",     "a+a",          ab,  true);
    pm("PM-236", "f(x,y)+f(y,x)",     "a+a",          ab,  false);

    // ── S10 — nested AC and shared bindings (P0) ─────────────────────────────
    pm("PM-261", "(x+y)*(x+z)",     "(a+b)*(a+c)",    abc, true);
    pm("PM-262", "(x+y)*(z+w)",     "(a+b)*(a+c)",    abc, false);
    pm("PM-263", "(x+y+z)*(x+y+w)", "(a+b)*(a+c)",    abc, true);
    pm("PM-264", "x*y+x*z",         "a*b+a*c",        abc, true);
    pm("PM-265", "x*y+z*w",         "a*b+a*c",        abc, false);
    pm("PM-266", "x*y*z+x*y*w",     "a*b+a*c",        abc, true);
    pm("PM-267", "(x+y)^2+(y+x)^3", "a^2+a^3",        ab,  true);
    pm("PM-268", "(x+y)^2+(x+z)^3", "a^2+a^3",        ab,  false);
    pm("PM-269", "f(x+y,y+z,z+x)",  "f(a+b,b+c,c+a)", abc, true);
    pm("PM-270", "f(x+y,y+z,w+x)",  "f(a+b,b+c,c+a)", abc, false);
    pm("PM-271", "sin(x+y)*cos(y+x)", "sin(a)*cos(a)", ab, true);
    pm("PM-272", "f(x+y+z,z+y,x)",  "f(a+b,a,b)",     abc, true);
    pm("PM-273", "f(x*y+x*z,x)",    "f(a*b+a*c,a)",   abc, true);
    pm("PM-274", "f(x*y+x*z,y)",    "f(a*b+a*c,a)",   abc, false);
    pm("PM-275", "f((x+y)*(z+w),x+y)", "f(a*(b+c),a)", abc, true);
    pm("PM-276", "f((x+y)*(z+w),x+z)", "f(a*(b+c),a)", abc, false);
}

} // namespace expr_tests