// Expression tests — Equation solver section.
#include "expression_framework.hpp"

#include <algebra/solve/solve.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace expr_tests {

auto run_solve() -> void {
    test::section("Equation Solver");
    using namespace algebra;

    auto test_solve = [](const char* input, const char* var,
                         const std::vector<std::string>& expected_roots,
                         SolveMethod expected_method = SolveMethod::Unknown) -> void {
        auto e = parse(input);
        auto r = solve(std::move(e), var);
        // Roots arrive as STRUCTURE: compare each expected literal against
        // the evaluated root value (numeric tolerance; literals are integers).
        bool ok = solve_is_solved(r) && solve_root_count(r) == expected_roots.size();
        if (ok) {
            for (std::size_t i = 0; i < expected_roots.size(); ++i) {
                const double want = std::atof(expected_roots[i].c_str());
                const double got  = solve_root_at(r, i)->evaluate().to_real();
                if (std::abs(got - want) > 1e-9) { ok = false; break; }
            }
        }
        if (ok && expected_method != SolveMethod::Unknown && r.method != expected_method)
            ok = false;
        std::string info = "{";
        for (std::size_t i = 0; i < solve_root_count(r); ++i)
            info += (i > 0 ? ", " : "") + solve_root_at(r, i)->print();
        info += "} method=" + std::string(algebra::to_string(r.method));
        test::check(std::string(input) + " = 0", ok, info);
    };

    // Linear
    test_solve("2*x + 6", "x", {"-3"}, SolveMethod::Linear);
    test_solve("3*x - 9", "x", {"3"}, SolveMethod::Linear);
    test_solve("x - 5", "x", {"5"}, SolveMethod::Linear);
    test_solve("-4*x + 12", "x", {"3"}, SolveMethod::Linear);

    // Quadratic — integer roots
    test_solve("x*x - 5*x + 6", "x", {"3", "2"}, SolveMethod::Quadratic);
    test_solve("x*x - 4", "x", {"2", "-2"}, SolveMethod::Quadratic);
    test_solve("x*x + 2*x + 1", "x", {"-1"}, SolveMethod::Quadratic);
    test_solve("2*x*x - 8", "x", {"2", "-2"}, SolveMethod::Quadratic);
    test_solve("x*x - 9*x + 20", "x", {"5", "4"}, SolveMethod::Quadratic);
    test_solve("x*x + 5*x + 6", "x", {"-2", "-3"}, SolveMethod::Quadratic);
    test_solve("3*x*x - 12", "x", {"2", "-2"}, SolveMethod::Quadratic);

    // Quadratic — irrational roots (just check method)
    {
        auto e = parse("x*x - 2");
        auto r = solve(std::move(e), "x");
        bool ok = solve_is_solved(r) && r.method == SolveMethod::QuadraticIrrational;
        test::check("x*x - 2 = 0 → irrational", ok,
                    std::string(algebra::to_string(r.method)));
    }
    {
        auto e = parse("x*x + 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::None && solve_root_count(r) == 0;
        test::check("x*x + 1 = 0 → no real roots", ok);
    }

    // Cubic — all rational roots
    test_solve("x*x*x - 6*x*x + 11*x - 6", "x", {"1", "2", "3"}, SolveMethod::RationalRoot);
    test_solve("x*x*x + x*x - 4*x - 4", "x", {"-1", "2", "-2"}, SolveMethod::RationalRoot);
    test_solve("x*x*x - 2*x*x - 5*x + 6", "x", {"1", "-2", "3"}, SolveMethod::RationalRoot);

    // Cubic — partial rational roots
    {
        auto e = parse("x*x*x - 1");
        auto r = solve(std::move(e), "x");
        bool ok = solve_is_solved(r) && solve_root_count(r) == 1
               && std::abs(solve_root_at(r, 0)->evaluate().to_real() - 1.0) < 1e-9;
        test::check("x^3 - 1 = 0 → {1} [+quadratic factor]", ok);
    }

    // Cubic — one rational root + quadratic factor with rational roots
    // (x-2)(x^2-3) = x^3 - 2x^2 - 3x + 6 → roots 2, sqrt(3), -sqrt(3)
    {
        auto e = parse("x*x*x - 2*x*x - 3*x + 6");
        auto r = solve(std::move(e), "x");
        // The irrational factor now returns BOTH root trees (previously one
        // "±" string): {2, +sqrt(3), -sqrt(3)} — three structure roots.
        bool ok = r.status == SolveStatus::Finite && solve_root_count(r) == 3
               && std::abs(solve_root_at(r, 0)->evaluate().to_real() - 2.0) < 1e-9;
        if (ok) {
            // Structural verification (evaluate() refuses exact irrational
            // values by design): each factor root must satisfy x^2 - 3 = 0
            // symbolically — substitute, simplify, expect exact zero.
            for (std::size_t i = 1; i < solve_root_count(r); ++i) {
                auto probe = parse("x*x - 3");
                UExpr root_clone = solve_root_at(r, i)->clone();   // named: bind moves cleanly
                auto sub = algebra::replace(std::move(probe), "x", std::move(root_clone));
                const auto v = algebra::N(*sub);   // honest double conversion (NX semantics)
                if (!(v.ok() && std::abs(v.to_real()) < 1e-9)) ok = false;
            }
        }
        test::check("x^3 - 2x^2 - 3x + 6 = 0 → {2, +√3, −√3} [structure roots]", ok);
    }

    // Quartic — partial rational roots
    {
        auto e = parse("x*x*x*x - 1");
        auto r = solve(std::move(e), "x");
        bool ok = solve_is_solved(r) && solve_root_count(r) == 2;
        if (ok) {
            bool has_1 = false, has_neg1 = false;
            for (std::size_t i = 0; i < solve_root_count(r); ++i) {
                const double v = solve_root_at(r, i)->evaluate().to_real();
                if (std::abs(v - 1.0) < 1e-9) has_1 = true;
                if (std::abs(v + 1.0) < 1e-9) has_neg1 = true;
            }
            ok = has_1 && has_neg1;
        }
        test::check("x^4 - 1 = 0 → {1, -1} [+quadratic factor]", ok);
    }

    // Verify roots by substitution
    {
        auto e = parse("x*x - 5*x + 6");
        auto es = simplify(e->clone());
        bool v1 = verify_root(*es, "x", 2);
        bool v2 = verify_root(*es, "x", 3);
        bool v3 = verify_root(*es, "x", 1);
        test::check("verify_root(x^2-5x+6): 2,3 verify; 1 does not", v1 && v2 && !v3);
    }

    test::section("Solve (Phase E: SolveStatus + root store)");

    // E9-01: x^2 - 5x + 6 → Finite, roots = [2, 3]
    {
        auto e = parse("x*x - 5*x + 6");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Finite && solve_root_count(r) == 2;
        if (ok) {
            auto v1 = solve_root_at(r, 0)->evaluate();
            auto v2 = solve_root_at(r, 1)->evaluate();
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
                && solve_root_count(r) == 1
                && solve_root_at(r, 0)->evaluate() == NumValue{std::int64_t{-1}};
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
        test::check("E9-06 sin(x)=0 → Unknown", ok, std::string(algebra::to_string(r.method)));
    }

    // ── Symbolic coefficients (Phase E) ──
    // solve(a*x + b == 0, x) → x = -b/a
    {
        auto e = parse("a*x + b");
        auto r = solve(std::move(e), "x");
        bool ok = solve_is_solved(r) && solve_root_count(r) == 1;
        test::check("symbolic: a*x + b = 0 → x = -b/a", ok);
    }
    // solve(a*x^2 + b*x + c == 0, x) with symbolic coeffs
    {
        auto e = parse("a*x*x + b*x + c");
        auto r = solve(std::move(e), "x");
        bool ok = solve_is_solved(r) && solve_root_count(r) == 2;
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

    test::section("Solve: cubic Cardano / quartic Ferrari (TODO_CAPACIDAD §2)");

    // Helper: solve a univariate polynomial in x; collect numeric roots and
    // expose status/method. Roots that are Number leaves are read as doubles.
    auto solve_real_roots = [](const char* poly, SolveStatus* status,
                               SolveMethod* method) -> std::vector<double> {
        auto e = parse(poly);
        auto r = solve(std::move(e), "x");
        if (status) *status = r.status;
        if (method) *method = r.method;
        std::vector<double> out;
        for (std::size_t i = 0; i < solve_root_count(r); ++i)   // pointer+len interface
            if (solve_root_at(r, i)->op == Expr::Op::Number)
                out.push_back(solve_root_at(r, i)->num().to_real());
        std::sort(out.begin(), out.end());
        return out;
    };

    // Helper: worst |p(root)| residual over the given roots.
    auto max_residual = [](const char* poly,
                           const std::vector<double>& roots) -> double {
        auto e0 = parse(poly);
        double worst = 0.0;
        for (double x : roots) {
            auto sub = algebra::replace(e0->clone(), "x",
                                        Expr::number(NumValue{x}));
            worst = std::max(worst, std::abs(sub->evaluate().to_real()));
        }
        return worst;
    };

    // C1: irreducible cubic, one real root (Cardano, disc > 0)
    {
        SolveMethod method {};
        auto roots = solve_real_roots("x*x*x + x + 1", nullptr, &method);
        bool ok = roots.size() == 1 && max_residual("x*x*x + x + 1", roots) < 1e-8
               && std::abs(roots[0] - (-0.6823278038280156)) < 1e-9;
        test::check("cardano: x^3 + x + 1 → 1 real root ≈ -0.6823278",
                    ok, "roots=" + std::to_string(roots.size()) + " method=" + std::string(algebra::to_string(method)));
    }

    // C2: x^3 - 2 → cube root of 2
    {
        auto roots = solve_real_roots("x*x*x - 2", nullptr, nullptr);
        bool ok = roots.size() == 1
               && std::abs(roots[0] - 1.2599210498948732) < 1e-9
               && max_residual("x*x*x - 2", roots) < 1e-8;
        test::check("cardano: x^3 - 2 → cbrt(2) ≈ 1.2599210", ok);
    }

    // C3: casus irreducibilis — three real roots (trigonometric path)
    {
        auto roots = solve_real_roots("x*x*x - 3*x + 1", nullptr, nullptr);
        bool ok = roots.size() == 3
               && max_residual("x*x*x - 3*x + 1", roots) < 1e-8
               && std::abs(roots[0] - (-1.8793852415718172)) < 1e-8
               && std::abs(roots[1] - 0.3472963553338607) < 1e-8
               && std::abs(roots[2] - 1.5320888862379563) < 1e-8;
        test::check("cardano: x^3 - 3x + 1 → 3 real roots (trigonometric)", ok,
                    "n=" + std::to_string(roots.size()));
    }

    // C4: perfect cube — triple rational root snaps to "1"
    {
        auto e = parse("x*x*x - 3*x*x + 3*x - 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Finite && solve_root_count(r) == 1
               && std::abs(solve_root_at(r, 0)->evaluate().to_real() - 1.0) < 1e-9;
        test::check("cardano: (x-1)^3 → root 1 (snap to exact)", ok,
                    "n=" + std::to_string(solve_root_count(r)));
    }

    // C5: rational root + irrational quadratic factor
    // 2x^3 - x^2 - 3x - 1 = (2x + 1)(x^2 - x - 1)
    //   → {-1/2, (1-√5)/2, (1+√5)/2}
    {
        auto roots = solve_real_roots("2*x*x*x - x*x - 3*x - 1", nullptr, nullptr);
        bool ok = roots.size() == 3
               && max_residual("2*x*x*x - x*x - 3*x - 1", roots) < 1e-9
               && std::abs(roots[0] - (1.0 - std::sqrt(5.0)) / 2.0) < 1e-9
               && std::abs(roots[1] + 0.5) < 1e-9
               && std::abs(roots[2] - (1.0 + std::sqrt(5.0)) / 2.0) < 1e-9;
        test::check("cardano+rational: 2x^3-x^2-3x-1 → {-1/2, (1±√5)/2}", ok,
                    "n=" + std::to_string(roots.size()));
    }

    // C6: irreducible quartic, two real roots (Ferrari)
    {
        SolveMethod method {};
        auto roots = solve_real_roots("x*x*x*x - x - 1", nullptr, &method);
        bool ok = roots.size() == 2 && max_residual("x*x*x*x - x - 1", roots) < 1e-8
               && method == SolveMethod::Quartic;
        test::check("ferrari: x^4 - x - 1 → 2 real roots", ok,
                    "n=" + std::to_string(roots.size()) + " method=" + std::string(algebra::to_string(method)));
    }

    // C7: x^4 - 4 → ±sqrt(2)
    {
        auto roots = solve_real_roots("x*x*x*x - 4", nullptr, nullptr);
        bool ok = roots.size() == 2
               && std::abs(roots[0] - (-1.4142135623730951)) < 1e-9
               && std::abs(roots[1] - 1.4142135623730951) < 1e-9
               && max_residual("x*x*x*x - 4", roots) < 1e-8;
        test::check("ferrari: x^4 - 4 → ±sqrt(2)", ok);
    }

    // C8: biquadratic quartic x^4 + x^2 - 4 (q = 0 path)
    {
        auto roots = solve_real_roots("x*x*x*x + x*x - 4", nullptr, nullptr);
        // t = x² solves t² + t - 4 = 0 → t = (√17 - 1)/2 → x = ±√t ≈ ±1.2496210677
        bool ok = roots.size() == 2
               && std::abs(roots[1] - 1.2496210676876531) < 1e-9
               && std::abs(roots[0] + 1.2496210676876531) < 1e-9
               && max_residual("x*x*x*x + x*x - 4", roots) < 1e-8;
        test::check("ferrari: x^4 + x^2 - 4 → ±1.2496211 (biquadratic)", ok,
                    "n=" + std::to_string(roots.size()));
    }

    // C9: degree 5 with no rational roots → honest Partial (not Unknown)
    {
        SolveMethod method {};
        solve_real_roots("x*x*x*x*x - x - 1", nullptr, &method);
        auto e = parse("x*x*x*x*x - x - 1");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Partial
               && r.method != SolveMethod::Unknown;
        test::check("degree 5 no rational root → Partial (honest)", ok,
                    std::string(algebra::to_string(r.method)));
    }

    // C10: symbolic coefficients, degree >= 3 → Partial with explicit reason,
    // never a silent Unknown (TODO_CAPACIDAD §2 item 2).
    {
        auto e = parse("a*x*x*x + b");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Partial
               && r.method == SolveMethod::SymbolicCoefficients;
        test::check("symbolic cubic → Partial with explicit reason", ok,
                    std::string(algebra::to_string(r.method)));
    }

    // ── C11–C14: content-GCD factoring before the root finder
    // (TODO_CAPACIDAD §2 item 3). A common symbolic factor of all coefficients
    // is divided out via the multivariate GCD; what remains may be numeric and
    // solvable (Cardano), or still symbolic (honest Partial either way).

    // C11: a*x^3 + a*x = a*(x^3 + x) → content a divides out → numeric cubic,
    // one real root x = 0.
    {
        auto roots = solve_real_roots("a*x*x*x + a*x", nullptr, nullptr);
        bool ok = roots.size() == 1 && std::abs(roots[0]) < 1e-9;
        test::check("content-gcd: a*x^3 + a*x → a*(x^3+x) → root 0", ok,
                    "n=" + std::to_string(roots.size()));
    }

    // C12: 2*a*x^3 + 2*a*x^2 - 4*a*x = 2a*(x^3 + x^2 - 2x) → roots {0, 1, -2}.
    {
        auto roots = solve_real_roots("2*a*x*x*x + 2*a*x*x - 4*a*x", nullptr, nullptr);
        std::sort(roots.begin(), roots.end());
        bool ok = roots.size() == 3
               && std::abs(roots[0] + 2.0) < 1e-9
               && std::abs(roots[1]) < 1e-9
               && std::abs(roots[2] - 1.0) < 1e-9;
        test::check("content-gcd: 2a*(x^3+x^2-2x) → {0, 1, -2}", ok,
                    "n=" + std::to_string(roots.size()));
    }

    // C13: content is a genuine multivariate GCD: gcd(a*b, a*b*c) = a*b →
    // x^3 + c*x has roots {0, ±sqrt(-c)} only for c < 0; for symbolic c the
    // residual stays symbolic → honest Partial (never a silent wrong answer).
    {
        auto e = parse("a*b*x*x*x + a*b*c*x");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Partial
               && r.method != SolveMethod::Unknown;
        test::check("content-gcd: a*b*x^3 + a*b*c*x → Partial (c symbolic)", ok,
                    std::string(algebra::to_string(r.method)));
    }

    // C14: no common content → unchanged behavior (Partial, symbolic reason).
    {
        auto e = parse("a*x*x*x + b*x + c");
        auto r = solve(std::move(e), "x");
        bool ok = r.status == SolveStatus::Partial
               && r.method == SolveMethod::SymbolicCoefficients;
        test::check("content-gcd: coprime coefficients → still Partial", ok,
                    std::string(algebra::to_string(r.method)));
    }

    test::section("solve_system: Gauss n×n (TODO_CAPACIDAD §3)");

    auto run_system = [](const std::vector<const char*>& eqs,
                         const std::vector<std::string>& vs)
        -> std::pair<std::map<std::string, std::string>, std::string> {
        std::vector<UExpr> equations;
        for (auto* eq : eqs) equations.push_back(parse(eq));
        std::string err;
        auto result = algebra::solve_system(std::move(equations), vs, &err);
        std::map<std::string, std::string> out;
        for (auto& [k, v] : result) out[k] = v->print();
        return {out, err};
    };

    // S1: 3×3 (the exact example from TODO_CAPACIDAD §3)
    {
        auto [sol, err] = run_system(
            {"x + y + z - 6", "x - y - 1", "y - z - 1"}, {"x", "y", "z"});
        bool ok = sol.size() == 3 && sol.at("x") == "3"
               && sol.at("y") == "2" && sol.at("z") == "1";
        test::check("gauss 3x3: {3, 2, 1}", ok,
                    err.empty() ? "" : "err=" + err);
    }

    // S2: 4×4 with solution (1, 2, -1, 3)
    {
        auto [sol, err] = run_system(
            {"x + y + z + w - 5", "2*x - y + z - w + 4",
             "x + 3*y - 2*z + w - 12", "3*x + y + z - 2*w + 2"},
            {"x", "y", "z", "w"});
        bool ok = sol.size() == 4 && sol.at("x") == "1"
               && sol.at("y") == "2" && sol.at("z") == "-1"
               && sol.at("w") == "3";
        test::check("gauss 4x4: {1, 2, -1, 3}", ok, err.empty() ? "" : "err=" + err);
    }

    // S3: fractions stay reduced: x + y = 1, x - y = 0 → {1/2, 1/2}
    {
        auto [sol, err] = run_system({"x + y - 1", "x - y"}, {"x", "y"});
        // Rational leaves print as `p / q` (the reparse-safety contract).
        bool ok = sol.size() == 2 && sol.at("x") == "1 / 2"
               && sol.at("y") == "1 / 2";
        test::check("gauss 2x2 fractions: x = y = 1/2", ok,
                    err.empty() ? "" : "err=" + err);
    }

    // S4: inconsistent system → reported, not thrown, not a fake solution
    {
        auto [sol, err] = run_system({"x + y - 1", "2*x + 2*y - 3"},
                                     {"x", "y"});
        bool ok = sol.empty() && !err.empty();
        test::check("gauss: inconsistent → empty + err", ok, err);
    }

    // S5: singular / underdetermined → reported, not thrown
    {
        auto [sol, err] = run_system({"x + y - z", "2*x + 2*y - 2*z"},
                                     {"x", "y", "z"});
        bool ok = sol.empty() && !err.empty();
        test::check("gauss: singular → empty + err", ok, err);
    }

    // S6: mismatched counts are refused with a message, not an exception
    {
        auto [sol, err] = run_system({"x + y + z", "x - y"},
                                     {"x", "y", "z"});
        bool ok = sol.empty() && !err.empty();
        test::check("gauss: #eq != #vars → refused with err", ok, err);
    }

    
}

}  // namespace expr_tests
