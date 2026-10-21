#pragma once
// ── Parser — primary-token parsing (internal) ─────────────────────────────────
// The primary() body: parentheses, names (variable vs call), Int / Real
// literals, and postfix factorial. Pulled in at the bottom of <algebra/parser.hpp>,
// by which time Parser is complete.
#include <algebra/expr/expr.hpp>

#include <cctype>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace algebra {

struct Parser;

namespace detail {
namespace parser {

// Parse one primary token (see the grammar in <algebra/parser.hpp>).
[[nodiscard]] auto parse_primary(Parser& p) -> UExpr;

}  // namespace parser
}  // namespace detail
} // namespace algebra
