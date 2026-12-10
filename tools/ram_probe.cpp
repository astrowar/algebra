// ── RAM/time probe: how much heap the DEFAULT path burns ───────────────────────
// Runs check_equality many times with evidence OFF (the embedded default) and
// reports peak/live pool bytes plus wall time. With ALGEBRA_POOL_ALLOC the pool
// layer counts every allocation, so diagnostic text that nobody reads shows up
// here as bytes. Frontend-only tool (not part of the library).
//
//   cmake -DALGEBRA_POOL_ALLOC=ON ... && make algebra_ram_probe
//   ./algebra_ram_probe.exe [iterations]
#include <algebra/algebra.hpp>

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#if defined(ALGEBRA_POOL_ALLOC)
#include <algebra/memory/pool_alloc.hpp>
#define PROBE_HAS_POOL 1
#endif

int main(int argc, char** argv) {
    const int iters = argc > 1 ? std::atoi(argv[1]) : 2000;
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"sin(x)^2 + cos(x)^2", "1"},
        {"(x + 1)^2", "x^2 + 2*x + 1"},
        {"log(x*y)", "log(x) + log(y)"},
        {"sqrt(x^2)", "x"},
        {"(x^2 - 1)/(x - 1)", "x + 1"},
        {"tan(x)", "sin(x)/cos(x)"},
    };

    const auto t0 = std::chrono::steady_clock::now();
    long equal_count = 0;
    for (int i = 0; i < iters; ++i) {
        for (const auto& [lhs, rhs] : cases) {
            auto a = algebra::parse(lhs);
            auto b = algebra::parse(rhs);
            if (!a || !b) continue;
            auto r = algebra::equals(*a, *b);      // evidence Off by default
            if (r.status == algebra::EqualityStatus::Equal) ++equal_count;
        }
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    std::printf("iters=%d cases=%zu equal=%ld tempo=%.1f ms\n", iters, cases.size(),
                equal_count, ms);
#ifdef PROBE_HAS_POOL
    std::printf("pool: pico=%lld B  ao vivo=%lld B\n",
                static_cast<long long>(algebra::algebra_peak_heap()),
                static_cast<long long>(algebra::algebra_heap_used()));
#else
    std::printf("pool: (compile com -DALGEBRA_POOL_ALLOC=ON para contar)\n");
#endif
    return equal_count == 0 ? 1 : 0;
}