// §2.02 general-formula matrix probe.
// Reads the acceptance matrix (tests/data/formulas_gerais_2_02.tsv) and reports,
// per `integrate` row, what the Integration Engine v2 hub does with it:
//   * status of engine::integrate,
//   * the printed antiderivative,
//   * DERIV_OK  — d/dx(F) re-checks against the integrand (the suite's oracle),
//   * EXPECT_OK — the matrix's own expected form also passes that oracle (so a
//                 failure can be attributed to the engine or to the matrix row).
// Usage:
//   g++ -std=c++20 -Iinclude tools/integ_matrix_probe.cpp -o iprobe \
//       -Lbuild-gcc -lalgebra
//   ./iprobe tests/data/formulas_gerais_2_02.tsv [rule-filter]
#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/integration_engine/engine.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <chrono>
#include <cstdlib>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Per-stage wall clock, collected for profiling (ALGEBRA_PROFILE=1 prints the
// slowest rows at the end: parse / integrate / oracle / expected-oracle).
struct Timing {
    double parse_ms = 0, integrate_ms = 0, oracle_ms = 0, expect_ms = 0;
    std::string id;
};
inline auto timed(std::chrono::steady_clock::time_point t0) -> double {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

struct Row {
    std::string id, rule, kind, level, shape, var, domain, input, expected, note;
};

auto split_tabs(const std::string& s) -> std::vector<std::string> {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == '\t') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

// The suite's oracle (same shape as integration_engine_tests.cpp): differentiate
// the candidate, simplify both sides, and demand that nothing refutes equality.
auto deriv_ok(const algebra::UExpr& candidate, const algebra::Expr& integrand,
              std::string_view var) -> bool {
    using namespace algebra;
    if (!candidate)
        return false;
    auto df = derivative(UExpr(candidate->clone()), var);
    if (!df)
        return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (structurally_equal(*sd, *si))
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

auto load(const std::string& path) -> std::vector<Row> {
    std::ifstream in(path);
    std::vector<Row> rows;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        auto f = split_tabs(line);
        if (first) {
            first = false;
            continue;
        }
        if (f.size() < 10)
            continue;
        rows.push_back(Row{f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9]});
    }
    return rows;
}

} // namespace

auto main(int argc, char** argv) -> int {
    const std::string path = (argc > 1) ? argv[1] : "tests/data/formulas_gerais_2_02.tsv";
    const std::string filter = (argc > 2) ? argv[2] : "";
    const std::string only = (argc > 3) ? argv[3] : "";
    int solved = 0, refused = 0, bad_engine = 0, bad_expect = 0, checked = 0;
    std::vector<Timing> timings;
    for (const auto& r : load(path)) {
        if (r.kind != "integrate")
            continue;
        if (!filter.empty() && filter != "all" && r.rule != filter)
            continue;
        if (!only.empty() && r.id != only)
            continue;
        // ALGEBRA_SKIP=R1,R2,... lets a hung case be excluded without a re-run
        // of everything before it (one process walks the whole matrix).
        if (const char* skip = std::getenv("ALGEBRA_SKIP")) {
            std::string slist(skip);
            const std::string needle = "," + r.id + ",";
            if (("," + slist + ",").find(needle) != std::string::npos) {
                std::cout << r.id << " SKIPPED" << std::endl;
                continue;
            }
        }
        ++checked;
        Timing tm;
        tm.id = r.id;
        const auto t_start = std::chrono::steady_clock::now();
        auto t_mark = t_start;
        auto e = algebra::parse(r.input);
        if (!e) {
            std::cout << r.id << " PARSE-FAIL input\n";
            continue;
        }
        tm.parse_ms = timed(t_mark);
        t_mark = std::chrono::steady_clock::now();
        // Marker before the run: a case that never returns shows up as the last
        // "... " line instead of being lost in the buffer.
        std::cout << r.id << " ..." << std::flush;
        auto res = algebra::engine::integrate(*e, r.var);
        tm.integrate_ms = timed(t_mark);
        t_mark = std::chrono::steady_clock::now();
        const bool success = res.status == algebra::engine::Status::Success;
        const bool eng_oracle = success && deriv_ok(res.antiderivative, *e, r.var);
        tm.oracle_ms = timed(t_mark);
        t_mark = std::chrono::steady_clock::now();
        const bool eng_ok = eng_oracle;
        algebra::UExpr exp_e;
        bool exp_parses = false, exp_ok = false;
        if (r.expected != "-" && !r.expected.empty()) {
            exp_e = algebra::parse(r.expected);
            exp_parses = static_cast<bool>(exp_e);
            exp_ok = exp_parses && deriv_ok(exp_e, *e, r.var);
        }
        tm.expect_ms = timed(t_mark);
        if (std::getenv("ALGEBRA_PROFILE")) timings.push_back(tm);
        std::cout << "\r" << std::flush;
        std::ostringstream tag;
        tag << r.id << " [" << r.rule << "/" << r.level << "/" << r.shape << "] ";
        if (eng_ok) {
            ++solved;
            std::cout << tag.str() << "OK  F=" << res.antiderivative->print();
            if (!exp_ok)
                std::cout << "   <EXPECTED ROW NOT ORACLE-CLEAN>";
        } else {
            ++refused;
            if (res.antiderivative && !deriv_ok(res.antiderivative, *e, r.var))
                ++bad_engine;
            std::cout << tag.str() << "NO ("
                      << (res.status == algebra::engine::Status::ResourceLimit ? "budget"
                         : res.status == algebra::engine::Status::Unsupported ? "unsupported"
                                                                              : "unevaluated")
                      << ")";
            if (res.antiderivative)
                std::cout << " but returned F=" << res.antiderivative->print() << " (WRONG)";
            if (exp_parses && !exp_ok) {
                ++bad_expect;
                std::cout << " <EXPECTED ROW NOT ORACLE-CLEAN>";
            }
        }
        std::cout << "\n";
    }
    // Profile report: totals plus the slowest rows, so "the engine is slow" can
    // be attributed to a stage (integrate vs oracle) and to concrete cases.
    if (!timings.empty()) {
        std::sort(timings.begin(), timings.end(), [](const Timing& a, const Timing& b) {
            return (a.integrate_ms + a.oracle_ms + a.expect_ms)
                > (b.integrate_ms + b.oracle_ms + b.expect_ms);
        });
        double tot_i = 0, tot_o = 0, tot_e = 0;
        for (const auto& t : timings) {
            tot_i += t.integrate_ms;
            tot_o += t.oracle_ms;
            tot_e += t.expect_ms;
        }
        std::cout << "\n== profile ==" << std::endl;
        std::cout << "totals(ms): integrate=" << tot_i << " engine_oracle=" << tot_o
                  << " expected_oracle=" << tot_e << std::endl;
        for (std::size_t i = 0; i < timings.size() && i < 15; ++i) {
            const auto& t = timings[i];
            std::cout << "  " << t.id << " integrate=" << t.integrate_ms << " oracle="
                      << t.oracle_ms << " expect=" << t.expect_ms << std::endl;
        }
    }
    std::cout << "\nrows=" << checked << " solved=" << solved << " not-solved=" << refused
              << " wrong-primitive=" << bad_engine << " bad-expectation=" << bad_expect << "\n";
    return 0;
}
