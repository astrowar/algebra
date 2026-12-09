// Instrumented-profile driver: runs ONE integrand (or the whole matrix file) so a
// crash can be attributed to a single case instead of the whole benchmark.
//   g++ -std=c++20 -O2 -DCPUPROF -Iinclude tools/profile_driver.cpp \
//       -o pd.exe build-instr/libalgebra.a build-gcc/tmp/cpu_hooks.obj
#include <algebra/integration_engine/engine.hpp>
#include <algebra/parser/parser.hpp>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#ifdef CPUPROF
extern "C" void cpuprof_dump();
#endif

namespace {
auto load_integrate_rows(const std::string& path, std::vector<std::pair<std::string, std::string>>& out)
    -> bool {
    std::ifstream in(path);
    if (!in)
        return false;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        auto tabs = [&] {
            std::vector<std::size_t> pos;
            for (std::size_t i = 0; i < line.size(); ++i)
                if (line[i] == '\t')
                    pos.push_back(i);
            return pos;
        }();
        if (first) {
            first = false;
            continue;
        }
        if (tabs.size() < 8)
            continue;
        const auto cut = [&](std::size_t from, std::size_t to) {
            return line.substr(from, to - from);
        };
        const std::string id = cut(0, tabs[0]);
        const std::string kind = cut(tabs[1] + 1, tabs[2]);
        const std::string input = cut(tabs[7] + 1, tabs.size() > 8 ? tabs[8] : line.size());
        if (kind != "integrate")
            continue;
        out.emplace_back(id, input);
    }
    return true;
}
} // namespace

auto main(int argc, char** argv) -> int {
    std::cout.setf(std::ios::unitbuf);
#ifdef CPUPROF
    // Anchor for offline symbol resolution: the image base at runtime minus this
    // function's link-time offset gives the base every histogram address needs.
    const void* anchor = reinterpret_cast<const void*>(&algebra::engine::integrate);
    std::cout << "anchor integrate=" << anchor << std::endl;
#endif
    if (argc >= 3 && std::string(argv[1]) == "--file") {
        std::vector<std::pair<std::string, std::string>> rows;
        if (!load_integrate_rows(argv[2], rows)) {
            std::cout << "cannot read " << argv[2] << "\n";
            return 1;
        }
        const char* skip = std::getenv("ALGEBRA_SKIP");
        const std::string skips = skip ? skip : "";
        int done = 0;
        for (const auto& [id, src] : rows) {
            if (!skips.empty() && ("," + skips + ",").find("," + id + ",") != std::string::npos)
                continue;
            auto e = algebra::parse(src);
            if (!e)
                continue;
            auto t0 = std::chrono::steady_clock::now();
            auto r = algebra::engine::integrate(*e, "x");
            const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0)
                                .count();
            std::cout << id << " status=" << static_cast<int>(r.status) << " " << ms << " ms\n";
            ++done;
        }
        std::cout << "rows=" << done << "\n";
#ifdef CPUPROF
        cpuprof_dump();
#endif
        return 0;
    }
    const std::string src = (argc > 1) ? argv[1] : "x^2";
    auto e = algebra::parse(src);
    if (!e) {
        std::cout << "parse fail\n";
        return 1;
    }
    std::cout << "parsing ok\n";
    auto r = algebra::engine::integrate(*e, "x");
    std::cout << "status=" << static_cast<int>(r.status)
              << (r.antiderivative ? " F=" + r.antiderivative->print() : std::string(" F=(none)"))
              << "\n";
#ifdef CPUPROF
    cpuprof_dump();
#endif
    std::cout << "dump requested\n";
    return 0;
}
