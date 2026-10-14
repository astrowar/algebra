// Expression tests — Pattern matching 200 plan, P0 structural suites.
// S1 (PM-001..020), S2 (PM-021..040), S3 (PM-041..060),
// S5 (PM-061..080), S6 (PM-081..100).
// All structural: no AC, no simplification, no semantic rewrites.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_match_200_p0() -> void {

    // ═══════════════════════════════════════════════════════════════════════
    std::cout << "\n== Pattern Matching S1 — Structural fundamentals ==\n";
    // ═══════════════════════════════════════════════════════════════════════

    test::expect_match("x", "x", {}, true);                         // PM-001
    test::expect_match("x", "y", {}, false);                        // PM-002
    test::expect_match("0", "0", {}, true);                         // PM-003
    test::expect_match("1", "2", {}, false);                        // PM-004
    test::expect_match("-1", "-1", {}, true);                       // PM-005
    test::expect_match("2+3", "2+3", {}, true);                      // PM-006
    test::expect_match("2+3", "3+2", {}, false);                     // PM-007
    test::expect_match("x+y", "x+y", {}, true);                      // PM-008
    test::expect_match("x+y", "y+x", {}, false);                     // PM-009
    test::expect_match("x*y", "x*y", {}, true);                      // PM-010
    test::expect_match("x*y", "y*x", {}, false);                     // PM-011
    test::expect_match("x^2", "x^2", {}, true);                      // PM-012
    test::expect_match("x^2", "x^3", {}, false);                     // PM-013
    test::expect_match("x/y", "x/y", {}, true);                      // PM-014
    test::expect_match("x/y", "y/x", {}, false);                     // PM-015
    test::expect_match("sin(x)", "sin(x)", {}, true);                // PM-016
    test::expect_match("sin(x)", "cos(x)", {}, false);               // PM-017
    test::expect_match("f(x)", "g(x)", {}, false);                   // PM-018
    test::expect_match("f(x,y)", "f(x,y)", {}, true);                 // PM-019
    test::expect_match("f(x,y)", "f(y,x)", {}, false);               // PM-020

    // ═══════════════════════════════════════════════════════════════════════
    std::cout << "\n== Pattern Matching S2 — Capture bindings ==\n";
    // ═══════════════════════════════════════════════════════════════════════

    test::expect_match("x+1", "a", {"a"}, true);                     // PM-021
    test::expect_match("sin(x+1)", "sin(a)", {"a"}, true);           // PM-022
    test::expect_match("x+1", "a+1", {"a"}, true);                    // PM-023
    test::expect_match("1+x", "a+1", {"a"}, false);                  // PM-024
    test::expect_match("x+x", "a+a", {"a"}, true);                    // PM-025
    test::expect_match("x+y", "a+a", {"a"}, false);                   // PM-026
    test::expect_match("f(x,x)", "f(a,a)", {"a"}, true);              // PM-027
    test::expect_match("f(x,y)", "f(a,a)", {"a"}, false);             // PM-028
    test::expect_match("f(x,y)", "f(a,b)", {"a","b"}, true);         // PM-029
    test::expect_match("f(y,x)", "f(a,b)", {"a","b"}, true);         // PM-030
    test::expect_match("f(x,x)", "f(a,b)", {"a","b"}, true);         // PM-031
    test::expect_match("f(x,y,x)", "f(a,b,a)", {"a","b"}, true);     // PM-032
    test::expect_match("f(x,y,z)", "f(a,b,a)", {"a","b"}, false);    // PM-033
    test::expect_match("sin(x)+cos(x)", "sin(a)+cos(a)", {"a"}, true);  // PM-034
    test::expect_match("sin(x)+cos(y)", "sin(a)+cos(a)", {"a"}, false); // PM-035
    test::expect_match("f(x,2)", "f(a,b)", {"a","b"}, true);        // PM-036
    test::expect_match("f(x,y)", "f(x,a)", {"a"}, true);             // PM-037
    test::expect_match("f(z,y)", "f(x,a)", {"a"}, false);            // PM-038
    test::expect_match("x", "a", {"a","b"}, true);                    // PM-039
    test::expect_match("f(x)", "a", {"a"}, true);                     // PM-040

    // ═══════════════════════════════════════════════════════════════════════
    std::cout << "\n== Pattern Matching S3 — Nested structures ==\n";
    // ═══════════════════════════════════════════════════════════════════════

    test::expect_match("sin(exp(x))", "sin(a)", {"a"}, true);                    // PM-041
    test::expect_match("sin(exp(x))", "sin(exp(a))", {"a"}, true);              // PM-042
    test::expect_match("sin(exp(x))", "cos(exp(a))", {"a"}, false);             // PM-043
    test::expect_match("(x+1)^2", "a^2", {"a"}, true);                          // PM-044
    test::expect_match("(x+1)^2", "a^3", {"a"}, false);                        // PM-045
    test::expect_match("f(g(x),g(x))", "f(a,a)", {"a"}, true);                  // PM-046
    test::expect_match("f(g(x),g(y))", "f(a,a)", {"a"}, false);                 // PM-047
    test::expect_match("f(g(x),h(g(x)))", "f(a,h(a))", {"a"}, true);            // PM-048
    test::expect_match("f(g(x),h(g(y)))", "f(a,h(a))", {"a"}, false);           // PM-049
    test::expect_match("sin(x^2)+cos(x^2)", "sin(a)+cos(a)", {"a"}, true);      // PM-050
    test::expect_match("sin(x^2)+cos(x^3)", "sin(a)+cos(a)", {"a"}, false);     // PM-051
    test::expect_match("(x+y)^(x+y)", "a^a", {"a"}, true);                     // PM-052
    test::expect_match("(x+y)^(y+x)", "a^a", {"a"}, false);                     // PM-053
    test::expect_match("f(x+1,x+1,x+1)", "f(a,a,a)", {"a"}, true);              // PM-054
    test::expect_match("f(x+1,x+1,x+2)", "f(a,a,a)", {"a"}, false);             // PM-055
    test::expect_match("f(g(h(x)))", "f(g(h(a)))", {"a"}, true);                // PM-056
    test::expect_match("f(g(h(x)))", "f(g(k(a)))", {"a"}, false);               // PM-057
    test::expect_match("(x+y)*(x+y)", "a*a", {"a"}, true);                     // PM-058
    test::expect_match("(x+y)*(y+x)", "a*a", {"a"}, false);                     // PM-059
    test::expect_match("f(x,g(x),h(g(x)))", "f(a,g(a),h(g(a)))", {"a"}, true);  // PM-060

    // ═══════════════════════════════════════════════════════════════════════
    std::cout << "\n== Pattern Matching S5 — Signs, powers, syntax ==\n";
    // ═══════════════════════════════════════════════════════════════════════

    test::expect_match("-x", "-a", {"a"}, true);                 // PM-061
    test::expect_match("-x", "a", {"a"}, true);                   // PM-062
    test::expect_match("-x", "x", {}, false);                     // PM-063
    test::expect_match("-(-x)", "-(-a)", {"a"}, true);           // PM-064
    test::expect_match("x-1", "a-1", {"a"}, true);                // PM-065
    test::expect_match("1-x", "1-a", {"a"}, true);                // PM-066
    test::expect_match("x-1", "1-a", {"a"}, false);               // PM-067
    test::expect_match("x/2", "a/2", {"a"}, true);                // PM-068
    test::expect_match("2/x", "2/a", {"a"}, true);                // PM-069
    test::expect_match("x/2", "2/a", {"a"}, false);               // PM-070
    test::expect_match("x^y", "a^b", {"a","b"}, true);          // PM-071
    test::expect_match("x^x", "a^a", {"a"}, true);                // PM-072
    test::expect_match("x^y", "a^a", {"a"}, false);               // PM-073
    test::expect_match("(x+1)^y", "a^b", {"a","b"}, true);     // PM-074
    test::expect_match("x^(y+1)", "a^(b+1)", {"a","b"}, true); // PM-075
    test::expect_match("(x+y)^2", "a^2", {"a"}, true);           // PM-076
    test::expect_match("(x+y)^2", "a^3", {"a"}, false);          // PM-077
    test::expect_match("-2*x", "-2*a", {"a"}, true);             // PM-078
    test::expect_match("-2*x", "-3*a", {"a"}, false);            // PM-079
    test::expect_match("x^(-1)", "a^(-1)", {"a"}, true);        // PM-080

    // ═══════════════════════════════════════════════════════════════════════
    std::cout << "\n== Pattern Matching S6 — Failures and rollback ==\n";
    // ═══════════════════════════════════════════════════════════════════════

    test::expect_match("f(x,y,x)", "f(a,b,a)", {"a","b"}, true);     // PM-081
    test::expect_match("f(x,y,z)", "f(a,b,a)", {"a","b"}, false);    // PM-082
    test::expect_match("f(x,y,y)", "f(a,b,b)", {"a","b"}, true);    // PM-083
    test::expect_match("f(x,y,z)", "f(a,b,b)", {"a","b"}, false);   // PM-084
    test::expect_match("f(x,x,y)", "f(a,a,b)", {"a","b"}, true);    // PM-085
    test::expect_match("f(x,y,y)", "f(a,a,b)", {"a","b"}, false);   // PM-086
    test::expect_match("f(g(x),h(x))", "f(g(a),h(a))", {"a"}, true);           // PM-087
    test::expect_match("f(g(x),h(y))", "f(g(a),h(a))", {"a"}, false);         // PM-088
    test::expect_match("x+x+x", "a+a+a", {"a"}, true);                            // PM-089
    test::expect_match("x+x+y", "a+a+a", {"a"}, false);                           // PM-090
    test::expect_match("f(x,g(x),h(x))", "f(a,g(a),h(a))", {"a"}, true);         // PM-091
    test::expect_match("f(x,g(y),h(x))", "f(a,g(a),h(a))", {"a"}, false);        // PM-092
    test::expect_match("(x+y)^2+(x+y)^3", "a^2+a^3", {"a"}, true);               // PM-093
    test::expect_match("(x+y)^2+(y+x)^3", "a^2+a^3", {"a"}, false);              // PM-094
    test::expect_match("f(x,x,x,x,x)", "f(a,a,a,a,a)", {"a"}, true);            // PM-095
    test::expect_match("f(x,x,x,y,x)", "f(a,a,a,a,a)", {"a"}, false);           // PM-096
    test::expect_match("f(g(x,y),g(x,y))", "f(a,a)", {"a"}, true);               // PM-097
    test::expect_match("f(g(x,y),g(y,x))", "f(a,a)", {"a"}, false);              // PM-098
    test::expect_match("sin(x)+sin(x)", "a+a", {"a"}, true);                     // PM-099
    test::expect_match("sin(x)+cos(x)", "a+a", {"a"}, false);                    // PM-100

    std::cout << "\n  S1-S6 (PM-001..PM-100) complete\n";
}

}  // namespace expr_tests
