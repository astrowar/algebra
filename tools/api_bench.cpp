// Per-API microbenchmark: parse / derivative / simplify / expand / apart / equals /
// engine::integrate, timed over N repetitions on representative inputs.
#include <algebra/manipulation/apart.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/integration_engine/engine.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#ifdef CPUPROF
extern "C" void cpuprof_dump();
#endif
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

namespace {
using clk = std::chrono::steady_clock;
auto ms_since(const clk::time_point& t0) -> double {
    return std::chrono::duration<double, std::milli>(clk::now() - t0).count();
}

struct Bench {
    const char* name;
    const char* src;
};

constexpr Bench benches[] = {
    {"deriv", "x^x"},
    {"deriv", "(x+1)^x"},
    {"deriv", "x^(x^2)"},
    {"deriv", "(sin(x))^(cos(x))"},
    {"deriv", "sin(x)*cos(x)"},
    {"deriv", "exp(x^2)"},
    {"simplify", "(x^2+3*x+1)/(x+1) - (x^2+2*x)/(x+1)"},
    {"simplify", "sin(x)^2 + cos(x)^2"},
    {"simplify", "(a+b)^10"},
    {"apart", "1/(x^4 + 86*x^3 + 91*x^2 + 34*x + 5)"},
    {"apart", "(3*x^2 + 2)/((x^3 + 2*x + 10)^2 + 1)"},
    {"integrate", "(35*x^4 + 5)*cos(7*x^5 + 5*x + 8)"},
    {"integrate", "x^8*exp(11*x)"},
    {"integrate", "(77*x^4 + 198*x^3 + 314*x^2 - 126*x - 4)/(49*x^4 + 126*x^3 + 235*x^2 + 198*x + 121)"},
    {"parse", "((((x+1)*(x+2))^3 + sin((x+1)*(x+2)) + exp(((x+1)*(x+2))^2))/(((x+1)*(x+2))^2 + 1))"},
};
} // namespace

auto main(int argc, char** argv) -> int {
    std::cout.setf(std::ios::unitbuf);
    const int reps = (argc > 1) ? std::stoi(argv[1]) : 3;
    std::cout << "reps=" << reps << "\n";
    for (const auto& b : benches) {
        auto e = algebra::parse(b.src);
        if (!e) {
            std::cout << b.name << " PARSE-FAIL " << b.src << "\n";
            continue;
        }
        auto t = clk::now();
        for (int i = 0; i < reps; ++i) {
            if (std::string(b.name) == "parse") {
                volatile void* p = static_cast<void*>(algebra::parse(b.src).get());
                (void)p;
            } else if (std::string(b.name) == "deriv") {
                auto d = algebra::derivative(algebra::UExpr(e->clone()), "x");
                auto s = algebra::simplify(std::move(d));
                volatile void* p = static_cast<void*>(s.get());
                (void)p;
            } else if (std::string(b.name) == "simplify") {
                auto s = algebra::simplify(algebra::UExpr(e->clone()));
                volatile void* p = static_cast<void*>(s.get());
                (void)p;
            } else if (std::string(b.name) == "apart") {
                auto a = algebra::apart(algebra::UExpr(e->clone()));
                volatile void* p = static_cast<void*>(a.get());
                (void)p;
            } else {
                auto r = algebra::engine::integrate(*e, "x");
                volatile int st = static_cast<int>(r.status);
                (void)st;
            }
        }
        std::cout << b.name << " " << (ms_since(t) / reps) << " ms/op   " << b.src << "\n";
    }
#ifdef CPUPROF
    cpuprof_dump();
#endif
    return 0;
}
