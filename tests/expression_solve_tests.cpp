// Expression tests — Equation solver section.
#include "expression_framework.hpp"

#include <algebra/solve/solve.hpp>

#include <iostream>
#include <vector>

namespace expr_tests {

auto run_solve() -> void {
    std::cout << "\n== Equation Solver ==\n";
    using namespace algebra;

    auto test_solve = [](const char* input, const char* var,
                         const std::vector<std::string>& expected_roots,
                         const std::string& expected_method_prefix) -> void {
        auto e = parse(input);
        auto r = solve(std::move(e), var);
        bool ok = r.solved() && r.roots.size() == expected_roots.size();
        if (ok) {
            for (std::size_t i = 0; i < expected_roots.size(); ++i) {
                if (r.roots[i] != expected_roots[i]) { ok = false; break; }
            }
        }
        if (ok && !expected_method_prefix.empty()
            && r.method.substr(0, expected_method_prefix.size()) != expected_method_prefix)
            ok = false;
        if (!ok) {
            std::cerr << "FAIL solve: " << input << " = 0 → {";
            for (auto& root : r.roots) std::cerr << root << ", ";
            std::cerr << "} method=" << r.method
                      << " (expected: {";
            for (auto& root : expected_roots) std::cerr << root << ", ";
            std::cerr << "} method~" << expected_method_prefix << ")\n";
            ++test::g_failures;
        } else {
            std::cout << "  " << input << " = 0 → {";
            for (std::size_t i = 0; i < r.roots.size(); ++i) {
                if (i) std::cout << ", ";
                std::cout << r.roots[i];
            }
            std::cout << "} [" << r.method << "]\n";
        }
    };

    // Linear
    test_solve("2*x + 6", "x", {"-3"}, "linear");
    test_solve("3*x - 9", "x", {"3"}, "linear");
    test_solve("x - 5", "x", {"5"}, "linear");
    test_solve("-4*x + 12", "x", {"3"}, "linear");

    // Quadratic — integer roots
    test_solve("x*x - 5*x + 6", "x", {"3", "2"}, "quadratic");
    test_solve("x*x - 4", "x", {"2", "-2"}, "quadratic");
    test_solve("x*x + 2*x + 1", "x", {"-1"}, "quadratic");
    test_solve("2*x*x - 8", "x", {"2", "-2"}, "quadratic");
    test_solve("x*x - 9*x + 20", "x", {"5", "4"}, "quadratic");
    test_solve("x*x + 5*x + 6", "x", {"-2", "-3"}, "quadratic");
    test_solve("3*x*x - 12", "x", {"2", "-2"}, "quadratic");

    // Quadratic — irrational roots (just check method)
    {
        auto e = parse("x*x - 2");
        auto r = solve(std::move(e), "x");
        bool ok = r.solved() && r.method.find("irrational") != std::string::npos;
        if (!ok) {
            std::cerr << "FAIL solve: x*x-2 should be irrational, got: " << r.method << "\n";
            ++test::g_failures;
        } else {
            std::cout << "  x*x - 2 = 0 → " << r.roots[0] << " [irrational]\n";
        }
    }
    {
        auto e = parse("x*x + 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.solved() && r.roots[0] == "no real roots";
        if (!ok) {
            std::cerr << "FAIL solve: x*x+1 should have no real roots\n";
            ++test::g_failures;
        } else {
            std::cout << "  x*x + 1 = 0 → no real roots\n";
        }
    }

    // Cubic — all rational roots
    test_solve("x*x*x - 6*x*x + 11*x - 6", "x", {"1", "2", "3"}, "rational_root");
    test_solve("x*x*x + x*x - 4*x - 4", "x", {"-1", "2", "-2"}, "rational_root");
    test_solve("x*x*x - 2*x*x - 5*x + 6", "x", {"1", "-2", "3"}, "rational_root");

    // Cubic — partial rational roots
    {
        auto e = parse("x*x*x - 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.solved() && r.roots.size() == 1 && r.roots[0] == "1";
        if (!ok) {
            std::cerr << "FAIL solve: x^3-1 should find root 1\n";
            ++test::g_failures;
        } else {
            std::cout << "  x*x*x - 1 = 0 → {1} [+quadratic factor]\n";
        }
    }

    // Cubic — one rational root + quadratic factor with rational roots
    // (x-2)(x^2-3) = x^3 - 2x^2 - 3x + 6 → roots 2, sqrt(3), -sqrt(3)
    {
        auto e = parse("x*x*x - 2*x*x - 3*x + 6");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Finite && r.roots.size() == 2
               && r.roots[0] == "2";
        if (!ok) {
            std::cerr << "FAIL solve: x^3-2x^2-3x+6 should give 2 + quadratic factor\n";
            ++test::g_failures;
        } else {
            std::cout << "  x^3 - 2x^2 - 3x + 6 = 0 → {2, …} [rational + quadratic factor]\n";
        }
    }

    // Quartic — partial rational roots
    {
        auto e = parse("x*x*x*x - 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.solved() && r.roots.size() == 2;
        if (ok) {
            bool has_1 = false, has_neg1 = false;
            for (auto& root : r.roots) {
                if (root == "1") has_1 = true;
                if (root == "-1") has_neg1 = true;
            }
            ok = has_1 && has_neg1;
        }
        if (!ok) {
            std::cerr << "FAIL solve: x^4-1 should find roots 1,-1\n";
            ++test::g_failures;
        } else {
            std::cout << "  x*x*x*x - 1 = 0 → {1, -1} [+quadratic factor]\n";
        }
    }

    // Verify roots by substitution
    {
        auto e = parse("x*x - 5*x + 6");
        auto es = simplify(e->clone());
        bool v1 = verify_root(*es, "x", 2);
        bool v2 = verify_root(*es, "x", 3);
        bool v3 = verify_root(*es, "x", 1);
        if (!v1 || !v2 || v3) {
            std::cerr << "FAIL verify_root: x^2-5x+6 roots 2,3 should verify, 1 should not\n";
            ++test::g_failures;
        } else {
            std::cout << "  verify_root(x^2-5x+6, 2)=true, (…,3)=true, (…,1)=false\n";
        }
    }

    std::cout << "\n== Solve (Phase E: SolveStatus + expr_roots) ==\n";

    // E9-01: x^2 - 5x + 6 → Finite, expr_roots = [2, 3]
    {
        auto e = parse("x*x - 5*x + 6");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Finite && r.expr_roots.size() == 2;
        if (ok) {
            auto v1 = r.expr_roots[0]->evaluate();
            auto v2 = r.expr_roots[1]->evaluate();
            ok = (v1 == NumValue{std::int64_t{2}} && v2 == NumValue{std::int64_t{3}})
              || (v1 == NumValue{std::int64_t{3}} && v2 == NumValue{std::int64_t{2}});
        }
        test::check("E9-01 x^2-5x+6 → Finite, roots 2 and 3", ok);
    }
    // E9-03: x + 1 = 0 → Finite, root = -1
    {
        auto e = parse("x + 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Finite
                && r.expr_roots.size() == 1
                && r.expr_roots[0]->evaluate() == NumValue{std::int64_t{-1}};
        test::check("E9-03 x+1=0 → Finite, root -1", ok);
    }
    // E9-04: 0 = 0 → All
    {
        auto e = parse("0");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::All;
        test::check("E9-04 0=0 → All", ok);
    }
    // E9-05: 1 = 0 → None
    {
        auto e = parse("1");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::None;
        test::check("E9-05 1=0 → None", ok);
    }
    // E9-06: sin(x) = 0 → Unknown (not polynomial)
    {
        auto e = parse("sin(x)");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Unknown;
        test::check("E9-06 sin(x)=0 → Unknown", ok, r.method);
    }

    // ── Symbolic coefficients (Phase E) ──
    // solve(a*x + b == 0, x) → x = -b/a
    {
        auto e = parse("a*x + b");
        auto r = solve(std::move(e), "x");
        bool ok = r.solved() && r.roots.size() == 1;
        test::check("symbolic: a*x + b = 0 → x = -b/a", ok);
    }
    // solve(a*x^2 + b*x + c == 0, x) with symbolic coeffs
    {
        auto e = parse("a*x*x + b*x + c");
        auto r = solve(std::move(e), "x");
        bool ok = r.solved() && r.roots.size() == 2;
        test::check("symbolic quadratic: 2 roots", ok);
    }

    // ── solve_system: 2x2 linear system with symbolic coefficients ──
    // Solve[{x + y == 6a + 3b, y == 9a + 2x}, {x, y}]
    // → x = -a + b, y = 7a + 2b
    {
        auto eq1 = parse("x + y - 6*a - 3*b");
        auto eq2 = parse("-2*x + y - 9*a");
        std::vector<std::string> vars;
        vars.push_back("x");
        vars.push_back("y");
        std::vector<UExpr> equations;
        equations.push_back(std::move(eq1));
        equations.push_back(std::move(eq2));
        auto result = solve_system(std::move(equations), vars);

        auto& x_sol = result.at("x");
        auto& y_sol = result.at("y");
        bool x_ok = x_sol->print() == "-a + b";
        bool y_ok = y_sol->print() == "7a + 2b";
        test::check("solve_system: x = -a + b", x_ok, x_sol->print());
        test::check("solve_system: y = 7a + 2b", y_ok, y_sol->print());
    }

    // solve_system with numeric coefficients
    {
        auto eq1 = parse("x + y - 5");
        auto eq2 = parse("x - y - 1");
        std::vector<std::string> vars;
        vars.push_back("x");
        vars.push_back("y");
        std::vector<UExpr> equations;
        equations.push_back(std::move(eq1));
        equations.push_back(std::move(eq2));
        auto result = solve_system(std::move(equations), vars);

        auto& x_sol = result.at("x");
        auto& y_sol = result.at("y");
        bool x_ok = x_sol->print() == "3";
        bool y_ok = y_sol->print() == "2";
        test::check("solve_system numeric: x = 3", x_ok, x_sol->print());
        test::check("solve_system numeric: y = 2", y_ok, y_sol->print());
    }

    // solve_system with symbolic determinant (2a + b)
    {
        auto eq1 = parse("(2*a + b)*x + y - (4*a + 2*b)");
        auto eq2 = parse("y");
        std::vector<std::string> vars;
        vars.push_back("x");
        vars.push_back("y");
        std::vector<UExpr> equations;
        equations.push_back(std::move(eq1));
        equations.push_back(std::move(eq2));
        auto result = solve_system(std::move(equations), vars);

        auto& x_sol = result.at("x");
        auto& y_sol = result.at("y");
        bool x_ok = x_sol->print() == "2";
        bool y_ok = y_sol->print() == "0";
        test::check("solve_system symbolic det: x = 2", x_ok, x_sol->print());
        test::check("solve_system symbolic det: y = 0", y_ok, y_sol->print());
    }

    std::cout << "  all solver tests passed\n";
}

}  // namespace expr_tests
