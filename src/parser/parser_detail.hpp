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
#include <optional>
#include <string>
#include <vector>

namespace algebra {

namespace detail {
namespace parser {

// Forward declaration in the namespace that actually defines Parser. It used to
// sit at `namespace algebra` scope, where it declared a *different* type with the
// same name (algebra::Parser) and `parse_primary(Parser&)` was found only by
// enclosing-namespace lookup — the R7/R15 mistake, now flagged by
// bugprone-forward-declaration-namespace.
struct Parser;

// Parse one primary token (see the grammar in <algebra/parser.hpp>).
[[nodiscard]] auto parse_primary(Parser& p) -> std::optional<UExpr>;

}  // namespace parser
}  // namespace detail
} // namespace algebra
