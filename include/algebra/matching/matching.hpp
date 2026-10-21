#pragma once
#include <algebra/expr/expr.hpp>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace algebra {

// ── Structural equality ───────────────────────────────────────────────────────

[[nodiscard]] auto structurally_equal(const Expr& a, const Expr& b) -> bool;

// ── Pattern Matching ──────────────────────────────────────────────────────────
// Structural pattern matching with metavariables.
//
// A metavariable is a variable name listed in `pattern_vars`. During matching,
// metavariables bind to sub-expressions; all other variables must match literally.
//
// Example:
//   expr   = (x+1)^2        →  Pow(Add(x,1), 2)
//   pattern = a^2           →  Pow(a, 2)
//   pattern_vars = {"a"}
//   → matched: a = (x+1)
//
//   expr   = (x+3)(x-4)     →  Mul(Add(x,3), Sub(x,4))
//   pattern = (x+a)*(x-a)   →  Mul(Add(x,a), Sub(x,a))
//   pattern_vars = {"a"}
//   → not matched (a would need to be both 3 and 4)

using Bindings = std::map<std::string, std::shared_ptr<const Expr>>;

struct MatchResult {
    bool        matched  = false;
    Bindings    bindings;
};

[[nodiscard]] auto match(
    const Expr& expr,
    const Expr& pattern,
    const std::set<std::string>& pattern_vars
) -> MatchResult;

// Convenience: boolean check without extracting bindings.
[[nodiscard]] auto matches(
    const Expr& expr,
    const Expr& pattern,
    const std::set<std::string>& pattern_vars
) -> bool;

} // namespace algebra
