#pragma once
// Shared helpers for the expression test sections (expression_*_tests.cpp).
// Each helper parses (numeric type lives on the Number leaves), runs the
// operation under test, and reports through the shared harness (framework.hpp)
// — a failing check always looks the same no matter which file it comes from.
//
//   expect_print        the generic "printed form matches" gate (framework)
//   expect_simplify     parse → simplify → compare (print, squash, or structural)
//   expect_simplify_assumed  the same under an assumptions set
//   expect_expand       parse → expand → compare
//   expect_low          parse → simplify_low → compare (the cheap structural pass)
//   expect_trig         parse → trig_reduce/trig_expand → compare
//   expect_eval         parse → evaluate == integer
//   expect_match        parse both sides; structural match agrees with `expect`
//   expect_match_ac     AC root match, with the §3.2 re-instantiation witness
//   expect_derivative   parse → d/d var → compare
//   check_structure     a bare structural (AST-level) assertion
//   expect_canon_eq     C(a) vs C(b) equal (or distinct) as expected
//   expect_canon_idem   C(C(e)) == C(e)
//   expect_canon_print  C(a) prints exactly as expected (locks ordering)
#include "framework.hpp"
#include <algebra/condition/condition.hpp>

#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/manipulation/manipulation.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/matching/matching_ac.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/simplify/simplify_context.hpp>
#include <algebra/simplify/simplify_low.hpp>
#include <algebra/trig/trig.hpp>

#include <cstdint>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

namespace test {

// Test-side boundary: the numeric lib renders into caller buffers, never text.
inline auto num_text(const algebra::NumValue& v) -> std::string {
    char buf[96]; const std::size_t n = algebra::to_string(v, buf, sizeof buf);
    return std::string(buf, n < sizeof buf ? n : sizeof buf - 1);
}

// parse → simplify → matches `expected` (exact print, squash, or structural).
inline auto expect_simplify(const char* input, const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto s = simplify(std::move(e));
    auto printed = s->print();
    bool ok = forms_equal(printed, expected);
    if (!ok) {
        auto exp_e = parse(expected);
        if (exp_e && structurally_equal(*s, *exp_e)) ok = true;
    }
    check(input, ok, printed + " (expected " + expected + ")");
}

// parse → simplify under assumptions → matches `expected`
// (WL parity: Simplify[expr, assumptions]).
inline auto expect_simplify_assumed(const char* input, const char* assumptions,
                                   const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto s = simplify(std::move(e), assumptions);
    auto printed = s->print();
    check((std::string(input) + " {" + assumptions + "}"),
          printed == expected,
          printed + " (expected " + expected + ")");
}

// parse → expand → matches `expected` (locks distribution behavior).
inline auto expect_expand(const char* input, const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto x = expand(std::move(e));
    expect_print((std::string("expand ") + input), x->print(), expected);
}

// parse → simplify_low → matches `expected` (the cheap structural pass).
inline auto expect_low(const char* input, const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto r = simplify_low(std::move(e));
    expect_print((std::string("low ") + input), r->print(), expected);
}

// parse → trig_reduce / trig_expand → matches `expected` exactly. The trig
// sections are acceptance tables (TR-01..), so this pins the exact printed
// form — unlike the squash-tolerant expect_expand/expect_low — via the shared gate.
inline auto expect_trig(const char* op, const char* input,
                       const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto r = (std::string(op) == "reduce") ? trig_reduce(std::move(e))
                                           : trig_expand(std::move(e));
    auto got = r->print();
    check((std::string(op) + "(" + input + ")"), got == expected,
          got + " (expected " + expected + ")");
}

// parse → evaluate == expected.
inline auto expect_eval(const char* input, std::int64_t expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto val = e->evaluate();
    check(input, val == NumValue{expected}, "evaluated to " + num_text(val));
}

// parse both sides; structural match of `input` against `pattern` with the
// given pattern variables must agree with `expect`.
// Metavariable names cross the matcher API as SYMBOL IDS since the P4 migration.
inline auto ids_of(const std::set<std::string>& ns) -> std::set<algebra::SymbolId> {
    std::set<algebra::SymbolId> out;
    for (const auto& v : ns) out.insert(algebra::intern_name(v));
    return out;
}
inline auto expect_match(const char* input, const char* pattern,
                         const std::set<std::string>& pvars, bool expect)
    -> void {
    using namespace algebra;
    auto e = parse(input);
    auto p = parse(pattern);
    auto r = match(*e, *p, ids_of(pvars));
    check((std::string(input) + " ~ " + pattern), r.matched == expect,
          "expected " + std::string(expect ? "MATCH" : "NO MATCH") +
              ", got " + (r.matched ? "MATCH" : "NO MATCH"));
}

// parse both sides; AC root match (plan P2). Positive case validated with the
// §3.2 witness: re-instantiate and require AC-equivalence with the target.
inline auto expect_match_ac(const char* input, const char* pattern,
                            const std::set<std::string>& pvars, bool expect) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto p = parse(pattern);
    auto r = match_ac(*e, *p, ids_of(pvars));
    bool ok = (r.matched == expect);
    if (ok && expect) {
        auto inst = instantiate_bindings(*p, r.bindings);
        ok = ac_equivalent(*e, *inst);
    }
    check((std::string(input) + " ~ " + pattern), ok,
          "expected " + std::string(expect ? "AC MATCH" : "no match") +
              ", got " + (r.matched ? "AC MATCH" : "no match"));
}

// parse → d/d`var` → matches `expected`.
inline auto expect_derivative(const char* input, const char* var,
                              const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto d = derivative(std::move(e), var);
    expect_print((std::string("d/d") + var + " " + input), d->print(),
                 expected);
}

// A bare structural (AST-level) assertion, reported through the shared gate.
inline auto check_structure(const char* label, bool ok, const std::string& desc) -> void {
    check(label, ok, desc);
}

// CA: two inputs canonicalize to structurally equal (or distinct) forms.
inline auto expect_canon_eq(const char* label, const char* a, const char* b,
                            bool expect_equal) -> void {
    using namespace algebra;
    auto ca = canonicalize(parse(a));
    auto cb = canonicalize(parse(b));
    bool eq = structurally_equal(*ca, *cb);
    check(label, eq == expect_equal,
          "C(" + std::string(a) + ") vs C(" + b + ") — expected " +
              (expect_equal ? "equal" : "distinct") +
              ", got " + (eq ? "equal" : "distinct") +
              "  [" + ca->print() + " | " + cb->print() + "]");
}

// CA: C(C(e)) is structurally equal to C(e) (idempotence).
inline auto expect_canon_idem(const char* label, const char* a) -> void {
    using namespace algebra;
    auto c1 = canonicalize(parse(a));
    auto c2 = canonicalize(c1->clone());
    check(label, structurally_equal(*c1, *c2),
          "not idempotent for " + std::string(a));
}

// CA: canonical form prints exactly as expected (locks the ordering policy).
inline auto expect_canon_print(const char* label, const char* a,
                               const char* expected) -> void {
    using namespace algebra;
    auto c = canonicalize(parse(a));
    auto got = c->print();
    check(label, forms_equal(got, expected), got + " (expected " + expected + ")");
}

}  // namespace test
