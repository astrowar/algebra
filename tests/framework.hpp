#pragma once
// Shared test harness: one failure counter and a uniform check reporter.
// Each test binary links its own copy (inline).
#include <iostream>
#include <string>

namespace test {

inline int g_failures = 0;

// "  ok: label" on success; "FAIL: label — info" (counted) on failure.
inline auto check(const char* label, bool ok,
                  const std::string& info = "") -> void {
    if (!ok) {
        std::cerr << "FAIL: " << label << (info.empty() ? "" : " — " + info) << "\n";
        ++g_failures;
    } else {
        std::cout << "  ok: " << label << "\n";
    }
}

}  // namespace test
