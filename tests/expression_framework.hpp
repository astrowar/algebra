#pragma once
// Shared helpers for the expression test sections (expression_*_tests.cpp).
// All helpers parse (numeric type lives on the Number leaves), run the
// operation under test, and report through the shared counter
// (framework.hpp).
#include "framework.hpp"

#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/manipulation/manipulation.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/matching/matching_ac.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify_context.hpp>

#include <cstdint>
#include <set>
#include <string>

namespace test {

// ── Assertions that survive -DNDEBUG ─────────────────────────────────────────
// CMake's Release/RelWithDebInfo configurations add -DNDEBUG, which turns every
// plain assert() in the suite into a no-op: those checks would run (and cost)
// nothing in CI while looking like coverage. TEST_ASSERT is always live and
// reports through the same failure counter as check().
inline auto require_true(bool cond, const char* text, const char* file, int line)
    -> void {
    if (!cond) {
        std::cerr << "FAIL: assertion `" << text << "` at " << file << ':' << line
                  << '\n';
        ++g_failures;
    }
}

#define TEST_ASSERT(cond) \
    ::test::require_true(static_cast<bool>(cond), #cond, __FILE__, __LINE__)

// parse → simplify → prints exactly as expected.
inline auto expect_simplify(const char* input, const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto s = simplify(std::move(e));
    auto result = s->print();
    bool ok = (result == expected);
    if (!ok) {
        std::string s1 = result, s2 = expected;
        s1.erase(std::remove(s1.begin(), s1.end(), ' '), s1.end());
        s2.erase(std::remove(s2.begin(), s2.end(), ' '), s2.end());
        if (s1 == s2) ok = true;
    }
    if (!ok) {
        auto exp_e = parse(expected);
        if (exp_e && structurally_equal(*s, *exp_e)) ok = true;
    }
    if (!ok) {
        std::cerr << "FAIL: " << input << " → " << result
                  << " (expected: " << expected << ")\n";
        ++g_failures;
    } else {
        std::cout << "  " << input << " → " << result << "\n";
    }
}

// parse → simplify under assumptions → prints exactly as expected
// (WL parity: Simplify[expr, assumptions]).
inline auto expect_simplify_assumed(const char* input, const char* assumptions,
                                   const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto s = simplify(std::move(e), assumptions);
    auto result = s->print();
    bool ok = (result == expected);
    if (!ok) {
        std::cerr << "FAIL assumed: " << input << " {" << assumptions << "} → "
                  << result << " (expected: " << expected << ")\n";
        ++g_failures;
    } else {
        std::cout << "  " << input << " {" << assumptions << "} → "
                 << result << "\n";
    }
}

// parse → expand → prints exactly as expected (locks distribution behavior).
inline auto expect_expand(const char* input, const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto x = expand(std::move(e));
    auto result = x->print();
    bool ok = (result == expected);
    if (!ok) {
        std::cerr << "FAIL expand: " << input << " → " << result
                  << " (expected: " << expected << ")\n";
        ++g_failures;
    } else {
        std::cout << "  expand(" << input << ") → " << result << "\n";
    }
}

// parse → evaluate == expected.
inline auto expect_eval(const char* input, std::int64_t expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto val = e->evaluate();
    bool ok = (val == NumValue{expected});
    if (!ok) {
        std::cerr << "FAIL eval: " << input << " = " << val
                  << " (expected: " << expected << ")\n";
        ++g_failures;
    } else {
        std::cout << "  " << input << " = " << val << "\n";
    }
}

// parse both sides; structural match of `input` against `pattern` with the
// given pattern variables must agree with `expect`.
inline auto expect_match(const char* input, const char* pattern,
                  const std::set<std::string>& pvars, bool expect) -> void {
    using namespace algebra;
    auto e  = parse(input);
    auto p  = parse(pattern);
    auto r  = match(*e, *p, pvars);
    bool ok = (r.matched == expect);
    if (!ok) {
        std::cerr << "FAIL match: " << input << " ~ " << pattern
                  << " (expected " << (expect ? "MATCH" : "NO MATCH") << ")\n";
        ++g_failures;
    } else if (r.matched) {
        std::cout << "  " << input << " ~ " << pattern << " → MATCH";
        for (auto& [k, v] : r.bindings)
            std::cout << " {" << k << " = " << v->print() << "}";
        std::cout << "\n";
    } else {
        std::cout << "  " << input << " ~ " << pattern << " → no match\n";
    }
}

// parse both sides; AC root match (200-case plan P2). A positive case is
// validated with the plan §3.2 witness: re-instantiate the pattern with the
// returned bindings and require AC-equivalence with the target — ambiguous
// AC solutions are accepted, no unique binding is required.
inline auto expect_match_ac(const char* input, const char* pattern,
                            const std::set<std::string>& pvars, bool expect) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto p = parse(pattern);
    auto r = match_ac(*e, *p, pvars);
    bool ok = (r.matched == expect);
    if (ok && expect) {
        // Witness (§3.2), unconditional: every positive match
        // re-instantiates the pattern to an AC-equivalent copy of the full
        // target (recursive ac_equivalent). Cross-operator roots are never
        // a positive match, so no hit is exempt from the witness.
        auto inst = instantiate_bindings(*p, r.bindings);
        ok = ac_equivalent(*e, *inst);
    }
    if (!ok) {
        std::cerr << "FAIL ac: " << input << " ~ " << pattern
                  << " (expected " << (expect ? "AC MATCH" : "no match")
                  << ", got " << (r.matched ? "AC MATCH" : "no match")
                  << (ok ? "" : " — witness failed") << ")\n";
        ++g_failures;
    } else {
        std::cout << "  " << input << " ~ " << pattern << " → "
                 << (expect ? "AC MATCH" : "no match") << "\n";
    }
}

// parse → d/d`var` → prints exactly as expected.
inline auto expect_derivative(const char* input, const char* var,
                       const char* expected) -> void {
    using namespace algebra;
    auto e = parse(input);
    auto d = derivative(std::move(e), var);
    auto result = d->print();
    bool ok = (result == expected);
    if (!ok) {
        std::cerr << "FAIL deriv: d/d" << var << " " << input << " → " << result
                  << " (expected: " << expected << ")\n";
        ++g_failures;
    } else {
        std::cout << "  d/d" << var << " " << input << " → " << result << "\n";
    }
}

// Structural check (AST-level, independent of print()).
inline auto check_structure(const char* label, bool ok, const std::string& desc) -> void {
    if (!ok) {
        std::cerr << "FAIL " << label << ": " << desc << "\n";
        ++g_failures;
    } else {
        std::cout << "  " << label << ": " << desc << "\n";
    }
}

// CA: two inputs canonicalize to structurally equal (or distinct) forms.
inline auto expect_canon_eq(const char* label, const char* a, const char* b,
                     bool expect_equal) -> void {
    using namespace algebra;
    auto ca = canonicalize(parse(a));
    auto cb = canonicalize(parse(b));
    bool eq = structurally_equal(*ca, *cb);
    bool ok = (eq == expect_equal);
    if (!ok) {
        std::cerr << "FAIL " << label << ": C(" << a << ") vs C(" << b << ")"
                  << " — expected " << (expect_equal ? "equal" : "distinct")
                  << ", got " << (eq ? "equal" : "distinct")
                  << "  [" << ca->print() << " | " << cb->print() << "]\n";
        ++g_failures;
    } else {
        std::cout << "  " << label << ": C(" << a << ") "
                  << (eq ? "==" : "!=") << " C(" << b << ")  [" << ca->print() << "]\n";
    }
}

// CA: C(C(e)) is structurally equal to C(e) (idempotence).
inline auto expect_canon_idem(const char* label, const char* a) -> void {
    using namespace algebra;
    auto c1 = canonicalize(parse(a));
    auto c2 = canonicalize(c1->clone());
    bool ok = structurally_equal(*c1, *c2);
    if (!ok) {
        std::cerr << "FAIL " << label << ": not idempotent for " << a << "\n";
        ++g_failures;
    } else {
        std::cout << "  " << label << ": C(" << a << ") idempotent  [" << c1->print() << "]\n";
    }
}

// CA: canonical form prints exactly as expected (locks the ordering policy).
inline auto expect_canon_print(const char* label, const char* a,
                        const char* expected) -> void {
    using namespace algebra;
    auto c = canonicalize(parse(a));
    std::string got = c->print();
    bool ok = (got == expected);
    if (!ok) {
        std::cerr << "FAIL " << label << ": C(" << a << ") = " << got
                  << " (expected " << expected << ")\n";
        ++g_failures;
    } else {
        std::cout << "  " << label << ": C(" << a << ") = " << got << "\n";
    }
}

}  // namespace test
