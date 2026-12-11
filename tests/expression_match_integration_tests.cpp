// Integration-table matching acceptance tests.
// Uses only the matching/search API of matching_ac.hpp.
// Full-expression AC semantics: no implicit 0/1 operands, no algebraic
// simplification, no exponent arithmetic, no distribution unless requested.
// Adapted to the repo (compiled into algebra_tests); IT-061 corrects PM-127.
#include "expression_framework.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace expr_tests {
namespace integration_match_tests {
using namespace algebra;

struct Case {
    const char* id;
    const char* target;
    const char* pattern;
    std::set<std::string> metas;
    bool expected;
};

// Empty bindings are legitimate for literal patterns. No successful hit is
// exempt from this witness check just because its root operator differs.
// Partition-only hits need a separate typed contract; see the companion MD.
template<class Hit>
auto full_witness(const Hit& h, const Expr& pattern) -> bool {
    if (!h.subtree) return false;
    auto rebuilt = instantiate_bindings(pattern, h.bindings);
    return rebuilt && ac_equivalent(*h.subtree, *rebuilt);
}

template<class Bindings>
auto independent(const Bindings& bindings, const char* name,
                 std::string_view variable) -> bool {
    const auto it = bindings.find(algebra::intern_name(name));
    if (it == bindings.end() || !it->second) return false;
    const auto vars = expr_free_variable_names(*it->second);
    return std::none_of(vars.begin(), vars.end(), [&](const auto& v) {
        return std::string_view(v) == variable;
    });
}

// A deliberately small *syntactic* integer recognizer. parse("-1") may
// produce Neg(Number(1)); no simplify/evaluate call is allowed here.
// This helper is not a general exact constant evaluator.
auto integer_literal(const Expr& e) -> std::optional<std::int64_t> {
    if (e.op == Expr::Op::Number) {
        if (!e.num().is_exact()) return std::nullopt;
        return e.num().as_int();
    }
    if (e.op == Expr::Op::Neg && e.lhs
        && e.lhs->op == Expr::Op::Number && e.lhs->num().is_exact()) {
        const auto n = e.lhs->num().as_int();
        if (!n || *n == std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
        return -*n;
    }
    return std::nullopt;
}

template<class Bindings>
auto integer_power_guard(const Bindings& bindings,
                         std::string_view variable) -> bool {
    const auto it = bindings.find(algebra::intern_name("n"));
    if (it == bindings.end() || !it->second
        || !independent(bindings, "n", variable)) return false;
    const auto n = integer_literal(*it->second);
    return n && *n != -1;
}

// First prove that a full-root raw match exists, then test the guard.
// A negative guard test must not pass vacuously because parsing/matching failed.
// A positive existential test accepts ANY sound root binding satisfying guard.
// Never depend on the order of ambiguous bindings returned by the matcher.
template<class Guard>
auto expect_guard(const char* id, const char* input_text,
                  const char* pattern_text, std::set<std::string> metas,
                  Guard guard, bool expected) -> void {
    auto input = parse(input_text);
    auto pattern = parse(pattern_text);
    const auto before = input->clone();
    std::set<algebra::SymbolId> ids;
    for (const auto& v : metas) ids.insert(algebra::intern_name(v));
    auto hits = find_matches_ac(*input, *pattern, ids);
    bool sound = true;
    std::size_t roots = 0;
    bool accepted = false;
    for (const auto& h : hits) {
        if (!full_witness(h, *pattern)) { sound = false; continue; }
        if (!ac_equivalent(*h.subtree, *input)) continue;
        ++roots;
        if (guard(h.bindings)) accepted = true;
    }
    test::check_structure((std::string(id) + " witness").c_str(), sound,
                          "every returned hit must have a full-subtree AC witness");
    test::check_structure((std::string(id) + " raw root").c_str(), roots != 0,
                          "a full-root match must exist before checking a guard");
    test::check_structure((std::string(id) + " guard").c_str(), accepted == expected,
                          "existential root-match guard acceptance must match expectation");
    test::check_structure((std::string(id) + " input").c_str(), structurally_equal(*input, *before),
                          "matching and guard evaluation preserve original input");
}

// Search for an exact desired subtree, while validating ALL returned hits.
// expected=false means the desired full subtree must be absent, not that the
// search is globally empty (other legitimate hits may exist).
auto expect_search(const char* id, const char* input_text,
                   const char* pattern_text, std::set<std::string> metas,
                   const char* wanted_text, bool expected,
                   bool expand = false) -> void {
    auto input = parse(input_text);
    auto pattern = parse(pattern_text);
    auto wanted = parse(wanted_text);
    const auto before = input->clone();
    AcMatchOptions opts;
    if (expand) opts.normalize = MatchNormalize::Expand;
    std::set<algebra::SymbolId> ids;
    for (const auto& v : metas) ids.insert(algebra::intern_name(v));
    auto hits = find_matches_ac(*input, *pattern, ids, opts);
    bool sound = true;
    bool found = false;
    for (const auto& h : hits) {
        if (!full_witness(h, *pattern)) { sound = false; continue; }
        if (ac_equivalent(*h.subtree, *wanted)) found = true;
    }
    test::check_structure((std::string(id) + " witness").c_str(), sound,
                          "all hits, including cross-root hits, must reconstruct their subtree");
    test::check_structure((std::string(id) + " wanted").c_str(), found == expected,
                          "desired full-subtree presence must match expectation");
    test::check_structure((std::string(id) + " input").c_str(), structurally_equal(*input, *before),
                          "normalization/search must not mutate borrowed original input");
}

} // namespace integration_match_tests

auto run_match_integration() -> void {
    using namespace algebra;
    using namespace integration_match_tests;
    std::cout << "\n== Integration-table matching: raw AC shape tests ==\n";
    const Case cases[] = {
        // Affine arguments. a,b are captures; x remains literal.
        {"IT-001", "2*x+3", "a*x+b", {"a","b"}, true},
        {"IT-002", "3+x*2", "a*x+b", {"a","b"}, true},
        {"IT-003", "y*x+z", "a*x+b", {"a","b"}, true},
        {"IT-004", "x*x+3", "a*x+b", {"a","b"}, true}, // a=x; guard rejects later
        {"IT-005", "2*x+x", "a*x+b", {"a","b"}, true}, // b=x; not a constant
        {"IT-006", "2*y+3", "a*x+b", {"a","b"}, false},
        {"IT-007", "x+3", "a*x+b", {"a","b"}, false}, // no implicit a=1
        {"IT-008", "2*x", "a*x+b", {"a","b"}, false},  // no implicit b=0
        {"IT-009", "(y+1)*x+z", "a*x+b", {"a","b"}, true},
        {"IT-010", "3+2*x*y", "a*x+b", {"a","b"}, true},
        {"IT-011", "2*x-3", "a*x+b", {"a","b"}, false}, // Sub is first-class
        {"IT-012", "2*x-3", "a*x-b", {"a","b"}, true},
        // Powers: neither multiplication nor power arithmetic is normalized.
        {"IT-013", "x^3", "x^n", {"n"}, true},
        {"IT-014", "x^(-1)", "x^n", {"n"}, true},
        {"IT-015", "x^x", "x^n", {"n"}, true},
        {"IT-016", "y^3", "x^n", {"n"}, false},
        {"IT-017", "(2*x+3)^5", "(a*x+b)^n", {"a","b","n"}, true},
        {"IT-018", "(3+2*x)^5", "(a*x+b)^n", {"a","b","n"}, true},
        {"IT-019", "(x+3)^5", "(a*x+b)^n", {"a","b","n"}, false},
        {"IT-020", "x*x", "x^n", {"n"}, false},
        {"IT-021", "x^2*x^3", "x^n", {"n"}, false},
        {"IT-022", "(x^2)^3", "x^n", {"n"}, false},
        {"IT-023", "(2*x+3)^(y+1)", "(a*x+b)^n", {"a","b","n"}, true},
        {"IT-024", "(2*x+3)^x", "(a*x+b)^n", {"a","b","n"}, true},
        // Function names, positional arguments, shared affine parameters.
        {"IT-025", "sin(2*x+3)", "sin(a*x+b)", {"a","b"}, true},
        {"IT-026", "cos(3+x*2)", "cos(a*x+b)", {"a","b"}, true},
        {"IT-027", "exp(2*x+3)", "exp(a*x+b)", {"a","b"}, true},
        {"IT-028", "log(2*x+3)", "log(a*x+b)", {"a","b"}, true},
        {"IT-029", "cos(2*x+3)", "sin(a*x+b)", {"a","b"}, false},
        {"IT-030", "sin(2*y+3)", "sin(a*x+b)", {"a","b"}, false},
        {"IT-031", "sin(2*x+3,4)", "sin(a*x+b)", {"a","b"}, false},
        {"IT-032", "sin(2*x+3)+cos(3+2*x)", "sin(a*x+b)+cos(a*x+b)", {"a","b"}, true},
        {"IT-033", "sin(2*x+3)+cos(4+2*x)", "sin(a*x+b)+cos(a*x+b)", {"a","b"}, false},
        {"IT-034", "sin(2*x+3)+cos(3+4*x)", "sin(a*x+b)+cos(a*x+b)", {"a","b"}, false},
        {"IT-035", "sin(x)^2", "sin(u)^n", {"u","n"}, true},
        {"IT-036", "sin(x^2)", "sin(u)^2", {"u"}, false},
        // Rational patterns. Div is not AC and numerator/denominator don't swap.
        {"IT-037", "1/(2*x+3)", "1/(a*x+b)", {"a","b"}, true},
        {"IT-038", "1/(3+2*x)", "1/(a*x+b)", {"a","b"}, true},
        {"IT-039", "(2*x+3)/1", "1/(a*x+b)", {"a","b"}, false},
        {"IT-040", "1/(2*y+3)", "1/(a*x+b)", {"a","b"}, false},
        {"IT-041", "1/(1+x^2)", "1/(1+x^2)", {}, true},
        {"IT-042", "1/(x^2+1)", "1/(1+x^2)", {}, true},
        {"IT-043", "1/(1-x^2)", "1/(1+x^2)", {}, false},
        {"IT-044", "1/(x^2+4)", "1/(x^2+a^2)", {"a"}, false}, // 4 isn't a Pow node
        {"IT-045", "1/(x^2+y^2)", "1/(x^2+a^2)", {"a"}, true},
        {"IT-046", "1/(x^2+y^2)", "1/(x^2+a)", {"a"}, true},
        {"IT-047", "x/(1+x^2)", "u/(1+u^2)", {"u"}, true},
        {"IT-048", "y/(1+x^2)", "u/(1+u^2)", {"u"}, false},
        // Derivative-substitution shapes; matching does NOT prove a chain rule.
        {"IT-049", "2*x*cos(x^2)", "a*cos(u)", {"a","u"}, true},
        {"IT-050", "cos(x^2)*x*2", "a*cos(u)", {"a","u"}, true},
        {"IT-051", "x*cos(x^2)", "a*cos(u)", {"a","u"}, true},
        {"IT-052", "2*x*cos(y^2)", "a*cos(u)", {"a","u"}, true},
        {"IT-053", "3*x^2*exp(x^3)", "a*exp(u)", {"a","u"}, true},
        {"IT-054", "2*x/(1+x^2)", "a/(1+u^2)", {"a","u"}, true},
        {"IT-055", "2*x*cos(x^2)", "2*u*cos(u^2)", {"u"}, true},
        {"IT-056", "2*x*cos(y^2)", "2*u*cos(u^2)", {"u"}, false},
        {"IT-057", "cos(y)*sin(y)", "sin(u)*cos(u)", {"u"}, true},
        {"IT-058", "sin(x)*cos(y)", "sin(u)*cos(u)", {"u"}, false},
        {"IT-059", "sin(x+1)/cos(1+x)", "sin(u)/cos(u)", {"u"}, true},
        {"IT-060", "sin(x+1)/cos(2+x)", "sin(u)/cos(u)", {"u"}, false},
        // Nonmatches that must not be repaired by undocumented algebra.
        {"IT-061", "x*x*y", "a*a+b", {"a","b"}, false}, // corrects PM-127
        {"IT-062", "x+x*y", "a*b", {"a","b"}, false},   // no cross-operator root match
        {"IT-063", "2*x", "x+x", {}, false},
        {"IT-064", "x+x", "2*x", {}, false},
        {"IT-065", "(x+1)^2", "x^2+2*x+1", {}, false},
        {"IT-066", "x*(y+1)", "x*y+x", {}, false},
        {"IT-067", "exp(x+y)", "exp(x)*exp(y)", {}, false},
        {"IT-068", "log(x*y)", "log(x)+log(y)", {}, false},
        {"IT-069", "sqrt(x^2)", "x", {}, false},
        {"IT-070", "x/x", "1", {}, false},
        {"IT-071", "x", "a*x", {"a"}, false},
        {"IT-072", "x", "x+b", {"b"}, false},
        {"IT-073", "1/x", "x^(-1)", {}, false},
        {"IT-074", "sin(x)^2+cos(x)^2", "1", {}, false},
        {"IT-075", "f(x,y)", "f(u,u)", {"u"}, false},
        {"IT-076", "f(x+y,y+x)", "f(u,u)", {"u"}, true},
        {"IT-077", "f(x-y,y-x)", "f(u,u)", {"u"}, false},
        {"IT-078", "(x+y)*(x+y)", "u*u", {"u"}, true},
        {"IT-079", "(x+y)*(y+x)", "u*u", {"u"}, true},
        {"IT-080", "(x+y)*(x+z)", "u*u", {"u"}, false},
    };
    static_assert(sizeof(cases) / sizeof(cases[0]) == 80);
    for (const auto& c : cases) {
        std::cout << "  " << c.id << "\n";
        test::expect_match_ac(c.target, c.pattern, c.metas, c.expected);
    }

    std::cout << "\n== Integration-table parameter guards ==\n";
    const auto affine_x = [](const auto& bs) {
        return independent(bs, "a", "x") && independent(bs, "b", "x");
    };
    const auto affine_y = [](const auto& bs) {
        return independent(bs, "a", "y") && independent(bs, "b", "y");
    };
    const auto integer_n = [](const auto& bs) {
        return integer_power_guard(bs, "x");
    };
    expect_guard("IG-01", "exp(2*x+3)", "exp(a*x+b)", {"a","b"}, affine_x, true);
    expect_guard("IG-02", "exp(y*x+z)", "exp(a*x+b)", {"a","b"}, affine_x, true);
    expect_guard("IG-03", "exp(x*x+3)", "exp(a*x+b)", {"a","b"}, affine_x, false);
    expect_guard("IG-04", "exp(2*x+x)", "exp(a*x+b)", {"a","b"}, affine_x, false);
    expect_guard("IG-05", "sin((y+1)*x+z)", "sin(a*x+b)", {"a","b"}, affine_x, true);
    expect_guard("IG-06", "sin((x+1)*x+z)", "sin(a*x+b)", {"a","b"}, affine_x, false);
    expect_guard("IG-07", "1/(2*x+3)", "1/(a*x+b)", {"a","b"}, affine_x, true);
    expect_guard("IG-08", "1/(x*x+3)", "1/(a*x+b)", {"a","b"}, affine_x, false);
    expect_guard("IG-09", "x^3", "x^n", {"n"}, integer_n, true);
    expect_guard("IG-10", "x^(-1)", "x^n", {"n"}, integer_n, false);
    expect_guard("IG-11", "x^(-2)", "x^n", {"n"}, integer_n, true);
    expect_guard("IG-12", "x^x", "x^n", {"n"}, integer_n, false);
    expect_guard("IG-13", "x^(y+1)", "x^n", {"n"}, integer_n, false);
    expect_guard("IG-14", "log(y*x+z)", "log(a*x+b)", {"a","b"}, affine_x, true);
    expect_guard("IG-15", "exp(2*y+3)", "exp(a*y+b)", {"a","b"}, affine_y, true);
    expect_guard("IG-16", "exp(2*y+y)", "exp(a*y+b)", {"a","b"}, affine_y, false);

    std::cout << "\n== Integration-table subtree search and full witnesses ==\n";
    expect_search("IS-01", "3+2*x*cos(x^2)", "a*cos(u)", {"a","u"},
                  "2*x*cos(x^2)", true);
    expect_search("IS-02", "3+2*x*sin(x^2)", "a*cos(u)", {"a","u"},
                  "2*x*cos(x^2)", false);
    expect_search("IS-03", "f(log(2*x+3))", "log(a*x+b)", {"a","b"},
                  "log(2*x+3)", true);
    expect_search("IS-04", "7+sin(x+y)", "sin(u)", {"u"}, "sin(x+y)", true);
    expect_search("IS-05", "3+sin(x+1)/cos(1+x)", "sin(u)/cos(u)", {"u"},
                  "sin(x+1)/cos(1+x)", true);
    expect_search("IS-06", "3+sin(x+1)/cos(2+x)", "sin(u)/cos(u)", {"u"},
                  "sin(x+1)/cos(2+x)", false);
    expect_search("IS-07", "5+y*z*exp(x^2)", "a*exp(u)", {"a","u"},
                  "y*z*exp(x^2)", true);
    expect_search("IS-08", "f(x^3,y^2)", "x^n", {"n"}, "x^3", true);
    expect_search("IS-09", "(x+1)*cos(x^2)", "a*cos(u)", {"a","u"},
                  "x*cos(x^2)", false);
    expect_search("IS-10", "(x+1)*cos(x^2)", "a*cos(u)", {"a","u"},
                  "x*cos(x^2)", true, true);
    expect_search("IS-11", "(x+1)^2", "x*x", {}, "x*x", false,
                  true);
    {
        AcMatchOptions opts;
        opts.normalize = MatchNormalize::Expand;
        opts.max_nodes = 8;
        auto hits = find_matches_ac(*parse("x*(1+y)*(1+z)"), *parse("a*b"),
                                    {"a","b"}, opts);
        test::check_structure("IS-12 atomic normalization limit", hits.empty(),
                              "over-budget expansion must not return partial hits");
    }
    // In raw mode the root Add(x,x*y) must NEVER masquerade as a Mul match.
    // A legitimate product hit x*y is still expected at its own subtree.
    expect_search("IS-13", "x+x*y", "a*b", {"a","b"}, "x*y", true);
    expect_search("IS-14", "f(x,y)+f(y,x)", "f(x,u)", {"u"}, "f(x,y)", true);
}

} // namespace expr_tests
