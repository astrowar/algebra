// Stage profiler for a single integrand: which library stage burns the time.
//   g++ -std=c++20 -Iinclude tools/stage_profile.cpp -o sprof -Lbuild-gcc -lalgebra
//   ./sprof "(-76*x^2 - 88*x - 16)/(9*x^4 + 86*x^3 + 91*x^2 + 34*x + 5)"
#include <algebra/manipulation/apart.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/integration_engine/engine.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <chrono>
#include <iostream>
#include <string>

namespace {
using clk = std::chrono::steady_clock;
auto ms(clk::time_point t0) -> double {
    return std::chrono::duration<double, std::milli>(clk::now() - t0).count();
}
} // namespace

auto main(int argc, char** argv) -> int {
    const std::string src = (argc > 1) ? argv[1] : "x^2";
    auto p = algebra::parse(src);
    if (!p) { std::cout << "PARSE-FAIL\n"; return 1; }

    auto t = clk::now();
    auto pairs = algebra::collect_product_pairs(*p);
    std::cout << "product_pairs        " << ms(t) << " ms  (" << pairs.size() << ")\n";

    t = clk::now();
    auto ap = algebra::apart(algebra::UExpr(p->clone()));
    std::cout << "apart                " << ms(t) << " ms\n";

    t = clk::now();
    auto ex = algebra::expand(algebra::UExpr(p->clone()));
    std::cout << "expand               " << ms(t) << " ms\n";

    t = clk::now();
    auto si = algebra::simplify(algebra::UExpr(p->clone()));
    std::cout << "simplify             " << ms(t) << " ms\n";

    t = clk::now();
    auto res = algebra::engine::integrate(*p, "x");
    std::cout << "engine::integrate    " << ms(t) << " ms  status="
              << static_cast<int>(res.status) << "\n";
    if (res.antiderivative)
        std::cout << "  F = " << res.antiderivative->print() << "\n";

    t = clk::now();
    auto d = algebra::derivative(algebra::UExpr(p->clone()), "x");
    std::cout << "derivative(self)     " << ms(t) << " ms\n";
    return 0;
}
