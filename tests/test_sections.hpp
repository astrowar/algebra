#pragma once
// ── Section registry + ctest-level selection ────────────────────────────────
// Why this exists. ctest used to register three blobs: the whole expression
// binary, the same binary again under ALGEBRA_STRESS=1, and the whole equality
// binary. A blob is a poor unit of evidence — re-running one failing row means
// re-running 2018 checks, `-R` cannot name a concern, and a parallel scheduler
// has nothing to schedule. This header turns every section into a named unit:
//
//   algebra_tests --list          one "<id>\t<tier>" line per registered section
//   algebra_tests match,sort      exactly those sections (ids may abbreviate)
//   algebra_tests                 everything, in registration order
//
// The drivers' SEC(...) table is the ONE source of truth: CMake parses it, keeps
// the ids whose section body is compiled into the target, and registers one ctest
// entry per id (the "section-level ctest entries" block in CMakeLists.txt). The
// `<suite>.sections_listed` gate then compares the binary's --list against what
// CMake registered, so the two lists cannot drift apart silently.
//
// Two rules keep selection honest:
//   * an unknown id is an error that prints the known ones — a typo must be
//     louder than a pass, never a silent no-op;
//   * selecting only stress-tier sections without ALGEBRA_STRESS=1 is an error
//     too: a green run that executed nothing is worse than a red one.
#include "framework.hpp"

#include <algorithm>
#include <cstddef>
#include <ios>
#include <string>
#include <string_view>
#include <vector>

namespace test {

// Tier names as constants, so a registration reads `SEC(run_x, tier_stress)`.
inline constexpr bool tier_quick = false;
inline constexpr bool tier_stress = true;

struct Section {
    std::string_view id;  // stable ASCII name; also the ctest name suffix
    void (*run)();        // the section body (it prints its own banner)
    bool stress_tier;     // heavy by construction: needs ALGEBRA_STRESS=1
};

using SectionIds = std::vector<std::string>;

// The id of a section is its symbol minus the `run_` prefix: ids read as concerns
// ("match_ac"), not as symbols ("run_match_ac"), and the prefix is the only thing
// separating the two spellings — CMake strips exactly the same prefix.
inline constexpr auto section_id(std::string_view symbol) -> std::string_view {
    constexpr std::string_view prefix = "run_";
    return symbol.starts_with(prefix) ? symbol.substr(prefix.size()) : symbol;
}

inline auto section_ids(const Section* secs, std::size_t n) -> SectionIds {
    SectionIds ids;
    ids.reserve(n);
    for (std::size_t i = 0; i < n; ++i)
        ids.emplace_back(secs[i].id);
    return ids;
}

// Split one argument on commas; empty pieces are ignored, so "match,,sort," is
// the same request as "match,sort".
inline auto split_tokens(std::string_view arg, SectionIds& out) -> void {
    std::size_t start = 0;
    while (start <= arg.size()) {
        const auto end = arg.find(',', start);
        const auto stop = (end == std::string_view::npos) ? arg.size() : end;
        if (stop > start)
            out.emplace_back(arg.substr(start, stop - start));
        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }
}

// Mark the requested sections in `enabled`. An exact id wins; otherwise any id
// containing the token is accepted (an abbreviation such as "match" selects the
// whole match family). Tokens that select nothing are collected and reported by
// the caller — silence here would turn a typo into a passing test.
inline auto resolve(const SectionIds& tokens, const SectionIds& ids,
                    std::vector<unsigned char>& enabled) -> SectionIds {
    SectionIds unknown;
    for (const auto& token : tokens) {
        bool hit = false;
        for (std::size_t i = 0; i < ids.size(); ++i)
            if (ids[i] == token) { enabled[i] = 1; hit = true; }
        if (!hit)
            for (std::size_t i = 0; i < ids.size(); ++i)
                if (ids[i].find(token) != std::string::npos) { enabled[i] = 1; hit = true; }
        if (!hit)
            unknown.push_back(token);
    }
    return unknown;
}

[[nodiscard]] inline auto run_suite(std::string_view suite, const Section* secs,
                                    std::size_t n, int argc, char** argv,
                                    std::string_view preamble = {}) -> int {
    // Line-buffered output: section wall-clock attribution (tools/sectime.py and
    // friends) relies on seeing each banner the moment it is printed.
    std::cout.setf(std::ios::unitbuf);

    SectionIds tokens;
    bool list_only = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg{argv[i]};
        if (arg == "--list")
            list_only = true;
        else if (arg == "--help") {
            std::cout << "usage: " << (argc > 0 ? argv[0] : suite)
                      << " [--list] [--help] [id[,id...]]\n"
                      << "  (no id)   every section, in registration order\n"
                      << "  id        a section id from --list; several may be given,\n"
                      << "            comma-separated; prefixes select a family\n";
            return 0;
        } else
            split_tokens(arg, tokens);
    }

    const SectionIds ids = section_ids(secs, n);
    if (list_only) {
        for (std::size_t i = 0; i < n; ++i)
            std::cout << ids[i] << '\t' << (secs[i].stress_tier ? "stress" : "quick") << '\n';
        return 0;
    }

    std::vector<unsigned char> enabled(n, 0);
    if (tokens.empty()) {
        std::fill(enabled.begin(), enabled.end(), 1);  // no filter = everything
    } else {
        const SectionIds unknown = resolve(tokens, ids, enabled);
        if (!unknown.empty()) {
            std::cerr << "FAIL: unknown section(s):";
            for (const auto& u : unknown)
                std::cerr << ' ' << u;
            std::cerr << "\nknown sections:\n";
            for (const auto& id : ids)
                std::cerr << "  " << id << '\n';
            return 2;
        }
    }

    const bool stress = stress_mode();
    std::size_t ran = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (!enabled[i])
            continue;
        if (secs[i].stress_tier && !stress) {
            // Visible and counted, never silent — the omission stays in the report.
            defer(secs[i].id, "ALGEBRA_STRESS=1 runs it");
            continue;
        }
        if (ran == 0 && !preamble.empty())
            std::cout << preamble << '\n';
        secs[i].run();
        ++ran;
    }
    if (ran == 0) {
        std::cerr << "FAIL: the selected section(s) did not execute "
                     "(stress tier needs ALGEBRA_STRESS=1)\n";
        return 2;
    }
    return suite_summary(suite);
}

// Array form: the driver passes its static table and does not count it by hand.
template <std::size_t N>
[[nodiscard]] inline auto run_suite(std::string_view suite, const Section (&table)[N],
                                    int argc, char** argv,
                                    std::string_view preamble = {}) -> int {
    return run_suite(suite, table, N, argc, argv, preamble);
}

}  // namespace test

// The registration macro lives in the drivers, because it has to name their
// namespace. Its spelling is what CMake parses out of the driver sources:
//
//     #define SEC(symbol, tier) { ::test::section_id(#symbol), &ns::symbol, ::test::tier_##tier },
//     SEC(run_match_ac, quick)
//
// The pattern is `SEC(<symbol>, <quick|stress>)` and the id CTest registers is
// <symbol> minus the `run_` prefix, so renaming a section renames its ctest entry
// with it — one list, not two.