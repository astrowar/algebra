#pragma once
// ── Symbolic differentiation — outer-derivative table (internal) ─────────────
// apply_outer_derivative: F'(u) for the registered single-argument functions
// (the chain-rule table in derivative.hpp). Returns nullopt when the whole
// application's derivative is exactly 0 (constant argument under floor/ceil/
// fact); throws for non-differentiable or unknown functions.
// Split out of derivative.hpp.
#include <algebra/expr/expr.hpp>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {
namespace detail {
namespace derivative {

[[nodiscard]] auto apply_outer_derivative(std::string_view name,
                                          UExpr inner_copy)
    -> std::optional<UExpr>;

}  // namespace derivative
}  // namespace detail
}  // namespace algebra
